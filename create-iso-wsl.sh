#!/bin/bash
# WSL ISO Creation Script for CyanxOS

echo "CyanxOS ISO Creation Script (WSL)"
echo "================================="

# Check if we're running in WSL
if ! grep -q microsoft /proc/version; then
    echo "Error: This script must be run in WSL"
    exit 1
fi

# Get the Windows path to the project
WINDOWS_PATH="/mnt/c/Users/Zjq01/Desktop/code/CyanxOS"
ISO_DIR="$WINDOWS_PATH/isodir"
OUTPUT_ISO="$WINDOWS_PATH/CyanxOS.iso"

echo "Checking required tools..."
if ! command -v grub-mkrescue &> /dev/null; then
    echo "Error: grub-mkrescue not found"
    exit 1
fi

if ! command -v xorriso &> /dev/null; then
    echo "Error: xorriso not found"
    exit 1
fi

echo "✓ Found grub-mkrescue"
echo "✓ Found xorriso"

# Check if ISO directory exists
if [ ! -d "$ISO_DIR" ]; then
    echo "Error: ISO directory not found at $ISO_DIR"
    echo "Please run the Windows build script first:"
    echo "  .\\build.ps1"
    exit 1
fi

# Check if kernel exists
if [ ! -f "$ISO_DIR/boot/cyanxos.bin" ]; then
    echo "Error: Kernel not found at $ISO_DIR/boot/cyanxos.bin"
    echo "Please run the Windows build script first:"
    echo "  .\\build.ps1"
    exit 1
fi

echo "✓ Found ISO directory: $ISO_DIR"
echo "✓ Found kernel: $ISO_DIR/boot/cyanxos.bin"

# Create ISO using grub-mkrescue
echo ""
echo "Creating ISO image..."
echo "  Output: $OUTPUT_ISO"

# Change to the ISO directory
cd "$ISO_DIR"

# Run grub-mkrescue to create the ISO
grub-mkrescue -o "$OUTPUT_ISO" . 2>/dev/null

# Check if the command succeeded
if [ $? -eq 0 ] && [ -f "$OUTPUT_ISO" ]; then
    ISO_SIZE=$(du -h "$OUTPUT_ISO" | cut -f1)
    echo ""
    echo "================================="
    echo "✅ ISO Creation Successful!"
    echo "================================="
    echo "ISO File: $OUTPUT_ISO"
    echo "ISO Size: $ISO_SIZE"
    echo ""
    echo "To test with QEMU:"
    echo "  qemu-system-i386 -cdrom \"$OUTPUT_ISO\""
    echo ""
else
    echo ""
    echo "================================="
    echo "❌ ISO Creation Failed!"
    echo "================================="
    echo "Please check the error messages above."
    exit 1
fi