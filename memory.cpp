#include "memory.h"

MemoryManager::MemoryManager() : hProcess(nullptr), processId(0) {}

MemoryManager::~MemoryManager() {
    if (hProcess) CloseHandle(hProcess);
}

void MemoryManager::RefreshModules() {
    modules.clear();
    HANDLE snap = CreateToolhelp32Snapshot(TH32CS_SNAPMODULE | TH32CS_SNAPMODULE32, processId);
    if (snap == INVALID_HANDLE_VALUE) return;
    MODULEENTRY32W me = { sizeof(me) };
    if (Module32FirstW(snap, &me)) {
        do {
            modules.push_back({ me.szModule, (DWORD)me.modBaseAddr });
        } while (Module32NextW(snap, &me));
    }
    CloseHandle(snap);
}

bool MemoryManager::Attach(const wchar_t* processName) {
    HANDLE snap = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0);
    if (snap == INVALID_HANDLE_VALUE) return false;
    PROCESSENTRY32W pe = { sizeof(pe) };
    bool found = false;
    if (Process32FirstW(snap, &pe)) {
        do {
            if (_wcsicmp(pe.szExeFile, processName) == 0) {
                processId = pe.th32ProcessID;
                found = true;
                break;
            }
        } while (Process32NextW(snap, &pe));
    }
    CloseHandle(snap);
    if (!found) return false;
    hProcess = OpenProcess(PROCESS_VM_READ | PROCESS_QUERY_INFORMATION, FALSE, processId);
    if (!hProcess) return false;
    RefreshModules();
    return true;
}

DWORD MemoryManager::GetModuleBase(const wchar_t* moduleName) {
    for (auto& mod : modules) {
        if (_wcsicmp(mod.first.c_str(), moduleName) == 0)
            return mod.second;
    }
    RefreshModules();
    for (auto& mod : modules) {
        if (_wcsicmp(mod.first.c_str(), moduleName) == 0)
            return mod.second;
    }
    return 0;
}

bool MemoryManager::IsAddressValid(DWORD address) {
    if (address == 0) return false;
    MEMORY_BASIC_INFORMATION mbi;
    if (VirtualQueryEx(hProcess, (LPCVOID)address, &mbi, sizeof(mbi)) == 0) return false;
    return (mbi.State & MEM_COMMIT) && !(mbi.Protect & PAGE_GUARD);
}