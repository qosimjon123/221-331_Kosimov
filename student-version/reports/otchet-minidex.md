# Отчёт по лабораторной работе

**Тема:** анализ безопасности учебного приложения MiniDex (студенческая версия)

**Дисциплина:** _указать по учебному плану_

**Выполнил:** _ФИО, группа_

**Дата:** 24.04.2026

**Версия проекта:** каталог `student-version`, C++17, CMake.

**Среда выполнения задания:** хост: GCC 15.2, `cmake`/`ctest`; Docker-образ `deeezy/secure-cpp-lab` (GCC 13.3, AFL++ 4.41a, `cppcheck`, `clang-tidy` 18).

---

## Введение

**Цель работы** в соответствии с [README.md](../README.md):

1. Описать поверхность атаки приложения MiniDex.
2. Собрать проект и проверить штатные сценарии запуска.
3. Провести статический анализ кода.
4. Написать unit- и integration-тесты для подозрительных участков.
5. Реализовать AFL++ fuzz harnesses для функций парсинга.
6. Сопоставить результаты SAST, тестирования и фаззинга.

---

## 1. Поверхность атаки

### 1.1. Доверяемая и недоверяемая зона

| Элемент | Описание | Класс угрозы |
|---------|----------|-------------|
| Аргументы CLI | пути к входному файлу, режим (`summary` / `dump` / `extract`), выходной файл и каталог извлечения | path traversal, неверные права, неожиданные комбинации флагов |
| Переменные окружения | профиль, обрабатываемый `Cli` | смена ожидаемого поведения при запуске из вредоносной среды |
| Входной файл `.mdx` | при модели угрозы «произвольный файл» — полностью недоверяемый | переполнения, несогласованные длины, логические ошибки парсера, аварийное завершение (в т.ч. через `assert` в отладочной сборке) |
| Файловая система | чтение входа, запись отчёта и извлечённых payload’ов | перезапись, запись в путь, полученный конкатенацией `extractDir + "/" + record.name` |

### 1.2. Компоненты

```mermaid
flowchart LR
  mdx[MDX_file]
  cli[CLI_and_env]
  fr[FileReader]
  p[Parser]
  pl[Pipeline]
  r[Reporter]
  mdx --> fr
  cli --> p
  fr --> p
  p --> pl
  pl --> r
```

### 1.3. Сводка рисков (по итогам SAST/фаззинга/кода)

| Сценарий | Затрагиваемые модули | Примечание |
|----------|----------------------|------------|
| Неподдерживаемый `VERSION` в заголовке срабатывает `assert` до мягкой ошибки | `Parser.cpp` | **Критично для DoS/abort** при отладочной сборке: см. `samples/seed_01.mdx` (`VERSION 255`), падение в dry run AFL++ |
| Условие `score < 0 && score > 100` в `validateRecordScore` никогда не истинно | `Pipeline.cpp` | Ошибка логики: диапазон оценок фактически не проверяется |
| Возможное чтение/запись границы буфера тега при `declaredLen == 64` | `Parser.cpp` | Предупреждение cppcheck [arrayIndexOutOfBoundsCond] |
| `weakChecksum` при пустом `payload` — неинициализированное значение | `Pipeline.cpp` | uninitvar (cppcheck) |
| Имя записи в пути извлечения | `Reporter.cpp` | `record.name` участвует в `extractDir + "/" + name + ".bin"` — риск «..» в имени (продемонстрировано тестом) |

---

## 2. Статический анализ (SAST)

### 2.1. Инструменты и параметры

| Инструмент | Команда |
|------------|---------|
| `cppcheck` 2.x | `cppcheck --enable=warning,style,performance,portability --std=c++17 --suppress=missingIncludeSystem -I include src include tests fuzz` (запуск в Docker `deeezy/secure-cpp-lab`, см. [README.md](../README.md)) |
| `clang-tidy` 18 | `clang-tidy -p build-tidy src/Parser.cpp src/Pipeline.cpp src/Reporter.cpp` после `cmake -DCMAKE_EXPORT_COMPILE_COMMANDS=ON` |

Инструменты CodeQL / semgrep / flawfinder в рамках данного прогона **не** запускались; при защите их можно подключить отдельно.

### 2.2. Сводная таблица предупреждений (ключевые)

