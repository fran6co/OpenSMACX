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
    je E3_40
    mov ecx, dword ptr [SpriteRasterWholeGroups]
    inc ecx
    mov dword ptr [SpriteRasterWholeGroups], ecx
E3_40:
    mov ecx, dword ptr [SpriteRasterWholeGroups]
    mov dword ptr [SpriteRasterRemainingColumns], ecx
    mov ecx, dword ptr [SpriteRasterYStepsCursor]
    mov al, byte ptr [ecx]
    add ecx, 0x4
    mov dword ptr [SpriteRasterYStepsCursor], ecx
    mov edx, dword ptr [SpriteRasterColumnCursor]
    cmp al, 0x1
    je E3_52a
    cmp al, 0x2
    je E3_3d7
    cmp al, 0x3
    je E3_24c
    mov ebx, dword ptr [SpriteRasterSourceColumns]
    and ebx, 0x3
    je E3_9e
    dec ebx
    je E3_8f
    dec ebx
    je E3_94
    dec ebx
    je E3_99
E3_8f:
    jmp E3_22b
E3_94:
    jmp E3_21d
E3_99:
    jmp E3_20f
E3_9e:
    cmp byte ptr [esi], ah
    je E3_209
E3_a6:
    cmp byte ptr [esi], 0x0
    jne E3_b9
    xor ebx, ebx
    mov bl, byte ptr [edi]
    add ebx, dword ptr [SpriteRasterRemapTable]
    mov al, byte ptr [ebx]
    jmp E3_bb
E3_b9:
    mov al, byte ptr [esi]
E3_bb:
    mov ecx, dword ptr [edx]
E3_bd:
    mov byte ptr [edi], al
    inc edi
    dec ecx
    jne E3_bd
    add edi, ebp
    sub edi, dword ptr [edx]
    mov ecx, dword ptr [edx]
E3_c9:
    mov byte ptr [edi], al
    inc edi
    dec ecx
    jne E3_c9
    add edi, ebp
    sub edi, dword ptr [edx]
    mov ecx, dword ptr [edx]
E3_d5:
    mov byte ptr [edi], al
    inc edi
    dec ecx
    jne E3_d5
    add edi, ebp
    sub edi, dword ptr [edx]
    mov ecx, dword ptr [edx]
E3_e1:
    mov byte ptr [edi], al
    inc edi
    dec ecx
    jne E3_e1
    sub edi, ebp
    sub edi, ebp
    sub edi, ebp
    inc esi
    add edx, 0x4
    cmp byte ptr [esi], ah
    je E3_217
E3_f9:
    cmp byte ptr [esi], 0x0
    jne E3_10c
    xor ebx, ebx
    mov bl, byte ptr [edi]
    add ebx, dword ptr [SpriteRasterRemapTable]
    mov al, byte ptr [ebx]
    jmp E3_10e
E3_10c:
    mov al, byte ptr [esi]
E3_10e:
    mov ecx, dword ptr [edx]
E3_110:
    mov byte ptr [edi], al
    inc edi
    dec ecx
    jne E3_110
    add edi, ebp
    sub edi, dword ptr [edx]
    mov ecx, dword ptr [edx]
E3_11c:
    mov byte ptr [edi], al
    inc edi
    dec ecx
    jne E3_11c
    add edi, ebp
    sub edi, dword ptr [edx]
    mov ecx, dword ptr [edx]
E3_128:
    mov byte ptr [edi], al
    inc edi
    dec ecx
    jne E3_128
    add edi, ebp
    sub edi, dword ptr [edx]
    mov ecx, dword ptr [edx]
E3_134:
    mov byte ptr [edi], al
    inc edi
    dec ecx
    jne E3_134
    sub edi, ebp
    sub edi, ebp
    sub edi, ebp
    inc esi
    add edx, 0x4
    cmp byte ptr [esi], ah
    je E3_225
E3_14c:
    cmp byte ptr [esi], 0x0
    jne E3_15f
    xor ebx, ebx
    mov bl, byte ptr [edi]
    add ebx, dword ptr [SpriteRasterRemapTable]
    mov al, byte ptr [ebx]
    jmp E3_161
E3_15f:
    mov al, byte ptr [esi]
E3_161:
    mov ecx, dword ptr [edx]
E3_163:
    mov byte ptr [edi], al
    inc edi
    dec ecx
    jne E3_163
    add edi, ebp
    sub edi, dword ptr [edx]
    mov ecx, dword ptr [edx]
