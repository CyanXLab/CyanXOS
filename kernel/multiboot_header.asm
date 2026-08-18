; CyanxOS - Standalone Multiboot Header
; This file contains ONLY the multiboot header, no other code
; It must be linked FIRST and at the absolute beginning

[BITS 32]

; Multiboot header constants
MULTIBOOT_HEADER_MAGIC equ 0x1BADB002
MULTIBOOT_HEADER_FLAGS equ 0x00000001  ; Only request memory info (no AOUT kludge for ELF)
MULTIBOOT_HEADER_CHECKSUM equ -(MULTIBOOT_HEADER_MAGIC + MULTIBOOT_HEADER_FLAGS)

; Put this in a special section that will be first
section .multiboot align=4

global _multiboot_header_start
global _multiboot_header_end

_multiboot_header_start:
    dd MULTIBOOT_HEADER_MAGIC      ; Magic number
    dd MULTIBOOT_HEADER_FLAGS      ; Flags
    dd MULTIBOOT_HEADER_CHECKSUM   ; Checksum
    dd 0                           ; header_addr
    dd 0                           ; load_addr
    dd 0                           ; load_end_addr
    dd 0                           ; bss_end_addr
    dd 0                           ; entry_addr
_multiboot_header_end:
