#pragma once
#include <windows.h>
#include <tlhelp32.h>
#include <vector>
#include <string>

class MemoryManager {
private:
    HANDLE hProcess;
    DWORD processId;
    std::vector<std::pair<std::wstring, DWORD>> modules;

    void RefreshModules();

public:
    MemoryManager();
    ~MemoryManager();

    bool Attach(const wchar_t* processName);
    DWORD GetModuleBase(const wchar_t* moduleName);

    template<typename T>
    T Read(DWORD address) {
        T value{};
        if (!hProcess || address == 0) return value;
        ReadProcessMemory(hProcess, (LPCVOID)address, &value, sizeof(T), nullptr);
        return value;
    }

    bool IsAddressValid(DWORD address);
};