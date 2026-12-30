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
    mov ah, byte ptr [transparent]
    mov ebx, dword ptr [SpriteRasterSourceColumns]
    and ebx, 0x3
    push ebp
    mov ebp, dword ptr [SpriteRasterDestinationRowPitch]
    je F3_40
    mov ecx, dword ptr [SpriteRasterWholeGroups]
    inc ecx
    mov dword ptr [SpriteRasterWholeGroups], ecx
F3_40:
    mov ecx, dword ptr [SpriteRasterWholeGroups]
    mov dword ptr [SpriteRasterRemainingColumns], ecx
    mov ecx, dword ptr [SpriteRasterYStepsCursor]
    mov al, byte ptr [ecx]
    add ecx, 0x4
    mov dword ptr [SpriteRasterYStepsCursor], ecx
    mov edx, dword ptr [SpriteRasterColumnCursor]
    cmp al, 0x1
    je F3_52a
    cmp al, 0x2
    je F3_3d7
    cmp al, 0x3
    je F3_24c
    mov ebx, dword ptr [SpriteRasterSourceColumns]
    and ebx, 0x3
    je F3_9e
    dec ebx
    je F3_8f
    dec ebx
    je F3_94
    dec ebx
    je F3_99
F3_8f:
    jmp F3_22b
F3_94:
    jmp F3_21d
F3_99:
    jmp F3_20f
F3_9e:
    cmp byte ptr [esi], ah
    je F3_209
F3_a6:
    cmp byte ptr [esi], 0x0
    mov ecx, dword ptr [edx]
    je F3_eb
    xor ebx, ebx
    mov bl, byte ptr [edi]
    add ebx, dword ptr [SpriteRasterRemapTable]
    mov al, byte ptr [ebx]
F3_b9:
    mov byte ptr [edi], al
    inc edi
    dec ecx
    jne F3_b9
    add edi, ebp
    sub edi, dword ptr [edx]
    mov ecx, dword ptr [edx]
F3_c5:
    mov byte ptr [edi], al
    inc edi
    dec ecx
    jne F3_c5
    add edi, ebp
    sub edi, dword ptr [edx]
    mov ecx, dword ptr [edx]
F3_d1:
    mov byte ptr [edi], al
    inc edi
    dec ecx
    jne F3_d1
    add edi, ebp
    sub edi, dword ptr [edx]
    mov ecx, dword ptr [edx]
F3_dd:
    mov byte ptr [edi], al
    inc edi
    dec ecx
    jne F3_dd
    sub edi, ebp
    sub edi, ebp
    sub edi, ebp
    jmp F3_ed
F3_eb:
    add edi, ecx
F3_ed:
    inc esi
    add edx, 0x4
    cmp byte ptr [esi], ah
    je F3_217
F3_f9:
    cmp byte ptr [esi], 0x0
    mov ecx, dword ptr [edx]
    je F3_13e
    xor ebx, ebx
    mov bl, byte ptr [edi]
    add ebx, dword ptr [SpriteRasterRemapTable]
    mov al, byte ptr [ebx]
F3_10c:
    mov byte ptr [edi], al
    inc edi
    dec ecx
    jne F3_10c
    add edi, ebp
    sub edi, dword ptr [edx]
    mov ecx, dword ptr [edx]
F3_118:
    mov byte ptr [edi], al
    inc edi
    dec ecx
    jne F3_118
    add edi, ebp
    sub edi, dword ptr [edx]
    mov ecx, dword ptr [edx]
F3_124:
    mov byte ptr [edi], al
    inc edi
    dec ecx
    jne F3_124
    add edi, ebp
    sub edi, dword ptr [edx]
    mov ecx, dword ptr [edx]
F3_130:
    mov byte ptr [edi], al
    inc edi
    dec ecx
    jne F3_130
    sub edi, ebp
    sub edi, ebp
    sub edi, ebp
    jmp F3_140
F3_13e:
    add edi, ecx
F3_140:
    inc esi
    add edx, 0x4
    cmp byte ptr [esi], ah
    je F3_225
F3_14c:
    cmp byte ptr [esi], 0x0
    mov ecx, dword ptr [edx]
    je F3_191
    xor ebx, ebx
    mov bl, byte ptr [edi]
    add ebx, dword ptr [SpriteRasterRemapTable]
    mov al, byte ptr [ebx]
