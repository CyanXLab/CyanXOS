; CyanxOS Bootloader - Stage 2
; Protected mode setup, GDT, IDT, and kernel loading

[BITS 16]
[ORG 0x0000]

section .text

stage2_start:
    ; Setup segments
    cli
    xor ax, ax
    mov ds, ax
    mov es, ax
    mov ss, ax
    mov sp, 0x7C00

    ; Display Stage 2 message
    mov si, stage2_msg
    call print_string_16

    ; Enable A20 line
    call enable_a20

    ; Load GDT
    lgdt [gdt_descriptor]

    ; Enter protected mode
    mov eax, cr0
    or eax, 1
    mov cr0, eax

    ; Far jump to flush pipeline and load CS
    jmp 0x08:protected_mode_entry

; ============================================
; Real Mode Functions
; ============================================

enable_a20:
    ; Try BIOS method first
    mov ax, 0x2401
    int 0x15
    jc .try_keyboard

    ; Verify A20 is enabled
    call test_a20
    test ax, ax
    jnz .done

.try_keyboard:
    ; Keyboard controller method
    call enable_a20_keyboard
    call test_a20
    test ax, ax
    jnz .done

    ; Fast A20 gate
    in al, 0x92
    or al, 2
    out 0x92, al

    call test_a20
    test ax, ax
    jnz .done

    mov si, a20_error_msg
    call print_string_16
    jmp hang

.done:
    mov si, a20_enabled_msg
    call print_string_16
    ret

enable_a20_keyboard:
    cli
    call .wait_input
    mov al, 0xD0
    out 0x64, al
    call .wait_output
    in al, 0x60
    push ax
    call .wait_input
    mov al, 0xD1
    out 0x64, al
    call .wait_input
    pop ax
    or al, 2
    out 0x60, al
    call .wait_input
    mov al, 0xAE
    out 0x64, al
    call .wait_input
    sti
    ret

.wait_input:
    in al, 0x64
    test al, 2
    jnz .wait_input
    ret

.wait_output:
    in al, 0x64
    test al, 1
    jz .wait_output
    ret

test_a20:
    mov ax, 0xFFFF
    mov es, ax
    mov ax, 0x0000
    mov ds, ax

    mov bx, 0x1234
    mov [0x7DFE], bx           ; Low memory
    mov [es:0x7E0E], bx        ; Wrap-around location
    cmp bx, [0x7DFE]
    mov ax, 0
    je .disabled
    mov ax, 1
.disabled:
    push ax
    xor ax, ax
    mov ds, ax
    mov es, ax
    pop ax
    ret

print_string_16:
    pusha
    mov ah, 0x0E
.loop:
    lodsb
    test al, al
    jz .done
    int 0x10
    jmp .loop
.done:
    popa
    ret

hang:
    cli
    hlt
    jmp hang

; ============================================
; 32-bit Protected Mode Entry
; ============================================

[BITS 32]
protected_mode_entry:
    ; Setup segment registers
    mov ax, 0x10               ; Data segment selector
    mov ds, ax
    mov es, ax
    mov fs, ax
    mov gs, ax
    mov ss, ax
    mov esp, 0x90000           ; Setup stack

    ; Display protected mode message
    mov esi, protected_msg
    mov ebx, 0xB8000           ; VGA text buffer
    call print_string_32

    ; Check for multiboot info
    call check_multiboot

    ; Setup temporary page tables for identity mapping
    call setup_page_tables

    ; Enable paging
    mov eax, cr0
    or eax, 0x80000000
    mov cr0, eax

    ; Load kernel from disk
    ; For now, we assume kernel is already in memory or loaded by GRUB

    ; Jump to kernel entry point
    jmp 0x08:KERNEL_BASE

; ============================================
; Protected Mode Functions
; ============================================

print_string_32:
    mov ah, 0x0F               ; White on black
.loop:
    lodsb
    test al, al
    jz .done
    mov [ebx], ax
    add ebx, 2
    jmp .loop
.done:
    ret

check_multiboot:
    ; Check if we were loaded by a multiboot-compliant bootloader
    cmp eax, 0x2BADB002
    jne .no_multiboot
    mov esi, multiboot_found_msg
    mov ebx, 0xB8000
    add ebx, 160              ; Next line
    call print_string_32
    ret
.no_multiboot:
    mov esi, no_multiboot_msg
    mov ebx, 0xB8000
    add ebx, 160
    call print_string_32
    ret

setup_page_tables:
    ; Identity map first 4MB using 4KB pages
    mov edi, 0x10000           ; Page directory at 64KB
    mov cr3, edi

    ; Clear page directory
    xor eax, eax
    mov ecx, 1024
    rep stosd

    ; Setup page directory entry
    mov edi, 0x10000
    mov eax, 0x11000           ; First page table
    or eax, 0x03               ; Present, writable
    mov [edi], eax

    ; Setup page table entries (identity mapping)
    mov edi, 0x11000
    mov eax, 0x03              ; Present, writable
    mov ecx, 1024
.fill_page_table:
    mov [edi], eax
    add eax, 4096
    add edi, 4
    loop .fill_page_table

    ret

; ============================================
; GDT Definition
; ============================================

gdt_start:
    ; Null descriptor
    dq 0x0000000000000000

    ; Code segment descriptor (0x08)
    ; Base=0, Limit=0xFFFFF, Access=Present|Ring0|Code|Exec|Read
    ; Flags=4KB granularity, 32-bit
    dq 0x00CF9A000000FFFF

    ; Data segment descriptor (0x10)
    ; Base=0, Limit=0xFFFFF, Access=Present|Ring0|Data|Write
    ; Flags=4KB granularity, 32-bit
    dq 0x00CF92000000FFFF

    ; User code segment descriptor (0x18)
    ; Ring 3 code segment
    dq 0x00CFFA000000FFFF

    ; User data segment descriptor (0x20)
    ; Ring 3 data segment
    dq 0x00CFF2000000FFFF

    ; TSS descriptor (0x28) - will be filled in by kernel
    dq 0x0000000000000000
    dq 0x0000000000000000

gdt_end:

gdt_descriptor:
    dw gdt_end - gdt_start - 1
    dd gdt_start

; ============================================
; Constants
; ============================================

KERNEL_BASE          equ 0x100000

; ============================================
; Data Section
; ============================================

stage2_msg:          db 'CyanxOS Stage 2 Bootloader', 13, 10, 0
a20_enabled_msg:     db 'A20 line enabled', 13, 10, 0
a20_error_msg:       db 'ERROR: A20 line not enabled', 13, 10, 0
protected_msg:       db 'Protected mode entered', 0
multiboot_found_msg: db 'Multiboot compliant', 0
no_multiboot_msg:    db 'No multiboot', 0

; Padding
times 8192-($-$$) db 0