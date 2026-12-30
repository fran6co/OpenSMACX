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
    mov al, byte ptr [transparent]
    mov ah, byte ptr [SpriteRasterColorIndex]
    mov ebx, dword ptr [SpriteRasterDestinationWidth]
    and ebx, 0x3
    je B_3e
    dec ebx
    je B_46
    dec ebx
    je B_55
    dec ebx
    je B_64
B_3e:
    lea ebx, B_aa
    jmp B_aa
B_46:
    lea ebx, B_c8
    inc ecx
    mov dword ptr [SpriteRasterWholeGroups], ecx
    jmp B_c8
B_55:
    lea ebx, B_be
    inc ecx
    mov dword ptr [SpriteRasterWholeGroups], ecx
    jmp B_be
B_64:
    lea ebx, B_b4
    inc ecx
    mov dword ptr [SpriteRasterWholeGroups], ecx
    jmp B_b4
B_73:
    jmp ebx
B_75:
    cmp byte ptr [esi], al
    je B_ae
B_79:
    mov byte ptr [edi], ah
    add esi, dword ptr [edx]
    inc edi
    add edx, 0x4
    cmp byte ptr [esi], al
    je B_b8
B_85:
    mov byte ptr [edi], ah
    add esi, dword ptr [edx]
    inc edi
    add edx, 0x4
    cmp byte ptr [esi], al
    je B_c2
B_91:
    mov byte ptr [edi], ah
    add esi, dword ptr [edx]
    inc edi
    add edx, 0x4
    cmp byte ptr [esi], al
    je B_cc
B_9d:
    mov byte ptr [edi], ah
    add esi, dword ptr [edx]
    inc edi
    add edx, 0x4
    dec ecx
    jne B_75
    jmp B_d5
B_aa:
    cmp byte ptr [esi], al
    jne B_79
B_ae:
    inc edi
    add esi, dword ptr [edx]
    add edx, 0x4
B_b4:
    cmp byte ptr [esi], al
    jne B_85
B_b8:
    inc edi
    add esi, dword ptr [edx]
    add edx, 0x4
B_be:
    cmp byte ptr [esi], al
    jne B_91
B_c2:
    inc edi
    add esi, dword ptr [edx]
    add edx, 0x4
B_c8:
    cmp byte ptr [esi], al
    jne B_9d
B_cc:
    inc edi
    add esi, dword ptr [edx]
    add edx, 0x4
    dec ecx
    jne B_aa
B_d5:
    mov ecx, dword ptr [SpriteRasterYStepsCursor]
    mov dl, byte ptr [ecx]
    add ecx, 0x4
    mov dword ptr [SpriteRasterYStepsCursor], ecx
    xor ecx, ecx
    mov cl, dl
    dec ecx
    je B_f6
B_ed:
    add esi, dword ptr [SpriteRasterSrcRowBytes]
    dec ecx
    jne B_ed
B_f6:
    add esi, dword ptr [SpriteRasterSrcRowTail]
    add edi, dword ptr [SpriteRasterDestinationRowSkip]
    mov edx, dword ptr [SpriteRasterColumnCursor]
    mov ecx, dword ptr [SpriteRasterOutputRowCount]
    dec ecx
    mov dword ptr [SpriteRasterOutputRowCount], ecx
    mov ecx, dword ptr [SpriteRasterWholeGroups]
    jne B_73
    pop edi
    pop esi
}
