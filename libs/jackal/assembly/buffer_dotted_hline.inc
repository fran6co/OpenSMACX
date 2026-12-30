__asm {
    push edi
    mov ecx, x2
    sub ecx, x1
    inc ecx
    mov ah, byte ptr color
    mov edi, dest
    shr ecx, 1
dot_fill:
    mov [edi], ah
    add edi, 2
    loop dot_fill
    pop edi
}
