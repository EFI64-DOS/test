; nasm -f bin test/src/execback.asm -o execback.com
; Run in the directory containing execback.com. Only the parent exits 0.
; The child first creates a DOS task without EXEC, as Windows does.
bits 16
org 100h
    cmp byte [80h], 0
    je parent
    mov dx, cs
    add dx, 40h
    mov si, dx
    add si, 10h
    mov ah, 55h
    int 21h
    mov es, dx
    mov word [es:0ah], resumed
    mov [es:0ch], cs
    mov ax, 4c13h
    int 21h
    jmp fail
resumed:
    mov ah, 4dh
    int 21h
    cmp ax, 0013h
    jne fail
    mov ax, 4c2ah
    int 21h
parent:
    mov sp, 400h
    mov bx, 40h
    mov ah, 4ah
    int 21h
    jc fail
    mov [block+4], ds
    mov [block+8], ds
    mov [block+12], ds
    mov bx, block
    mov dx, program
    mov ax, 4b00h
    int 21h
    jc fail
    mov ah, 4dh
    int 21h
    cmp ax, 002ah
    jne fail
    mov ax, 4c00h
    int 21h
fail:
    mov ax, 4c01h
    int 21h
block: dw 0, tail, 0, 5ch, 0, 6ch, 0
program: db 'execback.com', 0
tail: db 2, ' x', 13
