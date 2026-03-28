#ifndef ANTIDEBUG_H
#define ANTIDEBUG_H
#include <QString>
#ifdef _WIN32
#include <windows.h>
#endif
class AntiDebug {
public:
    AntiDebug();
    ~AntiDebug();
    
    
    bool isDebuggerPresent();
    
    
    void showDebugWarning();
    
    
    void performDebugCheck();
    
private:
    bool debugDetected;
    
    
    bool checkWindowsDebugger();
    
    
    bool checkDebugHeuristics();
};
#endif 
