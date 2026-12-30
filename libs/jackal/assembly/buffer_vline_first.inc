__asm {
    push edi
    push esi
    mov ecx, y2
    sub ecx, y1
    inc ecx
    mov ah, byte ptr first_color
    mov al, byte ptr second_color
    mov ebx, pitch
    mov edi, bits
    mov edx, phase
first_only_next:
    and edx, edx
    js first_only_first
    dec edx
    jne first_only_step
    mov edx, pattern_on
    jmp first_only_step
first_only_first:
    mov [edi], ah
    inc edx
    jne first_only_step
    mov edx, pattern_off
first_only_step:
    add edi, ebx
    dec ecx
    jne first_only_next
    pop esi
    pop edi
}
