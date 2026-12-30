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
    je D3_3a
    mov ecx, dword ptr [SpriteRasterWholeGroups]
    inc ecx
    mov dword ptr [SpriteRasterWholeGroups], ecx
D3_3a:
    mov ecx, dword ptr [SpriteRasterYStepsCursor]
    mov al, byte ptr [ecx]
    add ecx, 0x4
    mov dword ptr [SpriteRasterYStepsCursor], ecx
    mov ebp, dword ptr [SpriteRasterWholeGroups]
    mov edx, dword ptr [SpriteRasterColumnCursor]
    cmp al, 0x1
    je D3_44c
    cmp al, 0x2
    je D3_347
    cmp al, 0x3
    je D3_1fa
    mov ebx, dword ptr [SpriteRasterSourceColumns]
    and ebx, 0x3
    je D3_a4
    dec ebx
    je D3_83
    dec ebx
    je D3_8e
    dec ebx
    je D3_99
D3_83:
    mov ebx, dword ptr [SpriteRasterDestinationRowPitch]
    jmp D3_1e2
D3_8e:
    mov ebx, dword ptr [SpriteRasterDestinationRowPitch]
    jmp D3_1d4
D3_99:
    mov ebx, dword ptr [SpriteRasterDestinationRowPitch]
    jmp D3_1c6
D3_a4:
    mov ebx, dword ptr [SpriteRasterDestinationRowPitch]
D3_aa:
    cmp byte ptr [esi], ah
    je D3_1c0
D3_b2:
    mov al, byte ptr [esi]
    mov ecx, dword ptr [edx]
D3_b6:
    mov byte ptr [edi], al
    inc edi
    dec ecx
    jne D3_b6
    add edi, ebx
    sub edi, dword ptr [edx]
    mov ecx, dword ptr [edx]
D3_c2:
    mov byte ptr [edi], al
    inc edi
    dec ecx
    jne D3_c2
    add edi, ebx
    sub edi, dword ptr [edx]
    mov ecx, dword ptr [edx]
D3_ce:
    mov byte ptr [edi], al
    inc edi
    dec ecx
    jne D3_ce
    add edi, ebx
    sub edi, dword ptr [edx]
    mov ecx, dword ptr [edx]
D3_da:
    mov byte ptr [edi], al
    inc edi
    dec ecx
    jne D3_da
    sub edi, ebx
    sub edi, ebx
    sub edi, ebx
    inc esi
    add edx, 0x4
    cmp byte ptr [esi], ah
    je D3_1ce
D3_f2:
    mov al, byte ptr [esi]
    mov ecx, dword ptr [edx]
D3_f6:
    mov byte ptr [edi], al
    inc edi
    dec ecx
    jne D3_f6
    add edi, ebx
    sub edi, dword ptr [edx]
    mov ecx, dword ptr [edx]
D3_102:
    mov byte ptr [edi], al
    inc edi
    dec ecx
    jne D3_102
    add edi, ebx
    sub edi, dword ptr [edx]
    mov ecx, dword ptr [edx]
D3_10e:
    mov byte ptr [edi], al
    inc edi
    dec ecx
    jne D3_10e
    add edi, ebx
    sub edi, dword ptr [edx]
    mov ecx, dword ptr [edx]
D3_11a:
    mov byte ptr [edi], al
    inc edi
    dec ecx
    jne D3_11a
    sub edi, ebx
    sub edi, ebx
    sub edi, ebx
    inc esi
    add edx, 0x4
    cmp byte ptr [esi], ah
    je D3_1dc
D3_132:
    mov al, byte ptr [esi]
    mov ecx, dword ptr [edx]
D3_136:
    mov byte ptr [edi], al
    inc edi
    dec ecx
    jne D3_136
    add edi, ebx
    sub edi, dword ptr [edx]
    mov ecx, dword ptr [edx]
D3_142:
    mov byte ptr [edi], al
    inc edi
    dec ecx
    jne D3_142
    add edi, ebx
    sub edi, dword ptr [edx]
    mov ecx, dword ptr [edx]
D3_14e:
    mov byte ptr [edi], al
    inc edi
    dec ecx
    jne D3_14e
    add edi, ebx
    sub edi, dword ptr [edx]
    mov ecx, dword ptr [edx]
D3_15a:
    mov byte ptr [edi], al
    inc edi
    dec ecx
    jne D3_15a
    sub edi, ebx
    sub edi, ebx
    sub edi, ebx
    inc esi
    add edx, 0x4
    cmp byte ptr [esi], ah
    je D3_1e6
