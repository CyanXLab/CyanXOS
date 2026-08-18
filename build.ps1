# CyanxOS Build Script for PowerShell

param(
    [string]$Target = "all",
    [switch]$Clean = $false,
    [switch]$Verbose = $false
)

# Configuration
$NASM = "D:/softwares/NASM/nasm.exe"
$GCC = "gcc"
$LD = "ld"

$CFLAGS = "-ffreestanding -fno-stack-protector -fno-pic -m32 -Wall -Wextra -Wno-error=cast-function-type -Wno-error=unused-parameter -std=c11 -O2 -Iinclude -nostdinc -nostdlib"
$ASFLAGS = "-f win32 -w+all"
$LDFLAGS = "-T linker.ld -m i386pe"
$OBJCOPY = "objcopy"

$BUILD_DIR = "build"
$BOOT_DIR = "boot"
$KERNEL_DIR = "kernel"

# Create build directories
function Create-BuildDirs {
    Write-Host "Creating build directories..." -ForegroundColor Cyan
    
    $dirs = @(
        $BUILD_DIR,
        "$BUILD_DIR/mm",
        "$BUILD_DIR/proc",
        "$BUILD_DIR/fs",
        "$BUILD_DIR/drivers",
        "$BUILD_DIR/drivers/video",
        "$BUILD_DIR/drivers/input",
        "$BUILD_DIR/sys",
        "$BUILD_DIR/arch/x86"
    )
    
    foreach ($dir in $dirs) {
        if (!(Test-Path $dir)) {
            New-Item -ItemType Directory -Path $dir -Force | Out-Null
            Write-Host "  Created: $dir" -ForegroundColor Green
        }
    }
}

# Compile assembly files
function Compile-Assembly {
    Write-Host "Compiling assembly files..." -ForegroundColor Cyan
    
    # Note: For GRUB-based bootloading (Multiboot standard), we only need entry.asm
    # boot.asm, stage2.asm, etc. are for bare-metal bootloaders
    $asm_files = @(
        "$KERNEL_DIR/multiboot_header.asm",
        "$KERNEL_DIR/entry.asm",
        "$KERNEL_DIR/isr.asm",
        "$KERNEL_DIR/proc/context.asm",
        "$KERNEL_DIR/sys/syscall.asm"
    )
    
    foreach ($asm in $asm_files) {
        if (Test-Path $asm) {
            # Use different naming to avoid conflict with C files
            $base_name = Split-Path $asm -Leaf
            $base_name = $base_name -replace '\.asm$', ''
            $obj = "$BUILD_DIR/${base_name}_asm.o"
            
            Write-Host "  Assembling: $asm -> $obj" -ForegroundColor Yellow
            & $NASM -f win32 -w+all -o "$obj" "$asm"
            if ($LASTEXITCODE -ne 0) {
                Write-Host "ERROR: Assembly failed for $asm" -ForegroundColor Red
                exit 1
            }
        } else {
            Write-Host "WARNING: Assembly file not found: $asm" -ForegroundColor Yellow
        }
    }
}

# Compile C files
function Compile-C {
    Write-Host "Compiling C files..." -ForegroundColor Cyan
    
    # Compile kernel C files
    $c_files = Get-ChildItem -Recurse -Include "*.c" -Path $KERNEL_DIR
    
    # Also compile user/shell files
    $shell_files = Get-ChildItem -Recurse -Include "*.c" -Path "user/shell"
    $c_files = $c_files + $shell_files
    
    foreach ($c_file in $c_files) {
        $full_path = $c_file.FullName
        $file_name = $c_file.Name
        $obj = "$BUILD_DIR\$file_name"
        $obj = $obj -replace '\.c$', '.o'
        
        # Use the CFLAGS variable
        $cmd_str = "gcc $CFLAGS -c `"$full_path`" -o `"$obj`""
        
        Write-Host "  Compiling: $file_name -> $(Split-Path $obj -Leaf)" -ForegroundColor Yellow
        
        # Execute and capture output
        $output = Invoke-Expression $cmd_str 2>&1 | Out-String
        
        # Check if object file was created
        if (Test-Path $obj) {
            # Success - object file exists
            # Check for actual errors (not warnings)
            if ($output -match "error:") {
                Write-Host "  ERROR: Compilation failed with errors" -ForegroundColor Red
                Write-Host $output -ForegroundColor Red
                exit 1
            }
        } else {
            # No object file - compilation truly failed
            Write-Host "  ERROR: Object file not created" -ForegroundColor Red
            Write-Host $output -ForegroundColor Red
            exit 1
        }
    }
}

