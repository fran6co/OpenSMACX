__asm {
    pushf
    push edi
    push esi
    cld
    mov edi, pixels
    mov eax, width
    mov ebx, eax
    xor ecx, ecx
    and ebx, 3
    setne cl
    shr eax, 2
    add eax, ecx
    mov ecx, height
    mul ecx
    mov ecx, eax
    mov dl, byte ptr color
    mov al, dl
    mov ah, dl
    shl eax, 0x10
    mov al, dl
    mov ah, dl
    rep stosd
    pop esi
    pop edi
    popf
}
