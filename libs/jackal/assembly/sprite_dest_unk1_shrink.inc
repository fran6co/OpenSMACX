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
    mov ebx, dword ptr [table]
    push ebp
    mov ebp, ebx
    mov ebx, dword ptr [SpriteRasterDestinationWidth]
    and ebx, 0x3
    je K2_3b
    dec ebx
    je K2_4e
    dec ebx
    je K2_68
    dec ebx
    je K2_82
K2_3b:
    lea ebx, K2_f0
    mov dword ptr [SpriteRasterShrinkStart], ebx
    xor ebx, ebx
    jmp K2_f0
K2_4e:
    lea ebx, K2_111
    mov dword ptr [SpriteRasterShrinkStart], ebx
    xor ebx, ebx
    inc ecx
    mov dword ptr [SpriteRasterWholeGroups], ecx
    jmp K2_111
K2_68:
    lea ebx, K2_106
    mov dword ptr [SpriteRasterShrinkStart], ebx
    xor ebx, ebx
    inc ecx
    mov dword ptr [SpriteRasterWholeGroups], ecx
    jmp K2_106
K2_82:
    lea ebx, K2_fb
    mov dword ptr [SpriteRasterShrinkStart], ebx
    xor ebx, ebx
    inc ecx
    mov dword ptr [SpriteRasterWholeGroups], ecx
    jmp K2_fb
K2_99:
    jmp dword ptr [SpriteRasterShrinkStart]
K2_9f:
    cmp byte ptr [esi], 0x0
    jne K2_f5
K2_a4:
    mov bl, byte ptr [edi]
    mov bl, byte ptr [ebp+ebx]
    mov byte ptr [edi], bl
    add esi, dword ptr [edx]
    inc edi
    add edx, 0x4
    cmp byte ptr [esi], 0x0
    jne K2_100
K2_b7:
    mov bl, byte ptr [edi]
    mov bl, byte ptr [ebp+ebx]
    mov byte ptr [edi], bl
    add esi, dword ptr [edx]
    inc edi
    add edx, 0x4
    cmp byte ptr [esi], 0x0
    jne K2_10b
K2_ca:
    mov bl, byte ptr [edi]
    mov bl, byte ptr [ebp+ebx]
    mov byte ptr [edi], bl
    add esi, dword ptr [edx]
    inc edi
    add edx, 0x4
    cmp byte ptr [esi], 0x0
    jne K2_116
K2_dd:
    mov bl, byte ptr [edi]
    mov bl, byte ptr [ebp+ebx]
    mov byte ptr [edi], bl
    add esi, dword ptr [edx]
    inc edi
    add edx, 0x4
    dec ecx
    jne K2_9f
    jmp K2_11f
K2_f0:
    cmp byte ptr [esi], 0x0
    je K2_a4
K2_f5:
    inc edi
    add esi, dword ptr [edx]
    add edx, 0x4
K2_fb:
    cmp byte ptr [esi], 0x0
    je K2_b7
K2_100:
    inc edi
    add esi, dword ptr [edx]
    add edx, 0x4
K2_106:
    cmp byte ptr [esi], 0x0
    je K2_ca
K2_10b:
    inc edi
    add esi, dword ptr [edx]
    add edx, 0x4
K2_111:
    cmp byte ptr [esi], 0x0
    je K2_dd
K2_116:
    inc edi
    add esi, dword ptr [edx]
    add edx, 0x4
    dec ecx
    jne K2_f0
K2_11f:
    mov ecx, dword ptr [SpriteRasterYStepsCursor]
    mov al, byte ptr [ecx]
    add ecx, 0x4
    mov dword ptr [SpriteRasterYStepsCursor], ecx
    xor ecx, ecx
    mov cl, al
    dec ecx
    je K2_140
K2_137:
    add esi, dword ptr [SpriteRasterSrcRowBytes]
    dec ecx
    jne K2_137
K2_140:
    add esi, dword ptr [SpriteRasterSrcRowTail]
    add edi, dword ptr [SpriteRasterDestinationRowSkip]
    mov edx, dword ptr [SpriteRasterColumnCursor]
    mov ecx, dword ptr [SpriteRasterWholeGroups]
    dec dword ptr [SpriteRasterOutputRowCount]
    jne K2_99
    pop ebp
    pop edi
    pop esi
}
