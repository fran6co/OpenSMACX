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
    je H2_3e
    dec ebx
    je H2_51
    dec ebx
    je H2_6b
    dec ebx
    je H2_82
H2_3e:
    lea ebx, H2_ec
    mov dword ptr [SpriteRasterShrinkStart], ebx
    xor ebx, ebx
    jmp H2_ec
H2_51:
    lea ebx, H2_10a
    mov dword ptr [SpriteRasterShrinkStart], ebx
    xor ebx, ebx
    inc ecx
    mov dword ptr [SpriteRasterWholeGroups], ecx
    jmp H2_10a
H2_6b:
    lea ebx, H2_100
    mov dword ptr [SpriteRasterShrinkStart], ebx
    xor ebx, ebx
    inc ecx
    mov dword ptr [SpriteRasterWholeGroups], ecx
    jmp H2_100
H2_82:
    lea ebx, H2_f6
    mov dword ptr [SpriteRasterShrinkStart], ebx
    xor ebx, ebx
    inc ecx
    mov dword ptr [SpriteRasterWholeGroups], ecx
    jmp H2_f6
H2_99:
    jmp dword ptr [SpriteRasterShrinkStart]
H2_9f:
    cmp byte ptr [esi], ah
    je H2_f0
H2_a3:
    mov bl, byte ptr [edi]
    mov bl, byte ptr [ebp+ebx]
    mov byte ptr [edi], bl
    add esi, dword ptr [edx]
    inc edi
    add edx, 0x4
    cmp byte ptr [esi], ah
    je H2_fa
H2_b5:
    mov bl, byte ptr [edi]
    mov bl, byte ptr [ebp+ebx]
    mov byte ptr [edi], bl
    add esi, dword ptr [edx]
    inc edi
    add edx, 0x4
    cmp byte ptr [esi], ah
    je H2_104
H2_c7:
    mov bl, byte ptr [edi]
    mov bl, byte ptr [ebp+ebx]
    mov byte ptr [edi], bl
    add esi, dword ptr [edx]
    inc edi
    add edx, 0x4
    cmp byte ptr [esi], ah
    je H2_10e
H2_d9:
    mov bl, byte ptr [edi]
    mov bl, byte ptr [ebp+ebx]
    mov byte ptr [edi], bl
    add esi, dword ptr [edx]
    inc edi
    add edx, 0x4
    dec ecx
    jne H2_9f
    jmp H2_117
H2_ec:
    cmp byte ptr [esi], ah
    jne H2_a3
H2_f0:
    inc edi
    add esi, dword ptr [edx]
    add edx, 0x4
H2_f6:
    cmp byte ptr [esi], ah
    jne H2_b5
H2_fa:
    inc edi
    add esi, dword ptr [edx]
    add edx, 0x4
H2_100:
    cmp byte ptr [esi], ah
    jne H2_c7
H2_104:
    inc edi
    add esi, dword ptr [edx]
    add edx, 0x4
H2_10a:
    cmp byte ptr [esi], ah
    jne H2_d9
H2_10e:
    inc edi
    add esi, dword ptr [edx]
    add edx, 0x4
    dec ecx
    jne H2_ec
H2_117:
    mov ecx, dword ptr [SpriteRasterYStepsCursor]
    mov al, byte ptr [ecx]
    add ecx, 0x4
    mov dword ptr [SpriteRasterYStepsCursor], ecx
    xor ecx, ecx
    mov cl, al
    dec ecx
    je H2_138
H2_12f:
    add esi, dword ptr [SpriteRasterSrcRowBytes]
    dec ecx
    jne H2_12f
H2_138:
    add esi, dword ptr [SpriteRasterSrcRowTail]
    add edi, dword ptr [SpriteRasterDestinationRowSkip]
    mov edx, dword ptr [SpriteRasterColumnCursor]
    mov ecx, dword ptr [SpriteRasterWholeGroups]
    dec dword ptr [SpriteRasterOutputRowCount]
    jne H2_99
    pop ebp
    pop edi
    pop esi
}
