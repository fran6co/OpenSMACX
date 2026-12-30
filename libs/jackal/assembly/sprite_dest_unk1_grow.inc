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
    push ebp
    mov ebp, dword ptr [SpriteRasterDestinationRowPitch]
    je K3_3d
    mov ecx, dword ptr [SpriteRasterWholeGroups]
    inc ecx
    mov dword ptr [SpriteRasterWholeGroups], ecx
K3_3d:
    mov ecx, dword ptr [SpriteRasterWholeGroups]
    mov dword ptr [SpriteRasterRemainingColumns], ecx
    mov ecx, dword ptr [SpriteRasterYStepsCursor]
    mov al, byte ptr [ecx]
    add ecx, 0x4
    mov dword ptr [SpriteRasterYStepsCursor], ecx
    mov edx, dword ptr [SpriteRasterColumnCursor]
    cmp al, 0x1
    je K3_4d3
    cmp al, 0x2
    je K3_39c
    cmp al, 0x3
    je K3_22d
    mov ebx, dword ptr [SpriteRasterSourceColumns]
    and ebx, 0x3
    je K3_9b
    dec ebx
    je K3_8c
    dec ebx
    je K3_91
    dec ebx
    je K3_96
K3_8c:
    jmp K3_20b
K3_91:
    jmp K3_1fc
K3_96:
    jmp K3_1ed
K3_9b:
    cmp byte ptr [esi], 0x0
    jne K3_1e7
K3_a4:
    xor ebx, ebx
    mov bl, byte ptr [edi]
    add ebx, dword ptr [SpriteRasterRemapTable]
    mov al, byte ptr [ebx]
    mov ecx, dword ptr [edx]
K3_b2:
    mov byte ptr [edi], al
    inc edi
    dec ecx
    jne K3_b2
    add edi, ebp
    sub edi, dword ptr [edx]
    mov ecx, dword ptr [edx]
K3_be:
    mov byte ptr [edi], al
    inc edi
    dec ecx
    jne K3_be
    add edi, ebp
    sub edi, dword ptr [edx]
    mov ecx, dword ptr [edx]
K3_ca:
    mov byte ptr [edi], al
    inc edi
    dec ecx
    jne K3_ca
    add edi, ebp
    sub edi, dword ptr [edx]
    mov ecx, dword ptr [edx]
K3_d6:
    mov byte ptr [edi], al
    inc edi
    dec ecx
    jne K3_d6
    sub edi, ebp
    sub edi, ebp
    sub edi, ebp
    inc esi
    add edx, 0x4
    cmp byte ptr [esi], 0x0
    jne K3_1f6
K3_ef:
    xor ebx, ebx
    mov bl, byte ptr [edi]
    add ebx, dword ptr [SpriteRasterRemapTable]
    mov al, byte ptr [ebx]
    mov ecx, dword ptr [edx]
K3_fd:
    mov byte ptr [edi], al
    inc edi
    dec ecx
    jne K3_fd
    add edi, ebp
    sub edi, dword ptr [edx]
    mov ecx, dword ptr [edx]
K3_109:
    mov byte ptr [edi], al
    inc edi
    dec ecx
    jne K3_109
    add edi, ebp
    sub edi, dword ptr [edx]
    mov ecx, dword ptr [edx]
K3_115:
    mov byte ptr [edi], al
    inc edi
    dec ecx
    jne K3_115
    add edi, ebp
    sub edi, dword ptr [edx]
    mov ecx, dword ptr [edx]
K3_121:
    mov byte ptr [edi], al
    inc edi
    dec ecx
    jne K3_121
    sub edi, ebp
    sub edi, ebp
    sub edi, ebp
    inc esi
    add edx, 0x4
    cmp byte ptr [esi], 0x0
    jne K3_205
K3_13a:
    xor ebx, ebx
    mov bl, byte ptr [edi]
    add ebx, dword ptr [SpriteRasterRemapTable]
    mov al, byte ptr [ebx]
    mov ecx, dword ptr [edx]
