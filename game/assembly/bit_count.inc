__asm {
    xor eax, eax
    mov ebx, bitfield
count_loop:
    shr ebx, 1
    je count_done
    adc eax, 0
    jmp count_loop
count_done:
    adc eax, 0
    mov bitfield, eax
}
