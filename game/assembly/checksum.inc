__asm {
    push esi
    mov esi, buffer
    mov ecx, buffer_size
    mov ah, seed
sum_loop:
    lodsb
    xor ah, al
    loop sum_loop
    mov seed, ah
    pop esi
}
