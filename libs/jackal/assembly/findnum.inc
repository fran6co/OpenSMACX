__asm {
    mov eax, str
    and eax, eax
    je not_found
    mov dl, byte ptr [findnum_digits]
    mov dh, byte ptr [findnum_digits + 1]
    xor ebx, ebx
    dec eax
next_char:
    inc eax
    mov bl, [eax]
    and bl, bl
    je not_found
    cmp bl, dl
    jl next_char
    cmp bl, dh
    jg next_char
    jmp done
not_found:
    xor eax, eax
done:
    mov result, eax
}
