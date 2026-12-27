; nasm -f bin test/src/unlink.asm -o unlink.com
; Run on a scratch disk. Both file deletion requests must fail.
bits 16
org 100h
    mov dx, dirname
    mov ah, 39h
    int 21h
    jc fail
    mov ah, 41h
    int 21h
    jnc fail
    cmp ax, 5
    jne fail
    mov dx, dirname
    mov ah, 3bh
    int 21h
    jc fail
    mov dx, empty
    mov ah, 41h
    int 21h
    jnc fail
    cmp ax, 2
    jne fail
    mov dx, parent
    mov ah, 3bh
    int 21h
    jc fail
    mov dx, dirname
    mov ah, 3ah
    int 21h
    jc fail
    mov ax, 4c00h
    int 21h
fail:
    mov ax, 4c01h
    int 21h
dirname: db 'DELTEST', 0
parent: db '..'
empty: db 0