F3_15f:
    mov byte ptr [edi], al
    inc edi
    dec ecx
    jne F3_15f
    add edi, ebp
    sub edi, dword ptr [edx]
    mov ecx, dword ptr [edx]
F3_16b:
    mov byte ptr [edi], al
    inc edi
    dec ecx
    jne F3_16b
    add edi, ebp
    sub edi, dword ptr [edx]
    mov ecx, dword ptr [edx]
F3_177:
    mov byte ptr [edi], al
    inc edi
    dec ecx
    jne F3_177
    add edi, ebp
    sub edi, dword ptr [edx]
    mov ecx, dword ptr [edx]
F3_183:
    mov byte ptr [edi], al
    inc edi
    dec ecx
    jne F3_183
    sub edi, ebp
    sub edi, ebp
    sub edi, ebp
    jmp F3_193
F3_191:
    add edi, ecx
F3_193:
    inc esi
    add edx, 0x4
    cmp byte ptr [esi], ah
    je F3_233
F3_19f:
    cmp byte ptr [esi], 0x0
    mov ecx, dword ptr [edx]
    je F3_1e4
    xor ebx, ebx
    mov bl, byte ptr [edi]
    add ebx, dword ptr [SpriteRasterRemapTable]
    mov al, byte ptr [ebx]
F3_1b2:
    mov byte ptr [edi], al
    inc edi
    dec ecx
    jne F3_1b2
    add edi, ebp
    sub edi, dword ptr [edx]
    mov ecx, dword ptr [edx]
F3_1be:
    mov byte ptr [edi], al
    inc edi
    dec ecx
    jne F3_1be
    add edi, ebp
    sub edi, dword ptr [edx]
    mov ecx, dword ptr [edx]
F3_1ca:
    mov byte ptr [edi], al
    inc edi
    dec ecx
    jne F3_1ca
    add edi, ebp
    sub edi, dword ptr [edx]
    mov ecx, dword ptr [edx]
F3_1d6:
    mov byte ptr [edi], al
    inc edi
    dec ecx
    jne F3_1d6
    sub edi, ebp
    sub edi, ebp
    sub edi, ebp
    jmp F3_1e6
F3_1e4:
    add edi, ecx
F3_1e6:
    inc esi
    add edx, 0x4
    dec dword ptr [SpriteRasterRemainingColumns]
    jne F3_9e
    lea edi, [edi+2*ebp]
    lea edi, [edi+ebp]
    jmp F3_62f
F3_201:
    cmp byte ptr [esi], ah
    jne F3_a6
F3_209:
    inc esi
    add edi, dword ptr [edx]
    add edx, 0x4
F3_20f:
    cmp byte ptr [esi], ah
    jne F3_f9
F3_217:
    inc esi
    add edi, dword ptr [edx]
    add edx, 0x4
F3_21d:
    cmp byte ptr [esi], ah
    jne F3_14c
F3_225:
    inc esi
    add edi, dword ptr [edx]
    add edx, 0x4
F3_22b:
    cmp byte ptr [esi], ah
    jne F3_19f
F3_233:
    inc esi
    add edi, dword ptr [edx]
    add edx, 0x4
    dec dword ptr [SpriteRasterRemainingColumns]
    jne F3_201
    lea edi, [edi+2*ebp]
    lea edi, [edi+ebp]
    jmp F3_62f
F3_24c:
    mov ebx, dword ptr [SpriteRasterSourceColumns]
    and ebx, 0x3
    je F3_26f
    dec ebx
    je F3_260
    dec ebx
    je F3_265
    dec ebx
    je F3_26a
F3_260:
    jmp F3_3bd
F3_265:
    jmp F3_3af
F3_26a:
    jmp F3_3a1
F3_26f:
    cmp byte ptr [esi], ah
    je F3_39b
F3_277:
    cmp byte ptr [esi], 0x0
    mov ecx, dword ptr [edx]
    je F3_2ae
    xor ebx, ebx
    mov bl, byte ptr [esi]
    add ebx, dword ptr [SpriteRasterRemapTable]
    mov al, byte ptr [ebx]
F3_28a:
    mov byte ptr [edi], al
    inc edi
    dec ecx
    jne F3_28a
    add edi, ebp
    sub edi, dword ptr [edx]
    mov ecx, dword ptr [edx]
F3_296:
    mov byte ptr [edi], al
    inc edi
    dec ecx
    jne F3_296
    add edi, ebp
    sub edi, dword ptr [edx]
    mov ecx, dword ptr [edx]
