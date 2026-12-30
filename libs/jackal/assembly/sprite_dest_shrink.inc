__asm {
    push esi
    push edi
    mov eax, dword ptr [SpriteRasterSrcRowBytes]
    mul dword ptr [source_y]
    mov esi, eax
    add esi, dword ptr [source_col]
    add esi, dword ptr [source]
    mov edi, dword ptr [dest_ptr]
    mov edx, dword ptr [SpriteRasterColumnCursor]
    mov ecx, dword ptr [SpriteRasterWholeGroups]
    mov ah, byte ptr [transparent]
    mov ebx, dword ptr [table]
    push ebp
    mov ebp, ebx
    mov ebx, dword ptr [SpriteRasterDestinationWidth]
    and ebx, 0x3
    je E2_3e
    dec ebx
    je E2_51
    dec ebx
    je E2_6b
    dec ebx
    je E2_85
E2_3e:
    lea ebx, E2_11e
    mov dword ptr [SpriteRasterShrinkStart], ebx
    xor ebx, ebx
    jmp E2_11e
E2_51:
    lea ebx, E2_13c
    mov dword ptr [SpriteRasterShrinkStart], ebx
    xor ebx, ebx
    inc ecx
    mov dword ptr [SpriteRasterWholeGroups], ecx
    jmp E2_13c
E2_6b:
    lea ebx, E2_132
    mov dword ptr [SpriteRasterShrinkStart], ebx
    xor ebx, ebx
    inc ecx
    mov dword ptr [SpriteRasterWholeGroups], ecx
    jmp E2_132
E2_85:
    lea ebx, E2_128
    mov dword ptr [SpriteRasterShrinkStart], ebx
    xor ebx, ebx
    inc ecx
    mov dword ptr [SpriteRasterWholeGroups], ecx
    jmp E2_128
E2_9f:
    jmp dword ptr [SpriteRasterShrinkStart]
E2_a5:
    cmp byte ptr [esi], ah
    je E2_122
E2_a9:
    cmp byte ptr [esi], 0x0
    jne E2_b8
    mov bl, byte ptr [edi]
    mov bl, byte ptr [ebp+ebx]
    mov byte ptr [edi], bl
    jmp E2_bc
E2_b8:
    mov al, byte ptr [esi]
    mov byte ptr [edi], al
E2_bc:
    add esi, dword ptr [edx]
    inc edi
    add edx, 0x4
    cmp byte ptr [esi], ah
    je E2_12c
E2_c6:
    cmp byte ptr [esi], 0x0
    jne E2_d5
    mov bl, byte ptr [edi]
    mov bl, byte ptr [ebp+ebx]
    mov byte ptr [edi], bl
    jmp E2_d9
E2_d5:
    mov al, byte ptr [esi]
    mov byte ptr [edi], al
E2_d9:
    add esi, dword ptr [edx]
    inc edi
    add edx, 0x4
    cmp byte ptr [esi], ah
    je E2_136
E2_e3:
    cmp byte ptr [esi], 0x0
    jne E2_f2
    mov bl, byte ptr [edi]
    mov bl, byte ptr [ebp+ebx]
    mov byte ptr [edi], bl
    jmp E2_f6
E2_f2:
    mov al, byte ptr [esi]
    mov byte ptr [edi], al
E2_f6:
    add esi, dword ptr [edx]
    inc edi
    add edx, 0x4
    cmp byte ptr [esi], ah
    je E2_140
E2_100:
    cmp byte ptr [esi], 0x0
    jne E2_10f
    mov bl, byte ptr [edi]
    mov bl, byte ptr [ebp+ebx]
    mov byte ptr [edi], bl
    jmp E2_113
E2_10f:
    mov al, byte ptr [esi]
    mov byte ptr [edi], al
E2_113:
    add esi, dword ptr [edx]
    inc edi
    add edx, 0x4
    dec ecx
    jne E2_a5
    jmp E2_149
E2_11e:
    cmp byte ptr [esi], ah
    jne E2_a9
E2_122:
    inc edi
    add esi, dword ptr [edx]
    add edx, 0x4
E2_128:
    cmp byte ptr [esi], ah
    jne E2_c6
E2_12c:
    inc edi
    add esi, dword ptr [edx]
    add edx, 0x4
E2_132:
    cmp byte ptr [esi], ah
    jne E2_e3
E2_136:
    inc edi
    add esi, dword ptr [edx]
    add edx, 0x4
E2_13c:
    cmp byte ptr [esi], ah
    jne E2_100
E2_140:
    inc edi
    add esi, dword ptr [edx]
    add edx, 0x4
    dec ecx
    jne E2_11e
E2_149:
    mov ecx, dword ptr [SpriteRasterYStepsCursor]
    mov al, byte ptr [ecx]
    add ecx, 0x4
    mov dword ptr [SpriteRasterYStepsCursor], ecx
    xor ecx, ecx
    mov cl, al
    dec ecx
    je E2_16a
E2_161:
    add esi, dword ptr [SpriteRasterSrcRowBytes]
    dec ecx
    jne E2_161
E2_16a:
    add esi, dword ptr [SpriteRasterSrcRowTail]
    add edi, dword ptr [SpriteRasterDestinationRowSkip]
    mov edx, dword ptr [SpriteRasterColumnCursor]
    mov ecx, dword ptr [SpriteRasterWholeGroups]
    dec dword ptr [SpriteRasterOutputRowCount]
    jne E2_9f
    pop ebp
    pop edi
    pop esi
}
