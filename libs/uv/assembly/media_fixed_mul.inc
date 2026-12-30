__asm {
    push edx
    mov edx, factor
    mov eax, value
    imul edx
    shl edx, 16
    shr eax, 16
    adc eax, edx
    pop edx
}
