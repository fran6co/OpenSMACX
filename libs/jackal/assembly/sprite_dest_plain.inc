__asm {
    push esi
    push edi
    mov esi, dword ptr [source]
    mov edi, dword ptr [dest_ptr]
    mov ecx, dword ptr [SpriteRasterWholeGroups]
    mov al, byte ptr [transparent]
    mov edx, dword ptr [table]
    xor ebx, ebx
    push ebp
    mov ebp, edx
    mov edx, dword ptr [SpriteRasterDestinationWidth]
    and edx, 0x3
    je E1_2d
    dec edx
    je E1_38
    dec edx
    je E1_4a
    dec edx
    je E1_5c
E1_2d:
    lea edx, E1_d6
    jmp E1_d6
E1_38:
    lea edx, E1_e8
    inc ecx
    mov dword ptr [SpriteRasterWholeGroups], ecx
    jmp E1_e8
E1_4a:
    lea edx, E1_e2
    inc ecx
    mov dword ptr [SpriteRasterWholeGroups], ecx
    jmp E1_e2
E1_5c:
    lea edx, E1_dc
    inc ecx
    mov dword ptr [SpriteRasterWholeGroups], ecx
    jmp E1_dc
E1_6b:
    jmp edx
E1_6d:
    cmp byte ptr [esi], al
    je E1_da
E1_71:
    cmp byte ptr [esi], 0x0
    jne E1_80
    mov bl, byte ptr [edi]
    mov bl, byte ptr [ebp+ebx]
    mov byte ptr [edi], bl
    jmp E1_84
E1_80:
    mov ah, byte ptr [esi]
    mov byte ptr [edi], ah
E1_84:
    inc esi
    inc edi
    cmp byte ptr [esi], al
    je E1_e0
E1_8a:
    cmp byte ptr [esi], 0x0
    jne E1_99
    mov bl, byte ptr [edi]
    mov bl, byte ptr [ebp+ebx]
    mov byte ptr [edi], bl
    jmp E1_9d
E1_99:
    mov ah, byte ptr [esi]
    mov byte ptr [edi], ah
E1_9d:
    inc esi
    inc edi
    cmp byte ptr [esi], al
    je E1_e6
E1_a3:
    cmp byte ptr [esi], 0x0
    jne E1_b2
    mov bl, byte ptr [edi]
    mov bl, byte ptr [ebp+ebx]
    mov byte ptr [edi], bl
    jmp E1_b6
E1_b2:
    mov ah, byte ptr [esi]
    mov byte ptr [edi], ah
E1_b6:
    inc esi
    inc edi
    cmp byte ptr [esi], al
    je E1_ec
E1_bc:
    cmp byte ptr [esi], 0x0
    jne E1_cb
    mov bl, byte ptr [edi]
    mov bl, byte ptr [ebp+ebx]
    mov byte ptr [edi], bl
    jmp E1_cf
E1_cb:
    mov ah, byte ptr [esi]
    mov byte ptr [edi], ah
E1_cf:
    inc esi
    inc edi
    dec ecx
    jne E1_6d
    jmp E1_f1
E1_d6:
    cmp byte ptr [esi], al
    jne E1_71
E1_da:
    inc esi
    inc edi
E1_dc:
    cmp byte ptr [esi], al
    jne E1_8a
E1_e0:
    inc esi
    inc edi
E1_e2:
    cmp byte ptr [esi], al
    jne E1_a3
E1_e6:
    inc esi
    inc edi
E1_e8:
    cmp byte ptr [esi], al
    jne E1_bc
E1_ec:
    inc esi
    inc edi
    dec ecx
    jne E1_d6
E1_f1:
    mov ecx, dword ptr [SpriteRasterWholeGroups]
    add esi, dword ptr [SpriteRasterSrcRowTail]
    add edi, dword ptr [SpriteRasterDestinationRowSkip]
    dec dword ptr [SpriteRasterOutputRowCount]
    jne E1_6b
    pop ebp
    pop edi
    pop esi
}
