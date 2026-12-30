__asm {
    push esi
    push edi
    mov esi, dword ptr [source]
    mov edi, dword ptr [dest_ptr]
    mov ecx, dword ptr [SpriteRasterWholeGroups]
    mov edx, dword ptr [table]
    xor ebx, ebx
    mov ah, byte ptr [transparent]
    push ebp
    mov ebp, edx
    mov edx, dword ptr [SpriteRasterDestinationWidth]
    and edx, 0x3
    je H1_2d
    dec edx
    je H1_35
    dec edx
    je H1_44
    dec edx
    je H1_53
H1_2d:
    lea edx, H1_a1
    jmp H1_a1
H1_35:
    lea edx, H1_b3
    inc ecx
    mov dword ptr [SpriteRasterWholeGroups], ecx
    jmp H1_b3
H1_44:
    lea edx, H1_ad
    inc ecx
    mov dword ptr [SpriteRasterWholeGroups], ecx
    jmp H1_ad
H1_53:
    lea edx, H1_a7
    inc ecx
    mov dword ptr [SpriteRasterWholeGroups], ecx
    jmp H1_a7
H1_62:
    jmp edx
H1_64:
    cmp byte ptr [esi], ah
    je H1_a5
H1_68:
    mov bl, byte ptr [edi]
    mov bl, byte ptr [ebp+ebx]
    mov byte ptr [edi], bl
    inc esi
    inc edi
    cmp byte ptr [esi], ah
    je H1_ab
H1_76:
    mov bl, byte ptr [edi]
    mov bl, byte ptr [ebp+ebx]
    mov byte ptr [edi], bl
    inc esi
    inc edi
    cmp byte ptr [esi], ah
    je H1_b1
H1_84:
    mov bl, byte ptr [edi]
    mov bl, byte ptr [ebp+ebx]
    mov byte ptr [edi], bl
    inc esi
    inc edi
    cmp byte ptr [esi], ah
    je H1_b7
H1_92:
    mov bl, byte ptr [edi]
    mov bl, byte ptr [ebp+ebx]
    mov byte ptr [edi], bl
    inc esi
    inc edi
    dec ecx
    jne H1_64
    jmp H1_bc
H1_a1:
    cmp byte ptr [esi], ah
    jne H1_68
H1_a5:
    inc esi
    inc edi
H1_a7:
    cmp byte ptr [esi], ah
    jne H1_76
H1_ab:
    inc esi
    inc edi
H1_ad:
    cmp byte ptr [esi], ah
    jne H1_84
H1_b1:
    inc esi
    inc edi
H1_b3:
    cmp byte ptr [esi], ah
    jne H1_92
H1_b7:
    inc esi
    inc edi
    dec ecx
    jne H1_a1
H1_bc:
    mov ecx, dword ptr [SpriteRasterWholeGroups]
    add esi, dword ptr [SpriteRasterSrcRowTail]
    add edi, dword ptr [SpriteRasterDestinationRowSkip]
    dec dword ptr [SpriteRasterOutputRowCount]
    jne H1_62
    pop ebp
    pop edi
    pop esi
}
