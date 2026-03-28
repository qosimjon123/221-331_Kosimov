#include "memoryprotection.h"
#include <QApplication>
#include <QClipboard>
#include <QMimeData>
#include <QTimer>
#include <string.h>
const QString MemoryProtection::MASK_SYMBOL = "•";
MemoryProtection::MemoryProtection() {
}
MemoryProtection::~MemoryProtection() {
    secureCleanup();
}
QString MemoryProtection::decryptLogin(const Credential& credential, const QString& pin) {
    
    
    QByteArray decrypted = credential.encryptedLogin; 
    
    QString result = QString::fromUtf8(decrypted);
    trackSensitiveData(decrypted);
    
    return result;
}
QString MemoryProtection::decryptPassword(const Credential& credential, const QString& pin) {
    
    
    QByteArray decrypted = credential.encryptedPassword; 
    
    QString result = QString::fromUtf8(decrypted);
    trackSensitiveData(decrypted);
    
    return result;
}
bool MemoryProtection::copyToClipboard(const QString& text) {
    QClipboard* clipboard = QApplication::clipboard();
    if (!clipboard) {
        return false;
    }
    
    
    clipboard->setText(text);
    
    
    QTimer::singleShot(30000, QApplication::instance(),
                       []() {
                           QClipboard *cb = QApplication::clipboard();
                           if (cb) {
                               cb->clear();
                           }
                       });
    
    return true;
}
void MemoryProtection::clearClipboard() {
    QClipboard* clipboard = QApplication::clipboard();
    if (clipboard) {
        clipboard->clear();
    }
}
QString MemoryProtection::maskData(const QString& data) {
    if (data.isEmpty()) {
        return "";
    }
    
    QString masked;
    for (int i = 0; i < data.length(); ++i) {
        masked += MASK_SYMBOL;
    }
    
    return masked;
}
void MemoryProtection::secureCleanup() {
    
    for (auto& data : sensitiveData) {
        secureFree(data);
    }
    sensitiveData.clear();
    
    
    clearClipboard();
}
void MemoryProtection::trackSensitiveData(const QByteArray& data) {
    if (!data.isEmpty()) {
        sensitiveData.push_back(data);
    }
}
void MemoryProtection::secureFree(QByteArray& data) {
    
    data.fill(0);
    data.clear();
}