K3_148:
    mov byte ptr [edi], al
    inc edi
    dec ecx
    jne K3_148
    add edi, ebp
    sub edi, dword ptr [edx]
    mov ecx, dword ptr [edx]
K3_154:
    mov byte ptr [edi], al
    inc edi
    dec ecx
    jne K3_154
    add edi, ebp
    sub edi, dword ptr [edx]
    mov ecx, dword ptr [edx]
K3_160:
    mov byte ptr [edi], al
    inc edi
    dec ecx
    jne K3_160
    add edi, ebp
    sub edi, dword ptr [edx]
    mov ecx, dword ptr [edx]
K3_16c:
    mov byte ptr [edi], al
    inc edi
    dec ecx
    jne K3_16c
    sub edi, ebp
    sub edi, ebp
    sub edi, ebp
    inc esi
    add edx, 0x4
    cmp byte ptr [esi], 0x0
    jne K3_214
K3_185:
    xor ebx, ebx
    mov bl, byte ptr [edi]
    add ebx, dword ptr [SpriteRasterRemapTable]
    mov al, byte ptr [ebx]
    mov ecx, dword ptr [edx]
K3_193:
    mov byte ptr [edi], al
    inc edi
    dec ecx
    jne K3_193
    add edi, ebp
    sub edi, dword ptr [edx]
    mov ecx, dword ptr [edx]
K3_19f:
    mov byte ptr [edi], al
    inc edi
    dec ecx
    jne K3_19f
    add edi, ebp
    sub edi, dword ptr [edx]
    mov ecx, dword ptr [edx]
K3_1ab:
    mov byte ptr [edi], al
    inc edi
    dec ecx
    jne K3_1ab
    add edi, ebp
    sub edi, dword ptr [edx]
    mov ecx, dword ptr [edx]
K3_1b7:
    mov byte ptr [edi], al
    inc edi
    dec ecx
    jne K3_1b7
    sub edi, ebp
    sub edi, ebp
    sub edi, ebp
    inc esi
    add edx, 0x4
    dec dword ptr [SpriteRasterRemainingColumns]
    jne K3_9b
    lea edi, [edi+2*ebp]
    lea edi, [edi+ebp]
    jmp K3_5a8
K3_1de:
    cmp byte ptr [esi], 0x0
    je K3_a4
K3_1e7:
    inc esi
    add edi, dword ptr [edx]
    add edx, 0x4
K3_1ed:
    cmp byte ptr [esi], 0x0
    je K3_ef
K3_1f6:
    inc esi
    add edi, dword ptr [edx]
    add edx, 0x4
K3_1fc:
    cmp byte ptr [esi], 0x0
    je K3_13a
K3_205:
    inc esi
    add edi, dword ptr [edx]
    add edx, 0x4
K3_20b:
    cmp byte ptr [esi], 0x0
    je K3_185
K3_214:
    inc esi
    add edi, dword ptr [edx]
    add edx, 0x4
    dec dword ptr [SpriteRasterRemainingColumns]
    jne K3_1de
    lea edi, [edi+2*ebp]
    lea edi, [edi+ebp]
    jmp K3_5a8
K3_22d:
    mov ebx, dword ptr [SpriteRasterSourceColumns]
    and ebx, 0x3
    je K3_250
    dec ebx
    je K3_241
    dec ebx
    je K3_246
    dec ebx
    je K3_24b
K3_241:
    jmp K3_381
K3_246:
    jmp K3_372
K3_24b:
    jmp K3_363
K3_250:
    cmp byte ptr [esi], 0x0
    jne K3_35d
K3_259:
    xor ebx, ebx
    mov bl, byte ptr [edi]
    add ebx, dword ptr [SpriteRasterRemapTable]
    mov al, byte ptr [ebx]
    mov ecx, dword ptr [edx]
K3_267:
    mov byte ptr [edi], al
    inc edi
    dec ecx
    jne K3_267
    add edi, ebp
    sub edi, dword ptr [edx]
    mov ecx, dword ptr [edx]
