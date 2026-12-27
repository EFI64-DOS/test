; nasm -f bin test/src/launchdx.asm -o launchdx.com
; Run \launchdx.com from C:\WINDOWS on a test copy of the Setup disk.
; Match Setup's parent allocation and command tail. The serial trace should
; show DOSX entering at 08B5:0010 and executing KRNL386.EXE.
bits 16
org 100h
    mov sp, 580h
    mov bx, 59h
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
    mov ah, 4ch
    int 21h
fail:
    mov ax, 4cffh
    int 21h

block: dw 0, tail, 0, 5ch, 0, 6ch, 0
program: db 'C:\WINDOWS\system\dosx.exe', 0
tail: db tail_end-tail-1, '  krnl386.exe /b /q:/winin /3 /i:1'
tail_end: db 13
