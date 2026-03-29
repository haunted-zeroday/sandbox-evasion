## Compilation

This project is designed to be compiled on Windows using the MinGW-w64 toolchain and NASM assembler. The final executable is a 64-bit PE file.

### Prerequisites

1.  **GCC (MinGW-w64):** You need a 64-bit GCC compiler for Windows. You can get it from [MSYS2](https://www.msys2.org/) or the official [MinGW-w64 downloads](https://www.mingw-w64.org/downloads/).
2.  **NASM:** The Netwide Assembler is required to assemble the syscall stubs. You can download it from the [official NASM website](https://www.nasm.us/).

Make sure that both `gcc.exe` and `nasm.exe` are in your system's PATH.

### Build Steps

The build process consists of two main steps: assembling the syscall stubs and then compiling and linking the C code.

1.  **Assemble the syscall stubs:**
    This command creates an object file (`syscallstub.obj`) from the assembly source, which contains the necessary code for making indirect system calls.

    ```sh
    nasm -f win64 src\\syscallstub.asm -o src\\syscallstub.obj
    ```

2.  **Compile and link the project:**
    This command compiles the C source files (`sandbox.c`, `src\direct.c`) and links them with the previously assembled object file to create the final executable.

    ```sh
    gcc sandbox.c src\\direct.c src\\syscallstub.obj -o UptimeEvasion.exe -m64 -O2 -s -w
    ```

    **Flag Explanation:**
    *   `-o UptimeEvasion.exe`: Specifies the name of the output executable.
    *   `-m64`: Compiles for a 64-bit target.
    *   `-O2`: Enables level 2 optimizations for performance and size.
    *   `-s`: Strips the symbol table from the executable, significantly reducing its size and making it harder to reverse-engineer.
    *   `-w`: Suppresses all compiler warnings.

### Build Script

For convenience, you can use the following Windows batch script (`build.bat`) to automate the entire process. Just place it in the root directory of the project and run it.

**build.bat**
```batch
@echo off
echo [INFO] Assembling syscall stubs...
nasm -f win64 src\syscallstub.asm -o src\syscallstub.obj

IF %ERRORLEVEL% NEQ 0 (
    echo [ERROR] Failed to assemble syscall stubs.
    exit /b
)

echo [INFO] Compiling and linking the project...
gcc sandbox.c src\direct.c src\syscallstub.obj -o UptimeEvasion.exe -m64 -O2 -s -w

IF %ERRORLEVEL% NEQ 0 (
    echo [ERROR] Failed to compile the project.
) ELSE (
    echo [SUCCESS] UptimeEvasion.exe created successfully.
)
```