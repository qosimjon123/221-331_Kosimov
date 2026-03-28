#ifndef INTEGRITYCHECK_H
#define INTEGRITYCHECK_H
#include <QString>
#include <QByteArray>
#ifdef _WIN32
#include <windows.h>
#endif
class IntegrityCheck {
public:
    IntegrityCheck();
    ~IntegrityCheck();
    
    
    bool checkCodeIntegrity();
    
    
    QByteArray calculateCodeHash();
    
    
    void setReferenceHash(const QByteArray& hash);
    
    
    QByteArray getCurrentHash();
    
private:
    QByteArray referenceHash;
    bool hashSet;
    
    
    bool getTextSegmentInfo(DWORD_PTR& baseAddress, DWORD& size);
    
    
    QByteArray calculateSHA256(const void* data, size_t size);
    
    
    bool parsePEHeaders(DWORD_PTR baseAddress, DWORD_PTR& textBase, DWORD& textSize);
};
#endif 
