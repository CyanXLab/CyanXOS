; CyanxOS - IDT (Interrupt Descriptor Table) Setup
; Production-grade interrupt handling for x86

[BITS 32]

section .text

global idt_load
global idt_set_gate
global idt_flush

extern idt_descriptor
extern idt_entries

; Load IDT
idt_load:
    lidt [idt_descriptor]
    ret

; Set an IDT gate
; Parameters:
;   [esp+4]  - interrupt number
;   [esp+8]  - handler address
;   [esp+12] - selector
;   [esp+16] - type attributes
idt_set_gate:
    push ebp
    mov ebp, esp
    push edi
    push eax
    push ebx
    push ecx

    ; Get interrupt number
    mov eax, [ebp + 8]         ; Interrupt number
    mov edi, idt_entries

    ; Each IDT entry is 8 bytes
    shl eax, 3
    add edi, eax

    ; Get handler address
    mov ebx, [ebp + 12]        ; Handler address
    mov [edi], bx              ; Offset low (bits 0-15)

    ; Get selector
    mov bx, [ebp + 16]         ; Selector
    mov [edi + 2], bx          ; Selector

    ; Get type attributes
    mov cl, [ebp + 20]         ; Type attributes
    mov [edi + 5], cl          ; Type/attributes

    ; Reserved byte (must be 0)
    mov byte [edi + 4], 0

    ; Offset high (bits 16-31)
    shr ebx, 16
    mov [edi + 6], bx

    pop ecx
    pop ebx
    pop eax
    pop edi
    pop ebp
    ret

idt_flush:
    lidt [idt_descriptor]
    ret

; ============================================
; Interrupt Handler Stubs
; ============================================

; Macro to create interrupt handler stubs
%macro ISR_NOERRCODE 1
global isr%1
isr%1:
    push dword 0               ; Dummy error code
    push dword %1              ; Interrupt number
    jmp isr_common_stub
%endmacro

%macro ISR_ERRCODE 1
global isr%1
isr%1:
    push dword %1              ; Interrupt number
    jmp isr_common_stub
%endmacro

%macro IRQ 2
global irq%1
irq%1:
    push dword 0               ; Dummy error code
    push dword %2              ; Remapped IRQ number
    jmp irq_common_stub
%endmacro

; CPU Exception Handlers (0-31)
ISR_NOERRCODE 0    ; Divide by zero
ISR_NOERRCODE 1    ; Debug
ISR_NOERRCODE 2    ; Non-maskable interrupt
ISR_NOERRCODE 3    ; Breakpoint
ISR_NOERRCODE 4    ; Overflow
ISR_NOERRCODE 5    ; Bound range exceeded
ISR_NOERRCODE 6    ; Invalid opcode
ISR_NOERRCODE 7    ; Device not available
ISR_ERRCODE   8    ; Double fault
ISR_NOERRCODE 9    ; Coprocessor segment overrun
ISR_ERRCODE   10   ; Invalid TSS
ISR_ERRCODE   11   ; Segment not present
ISR_ERRCODE   12   ; Stack-segment fault
ISR_ERRCODE   13   ; General protection fault
ISR_ERRCODE   14   ; Page fault
ISR_NOERRCODE 15   ; Reserved
ISR_NOERRCODE 16   ; x87 FPU error
ISR_ERRCODE   17   ; Alignment check
ISR_NOERRCODE 18   ; Machine check
ISR_NOERRCODE 19   ; SIMD floating-point exception
ISR_NOERRCODE 20   ; Virtualization exception
ISR_ERRCODE   21   ; Control protection exception
ISR_NOERRCODE 22   ; Reserved
ISR_NOERRCODE 23   ; Reserved
ISR_NOERRCODE 24   ; Reserved
ISR_NOERRCODE 25   ; Reserved
ISR_NOERRCODE 26   ; Reserved
ISR_NOERRCODE 27   ; Reserved
ISR_NOERRCODE 28   ; Hypervisor injection exception
ISR_ERRCODE   29   ; VMM communication exception
ISR_ERRCODE   30   ; Security exception
ISR_NOERRCODE 31   ; Reserved

; IRQ Handlers (32-47)
IRQ 0,  32        ; Timer
IRQ 1,  33        ; Keyboard
IRQ 2,  34        ; Cascade
IRQ 3,  35        ; COM2
IRQ 4,  36        ; COM1
IRQ 5,  37        ; LPT2
IRQ 6,  38        ; Floppy
IRQ 7,  39        ; LPT1
IRQ 8,  40        ; RTC
IRQ 9,  41        ; ACPI
IRQ 10, 42        ; Open
IRQ 11, 43        ; Open
IRQ 12, 44        ; Mouse
IRQ 13, 45        ; FPU
IRQ 14, 46        ; Primary ATA
IRQ 15, 47        ; Secondary ATA

; ============================================
; Common Interrupt Handlers
; ============================================

extern isr_handler
extern irq_handler

; ISR common stub
isr_common_stub:
    ; Save segment registers
    push ds
    push es
    push fs
    push gs

    ; Save general purpose registers
    pusha

    ; Load kernel data segment
    mov ax, 0x10
    mov ds, ax
    mov es, ax
    mov fs, ax
    mov gs, ax

    ; Call C handler
    push esp                    ; Pass stack pointer
    call isr_handler
    add esp, 4

    ; Restore registers
    popa
    pop gs
    pop fs
    pop es
    pop ds

    ; Remove error code and interrupt number
    add esp, 8

    ; Return from interrupt
    iret

; IRQ common stub
irq_common_stub:
    ; Save segment registers
    push ds
    push es
    push fs
    push gs

    ; Save general purpose registers
    pusha

    ; Load kernel data segment
    mov ax, 0x10
    mov ds, ax
    mov es, ax
    mov fs, ax
    mov gs, ax

    ; Call C handler
    push esp                    ; Pass stack pointer
    call irq_handler
    add esp, 4

    ; Restore registers
    popa
    pop gs
    pop fs
    pop es
    pop ds

    ; Remove error code and interrupt number
    add esp, 8

    ; Return from interrupt
    iret

section .data

; IDT Descriptor
idt_descriptor:
    dw 2047                     ; Size (256 entries * 8 bytes - 1)
    dd idt_entries              ; Address

; Reserve space for IDT entries (256 * 8 bytes)
section .bss
align 4
idt_entries:
    resb 2048