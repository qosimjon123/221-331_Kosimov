#include "encryptionmanager.h"
#include <QFile>
#include <QJsonDocument>
#include <QCryptographicHash>
#include <openssl/evp.h>
#include <openssl/aes.h>
#include <openssl/rand.h>
#include <openssl/err.h>
EncryptionManager::EncryptionManager() {
    OpenSSL_add_all_algorithms();
}
EncryptionManager::~EncryptionManager() {
    EVP_cleanup();
}
bool EncryptionManager::decryptFile(const QString& filePath, const QString& pin, std::vector<Credential>& credentials) {
    QFile file(filePath);
    if (!file.open(QIODevice::ReadOnly)) {
        return false;
    }
    
    QByteArray key = generateKeyFromPin(pin);
    if (key.size() != KEY_SIZE) {
        secureClear(key);
        return false;
    }
    
    QByteArray decryptedData;
    QByteArray buffer;
    
    
    while (!file.atEnd()) {
        buffer = file.read(AES_BLOCK_SIZE * 1024); 
        if (buffer.isEmpty()) break;
        
        QByteArray decryptedBlock = decryptBlock(buffer, key);
        if (decryptedBlock.isEmpty()) {
            secureClear(key);
            secureClear(decryptedData);
            return false;
        }
        
        decryptedData.append(decryptedBlock);
    }
    
    secureClear(key);
    file.close();
    
    
    QJsonParseError error;
    QJsonDocument doc = QJsonDocument::fromJson(decryptedData, &error);
    
    secureClear(decryptedData);
    
    if (error.error != QJsonParseError::NoError) {
        return false;
    }
    
    QJsonArray array = doc.array();
    credentials.clear();
    
    for (const auto& item : array) {
        QJsonObject obj = item.toObject();
        QString url = obj["url"].toString();
        QString login = obj["login"].toString();
        QString password = obj["password"].toString();
        
        
        QByteArray encryptedLogin = encryptData(login.toUtf8(), pin);
        QByteArray encryptedPassword = encryptData(password.toUtf8(), pin);
        
        credentials.emplace_back(url, encryptedLogin, encryptedPassword);
    }
    
    return true;
}
QByteArray EncryptionManager::decryptData(const QByteArray& encryptedData, const QString& pin) {
    QByteArray key = generateKeyFromPin(pin);
    QByteArray decrypted = decryptBlock(encryptedData, key);
    secureClear(key);
    return decrypted;
}
QByteArray EncryptionManager::encryptData(const QByteArray& data, const QString& pin) {
    QByteArray key = generateKeyFromPin(pin);
    QByteArray encrypted = encryptBlock(data, key);
    secureClear(key);
    return encrypted;
}
QByteArray EncryptionManager::generateKeyFromPin(const QString& pin) {
    
    QByteArray hash = QCryptographicHash::hash(pin.toUtf8(), QCryptographicHash::Sha256);
    return hash.left(KEY_SIZE);
}
QByteArray EncryptionManager::decryptBlock(const QByteArray& encryptedBlock, const QByteArray& key) {
    EVP_CIPHER_CTX* ctx = EVP_CIPHER_CTX_new();
    if (!ctx) return QByteArray();
    
    
    if (encryptedBlock.size() < AES_BLOCK_SIZE) {
        EVP_CIPHER_CTX_free(ctx);
        return QByteArray();
    }
    
    QByteArray iv = encryptedBlock.left(AES_BLOCK_SIZE);
    QByteArray ciphertext = encryptedBlock.mid(AES_BLOCK_SIZE);
    
    if (EVP_DecryptInit_ex(ctx, EVP_aes_256_cbc(), NULL, 
                          (const unsigned char*)key.constData(), 
                          (const unsigned char*)iv.constData()) != 1) {
        EVP_CIPHER_CTX_free(ctx);
        return QByteArray();
    }
    
    QByteArray decrypted;
    decrypted.resize(ciphertext.size() + AES_BLOCK_SIZE);
    
    int len;
    if (EVP_DecryptUpdate(ctx, (unsigned char*)decrypted.data(), &len,
                         (const unsigned char*)ciphertext.constData(), 
                         ciphertext.size()) != 1) {
        EVP_CIPHER_CTX_free(ctx);
        return QByteArray();
    }
    
    int finalLen;
    if (EVP_DecryptFinal_ex(ctx, (unsigned char*)decrypted.data() + len, &finalLen) != 1) {
        EVP_CIPHER_CTX_free(ctx);
        return QByteArray();
    }
    
    EVP_CIPHER_CTX_free(ctx);
    decrypted.resize(len + finalLen);
    
    return decrypted;
}
QByteArray EncryptionManager::encryptBlock(const QByteArray& data, const QByteArray& key) {
    EVP_CIPHER_CTX* ctx = EVP_CIPHER_CTX_new();
    if (!ctx) return QByteArray();
    
    
    QByteArray iv(AES_BLOCK_SIZE, 0);
    if (RAND_bytes((unsigned char*)iv.data(), AES_BLOCK_SIZE) != 1) {
        EVP_CIPHER_CTX_free(ctx);
        return QByteArray();
    }
    
    if (EVP_EncryptInit_ex(ctx, EVP_aes_256_cbc(), NULL, 
                          (const unsigned char*)key.constData(), 
                          (const unsigned char*)iv.constData()) != 1) {
        EVP_CIPHER_CTX_free(ctx);
        return QByteArray();
    }
    
    QByteArray encrypted;
    encrypted.resize(data.size() + AES_BLOCK_SIZE * 2);
    
    
    encrypted = iv;
    
    int len;
    if (EVP_EncryptUpdate(ctx, (unsigned char*)encrypted.data() + iv.size(), &len,
                         (const unsigned char*)data.constData(), data.size()) != 1) {
        EVP_CIPHER_CTX_free(ctx);
        return QByteArray();
    }
    
    int finalLen;
    if (EVP_EncryptFinal_ex(ctx, (unsigned char*)encrypted.data() + iv.size() + len, &finalLen) != 1) {
        EVP_CIPHER_CTX_free(ctx);
        return QByteArray();
    }
    
    EVP_CIPHER_CTX_free(ctx);
    encrypted.resize(iv.size() + len + finalLen);
    
    return encrypted;
}
void EncryptionManager::secureClear(QByteArray& data) {
    data.fill(0);
    data.clear();
}
