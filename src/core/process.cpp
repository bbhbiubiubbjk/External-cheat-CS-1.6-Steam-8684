#include "process.h"
#include <TlHelp32.h>

namespace core {

    HANDLE OpenGameProcess(DWORD pid) {
        return OpenProcess(PROCESS_VM_READ | PROCESS_VM_WRITE | PROCESS_VM_OPERATION |
                           PROCESS_QUERY_INFORMATION, FALSE, pid);
    }

    uint32_t GetModuleBase(HANDLE hProcess, const char* moduleName) {
        HANDLE snap = CreateToolhelp32Snapshot(TH32CS_SNAPMODULE | TH32CS_SNAPMODULE32, GetProcessId(hProcess));
        if (snap == INVALID_HANDLE_VALUE) return 0;
        MODULEENTRY32 me{}; me.dwSize = sizeof(me);
        uint32_t result = 0;
        if (Module32First(snap, &me)) {
            do {
                if (_stricmp(me.szModule, moduleName) == 0) {
                    result = (uint32_t)(uintptr_t)me.modBaseAddr;
                    break;
                }
            } while (Module32Next(snap, &me));
        }
        CloseHandle(snap);
        return result;
    }

    HWND FindGameWindow() {
        HWND hwnd = FindWindowA(NULL, "Counter-Strike");
        if (!hwnd) hwnd = FindWindowA("Valve001", NULL);
        return hwnd;
    }
}