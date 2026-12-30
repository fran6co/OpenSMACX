__asm {
    push esi
    push edi
    mov edi, pixel
    mov esi, table
    mov ebx, row_gap
    mov edx, rows
    mov eax, width
    push ebp
    mov ebp, eax
    xor eax, eax
next_row:
    mov ecx, ebp
next_pixel:
    mov al, [edi]
    mov al, [esi + eax]
    mov [edi], al
    inc edi
    dec ecx
    jne next_pixel
    add edi, ebx
    dec edx
    jne next_row
    pop ebp
    pop edi
    pop esi
}