D3_16e:
    mov al, byte ptr [esi]
    mov ecx, dword ptr [edx]
D3_172:
    mov byte ptr [edi], al
    inc edi
    dec ecx
    jne D3_172
    add edi, ebx
    sub edi, dword ptr [edx]
    mov ecx, dword ptr [edx]
D3_17e:
    mov byte ptr [edi], al
    inc edi
    dec ecx
    jne D3_17e
    add edi, ebx
    sub edi, dword ptr [edx]
    mov ecx, dword ptr [edx]
D3_18a:
    mov byte ptr [edi], al
    inc edi
    dec ecx
    jne D3_18a
    add edi, ebx
    sub edi, dword ptr [edx]
    mov ecx, dword ptr [edx]
D3_196:
    mov byte ptr [edi], al
    inc edi
    dec ecx
    jne D3_196
    sub edi, ebx
    sub edi, ebx
    sub edi, ebx
    inc esi
    add edx, 0x4
    dec ebp
    jne D3_aa
    lea edi, [edi+2*ebx]
    lea edi, [edi+ebx]
    jmp D3_4f9
D3_1b8:
    cmp byte ptr [esi], ah
    jne D3_b2
D3_1c0:
    inc esi
    add edi, dword ptr [edx]
    add edx, 0x4
D3_1c6:
    cmp byte ptr [esi], ah
    jne D3_f2
D3_1ce:
    inc esi
    add edi, dword ptr [edx]
    add edx, 0x4
D3_1d4:
    cmp byte ptr [esi], ah
    jne D3_132
D3_1dc:
    inc esi
    add edi, dword ptr [edx]
    add edx, 0x4
D3_1e2:
    cmp byte ptr [esi], ah
    jne D3_16e
D3_1e6:
    inc esi
    add edi, dword ptr [edx]
    add edx, 0x4
    dec ebp
    jne D3_1b8
    lea edi, [edi+2*ebx]
    lea edi, [edi+ebx]
    jmp D3_4f9
D3_1fa:
    mov ebx, dword ptr [SpriteRasterSourceColumns]
    and ebx, 0x3
    je D3_22f
    dec ebx
    je D3_20e
    dec ebx
    je D3_219
    dec ebx
    je D3_224
D3_20e:
    mov ebx, dword ptr [SpriteRasterDestinationRowPitch]
    jmp D3_332
D3_219:
    mov ebx, dword ptr [SpriteRasterDestinationRowPitch]
    jmp D3_324
D3_224:
    mov ebx, dword ptr [SpriteRasterDestinationRowPitch]
    jmp D3_316
D3_22f:
    mov ebx, dword ptr [SpriteRasterDestinationRowPitch]
D3_235:
    cmp byte ptr [esi], ah
    je D3_310
D3_23d:
    mov al, byte ptr [esi]
    mov ecx, dword ptr [edx]
D3_241:
    mov byte ptr [edi], al
    inc edi
    dec ecx
    jne D3_241
    add edi, ebx
    sub edi, dword ptr [edx]
    mov ecx, dword ptr [edx]
D3_24d:
    mov byte ptr [edi], al
    inc edi
    dec ecx
    jne D3_24d
    add edi, ebx
    sub edi, dword ptr [edx]
    mov ecx, dword ptr [edx]
D3_259:
    mov byte ptr [edi], al
    inc edi
    dec ecx
    jne D3_259
    sub edi, ebx
    sub edi, ebx
    inc esi
    add edx, 0x4
    cmp byte ptr [esi], ah
    je D3_31e
D3_26f:
    mov al, byte ptr [esi]
    mov ecx, dword ptr [edx]
D3_273:
    mov byte ptr [edi], al
    inc edi
    dec ecx
    jne D3_273
    add edi, ebx
    sub edi, dword ptr [edx]
    mov ecx, dword ptr [edx]
D3_27f:
    mov byte ptr [edi], al
    inc edi
    dec ecx
    jne D3_27f
    add edi, ebx
    sub edi, dword ptr [edx]
    mov ecx, dword ptr [edx]
D3_28b:
    mov byte ptr [edi], al
    inc edi
    dec ecx
    jne D3_28b
    sub edi, ebx
    sub edi, ebx
    inc esi
    add edx, 0x4
    cmp byte ptr [esi], ah
    je D3_32c
D3_2a1:
    mov al, byte ptr [esi]
    mov ecx, dword ptr [edx]
D3_2a5:
    mov byte ptr [edi], al
    inc edi
    dec ecx
    jne D3_2a5
    add edi, ebx
    sub edi, dword ptr [edx]
    mov ecx, dword ptr [edx]
