; nasm -f bin test/src/keyport.asm -o keyport.com
; Type aab. Read two keys via the controller and the last via the BIOS.
; Exit status 0 means the break codes arrived and no duplicate remained.
bits 16
org 100h
    mov dx, prompt
    mov ah, 9
    int 21h
    cli
    mov si, scans
    mov cx, 4
.poll:
    in al, 64h
    test al, 1
    jz .poll
    in al, 60h
    cmp al, [si]
    jne fail
    inc si
    loop .poll
    sti
    xor ah, ah
    int 16h
    cmp ax, 3062h
    jne fail
    mov ax, 4c00h
    int 21h
fail:
    sti
    mov ax, 4c01h
    int 21h
scans: db 1eh, 9eh, 1eh, 9eh
prompt: db 'Type aab', 13, 10, '$'
