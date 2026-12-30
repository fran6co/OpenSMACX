__asm {
    push esi
    push edi
    mov esi, dword ptr [source]
    mov edi, dword ptr [dest_ptr]
    mov ecx, dword ptr [SpriteRasterWholeGroups]
    mov edx, dword ptr [table]
    xor ebx, ebx
    push ebp
    mov ebp, edx
    mov edx, dword ptr [SpriteRasterDestinationWidth]
    and edx, 0x3
    je K1_2a
    dec edx
    je K1_32
    dec edx
    je K1_41
    dec edx
    je K1_50
K1_2a:
    lea edx, K1_a2
    jmp K1_a2
K1_32:
    lea edx, K1_b7
    inc ecx
    mov dword ptr [SpriteRasterWholeGroups], ecx
    jmp K1_b7
K1_41:
    lea edx, K1_b0
    inc ecx
    mov dword ptr [SpriteRasterWholeGroups], ecx
    jmp K1_b0
K1_50:
    lea edx, K1_a9
    inc ecx
    mov dword ptr [SpriteRasterWholeGroups], ecx
    jmp K1_a9
K1_5f:
    jmp edx
K1_61:
    cmp byte ptr [esi], 0x0
    jne K1_a7
K1_66:
    mov bl, byte ptr [edi]
    mov bl, byte ptr [ebp+ebx]
    mov byte ptr [edi], bl
    inc esi
    inc edi
    cmp byte ptr [esi], 0x0
    jne K1_ae
K1_75:
    mov bl, byte ptr [edi]
    mov bl, byte ptr [ebp+ebx]
    mov byte ptr [edi], bl
    inc esi
    inc edi
    cmp byte ptr [esi], 0x0
    jne K1_b5
K1_84:
    mov bl, byte ptr [edi]
    mov bl, byte ptr [ebp+ebx]
    mov byte ptr [edi], bl
    inc esi
    inc edi
    cmp byte ptr [esi], 0x0
    jne K1_bc
K1_93:
    mov bl, byte ptr [edi]
    mov bl, byte ptr [ebp+ebx]
    mov byte ptr [edi], bl
    inc esi
    inc edi
    dec ecx
    jne K1_61
    jmp K1_c1
K1_a2:
    cmp byte ptr [esi], 0x0
    je K1_66
K1_a7:
    inc esi
    inc edi
K1_a9:
    cmp byte ptr [esi], 0x0
    je K1_75
K1_ae:
    inc esi
    inc edi
K1_b0:
    cmp byte ptr [esi], 0x0
    je K1_84
K1_b5:
    inc esi
    inc edi
K1_b7:
    cmp byte ptr [esi], 0x0
    je K1_93
K1_bc:
    inc esi
    inc edi
    dec ecx
    jne K1_a2
K1_c1:
    mov ecx, dword ptr [SpriteRasterWholeGroups]
    add esi, dword ptr [SpriteRasterSrcRowTail]
    add edi, dword ptr [SpriteRasterDestinationRowSkip]
    dec dword ptr [SpriteRasterOutputRowCount]
    jne K1_5f
    pop ebp
    pop edi
    pop esi
}
