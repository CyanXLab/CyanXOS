; CyanxOS - GDT (Global Descriptor Table) Setup
; Production-grade segment descriptor management

[BITS 32]

section .text

; GDT is defined in stage2.asm, but we need runtime GDT manipulation
; for TSS and user space segments

global gdt_load
global gdt_set_tss
global gdt_flush

extern gdt_descriptor
extern gdt_start

; Load GDT
gdt_load:
    lgdt [gdt_descriptor]
    ret

; Set TSS descriptor in GDT
; Parameters:
;   eax - TSS base address
;   ebx - TSS limit
gdt_set_tss:
    push ebp
    mov ebp, esp
    push edi
    push esi

    ; Get TSS descriptor address (6th entry, offset 0x28)
    mov edi, gdt_start
    add edi, 0x28

    ; Create TSS descriptor
    ; Base address (bits 0-15, 16-23, 24-31)
    mov esi, eax

    ; Set limit (bits 0-15)
    mov ax, bx
    mov [edi], ax

    ; Set base (bits 0-15)
    mov [edi + 2], si

    ; Set base (bits 16-23) and access byte
    shr esi, 16
    mov [edi + 4], si
    mov byte [edi + 5], 0x89    ; Present, Ring 0, TSS type

    ; Set limit (bits 16-19), flags, and base (bits 24-31)
    shr ebx, 16
    and ebx, 0x0F
    or ebx, 0x00                ; No granularity (byte-level)
    mov [edi + 6], bl

    mov [edi + 7], al           ; Base bits 24-31

    pop esi
    pop edi
    pop ebp
    ret

; Flush GDT and reload segment selectors
gdt_flush:
    lgdt [gdt_descriptor]
    mov ax, 0x10               ; Data segment
    mov ds, ax
    mov es, ax
    mov fs, ax
    mov gs, ax
    mov ss, ax
    jmp 0x08:gdt_flush_ret

gdt_flush_ret:
    ret

; Load Task Register with TSS selector
global load_tr
load_tr:
    push ebp
    mov ebp, esp
    mov ax, [ebp + 8]          ; TSS selector
    ltr ax
    pop ebp
    ret

section .data

; Additional GDT entries can be added here for LDT, etc.