; CyanxOS Bootloader - Stage 1 (MBR)
; Production-grade bootloader for x86 architecture
; Loads Stage 2 and switches to protected mode

[BITS 16]
[ORG 0x7C00]

; Boot sector constants
BOOT_MAGIC         equ 0xAA55
SECTOR_SIZE        equ 512
STAGE2_LOAD_SEG    equ 0x8000    ; Stage 2 loaded at 0x8000:0x0000
STAGE2_SECTORS     equ 16       ; Number of sectors to load
KERNEL_LOAD_SEG    equ 0x1000    ; Kernel temporary location
KERNEL_LOAD_OFFSET equ 0x0000

; FAT12/16 BPB (BIOS Parameter Block) - for USB boot compatibility
section .boot
start:
    jmp short boot_start
    nop

; BPB structure - 62 bytes for USB/floppy boot
bpb:
    .OEMName           db 'CyanxOS '
    .BytesPerSector    dw 512
    .SectorsPerCluster db 1
    .ReservedSectors   dw 1
    .NumFATs           db 2
    .RootEntries       dw 224
    .TotalSectors      dw 2880
    .MediaDesc         db 0xF0
    .SectorsPerFAT     dw 9
    .SectorsPerTrack   dw 18
    .NumHeads          dw 2
    .HiddenSectors    dd 0
    .LargeSectors     dd 0
    .DriveNumber      db 0
    .Reserved         db 0
    .Signature        db 0x29
    .VolumeSerial     dd 0x20240425
    .VolumeLabel      db 'CyanxOS    '
    .FileSystem       db 'FAT12   '

boot_start:
    ; Setup segments and stack
    cli                         ; Disable interrupts
    xor ax, ax
    mov ds, ax
    mov es, ax
    mov ss, ax
    mov sp, 0x7C00             ; Stack grows down from 0x7C00
    mov bp, sp

    ; Save boot drive number
    mov [bpb.DriveNumber], dl
    mov [boot_drive], dl

    ; Display boot message
    mov si, boot_msg
    call print_string_16

    ; Check for required CPU features
    call check_cpuid
    call check_long_mode_compat

    ; Reset disk system
    xor ax, ax
    mov dl, [boot_drive]
    int 0x13
    jc disk_error

    ; Load Stage 2 bootloader
    mov si, loading_stage2_msg
    call print_string_16

    mov ax, STAGE2_LOAD_SEG
    mov es, ax
    xor bx, bx                  ; ES:BX = destination
    mov ah, 0x02                ; BIOS read sectors function
    mov al, STAGE2_SECTORS      ; Number of sectors
    mov ch, 0                   ; Cylinder 0
    mov cl, 2                   ; Start from sector 2 (sector 1 is MBR)
    mov dh, 0                   ; Head 0
    mov dl, [boot_drive]
    int 0x13
    jc disk_error

    ; Verify Stage 2 loaded
    cmp al, STAGE2_SECTORS
    jne disk_error

    ; Jump to Stage 2
    mov si, stage2_loaded_msg
    call print_string_16

    jmp STAGE2_LOAD_SEG:0x0000

; ============================================
; Real Mode Functions
; ============================================

; Check for CPUID support
check_cpuid:
    pushfd
    pop eax
    mov ecx, eax
    xor eax, 1 << 21           ; Flip ID bit
    push eax
    popfd
    pushfd
    pop eax
    push ecx
    popfd
    xor eax, ecx
    shr eax, 21
    and eax, 1
    test eax, eax
    jz .no_cpuid
    ret
.no_cpuid:
    mov si, cpuid_error_msg
    call print_string_16
    jmp hang

; Check for compatibility with protected/long mode
check_long_mode_compat:
    mov eax, 0x80000000
    cpuid
    cmp eax, 0x80000001
    jb .no_long_mode

    mov eax, 0x80000001
    cpuid
    test edx, 1 << 29          ; Long mode bit
    jz .no_long_mode
    ret

.no_long_mode:
    mov si, long_mode_error_msg
    call print_string_16
    jmp hang

; Print string in 16-bit mode
print_string_16:
    pusha
    mov ah, 0x0E               ; BIOS teletype output
.loop:
    lodsb
    test al, al
    jz .done
    int 0x10
    jmp .loop
.done:
    popa
    ret

; Print hex byte
print_hex_16:
    pusha
    mov cx, 2
    mov bl, al
.loop:
    rol bl, 4
    mov al, bl
    and al, 0x0F
    add al, '0'
    cmp al, '9'
    jle .print
    add al, 7
.print:
    mov ah, 0x0E
    int 0x10
    loop .loop
    popa
    ret

; Disk error handler
disk_error:
    mov si, disk_error_msg
    call print_string_16
    mov al, ah
    call print_hex_16
    call print_newline_16

hang:
    cli
    hlt
    jmp hang

; Print newline
print_newline_16:
    pusha
    mov ax, 0x0E0D
    int 0x10
    mov al, 0x0A
    int 0x10
    popa
    ret

; ============================================
; Data Section
; ============================================

boot_msg:              db 13, 10, 'CyanxOS Bootloader v1.0', 13, 10, 0
loading_stage2_msg:    db 'Loading Stage 2...', 13, 10, 0
stage2_loaded_msg:      db 'Stage 2 loaded, jumping...', 13, 10, 0
disk_error_msg:        db 'Disk error: ', 0
cpuid_error_msg:       db 'ERROR: CPUID not supported', 13, 10, 0
long_mode_error_msg:   db 'ERROR: Long mode not supported', 13, 10, 0

boot_drive:            db 0

; Padding and signature
times 510-($-$$) db 0
dw BOOT_MAGIC