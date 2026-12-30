__asm {
    push edi
    push esi
    mov ecx, x2
    sub ecx, x1
    inc ecx
    mov ah, byte ptr first_color
    mov al, byte ptr second_color
    mov ebx, pattern_on
    mov esi, pattern_off
    mov edi, bits
    mov edx, phase
second_only_next:
    and edx, edx
    js second_only_gap
    mov [edi], al
    dec edx
    jne second_only_step
    mov edx, ebx
    jmp second_only_step
second_only_gap:
    inc edx
    jne second_only_step
    mov edx, esi
second_only_step:
    inc edi
    dec ecx
    jne second_only_next
    pop esi
    pop edi
}
