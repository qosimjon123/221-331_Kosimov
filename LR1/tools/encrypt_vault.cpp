#include <iostream>
#include <fstream>
#include <string>
#include <vector>
#include <openssl/evp.h>
#include <openssl/rand.h>
#include <openssl/sha.h>
#include <QCoreApplication>
#include <QJsonDocument>
#include <QJsonArray>
#include <QJsonObject>
#include <QFile>
#include <QCryptographicHash>

struct VaultHeader {
    char magic[4];     // "PM1\0"
    uint8_t salt[32];  // Соль для PBKDF2
    uint8_t iv[16];    // IV для AES-256-CBC
};

class VaultEncryptor {
public:
    static bool encryptVault(const QString& jsonPath, const QString& outputPath, const QString& pin) {
        // Читаем JSON файл
        QFile jsonFile(jsonPath);
        if (!jsonFile.open(QIODevice::ReadOnly)) {
            std::cerr << "Error: Cannot open JSON file: " << jsonPath.toStdString() << std::endl;
            return false;
        }
        
        QByteArray jsonData = jsonFile.readAll();
        jsonFile.close();
        
        // Создаем заголовок
        VaultHeader header;
        memcpy(header.magic, "PM1\0", 4);
        
        // Генерируем случайную соль
        if (RAND_bytes(header.salt, sizeof(header.salt)) != 1) {
            std::cerr << "Error: Failed to generate salt" << std::endl;
            return false;
        }
        
        // Генерируем случайный IV
        if (RAND_bytes(header.iv, sizeof(header.iv)) != 1) {
            std::cerr << "Error: Failed to generate IV" << std::endl;
            return false;
        }
        
        // Генерируем ключ из PIN и соли через PBKDF2
        QByteArray key = deriveKeyFromPin(pin, QByteArray((char*)header.salt, sizeof(header.salt)));
        
        // Шифруем данные
        QByteArray encryptedData = encryptAES256(jsonData, key, QByteArray((char*)header.iv, sizeof(header.iv)));
        
        if (encryptedData.isEmpty()) {
            std::cerr << "Error: Failed to encrypt data" << std::endl;
            return false;
        }
        
        // Записываем зашифрованный файл
        QFile outFile(outputPath);
        if (!outFile.open(QIODevice::WriteOnly)) {
            std::cerr << "Error: Cannot create output file: " << outputPath.toStdString() << std::endl;
            return false;
        }
        
        // Записываем заголовок
        outFile.write((char*)&header, sizeof(header));
        
        // Записываем зашифрованные данные
        outFile.write(encryptedData);
        
        outFile.close();
        
        std::cout << "Vault encrypted successfully!" << std::endl;
        std::cout << "Input: " << jsonPath.toStdString() << std::endl;
        std::cout << "Output: " << outputPath.toStdString() << std::endl;
        std::cout << "PIN: " << pin.toStdString() << std::endl;
        
        return true;
    }
    
    static bool createSampleJSON(const QString& path) {
        QJsonArray credentials;
        
        // Добавляем тестовые данные
        credentials.append(createCredential("github.com", "developer1", "SecurePass123!"));
        credentials.append(createCredential("google.com", "user@gmail.com", "GooglePass456@"));
        credentials.append(createCredential("facebook.com", "social_user", "FBpass789#"));
        credentials.append(createCredential("linkedin.com", "professional", "LinkedIn321$"));
        credentials.append(createCredential("twitter.com", "tweet_user", "TwitterPass654%"));
        credentials.append(createCredential("instagram.com", "photo_lover", "InstaPass987^"));
        credentials.append(createCredential("youtube.com", "content_creator", "YouTubePass147*"));
        credentials.append(createCredential("reddit.com", "reddit_user", "RedditPass258&"));
        credentials.append(createCredential("stackoverflow.com", "programmer", "StackPass369("));
        credentials.append(createCredential("netflix.com", "movie_watcher", "NetflixPass741)"));
        credentials.append(createCredential("amazon.com", "shopper", "AmazonPass852+"));
        credentials.append(createCredential("dropbox.com", "cloud_user", "DropboxPass963-"));
        
        QJsonDocument doc(credentials);
        
        QFile file(path);
        if (!file.open(QIODevice::WriteOnly)) {
            std::cerr << "Error: Cannot create sample JSON file: " << path.toStdString() << std::endl;
            return false;
        }
        
        file.write(doc.toJson());
        file.close();
        
        std::cout << "Sample JSON created: " << path.toStdString() << std::endl;
        return true;
    }

private:
    static QJsonObject createCredential(const QString& url, const QString& login, const QString& password) {
        QJsonObject obj;
        obj["url"] = url;
        obj["login"] = login;
        obj["password"] = password;
        return obj;
    }
    
