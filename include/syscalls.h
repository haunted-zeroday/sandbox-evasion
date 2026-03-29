#include <Windows.h>

extern DWORD NtQuerySystemInformationSSN;
extern UINT_PTR NtQuerySystemInformationSyscall;

HMODULE getMod(LPCWSTR modName);
PVOID GetNtProcByHash(HMODULE hNtdll, unsigned int targetHash);
BOOL NTInit();