E3_16f:
    mov byte ptr [edi], al
    inc edi
    dec ecx
    jne E3_16f
    add edi, ebp
    sub edi, dword ptr [edx]
    mov ecx, dword ptr [edx]
E3_17b:
    mov byte ptr [edi], al
    inc edi
    dec ecx
    jne E3_17b
    add edi, ebp
    sub edi, dword ptr [edx]
    mov ecx, dword ptr [edx]
E3_187:
    mov byte ptr [edi], al
    inc edi
    dec ecx
    jne E3_187
    sub edi, ebp
    sub edi, ebp
    sub edi, ebp
    inc esi
    add edx, 0x4
    cmp byte ptr [esi], ah
    je E3_233
E3_19f:
    cmp byte ptr [esi], 0x0
    jne E3_1b2
    xor ebx, ebx
    mov bl, byte ptr [edi]
    add ebx, dword ptr [SpriteRasterRemapTable]
    mov al, byte ptr [ebx]
    jmp E3_1b4
E3_1b2:
    mov al, byte ptr [esi]
E3_1b4:
    mov ecx, dword ptr [edx]
E3_1b6:
    mov byte ptr [edi], al
    inc edi
    dec ecx
    jne E3_1b6
    add edi, ebp
    sub edi, dword ptr [edx]
    mov ecx, dword ptr [edx]
E3_1c2:
    mov byte ptr [edi], al
    inc edi
    dec ecx
    jne E3_1c2
    add edi, ebp
    sub edi, dword ptr [edx]
    mov ecx, dword ptr [edx]
E3_1ce:
    mov byte ptr [edi], al
    inc edi
    dec ecx
    jne E3_1ce
    add edi, ebp
    sub edi, dword ptr [edx]
    mov ecx, dword ptr [edx]
E3_1da:
    mov byte ptr [edi], al
    inc edi
    dec ecx
    jne E3_1da
    sub edi, ebp
    sub edi, ebp
    sub edi, ebp
    inc esi
    add edx, 0x4
    dec dword ptr [SpriteRasterRemainingColumns]
    jne E3_9e
    lea edi, [edi+2*ebp]
    lea edi, [edi+ebp]
    jmp E3_62f
E3_201:
    cmp byte ptr [esi], ah
    jne E3_a6
E3_209:
    inc esi
    add edi, dword ptr [edx]
    add edx, 0x4
E3_20f:
    cmp byte ptr [esi], ah
    jne E3_f9
E3_217:
    inc esi
    add edi, dword ptr [edx]
    add edx, 0x4
E3_21d:
    cmp byte ptr [esi], ah
    jne E3_14c
E3_225:
    inc esi
    add edi, dword ptr [edx]
    add edx, 0x4
E3_22b:
    cmp byte ptr [esi], ah
    jne E3_19f
E3_233:
    inc esi
    add edi, dword ptr [edx]
    add edx, 0x4
    dec dword ptr [SpriteRasterRemainingColumns]
    jne E3_201
    lea edi, [edi+2*ebp]
    lea edi, [edi+ebp]
    jmp E3_62f
E3_24c:
    mov ebx, dword ptr [SpriteRasterSourceColumns]
    and ebx, 0x3
    je E3_26f
    dec ebx
    je E3_260
    dec ebx
    je E3_265
    dec ebx
    je E3_26a
E3_260:
    jmp E3_3bd
E3_265:
    jmp E3_3af
E3_26a:
    jmp E3_3a1
E3_26f:
    cmp byte ptr [esi], ah
    je E3_39b
E3_277:
    cmp byte ptr [esi], 0x0
    jne E3_28a
    xor ebx, ebx
    mov bl, byte ptr [edi]
    add ebx, dword ptr [SpriteRasterRemapTable]
    mov al, byte ptr [ebx]
    jmp E3_28c
E3_28a:
    mov al, byte ptr [esi]
E3_28c:
    mov ecx, dword ptr [edx]
E3_28e:
    mov byte ptr [edi], al
    inc edi
    dec ecx
    jne E3_28e
    add edi, ebp
    sub edi, dword ptr [edx]
    mov ecx, dword ptr [edx]
E3_29a:
    mov byte ptr [edi], al
    inc edi
    dec ecx
    jne E3_29a
    add edi, ebp
    sub edi, dword ptr [edx]
    mov ecx, dword ptr [edx]