D3_2b1:
    mov byte ptr [edi], al
    inc edi
    dec ecx
    jne D3_2b1
    add edi, ebx
    sub edi, dword ptr [edx]
    mov ecx, dword ptr [edx]
D3_2bd:
    mov byte ptr [edi], al
    inc edi
    dec ecx
    jne D3_2bd
    sub edi, ebx
    sub edi, ebx
    inc esi
    add edx, 0x4
    cmp byte ptr [esi], ah
    je D3_336
D3_2cf:
    mov al, byte ptr [esi]
    mov ecx, dword ptr [edx]
D3_2d3:
    mov byte ptr [edi], al
    inc edi
    dec ecx
    jne D3_2d3
    add edi, ebx
    sub edi, dword ptr [edx]
    mov ecx, dword ptr [edx]
D3_2df:
    mov byte ptr [edi], al
    inc edi
    dec ecx
    jne D3_2df
    add edi, ebx
    sub edi, dword ptr [edx]
    mov ecx, dword ptr [edx]
D3_2eb:
    mov byte ptr [edi], al
    inc edi
    dec ecx
    jne D3_2eb
    sub edi, ebx
    sub edi, ebx
    inc esi
    add edx, 0x4
    dec ebp
    jne D3_235
    lea edi, [edi+2*ebx]
    jmp D3_4f9
D3_308:
    cmp byte ptr [esi], ah
    jne D3_23d
D3_310:
    inc esi
    add edi, dword ptr [edx]
    add edx, 0x4
D3_316:
    cmp byte ptr [esi], ah
    jne D3_26f
D3_31e:
    inc esi
    add edi, dword ptr [edx]
    add edx, 0x4
D3_324:
    cmp byte ptr [esi], ah
    jne D3_2a1
D3_32c:
    inc esi
    add edi, dword ptr [edx]
    add edx, 0x4
D3_332:
    cmp byte ptr [esi], ah
    jne D3_2cf
D3_336:
    inc esi
    add edi, dword ptr [edx]
    add edx, 0x4
    dec ebp
    jne D3_308
    lea edi, [edi+2*ebx]
    jmp D3_4f9
D3_347:
    mov ebx, dword ptr [SpriteRasterSourceColumns]
    and ebx, 0x3
    je D3_37c
    dec ebx
    je D3_35b
    dec ebx
    je D3_366
    dec ebx
    je D3_371
D3_35b:
    mov ebx, dword ptr [SpriteRasterDestinationRowPitch]
    jmp D3_437
D3_366:
    mov ebx, dword ptr [SpriteRasterDestinationRowPitch]
    jmp D3_42d
D3_371:
    mov ebx, dword ptr [SpriteRasterDestinationRowPitch]
    jmp D3_423
D3_37c:
    mov ebx, dword ptr [SpriteRasterDestinationRowPitch]
D3_382:
    cmp byte ptr [esi], ah
    je D3_41d
D3_38a:
    mov al, byte ptr [esi]
    mov ecx, dword ptr [edx]
D3_38e:
    mov byte ptr [edi], al
    inc edi
    dec ecx
    jne D3_38e
    add edi, ebx
    sub edi, dword ptr [edx]
    mov ecx, dword ptr [edx]
D3_39a:
    mov byte ptr [edi], al
    inc edi
    dec ecx
    jne D3_39a
    sub edi, ebx
    inc esi
    add edx, 0x4
    cmp byte ptr [esi], ah
    je D3_427
D3_3aa:
    mov al, byte ptr [esi]
    mov ecx, dword ptr [edx]
D3_3ae:
    mov byte ptr [edi], al
    inc edi
    dec ecx
    jne D3_3ae
    add edi, ebx
    sub edi, dword ptr [edx]
    mov ecx, dword ptr [edx]
D3_3ba:
    mov byte ptr [edi], al
    inc edi
    dec ecx
    jne D3_3ba
    sub edi, ebx
    inc esi
    add edx, 0x4
    cmp byte ptr [esi], ah
    je D3_431
D3_3ca:
    mov al, byte ptr [esi]
    mov ecx, dword ptr [edx]
D3_3ce:
    mov byte ptr [edi], al
    inc edi
    dec ecx
    jne D3_3ce
    add edi, ebx
    sub edi, dword ptr [edx]
    mov ecx, dword ptr [edx]
D3_3da:
    mov byte ptr [edi], al
    inc edi
    dec ecx
    jne D3_3da
    sub edi, ebx
    inc esi
    add edx, 0x4
    cmp byte ptr [esi], ah
    je D3_43b
