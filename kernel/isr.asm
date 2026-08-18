; CyanxOS - ISR/IRQ Stub Handlers
; Generates ISR stubs for CPU exceptions (0-31) and IRQ stubs (32-47)

[BITS 32]

; Common ISR handler - pushes error code and interrupt number
extern _isr_handler
extern _irq_handler

; Macro for ISR stub without error code
%macro ISR_NOERRCODE 1
global _isr%1
_isr%1:
    cli
    push 0              ; Push dummy error code
    push %1             ; Push interrupt number
    jmp isr_common_stub
%endmacro

; Macro for ISR stub with error code
%macro ISR_ERRCODE 1
global _isr%1
_isr%1:
    cli
    push %1             ; Push interrupt number (error code already pushed by CPU)
    jmp isr_common_stub
%endmacro

; Macro for IRQ stub
%macro IRQ_HANDLER 1
global _irq%1
_irq%1:
    cli
    push 0              ; Push dummy error code
    push %1 + 32        ; Push interrupt number (IRQ0 = INT 32)
    jmp irq_common_stub
%endmacro

; CPU Exception stubs (ISR 0-31)
; Some exceptions push error code automatically, others don't
ISR_NOERRCODE 0     ; Division By Zero
ISR_NOERRCODE 1     ; Debug
ISR_NOERRCODE 2     ; Non Maskable Interrupt
ISR_NOERRCODE 3     ; Breakpoint
ISR_NOERRCODE 4     ; Overflow
ISR_NOERRCODE 5     ; BOUND Range Exceeded
ISR_NOERRCODE 6     ; Invalid Opcode
ISR_NOERRCODE 7     ; Device Not Available
ISR_ERRCODE   8     ; Double Fault (has error code)
ISR_NOERRCODE 9     ; Coprocessor Segment Overrun
ISR_ERRCODE   10    ; Invalid TSS (has error code)
ISR_ERRCODE   11    ; Segment Not Present (has error code)
ISR_ERRCODE   12    ; Stack Segment Fault (has error code)
ISR_ERRCODE   13    ; General Protection Fault (has error code)
ISR_ERRCODE   14    ; Page Fault (has error code)
ISR_NOERRCODE 15    ; Reserved
ISR_NOERRCODE 16    ; x87 FPU Error
ISR_ERRCODE   17    ; Alignment Check (has error code)
ISR_NOERRCODE 18    ; Machine Check
ISR_NOERRCODE 19    ; SIMD Floating-Point Exception
ISR_NOERRCODE 20    ; Virtualization Exception
ISR_ERRCODE   21    ; Control Protection Exception (has error code)
ISR_NOERRCODE 22    ; Reserved
ISR_NOERRCODE 23    ; Reserved
ISR_NOERRCODE 24    ; Reserved
ISR_NOERRCODE 25    ; Reserved
ISR_NOERRCODE 26    ; Reserved
ISR_NOERRCODE 27    ; Reserved
ISR_NOERRCODE 28    ; Hypervisor Injection Exception
ISR_ERRCODE   29    ; VMM Communication Exception (has error code)
ISR_ERRCODE   30    ; Security Exception (has error code)
ISR_NOERRCODE 31    ; Reserved

; IRQ stubs (IRQ 0-15, mapped to INT 32-47)
IRQ_HANDLER 0      ; Timer
IRQ_HANDLER 1      ; Keyboard
IRQ_HANDLER 2      ; Cascade
IRQ_HANDLER 3      ; COM2
IRQ_HANDLER 4      ; COM1
IRQ_HANDLER 5      ; LPT2
IRQ_HANDLER 6      ; Floppy
IRQ_HANDLER 7      ; LPT1
IRQ_HANDLER 8      ; RTC
IRQ_HANDLER 9      ; Free
IRQ_HANDLER 10     ; Free
IRQ_HANDLER 11     ; Free
IRQ_HANDLER 12     ; PS2 Mouse
IRQ_HANDLER 13     ; FPU
IRQ_HANDLER 14     ; Primary ATA
IRQ_HANDLER 15     ; Secondary ATA

; Common ISR stub - saves CPU state and calls C handler
section .text
isr_common_stub:
    ; Save all registers
    pusha              ; Push EAX, ECX, EDX, EBX, ESP, EBP, ESI, EDI
    
    push ds
    push es
    push fs
    push gs
    
    ; Load kernel data segments
    mov ax, 0x10       ; Kernel data segment
    mov ds, ax
    mov es, ax
    mov fs, ax
    mov gs, ax
    
    ; Push stack pointer as argument
    push esp
    
    ; Call C handler
    call _isr_handler
    
    ; Clean up argument
    add esp, 4
    
    ; Restore segments
    pop gs
    pop fs
    pop es
    pop ds
    
    ; Restore registers
    popa
    
    ; Clean up error code and interrupt number
    add esp, 8
    
    ; Return from interrupt
    iret

; Common IRQ stub - saves CPU state and calls C handler
irq_common_stub:
    ; Save all registers
    pusha
    
    push ds
    push es
    push fs
    push gs
    
    ; Load kernel data segments
    mov ax, 0x10
    mov ds, ax
    mov es, ax
    mov fs, ax
    mov gs, ax
    
    ; Push stack pointer as argument
    push esp
    
    ; Call C handler
    call _irq_handler
    
    ; Clean up argument
    add esp, 4
    
    ; Restore segments
    pop gs
    pop fs
    pop es
    pop ds
    
    ; Restore registers
    popa
    
    ; Clean up error code and interrupt number
    add esp, 8
    
    ; Return from interrupt
    iret