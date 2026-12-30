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
    je F1_2d
    dec edx
    je F1_38
    dec edx
    je F1_4a
    dec edx
    je F1_59
F1_2d:
    lea edx, F1_bb
    jmp F1_bb
F1_38:
    lea edx, F1_cd
    inc ecx
    mov dword ptr [SpriteRasterWholeGroups], ecx
    jmp F1_cd
F1_4a:
    lea edx, F1_c7
    inc ecx
    mov dword ptr [SpriteRasterWholeGroups], ecx
    jmp F1_c7
F1_59:
    lea edx, F1_c1
    inc ecx
    mov dword ptr [SpriteRasterWholeGroups], ecx
    jmp F1_c1
F1_68:
    jmp edx
F1_6a:
    cmp byte ptr [esi], al
    je F1_bf
F1_6e:
    cmp byte ptr [esi], 0x0
    je F1_7b
    mov bl, byte ptr [edi]
    mov bl, byte ptr [ebp+ebx]
    mov byte ptr [edi], bl
F1_7b:
    inc esi
    inc edi
    cmp byte ptr [esi], al
    je F1_c5
F1_81:
    cmp byte ptr [esi], 0x0
    je F1_8e
    mov bl, byte ptr [edi]
    mov bl, byte ptr [ebp+ebx]
    mov byte ptr [edi], bl
F1_8e:
    inc esi
    inc edi
    cmp byte ptr [esi], al
    je F1_cb
F1_94:
    cmp byte ptr [esi], 0x0
    je F1_a1
    mov bl, byte ptr [edi]
    mov bl, byte ptr [ebp+ebx]
    mov byte ptr [edi], bl
F1_a1:
    inc esi
    inc edi
    cmp byte ptr [esi], al
    je F1_d1
F1_a7:
    cmp byte ptr [esi], 0x0
    je F1_b4
    mov bl, byte ptr [edi]
    mov bl, byte ptr [ebp+ebx]
    mov byte ptr [edi], bl
F1_b4:
    inc esi
    inc edi
    dec ecx
    jne F1_6a
    jmp F1_d6
F1_bb:
    cmp byte ptr [esi], al
    jne F1_6e
F1_bf:
    inc esi
    inc edi
F1_c1:
    cmp byte ptr [esi], al
    jne F1_81
F1_c5:
    inc esi
    inc edi
F1_c7:
    cmp byte ptr [esi], al
    jne F1_94
F1_cb:
    inc esi
    inc edi
F1_cd:
    cmp byte ptr [esi], al
    jne F1_a7
F1_d1:
    inc esi
    inc edi
    dec ecx
    jne F1_bb
F1_d6:
    mov ecx, dword ptr [SpriteRasterWholeGroups]
    add esi, dword ptr [SpriteRasterSrcRowTail]
    add edi, dword ptr [SpriteRasterDestinationRowSkip]
    dec dword ptr [SpriteRasterOutputRowCount]
    jne F1_68
    pop ebp
    pop edi
    pop esi
}
