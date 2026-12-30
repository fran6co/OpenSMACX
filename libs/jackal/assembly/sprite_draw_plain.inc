__asm {
    push esi
    push edi
    mov esi, dword ptr [source]
    mov edi, dword ptr [dest_ptr]
    mov ecx, dword ptr [SpriteRasterWholeGroups]
    mov ebx, dword ptr [SpriteRasterOutputRowCount]
    mov al, byte ptr [transparent]
    mov edx, dword ptr [SpriteRasterDestinationWidth]
    and edx, 0x3
    je D1_2b
    dec edx
    je D1_33
    dec edx
    je D1_42
    dec edx
    je D1_51
D1_2b:
    lea edx, D1_8f
    jmp D1_8f
D1_33:
    lea edx, D1_a1
    inc ecx
    mov dword ptr [SpriteRasterWholeGroups], ecx
    jmp D1_a1
D1_42:
    lea edx, D1_9b
    inc ecx
    mov dword ptr [SpriteRasterWholeGroups], ecx
    jmp D1_9b
D1_51:
    lea edx, D1_95
    inc ecx
    mov dword ptr [SpriteRasterWholeGroups], ecx
    jmp D1_95
D1_60:
    jmp edx
D1_62:
    cmp byte ptr [esi], al
    je D1_93
D1_66:
    mov ah, byte ptr [esi]
    mov byte ptr [edi], ah
    inc esi
    inc edi
    cmp byte ptr [esi], al
    je D1_99
D1_70:
    mov ah, byte ptr [esi]
    mov byte ptr [edi], ah
    inc esi
    inc edi
    cmp byte ptr [esi], al
    je D1_9f
D1_7a:
    mov ah, byte ptr [esi]
    mov byte ptr [edi], ah
    inc esi
    inc edi
    cmp byte ptr [esi], al
    je D1_a5
D1_84:
    mov ah, byte ptr [esi]
    mov byte ptr [edi], ah
    inc esi
    inc edi
    dec ecx
    jne D1_62
    jmp D1_aa
D1_8f:
    cmp byte ptr [esi], al
    jne D1_66
D1_93:
    inc esi
    inc edi
D1_95:
    cmp byte ptr [esi], al
    jne D1_70
D1_99:
    inc esi
    inc edi
D1_9b:
    cmp byte ptr [esi], al
    jne D1_7a
D1_9f:
    inc esi
    inc edi
D1_a1:
    cmp byte ptr [esi], al
    jne D1_84
D1_a5:
    inc esi
    inc edi
    dec ecx
    jne D1_8f
D1_aa:
    mov ecx, dword ptr [SpriteRasterWholeGroups]
    add esi, dword ptr [SpriteRasterSrcRowTail]
    add edi, dword ptr [SpriteRasterDestinationRowSkip]
    dec ebx
    jne D1_60
    pop edi
    pop esi
}