    static QByteArray deriveKeyFromPin(const QString& pin, const QByteArray& salt) {
        // Используем PBKDF2 с 10000 итераций
        QByteArray pinBytes = pin.toUtf8();
        QByteArray key(32, 0); // 256 бит
        
        PKCS5_PBKDF2_HMAC(
            pinBytes.constData(),
            pinBytes.length(),
            (const unsigned char*)salt.constData(),
            salt.length(),
            10000,
            EVP_sha256(),
            key.size(),
            (unsigned char*)key.data()
        );
        
        return key;
    }
    
    static QByteArray encryptAES256(const QByteArray& data, const QByteArray& key, const QByteArray& iv) {
        EVP_CIPHER_CTX* ctx = EVP_CIPHER_CTX_new();
        if (!ctx) return QByteArray();
        
        if (EVP_EncryptInit_ex(ctx, EVP_aes_256_cbc(), NULL,
                              (const unsigned char*)key.constData(),
                              (const unsigned char*)iv.constData()) != 1) {
            EVP_CIPHER_CTX_free(ctx);
            return QByteArray();
        }
        
        QByteArray encrypted;
        encrypted.resize(data.size() + EVP_MAX_BLOCK_LENGTH);
        
        int len;
        if (EVP_EncryptUpdate(ctx, (unsigned char*)encrypted.data(), &len,
                             (const unsigned char*)data.constData(), data.size()) != 1) {
            EVP_CIPHER_CTX_free(ctx);
            return QByteArray();
        }
        
        int finalLen;
        if (EVP_EncryptFinal_ex(ctx, (unsigned char*)encrypted.data() + len, &finalLen) != 1) {
            EVP_CIPHER_CTX_free(ctx);
            return QByteArray();
        }
        
        EVP_CIPHER_CTX_free(ctx);
        encrypted.resize(len + finalLen);
        
        return encrypted;
    }
};

int main(int argc, char *argv[]) {
    QCoreApplication app(argc, argv);
    
    // Инициализация OpenSSL
    OpenSSL_add_all_algorithms();
    
    QString pin = "123456"; // PIN по умолчанию
    QString jsonPath = "data/credentials.json";
    QString outputPath = "data/credentials.json.enc";
    
    // Проверяем аргументы командной строки
    for (int i = 1; i < argc; i++) {
        QString arg = argv[i];
        if (arg == "--pin" && i + 1 < argc) {
            pin = argv[++i];
        } else if (arg == "--help" || arg == "-h") {
            std::cout << "Usage: encrypt_vault [options]" << std::endl;
            std::cout << "Options:" << std::endl;
            std::cout << "  --pin PIN     Set PIN code (default: 123456)" << std::endl;
            std::cout << "  --help, -h    Show this help" << std::endl;
            return 0;
        }
    }
    
    std::cout << "=== Password Manager Vault Encryptor ===" << std::endl;
    std::cout << "PIN: " << pin.toStdString() << std::endl << std::endl;
    
    // Создаем директорию data если не существует
    QDir().mkpath("data");
    
    // Создаем пример JSON файла если не существует
    if (!QFile::exists(jsonPath)) {
        std::cout << "Creating sample JSON file..." << std::endl;
        if (!VaultEncryptor::createSampleJSON(jsonPath)) {
            return 1;
        }
    }
    
    // Шифруем хранилище
    if (!VaultEncryptor::encryptVault(jsonPath, outputPath, pin)) {
        std::cerr << "Failed to encrypt vault!" << std::endl;
        return 1;
    }
    
    // Удаляем исходный JSON файл
    QFile::remove(jsonPath);
    
    EVP_cleanup();
    return 0;
}
