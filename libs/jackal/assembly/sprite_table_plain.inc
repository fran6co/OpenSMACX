__asm {
    push esi
    push edi
    mov esi, dword ptr [source]
    mov edi, dword ptr [dest_ptr]
    mov ecx, dword ptr [SpriteRasterWholeGroups]
    mov al, byte ptr [transparent]
    mov edx, dword ptr [table]
    xor ebx, ebx
    push ebp
    mov ebp, edx
    mov edx, dword ptr [SpriteRasterDestinationWidth]
    and edx, 0x3
    je T1_2d
    dec edx
    je T1_35
    dec edx
    je T1_44
    dec edx
    je T1_53
T1_2d:
    lea edx, T1_a1
    jmp T1_a1
T1_35:
    lea edx, T1_b3
    inc ecx
    mov dword ptr [SpriteRasterWholeGroups], ecx
    jmp T1_b3
T1_44:
    lea edx, T1_ad
    inc ecx
    mov dword ptr [SpriteRasterWholeGroups], ecx
    jmp T1_ad
T1_53:
    lea edx, T1_a7
    inc ecx
    mov dword ptr [SpriteRasterWholeGroups], ecx
    jmp T1_a7
T1_62:
    jmp edx
T1_64:
    cmp byte ptr [esi], al
    je T1_a5
T1_68:
    mov bl, byte ptr [esi]
    mov bl, byte ptr [ebp+ebx]
    mov byte ptr [edi], bl
    inc esi
    inc edi
    cmp byte ptr [esi], al
    je T1_ab
T1_76:
    mov bl, byte ptr [esi]
    mov bl, byte ptr [ebp+ebx]
    mov byte ptr [edi], bl
    inc esi
    inc edi
    cmp byte ptr [esi], al
    je T1_b1
T1_84:
    mov bl, byte ptr [esi]
    mov bl, byte ptr [ebp+ebx]
    mov byte ptr [edi], bl
    inc esi
    inc edi
    cmp byte ptr [esi], al
    je T1_b7
T1_92:
    mov bl, byte ptr [esi]
    mov bl, byte ptr [ebp+ebx]
    mov byte ptr [edi], bl
    inc esi
    inc edi
    dec ecx
    jne T1_64
    jmp T1_bc
T1_a1:
    cmp byte ptr [esi], al
    jne T1_68
T1_a5:
    inc esi
    inc edi
T1_a7:
    cmp byte ptr [esi], al
    jne T1_76
T1_ab:
    inc esi
    inc edi
T1_ad:
    cmp byte ptr [esi], al
    jne T1_84
T1_b1:
    inc esi
    inc edi
T1_b3:
    cmp byte ptr [esi], al
    jne T1_92
T1_b7:
    inc esi
    inc edi
    dec ecx
    jne T1_a1
T1_bc:
    mov ecx, dword ptr [SpriteRasterWholeGroups]
    add esi, dword ptr [SpriteRasterSrcRowTail]
    add edi, dword ptr [SpriteRasterDestinationRowSkip]
    dec dword ptr [SpriteRasterOutputRowCount]
    jne T1_62
    pop ebp
    pop edi
    pop esi
}
