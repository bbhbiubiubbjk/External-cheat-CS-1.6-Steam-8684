#pragma once
#include <cstdint>
#include <windows.h>

namespace core {
    HANDLE GetHandle();
    void   SetHandle(HANDLE h);

    template <typename T>
    bool ReadMemory(uint32_t address, T& value) {
        value = T{};
        HANDLE process = GetHandle();
        if (!address || !process) return false;

        SIZE_T bytesRead = 0;
        if (!ReadProcessMemory(process, reinterpret_cast<LPCVOID>(static_cast<uintptr_t>(address)),
                               &value, sizeof(T), &bytesRead) || bytesRead != sizeof(T)) {
            value = T{};
            return false;
        }
        return true;
    }

    template <typename T>
    T ReadMemory(uint32_t address) {
        T value = {};
        ReadMemory(address, value);
        return value;
    }

    template <typename T>
    bool WriteMemory(uint32_t address, T value) {
        HANDLE process = GetHandle();
        if (!address || !process) return false;
        SIZE_T written = 0;
        return WriteProcessMemory(process, reinterpret_cast<LPVOID>(static_cast<uintptr_t>(address)),
                                  &value, sizeof(T), &written)
            && written == sizeof(T);
    }
}
