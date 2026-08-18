#!/bin/bash
# CyanxOS Build Script for WSL (Debian/Ubuntu)
# This produces proper ELF binaries directly, no PE conversion needed!

set -e

SCRIPT_DIR="$(cd "$(dirname "$0")" && pwd)"
cd "$SCRIPT_DIR"

# Configuration
NASM="nasm"
GCC="gcc"
LD="ld"

CFLAGS="-ffreestanding -fno-stack-protector -fno-pic -m32 -Wall -Wextra -Wno-error=cast-function-type -Wno-error=unused-parameter -std=c11 -O2 -Iinclude -nostdinc -nostdlib"
ASFLAGS="-f elf32 -w+all"
LDFLAGS="-T linker.ld -m elf_i386"

BUILD_DIR="build"
KERNEL_DIR="kernel"

# Colors
RED='\033[0;31m'
GREEN='\033[0;32m'
YELLOW='\033[1;33m'
CYAN='\033[0;36m'
NC='\033[0m'

echo -e "${CYAN}CyanxOS Build System (WSL)${NC}"
echo -e "${CYAN}==========================${NC}"

# Check tools
echo -e "${YELLOW}Checking required tools...${NC}"
for tool in nasm gcc ld; do
    if ! command -v $tool &> /dev/null; then
        echo -e "${RED}ERROR: $tool not found. Install with: sudo apt-get install -y nasm gcc binutils${NC}"
        exit 1
    fi
    echo -e "  ✓ Found $tool"
done

# Clean
if [ "$1" = "clean" ]; then
    echo -e "${YELLOW}Cleaning build artifacts...${NC}"
    rm -rf "$BUILD_DIR"
    echo -e "${GREEN}  Cleaned${NC}"
fi

# Create build directories
echo -e "${YELLOW}Creating build directories...${NC}"
mkdir -p "$BUILD_DIR"/{mm,proc,fs,drivers/{video,input},sys,arch/x86}

# Assembly files
echo -e "${YELLOW}Compiling assembly files...${NC}"
nasm $ASFLAGS -o "$BUILD_DIR/multiboot_header.o" "$KERNEL_DIR/multiboot_header.asm"
echo -e "  Assembled: multiboot_header.asm"

nasm $ASFLAGS -o "$BUILD_DIR/entry.o" "$KERNEL_DIR/entry.asm"
echo -e "  Assembled: entry.asm"

nasm $ASFLAGS -o "$BUILD_DIR/isr_asm.o" "$KERNEL_DIR/isr.asm"
echo -e "  Assembled: isr.asm"

nasm $ASFLAGS -o "$BUILD_DIR/context_asm.o" "$KERNEL_DIR/proc/context.asm"
echo -e "  Assembled: context.asm"

nasm $ASFLAGS -o "$BUILD_DIR/syscall_asm.o" "$KERNEL_DIR/sys/syscall.asm"
echo -e "  Assembled: syscall.asm"

# C files
echo -e "${YELLOW}Compiling C files...${NC}"
C_FILES=(
    "arch/x86/gdt.c"
    "arch/x86/idt.c"
    "arch/x86/x86.c"
    "drivers/input/keyboard.c"
    "drivers/input/mouse.c"
    "drivers/video/gui.c"
    "drivers/video/vga.c"
    "drivers/timer.c"
    "drivers/disk.c"
    "fs/fs.c"
    "fs/ramfs.c"
    "mm/mm.c"
    "proc/proc.c"
    "sys/syscall.c"
    "sys/assembler.c"
    "isr.c"
    "main.c"
    "string.c"
)

# User-space C files (compiled into kernel for now)
USER_C_FILES=(
    "shell/shell.c"
    "libc/libc.c"
)

for cfile in "${C_FILES[@]}"; do
    base=$(basename "$cfile" .c)
    dir=$(dirname "$cfile")
    mkdir -p "$BUILD_DIR/$dir" 2>/dev/null || true
    gcc $CFLAGS -c -o "$BUILD_DIR/${dir}/${base}.o" "$KERNEL_DIR/$cfile"
    # Add leading underscore to C symbols (ELF doesn't add _ prefix, but our asm expects it)
    objcopy --prefix-symbols=_ "$BUILD_DIR/${dir}/${base}.o"
    echo -e "  Compiled: $cfile"
done

# Compile user-space C files
for cfile in "${USER_C_FILES[@]}"; do
    base=$(basename "$cfile" .c)
    dir=$(dirname "$cfile")
    mkdir -p "$BUILD_DIR/$dir" 2>/dev/null || true
    gcc $CFLAGS -c -o "$BUILD_DIR/${dir}/${base}.o" "user/$cfile"
    objcopy --prefix-symbols=_ "$BUILD_DIR/${dir}/${base}.o"
    echo -e "  Compiled: user/$cfile"
done

# Link kernel
echo -e "${YELLOW}Linking kernel...${NC}"
KERNEL_PE="$BUILD_DIR/kernel.pe"
KERNEL_BIN="$BUILD_DIR/kernel.bin"

# Collect all object files (multiboot_header.o MUST be first)
OBJ_FILES="$BUILD_DIR/multiboot_header.o $BUILD_DIR/entry.o"
OBJ_FILES="$OBJ_FILES $(find $BUILD_DIR -name '*.o' ! -name 'multiboot_header.o' ! -name 'entry.o' | sort)"

echo -e "  Objects: $(echo $OBJ_FILES | wc -w) files"

# Link directly as ELF32 (no PE conversion needed!)
ld -m elf_i386 -T linker.ld --entry=_entry -o "$KERNEL_BIN" $OBJ_FILES

echo -e "${GREEN}  Kernel built successfully!${NC}"

# Show entry point
echo -e "${YELLOW}  Entry point:${NC}"
readelf -h "$KERNEL_BIN" | grep "Entry point"

# Verify multiboot header
echo -e "${YELLOW}  Verifying multiboot header...${NC}"
MAGIC=$(od -A n -t x1 -j 0 -N 4 "$KERNEL_BIN" | xargs)
if [ "$MAGIC" = "7f 45 4c 46" ]; then
    echo -e "  ✓ ELF header found"
    # Multiboot header is at file offset 0x1000 (VMA 0x100000)
    MB_MAGIC=$(od -A n -t x1 -j $((0x1000)) -N 4 "$KERNEL_BIN" | xargs)
    if [ "$MB_MAGIC" = "02 b0 ad 1b" ]; then
        echo -e "  ✓ Multiboot magic found at file offset 0x1000"
    else
        echo -e "  ✗ Multiboot magic NOT found at file offset 0x1000 (got: $MB_MAGIC)"
        exit 1
    fi
else
    echo -e "  ✗ Not an ELF file (magic: $MAGIC)"
    exit 1
fi

# Copy to ISO directory
echo -e "${YELLOW}Copying to ISO directory...${NC}"
cp "$KERNEL_BIN" "isodir/boot/cyanxos.bin"
echo -e "  Copied: kernel.bin -> isodir/boot/cyanxos.bin"

echo -e "${GREEN}"
echo -e "========================================${NC}"
echo -e "${GREEN}✅ Build Completed Successfully!${NC}"
echo -e "${GREEN}========================================${NC}"
echo -e ""
echo -e "Next step: Run ./create-iso-wsl.sh to create ISO"
echo -e "Then: qemu-system-i386 -cdrom CyanxOS.iso"
