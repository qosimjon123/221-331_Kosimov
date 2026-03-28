#include <iostream>
#include <windows.h>
#include <tlhelp32.h>
#include <string>

class Debugger {
public:
    Debugger() : processHandle(nullptr), debugEventLoop(false) {}
    
    ~Debugger() {
        if (processHandle) {
            DebugActiveProcessStop(GetProcessId(processHandle));
            CloseHandle(processHandle);
        }
    }
    
    bool attachToProcess(DWORD processId) {
        processHandle = OpenProcess(PROCESS_ALL_ACCESS, FALSE, processId);
        if (!processHandle) {
            std::cerr << "Failed to open process. Error: " << GetLastError() << std::endl;
            return false;
        }
        
        if (!DebugActiveProcess(processId)) {
            std::cerr << "Failed to attach to process. Error: " << GetLastError() << std::endl;
            CloseHandle(processHandle);
            processHandle = nullptr;
            return false;
        }
        
        std::cout << "Successfully attached to process ID: " << processId << std::endl;
        return true;
    }
    
    void startDebugLoop() {
        debugEventLoop = true;
        DEBUG_EVENT debugEvent;
        
        std::cout << "Starting debug event loop..." << std::endl;
        
        while (debugEventLoop) {
            DWORD continueStatus = DBG_CONTINUE;
            
            if (WaitForDebugEvent(&debugEvent, INFINITE)) {
                switch (debugEvent.dwDebugEventCode) {
                    case CREATE_PROCESS_DEBUG_EVENT:
                        std::cout << "Process created" << std::endl;
                        break;
                        
                    case EXIT_PROCESS_DEBUG_EVENT:
                        std::cout << "Process exited with code: " << debugEvent.u.ExitProcess.dwExitCode << std::endl;
                        debugEventLoop = false;
                        break;
                        
                    case LOAD_DLL_DEBUG_EVENT:
                        std::cout << "DLL loaded" << std::endl;
                        break;
                        
                    case UNLOAD_DLL_DEBUG_EVENT:
                        std::cout << "DLL unloaded" << std::endl;
                        break;
                        
                    case EXCEPTION_DEBUG_EVENT:
                        std::cout << "Exception occurred: " << debugEvent.u.Exception.ExceptionRecord.ExceptionCode << std::endl;
                        
                        // Проверяем на подозрительные действия
                        if (debugEvent.u.Exception.ExceptionRecord.ExceptionCode == EXCEPTION_BREAKPOINT) {
                            std::cout << "Breakpoint detected - possible tampering attempt!" << std::endl;
                            handleSuspiciousActivity();
                        }
                        break;
                        
                    case OUTPUT_DEBUG_STRING_EVENT:
                        std::cout << "Debug string output" << std::endl;
                        break;
                        
                    case RIP_EVENT:
                        std::cout << "RIP event" << std::endl;
                        break;
                }
                
                ContinueDebugEvent(debugEvent.dwProcessId, debugEvent.dwThreadId, continueStatus);
            }
        }
    }
    
    void handleSuspiciousActivity() {
        std::cout << "\n=== ВНИМАНИЕ: ПОДОЗРИТЕЛЬНАЯ АКТИВНОСТЬ ОБНАРУЖЕНА ===" << std::endl;
        std::cout << "Обнаружена попытка анализа или модификации приложения!" << std::endl;
        std::cout << "Рекомендуется немедленно прекратить использование приложения." << std::endl;
        std::cout << "========================================================\n" << std::endl;
        
        // Здесь можно добавить дополнительные действия по защите
        // Например, завершение целевого процесса
        // TerminateProcess(processHandle, 1);
    }

private:
    HANDLE processHandle;
    bool debugEventLoop;
};

DWORD findProcessByName(const std::string& processName) {
    HANDLE hSnapshot = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0);
    if (hSnapshot == INVALID_HANDLE_VALUE) {
        return 0;
    }
    
    PROCESSENTRY32 pe32;
    pe32.dwSize = sizeof(PROCESSENTRY32);
    
    if (Process32First(hSnapshot, &pe32)) {
        do {
            std::string currentProcessName = "";
            for (int i = 0; i < MAX_PATH && pe32.szExeFile[i] != '\0'; i++) {
                currentProcessName += static_cast<char>(pe32.szExeFile[i]);
            }
            
            if (currentProcessName.find(processName) != std::string::npos) {
                CloseHandle(hSnapshot);
                return pe32.th32ProcessID;
            }
        } while (Process32Next(hSnapshot, &pe32));
    }
    
    CloseHandle(hSnapshot);
    return 0;
}

bool launchProcess(const std::string& executablePath, PROCESS_INFORMATION& pi) {
    STARTUPINFOA si;
    ZeroMemory(&si, sizeof(si));
    si.cb = sizeof(si);
    ZeroMemory(&pi, sizeof(pi));
    
    // Создаем процесс в приостановленном состоянии
    if (!CreateProcessA(
        NULL,                   // Имя модуля
        const_cast<char*>(executablePath.c_str()), // Командная строка
        NULL,                   // Дескриптор безопасности процесса
        NULL,                   // Дескриптор безопасности потока
        FALSE,                  // Флаг наследования дескриптора
        CREATE_SUSPENDED,       // Флаги создания
        NULL,                   // Среда
        NULL,                   // Текущий каталог
        &si,                    // Информация о запуске
        &pi                     // Информация о процессе
    )) {
        std::cerr << "Failed to create process. Error: " << GetLastError() << std::endl;
        return false;
    }
    
    std::cout << "Process created successfully. Process ID: " << pi.dwProcessId << std::endl;
    
    // Возобновляем основной поток
    ResumeThread(pi.hThread);
    
    return true;
}

int main() {
    std::cout << "=== Password Manager Protector ===" << std::endl;
    std::cout << "Запуск защиты менеджера паролей..." << std::endl;
    
    PROCESS_INFORMATION pi;
    std::string targetProcess = "LR1_PassManager.exe";
    
    // Запускаем целевой процесс
    if (!launchProcess(targetProcess, pi)) {
        std::cerr << "Failed to launch target process: " << targetProcess << std::endl;
        return 1;
    }
    
    // Ждем немного, чтобы процесс успел запуститься
    Sleep(1000);
    
    Debugger debugger;
    
    // Присоединяемся к процессу для отладки
    if (debugger.attachToProcess(pi.dwProcessId)) {
        // Запускаем цикл обработки отладочных событий
        debugger.startDebugLoop();
    } else {
        std::cerr << "Failed to attach debugger to process" << std::endl;
        TerminateProcess(pi.hProcess, 1);
    }
    
    // Очистка
    if (pi.hProcess) CloseHandle(pi.hProcess);
    if (pi.hThread) CloseHandle(pi.hThread);
    
    std::cout << "Protector finished." << std::endl;
    return 0;
}
