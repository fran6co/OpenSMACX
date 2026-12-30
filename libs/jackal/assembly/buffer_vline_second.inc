__asm {
    push esi
    push edi
    mov ecx, y2
    sub ecx, y1
    inc ecx
    mov ah, byte ptr first_color
    mov al, byte ptr second_color
    mov ebx, pitch
    mov edi, bits
    mov edx, phase
second_only_next:
    and edx, edx
    js second_only_gap
    mov [edi], al
    dec edx
    jne second_only_step
    mov edx, pattern_on
    jmp second_only_step
second_only_gap:
    inc edx
    jne second_only_step
    mov edx, pattern_off
second_only_step:
    add edi, ebx
    dec ecx
    jne second_only_next
    pop edi
    pop esi
}
