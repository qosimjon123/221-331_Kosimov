QT += core gui widgets
CONFIG += c++17
TARGET = LR1_PassManager
TEMPLATE = app

# Qt MSVC: без vcvars / без Qt Creator qmake не видит cl.exe → «QMAKE_MSC_VER isn't set».
# Надёжнее: «x64 Native Tools Command Prompt for VS» или сборка из Qt Creator с Kit MSVC.
# Если только VS 2019 — замените 1930 на 1920.
win32-msvc* {
    isEmpty(QMAKE_MSC_VER) {
        QMAKE_MSC_VER = 1930
    }
}

# Debug: удобная отладка из Qt Creator (без блокировки по IsDebuggerPresent).
# Release: полная антиотладка; exe без отладчика — без предупреждения.
CONFIG(debug, debug|release) {
    DEFINES += LR1_SKIP_ANTIDEBUG
}

SOURCES += \
    src/main.cpp \
    src/loginwindow.cpp \
    src/credentialswindow.cpp \
    src/encryptionmanager.cpp \
    src/memoryprotection.cpp \
    src/antidebug.cpp \
    src/integritycheck.cpp

HEADERS += \
    src/loginwindow.h \
    src/credentialswindow.h \
    src/encryptionmanager.h \
    src/memoryprotection.h \
    src/antidebug.h \
    src/integritycheck.h \
    src/credential.h

FORMS += \
    ui/loginwindow.ui \
    ui/credentialswindow.ui

# OpenSSL Win64: не используйте пробел в пути для MSVC (LNK1104). По умолчанию — короткое имя Progra~1.
# Свой каталог: OPENSSL_ROOT=C:/path/without/spaces или скопируйте OpenSSL в C:/OpenSSL-Win64
win32 {
    OPENSSL_ROOT = $$(OPENSSL_ROOT)
    isEmpty(OPENSSL_ROOT) {
        OPENSSL_ROOT = C:/Progra~1/OpenSSL-Win64
    }
    INCLUDEPATH += $$quote($$OPENSSL_ROOT/include)
    # Полные пути в кавычках — иначе MSVC обрезает путь на пробеле в "Program Files"
    exists($$quote($$OPENSSL_ROOT/lib/VC/x64/MD/libssl.lib)) {
        LIBS += $$quote($$OPENSSL_ROOT/lib/VC/x64/MD/libssl.lib)
        LIBS += $$quote($$OPENSSL_ROOT/lib/VC/x64/MD/libcrypto.lib)
    } else:exists($$quote($$OPENSSL_ROOT/lib/libssl.lib)) {
        LIBS += $$quote($$OPENSSL_ROOT/lib/libssl.lib)
        LIBS += $$quote($$OPENSSL_ROOT/lib/libcrypto.lib)
    } else {
        LIBS += -L$$quote($$OPENSSL_ROOT/lib) -llibssl -llibcrypto
    }
} else {
    LIBS += -lssl -lcrypto
}
