#include <iostream>
#include <tchar.h>
#include "sgx_urts.h"      // Заголовок для работы с анклавом
#include "Enclave_u.h"    // Сгенерированный заголовок импортированного анклава

// Имя собранной библиотеки анклава (проверь, чтобы совпадало с твоим)
#define ENCLAVE_FILE _T("Enclave.signed.dll")

int main() {
    setlocale(LC_ALL, "Russian");

    // 1. Инициализация анклава
    sgx_enclave_id_t eid;
    sgx_status_t ret = SGX_SUCCESS;
    sgx_launch_token_t token = { 0 };
    int updated = 0;

    ret = sgx_create_enclave(ENCLAVE_FILE, SGX_DEBUG_FLAG, &token, &updated, &eid, NULL);
    if (ret != SGX_SUCCESS) {
        printf("Ошибка: не удалось создать анклав. Код ошибки: %#x\n", ret);
        system("pause");
        return -1;
    }
    std::cout << "[Анклав успешно загружен в память]" << std::endl;

    // 2. Логика программы
    int id;
    std::cout << "Введите номер записи (0-2): ";
    std::cin >> id;

    // Выделяем память в незащищенной зоне, куда анклав положит ответ
    char buffer[256] = { 0 };

    // Вызов функции анклава. 
    // Обрати внимание: ECALL всегда возвращает sgx_status_t первым параметром
    sgx_status_t ecall_status = get_secret_enclave(eid, id, buffer, sizeof(buffer));

    if (ecall_status != SGX_SUCCESS) {
        std::cout << "Ошибка при вызове функции анклава!" << std::endl;
    }
    else {
        std::cout << "Данные из анклава: " << buffer << std::endl;
    }

    // 3. Выгрузка анклава
    if (SGX_SUCCESS != sgx_destroy_enclave(eid)) {
        std::cout << "Ошибка при уничтожении анклава" << std::endl;
        return -1;
    }
    else {
        std::cout << "[Анклав успешно уничтожен]" << std::endl;
    }

    system("pause");
    return 0;
}