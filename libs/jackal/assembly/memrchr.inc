__asm {
    mov ebx, start
    and ebx, ebx
    je not_found
    mov ecx, end
    and ecx, ecx
    je not_found
    mov eax, ecx
    sub ecx, ebx
    and ecx, ecx
    je not_found
    mov bl, value
scan:
    cmp byte ptr [eax], bl
    je found
    dec eax
    dec ecx
    jne scan
not_found:
    xor eax, eax
found:
    mov result, eax
}
