#include "encryptionmanager.h"
#include <QCryptographicHash>
#include <cstring>
#include <QFile>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <openssl/evp.h>
#include <openssl/rand.h>
namespace {
constexpr char kFileMagic[] = {'P', 'M', '1', '\0'};
constexpr int kMagicSize = 4;
constexpr int kSaltSize = 16;
constexpr int kIvSize = 16;
constexpr int kKeyBytes = 32;
constexpr int kReadChunk = 4096;
} 
EncryptionManager::EncryptionManager() = default;
EncryptionManager::~EncryptionManager() = default;
bool EncryptionManager::decryptFile(const QString &filePath, const QString &pin,
                                    std::vector<Credential> &credentials) {
    credentials.clear();
    QFile file(filePath);
    if (!file.open(QIODevice::ReadOnly)) {
        return false;
    }
    const QByteArray magic = file.read(kMagicSize);
    if (magic.size() != kMagicSize || magic != QByteArray(kFileMagic, kMagicSize)) {
        return false;
    }
    const QByteArray salt = file.read(kSaltSize);
    const QByteArray iv = file.read(kIvSize);
    if (salt.size() != kSaltSize || iv.size() != kIvSize) {
        return false;
    }
    const QByteArray pinUtf8 = pin.toUtf8();
    unsigned char key[kKeyBytes];
    if (PKCS5_PBKDF2_HMAC(reinterpret_cast<const char *>(pinUtf8.constData()),
                          static_cast<int>(pinUtf8.size()),
                          reinterpret_cast<const unsigned char *>(salt.constData()),
                          static_cast<int>(salt.size()), kPbkdf2Iterations, EVP_sha256(), kKeyBytes,
                          key)
        != 1) {
        OPENSSL_cleanse(key, sizeof(key));
        return false;
    }
    EVP_CIPHER_CTX *ctx = EVP_CIPHER_CTX_new();
    if (!ctx) {
        OPENSSL_cleanse(key, sizeof(key));
        return false;
    }
    if (EVP_DecryptInit_ex(ctx, EVP_aes_256_cbc(), nullptr, key,
                            reinterpret_cast<const unsigned char *>(iv.constData()))
        != 1) {
        EVP_CIPHER_CTX_free(ctx);
        OPENSSL_cleanse(key, sizeof(key));
        return false;
    }
    OPENSSL_cleanse(key, sizeof(key));
    QByteArray decryptedData;
    QByteArray chunk(kReadChunk + AES_BLOCK_SIZE, '\0');
    QByteArray outBuf(kReadChunk + AES_BLOCK_SIZE, '\0');
    while (!file.atEnd()) {
        const qint64 n = file.read(chunk.data(), kReadChunk);
        if (n <= 0) {
            break;
        }
        int outLen = 0;
        if (EVP_DecryptUpdate(ctx, reinterpret_cast<unsigned char *>(outBuf.data()), &outLen,
                              reinterpret_cast<const unsigned char *>(chunk.constData()),
                              static_cast<int>(n))
            != 1) {
            EVP_CIPHER_CTX_free(ctx);
            return false;
        }
        decryptedData.append(outBuf.constData(), outLen);
    }
    int finalLen = 0;
    if (EVP_DecryptFinal_ex(ctx, reinterpret_cast<unsigned char *>(outBuf.data()), &finalLen)
        != 1) {
        EVP_CIPHER_CTX_free(ctx);
        return false;
    }
    EVP_CIPHER_CTX_free(ctx);
    decryptedData.append(outBuf.constData(), finalLen);
    QJsonParseError pe{};
    const QJsonDocument doc = QJsonDocument::fromJson(decryptedData, &pe);
    decryptedData.fill(0);
    if (pe.error != QJsonParseError::NoError || !doc.isArray()) {
        return false;
    }
    const QJsonArray array = doc.array();
    for (const QJsonValue &item : array) {
        if (!item.isObject()) {
            continue;
        }
        const QJsonObject obj = item.toObject();
        const QString url = obj.value(QStringLiteral("url")).toString();
        const QString login = obj.value(QStringLiteral("login")).toString();
        const QString password = obj.value(QStringLiteral("password")).toString();
        if (url.isEmpty()) {
            continue;
        }
        const QByteArray encryptedLogin = encryptData(login.toUtf8(), pin);
        const QByteArray encryptedPassword = encryptData(password.toUtf8(), pin);
        credentials.emplace_back(url, encryptedLogin, encryptedPassword);
    }
    return !credentials.empty();
}
QByteArray EncryptionManager::decryptData(const QByteArray &encryptedData, const QString &pin) {
    QByteArray key = generateKeyFromPin(pin);
    const QByteArray decrypted = decryptBlock(encryptedData, key);
    secureClear(key);
    return decrypted;
}
QByteArray EncryptionManager::encryptData(const QByteArray &data, const QString &pin) {
    QByteArray key = generateKeyFromPin(pin);
    const QByteArray encrypted = encryptBlock(data, key);
    secureClear(key);
    return encrypted;
}
QByteArray EncryptionManager::generateKeyFromPin(const QString &pin) {
    const QByteArray hash = QCryptographicHash::hash(pin.toUtf8(), QCryptographicHash::Sha256);
    return hash.left(KEY_SIZE);
}
QByteArray EncryptionManager::decryptBlock(const QByteArray &encryptedBlock,
                                           const QByteArray &key) {
    if (encryptedBlock.size() <= static_cast<int>(AES_BLOCK_SIZE) || key.size() != KEY_SIZE) {
        return {};
    }
    const unsigned char *iv =
        reinterpret_cast<const unsigned char *>(encryptedBlock.constData());
    const unsigned char *cipher =
        reinterpret_cast<const unsigned char *>(encryptedBlock.constData() + AES_BLOCK_SIZE);
    const int cipherLen = encryptedBlock.size() - AES_BLOCK_SIZE;
    EVP_CIPHER_CTX *ctx = EVP_CIPHER_CTX_new();
    if (!ctx) {
        return {};
    }
    QByteArray decrypted;
    decrypted.resize(encryptedBlock.size());
    int len = 0;
    int finalLen = 0;
    if (EVP_DecryptInit_ex(ctx, EVP_aes_256_cbc(), nullptr,
                           reinterpret_cast<const unsigned char *>(key.constData()), iv)
        != 1) {
        EVP_CIPHER_CTX_free(ctx);
        return {};
    }
    if (EVP_DecryptUpdate(ctx, reinterpret_cast<unsigned char *>(decrypted.data()), &len, cipher,
                          cipherLen)
        != 1) {
        EVP_CIPHER_CTX_free(ctx);
        return {};
    }
    if (EVP_DecryptFinal_ex(ctx, reinterpret_cast<unsigned char *>(decrypted.data()) + len,
                            &finalLen)
        != 1) {
        EVP_CIPHER_CTX_free(ctx);
        return {};
    }
    EVP_CIPHER_CTX_free(ctx);
    decrypted.resize(len + finalLen);
    return decrypted;
}
QByteArray EncryptionManager::encryptBlock(const QByteArray &data, const QByteArray &key) {
    if (key.size() != KEY_SIZE) {
        return {};
    }
    QByteArray iv(AES_BLOCK_SIZE, 0);
    if (RAND_bytes(reinterpret_cast<unsigned char *>(iv.data()), AES_BLOCK_SIZE) != 1) {
        return {};
    }
    EVP_CIPHER_CTX *ctx = EVP_CIPHER_CTX_new();
    if (!ctx) {
        return {};
    }
    QByteArray encrypted;
    encrypted.resize(AES_BLOCK_SIZE + data.size() + AES_BLOCK_SIZE * 2);
    memcpy(encrypted.data(), iv.constData(), AES_BLOCK_SIZE);
    int len = 0;
    int finalLen = 0;
    if (EVP_EncryptInit_ex(ctx, EVP_aes_256_cbc(), nullptr,
                           reinterpret_cast<const unsigned char *>(key.constData()),
                           reinterpret_cast<const unsigned char *>(iv.constData()))
        != 1) {
        EVP_CIPHER_CTX_free(ctx);
        return {};
    }
    if (EVP_EncryptUpdate(ctx, reinterpret_cast<unsigned char *>(encrypted.data()) + AES_BLOCK_SIZE,
                          &len, reinterpret_cast<const unsigned char *>(data.constData()),
                          static_cast<int>(data.size()))
        != 1) {
        EVP_CIPHER_CTX_free(ctx);
        return {};
    }
    if (EVP_EncryptFinal_ex(ctx,
                            reinterpret_cast<unsigned char *>(encrypted.data()) + AES_BLOCK_SIZE + len,
                            &finalLen)
        != 1) {
        EVP_CIPHER_CTX_free(ctx);
        return {};
    }
    EVP_CIPHER_CTX_free(ctx);
    encrypted.resize(AES_BLOCK_SIZE + len + finalLen);
    return encrypted;
}
void EncryptionManager::secureClear(QByteArray &data) {
    data.fill(0);
    data.clear();
}