K3_273:
    mov byte ptr [edi], al
    inc edi
    dec ecx
    jne K3_273
    add edi, ebp
    sub edi, dword ptr [edx]
    mov ecx, dword ptr [edx]
K3_27f:
    mov byte ptr [edi], al
    inc edi
    dec ecx
    jne K3_27f
    sub edi, ebp
    sub edi, ebp
    inc esi
    add edx, 0x4
    cmp byte ptr [esi], 0x0
    jne K3_36c
K3_296:
    xor ebx, ebx
    mov bl, byte ptr [edi]
    add ebx, dword ptr [SpriteRasterRemapTable]
    mov al, byte ptr [ebx]
    mov ecx, dword ptr [edx]
K3_2a4:
    mov byte ptr [edi], al
    inc edi
    dec ecx
    jne K3_2a4
    add edi, ebp
    sub edi, dword ptr [edx]
    mov ecx, dword ptr [edx]
K3_2b0:
    mov byte ptr [edi], al
    inc edi
    dec ecx
    jne K3_2b0
    add edi, ebp
    sub edi, dword ptr [edx]
    mov ecx, dword ptr [edx]
K3_2bc:
    mov byte ptr [edi], al
    inc edi
    dec ecx
    jne K3_2bc
    sub edi, ebp
    sub edi, ebp
    inc esi
    add edx, 0x4
    cmp byte ptr [esi], 0x0
    jne K3_37b
K3_2d3:
    xor ebx, ebx
    mov bl, byte ptr [edi]
    add ebx, dword ptr [SpriteRasterRemapTable]
    mov al, byte ptr [ebx]
    mov ecx, dword ptr [edx]
K3_2e1:
    mov byte ptr [edi], al
    inc edi
    dec ecx
    jne K3_2e1
    add edi, ebp
    sub edi, dword ptr [edx]
    mov ecx, dword ptr [edx]
K3_2ed:
    mov byte ptr [edi], al
    inc edi
    dec ecx
    jne K3_2ed
    add edi, ebp
    sub edi, dword ptr [edx]
    mov ecx, dword ptr [edx]
K3_2f9:
    mov byte ptr [edi], al
    inc edi
    dec ecx
    jne K3_2f9
    sub edi, ebp
    sub edi, ebp
    inc esi
    add edx, 0x4
    cmp byte ptr [esi], 0x0
    jne K3_386
K3_30c:
    xor ebx, ebx
    mov bl, byte ptr [edi]
    add ebx, dword ptr [SpriteRasterRemapTable]
    mov al, byte ptr [ebx]
    mov ecx, dword ptr [edx]
K3_31a:
    mov byte ptr [edi], al
    inc edi
    dec ecx
    jne K3_31a
    add edi, ebp
    sub edi, dword ptr [edx]
    mov ecx, dword ptr [edx]
K3_326:
    mov byte ptr [edi], al
    inc edi
    dec ecx
    jne K3_326
    add edi, ebp
    sub edi, dword ptr [edx]
    mov ecx, dword ptr [edx]
K3_332:
    mov byte ptr [edi], al
    inc edi
    dec ecx
    jne K3_332
    sub edi, ebp
    sub edi, ebp
    inc esi
    add edx, 0x4
    dec dword ptr [SpriteRasterRemainingColumns]
    jne K3_250
    lea edi, [edi+2*ebp]
    jmp K3_5a8
K3_354:
    cmp byte ptr [esi], 0x0
    je K3_259
K3_35d:
    inc esi
    add edi, dword ptr [edx]
    add edx, 0x4
K3_363:
    cmp byte ptr [esi], 0x0
    je K3_296
K3_36c:
    inc esi
    add edi, dword ptr [edx]
    add edx, 0x4
K3_372:
    cmp byte ptr [esi], 0x0
    je K3_2d3
K3_37b:
    inc esi
    add edi, dword ptr [edx]
    add edx, 0x4
