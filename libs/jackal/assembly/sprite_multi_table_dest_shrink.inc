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
    mov ebx, dword ptr [multi_table]
    push ebp
    mov ebp, ebx
    mov ebx, dword ptr [SpriteRasterDestinationWidth]
    and ebx, 0x3
    je G2_3e
    dec ebx
    je G2_51
    dec ebx
    je G2_6b
    dec ebx
    je G2_85
G2_3e:
    lea ebx, G2_f7
    mov dword ptr [SpriteRasterShrinkStart], ebx
    xor ebx, ebx
    jmp G2_f7
G2_51:
    lea ebx, G2_115
    mov dword ptr [SpriteRasterShrinkStart], ebx
    xor ebx, ebx
    inc ecx
    mov dword ptr [SpriteRasterWholeGroups], ecx
    jmp G2_115
G2_6b:
    lea ebx, G2_10b
    mov dword ptr [SpriteRasterShrinkStart], ebx
    xor ebx, ebx
    inc ecx
    mov dword ptr [SpriteRasterWholeGroups], ecx
    jmp G2_10b
G2_85:
    lea ebx, G2_101
    mov dword ptr [SpriteRasterShrinkStart], ebx
    xor ebx, ebx
    inc ecx
    mov dword ptr [SpriteRasterWholeGroups], ecx
    jmp G2_101
G2_9c:
    jmp dword ptr [SpriteRasterShrinkStart]
G2_a2:
    cmp byte ptr [esi], ah
    je G2_fb
G2_a6:
    mov bh, byte ptr [esi]
    mov bl, byte ptr [edi]
    mov bl, byte ptr [ebp+ebx]
    mov byte ptr [edi], bl
    add esi, dword ptr [edx]
    inc edi
    add edx, 0x4
    cmp byte ptr [esi], ah
    je G2_105
G2_ba:
    mov bh, byte ptr [esi]
    mov bl, byte ptr [edi]
    mov bl, byte ptr [ebp+ebx]
    mov byte ptr [edi], bl
    add esi, dword ptr [edx]
    inc edi
    add edx, 0x4
    cmp byte ptr [esi], ah
    je G2_10f
G2_ce:
    mov bh, byte ptr [esi]
    mov bl, byte ptr [edi]
    mov bl, byte ptr [ebp+ebx]
    mov byte ptr [edi], bl
    add esi, dword ptr [edx]
    inc edi
    add edx, 0x4
    cmp byte ptr [esi], ah
    je G2_119
G2_e2:
    mov bh, byte ptr [esi]
    mov bl, byte ptr [edi]
    mov bl, byte ptr [ebp+ebx]
    mov byte ptr [edi], bl
    add esi, dword ptr [edx]
    inc edi
    add edx, 0x4
    dec ecx
    jne G2_a2
    jmp G2_122
G2_f7:
    cmp byte ptr [esi], ah
    jne G2_a6
G2_fb:
    inc edi
    add esi, dword ptr [edx]
    add edx, 0x4
G2_101:
    cmp byte ptr [esi], ah
    jne G2_ba
G2_105:
    inc edi
    add esi, dword ptr [edx]
    add edx, 0x4
G2_10b:
    cmp byte ptr [esi], ah
    jne G2_ce
G2_10f:
    inc edi
    add esi, dword ptr [edx]
    add edx, 0x4
G2_115:
    cmp byte ptr [esi], ah
    jne G2_e2
G2_119:
    inc edi
    add esi, dword ptr [edx]
    add edx, 0x4
    dec ecx
    jne G2_f7
G2_122:
    mov ecx, dword ptr [SpriteRasterYStepsCursor]
    mov al, byte ptr [ecx]
    add ecx, 0x4
    mov dword ptr [SpriteRasterYStepsCursor], ecx
    xor ecx, ecx
    mov cl, al
    dec ecx
    je G2_143
G2_13a:
    add esi, dword ptr [SpriteRasterSrcRowBytes]
    dec ecx
    jne G2_13a
G2_143:
    add esi, dword ptr [SpriteRasterSrcRowTail]
    add edi, dword ptr [SpriteRasterDestinationRowSkip]
    mov edx, dword ptr [SpriteRasterColumnCursor]
    mov ecx, dword ptr [SpriteRasterWholeGroups]
    dec dword ptr [SpriteRasterOutputRowCount]
    jne G2_9c
    pop ebp
    pop edi
    pop esi
}