D3_3ea:
    mov al, byte ptr [esi]
    mov ecx, dword ptr [edx]
D3_3ee:
    mov byte ptr [edi], al
    inc edi
    dec ecx
    jne D3_3ee
    add edi, ebx
    sub edi, dword ptr [edx]
    mov ecx, dword ptr [edx]
D3_3fa:
    mov byte ptr [edi], al
    inc edi
    dec ecx
    jne D3_3fa
    sub edi, ebx
    inc esi
    add edx, 0x4
    dec ebp
    jne D3_382
    lea edi, [edi+ebx]
    jmp D3_4f9
D3_415:
    cmp byte ptr [esi], ah
    jne D3_38a
D3_41d:
    inc esi
    add edi, dword ptr [edx]
    add edx, 0x4
D3_423:
    cmp byte ptr [esi], ah
    jne D3_3aa
D3_427:
    inc esi
    add edi, dword ptr [edx]
    add edx, 0x4
D3_42d:
    cmp byte ptr [esi], ah
    jne D3_3ca
D3_431:
    inc esi
    add edi, dword ptr [edx]
    add edx, 0x4
D3_437:
    cmp byte ptr [esi], ah
    jne D3_3ea
D3_43b:
    inc esi
    add edi, dword ptr [edx]
    add edx, 0x4
    dec ebp
    jne D3_415
    lea edi, [edi+ebx]
    jmp D3_4f9
D3_44c:
    mov ebx, dword ptr [SpriteRasterSourceColumns]
    and ebx, 0x3
    je D3_47b
    dec ebx
    je D3_460
    dec ebx
    je D3_46b
    dec ebx
    je D3_473
D3_460:
    mov ebx, dword ptr [SpriteRasterDestinationRowPitch]
    jmp D3_4ec
D3_46b:
    mov ebx, dword ptr [SpriteRasterDestinationRowPitch]
    jmp D3_4e2
D3_473:
    mov ebx, dword ptr [SpriteRasterDestinationRowPitch]
    jmp D3_4d8
D3_47b:
    mov ebx, dword ptr [SpriteRasterDestinationRowPitch]
D3_481:
    cmp byte ptr [esi], ah
    je D3_4d2
D3_485:
    mov al, byte ptr [esi]
    mov ecx, dword ptr [edx]
D3_489:
    mov byte ptr [edi], al
    inc edi
    dec ecx
    jne D3_489
    inc esi
    add edx, 0x4
    cmp byte ptr [esi], ah
    je D3_4dc
D3_497:
    mov al, byte ptr [esi]
    mov ecx, dword ptr [edx]
D3_49b:
    mov byte ptr [edi], al
    inc edi
    dec ecx
    jne D3_49b
    inc esi
    add edx, 0x4
    cmp byte ptr [esi], ah
    je D3_4e6
D3_4a9:
    mov al, byte ptr [esi]
    mov ecx, dword ptr [edx]
D3_4ad:
    mov byte ptr [edi], al
    inc edi
    dec ecx
    jne D3_4ad
    inc esi
    add edx, 0x4
    cmp byte ptr [esi], ah
    je D3_4f0
D3_4bb:
    mov al, byte ptr [esi]
    mov ecx, dword ptr [edx]
D3_4bf:
    mov byte ptr [edi], al
    inc edi
    dec ecx
    jne D3_4bf
    inc esi
    add edx, 0x4
    dec ebp
    jne D3_481
    jmp D3_4f9
D3_4ce:
    cmp byte ptr [esi], ah
    jne D3_485
D3_4d2:
    inc esi
    add edi, dword ptr [edx]
    add edx, 0x4
D3_4d8:
    cmp byte ptr [esi], ah
    jne D3_497
D3_4dc:
    inc esi
    add edi, dword ptr [edx]
    add edx, 0x4
D3_4e2:
    cmp byte ptr [esi], ah
    jne D3_4a9
D3_4e6:
    inc esi
    add edi, dword ptr [edx]
    add edx, 0x4
D3_4ec:
    cmp byte ptr [esi], ah
    jne D3_4bb
D3_4f0:
    inc esi
    add edi, dword ptr [edx]
    add edx, 0x4
    dec ebp
    jne D3_4ce
D3_4f9:
    add esi, dword ptr [SpriteRasterSrcRowTail]
    add edi, dword ptr [SpriteRasterDestinationRowSkip]
    mov ecx, dword ptr [SpriteRasterSourceHeight]
    dec ecx
    mov dword ptr [SpriteRasterSourceHeight], ecx
    jne D3_3a
    pop ebp
    popf
    pop esi
    pop edi
}
