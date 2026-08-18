# CyanxOS Makefile - Production-grade Operating System Build System

# Toolchain
AS = D:/softwares/NASM/nasm.exe
CC = gcc
LD = ld

# Directories
BOOT_DIR = boot
KERNEL_DIR = kernel
INCLUDE_DIR = include
USER_DIR = user
BUILD_DIR = build
ISO_DIR = isodir

# Compiler flags
CFLAGS = -ffreestanding -fno-stack-protector -fno-pic -m32 \
         -Wall -Wextra -Werror -std=c11 -O2 \
         -I$(INCLUDE_DIR) -nostdinc -nostdlib

ASFLAGS = -f elf32 -w+all

LDFLAGS = -T linker.ld -m elf_i386

# Source files
BOOT_ASM = $(BOOT_DIR)/boot.asm $(BOOT_DIR)/stage2.asm $(BOOT_DIR)/gdt.asm $(BOOT_DIR)/idt.asm
KERNEL_ASM = $(KERNEL_DIR)/entry.asm \
             $(KERNEL_DIR)/proc/context.asm \
             $(KERNEL_DIR)/sys/syscall.asm
KERNEL_C = $(wildcard $(KERNEL_DIR)/*.c) \
           $(wildcard $(KERNEL_DIR)/mm/*.c) \
           $(wildcard $(KERNEL_DIR)/proc/*.c) \
           $(wildcard $(KERNEL_DIR)/fs/*.c) \
           $(wildcard $(KERNEL_DIR)/drivers/*.c) \
           $(wildcard $(KERNEL_DIR)/drivers/video/*.c) \
           $(wildcard $(KERNEL_DIR)/drivers/input/*.c) \
           $(wildcard $(KERNEL_DIR)/sys/*.c) \
           $(wildcard $(KERNEL_DIR)/arch/x86/*.c)

# Object files
BOOT_OBJ = $(BUILD_DIR)/boot.o $(BUILD_DIR)/gdt.o $(BUILD_DIR)/idt.o $(BUILD_DIR)/stage2.o
KERNEL_ASM_OBJ = $(BUILD_DIR)/entry.o $(BUILD_DIR)/proc/context.o $(BUILD_DIR)/sys/syscall.o
KERNEL_C_OBJ = $(patsubst $(KERNEL_DIR)/%.c,$(BUILD_DIR)/%.o,$(KERNEL_C))

ALL_OBJ = $(BOOT_OBJ) $(KERNEL_ASM_OBJ) $(KERNEL_C_OBJ)

# User space
USER_C = $(wildcard $(USER_DIR)/libc/*.c) \
         $(wildcard $(USER_DIR)/shell/*.c) \
         $(wildcard $(USER_DIR)/gui/*.c)
USER_OBJ = $(patsubst $(USER_DIR)/%.c,$(BUILD_DIR)/user/%.o,$(USER_C))

# Main targets
.PHONY: all clean iso run debug

all: $(BUILD_DIR)/kernel.bin

# Create build directories
$(BUILD_DIR):
	@mkdir -p $(BUILD_DIR)
	@mkdir -p $(BUILD_DIR)/user
	@mkdir -p $(BUILD_DIR)/mm
	@mkdir -p $(BUILD_DIR)/proc
	@mkdir -p $(BUILD_DIR)/fs
	@mkdir -p $(BUILD_DIR)/drivers
	@mkdir -p $(BUILD_DIR)/drivers/video
	@mkdir -p $(BUILD_DIR)/drivers/input
	@mkdir -p $(BUILD_DIR)/sys
	@mkdir -p $(BUILD_DIR)/arch/x86
	@mkdir -p $(ISO_DIR)/boot/grub

# Boot assembly
$(BUILD_DIR)/boot.o: $(BOOT_DIR)/boot.asm | $(BUILD_DIR)
	$(AS) $(ASFLAGS) $< -o $@

$(BUILD_DIR)/gdt.o: $(BOOT_DIR)/gdt.asm | $(BUILD_DIR)
	$(AS) $(ASFLAGS) $< -o $@

$(BUILD_DIR)/idt.o: $(BOOT_DIR)/idt.asm | $(BUILD_DIR)
	$(AS) $(ASFLAGS) $< -o $@

$(BUILD_DIR)/stage2.o: $(BOOT_DIR)/stage2.asm | $(BUILD_DIR)
	$(AS) $(ASFLAGS) $< -o $@

# Kernel root assembly
$(BUILD_DIR)/entry.o: $(KERNEL_DIR)/entry.asm | $(BUILD_DIR)
	$(AS) $(ASFLAGS) $< -o $@

# Kernel proc assembly
$(BUILD_DIR)/proc/context.o: $(KERNEL_DIR)/proc/context.asm | $(BUILD_DIR)
	$(AS) $(ASFLAGS) $< -o $@

# Kernel sys assembly
$(BUILD_DIR)/sys/syscall.o: $(KERNEL_DIR)/sys/syscall.asm | $(BUILD_DIR)
	$(AS) $(ASFLAGS) $< -o $@

# Kernel C files (root level)
$(BUILD_DIR)/%.o: $(KERNEL_DIR)/%.c | $(BUILD_DIR)
	$(CC) $(CFLAGS) -c $< -o $@

# Kernel subdirectory C files (mm, proc, fs, drivers, arch)
$(BUILD_DIR)/mm/%.o: $(KERNEL_DIR)/mm/%.c | $(BUILD_DIR)
	$(CC) $(CFLAGS) -c $< -o $@
	$(CC) $(CFLAGS) -c $< -o $@

$(BUILD_DIR)/proc/%.o: $(KERNEL_DIR)/proc/%.c | $(BUILD_DIR)
	$(CC) $(CFLAGS) -c $< -o $@

$(BUILD_DIR)/fs/%.o: $(KERNEL_DIR)/fs/%.c | $(BUILD_DIR)
	$(CC) $(CFLAGS) -c $< -o $@

$(BUILD_DIR)/drivers/%.o: $(KERNEL_DIR)/drivers/%.c | $(BUILD_DIR)
	$(CC) $(CFLAGS) -c $< -o $@

$(BUILD_DIR)/drivers/video/%.o: $(KERNEL_DIR)/drivers/video/%.c | $(BUILD_DIR)
	$(CC) $(CFLAGS) -c $< -o $@

$(BUILD_DIR)/drivers/input/%.o: $(KERNEL_DIR)/drivers/input/%.c | $(BUILD_DIR)
	$(CC) $(CFLAGS) -c $< -o $@

$(BUILD_DIR)/sys/%.o: $(KERNEL_DIR)/sys/%.c | $(BUILD_DIR)
	$(CC) $(CFLAGS) -c $< -o $@

$(BUILD_DIR)/arch/x86/%.o: $(KERNEL_DIR)/arch/x86/%.c | $(BUILD_DIR)
	$(CC) $(CFLAGS) -c $< -o $@

# User space
$(BUILD_DIR)/user/%.o: $(USER_DIR)/%.c | $(BUILD_DIR)
	$(CC) $(CFLAGS) -c $< -o $@

# Link kernel
$(BUILD_DIR)/kernel.bin: $(ALL_OBJ) linker.ld
	$(LD) $(LDFLAGS) -o $@ $(ALL_OBJ)

# Create ISO
iso: $(BUILD_DIR)/kernel.bin
	@mkdir -p $(ISO_DIR)/boot/grub
	cp $(BUILD_DIR)/kernel.bin $(ISO_DIR)/boot/
	cp scripts/grub.cfg $(ISO_DIR)/boot/grub/
	grub-mkrescue -o cyanxos.iso $(ISO_DIR)

# Run in QEMU
run: iso
	qemu-system-i386 -cdrom cyanxos.iso -m 512M

# Debug with GDB
debug: iso
	qemu-system-i386 -cdrom cyanxos.iso -m 512M -s -S &
	gdb -ex "target remote localhost:1234"

# Clean
clean:
	rm -rf $(BUILD_DIR) $(ISO_DIR) *.iso