E3_2a6:
    mov byte ptr [edi], al
    inc edi
    dec ecx
    jne E3_2a6
    sub edi, ebp
    sub edi, ebp
    inc esi
    add edx, 0x4
    cmp byte ptr [esi], ah
    je E3_3a9
E3_2bc:
    cmp byte ptr [esi], 0x0
    jne E3_2cf
    xor ebx, ebx
    mov bl, byte ptr [edi]
    add ebx, dword ptr [SpriteRasterRemapTable]
    mov al, byte ptr [ebx]
    jmp E3_2d1
E3_2cf:
    mov al, byte ptr [esi]
E3_2d1:
    mov ecx, dword ptr [edx]
E3_2d3:
    mov byte ptr [edi], al
    inc edi
    dec ecx
    jne E3_2d3
    add edi, ebp
    sub edi, dword ptr [edx]
    mov ecx, dword ptr [edx]
E3_2df:
    mov byte ptr [edi], al
    inc edi
    dec ecx
    jne E3_2df
    add edi, ebp
    sub edi, dword ptr [edx]
    mov ecx, dword ptr [edx]
E3_2eb:
    mov byte ptr [edi], al
    inc edi
    dec ecx
    jne E3_2eb
    sub edi, ebp
    sub edi, ebp
    inc esi
    add edx, 0x4
    cmp byte ptr [esi], ah
    je E3_3b7
E3_301:
    cmp byte ptr [esi], 0x0
    jne E3_314
    xor ebx, ebx
    mov bl, byte ptr [edi]
    add ebx, dword ptr [SpriteRasterRemapTable]
    mov al, byte ptr [ebx]
    jmp E3_316
E3_314:
    mov al, byte ptr [esi]
E3_316:
    mov ecx, dword ptr [edx]
E3_318:
    mov byte ptr [edi], al
    inc edi
    dec ecx
    jne E3_318
    add edi, ebp
    sub edi, dword ptr [edx]
    mov ecx, dword ptr [edx]
E3_324:
    mov byte ptr [edi], al
    inc edi
    dec ecx
    jne E3_324
    add edi, ebp
    sub edi, dword ptr [edx]
    mov ecx, dword ptr [edx]
E3_330:
    mov byte ptr [edi], al
    inc edi
    dec ecx
    jne E3_330
    sub edi, ebp
    sub edi, ebp
    inc esi
    add edx, 0x4
    cmp byte ptr [esi], ah
    je E3_3c1
E3_342:
    cmp byte ptr [esi], 0x0
    jne E3_355
    xor ebx, ebx
    mov bl, byte ptr [edi]
    add ebx, dword ptr [SpriteRasterRemapTable]
    mov al, byte ptr [ebx]
    jmp E3_357
E3_355:
    mov al, byte ptr [esi]
E3_357:
    mov ecx, dword ptr [edx]
E3_359:
    mov byte ptr [edi], al
    inc edi
    dec ecx
    jne E3_359
    add edi, ebp
    sub edi, dword ptr [edx]
    mov ecx, dword ptr [edx]
E3_365:
    mov byte ptr [edi], al
    inc edi
    dec ecx
    jne E3_365
    add edi, ebp
    sub edi, dword ptr [edx]
    mov ecx, dword ptr [edx]
E3_371:
    mov byte ptr [edi], al
    inc edi
    dec ecx
    jne E3_371
    sub edi, ebp
    sub edi, ebp
    inc esi
    add edx, 0x4
    dec dword ptr [SpriteRasterRemainingColumns]
    jne E3_26f
    lea edi, [edi+2*ebp]
    jmp E3_62f
E3_393:
    cmp byte ptr [esi], ah
    jne E3_277
E3_39b:
    inc esi
    add edi, dword ptr [edx]
    add edx, 0x4
E3_3a1:
    cmp byte ptr [esi], ah
    jne E3_2bc
E3_3a9:
    inc esi
    add edi, dword ptr [edx]
    add edx, 0x4
E3_3af:
    cmp byte ptr [esi], ah
    jne E3_301
E3_3b7:
    inc esi
    add edi, dword ptr [edx]
    add edx, 0x4
E3_3bd:
    cmp byte ptr [esi], ah
    jne E3_342
E3_3c1:
    inc esi
    add edi, dword ptr [edx]
    add edx, 0x4
    dec dword ptr [SpriteRasterRemainingColumns]
    jne E3_393
    lea edi, [edi+2*ebp]
    jmp E3_62f