F3_2a2:
    mov byte ptr [edi], al
    inc edi
    dec ecx
    jne F3_2a2
    sub edi, ebp
    sub edi, ebp
    jmp F3_2b0
F3_2ae:
    add edi, ecx
F3_2b0:
    inc esi
    add edx, 0x4
    cmp byte ptr [esi], ah
    je F3_3a9
F3_2bc:
    cmp byte ptr [esi], 0x0
    mov ecx, dword ptr [edx]
    je F3_2f3
    xor ebx, ebx
    mov bl, byte ptr [esi]
    add ebx, dword ptr [SpriteRasterRemapTable]
    mov al, byte ptr [ebx]
F3_2cf:
    mov byte ptr [edi], al
    inc edi
    dec ecx
    jne F3_2cf
    add edi, ebp
    sub edi, dword ptr [edx]
    mov ecx, dword ptr [edx]
F3_2db:
    mov byte ptr [edi], al
    inc edi
    dec ecx
    jne F3_2db
    add edi, ebp
    sub edi, dword ptr [edx]
    mov ecx, dword ptr [edx]
F3_2e7:
    mov byte ptr [edi], al
    inc edi
    dec ecx
    jne F3_2e7
    sub edi, ebp
    sub edi, ebp
    jmp F3_2f5
F3_2f3:
    add edi, ecx
F3_2f5:
    inc esi
    add edx, 0x4
    cmp byte ptr [esi], ah
    je F3_3b7
F3_301:
    cmp byte ptr [esi], 0x0
    mov ecx, dword ptr [edx]
    je F3_338
    xor ebx, ebx
    mov bl, byte ptr [esi]
    add ebx, dword ptr [SpriteRasterRemapTable]
    mov al, byte ptr [ebx]
F3_314:
    mov byte ptr [edi], al
    inc edi
    dec ecx
    jne F3_314
    add edi, ebp
    sub edi, dword ptr [edx]
    mov ecx, dword ptr [edx]
F3_320:
    mov byte ptr [edi], al
    inc edi
    dec ecx
    jne F3_320
    add edi, ebp
    sub edi, dword ptr [edx]
    mov ecx, dword ptr [edx]
F3_32c:
    mov byte ptr [edi], al
    inc edi
    dec ecx
    jne F3_32c
    sub edi, ebp
    sub edi, ebp
    jmp F3_33a
F3_338:
    add edi, ecx
F3_33a:
    inc esi
    add edx, 0x4
    cmp byte ptr [esi], ah
    je F3_3c1
F3_342:
    cmp byte ptr [esi], 0x0
    mov ecx, dword ptr [edx]
    je F3_379
    xor ebx, ebx
    mov bl, byte ptr [esi]
    add ebx, dword ptr [SpriteRasterRemapTable]
    mov al, byte ptr [ebx]
F3_355:
    mov byte ptr [edi], al
    inc edi
    dec ecx
    jne F3_355
    add edi, ebp
    sub edi, dword ptr [edx]
    mov ecx, dword ptr [edx]
F3_361:
    mov byte ptr [edi], al
    inc edi
    dec ecx
    jne F3_361
    add edi, ebp
    sub edi, dword ptr [edx]
    mov ecx, dword ptr [edx]
F3_36d:
    mov byte ptr [edi], al
    inc edi
    dec ecx
    jne F3_36d
    sub edi, ebp
    sub edi, ebp
    jmp F3_37b
F3_379:
    add edi, ecx
F3_37b:
    inc esi
    add edx, 0x4
    dec dword ptr [SpriteRasterRemainingColumns]
    jne F3_26f
    lea edi, [edi+2*ebp]
    jmp F3_62f
F3_393:
    cmp byte ptr [esi], ah
    jne F3_277
F3_39b:
    inc esi
    add edi, dword ptr [edx]
    add edx, 0x4
F3_3a1:
    cmp byte ptr [esi], ah
    jne F3_2bc
F3_3a9:
    inc esi
    add edi, dword ptr [edx]
    add edx, 0x4
F3_3af:
    cmp byte ptr [esi], ah
    jne F3_301
F3_3b7:
    inc esi
    add edi, dword ptr [edx]
    add edx, 0x4
F3_3bd:
    cmp byte ptr [esi], ah
    jne F3_342
