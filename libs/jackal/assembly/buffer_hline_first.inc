__asm {
    push esi
    push edi
    mov ecx, x2
    sub ecx, x1
    inc ecx
    mov ah, byte ptr first_color
    mov al, byte ptr second_color
    mov ebx, pattern_on
    mov esi, pattern_off
    mov edi, bits
    mov edx, phase
first_only_next:
    and edx, edx
    js first_only_first
    dec edx
    jne first_only_step
    mov edx, ebx
    jmp first_only_step
first_only_first:
    mov [edi], ah
    inc edx
    jne first_only_step
    mov edx, esi
first_only_step:
    inc edi
    dec ecx
    jne first_only_next
    pop edi
    pop esi
}
