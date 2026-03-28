#include "integritycheck.h"
#include <QCryptographicHash>
#include <QMessageBox>
#include <QDebug>
#ifdef _WIN32
#include <windows.h>
#include <psapi.h>
#include <winnt.h>
#endif
IntegrityCheck::IntegrityCheck() : hashSet(false) {
}
IntegrityCheck::~IntegrityCheck() {
}
bool IntegrityCheck::checkCodeIntegrity() {
    if (!hashSet) {
        
        referenceHash = getCurrentHash();
        hashSet = true;
        return true;
    }
    
    QByteArray currentHash = getCurrentHash();
    if (currentHash.isEmpty()) {
        return false;
    }
    
    if (currentHash != referenceHash) {
        QMessageBox::critical(nullptr, "Нарушение целостности", 
                           "Обнаружено изменение исполняемого файла!\n"
                           "Приложение было модифицировано или повреждено.\n"
                           "Для безопасности работа прекращена.");
        return false;
    }
    
    return true;
}
QByteArray IntegrityCheck::calculateCodeHash() {
#ifdef _WIN32
    DWORD_PTR baseAddress;
    DWORD size;
    
    if (!getTextSegmentInfo(baseAddress, size)) {
        return QByteArray();
    }
    
    return calculateSHA256((const void*)baseAddress, size);
#else
    return QByteArray();
#endif
}
void IntegrityCheck::setReferenceHash(const QByteArray& hash) {
    referenceHash = hash;
    hashSet = true;
}
QByteArray IntegrityCheck::getCurrentHash() {
    return calculateCodeHash();
}
bool IntegrityCheck::getTextSegmentInfo(DWORD_PTR& baseAddress, DWORD& size) {
#ifdef _WIN32
    HANDLE hProcess = GetCurrentProcess();
    
    
    HMODULE hModule = NULL;
    DWORD cbNeeded = 0;
    
    if (!EnumProcessModules(hProcess, &hModule, sizeof(hModule), &cbNeeded)) {
        return false;
    }
    
    MODULEINFO moduleInfo;
    if (!GetModuleInformation(hProcess, hModule, &moduleInfo, sizeof(moduleInfo))) {
        return false;
    }
    
    DWORD_PTR textBase = 0;
    DWORD textSize = 0;
    
    if (!parsePEHeaders((DWORD_PTR)moduleInfo.lpBaseOfDll, textBase, textSize)) {
        return false;
    }
    
    baseAddress = textBase;
    size = textSize;
    
    return true;
#else
    return false;
#endif
}
QByteArray IntegrityCheck::calculateSHA256(const void* data, size_t size) {
    QCryptographicHash hash(QCryptographicHash::Sha256);
    hash.addData((const char*)data, static_cast<int>(size));
    return hash.result();
}
bool IntegrityCheck::parsePEHeaders(DWORD_PTR baseAddress, DWORD_PTR& textBase, DWORD& textSize) {
#ifdef _WIN32
    
    PIMAGE_DOS_HEADER dosHeader = (PIMAGE_DOS_HEADER)baseAddress;
    if (dosHeader->e_magic != IMAGE_DOS_SIGNATURE) {
        return false;
    }
    
    
    PIMAGE_NT_HEADERS ntHeaders = (PIMAGE_NT_HEADERS)(baseAddress + dosHeader->e_lfanew);
    if (ntHeaders->Signature != IMAGE_NT_SIGNATURE) {
        return false;
    }
    
    
    PIMAGE_OPTIONAL_HEADER optionalHeader = &ntHeaders->OptionalHeader;
    
    
    PIMAGE_SECTION_HEADER sections = IMAGE_FIRST_SECTION(ntHeaders);
    
    
    for (int i = 0; i < ntHeaders->FileHeader.NumberOfSections; i++) {
        char sectionName[9] = {0};
        memcpy(sectionName, sections[i].Name, 8);
        
        if (strcmp(sectionName, ".text") == 0) {
            textBase = baseAddress + sections[i].VirtualAddress;
            textSize = sections[i].SizeOfRawData;
            return true;
        }
    }
    
    
    textBase = baseAddress + optionalHeader->BaseOfCode;
    textSize = optionalHeader->SizeOfCode;
    
    return true;
#else
    return false;
#endif
}
