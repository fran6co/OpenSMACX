__asm {
    push edi
    mov ecx, y2
    sub ecx, y1
    inc ecx
    mov ah, byte ptr color
    mov ebx, pitch
    mov edi, dest
    shr ecx, 1
    shl ebx, 1
dot_fill:
    mov [edi], ah
    add edi, ebx
    loop dot_fill
    pop edi
}
