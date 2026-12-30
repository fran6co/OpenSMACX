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
    je F2_3e
    dec ebx
    je F2_51
    dec ebx
    je F2_6b
    dec ebx
    je F2_85
F2_3e:
    lea ebx, F2_103
    mov dword ptr [SpriteRasterShrinkStart], ebx
    xor ebx, ebx
    jmp F2_103
F2_51:
    lea ebx, F2_121
    mov dword ptr [SpriteRasterShrinkStart], ebx
    xor ebx, ebx
    inc ecx
    mov dword ptr [SpriteRasterWholeGroups], ecx
    jmp F2_121
F2_6b:
    lea ebx, F2_117
    mov dword ptr [SpriteRasterShrinkStart], ebx
    xor ebx, ebx
    inc ecx
    mov dword ptr [SpriteRasterWholeGroups], ecx
    jmp F2_117
F2_85:
    lea ebx, F2_10d
    mov dword ptr [SpriteRasterShrinkStart], ebx
    xor ebx, ebx
    inc ecx
    mov dword ptr [SpriteRasterWholeGroups], ecx
    jmp F2_10d
F2_9c:
    jmp dword ptr [SpriteRasterShrinkStart]
F2_a2:
    cmp byte ptr [esi], ah
    je F2_107
F2_a6:
    cmp byte ptr [esi], 0x0
    je F2_b3
    mov bl, byte ptr [esi]
    mov bl, byte ptr [ebp+ebx]
    mov byte ptr [edi], bl
F2_b3:
    add esi, dword ptr [edx]
    inc edi
    add edx, 0x4
    cmp byte ptr [esi], ah
    je F2_111
F2_bd:
    cmp byte ptr [esi], 0x0
    jne F2_ca
    mov bl, byte ptr [esi]
    mov bl, byte ptr [ebp+ebx]
    mov byte ptr [edi], bl
F2_ca:
    add esi, dword ptr [edx]
    inc edi
    add edx, 0x4
    cmp byte ptr [esi], ah
    je F2_11b
F2_d4:
    cmp byte ptr [esi], 0x0
    jne F2_e1
    mov bl, byte ptr [esi]
    mov bl, byte ptr [ebp+ebx]
    mov byte ptr [edi], bl
F2_e1:
    add esi, dword ptr [edx]
    inc edi
    add edx, 0x4
    cmp byte ptr [esi], ah
    je F2_125
F2_eb:
    cmp byte ptr [esi], 0x0
    jne F2_f8
    mov bl, byte ptr [esi]
    mov bl, byte ptr [ebp+ebx]
    mov byte ptr [edi], bl
F2_f8:
    add esi, dword ptr [edx]
    inc edi
    add edx, 0x4
    dec ecx
    jne F2_a2
    jmp F2_12e
F2_103:
    cmp byte ptr [esi], ah
    jne F2_a6
F2_107:
    inc edi
    add esi, dword ptr [edx]
    add edx, 0x4
F2_10d:
    cmp byte ptr [esi], ah
    jne F2_bd
F2_111:
    inc edi
    add esi, dword ptr [edx]
    add edx, 0x4
F2_117:
    cmp byte ptr [esi], ah
    jne F2_d4
F2_11b:
    inc edi
    add esi, dword ptr [edx]
    add edx, 0x4
F2_121:
    cmp byte ptr [esi], ah
    jne F2_eb
F2_125:
    inc edi
    add esi, dword ptr [edx]
    add edx, 0x4
    dec ecx
    jne F2_103
F2_12e:
    mov ecx, dword ptr [SpriteRasterYStepsCursor]
    mov al, byte ptr [ecx]
    add ecx, 0x4
    mov dword ptr [SpriteRasterYStepsCursor], ecx
    xor ecx, ecx
    mov cl, al
    dec ecx
    je F2_14f
F2_146:
    add esi, dword ptr [SpriteRasterSrcRowBytes]
    dec ecx
    jne F2_146
F2_14f:
    add esi, dword ptr [SpriteRasterSrcRowTail]
    add edi, dword ptr [SpriteRasterDestinationRowSkip]
    mov edx, dword ptr [SpriteRasterColumnCursor]
    mov ecx, dword ptr [SpriteRasterWholeGroups]
    dec dword ptr [SpriteRasterOutputRowCount]
    jne F2_9c
    pop ebp
    pop edi
    pop esi
}
