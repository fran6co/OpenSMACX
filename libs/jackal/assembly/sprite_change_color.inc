__asm {
    push esi
    mov esi, pixels
    mov ecx, group_count
    mov al, byte ptr old_color
    mov ah, byte ptr new_color
    and ecx, ecx
    je recolor_done
scan_0:
    cmp [esi], al
    je hit_0
scan_1:
    inc esi
    cmp [esi], al
    je hit_1
scan_2:
    inc esi
    cmp [esi], al
    je hit_2
scan_3:
    inc esi
    cmp [esi], al
    je hit_3
scan_next:
    inc esi
    loop scan_0
    dec esi
    jmp tail_start
hit_loop:
    cmp [esi], al
    jne scan_1
hit_0:
    mov [esi], ah
    inc esi
    cmp [esi], al
    jne scan_2
hit_1:
    mov [esi], ah
    inc esi
    cmp [esi], al
    jne scan_3
hit_2:
    mov [esi], ah
    inc esi
    cmp [esi], al
    jne scan_next
hit_3:
    mov [esi], ah
    inc esi
    loop hit_loop
    dec esi
tail_start:
    mov ecx, tail_count
    and ecx, ecx
    je recolor_done
tail_loop:
    inc esi
    cmp [esi], al
    jne tail_next
    mov [esi], ah
tail_next:
    loop tail_loop
recolor_done:
    pop esi
}