E3_3d7:
    mov ebx, dword ptr [SpriteRasterSourceColumns]
    and ebx, 0x3
    je E3_3fa
    dec ebx
    je E3_3eb
    dec ebx
    je E3_3f0
    dec ebx
    je E3_3f5
E3_3eb:
    jmp E3_510
E3_3f0:
    jmp E3_502
E3_3f5:
    jmp E3_4f4
E3_3fa:
    cmp byte ptr [esi], ah
    je E3_4ee
E3_402:
    cmp byte ptr [esi], 0x0
    jne E3_415
    xor ebx, ebx
    mov bl, byte ptr [edi]
    add ebx, dword ptr [SpriteRasterRemapTable]
    mov al, byte ptr [ebx]
    jmp E3_417
E3_415:
    mov al, byte ptr [esi]
E3_417:
    mov ecx, dword ptr [edx]
E3_419:
    mov byte ptr [edi], al
    inc edi
    dec ecx
    jne E3_419
    add edi, ebp
    sub edi, dword ptr [edx]
    mov ecx, dword ptr [edx]
E3_425:
    mov byte ptr [edi], al
    inc edi
    dec ecx
    jne E3_425
    sub edi, ebp
    inc esi
    add edx, 0x4
    cmp byte ptr [esi], ah
    je E3_4fc
E3_439:
    cmp byte ptr [esi], 0x0
    jne E3_44c
    xor ebx, ebx
    mov bl, byte ptr [edi]
    add ebx, dword ptr [SpriteRasterRemapTable]
    mov al, byte ptr [ebx]
    jmp E3_44e
E3_44c:
    mov al, byte ptr [esi]
E3_44e:
    mov ecx, dword ptr [edx]
E3_450:
    mov byte ptr [edi], al
    inc edi
    dec ecx
    jne E3_450
    add edi, ebp
    sub edi, dword ptr [edx]
    mov ecx, dword ptr [edx]
E3_45c:
    mov byte ptr [edi], al
    inc edi
    dec ecx
    jne E3_45c
    sub edi, ebp
    inc esi
    add edx, 0x4
    cmp byte ptr [esi], ah
    je E3_50a
E3_470:
    cmp byte ptr [esi], 0x0
    jne E3_483
    xor ebx, ebx
    mov bl, byte ptr [edi]
    add ebx, dword ptr [SpriteRasterRemapTable]
    mov al, byte ptr [ebx]
    jmp E3_485
E3_483:
    mov al, byte ptr [esi]
E3_485:
    mov ecx, dword ptr [edx]
E3_487:
    mov byte ptr [edi], al
    inc edi
    dec ecx
    jne E3_487
    add edi, ebp
    sub edi, dword ptr [edx]
    mov ecx, dword ptr [edx]
E3_493:
    mov byte ptr [edi], al
    inc edi
    dec ecx
    jne E3_493
    sub edi, ebp
    inc esi
    add edx, 0x4
    cmp byte ptr [esi], ah
    je E3_514
E3_4a3:
    cmp byte ptr [esi], 0x0
    jne E3_4b6
    xor ebx, ebx
    mov bl, byte ptr [edi]
    add ebx, dword ptr [SpriteRasterRemapTable]
    mov al, byte ptr [ebx]
    jmp E3_4b8
E3_4b6:
    mov al, byte ptr [esi]
E3_4b8:
    mov ecx, dword ptr [edx]
E3_4ba:
    mov byte ptr [edi], al
    inc edi
    dec ecx
    jne E3_4ba
    add edi, ebp
    sub edi, dword ptr [edx]
    mov ecx, dword ptr [edx]
E3_4c6:
    mov byte ptr [edi], al
    inc edi
    dec ecx
    jne E3_4c6
    sub edi, ebp
    inc esi
    add edx, 0x4
    dec dword ptr [SpriteRasterRemainingColumns]
    jne E3_3fa
    lea edi, [edi+ebp]
    jmp E3_62f
E3_4e6:
    cmp byte ptr [esi], ah
    jne E3_402
E3_4ee:
    inc esi
    add edi, dword ptr [edx]
    add edx, 0x4
E3_4f4:
    cmp byte ptr [esi], ah
    jne E3_439
E3_4fc:
    inc esi
    add edi, dword ptr [edx]
    add edx, 0x4
E3_502:
    cmp byte ptr [esi], ah
    jne E3_470
