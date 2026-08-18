; System call handler
section .text

; Global symbol for IDT
global syscall_entry

; System call interrupt handler
syscall_entry:
    ; Save all registers
    pusha
    push ds
    push es
    push fs
    push gs

    ; Set up kernel data segments
    mov ax, 0x10
    mov ds, ax
    mov es, ax
    mov fs, ax
    mov gs, ax

    ; Get syscall number from eax
    mov ecx, eax

    ; Get arguments from registers
    mov eax, ebx ; arg1
    mov ebx, ecx ; syscall number
    mov ecx, edx ; arg2
    mov edx, esi ; arg3
    mov esi, edi ; arg4
    mov edi, ebp ; arg5

    ; Call syscall dispatcher
    call syscall_dispatch

    ; Restore registers
    pop gs
    pop fs
    pop es
    pop ds
    popa

    ; Return from interrupt
    iret