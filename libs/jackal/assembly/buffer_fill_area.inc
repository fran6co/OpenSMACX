__asm {
    pushf
    push edi
    push esi
    cld
    mov edi, destination
    mov edx, width
    mov ebx, edx
    and ebx, 3
    shr edx, 2
    mov cl, byte ptr color
    mov al, cl
    mov ah, cl
    shl eax, 0x10
    mov al, cl
    mov ah, cl
    mov ecx, rows
    push ebp
    mov ebp, ecx
fill_row:
    mov ecx, edx
    rep stosd
    mov ecx, ebx
    rep stosb
    add edi, BufferFillPitchGap
    dec ebp
    jne fill_row
    pop ebp
    pop esi
    pop edi
    popf
}
