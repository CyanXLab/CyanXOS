#!/bin/bash
# Quick test script for CyanxOS ISO using WSL QEMU

ISO_PATH="/mnt/c/Users/Zjq01/Desktop/code/CyanxOS/CyanxOS.iso"

echo "Checking if ISO exists..."
if [ ! -f "$ISO_PATH" ]; then
    echo "Error: ISO not found at $ISO_PATH"
    echo "Please run: .\\build.ps1 and create-iso-wsl.sh first"
    exit 1
fi

echo "Checking if QEMU is installed..."
if ! command -v qemu-system-i386 &> /dev/null; then
    echo "Error: QEMU not found"
    echo "Please install with: sudo apt-get install -y qemu-system-x86"
    exit 1
fi

echo "✓ ISO found: $ISO_PATH"
echo "✓ QEMU found"
echo ""
echo "Starting CyanxOS in QEMU (BIOS mode)..."
echo "Press Ctrl+A, then X to exit"
echo ""

qemu-system-i386 \
    -cdrom "$ISO_PATH" \
    -m 64 \
    -serial stdio \
    -no-reboot \
    -no-shutdown
