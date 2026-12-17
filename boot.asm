[BITS 16]
[ORG 0x7C00]

KERNEL_OFFSET equ 0x10000
SECTORS_TO_READ equ 64          ; 64 sectors = 32,768 bytes (room to grow!)

start:
    mov [BOOT_DRIVE], dl

    ; Set up segments & stack safely below 0x7C00
    xor ax, ax
    mov ds, ax
    mov es, ax
    mov ss, ax
    mov sp, 0x7C00

    ; Clear screen
    mov ah, 0x00
    mov al, 0x03
    int 0x10

    ; Enable Fast A20 gate
    in al, 0x92
    or al, 2
    out 0x92, al

    ; Load kernel to 0x1000:0x0000 (0x10000)
    call disk_load

    ; Switch to protected mode
    cli
    lgdt [gdt_descriptor]
    mov eax, cr0
    or eax, 0x1
    mov cr0, eax
    jmp CODE_SEG:init_pm

[BITS 32]
init_pm:
    mov ax, DATA_SEG
    mov ds, ax
    mov ss, ax
    mov es, ax
    mov fs, ax
    mov gs, ax

    mov ebp, 0x90000
    mov esp, ebp

    ; Call C kernel at 0x10000
    call KERNEL_OFFSET
    jmp $

[BITS 16]
disk_load:
    pusha

    ; Try LBA Extended Read (int 0x13, ah=0x42) first (works on HDD/USB images)
    mov si, dap
    mov ah, 0x42
    mov dl, [BOOT_DRIVE]
    int 0x13
    jnc .done                   ; Success!

    ; Fallback: 1-sector CHS loop (works on 1.44MB floppy images)
    mov ax, 0x1000
    mov es, ax
    xor bx, bx                  ; ES:BX = 0x1000:0x0000 (0x10000)

    mov cx, SECTORS_TO_READ
    mov dl, [BOOT_DRIVE]
    mov dh, 0                   ; Head 0
    mov ch, 0                   ; Cylinder 0
    mov cl, 2                   ; Sector 2

.chs_loop:
    push cx
    mov ah, 0x02
    mov al, 1                   ; Read 1 sector at a time
    int 0x13
    jc disk_error

    add bx, 512                 ; Advance offset by 512 bytes
    inc cl
    cmp cl, 19                  ; 18 sectors per track (1..18)
    jl .next
    mov cl, 1
    inc dh
    cmp dh, 2                   ; 2 heads (0..1)
    jl .next
    mov dh, 0
    inc ch
.next:
    pop cx
    loop .chs_loop

    xor ax, ax
    mov es, ax                  ; Restore ES = 0

.done:
    popa
    ret

disk_error:
    mov si, DISK_ERROR_MSG
    call print_16
    jmp $

print_16:
    pusha
    mov ah, 0x0e
.loop:
    lodsb
    cmp al, 0
    je .done
    int 0x10
    jmp .loop
.done:
    popa
    ret

; Disk Address Packet for LBA read
align 4
dap:
    db 0x10                     ; Packet size (16 bytes)
    db 0                        ; Reserved
    dw SECTORS_TO_READ          ; Number of sectors to read (64 = 32 KB)
    dw 0x0000                   ; Offset  (BX = 0x0000)
    dw 0x1000                   ; Segment (ES = 0x1000 -> 0x10000)
    dq 1                        ; Starting LBA (sector 1, right after boot sector)

; GDT
gdt_start:
    dd 0x0
    dd 0x0

gdt_code:
    dw 0xffff
    dw 0x0
    db 0x0
    db 10011010b
    db 11001111b
    db 0x0

gdt_data:
    dw 0xffff
    dw 0x0
    db 0x0
    db 10010010b
    db 11001111b
    db 0x0

gdt_end:

gdt_descriptor:
    dw gdt_end - gdt_start - 1
    dd gdt_start

CODE_SEG equ gdt_code - gdt_start
DATA_SEG equ gdt_data - gdt_start

BOOT_DRIVE db 0
DISK_ERROR_MSG db "Disk read error!", 0

times 510-($-$$) db 0
dw 0xAA55
