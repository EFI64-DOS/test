; SPDX-License-Identifier: GPL-2.0-only OR GPL-3.0-or-later
; nasm -f bin dosout.asm -o dosout.com
; nasm -f bin -DMZ dosout.asm -o dosout.exe
bits 16
%ifdef MZ
    ; Two header paragraphs and one relocation for the data segment.
    db 'MZ'
    dw (end_image-$$) % 512, (end_image-$$+511)/512, 1, 2
    dw 20h, 0ffffh, 4, 100h, 0, 0, 0, 1ch, 0
    dw data_segment-entry, 0
entry:
    db 0b8h                     ; mov ax, relocated segment
data_segment: dw 0
    mov ds, ax
    mov dx, message-entry
%else
    org 100h
    mov dx, message
%endif
    mov ah, 9
    int 21h
%ifdef MZ
    mov ax, 4c25h               ; exit 37
%else
    mov ax, 007bh               ; AH=00 must ignore AL and exit 0
%endif
    int 21h
%ifdef MZ
message: db 'MZ relocation OK',13,10,'$'
end_image:
%else
message: db 'COM output OK',13,10,'$'
%endif