K3_381:
    cmp byte ptr [esi], 0x0
    je K3_30c
K3_386:
    inc esi
    add edi, dword ptr [edx]
    add edx, 0x4
    dec dword ptr [SpriteRasterRemainingColumns]
    jne K3_354
    lea edi, [edi+2*ebp]
    jmp K3_5a8
K3_39c:
    mov ebx, dword ptr [SpriteRasterSourceColumns]
    and ebx, 0x3
    je K3_3bf
    dec ebx
    je K3_3b0
    dec ebx
    je K3_3b5
    dec ebx
    je K3_3ba
K3_3b0:
    jmp K3_4b8
K3_3b5:
    jmp K3_4a9
K3_3ba:
    jmp K3_49a
K3_3bf:
    cmp byte ptr [esi], 0x0
    jne K3_494
K3_3c8:
    xor ebx, ebx
    mov bl, byte ptr [edi]
    add ebx, dword ptr [SpriteRasterRemapTable]
    mov al, byte ptr [ebx]
    mov ecx, dword ptr [edx]
K3_3d6:
    mov byte ptr [edi], al
    inc edi
    dec ecx
    jne K3_3d6
    add edi, ebp
    sub edi, dword ptr [edx]
    mov ecx, dword ptr [edx]
K3_3e2:
    mov byte ptr [edi], al
    inc edi
    dec ecx
    jne K3_3e2
    sub edi, ebp
    inc esi
    add edx, 0x4
    cmp byte ptr [esi], 0x0
    jne K3_4a3
K3_3f7:
    xor ebx, ebx
    mov bl, byte ptr [edi]
    add ebx, dword ptr [SpriteRasterRemapTable]
    mov al, byte ptr [ebx]
    mov ecx, dword ptr [edx]
K3_405:
    mov byte ptr [edi], al
    inc edi
    dec ecx
    jne K3_405
    add edi, ebp
    sub edi, dword ptr [edx]
    mov ecx, dword ptr [edx]
K3_411:
    mov byte ptr [edi], al
    inc edi
    dec ecx
    jne K3_411
    sub edi, ebp
    inc esi
    add edx, 0x4
    cmp byte ptr [esi], 0x0
    jne K3_4b2
K3_426:
    xor ebx, ebx
    mov bl, byte ptr [edi]
    add ebx, dword ptr [SpriteRasterRemapTable]
    mov al, byte ptr [ebx]
    mov ecx, dword ptr [edx]
K3_434:
    mov byte ptr [edi], al
    inc edi
    dec ecx
    jne K3_434
    add edi, ebp
    sub edi, dword ptr [edx]
    mov ecx, dword ptr [edx]
K3_440:
    mov byte ptr [edi], al
    inc edi
    dec ecx
    jne K3_440
    sub edi, ebp
    inc esi
    add edx, 0x4
    cmp byte ptr [esi], 0x0
    jne K3_4bd
K3_451:
    xor ebx, ebx
    mov bl, byte ptr [edi]
    add ebx, dword ptr [SpriteRasterRemapTable]
    mov al, byte ptr [ebx]
    mov ecx, dword ptr [edx]
K3_45f:
    mov byte ptr [edi], al
    inc edi
    dec ecx
    jne K3_45f
    add edi, ebp
    sub edi, dword ptr [edx]
    mov ecx, dword ptr [edx]
K3_46b:
    mov byte ptr [edi], al
    inc edi
    dec ecx
    jne K3_46b
    sub edi, ebp
    inc esi
    add edx, 0x4
    dec dword ptr [SpriteRasterRemainingColumns]
    jne K3_3bf
    lea edi, [edi+ebp]
    jmp K3_5a8
K3_48b:
    cmp byte ptr [esi], 0x0
    je K3_3c8
K3_494:
    inc esi
    add edi, dword ptr [edx]
    add edx, 0x4
K3_49a:
    cmp byte ptr [esi], 0x0
    je K3_3f7