F3_3c1:
    inc esi
    add edi, dword ptr [edx]
    add edx, 0x4
    dec dword ptr [SpriteRasterRemainingColumns]
    jne F3_393
    lea edi, [edi+2*ebp]
    jmp F3_62f
F3_3d7:
    mov ebx, dword ptr [SpriteRasterSourceColumns]
    and ebx, 0x3
    je F3_3fa
    dec ebx
    je F3_3eb
    dec ebx
    je F3_3f0
    dec ebx
    je F3_3f5
F3_3eb:
    jmp F3_510
F3_3f0:
    jmp F3_502
F3_3f5:
    jmp F3_4f4
F3_3fa:
    cmp byte ptr [esi], ah
    je F3_4ee
F3_402:
    cmp byte ptr [esi], 0x0
    mov ecx, dword ptr [edx]
    je F3_42b
    xor ebx, ebx
    mov bl, byte ptr [esi]
    add ebx, dword ptr [SpriteRasterRemapTable]
    mov al, byte ptr [ebx]
F3_415:
    mov byte ptr [edi], al
    inc edi
    dec ecx
    jne F3_415
    add edi, ebp
    sub edi, dword ptr [edx]
    mov ecx, dword ptr [edx]
F3_421:
    mov byte ptr [edi], al
    inc edi
    dec ecx
    jne F3_421
    sub edi, ebp
    jmp F3_42d
F3_42b:
    add edi, ecx
F3_42d:
    inc esi
    add edx, 0x4
    cmp byte ptr [esi], ah
    je F3_4fc
F3_439:
    cmp byte ptr [esi], 0x0
    mov ecx, dword ptr [edx]
    je F3_462
    xor ebx, ebx
    mov bl, byte ptr [esi]
    add ebx, dword ptr [SpriteRasterRemapTable]
    mov al, byte ptr [ebx]
F3_44c:
    mov byte ptr [edi], al
    inc edi
    dec ecx
    jne F3_44c
    add edi, ebp
    sub edi, dword ptr [edx]
    mov ecx, dword ptr [edx]
F3_458:
    mov byte ptr [edi], al
    inc edi
    dec ecx
    jne F3_458
    sub edi, ebp
    jmp F3_464
F3_462:
    add edi, ecx
F3_464:
    inc esi
    add edx, 0x4
    cmp byte ptr [esi], ah
    je F3_50a
F3_470:
    cmp byte ptr [esi], 0x0
    mov ecx, dword ptr [edx]
    je F3_499
    xor ebx, ebx
    mov bl, byte ptr [esi]
    add ebx, dword ptr [SpriteRasterRemapTable]
    mov al, byte ptr [ebx]
F3_483:
    mov byte ptr [edi], al
    inc edi
    dec ecx
    jne F3_483
    add edi, ebp
    sub edi, dword ptr [edx]
    mov ecx, dword ptr [edx]
F3_48f:
    mov byte ptr [edi], al
    inc edi
    dec ecx
    jne F3_48f
    sub edi, ebp
    jmp F3_49b
F3_499:
    add edi, ecx
F3_49b:
    inc esi
    add edx, 0x4
    cmp byte ptr [esi], ah
    je F3_514
F3_4a3:
    cmp byte ptr [esi], 0x0
    mov ecx, dword ptr [edx]
    je F3_4cc
    xor ebx, ebx
    mov bl, byte ptr [esi]
    add ebx, dword ptr [SpriteRasterRemapTable]
    mov al, byte ptr [ebx]
F3_4b6:
    mov byte ptr [edi], al
    inc edi
    dec ecx
    jne F3_4b6
    add edi, ebp
    sub edi, dword ptr [edx]
    mov ecx, dword ptr [edx]
F3_4c2:
    mov byte ptr [edi], al
    inc edi
    dec ecx
    jne F3_4c2
    sub edi, ebp
    jmp F3_4ce
F3_4cc:
    add edi, ecx
F3_4ce:
    inc esi
    add edx, 0x4
    dec dword ptr [SpriteRasterRemainingColumns]
    jne F3_3fa
    lea edi, [edi+ebp]
    jmp F3_62f
F3_4e6:
    cmp byte ptr [esi], ah
    jne F3_402
F3_4ee:
    inc esi
    add edi, dword ptr [edx]
    add edx, 0x4
F3_4f4:
    cmp byte ptr [esi], ah
    jne F3_439
F3_4fc:
    inc esi
    add edi, dword ptr [edx]
    add edx, 0x4
