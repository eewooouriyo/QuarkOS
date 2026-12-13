
; ============================================================
; QuarkOS BOOTLOADER v0.0.2
; BIOS x86 - 16/32 bits
; NASM
;
; Boot
; Kernel: 0x10000
; ============================================================

BITS 16
ORG 0x7C00

KERNEL_LOAD_SEGMENT equ 0x1000
KERNEL_SECTORS      equ 127

start:
    cli
    xor ax, ax
    mov ds, ax
    mov es, ax
    mov ss, ax
    mov sp, 0x7C00
    sti
    cld

    mov [boot_drive], dl

    mov si, boot_message
    call print_string

    ; Comprobar soporte BIOS Extended Disk Services (EDD).
    mov bx, 0x55AA
    mov ah, 0x41
    mov dl, [boot_drive]
    int 0x13
    jc disk_error

    cmp bx, 0xAA55
    jne disk_error

    test cx, 1
    jz disk_error

    ; Cargar el kernel desde el sector LBA 1.
    mov si, disk_packet
    mov ah, 0x42
    mov dl, [boot_drive]
    int 0x13
    jc disk_error

    ; Activar A20 mediante el puerto del sistema.
    in al, 0x92
    or al, 00000010b
    and al, 11111110b
    out 0x92, al

    ; Entrar en modo protegido de 32 bits.
    cli
    lgdt [gdt_descriptor]

    mov eax, cr0
    or eax, 1
    mov cr0, eax

    jmp 0x08:protected_mode

disk_error:
    mov si, error_message
    call print_string

.hang:
    cli
    hlt
    jmp .hang

print_string:
    lodsb
    test al, al
    jz .done

    mov ah, 0x0E
    mov bx, 0x0007
    int 0x10
    jmp print_string

.done:
    ret

boot_drive db 0

boot_message db 13, 10, 'QuarkOS bootloader', 13, 10
             db 'Loading kernel...', 13, 10, 0

error_message db 13, 10, 'BOOT ERROR: disk read failed.', 13, 10, 0

align 4
disk_packet:
    db 0x10
    db 0
    dw KERNEL_SECTORS
    dw 0x0000
    dw KERNEL_LOAD_SEGMENT
    dq 1

align 8
gdt_start:
    dq 0x0000000000000000
    dq 0x00CF9A000000FFFF
    dq 0x00CF92000000FFFF
gdt_end:

gdt_descriptor:
    dw gdt_end - gdt_start - 1
    dd gdt_start

BITS 32

protected_mode:
    mov ax, 0x10
    mov ds, ax
    mov es, ax
    mov fs, ax
    mov gs, ax
    mov ss, ax

    mov esp, 0x90000
    xor ebp, ebp
    cld

    mov eax, 0x00010000
    jmp eax

BITS 16

times 510 - ($ - $$) db 0
dw 0xAA55