K3_4a3:
    inc esi
    add edi, dword ptr [edx]
    add edx, 0x4
K3_4a9:
    cmp byte ptr [esi], 0x0
    je K3_426
K3_4b2:
    inc esi
    add edi, dword ptr [edx]
    add edx, 0x4
K3_4b8:
    cmp byte ptr [esi], 0x0
    je K3_451
K3_4bd:
    inc esi
    add edi, dword ptr [edx]
    add edx, 0x4
    dec dword ptr [SpriteRasterRemainingColumns]
    jne K3_48b
    lea edi, [edi+ebp]
    jmp K3_5a8
K3_4d3:
    mov ebx, dword ptr [SpriteRasterSourceColumns]
    and ebx, 0x3
    je K3_4f6
    dec ebx
    je K3_4e7
    dec ebx
    je K3_4ec
    dec ebx
    je K3_4f1
K3_4e7:
    jmp K3_595
K3_4ec:
    jmp K3_58a
K3_4f1:
    jmp K3_57f
K3_4f6:
    cmp byte ptr [esi], 0x0
    jne K3_579
K3_4fb:
    xor ebx, ebx
    mov bl, byte ptr [edi]
    add ebx, dword ptr [SpriteRasterRemapTable]
    mov al, byte ptr [ebx]
    mov ecx, dword ptr [edx]
K3_509:
    mov byte ptr [edi], al
    inc edi
    dec ecx
    jne K3_509
    inc esi
    add edx, 0x4
    cmp byte ptr [esi], 0x0
    jne K3_584
K3_518:
    xor ebx, ebx
    mov bl, byte ptr [edi]
    add ebx, dword ptr [SpriteRasterRemapTable]
    mov al, byte ptr [ebx]
    mov ecx, dword ptr [edx]
K3_526:
    mov byte ptr [edi], al
    inc edi
    dec ecx
    jne K3_526
    inc esi
    add edx, 0x4
    cmp byte ptr [esi], 0x0
    jne K3_58f
K3_535:
    xor ebx, ebx
    mov bl, byte ptr [edi]
    add ebx, dword ptr [SpriteRasterRemapTable]
    mov al, byte ptr [ebx]
    mov ecx, dword ptr [edx]
K3_543:
    mov byte ptr [edi], al
    inc edi
    dec ecx
    jne K3_543
    inc esi
    add edx, 0x4
    cmp byte ptr [esi], 0x0
    jne K3_59a
K3_552:
    xor ebx, ebx
    mov bl, byte ptr [edi]
    add ebx, dword ptr [SpriteRasterRemapTable]
    mov al, byte ptr [ebx]
    mov ecx, dword ptr [edx]
K3_560:
    mov byte ptr [edi], al
    inc edi
    dec ecx
    jne K3_560
    inc esi
    add edx, 0x4
    dec dword ptr [SpriteRasterRemainingColumns]
    jne K3_4f6
    jmp K3_5a8
K3_574:
    cmp byte ptr [esi], 0x0
    je K3_4fb
K3_579:
    inc esi
    add edi, dword ptr [edx]
    add edx, 0x4
K3_57f:
    cmp byte ptr [esi], 0x0
    je K3_518
K3_584:
    inc esi
    add edi, dword ptr [edx]
    add edx, 0x4
K3_58a:
    cmp byte ptr [esi], 0x0
    je K3_535
K3_58f:
    inc esi
    add edi, dword ptr [edx]
    add edx, 0x4
K3_595:
    cmp byte ptr [esi], 0x0
    je K3_552
K3_59a:
    inc esi
    add edi, dword ptr [edx]
    add edx, 0x4
    dec dword ptr [SpriteRasterRemainingColumns]
    jne K3_574
K3_5a8:
    add esi, dword ptr [SpriteRasterSrcRowTail]
    add edi, dword ptr [SpriteRasterDestinationRowSkip]
    dec dword ptr [SpriteRasterSourceHeight]
    jne K3_3d
    pop ebp
    popf
    pop esi
    pop edi
}
