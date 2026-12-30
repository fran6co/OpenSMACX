__asm {
    mov edx, numerator
    mov eax, edx
    sar edx, 0x10
    shl eax, 0x10
    idiv denominator
    mov result, eax
}
