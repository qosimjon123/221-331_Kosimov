#ifndef ENCRYPTIONMANAGER_H
#define ENCRYPTIONMANAGER_H
#include <QString>
#include <QByteArray>
#include <QJsonArray>
#include <QJsonObject>
#include <vector>
#include "credential.h"
class EncryptionManager {
public:
    /** Итерации PBKDF2 для ключа файла (должно совпадать с tools/encrypt_vault.py). */
    static constexpr int kPbkdf2Iterations = 100000;
    EncryptionManager();
    ~EncryptionManager();
    
    
    bool decryptFile(const QString& filePath, const QString& pin, std::vector<Credential>& credentials);
    
    
    QByteArray decryptData(const QByteArray& encryptedData, const QString& pin);
    
    
    QByteArray encryptData(const QByteArray& data, const QString& pin);
    
    
    QByteArray generateKeyFromPin(const QString& pin);
    
private:
    
    QByteArray decryptBlock(const QByteArray& encryptedBlock, const QByteArray& key);
    
    
    QByteArray encryptBlock(const QByteArray& data, const QByteArray& key);
    
    
    void secureClear(QByteArray& data);
    
    static const int AES_BLOCK_SIZE = 16;
    static const int KEY_SIZE = 32; 
};
#endif 
