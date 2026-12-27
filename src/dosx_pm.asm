; nasm -f bin test/src/dosx_pm.asm -o pmtest.com
; Run under EFI64-DOS. Exercise the 386 transitions used by DOSX.
bits 16
org 100h
    cli
    mov [saved_sp], sp
    mov ax, cs
    mov [resume_seg], ax
    movzx eax, ax
    shl eax, 4
    mov di, kernel_code
    mov cx, 4
.bases:
    mov [di+2], ax
    mov edx, eax
    shr edx, 16
    mov [di+4], dl
    add di, 8
    loop .bases
    add eax, gdt
    mov [gdtr+2], eax
    add eax, task-gdt
    mov [task_desc+2], ax
    shr eax, 16
    mov [task_desc+4], al
    lgdt [gdtr]
    mov eax, cr0
    or al, 1
    mov cr0, eax
    jmp 8:kernel

kernel:
    mov ax, 16
    mov ss, ax
    mov ds, ax
    mov ax, 40
    ltr ax
    ; Ring 3 can still access the data segment loaded at RPL zero.
    mov ax, 32
    mov es, ax
    mov ax, 35
    mov ds, ax
    push ax
    push word 0xff00
    push word 2
    push word 27
    push word user
    iret

user:
    ; Duplicate overrides must still select 32-bit operands and addresses.
    xor eax, eax
    db 66h
    mov eax, 12340000h
    cmp eax, 12340000h
    jne fail
    mov edx, 4
    db 67h
    mov ax, [cs:edx + .table]
    cmp ax, 1899h
    jne fail
    jmp short .done
.table: dw 0, 0, 1899h
.done:
    mov eax, 80000001h
    mov ebx, 2
    mul ebx
    jnc fail
    cmp edx, 1
    jne fail
    cmp eax, 2
    jne fail
    div ebx
    cmp eax, 80000001h
    jne fail
    mov eax, -70000
    imul ebx
    jo fail
    cmp edx, -1
    jne fail
    idiv ebx
    cmp eax, -70000
    jne fail
    xor edx, edx
    xor ax, ax
    mov fs, ax
    mov gs, ax
    mov ax, es
    cmp ax, 32
    jne fail
    mov ax, ss
    cmp ax, 35
    jne fail
    verw ax
    jnz fail
    mov ax, cs
    cmp ax, 27
    jne fail
    verr ax
    jnz fail
    verw ax
    jz fail
    mov eax, [sample]
    xor esi, esi
    xchg eax, esi
    cmp esi, 0x12345678
    jne fail
    mov [sample], eax
    cmp dword [sample], 0
    jne fail
    mov [sample], esi
    push dword [sample]
    pop esi
    cmp esi, 0x12345678
    jne fail
    cmp sp, 0xff00
    jne fail
    mov ecx, 0x20000
    shr ecx, 16
    cmp cx, 2
    jne fail
    ; A displaced MOV must preserve the preceding list link.
    mov esi, sample
    mov dword [esi+4], 0x1234abcd
    cmp dword [sample], 0x12345678
    jne fail
    cmp dword [sample+4], 0x1234abcd
    jne fail
    lea edi, [esi+ecx*4-8]
    cmp edi, esi
    jne fail
    xor eax, eax
    db 0xf3, 0x67, 0x66, 0xab  ; rep a32 stosd
    cmp dword [sample+4], 0
    jne fail
    mov eax, 0x10000
    test eax, 0xffff0000
    jz fail
    neg eax
    cmp eax, 0xffff0000
    jne fail
    btr eax, 16
    jnc fail
    mov ax, 59
    lar cx, ax
    jnz fail
    test ch, 0x80
    jnz fail
    mov byte [result], 0
fail:
    call 51:0
    ud2

inner:
    cmp sp, 0xfef8
    jne bad
    mov ax, ss
    cmp ax, 16
    je leave_pm
bad:
    mov byte [result], 1
leave_pm:
    mov eax, cr0
    and al, 0xfe
    mov cr0, eax
    db 0xea
    dw resume
resume_seg: dw 0
resume:
    mov ax, cs
    mov ds, ax
    mov es, ax
    mov ss, ax
    mov sp, [saved_sp]
    sti
    mov al, [result]
    mov ah, 0x4c
    int 0x21

sample: dd 0x12345678, 0
saved_sp: dw 0
result: db 1
gdtr: dw gdt_end-gdt-1
    dd 0
gdt: dq 0
kernel_code: dq 0x00009a000000ffff
    dq 0x000092000000ffff
    dq 0x0000fa000000ffff
    dq 0x0000f2000000ffff
task_desc: dq 0x000081000000002b
    dw inner, 8, 0xe400, 0
    dq 0x00007a000000ffff  ; absent ring-3 code segment
gdt_end:
task: dw 0, 0xff00, 16
    times 38 db 0
