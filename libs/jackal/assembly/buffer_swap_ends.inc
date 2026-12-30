__asm {
    mov eax, x1
    xchg x2, eax
    mov x1, eax
    mov eax, y1
    xchg y2, eax
    mov y1, eax
}
