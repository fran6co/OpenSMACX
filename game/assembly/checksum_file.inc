__asm {
    push esi
    mov esi, data
    mov ecx, file_size
    mov ah, sum
sum_loop:
    lodsb
    xor ah, al
    loop sum_loop
    mov sum, ah
    pop esi
}
