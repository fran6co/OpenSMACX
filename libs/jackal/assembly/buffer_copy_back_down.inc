__asm {
    pushf
    push edi
    push esi
    std
    mov edi, destination
    mov esi, source
    mov eax, height
    mov ebx, destination_stride
    add ebx, width
    mov edx, source_stride
    add edx, width
    mov ecx, width
    push ebp
    mov ebp, ecx
    shr ebp, 2
    and ecx, 3
    mov BufferCopyRemainder, ecx
    add esi, ecx
    add edi, ecx
copy_back_down_row:
    mov ecx, ebp
    rep movsd
    mov ecx, BufferCopyRemainder
    rep movsb
    add esi, edx
    add edi, ebx
    dec eax
    jne copy_back_down_row
    pop ebp
    pop esi
    pop edi
    popf
    cld
}
