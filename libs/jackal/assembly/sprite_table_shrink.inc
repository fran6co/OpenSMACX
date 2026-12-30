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
    mov ah, byte ptr [transparent]
    push ebp
    mov ebp, ebx
    mov ebx, dword ptr [SpriteRasterDestinationWidth]
    and ebx, 0x3
    je T2_3e
    dec ebx
    je T2_51
    dec ebx
    je T2_6b
    dec ebx
    je T2_82
T2_3e:
    lea ebx, T2_ec
    mov dword ptr [SpriteRasterShrinkStart], ebx
    xor ebx, ebx
    jmp T2_ec
T2_51:
    lea ebx, T2_10a
    mov dword ptr [SpriteRasterShrinkStart], ebx
    xor ebx, ebx
    inc ecx
    mov dword ptr [SpriteRasterWholeGroups], ecx
    jmp T2_10a
T2_6b:
    lea ebx, T2_100
    mov dword ptr [SpriteRasterShrinkStart], ebx
    xor ebx, ebx
    inc ecx
    mov dword ptr [SpriteRasterWholeGroups], ecx
    jmp T2_100
T2_82:
    lea ebx, T2_f6
    mov dword ptr [SpriteRasterShrinkStart], ebx
    xor ebx, ebx
    inc ecx
    mov dword ptr [SpriteRasterWholeGroups], ecx
    jmp T2_f6
T2_99:
    jmp dword ptr [SpriteRasterShrinkStart]
T2_9f:
    cmp byte ptr [esi], ah
    je T2_f0
T2_a3:
    mov bl, byte ptr [esi]
    mov bl, byte ptr [ebp+ebx]
    mov byte ptr [edi], bl
    add esi, dword ptr [edx]
    inc edi
    add edx, 0x4
    cmp byte ptr [esi], ah
    je T2_fa
T2_b5:
    mov bl, byte ptr [esi]
    mov bl, byte ptr [ebp+ebx]
    mov byte ptr [edi], bl
    add esi, dword ptr [edx]
    inc edi
    add edx, 0x4
    cmp byte ptr [esi], ah
    je T2_104
T2_c7:
    mov bl, byte ptr [esi]
    mov bl, byte ptr [ebp+ebx]
    mov byte ptr [edi], bl
    add esi, dword ptr [edx]
    inc edi
    add edx, 0x4
    cmp byte ptr [esi], ah
    je T2_10e
T2_d9:
    mov bl, byte ptr [esi]
    mov bl, byte ptr [ebp+ebx]
    mov byte ptr [edi], bl
    add esi, dword ptr [edx]
    inc edi
    add edx, 0x4
    dec ecx
    jne T2_9f
    jmp T2_117
T2_ec:
    cmp byte ptr [esi], ah
    jne T2_a3
T2_f0:
    inc edi
    add esi, dword ptr [edx]
    add edx, 0x4
T2_f6:
    cmp byte ptr [esi], ah
    jne T2_b5
T2_fa:
    inc edi
    add esi, dword ptr [edx]
    add edx, 0x4
T2_100:
    cmp byte ptr [esi], ah
    jne T2_c7
T2_104:
    inc edi
    add esi, dword ptr [edx]
    add edx, 0x4
T2_10a:
    cmp byte ptr [esi], ah
    jne T2_d9
T2_10e:
    inc edi
    add esi, dword ptr [edx]
    add edx, 0x4
    dec ecx
    jne T2_ec
T2_117:
    mov ecx, dword ptr [SpriteRasterYStepsCursor]
    mov al, byte ptr [ecx]
    add ecx, 0x4
    mov dword ptr [SpriteRasterYStepsCursor], ecx
    xor ecx, ecx
    mov cl, al
    dec ecx
    je T2_138
T2_12f:
    add esi, dword ptr [SpriteRasterSrcRowBytes]
    dec ecx
    jne T2_12f
T2_138:
    add esi, dword ptr [SpriteRasterSrcRowTail]
    add edi, dword ptr [SpriteRasterDestinationRowSkip]
    mov edx, dword ptr [SpriteRasterColumnCursor]
    mov ecx, dword ptr [SpriteRasterOutputRowCount]
    dec ecx
    mov dword ptr [SpriteRasterOutputRowCount], ecx
    mov ecx, dword ptr [SpriteRasterWholeGroups]
    jne T2_99
    pop ebp
    pop edi
    pop esi
}