# Link kernel
function Link-Kernel {
    Write-Host "Linking kernel..." -ForegroundColor Cyan
    
    # Gather all object files
    $all_objs = Get-ChildItem -Recurse -Include "*.o" -Path $BUILD_DIR
    
    # CRITICAL: multiboot_header.o MUST be FIRST, then entry.o, then everything else
    $mb_header_obj = $all_objs | Where-Object { $_.Name -eq "multiboot_header.o" }
    $entry_obj = $all_objs | Where-Object { $_.Name -eq "entry.o" }
    $other_objs = $all_objs | Where-Object { $_.Name -ne "multiboot_header.o" -and $_.Name -ne "entry.o" }
    
    # Put multiboot_header.o first, then entry.o
    $obj_files = @($mb_header_obj) + @($entry_obj) + $other_objs
    
    $kernel_pe = "$BUILD_DIR/kernel.pe"
    $kernel_bin = "$BUILD_DIR/kernel.bin"
    Write-Host "  Output: $kernel_bin" -ForegroundColor Yellow
    Write-Host "  Objects: $($obj_files.Count) files (multiboot_header.o first)" -ForegroundColor Yellow
    
    # Step 1: Link as PE format first (MinGW ld requirement)
    # Use -m i386pe for 32-bit, --entry to explicitly set entry point, --image-base for load address
    # CRITICAL: --section-start=.multiboot_header=0x100000 forces the multiboot section to start at 0x100000
    $cmd = "& `'$LD`' -m i386pe --entry=_entry --image-base 0x100000 --section-start=.multiboot_header=0x100000 -o `'$kernel_pe`' " + ($obj_files | ForEach-Object { "`'$($_.FullName)`'" }) -join " "
    
    Write-Host "  Linking kernel (32-bit PE) with multiboot header at 0x100000..." -ForegroundColor Yellow
    Invoke-Expression $cmd
    if ($LASTEXITCODE -ne 0) {
        Write-Host "ERROR: Linking failed" -ForegroundColor Red
        exit 1
    }
    
    # Step 2: Convert PE to ELF32 using objcopy
    Write-Host "  Converting PE to ELF32..." -ForegroundColor Yellow
    & $OBJCOPY -O elf32-i386 $kernel_pe $kernel_bin
    if ($LASTEXITCODE -ne 0) {
        Write-Host "ERROR: objcopy conversion failed" -ForegroundColor Red
        exit 1
    }
    
    # Debug: Show first 32 bytes of kernel.bin
    Write-Host "  Debug: First 32 bytes of kernel.bin (offset 0x1000):" -ForegroundColor Cyan
    $bytes = [System.IO.File]::ReadAllBytes($kernel_bin)
    $hex = [System.BitConverter]::ToString($bytes[0x1000..0x101F])
    Write-Host "    $hex" -ForegroundColor Gray
    
    # Remove intermediate PE file
    Remove-Item $kernel_pe -Force
    
    Write-Host "  Kernel built successfully!" -ForegroundColor Green
}

# Clean build
function Clean-Build {
    Write-Host "Cleaning build artifacts..." -ForegroundColor Cyan
    
    if (Test-Path $BUILD_DIR) {
        Remove-Item -Recurse -Force $BUILD_DIR
        Write-Host "  Removed: $BUILD_DIR" -ForegroundColor Green
    }
}

# Create bootable ISO
function Create-ISO {
    Write-Host "Creating bootable ISO..." -ForegroundColor Cyan
    
    $ISO_DIR = "isodir"
    $ISO_FILE = "CyanxOS.iso"
    
    # Setup GRUB directory structure
    $grub_dir = "$ISO_DIR/boot/grub"
    if (!(Test-Path $grub_dir)) {
        New-Item -ItemType Directory -Path $grub_dir -Force | Out-Null
        Write-Host "  Created: $grub_dir" -ForegroundColor Green
    }
    
    # Copy kernel
    $kernel_bin = "$BUILD_DIR/kernel.bin"
    if (Test-Path $kernel_bin) {
        Copy-Item $kernel_bin "$ISO_DIR/boot/cyanxos.bin" -Force
        Write-Host "  Copied: kernel.bin -> $ISO_DIR/boot/cyanxos.bin" -ForegroundColor Yellow
    } else {
        Write-Host "ERROR: kernel.bin not found. Build kernel first." -ForegroundColor Red
        exit 1
    }
    
    # Copy GRUB config
    if (Test-Path "scripts/grub.cfg") {
        Copy-Item "scripts/grub.cfg" "$ISO_DIR/boot/grub/grub.cfg" -Force
        Write-Host "  Copied: grub.cfg" -ForegroundColor Yellow
    } else {
        Write-Host "ERROR: scripts/grub.cfg not found" -ForegroundColor Red
        exit 1
    }
    
    # Try to create ISO using grub-mkrescue
    $grub_mkrescue = Get-Command "grub-mkrescue" -ErrorAction SilentlyContinue
    if ($grub_mkrescue) {
        Write-Host "  Creating ISO with grub-mkrescue..." -ForegroundColor Yellow
        & grub-mkrescue -o "$ISO_FILE" "$ISO_DIR"
        if ($LASTEXITCODE -eq 0) {
            Write-Host "  ISO created: $ISO_FILE" -ForegroundColor Green
            return
        }
    }
    
    # Fallback: Use xorriso directly
    $xorriso = Get-Command "xorriso" -ErrorAction SilentlyContinue
    if ($xorriso) {
        Write-Host "  Creating ISO with xorriso..." -ForegroundColor Yellow
        & xorriso -as mkisofs -R -J -boot-load-size 4 -boot-info-table `
            -eltorito-boot boot/grub/i386-pc/eltorito.img `
            -eltorito-no-emul `
            -o "$ISO_FILE" "$ISO_DIR"
        if ($LASTEXITCODE -eq 0) {
            Write-Host "  ISO created: $ISO_FILE" -ForegroundColor Green
            return
        }
    }
    
    Write-Host "WARNING: Neither grub-mkrescue nor xorriso found." -ForegroundColor Yellow
    Write-Host "  ISO not created. Install grub-pc-bin and xorriso to create ISO." -ForegroundColor Yellow
    Write-Host "  On Windows, install MSYS2 and then: pacman -S grub xorriso" -ForegroundColor Yellow
}

# Main
Write-Host "CyanxOS Build System" -ForegroundColor Cyan
Write-Host "===================" -ForegroundColor Cyan

if ($Clean) {
    Clean-Build
}

if ($Target -eq "all" -or $Target -eq "kernel") {
    Create-BuildDirs
    Compile-Assembly
    Compile-C
    Link-Kernel
    Write-Host "`nBuild completed successfully!" -ForegroundColor Green
}

if ($Target -eq "all" -or $Target -eq "iso") {
    Create-ISO
}