| # | Инструмент | ID / правило | Файл:строка | Оценка | Краткое обоснование |
|---|------------|--------------|-------------|--------|---------------------|
| 1 | cppcheck | `incorrectLogicOperator` | `Pipeline.cpp:19` | **TP** | Тавтология: `score < 0 && score > 100` всегда ложь; валидация диапазона score сломана. Подтверждено `clang-tidy` (`-Wtautological-overlap-compare`). |
| 2 | cppcheck | `uninitvar` / checksum | `Pipeline.cpp:53–61` | **TP** | При `payload.size() == 0` тело цикла не выполняется, `checksum` не инициализирован до `return`. |
| 3 | cppcheck | `arrayIndexOutOfBoundsCond` | `Parser.cpp:82–84` | **UNC** | При `declaredLen == 64` запись `tagBuffer[64]` — потенциальный выход за 64 байта; нужен ручной разбор границы. |
| 4 | cppcheck | `redundantAssignment` | `Cli.cpp:84–107` | **TP** (стиль) | `outputPath` перезаписывается после `normalizeOutputPath` — мёртвое/избыточное присваивание. |
| 5 | cppcheck | `useStlAlgorithm` | `Reporter.cpp:27` | **FP/стилистика** | Рекомендация стиля, не дефект безопасности. |
| 6 | clang-tidy | `clang-diagnostic-tautological-overlap-compare` | `Pipeline.cpp:19` | **TP** | Дублирует выводы cppcheck по `validateRecordScore`. |

### 2.3. Выводы по SAST

Наиболее важны **логика валидации** (`validateRecordScore`, чексумма) и **парсер тегов** (границы буфера). Стилистика CLI/Reporter — вторична. Предупреждения согласуются с тем, что тесты и ручной просмотр кода ожидаемо указывают на `Pipeline` и `Parser` как на горячие точки.

---

## 3. Тестирование (unit- и integration)

### 3.1. Сборка и штатные сценарии

- **Локально:** `cmake -S . -B build && cmake --build build && ctest --test-dir build --output-on-failure` — **успех**, 1/1 тест.
- **Docker:** те же этапы в каталоге `build-docker` — **успех**, 1/1 тест.
- **Штатный запуск** (из README):
  - `minidex --input samples/valid_basic.mdx --mode summary` — отчёт в stdout, код 0;
  - `minidex --input samples/valid_tags.mdx --mode dump --output /tmp/...` — отчёт записан;
  - `minidex --input samples/valid_basic.mdx --mode extract --extract-dir ...` — создан `alpha.bin` с payload.

### 3.2. Добавленные тесты

Файл: [`tests/test_parser_validation.cpp`](../tests/test_parser_validation.cpp) (все сценарии в одной цепочке `main()`).

| Сценарий (функция) | Проверяемое поведение | Связь с дефектами |
|--------------------|------------------------|-------------------|
| `validFileParses` / `validTagsFileParses` | Корректные MDX с 1–2 записями | Базовая работоспособность парсера |
| `badMagicRejected` | Неверный magic | Отказ с ошибкой |
| `badVersionLineRejected` | Неверный формат строки VERSION (не `VERSION` + число) | Обход пути assert при «плохом» `VERSION` в тесте (*тест `VERSION 0` намеренно не используется* из-за `assert` в [Parser.cpp:113](../src/Parser.cpp) в отладочной сборке) |
| `badCountLineRejected` | `COUNT -1` | Ошибка разбора COUNT |
| `countMismatchDetected` | `COUNT` больше числа записей | Ошибка «COUNT mismatch» |
| `emptyPayloadRecordParses` + валидация | Пустой payload, ожидается предупреждение | Поведение `validateDocument` |
| `invalidRecHeaderRejected` | Строка не `REC` | Ошибка разбора |
| `validationEmptyNameIsError` | Пустое имя записи | Ошибка валидации |
| `buildReportSucceedsForNonEmptyDocument` | `buildReport` на непустом документе | Избегает деления на ноль при `accepted == 0` (см. риск в Pipeline) |
| `extractionPathsResolvesRelativeDir` / `extractionNameCanEmbedPathSegments` | Построение путей | Демонстрация `../` в `record.name` |
| `writeReportToPathRoundTrip` / `writeReportToBadPathFails` | Запись отчёта, ошибка на несуществующий каталог | Интеграция `Reporter` |
| `decodeOneRecordAcceptsValidSlice` / `decodeOneRecordRejectsCompleteIndexFile` | `decodeOneRecord` только на блоке `REC` vs полный файл | Разграничение API |

### 3.3. Выводы по тестам

Покрыты **парсер, валидация, отчёт, пути, decodeOneRecord**. Тесты подтверждают, что ряд веток (пустой payload, path в имени) соответствует ожидаемому риску. Ошибка в `validateRecordScore` не ловится как сбой теста, потому что функция **всегда возвращает `true`** — это согласуется с SAST.

