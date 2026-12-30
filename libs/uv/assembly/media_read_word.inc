__asm {
    push ecx
    mov eax, p
    mov ecx, 2
    mov eax, [eax+ecx-4]
    neg ecx
    lea ecx, [8*ecx+0x20]
    shr eax, cl
    pop ecx
}
