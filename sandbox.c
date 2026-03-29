#include <windows.h>
#include <stdio.h>
#include "include/handBag.h"
#include "include/syscalls.h"
#include "include/kuser_shared_data.h"

#define SystemProcessInformation 5

DWORD NtQuerySystemInformationSSN;
UINT_PTR NtQuerySystemInformationSyscall;

ULONGLONG NtGetTickCount64(VOID) {
    ULARGE_INTEGER tickCount;   

    tickCount.QuadPart = USER_SHARED_DATA->TickCountQuad;

    return (UInt32x32To64(tickCount.LowPart, USER_SHARED_DATA->TickCountMultiplier) >> 24) +
        (UInt32x32To64(tickCount.HighPart, USER_SHARED_DATA->TickCountMultiplier) << 8);
}

int main() {
    ULONGLONG ntapiUptime = NtGetTickCount64();
    HMODULE ntdll = NULL;
    ULONG bufferSize = 1024 * 1024;
    
    if(!NTInit()) {
        MessageBoxA(NULL, "Failed to init indirect syscalls", "Error", 0);
        return 1;
    }

    PVOID buffer = (PVOID)malloc(bufferSize);
    
    NTSTATUS status = NtQuerySystemInformation(SystemProcessInformation, buffer, bufferSize, NULL);

    if (status != 0)
    {
        MessageBoxA(NULL, "Failed to get System Information", "Error", 0);
        free(buffer);
        return 0;
    }

    SYSTEM_PROCESS_INFORMATION* pInfo = (SYSTEM_PROCESS_INFORMATION*)buffer;

    LARGE_INTEGER createTimePID = { 0 };

    while (TRUE)
    {
        if((ULONG_PTR)pInfo->UniqueProcessId == 4)
        {
            createTimePID = pInfo->CreateTime;
            break;
        }
        if(pInfo->NextEntryOffset == 0) break;
        pInfo = (SYSTEM_PROCESS_INFORMATION*)((BYTE*)pInfo + pInfo->NextEntryOffset);
    }

    LARGE_INTEGER currentTime;
    GetSystemTimeAsFileTime((LPFILETIME)&currentTime);
    
    ULONGLONG realUptime = (currentTime.QuadPart - createTimePID.QuadPart) / 10000;

    free(buffer);

    printf("API Uptime says:\t%llu ms (%llu hours)\n", ntapiUptime, ntapiUptime / 3600000);
    printf("PID 4 Implies:\t\t%llu ms (%llu hours)\n", realUptime, realUptime / 3600000);

    long long diff = ntapiUptime - realUptime;
    if (diff < 0) diff = -diff;

    if (diff > 30000) {
        printf("[-] Thats sandbox.\n");
        return 5453;
    } else {
        printf("[+] System looks clean.\n");
    }
    
    return 0;

}