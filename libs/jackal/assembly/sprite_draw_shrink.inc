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
    mov ebx, dword ptr [SpriteRasterDestinationWidth]
    and ebx, 0x3
    je D2_38
    dec ebx
    je D2_40
    dec ebx
    je D2_4f
    dec ebx
    je D2_5e
D2_38:
    lea ebx, D2_ac
    jmp D2_ac
D2_40:
    lea ebx, D2_ca
    inc ecx
    mov dword ptr [SpriteRasterWholeGroups], ecx
    jmp D2_ca
D2_4f:
    lea ebx, D2_c0
    inc ecx
    mov dword ptr [SpriteRasterWholeGroups], ecx
    jmp D2_c0
D2_5e:
    lea ebx, D2_b6
    inc ecx
    mov dword ptr [SpriteRasterWholeGroups], ecx
    jmp D2_b6
D2_6d:
    jmp ebx
D2_6f:
    cmp byte ptr [esi], ah
    je D2_b0
D2_73:
    mov al, byte ptr [esi]
    mov byte ptr [edi], al
    add esi, dword ptr [edx]
    inc edi
    add edx, 0x4
    cmp byte ptr [esi], ah
    je D2_ba
D2_81:
    mov al, byte ptr [esi]
    mov byte ptr [edi], al
    add esi, dword ptr [edx]
    inc edi
    add edx, 0x4
    cmp byte ptr [esi], ah
    je D2_c4
D2_8f:
    mov al, byte ptr [esi]
    mov byte ptr [edi], al
    add esi, dword ptr [edx]
    inc edi
    add edx, 0x4
    cmp byte ptr [esi], ah
    je D2_ce
D2_9d:
    mov al, byte ptr [esi]
    mov byte ptr [edi], al
    add esi, dword ptr [edx]
    inc edi
    add edx, 0x4
    dec ecx
    jne D2_6f
    jmp D2_d7
D2_ac:
    cmp byte ptr [esi], ah
    jne D2_73
D2_b0:
    inc edi
    add esi, dword ptr [edx]
    add edx, 0x4
D2_b6:
    cmp byte ptr [esi], ah
    jne D2_81
D2_ba:
    inc edi
    add esi, dword ptr [edx]
    add edx, 0x4
D2_c0:
    cmp byte ptr [esi], ah
    jne D2_8f
D2_c4:
    inc edi
    add esi, dword ptr [edx]
    add edx, 0x4
D2_ca:
    cmp byte ptr [esi], ah
    jne D2_9d
D2_ce:
    inc edi
    add esi, dword ptr [edx]
    add edx, 0x4
    dec ecx
    jne D2_ac
D2_d7:
    mov ecx, dword ptr [SpriteRasterYStepsCursor]
    mov al, byte ptr [ecx]
    add ecx, 0x4
    mov dword ptr [SpriteRasterYStepsCursor], ecx
    xor ecx, ecx
    mov cl, al
    dec ecx
    je D2_f8
D2_ef:
    add esi, dword ptr [SpriteRasterSrcRowBytes]
    dec ecx
    jne D2_ef
D2_f8:
    add esi, dword ptr [SpriteRasterSrcRowTail]
    add edi, dword ptr [SpriteRasterDestinationRowSkip]
    mov edx, dword ptr [SpriteRasterColumnCursor]
    mov ecx, dword ptr [SpriteRasterOutputRowCount]
    dec ecx
    mov dword ptr [SpriteRasterOutputRowCount], ecx
    mov ecx, dword ptr [SpriteRasterWholeGroups]
    jne D2_6d
    pop edi
    pop esi
}
