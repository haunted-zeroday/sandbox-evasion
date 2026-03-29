section .text

global NtQuerySystemInformation
extern NtQuerySystemInformationSSN
extern NtQuerySystemInformationSyscall

NtQuerySystemInformation:
    mov     r10, rcx
    mov     eax, [rel NtQuerySystemInformationSSN]
    jmp     qword [rel NtQuerySystemInformationSyscall]