F3_502:
    cmp byte ptr [esi], ah
    jne F3_470
F3_50a:
    inc esi
    add edi, dword ptr [edx]
    add edx, 0x4
F3_510:
    cmp byte ptr [esi], ah
    jne F3_4a3
F3_514:
    inc esi
    add edi, dword ptr [edx]
    add edx, 0x4
    dec dword ptr [SpriteRasterRemainingColumns]
    jne F3_4e6
    lea edi, [edi+ebp]
    jmp F3_62f
F3_52a:
    mov ebx, dword ptr [SpriteRasterSourceColumns]
    and ebx, 0x3
    je F3_54d
    dec ebx
    je F3_53e
    dec ebx
    je F3_543
    dec ebx
    je F3_548
F3_53e:
    jmp F3_61d
F3_543:
    jmp F3_613
F3_548:
    jmp F3_605
F3_54d:
    cmp byte ptr [esi], ah
    je F3_5ff
F3_555:
    cmp byte ptr [esi], 0x0
    mov ecx, dword ptr [edx]
    je F3_570
    xor ebx, ebx
    mov bl, byte ptr [esi]
    add ebx, dword ptr [SpriteRasterRemapTable]
    mov al, byte ptr [ebx]
F3_568:
    mov byte ptr [edi], al
    inc edi
    dec ecx
    jne F3_568
    jmp F3_572
F3_570:
    add edi, ecx
F3_572:
    inc esi
    add edx, 0x4
    cmp byte ptr [esi], ah
    je F3_60d
F3_57e:
    cmp byte ptr [esi], 0x0
    mov ecx, dword ptr [edx]
    je F3_599
    xor ebx, ebx
    mov bl, byte ptr [esi]
    add ebx, dword ptr [SpriteRasterRemapTable]
    mov al, byte ptr [ebx]
F3_591:
    mov byte ptr [edi], al
    inc edi
    dec ecx
    jne F3_591
    jmp F3_59b
F3_599:
    add edi, ecx
F3_59b:
    inc esi
    add edx, 0x4
    cmp byte ptr [esi], ah
    je F3_617
F3_5a3:
    cmp byte ptr [esi], 0x0
    mov ecx, dword ptr [edx]
    je F3_5be
    xor ebx, ebx
    mov bl, byte ptr [esi]
    add ebx, dword ptr [SpriteRasterRemapTable]
    mov al, byte ptr [ebx]
F3_5b6:
    mov byte ptr [edi], al
    inc edi
    dec ecx
    jne F3_5b6
    jmp F3_5c0
F3_5be:
    add edi, ecx
F3_5c0:
    inc esi
    add edx, 0x4
    cmp byte ptr [esi], ah
    je F3_621
F3_5c8:
    cmp byte ptr [esi], 0x0
    mov ecx, dword ptr [edx]
    je F3_5e3
    xor ebx, ebx
    mov bl, byte ptr [esi]
    add ebx, dword ptr [SpriteRasterRemapTable]
    mov al, byte ptr [ebx]
F3_5db:
    mov byte ptr [edi], al
    inc edi
    dec ecx
    jne F3_5db
    jmp F3_5e5
F3_5e3:
    add edi, ecx
F3_5e5:
    inc esi
    add edx, 0x4
    dec dword ptr [SpriteRasterRemainingColumns]
    jne F3_54d
    jmp F3_62f
F3_5f7:
    cmp byte ptr [esi], ah
    jne F3_555
F3_5ff:
    inc esi
    add edi, dword ptr [edx]
    add edx, 0x4
F3_605:
    cmp byte ptr [esi], ah
    jne F3_57e
F3_60d:
    inc esi
    add edi, dword ptr [edx]
    add edx, 0x4
F3_613:
    cmp byte ptr [esi], ah
    jne F3_5a3
F3_617:
    inc esi
    add edi, dword ptr [edx]
    add edx, 0x4
F3_61d:
    cmp byte ptr [esi], ah
    jne F3_5c8
F3_621:
    inc esi
    add edi, dword ptr [edx]
    add edx, 0x4
    dec dword ptr [SpriteRasterRemainingColumns]
    jne F3_5f7
F3_62f:
    add esi, dword ptr [SpriteRasterSrcRowTail]
    add edi, dword ptr [SpriteRasterDestinationRowSkip]
    dec dword ptr [SpriteRasterSourceHeight]
    jne F3_40
    pop ebp
    popf
    pop esi
    pop edi
}
