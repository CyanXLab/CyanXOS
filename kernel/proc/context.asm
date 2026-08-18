; CyanxOS - Process Context Switch Assembly
; Production-grade context switching for x86

[BITS 32]

section .text

global _context_switch
global _load_thread_context
global _thread_entry

extern _current_thread
extern _current_proc

; Context switch from prev to next thread
; void context_switch(thread_t *prev, thread_t *next)
_context_switch:
    push ebp
    mov ebp, esp

    ; Save current thread context
    push ebx
    push esi
    push edi
    push ebp

    ; Get prev and next thread pointers
    mov esi, [ebp + 8]          ; prev thread
    mov edi, [ebp + 12]         ; next thread

    ; Save prev ESP and EBP
    mov eax, esp
    mov [esi + 4], eax          ; thread.esp
    mov [esi + 8], eax          ; thread.ebp (same as esp for simplicity)

    ; Load next ESP
    mov eax, [edi + 4]          ; thread.esp
    mov ebp, eax

    ; Restore next thread context
    pop ebp
    pop edi
    pop esi
    pop ebx

    ; Return to next thread
    ret

; Load initial thread context
; void load_thread_context(thread_t *thread)
_load_thread_context:
    push ebp
    mov ebp, esp

    mov edi, [ebp + 8]          ; thread pointer

    ; Load thread ESP
    mov eax, [edi + 4]          ; thread.esp
    mov esp, eax

    ; Restore registers from stack (cpu_state_t structure)
    ; The stack was initialized with a cpu_state_t in thread_create

    pop gs
    pop fs
    pop es
    pop ds
    popa

    ; Skip error code and interrupt number (they're 0 for initial thread)
    add esp, 8

    ; Return to thread entry point
    iret

; Thread entry point wrapper
; Calls the actual thread function
_thread_entry:
    ; This is called when a new thread first runs
    ; The EIP should point to the actual thread function

    ; Enable interrupts
    sti

    ; Call thread function
    ; The function pointer should be at the top of the stack
    call [esp - 4]

    ; Thread finished, call exit
    ; extern void thread_exit(void)
    extern _thread_exit
    call _thread_exit

    ; Should never return
    jmp $

section .data

; Nothing here