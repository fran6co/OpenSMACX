__asm {
    push edi
    push esi
    pushf
    cld
    mov eax, dword ptr [SpriteRasterSrcRowBytes]
    mul dword ptr [source_y]
    mov esi, eax
    add esi, dword ptr [source_col]
    add esi, dword ptr [source]
    mov edi, dword ptr [dest_ptr]
    mov edx, dword ptr [SpriteRasterColumnCursor]
    mov ebx, dword ptr [SpriteRasterSourceColumns]
    and ebx, 0x3
    mov ah, byte ptr [transparent]
    push ebp
    mov ebp, dword ptr [SpriteRasterDestinationRowPitch]
    je H3_40
    mov ecx, dword ptr [SpriteRasterWholeGroups]
    inc ecx
    mov dword ptr [SpriteRasterWholeGroups], ecx
H3_40:
    mov ecx, dword ptr [SpriteRasterWholeGroups]
    mov dword ptr [SpriteRasterRemainingColumns], ecx
    mov ecx, dword ptr [SpriteRasterYStepsCursor]
    mov al, byte ptr [ecx]
    add ecx, 0x4
    mov dword ptr [SpriteRasterYStepsCursor], ecx
    mov edx, dword ptr [SpriteRasterColumnCursor]
    cmp al, 0x1
    je H3_4be
    cmp al, 0x2
    je H3_38f
    cmp al, 0x3
    je H3_228
    mov ebx, dword ptr [SpriteRasterSourceColumns]
    and ebx, 0x3
    je H3_9e
    dec ebx
    je H3_8f
    dec ebx
    je H3_94
    dec ebx
    je H3_99
H3_8f:
    jmp H3_207
H3_94:
    jmp H3_1f9
H3_99:
    jmp H3_1eb
H3_9e:
    cmp byte ptr [esi], ah
    je H3_1e5
H3_a6:
    xor ebx, ebx
    mov bl, byte ptr [edi]
    add ebx, dword ptr [SpriteRasterRemapTable]
    mov al, byte ptr [ebx]
    mov ecx, dword ptr [edx]
H3_b4:
    mov byte ptr [edi], al
    inc edi
    dec ecx
    jne H3_b4
    add edi, ebp
    sub edi, dword ptr [edx]
    mov ecx, dword ptr [edx]
H3_c0:
    mov byte ptr [edi], al
    inc edi
    dec ecx
    jne H3_c0
    add edi, ebp
    sub edi, dword ptr [edx]
    mov ecx, dword ptr [edx]
H3_cc:
    mov byte ptr [edi], al
    inc edi
    dec ecx
    jne H3_cc
    add edi, ebp
    sub edi, dword ptr [edx]
    mov ecx, dword ptr [edx]
H3_d8:
    mov byte ptr [edi], al
    inc edi
    dec ecx
    jne H3_d8
    sub edi, ebp
    sub edi, ebp
    sub edi, ebp
    inc esi
    add edx, 0x4
    cmp byte ptr [esi], ah
    je H3_1f3
H3_f0:
    xor ebx, ebx
    mov bl, byte ptr [edi]
    add ebx, dword ptr [SpriteRasterRemapTable]
    mov al, byte ptr [ebx]
    mov ecx, dword ptr [edx]
H3_fe:
    mov byte ptr [edi], al
    inc edi
    dec ecx
    jne H3_fe
    add edi, ebp
    sub edi, dword ptr [edx]
    mov ecx, dword ptr [edx]
H3_10a:
    mov byte ptr [edi], al
    inc edi
    dec ecx
    jne H3_10a
    add edi, ebp
    sub edi, dword ptr [edx]
    mov ecx, dword ptr [edx]
H3_116:
    mov byte ptr [edi], al
    inc edi
    dec ecx
    jne H3_116
    add edi, ebp
    sub edi, dword ptr [edx]
    mov ecx, dword ptr [edx]
H3_122:
    mov byte ptr [edi], al
    inc edi
    dec ecx
    jne H3_122
    sub edi, ebp
    sub edi, ebp
    sub edi, ebp
    inc esi
    add edx, 0x4
    cmp byte ptr [esi], ah
    je H3_201
H3_13a:
    xor ebx, ebx
    mov bl, byte ptr [edi]
    add ebx, dword ptr [SpriteRasterRemapTable]
    mov al, byte ptr [ebx]
    mov ecx, dword ptr [edx]
H3_148:
    mov byte ptr [edi], al
    inc edi
    dec ecx
    jne H3_148
    add edi, ebp
    sub edi, dword ptr [edx]
    mov ecx, dword ptr [edx]
H3_154:
    mov byte ptr [edi], al
    inc edi
    dec ecx
    jne H3_154
    add edi, ebp
    sub edi, dword ptr [edx]
    mov ecx, dword ptr [edx]
H3_160:
    mov byte ptr [edi], al
    inc edi
    dec ecx
    jne H3_160
    add edi, ebp
    sub edi, dword ptr [edx]
    mov ecx, dword ptr [edx]
H3_16c:
    mov byte ptr [edi], al
    inc edi
    dec ecx
    jne H3_16c
    sub edi, ebp
    sub edi, ebp
    sub edi, ebp
    inc esi
    add edx, 0x4
    cmp byte ptr [esi], ah
    je H3_20f
H3_184:
    xor ebx, ebx
    mov bl, byte ptr [edi]
    add ebx, dword ptr [SpriteRasterRemapTable]
    mov al, byte ptr [ebx]
    mov ecx, dword ptr [edx]
H3_192:
    mov byte ptr [edi], al
    inc edi
    dec ecx
    jne H3_192
    add edi, ebp
    sub edi, dword ptr [edx]
    mov ecx, dword ptr [edx]
H3_19e:
    mov byte ptr [edi], al
    inc edi
    dec ecx
    jne H3_19e
    add edi, ebp
    sub edi, dword ptr [edx]
    mov ecx, dword ptr [edx]
H3_1aa:
    mov byte ptr [edi], al
    inc edi
    dec ecx
    jne H3_1aa
    add edi, ebp
    sub edi, dword ptr [edx]
    mov ecx, dword ptr [edx]
H3_1b6:
    mov byte ptr [edi], al
    inc edi
    dec ecx
    jne H3_1b6
    sub edi, ebp
    sub edi, ebp
    sub edi, ebp
    inc esi
    add edx, 0x4
    dec dword ptr [SpriteRasterRemainingColumns]
    jne H3_9e
    lea edi, [edi+2*ebp]
    lea edi, [edi+ebp]
    jmp H3_58b
H3_1dd:
    cmp byte ptr [esi], ah
    jne H3_a6
H3_1e5:
    inc esi
    add edi, dword ptr [edx]
    add edx, 0x4
H3_1eb:
    cmp byte ptr [esi], ah
    jne H3_f0
H3_1f3:
    inc esi
    add edi, dword ptr [edx]
    add edx, 0x4
H3_1f9:
    cmp byte ptr [esi], ah
    jne H3_13a
H3_201:
    inc esi
    add edi, dword ptr [edx]
    add edx, 0x4
H3_207:
    cmp byte ptr [esi], ah
    jne H3_184
H3_20f:
    inc esi
    add edi, dword ptr [edx]
    add edx, 0x4
    dec dword ptr [SpriteRasterRemainingColumns]
    jne H3_1dd
    lea edi, [edi+2*ebp]
    lea edi, [edi+ebp]
    jmp H3_58b
H3_228:
    mov ebx, dword ptr [SpriteRasterSourceColumns]
    and ebx, 0x3
    je H3_24b
    dec ebx
    je H3_23c
    dec ebx
    je H3_241
    dec ebx
    je H3_246
H3_23c:
    jmp H3_375
H3_241:
    jmp H3_367
H3_246:
    jmp H3_359
H3_24b:
    cmp byte ptr [esi], ah
    je H3_353
H3_253:
    xor ebx, ebx
    mov bl, byte ptr [edi]
    add ebx, dword ptr [SpriteRasterRemapTable]
    mov al, byte ptr [ebx]
    mov ecx, dword ptr [edx]
H3_261:
    mov byte ptr [edi], al
    inc edi
    dec ecx
    jne H3_261
    add edi, ebp
    sub edi, dword ptr [edx]
    mov ecx, dword ptr [edx]
H3_26d:
    mov byte ptr [edi], al
    inc edi
    dec ecx
    jne H3_26d
    add edi, ebp
    sub edi, dword ptr [edx]
    mov ecx, dword ptr [edx]
H3_279:
    mov byte ptr [edi], al
    inc edi
    dec ecx
    jne H3_279
    sub edi, ebp
    sub edi, ebp
    inc esi
    add edx, 0x4
    cmp byte ptr [esi], ah
    je H3_361
H3_28f:
    xor ebx, ebx
    mov bl, byte ptr [edi]
    add ebx, dword ptr [SpriteRasterRemapTable]
    mov al, byte ptr [ebx]
    mov ecx, dword ptr [edx]
H3_29d:
    mov byte ptr [edi], al
    inc edi
    dec ecx
    jne H3_29d
    add edi, ebp
    sub edi, dword ptr [edx]
    mov ecx, dword ptr [edx]
H3_2a9:
    mov byte ptr [edi], al
    inc edi
    dec ecx
    jne H3_2a9
    add edi, ebp
    sub edi, dword ptr [edx]
    mov ecx, dword ptr [edx]
H3_2b5:
    mov byte ptr [edi], al
    inc edi
    dec ecx
    jne H3_2b5
    sub edi, ebp
    sub edi, ebp
    inc esi
    add edx, 0x4
    cmp byte ptr [esi], ah
    je H3_36f
H3_2cb:
    xor ebx, ebx
    mov bl, byte ptr [edi]
    add ebx, dword ptr [SpriteRasterRemapTable]
    mov al, byte ptr [ebx]
    mov ecx, dword ptr [edx]
H3_2d9:
    mov byte ptr [edi], al
    inc edi
    dec ecx
    jne H3_2d9
    add edi, ebp
    sub edi, dword ptr [edx]
    mov ecx, dword ptr [edx]
H3_2e5:
    mov byte ptr [edi], al
    inc edi
    dec ecx
    jne H3_2e5
    add edi, ebp
    sub edi, dword ptr [edx]
    mov ecx, dword ptr [edx]
H3_2f1:
    mov byte ptr [edi], al
    inc edi
    dec ecx
    jne H3_2f1
    sub edi, ebp
    sub edi, ebp
    inc esi
    add edx, 0x4
    cmp byte ptr [esi], ah
    je H3_379
H3_303:
    xor ebx, ebx
    mov bl, byte ptr [edi]
    add ebx, dword ptr [SpriteRasterRemapTable]
    mov al, byte ptr [ebx]
    mov ecx, dword ptr [edx]
H3_311:
    mov byte ptr [edi], al
    inc edi
    dec ecx
    jne H3_311
    add edi, ebp
    sub edi, dword ptr [edx]
    mov ecx, dword ptr [edx]
H3_31d:
    mov byte ptr [edi], al
    inc edi
    dec ecx
    jne H3_31d
    add edi, ebp
    sub edi, dword ptr [edx]
    mov ecx, dword ptr [edx]
H3_329:
    mov byte ptr [edi], al
    inc edi
    dec ecx
    jne H3_329
    sub edi, ebp
    sub edi, ebp
    inc esi
    add edx, 0x4
    dec dword ptr [SpriteRasterRemainingColumns]
    jne H3_24b
    lea edi, [edi+2*ebp]
    jmp H3_58b
H3_34b:
    cmp byte ptr [esi], ah
    jne H3_253
H3_353:
    inc esi
    add edi, dword ptr [edx]
    add edx, 0x4
H3_359:
    cmp byte ptr [esi], ah
    jne H3_28f
H3_361:
    inc esi
    add edi, dword ptr [edx]
    add edx, 0x4
H3_367:
    cmp byte ptr [esi], ah
    jne H3_2cb
H3_36f:
    inc esi
    add edi, dword ptr [edx]
    add edx, 0x4
H3_375:
    cmp byte ptr [esi], ah
    jne H3_303
H3_379:
    inc esi
    add edi, dword ptr [edx]
    add edx, 0x4
    dec dword ptr [SpriteRasterRemainingColumns]
    jne H3_34b
    lea edi, [edi+2*ebp]
    jmp H3_58b
H3_38f:
    mov ebx, dword ptr [SpriteRasterSourceColumns]
    and ebx, 0x3
    je H3_3b2
    dec ebx
    je H3_3a3
    dec ebx
    je H3_3a8
    dec ebx
    je H3_3ad
H3_3a3:
    jmp H3_4a4
H3_3a8:
    jmp H3_496
H3_3ad:
    jmp H3_488
H3_3b2:
    cmp byte ptr [esi], ah
    je H3_482
H3_3ba:
    xor ebx, ebx
    mov bl, byte ptr [edi]
    add ebx, dword ptr [SpriteRasterRemapTable]
    mov al, byte ptr [ebx]
    mov ecx, dword ptr [edx]
H3_3c8:
    mov byte ptr [edi], al
    inc edi
    dec ecx
    jne H3_3c8
    add edi, ebp
    sub edi, dword ptr [edx]
    mov ecx, dword ptr [edx]
H3_3d4:
    mov byte ptr [edi], al
    inc edi
    dec ecx
    jne H3_3d4
    sub edi, ebp
    inc esi
    add edx, 0x4
    cmp byte ptr [esi], ah
    je H3_490
H3_3e8:
    xor ebx, ebx
    mov bl, byte ptr [edi]
    add ebx, dword ptr [SpriteRasterRemapTable]
    mov al, byte ptr [ebx]
    mov ecx, dword ptr [edx]
H3_3f6:
    mov byte ptr [edi], al
    inc edi
    dec ecx
    jne H3_3f6
    add edi, ebp
    sub edi, dword ptr [edx]
    mov ecx, dword ptr [edx]
H3_402:
    mov byte ptr [edi], al
    inc edi
    dec ecx
    jne H3_402
    sub edi, ebp
    inc esi
    add edx, 0x4
    cmp byte ptr [esi], ah
    je H3_49e
H3_416:
    xor ebx, ebx
    mov bl, byte ptr [edi]
    add ebx, dword ptr [SpriteRasterRemapTable]
    mov al, byte ptr [ebx]
    mov ecx, dword ptr [edx]
H3_424:
    mov byte ptr [edi], al
    inc edi
    dec ecx
    jne H3_424
    add edi, ebp
    sub edi, dword ptr [edx]
    mov ecx, dword ptr [edx]
H3_430:
    mov byte ptr [edi], al
    inc edi
    dec ecx
    jne H3_430
    sub edi, ebp
    inc esi
    add edx, 0x4
    cmp byte ptr [esi], ah
    je H3_4a8
H3_440:
    xor ebx, ebx
    mov bl, byte ptr [edi]
    add ebx, dword ptr [SpriteRasterRemapTable]
    mov al, byte ptr [ebx]
    mov ecx, dword ptr [edx]
H3_44e:
    mov byte ptr [edi], al
    inc edi
    dec ecx
    jne H3_44e
    add edi, ebp
    sub edi, dword ptr [edx]
    mov ecx, dword ptr [edx]
H3_45a:
    mov byte ptr [edi], al
    inc edi
    dec ecx
    jne H3_45a
    sub edi, ebp
    inc esi
    add edx, 0x4
    dec dword ptr [SpriteRasterRemainingColumns]
    jne H3_3b2
    lea edi, [edi+ebp]
    jmp H3_58b
H3_47a:
    cmp byte ptr [esi], ah
    jne H3_3ba
H3_482:
    inc esi
    add edi, dword ptr [edx]
    add edx, 0x4
H3_488:
    cmp byte ptr [esi], ah
    jne H3_3e8
H3_490:
    inc esi
    add edi, dword ptr [edx]
    add edx, 0x4
H3_496:
    cmp byte ptr [esi], ah
    jne H3_416
H3_49e:
    inc esi
    add edi, dword ptr [edx]
    add edx, 0x4
H3_4a4:
    cmp byte ptr [esi], ah
    jne H3_440
H3_4a8:
    inc esi
    add edi, dword ptr [edx]
    add edx, 0x4
    dec dword ptr [SpriteRasterRemainingColumns]
    jne H3_47a
    lea edi, [edi+ebp]
    jmp H3_58b
H3_4be:
    mov ebx, dword ptr [SpriteRasterSourceColumns]
    and ebx, 0x3
    je H3_4e1
    dec ebx
    je H3_4d2
    dec ebx
    je H3_4d7
    dec ebx
    je H3_4dc
H3_4d2:
    jmp H3_579
H3_4d7:
    jmp H3_56f
H3_4dc:
    jmp H3_565
H3_4e1:
    cmp byte ptr [esi], ah
    je H3_55f
H3_4e5:
    xor ebx, ebx
    mov bl, byte ptr [edi]
    add ebx, dword ptr [SpriteRasterRemapTable]
    mov al, byte ptr [ebx]
    mov ecx, dword ptr [edx]
H3_4f3:
    mov byte ptr [edi], al
    inc edi
    dec ecx
    jne H3_4f3
    inc esi
    add edx, 0x4
    cmp byte ptr [esi], ah
    je H3_569
H3_501:
    xor ebx, ebx
    mov bl, byte ptr [edi]
    add ebx, dword ptr [SpriteRasterRemapTable]
    mov al, byte ptr [ebx]
    mov ecx, dword ptr [edx]
H3_50f:
    mov byte ptr [edi], al
    inc edi
    dec ecx
    jne H3_50f
    inc esi
    add edx, 0x4
    cmp byte ptr [esi], ah
    je H3_573
H3_51d:
    xor ebx, ebx
    mov bl, byte ptr [edi]
    add ebx, dword ptr [SpriteRasterRemapTable]
    mov al, byte ptr [ebx]
    mov ecx, dword ptr [edx]
H3_52b:
    mov byte ptr [edi], al
    inc edi
    dec ecx
    jne H3_52b
    inc esi
    add edx, 0x4
    cmp byte ptr [esi], ah
    je H3_57d
H3_539:
    xor ebx, ebx
    mov bl, byte ptr [edi]
    add ebx, dword ptr [SpriteRasterRemapTable]
    mov al, byte ptr [ebx]
    mov ecx, dword ptr [edx]
H3_547:
    mov byte ptr [edi], al
    inc edi
    dec ecx
    jne H3_547
    inc esi
    add edx, 0x4
    dec dword ptr [SpriteRasterRemainingColumns]
    jne H3_4e1
    jmp H3_58b
H3_55b:
    cmp byte ptr [esi], ah
    jne H3_4e5
H3_55f:
    inc esi
    add edi, dword ptr [edx]
    add edx, 0x4
H3_565:
    cmp byte ptr [esi], ah
    jne H3_501
H3_569:
    inc esi
    add edi, dword ptr [edx]
    add edx, 0x4
H3_56f:
    cmp byte ptr [esi], ah
    jne H3_51d
H3_573:
    inc esi
    add edi, dword ptr [edx]
    add edx, 0x4
H3_579:
    cmp byte ptr [esi], ah
    jne H3_539
H3_57d:
    inc esi
    add edi, dword ptr [edx]
    add edx, 0x4
    dec dword ptr [SpriteRasterRemainingColumns]
    jne H3_55b
H3_58b:
    add esi, dword ptr [SpriteRasterSrcRowTail]
    add edi, dword ptr [SpriteRasterDestinationRowSkip]
    dec dword ptr [SpriteRasterSourceHeight]
    jne H3_40
    pop ebp
    popf
    pop esi
    pop edi
}
