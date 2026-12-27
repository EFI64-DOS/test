; nasm -f bin test/src/absread.asm -o absread.com
; Exercise the DOSX far-call and ordinary INT forms of INT 25h on C:.
bits 16
org 100h
    mov [initial_sp], sp
    mov ax, 3525h
    int 21h
    mov [vector], bx
    mov [vector+2], es

    ; The word below CS:IP belongs to the caller. It is not FLAGS.
    push word 4140h
    mov ax, 2
    mov bx, buffer
    mov cx, 1
    xor dx, dx
    call far [vector]
    jc fail
    pop ax
    cmp ax, 4140h
    jne fail
    cmp word [buffer+11], 512
    jne fail
    cmp word [buffer+510], 0aa55h
    jne fail

    ; An INT leaves its original flags word for the caller to discard.
    mov [packet+8], ds
    mov ax, 2
    mov bx, packet
    mov cx, 0ffffh
    stc
    int 25h
    jc fail
    pop ax
    test ax, 1
    jz fail
    push ds
    pop es
    mov si, buffer
    mov di, second
    mov cx, 256
    cld
    repe cmpsw
    jne fail

    ; A sector beyond the mounted partition must fail.
    mov dword [packet], 0ffffffffh
    mov ax, 2
    mov bx, packet
    mov cx, 0ffffh
    clc
    int 25h
    jnc fail
    pop ax
    test ax, 1
    jnz fail
    cmp sp, [initial_sp]
    jne fail
    mov ax, 4c00h
    int 21h
fail:
    mov sp, [initial_sp]
    mov ax, 4c01h
    int 21h
initial_sp: dw 0
vector: dd 0
packet: dd 0
        dw 1, second, 0
buffer: times 512 db 0
second: times 512 db 0
