@echo off
REM CyanxOS Build Script for Windows
REM This script builds the kernel and creates a bootable ISO

echo ========================================
echo CyanxOS Build System
echo ========================================
echo.

REM Check for required tools
echo Checking for required tools...

where nasm >nul 2>&1
if %ERRORLEVEL% neq 0 (
    echo ERROR: NASM not found. Please install NASM from https://www.nasm.us/
    echo Add NASM to your PATH environment variable.
    exit /b 1
)

where gcc >nul 2>&1
if %ERRORLEVEL% neq 0 (
    echo ERROR: GCC (MinGW) not found. Please install MinGW-w64.
    echo Download from https://www.mingw-w64.org/
    exit /b 1
)

where objcopy >nul 2>&1
if %ERRORLEVEL% neq 0 (
    echo ERROR: objcopy not found. It should be included with MinGW.
    exit /b 1
)

echo All required tools found!
echo.

REM Clean build directory
echo Cleaning build directory...
if exist build (
    rmdir /s /q build
)
mkdir build
mkdir build\mm
mkdir build\proc
mkdir build\fs
mkdir build\drivers
mkdir build\drivers\video
mkdir build\drivers\input
mkdir build\sys
mkdir build\arch
mkdir build\arch\x86
echo Done.
echo.

REM Compile assembly files
echo Compiling assembly files...
nasm -f win32 -w+all -o build\entry_asm.o kernel\entry.asm
nasm -f win32 -w+all -o build\isr_asm.o kernel\isr.asm
nasm -f win32 -w+all -o build\context_asm.o kernel\proc\context.asm
nasm -f win32 -w+all -o build\syscall_asm.o kernel\sys\syscall.asm
echo Assembly compilation complete.
echo.

REM Compile C files
echo Compiling C files...
gcc -m32 -c -ffreestanding -fno-pie -fno-pic -O0 -Iinclude -o build\gdt.o kernel\arch\x86\gdt.c
gcc -m32 -c -ffreestanding -fno-pie -fno-pic -O0 -Iinclude -o build\idt.o kernel\arch\x86\idt.c
gcc -m32 -c -ffreestanding -fno-pie -fno-pic -O0 -Iinclude -o build\x86.o kernel\arch\x86\x86.c
gcc -m32 -c -ffreestanding -fno-pie -fno-pic -O0 -Iinclude -o build\keyboard.o kernel\drivers\input\keyboard.c
gcc -m32 -c -ffreestanding -fno-pie -fno-pic -O0 -Iinclude -o build\gui.o kernel\drivers\video\gui.c
gcc -m32 -c -ffreestanding -fno-pie -fno-pic -O0 -Iinclude -o build\vga.o kernel\drivers\video\vga.c
gcc -m32 -c -ffreestanding -fno-pie -fno-pic -O0 -Iinclude -o build\timer.o kernel\drivers\timer.c
gcc -m32 -c -ffreestanding -fno-pie -fno-pic -O0 -Iinclude -o build\fs.o kernel\fs\fs.c
gcc -m32 -c -ffreestanding -fno-pie -fno-pic -O0 -Iinclude -o build\ramfs.o kernel\fs\ramfs.c
gcc -m32 -c -ffreestanding -fno-pie -fno-pic -O0 -Iinclude -o build\mm.o kernel\mm\mm.c
gcc -m32 -c -ffreestanding -fno-pie -fno-pic -O0 -Iinclude -o build\proc.o kernel\proc\proc.c
gcc -m32 -c -ffreestanding -fno-pie -fno-pic -O0 -Iinclude -o build\syscall.o kernel\sys\syscall.c
gcc -m32 -c -ffreestanding -fno-pie -fno-pic -O0 -Iinclude -o build\isr.o kernel\isr.c
gcc -m32 -c -ffreestanding -fno-pie -fno-pic -O0 -Iinclude -o build\main.o kernel\main.c
gcc -m32 -c -ffreestanding -fno-pie -fno-pic -O0 -Iinclude -o build\string.o kernel\string.c
gcc -m32 -c -ffreestanding -fno-pie -fno-pic -O0 -Iinclude -o build\shell.o user\shell\shell.c
echo C compilation complete.
echo.

REM Link kernel
echo Linking kernel...
ld -T linker.ld -m i386pe --image-base 0x100000 -o build\kernel.pe build\*.o
if %ERRORLEVEL% neq 0 (
    echo ERROR: Linking failed!
    exit /b 1
)

REM Convert to ELF
echo Converting PE to ELF...
objcopy -O elf32-i386 build\kernel.pe build\kernel.bin
if %ERRORLEVEL% neq 0 (
    echo ERROR: objcopy conversion failed!
    exit /b 1
)

REM Remove intermediate file
del build\kernel.pe

echo.
echo ========================================
echo Kernel built successfully!
echo Output: build\kernel.bin
echo ========================================
echo.

REM Create ISO directory structure
echo Creating ISO directory structure...
if not exist isodir\boot\grub (
    mkdir isodir\boot\grub
)

copy /Y build\kernel.bin isodir\boot\cyanxos.bin >nul
copy /Y scripts\grub.cfg isodir\boot\grub\grub.cfg >nul

echo ISO structure created in isodir/ directory.
echo.

REM Check for GRUB tools
where grub-mkrescue >nul 2>&1
if %ERRORLEVEL% equ 0 (
    echo Creating bootable ISO with grub-mkrescue...
    grub-mkrescue -o CyanxOS.iso isodir
    if %ERRORLEVEL% equ 0 (
        echo.
        echo ========================================
        echo ISO created successfully: CyanxOS.iso
        echo ========================================
    ) else (
        echo WARNING: grub-mkrescue failed. ISO directory is ready in isodir/
    )
) else (
    echo.
    echo ========================================
    echo WARNING: grub-mkrescue not found!
    echo ========================================
    echo.
    echo To create a bootable ISO, you need to install GRUB tools.
    echo.
    echo Option 1: Install MSYS2 and run:
    echo   pacman -S mingw-w64-x86_64-grub mingw-w64-x86_64-xorriso
    echo.
    echo Option 2: Use QEMU to test directly:
    echo   qemu-system-i386 -kernel build\kernel.bin
    echo.
    echo Option 3: Use the ISO directory with virtualization software.
    echo   The ISO structure is ready in: isodir\
    echo.
)

echo.
echo Build complete!
pause