E3_50a:
    inc esi
    add edi, dword ptr [edx]
    add edx, 0x4
E3_510:
    cmp byte ptr [esi], ah
    jne E3_4a3
E3_514:
    inc esi
    add edi, dword ptr [edx]
    add edx, 0x4
    dec dword ptr [SpriteRasterRemainingColumns]
    jne E3_4e6
    lea edi, [edi+ebp]
    jmp E3_62f
E3_52a:
    mov ebx, dword ptr [SpriteRasterSourceColumns]
    and ebx, 0x3
    je E3_54d
    dec ebx
    je E3_53e
    dec ebx
    je E3_543
    dec ebx
    je E3_548
E3_53e:
    jmp E3_61d
E3_543:
    jmp E3_613
E3_548:
    jmp E3_605
E3_54d:
    cmp byte ptr [esi], ah
    je E3_5ff
E3_555:
    cmp byte ptr [esi], 0x0
    jne E3_568
    xor ebx, ebx
    mov bl, byte ptr [edi]
    add ebx, dword ptr [SpriteRasterRemapTable]
    mov al, byte ptr [ebx]
    jmp E3_56a
E3_568:
    mov al, byte ptr [esi]
E3_56a:
    mov ecx, dword ptr [edx]
E3_56c:
    mov byte ptr [edi], al
    inc edi
    dec ecx
    jne E3_56c
    inc esi
    add edx, 0x4
    cmp byte ptr [esi], ah
    je E3_60d
E3_57e:
    cmp byte ptr [esi], 0x0
    jne E3_591
    xor ebx, ebx
    mov bl, byte ptr [edi]
    add ebx, dword ptr [SpriteRasterRemapTable]
    mov al, byte ptr [ebx]
    jmp E3_593
E3_591:
    mov al, byte ptr [esi]
E3_593:
    mov ecx, dword ptr [edx]
E3_595:
    mov byte ptr [edi], al
    inc edi
    dec ecx
    jne E3_595
    inc esi
    add edx, 0x4
    cmp byte ptr [esi], ah
    je E3_617
E3_5a3:
    cmp byte ptr [esi], 0x0
    jne E3_5b6
    xor ebx, ebx
    mov bl, byte ptr [edi]
    add ebx, dword ptr [SpriteRasterRemapTable]
    mov al, byte ptr [ebx]
    jmp E3_5b8
E3_5b6:
    mov al, byte ptr [esi]
E3_5b8:
    mov ecx, dword ptr [edx]
E3_5ba:
    mov byte ptr [edi], al
    inc edi
    dec ecx
    jne E3_5ba
    inc esi
    add edx, 0x4
    cmp byte ptr [esi], ah
    je E3_621
E3_5c8:
    cmp byte ptr [esi], 0x0
    jne E3_5db
    xor ebx, ebx
    mov bl, byte ptr [edi]
    add ebx, dword ptr [SpriteRasterRemapTable]
    mov al, byte ptr [ebx]
    jmp E3_5dd
E3_5db:
    mov al, byte ptr [esi]
E3_5dd:
    mov ecx, dword ptr [edx]
E3_5df:
    mov byte ptr [edi], al
    inc edi
    dec ecx
    jne E3_5df
    inc esi
    add edx, 0x4
    dec dword ptr [SpriteRasterRemainingColumns]
    jne E3_54d
    jmp E3_62f
E3_5f7:
    cmp byte ptr [esi], ah
    jne E3_555
E3_5ff:
    inc esi
    add edi, dword ptr [edx]
    add edx, 0x4
E3_605:
    cmp byte ptr [esi], ah
    jne E3_57e
E3_60d:
    inc esi
    add edi, dword ptr [edx]
    add edx, 0x4
E3_613:
    cmp byte ptr [esi], ah
    jne E3_5a3
E3_617:
    inc esi
    add edi, dword ptr [edx]
    add edx, 0x4
E3_61d:
    cmp byte ptr [esi], ah
    jne E3_5c8
E3_621:
    inc esi
    add edi, dword ptr [edx]
    add edx, 0x4
    dec dword ptr [SpriteRasterRemainingColumns]
    jne E3_5f7
E3_62f:
    add esi, dword ptr [SpriteRasterSrcRowTail]
    add edi, dword ptr [SpriteRasterDestinationRowSkip]
    dec dword ptr [SpriteRasterSourceHeight]
    jne E3_40
    pop ebp
    popf
    pop esi
    pop edi
}
