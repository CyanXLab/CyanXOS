; CyanxOS - Kernel Entry Point (after multiboot header)
; This file contains the entry point that GRUB jumps to
; The actual multiboot header is in multiboot_header.asm

[BITS 32]

; External symbols
extern _kernel_main
extern _multiboot_header_start

; Global entry point symbol
global _entry

; Main entry point - this is where GRUB jumps to (immediately after multiboot header)
_entry:
    ; CRITICAL: Set up a known-good stack before doing anything
    ; Use a fixed safe address in low memory (576KB) as temporary stack
    mov esp, 0x90000
    
    ; Disable interrupts until we're ready
    cli
    
    ; Save multiboot magic number and info pointer
    mov ebp, esp
    mov edi, eax        ; Magic number (0x2BADB002)
    mov esi, ebx        ; Multiboot info structure pointer
    
    ; Call kernel main function
    ; kernel_main(magic, mbi_address)
    push esi            ; Second argument: multiboot info pointer
    push edi            ; First argument: magic number
    call _kernel_main
    
    ; Should never return, but loop forever if it does
    cli
    hlt
    jmp $