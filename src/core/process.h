#pragma once
#include <windows.h>
#include <cstdint>

namespace core {
    HANDLE   OpenGameProcess(DWORD pid);
    uint32_t GetModuleBase(HANDLE hProcess, const char* moduleName);
    HWND     FindGameWindow();
}
