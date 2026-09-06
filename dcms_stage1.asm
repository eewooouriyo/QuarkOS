BITS 16
ORG 0x7C00
start:
 cli
 xor ax,ax
 mov ds,ax
 mov es,ax
 mov ss,ax
 mov sp,0x7C00
 sti
 mov [boot_drive],dl
 mov ah,0x41
 mov bx,0x55AA
 int 0x13
 jc disk_error
 cmp bx,0xAA55
 jne disk_error
 test cx,1
 jz disk_error
 mov si,dap_stage2
 mov dl,[boot_drive]
 mov ah,0x42
 int 0x13
 jc disk_error
 mov dl,[boot_drive]
 jmp 0x0000:0x8000
disk_error:
 mov si,msg_error
 call print
 cli
.hang: hlt
 jmp .hang
print:
 lodsb
 test al,al
 jz .done
 mov ah,0x0E
 xor bh,bh
 int 0x10
 jmp print
.done: ret
boot_drive db 0
dap_stage2:
 db 0x10,0
 dw 32
 dw 0x8000
 dw 0
 dq 1
msg_error db 'D-CMC: disk read/EDD failure.',13,10,0
times 510-($-$$) db 0
dw 0xAA55
