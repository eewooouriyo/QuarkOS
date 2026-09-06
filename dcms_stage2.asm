BITS 16
ORG 0x8000
%define KERNEL_LBA 33
%define KERNEL_SECTORS 64
%define KERNEL_SEG 0x1000
stage2_start:
 cli
 xor ax,ax
 mov ds,ax
 mov es,ax
 mov ss,ax
 mov sp,0x7C00
 sti
 mov [boot_drive],dl
 call clear
 call banner
main:
 call prompt
 call readline
 call dispatch
 jmp main
boot_drive db 0
input_len db 0
input times 128 db 0
banner db 13,10,'========================================',13,10,' D-CMC 1.0',13,10,' D-tech CoMmand Console',13,10,' D-OS 1.0 boot environment',13,10,'========================================',13,10,0
prompt_text db 'D-CMC> ',0
help_text db 'HELP INFO VER MEM DISK CHECK CLEAR BOOT REBOOT HALT',13,10,0
unknown_text db 'Unknown command. Type HELP.',13,10,0
info_text db 'D-CMC: BIOS real-mode boot console.',13,10,'Stage 2: 0x8000. Kernel: LBA 33.',13,10,0
ver_text db 'D-CMC 1.0.0 / D-OS 1.0',13,10,0
mem_text db 'Conventional memory: ',0
kb_text db ' KB',13,10,0
disk_text db 'EDD: ',0
disk_ok db 'available',13,10,0
disk_bad db 'unavailable',13,10,0
check_text db 'Kernel header: ',0
check_ok db 'OK',13,10,0
check_bad db 'FAIL',13,10,0
boot_bad db 'D-CMC: kernel load failed.',13,10,0
halt_text db 'CPU halted.',13,10,0
reboot_text db 'Rebooting...',13,10,0
newline_text db 13,10,0
clear:
 mov ax,3
 int 0x10
 ret
banner:
 mov si,banner
 call puts
 ret
prompt:
 mov si,prompt_text
 call puts
 ret
putc:
 mov ah,0x0E
 xor bh,bh
 int 0x10
 ret
puts:
 lodsb
 test al,al
 jz .done
 call putc
 jmp puts
.done: ret
readline:
 mov byte [input_len],0
 mov di,input
.loop:
 xor ah,ah
 int 0x16
 cmp al,13
 je .enter
 cmp al,8
 je .back
 cmp al,32
 jb .loop
 cmp al,126
 ja .loop
 cmp byte [input_len],127
 jae .loop
 stosb
 inc byte [input_len]
 call putc
 jmp .loop
.back:
 cmp byte [input_len],0
 je .loop
 dec di
 dec byte [input_len]
 mov si,erase
 call puts
 jmp .loop
.enter:
 xor al,al
 stosb
 mov si,newline_text
 call puts
 ret
erase db 8,' ',8,0
skip:
 cmp byte [si],' '
 jne .done
 inc si
 jmp skip
.done: ret
upper:
 cmp al,'a'
 jb .done
 cmp al,'z'
 ja .done
 sub al,32
.done: ret
strcmp:
 push ax
 push bx
.next:
 mov al,[si]
 mov bl,[di]
 call upper
 mov dl,al
 mov al,bl
 call upper
 cmp dl,al
 jne .no
 cmp dl,0
 je .yes
 inc si
 inc di
 jmp .next
.yes: stc
 jmp .out
.no: clc
.out: pop bx
 pop ax
 ret
match:
 mov si,input
 call skip
 call strcmp
 ret
dispatch:
 mov di,cmd_help
 call match
 jc do_help
 mov di,cmd_info
 call match
 jc do_info
 mov di,cmd_ver
 call match
 jc do_ver
 mov di,cmd_mem
 call match
 jc do_mem
 mov di,cmd_disk
 call match
 jc do_disk
 mov di,cmd_check
 call match
 jc do_check
 mov di,cmd_clear
 call match
 jc do_clear
 mov di,cmd_boot
 call match
 jc do_boot
 mov di,cmd_reboot
 call match
 jc do_reboot
 mov di,cmd_halt
 call match
 jc do_halt
 mov si,unknown_text
 call puts
 ret
do_help: mov si,help_text
 call puts
 ret
do_info: mov si,info_text
 call puts
 ret
do_ver: mov si,ver_text
 call puts
 ret
do_mem:
 mov si,mem_text
 call puts
 int 0x12
 call print_u16
 mov si,kb_text
 call puts
 ret
do_disk:
 mov si,disk_text
 call puts
 call edd
 ret
do_check:
 mov si,check_text
 call puts
 call check_kernel
 ret
do_clear:
 call clear
 call banner
 ret
do_boot:
 call load_kernel
 jc .fail
 jmp 0x1000:0
.fail:
 mov si,boot_bad
 call puts
 ret
do_reboot:
 mov si,reboot_text
 call puts
 int 0x19
 jmp $
do_halt:
 mov si,halt_text
 call puts
 cli
.h: hlt
 jmp .h
edd:
 mov dl,[boot_drive]
 mov ah,0x41
 mov bx,0x55AA
 int 0x13
 jc .bad
 cmp bx,0xAA55
 jne .bad
 test cx,1
 jz .bad
 mov si,disk_ok
 call puts
 ret
.bad:
 mov si,disk_bad
 call puts
 ret
check_kernel:
 mov si,dap_check
 mov dl,[boot_drive]
 mov ah,0x42
 int 0x13
 jc .bad
 cmp word [kernel_check],0x4444
 jne .bad
 mov si,check_ok
 call puts
 ret
.bad:
 mov si,check_bad
 call puts
 ret
load_kernel:
 mov si,dap_kernel
 mov dl,[boot_drive]
 mov ah,0x42
 int 0x13
 jc .fail
 clc
 ret
.fail: stc
 ret
print_u16:
 push ax
 push bx
 push cx
 push dx
 xor cx,cx
 mov bx,10
 test ax,ax
 jnz .div
 mov al,'0'
 call putc
 jmp .done
.div:
 xor dx,dx
 div bx
 push dx
 inc cx
 test ax,ax
 jnz .div
.out:
 pop dx
 add dl,'0'
 mov al,dl
 call putc
 loop .out
.done:
 pop dx
 pop cx
 pop bx
 pop ax
 ret
cmd_help db 'HELP',0
cmd_info db 'INFO',0
cmd_ver db 'VER',0
cmd_mem db 'MEM',0
cmd_disk db 'DISK',0
cmd_check db 'CHECK',0
cmd_clear db 'CLEAR',0
cmd_boot db 'BOOT',0
cmd_reboot db 'REBOOT',0
cmd_halt db 'HALT',0
dap_check:
 db 0x10,0
 dw 1
 dw kernel_check
 dw 0
 dq KERNEL_LBA
dap_kernel:
 db 0x10,0
 dw KERNEL_SECTORS
 dw 0
 dw KERNEL_SEG
 dq KERNEL_LBA
kernel_check equ 0x7000
times 16384-($-$$) db 0
