__asm {
    pushf
    push edi
    push esi
    std
    mov edi, destination
    mov esi, source
    mov eax, height
    mov ebx, destination_stride
    sub ebx, width
    mov edx, source_stride
    sub edx, width
    mov ecx, width
    push ebp
    mov ebp, ecx
    shr ebp, 2
    and ecx, 3
    mov BufferCopyRemainder, ecx
    add esi, ecx
    add edi, ecx
copy_back_up_row:
    mov ecx, ebp
    rep movsd
    mov ecx, BufferCopyRemainder
    rep movsb
    sub esi, edx
    sub edi, ebx
    dec eax
    jne copy_back_up_row
    pop ebp
    pop esi
    pop edi
    popf
    cld
}
