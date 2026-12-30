__asm {
    push edi
    push esi
    mov ah, byte ptr old_color
    mov al, byte ptr new_color
    mov edi, pixel
    mov ebx, area_width
    mov ecx, area_height
    mov edx, remainder
next_row:
    mov esi, ebx
next_pixel:
    cmp [edi], ah
    jne keep_pixel
    mov [edi], al
keep_pixel:
    inc edi
    dec esi
    jne next_pixel
    add edi, edx
    dec ecx
    jne next_row
    pop esi
    pop edi
}
