__asm {
    push esi
    push edi
    mov esi, dword ptr [source]
    mov edi, dword ptr [dest_ptr]
    mov ecx, dword ptr [SpriteRasterWholeGroups]
    mov al, byte ptr [transparent]
    mov edx, dword ptr [multi_table]
    xor ebx, ebx
    push ebp
    mov ebp, edx
    mov edx, dword ptr [SpriteRasterDestinationWidth]
    and edx, 0x3
    je G1_2d
    dec edx
    je G1_35
    dec edx
    je G1_44
    dec edx
    je G1_53
G1_2d:
    lea edx, G1_a9
    jmp G1_a9
G1_35:
    lea edx, G1_bb
    inc ecx
    mov dword ptr [SpriteRasterWholeGroups], ecx
    jmp G1_bb
G1_44:
    lea edx, G1_b5
    inc ecx
    mov dword ptr [SpriteRasterWholeGroups], ecx
    jmp G1_b5
G1_53:
    lea edx, G1_af
    inc ecx
    mov dword ptr [SpriteRasterWholeGroups], ecx
    jmp G1_af
G1_62:
    jmp edx
G1_64:
    cmp byte ptr [esi], al
    je G1_ad
G1_68:
    mov bh, byte ptr [esi]
    mov bl, byte ptr [edi]
    mov bl, byte ptr [ebp+ebx]
    mov byte ptr [edi], bl
    inc esi
    inc edi
    cmp byte ptr [esi], al
    je G1_b3
G1_78:
    mov bh, byte ptr [esi]
    mov bl, byte ptr [edi]
    mov bl, byte ptr [ebp+ebx]
    mov byte ptr [edi], bl
    inc esi
    inc edi
    cmp byte ptr [esi], al
    je G1_b9
G1_88:
    mov bh, byte ptr [esi]
    mov bl, byte ptr [edi]
    mov bl, byte ptr [ebp+ebx]
    mov byte ptr [edi], bl
    inc esi
    inc edi
    cmp byte ptr [esi], al
    je G1_bf
G1_98:
    mov bh, byte ptr [esi]
    mov bl, byte ptr [edi]
    mov bl, byte ptr [ebp+ebx]
    mov byte ptr [edi], bl
    inc esi
    inc edi
    dec ecx
    jne G1_64
    jmp G1_c4
G1_a9:
    cmp byte ptr [esi], al
    jne G1_68
G1_ad:
    inc esi
    inc edi
G1_af:
    cmp byte ptr [esi], al
    jne G1_78
G1_b3:
    inc esi
    inc edi
G1_b5:
    cmp byte ptr [esi], al
    jne G1_88
G1_b9:
    inc esi
    inc edi
G1_bb:
    cmp byte ptr [esi], al
    jne G1_98
G1_bf:
    inc esi
    inc edi
    dec ecx
    jne G1_a9
G1_c4:
    mov ecx, dword ptr [SpriteRasterWholeGroups]
    add esi, dword ptr [SpriteRasterSrcRowTail]
    add edi, dword ptr [SpriteRasterDestinationRowSkip]
    dec dword ptr [SpriteRasterOutputRowCount]
    jne G1_62
    pop ebp
    pop edi
    pop esi
}
