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
both_next:
    and edx, edx
    js both_first
    mov [edi], al
    dec edx
    jne both_step
    mov edx, ebx
    jmp both_step
both_first:
    mov [edi], ah
    inc edx
    jne both_step
    mov edx, esi
both_step:
    inc edi
    dec ecx
    jne both_next
    pop edi
    pop esi
}
