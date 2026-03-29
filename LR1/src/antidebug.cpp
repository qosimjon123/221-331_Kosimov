#include "antidebug.h"
#include <QMessageBox>
#include <QDebug>
#ifdef _WIN32
#include <windows.h>
#include <winternl.h>
#include <tlhelp32.h>
#endif
AntiDebug::AntiDebug() : debugDetected(false) {
}
AntiDebug::~AntiDebug() {
}
bool AntiDebug::isDebuggerPresent() {
    return checkWindowsDebugger() || checkDebugHeuristics();
}
void AntiDebug::showDebugWarning() {
    QMessageBox::warning(nullptr, "Предупреждение безопасности", 
                       "Обнаружена попытка отладки приложения!\n"
                       "Для обеспечения безопасности ввод PIN-кода заблокирован.\n"
                       "Закройте отладчик и перезапустите приложение.");
    debugDetected = true;
}
bool AntiDebug::performDebugCheck()
{
#if defined(LR1_SKIP_ANTIDEBUG)
    return true;
#else
    if (isDebuggerPresent()) {
        showDebugWarning();
        return false;
    }
    return true;
#endif
}
bool AntiDebug::checkWindowsDebugger() {
#ifdef _WIN32
    
    if (IsDebuggerPresent()) {
        return true;
    }
    
    
    BOOL isRemoteDebuggerPresent = FALSE;
    if (CheckRemoteDebuggerPresent(GetCurrentProcess(), &isRemoteDebuggerPresent) && isRemoteDebuggerPresent) {
        return true;
    }
    
    
    typedef NTSTATUS (NTAPI *pNtQueryInformationProcess)(
        HANDLE ProcessHandle,
        PROCESSINFOCLASS ProcessInformationClass,
        PVOID ProcessInformation,
        ULONG ProcessInformationLength,
        PULONG ReturnLength
    );
    
    HMODULE hNtDll = GetModuleHandle(L"ntdll.dll");
    if (hNtDll) {
        pNtQueryInformationProcess NtQueryInfoProcess = 
            (pNtQueryInformationProcess)GetProcAddress(hNtDll, "NtQueryInformationProcess");
        
        if (NtQueryInfoProcess) {
            DWORD processInfo = 0;
            if (NtQueryInfoProcess(GetCurrentProcess(), ProcessDebugPort, 
                                  &processInfo, sizeof(processInfo), NULL) == 0) {
                if (processInfo != 0) {
                    return true;
                }
            }
        }
    }
    
    
    CONTEXT context = {0};
    context.ContextFlags = CONTEXT_DEBUG_REGISTERS;
    
    if (GetThreadContext(GetCurrentThread(), &context)) {
        if (context.Dr0 != 0 || context.Dr1 != 0 || context.Dr2 != 0 || context.Dr3 != 0) {
            return true;
        }
    }
#endif
    
    return false;
}
bool AntiDebug::checkDebugHeuristics() {
#ifdef _WIN32
    
    DWORD start = GetTickCount();
    Sleep(10); 
    DWORD end = GetTickCount();
    
    if (end - start > 15) { 
        return true;
    }
    
    
    HANDLE hSnapshot = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0);
    if (hSnapshot != INVALID_HANDLE_VALUE) {
        PROCESSENTRY32 pe32;
        pe32.dwSize = sizeof(PROCESSENTRY32);
        
        if (Process32First(hSnapshot, &pe32)) {
            do {
                QString processName = QString::fromWCharArray(pe32.szExeFile);
                if (processName.contains("ollydbg", Qt::CaseInsensitive) ||
                    processName.contains("x64dbg", Qt::CaseInsensitive) ||
                    processName.contains("windbg", Qt::CaseInsensitive) ||
                    processName.contains("ida", Qt::CaseInsensitive) ||
                    processName.contains("debugger", Qt::CaseInsensitive)) {
                    CloseHandle(hSnapshot);
                    return true;
                }
            } while (Process32Next(hSnapshot, &pe32));
        }
        CloseHandle(hSnapshot);
    }
#endif
    
    return false;
}
