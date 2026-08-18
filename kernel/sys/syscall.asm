; CyanxOS - System Call Entry Assembly
; INT 0x80 syscall handler

[BITS 32]

section .text

global _syscall_entry

extern _syscall_dispatch

; System call entry point
; User programs invoke: int $0x80
; Arguments: eax=syscall_number, ebx=arg1, ecx=arg2, edx=arg3, esi=arg4, edi=arg5
; All arguments are passed as 32-bit values, no type conversion needed
_syscall_entry:
    ; Save user segment registers
    push ds
    push es
    push fs
    push gs

    ; Save user registers (pusha saves: eax, ecx, edx, ebx, esp, ebp, esi, edi)
    pusha

    ; Load kernel data segment
    mov ax, 0x10               ; Kernel data selector
    mov ds, ax
    mov es, ax
    mov fs, ax
    mov gs, ax

    ; Save user stack and load kernel stack
    ; This is handled by TSS when switching from user mode
    
    ; Call syscall dispatcher
    ; eax = syscall number
    ; ebx = arg1, ecx = arg2, edx = arg3, esi = arg4, edi = arg5
    push edi                   ; arg5
    push esi                   ; arg4
    push edx                   ; arg3
    push ecx                   ; arg2
    push ebx                   ; arg1
    push eax                   ; syscall number
    
    call _syscall_dispatch
    
    ; Clean up stack
    add esp, 24
    
    ; Store return value in eax
    ; The return value from syscall_dispatch is already in eax
    
    ; Restore user registers
    popa

    ; Restore user segment registers
    pop gs
    pop fs
    pop es
    pop ds

    ; Return to user mode
    iret

section .data