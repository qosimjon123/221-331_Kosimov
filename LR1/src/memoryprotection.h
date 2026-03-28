#ifndef MEMORYPROTECTION_H
#define MEMORYPROTECTION_H
#include <QString>
#include <QByteArray>
#include <vector>
#include "credential.h"
class MemoryProtection {
public:
    MemoryProtection();
    ~MemoryProtection();
    
    
    QString decryptLogin(const Credential& credential, const QString& pin);
    
    
    QString decryptPassword(const Credential& credential, const QString& pin);
    
    
    bool copyToClipboard(const QString& text);
    
    
    void clearClipboard();
    
    
    QString maskData(const QString& data);
    
    
    void secureCleanup();
    
private:
    std::vector<QByteArray> sensitiveData;
    
    
    void trackSensitiveData(const QByteArray& data);
    
    
    void secureFree(QByteArray& data);
    
    static const QString MASK_SYMBOL;
};
#endif 
