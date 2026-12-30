__asm {
    pushf
    push edi
    push esi
    cld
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
copy_forward_row:
    mov ecx, ebp
    rep movsd
    mov ecx, BufferCopyRemainder
    rep movsb
    add esi, edx
    add edi, ebx
    dec eax
    jne copy_forward_row
    pop ebp
    pop esi
    pop edi
    popf
}
