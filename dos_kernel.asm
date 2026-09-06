BITS 16
ORG 0
kernel_start:
 cli
 xor ax,ax
 mov ds,ax
 mov es,ax
 mov ss,ax
 mov sp,0xFF00
 mov word [signature],0x4444
 mov si,msg
 call puts
 lgdt [gdt_desc]
 mov eax,cr0
 or eax,1
 mov cr0,eax
 jmp 0x08:protected
puts:
 lodsb
 test al,al
 jz .done
 mov ah,0x0E
 xor bh,bh
 int 0x10
 jmp puts
.done: ret
signature dw 0x4444
msg db 13,10,'D-OS 1.0 kernel loaded.',13,10,0
gdt:
 dq 0
 dw 0xFFFF,0
 db 0,0x9A,0xCF,0
 dw 0xFFFF,0
 db 0,0x92,0xCF,0
gdt_end:
gdt_desc:
 dw gdt_end-gdt-1
 dd gdt
BITS 32
protected:
 mov ax,0x10
 mov ds,ax
 mov es,ax
 mov ss,ax
 mov esp,0x90000
 mov edi,0xB8000
 mov esi,msg32
.loop:
 lodsb
 test al,al
 jz .halt
 mov ah,0x07
 stosw
 jmp .loop
.halt:
 cli
.h: hlt
 jmp .h
msg32 db 'D-OS 1.0 kernel: protected mode active.',0
times 32768-($-$$) db 0
