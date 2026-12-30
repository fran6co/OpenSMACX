__asm {
    mov eax, text
    mov ebx, remaining
    mov edx, [ebx]
    and edx, edx
    je scan_done
scan_next:
    mov cl, [eax]
    cmp cl, 0x7b
    je scan_found
    cmp cl, 0x7d
    je scan_found
    cmp cl, 0x5b
    je scan_found
    cmp cl, 0x5d
    je scan_found
    cmp cl, 0x24
    je scan_found
    cmp cl, 0x3d
    je scan_found
    inc eax
    dec edx
    jne scan_next
scan_found:
    mov [ebx], edx
    mov text, eax
    jmp scan_done
scan_done:
}
