#include <windows.h>
#include <stdio.h>
#include <stdint.h>
#include "../include/handBag.h"
#include "../include/syscalls.h"

#define HASH_NtQuerySystemInformation 0xee4f73a8

static inline uint32_t hash(const char *str) {
    unsigned long hash = 5381;
    int c;
    while (c = *str++)
        hash = ((hash << 5) + hash) + c;

    return hash;
}

PVOID GetNtProcByHash(HMODULE hNtdll, unsigned int targetHash) {
    PIMAGE_DOS_HEADER dosHeader = (PIMAGE_DOS_HEADER)hNtdll;
    PIMAGE_NT_HEADERS ntHeaders = (PIMAGE_NT_HEADERS)((ULONG_PTR)hNtdll + dosHeader->e_lfanew);
    PIMAGE_EXPORT_DIRECTORY expDir = (PIMAGE_EXPORT_DIRECTORY)(
        (ULONG_PTR)hNtdll + ntHeaders->OptionalHeader.DataDirectory[IMAGE_DIRECTORY_ENTRY_EXPORT].VirtualAddress
    );

    PDWORD nameTable = (PDWORD)((ULONG_PTR)hNtdll + expDir->AddressOfNames);
    PDWORD funcTable = (PDWORD)((ULONG_PTR)hNtdll + expDir->AddressOfFunctions);
    PWORD ordinalTable = (PWORD)((ULONG_PTR)hNtdll + expDir->AddressOfNameOrdinals);

    for (DWORD i = 0; i < expDir->NumberOfNames; i++) {
        char* name = (char*)((ULONG_PTR)hNtdll + nameTable[i]);

        if (hash(name) == targetHash) {
            DWORD ordinal = ordinalTable[i];
            return (PVOID)((ULONG_PTR)hNtdll + funcTable[ordinal]);
        }
    }

    return NULL;
}

HMODULE getMod(LPCWSTR modName) {
    HMODULE hModule = NULL;

    hModule = GetModuleHandleW(modName);
    if (hModule == NULL) {
    }
    else {
        return hModule;
    }
}

BOOL NtCallResolver(HMODULE hModule, uint32_t funcHash, DWORD* outSSN, UINT_PTR* outSyscall) {
    BYTE syscallSig[2] = {0x0F, 0x05};

    PVOID funcAddr = GetNtProcByHash(hModule, funcHash);
    if (!funcAddr) return FALSE;

    PBYTE start = (PBYTE)funcAddr;

    for (int i = 0; i < 64; i++) {
        if (start[i] == 0x0F && start[i+1] == 0x05) {
            *outSyscall = (UINT_PTR)&start[i];
            *outSSN = *(DWORD*)(start + 4);
            return TRUE;
        }
    }

    PIMAGE_DOS_HEADER dos = (PIMAGE_DOS_HEADER)hModule;
    PIMAGE_NT_HEADERS nt = (PIMAGE_NT_HEADERS)((ULONG_PTR)hModule + dos->e_lfanew);
    PIMAGE_EXPORT_DIRECTORY exp = (PIMAGE_EXPORT_DIRECTORY)(
        (ULONG_PTR)hModule + nt->OptionalHeader.DataDirectory[IMAGE_DIRECTORY_ENTRY_EXPORT].VirtualAddress
    );

    PDWORD funcs = (PDWORD)((ULONG_PTR)hModule + exp->AddressOfFunctions);
    PWORD ordinals = (PWORD)((ULONG_PTR)hModule + exp->AddressOfNameOrdinals);

    DWORD myOrdinal = 0;
    for (DWORD i = 0; i < exp->NumberOfNames; i++) {
        if (GetNtProcByHash(hModule, funcHash) == (PVOID)((ULONG_PTR)hModule + funcs[ordinals[i]])) {
            myOrdinal = ordinals[i];
            break;
        }
    }

    for (int delta = -50; delta <= 50; delta++) {
        int idx = myOrdinal + delta;
        if (idx < 0 || idx >= exp->NumberOfFunctions) continue;

        PVOID candidate = (PVOID)((ULONG_PTR)hModule + funcs[idx]);
        PBYTE p = (PBYTE)candidate;

        for (int i = 0; i < 64; i++) {
            if (p[i] == 0x0F && p[i+1] == 0x05) {
                *outSyscall = (UINT_PTR)&p[i];
                *outSSN = *(DWORD*)(p + 4);
                return TRUE;
            }
        }
    }

    return FALSE;
}

BOOL NTInit()
{
    HMODULE dll = getMod(L"ntdll.dll");
    
    if (!NtCallResolver(dll, HASH_NtQuerySystemInformation, 
                        &NtQuerySystemInformationSSN, 
                        &NtQuerySystemInformationSyscall)) {
        return FALSE;
    }
    return TRUE;
}