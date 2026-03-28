QT += core
CONFIG += console c++17
TARGET = encrypt_vault
TEMPLATE = app

SOURCES += encrypt_vault.cpp

# OpenSSL
win32 {
    OPENSSL_ROOT = $$(OPENSSL_ROOT)
    isEmpty(OPENSSL_ROOT) {
        OPENSSL_ROOT = C:/Progra~1/OpenSSL-Win64
    }
    INCLUDEPATH += $$quote($$OPENSSL_ROOT/include)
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
