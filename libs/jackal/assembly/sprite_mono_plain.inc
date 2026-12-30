__asm {
    push esi
    push edi
    mov esi, dword ptr [source]
    mov edi, dword ptr [dest_ptr]
    mov ecx, dword ptr [SpriteRasterWholeGroups]
    mov ebx, dword ptr [SpriteRasterOutputRowCount]
    mov al, byte ptr [transparent]
    mov ah, byte ptr [color]
    mov edx, dword ptr [SpriteRasterDestinationWidth]
    and edx, 0x3
    je A_2e
    dec edx
    je A_36
    dec edx
    je A_45
    dec edx
    je A_54
A_2e:
    lea edx, A_8a
    jmp A_8a
A_36:
    lea edx, A_9c
    inc ecx
    mov dword ptr [SpriteRasterWholeGroups], ecx
    jmp A_9c
A_45:
    lea edx, A_96
    inc ecx
    mov dword ptr [SpriteRasterWholeGroups], ecx
    jmp A_96
A_54:
    lea edx, A_90
    inc ecx
    mov dword ptr [SpriteRasterWholeGroups], ecx
    jmp A_90
A_63:
    jmp edx
A_65:
    cmp byte ptr [esi], al
    je A_8e
A_69:
    mov byte ptr [edi], ah
    inc esi
    inc edi
    cmp byte ptr [esi], al
    je A_94
A_71:
    mov byte ptr [edi], ah
    inc esi
    inc edi
    cmp byte ptr [esi], al
    je A_9a
A_79:
    mov byte ptr [edi], ah
    inc esi
    inc edi
    cmp byte ptr [esi], al
    je A_a0
A_81:
    mov byte ptr [edi], ah
    inc esi
    inc edi
    dec ecx
    jne A_65
    jmp A_a5
A_8a:
    cmp byte ptr [esi], al
    jne A_69
A_8e:
    inc esi
    inc edi
A_90:
    cmp byte ptr [esi], al
    jne A_71
A_94:
    inc esi
    inc edi
A_96:
    cmp byte ptr [esi], al
    jne A_79
A_9a:
    inc esi
    inc edi
A_9c:
    cmp byte ptr [esi], al
    jne A_81
A_a0:
    inc esi
    inc edi
    dec ecx
    jne A_8a
A_a5:
    mov ecx, dword ptr [SpriteRasterWholeGroups]
    add esi, dword ptr [SpriteRasterSrcRowTail]
    add edi, dword ptr [SpriteRasterDestinationRowSkip]
    dec ebx
    jne A_63
    pop edi
    pop esi
}
