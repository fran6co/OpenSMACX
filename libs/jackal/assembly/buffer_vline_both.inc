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
both_next:
    and edx, edx
    js both_first
    mov [edi], al
    dec edx
    jne both_step
    mov edx, pattern_on
    jmp both_step
both_first:
    mov [edi], ah
    inc edx
    jne both_step
    mov edx, pattern_off
both_step:
    add edi, ebx
    dec ecx
    jne both_next
    pop esi
    pop edi
}