---

## 4. Фаззинг (AFL++)

### 4.1. Конфигурация

| Параметр | Значение |
|----------|----------|
| Образ | `deeezy/secure-cpp-lab` |
| Сборка | `CC=afl-clang-fast CXX=afl-clang-fast++ cmake -S . -B build-afl`, `cmake --build build-afl` |
| Harness | `fuzz/fuzz_parse_index.cpp`: `parseIndexBuffer` → при успехе `validateDocument`, при **непустом** наборе записей — `buildReport` (защита от деления на ноль при пустом документе) |
| Корпус | `samples/` (7 файлов) |
| Команда (короткий прогон) | `AFL_SKIP_CPUFREQ=1 AFL_I_DONT_CARE_ABOUT_MISSING_CRASHES=1 afl-fuzz -V 6 -i samples -o findings -- ./build-afl/fuzz_parse_index @@` |
| Время | ~6 c ограничения по `-V` |

### 4.2. Наблюдения

| Тип | Результат | Примечание |
|-----|-----------|------------|
| Crash при dry run | `seed_01.mdx` помечен как приводящий к crash | Содержит `VERSION 255`; в [Parser.cpp:112–114](../src/Parser.cpp) при `version != 1` перед записью ошибки выполняется `assert(version==1)` — **аварий в отладочной сборке** |
| Статистика прогона | AFL++ зарегистрировал сохранение crash, покрытие ~27% (как в логе), тайм-аут 6 c | Точные артефакты в `findings/` при повторе могут создаваться от root в Docker — при необходимости `chown` или удаление каталога на хосте |
| ASAN/UBSan | В данном прогоне **не** включались | Рекомендация: пересобрать с `AFL_USE_ASAN=1` для уточнения UB |
| `fuzz_decode_record` | Собран и проверен вручную на stdin | Не гонялся отдельным `afl-fuzz` в этом прогоне (при защите — аналогично, отдельный `build-afl` target уже есть) |

### 4.3. Сопоставление с SAST и тестами

- **AFL (seed_01)** согласуется с тем, что путь `version != 1` в парсере **опасен** из-за `assert` (SAST тут слабее, assert не всегда виден `cppcheck`).
- Логика score и `weakChecksum` **не** вскрываются единичным 6 s прогоном, но **уже** отмечены SAST.
- Unit-тесты **не** подают `VERSION 255` (избегают abort) — зато фаззер показал реальный crash на семени из репозитория.

---

## 5. Предлагаемые исправления и приоритеты

| # | Проблема | Риск | Приоритет | Исправление |
|---|----------|------|------------|-------------|
| 1 | `assert` при `version != 1` | Abort / DoS при произвольном входе | **P0** | Убрать `assert` из обработчика ошибок; оставить только `errors.push_back` + `return false` |
| 2 | `validateRecordScore` с `&&` | Неверная валидация, обход бизнес-правил | **P0** | Заменить на `if (score < 0 \|\| score > 100) return false`; покрыть тестами |
| 3 | `weakChecksum` без инициализации | UB при пустом payload | **P0** | Инициализировать `checksum` до цикла или ранний `return` для `empty()` |
| 4 | Граница `tagBuffer[declaredLen]` при `declaredLen == 64` | OOB / UB | **P1** | Писать `\0` только при `declaredLen < sizeof(tagBuffer)`; иначе ошибка/обрезка |
| 5 | `buildReport` деление на `accepted` | Crash при 0 | **P1** | Не вызывать или обрабатывать `accepted == 0` |
| 6 | Имя в пути `extract` | Path traversal / запись вне каталога | **P1** | Нормализовать/запрещать `..` и разделители в `record.name` |
| 7 | `redundantAssignment` в Cli | Низкий | **P2** | Убрать лишнее присваивание для ясности |

---

## Заключение

Результаты **согласованы**: SAST указывает на логические и UB-уязвимые места в `Pipeline` и границы в `Parser`; **тесты** подтверждают разбор, валидацию и I/O, но не дублируют crash `VERSION` (из-за `assert`). **AFL++** на коротком прогоне воспроизвёл **реальный crash** на `samples/seed_01.mdx`, что связывает «плохой» заголовок с аварийным завершением. Для защиты целесообразно приложить **полные логи** `cppcheck`/`clang-tidy` и при необходимости повторить фаззинг с ASAN.

---

## Список обозначений

- **SAST** — static application security testing.  
- **TP / FP** — true positive / false positive.  
- **UB** — undefined behavior.  
- **AFL++** — coverage-guided fuzzer.
