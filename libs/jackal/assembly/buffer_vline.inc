__asm {
    push edi
    mov ecx, y2
    sub ecx, y1
    inc ecx
    mov ah, byte ptr color
    mov ebx, pitch
    mov edi, pixel
column_fill:
    mov [edi], ah
    add edi, ebx
    loop column_fill
    pop edi
}
