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
    je G3_40
    mov ecx, dword ptr [SpriteRasterWholeGroups]
    inc ecx
    mov dword ptr [SpriteRasterWholeGroups], ecx
G3_40:
    mov ecx, dword ptr [SpriteRasterWholeGroups]
    mov dword ptr [SpriteRasterRemainingColumns], ecx
    mov ecx, dword ptr [SpriteRasterYStepsCursor]
    mov al, byte ptr [ecx]
    add ecx, 0x4
    mov dword ptr [SpriteRasterYStepsCursor], ecx
    mov edx, dword ptr [SpriteRasterColumnCursor]
    cmp al, 0x1
    je G3_4d6
    cmp al, 0x2
    je G3_39f
    cmp al, 0x3
    je G3_230
    mov ebx, dword ptr [SpriteRasterSourceColumns]
    and ebx, 0x3
    je G3_9e
    dec ebx
    je G3_8f
    dec ebx
    je G3_94
    dec ebx
    je G3_99
G3_8f:
    jmp G3_20f
G3_94:
    jmp G3_201
G3_99:
    jmp G3_1f3
G3_9e:
    cmp byte ptr [esi], ah
    je G3_1ed
G3_a6:
    xor ebx, ebx
    mov bh, byte ptr [esi]
    mov bl, byte ptr [edi]
    add ebx, dword ptr [SpriteRasterRemapTable]
    mov al, byte ptr [ebx]
    mov ecx, dword ptr [edx]
G3_b6:
    mov byte ptr [edi], al
    inc edi
    dec ecx
    jne G3_b6
    add edi, ebp
    sub edi, dword ptr [edx]
    mov ecx, dword ptr [edx]
G3_c2:
    mov byte ptr [edi], al
    inc edi
    dec ecx
    jne G3_c2
    add edi, ebp
    sub edi, dword ptr [edx]
    mov ecx, dword ptr [edx]
G3_ce:
    mov byte ptr [edi], al
    inc edi
    dec ecx
    jne G3_ce
    add edi, ebp
    sub edi, dword ptr [edx]
    mov ecx, dword ptr [edx]
G3_da:
    mov byte ptr [edi], al
    inc edi
    dec ecx
    jne G3_da
    sub edi, ebp
    sub edi, ebp
    sub edi, ebp
    inc esi
    add edx, 0x4
    cmp byte ptr [esi], ah
    je G3_1fb
G3_f2:
    xor ebx, ebx
    mov bh, byte ptr [esi]
    mov bl, byte ptr [edi]
    add ebx, dword ptr [SpriteRasterRemapTable]
    mov al, byte ptr [ebx]
    mov ecx, dword ptr [edx]
G3_102:
    mov byte ptr [edi], al
    inc edi
    dec ecx
    jne G3_102
    add edi, ebp
    sub edi, dword ptr [edx]
    mov ecx, dword ptr [edx]
G3_10e:
    mov byte ptr [edi], al
    inc edi
    dec ecx
    jne G3_10e
    add edi, ebp
    sub edi, dword ptr [edx]
    mov ecx, dword ptr [edx]
G3_11a:
    mov byte ptr [edi], al
    inc edi
    dec ecx
    jne G3_11a
    add edi, ebp
    sub edi, dword ptr [edx]
    mov ecx, dword ptr [edx]
G3_126:
    mov byte ptr [edi], al
    inc edi
    dec ecx
    jne G3_126
    sub edi, ebp
    sub edi, ebp
    sub edi, ebp
    inc esi
    add edx, 0x4
    cmp byte ptr [esi], ah
    je G3_209
G3_13e:
    xor ebx, ebx
    mov bh, byte ptr [esi]
    mov bl, byte ptr [edi]
    add ebx, dword ptr [SpriteRasterRemapTable]
    mov al, byte ptr [ebx]
    mov ecx, dword ptr [edx]
G3_14e:
    mov byte ptr [edi], al
    inc edi
    dec ecx
    jne G3_14e
    add edi, ebp
    sub edi, dword ptr [edx]
    mov ecx, dword ptr [edx]
G3_15a:
    mov byte ptr [edi], al
    inc edi
    dec ecx
    jne G3_15a
    add edi, ebp
    sub edi, dword ptr [edx]
    mov ecx, dword ptr [edx]
G3_166:
    mov byte ptr [edi], al
    inc edi
    dec ecx
    jne G3_166
    add edi, ebp
    sub edi, dword ptr [edx]
    mov ecx, dword ptr [edx]
G3_172:
    mov byte ptr [edi], al
    inc edi
    dec ecx
    jne G3_172
    sub edi, ebp
    sub edi, ebp
    sub edi, ebp
    inc esi
    add edx, 0x4
    cmp byte ptr [esi], ah
    je G3_217
G3_18a:
    xor ebx, ebx
    mov bh, byte ptr [esi]
    mov bl, byte ptr [edi]
    add ebx, dword ptr [SpriteRasterRemapTable]
    mov al, byte ptr [ebx]
    mov ecx, dword ptr [edx]
G3_19a:
    mov byte ptr [edi], al
    inc edi
    dec ecx
    jne G3_19a
    add edi, ebp
    sub edi, dword ptr [edx]
    mov ecx, dword ptr [edx]
G3_1a6:
    mov byte ptr [edi], al
    inc edi
    dec ecx
    jne G3_1a6
    add edi, ebp
    sub edi, dword ptr [edx]
    mov ecx, dword ptr [edx]
G3_1b2:
    mov byte ptr [edi], al
    inc edi
    dec ecx
    jne G3_1b2
    add edi, ebp
    sub edi, dword ptr [edx]
    mov ecx, dword ptr [edx]
G3_1be:
    mov byte ptr [edi], al
    inc edi
    dec ecx
    jne G3_1be
    sub edi, ebp
    sub edi, ebp
    sub edi, ebp
    inc esi
    add edx, 0x4
    dec dword ptr [SpriteRasterRemainingColumns]
    jne G3_9e
    lea edi, [edi+2*ebp]
    lea edi, [edi+ebp]
    jmp G3_5b7
G3_1e5:
    cmp byte ptr [esi], ah
    jne G3_a6
G3_1ed:
    inc esi
    add edi, dword ptr [edx]
    add edx, 0x4
G3_1f3:
    cmp byte ptr [esi], ah
    jne G3_f2
G3_1fb:
    inc esi
    add edi, dword ptr [edx]
    add edx, 0x4
G3_201:
    cmp byte ptr [esi], ah
    jne G3_13e
G3_209:
    inc esi
    add edi, dword ptr [edx]
    add edx, 0x4
G3_20f:
    cmp byte ptr [esi], ah
    jne G3_18a
G3_217:
    inc esi
    add edi, dword ptr [edx]
    add edx, 0x4
    dec dword ptr [SpriteRasterRemainingColumns]
    jne G3_1e5
    lea edi, [edi+2*ebp]
    lea edi, [edi+ebp]
    jmp G3_5b7
G3_230:
    mov ebx, dword ptr [SpriteRasterSourceColumns]
    and ebx, 0x3
    je G3_253
    dec ebx
    je G3_244
    dec ebx
    je G3_249
    dec ebx
    je G3_24e
G3_244:
    jmp G3_385
G3_249:
    jmp G3_377
G3_24e:
    jmp G3_369
G3_253:
    cmp byte ptr [esi], ah
    je G3_363
G3_25b:
    xor ebx, ebx
    mov bh, byte ptr [esi]
    mov bl, byte ptr [edi]
    add ebx, dword ptr [SpriteRasterRemapTable]
    mov al, byte ptr [ebx]
    mov ecx, dword ptr [edx]
G3_26b:
    mov byte ptr [edi], al
    inc edi
    dec ecx
    jne G3_26b
    add edi, ebp
    sub edi, dword ptr [edx]
    mov ecx, dword ptr [edx]
G3_277:
    mov byte ptr [edi], al
    inc edi
    dec ecx
    jne G3_277
    add edi, ebp
    sub edi, dword ptr [edx]
    mov ecx, dword ptr [edx]
G3_283:
    mov byte ptr [edi], al
    inc edi
    dec ecx
    jne G3_283
    sub edi, ebp
    sub edi, ebp
    inc esi
    add edx, 0x4
    cmp byte ptr [esi], ah
    je G3_371
G3_299:
    xor ebx, ebx
    mov bh, byte ptr [esi]
    mov bl, byte ptr [edi]
    add ebx, dword ptr [SpriteRasterRemapTable]
    mov al, byte ptr [ebx]
    mov ecx, dword ptr [edx]
G3_2a9:
    mov byte ptr [edi], al
    inc edi
    dec ecx
    jne G3_2a9
    add edi, ebp
    sub edi, dword ptr [edx]
    mov ecx, dword ptr [edx]
G3_2b5:
    mov byte ptr [edi], al
    inc edi
    dec ecx
    jne G3_2b5
    add edi, ebp
    sub edi, dword ptr [edx]
    mov ecx, dword ptr [edx]
G3_2c1:
    mov byte ptr [edi], al
    inc edi
    dec ecx
    jne G3_2c1
    sub edi, ebp
    sub edi, ebp
    inc esi
    add edx, 0x4
    cmp byte ptr [esi], ah
    je G3_37f
G3_2d7:
    xor ebx, ebx
    mov bh, byte ptr [esi]
    mov bl, byte ptr [edi]
    add ebx, dword ptr [SpriteRasterRemapTable]
    mov al, byte ptr [ebx]
    mov ecx, dword ptr [edx]
G3_2e7:
    mov byte ptr [edi], al
    inc edi
    dec ecx
    jne G3_2e7
    add edi, ebp
    sub edi, dword ptr [edx]
    mov ecx, dword ptr [edx]
G3_2f3:
    mov byte ptr [edi], al
    inc edi
    dec ecx
    jne G3_2f3
    add edi, ebp
    sub edi, dword ptr [edx]
    mov ecx, dword ptr [edx]
G3_2ff:
    mov byte ptr [edi], al
    inc edi
    dec ecx
    jne G3_2ff
    sub edi, ebp
    sub edi, ebp
    inc esi
    add edx, 0x4
    cmp byte ptr [esi], ah
    je G3_389
G3_311:
    xor ebx, ebx
    mov bh, byte ptr [esi]
    mov bl, byte ptr [edi]
    add ebx, dword ptr [SpriteRasterRemapTable]
    mov al, byte ptr [ebx]
    mov ecx, dword ptr [edx]
G3_321:
    mov byte ptr [edi], al
    inc edi
    dec ecx
    jne G3_321
    add edi, ebp
    sub edi, dword ptr [edx]
    mov ecx, dword ptr [edx]
G3_32d:
    mov byte ptr [edi], al
    inc edi
    dec ecx
    jne G3_32d
    add edi, ebp
    sub edi, dword ptr [edx]
    mov ecx, dword ptr [edx]
G3_339:
    mov byte ptr [edi], al
    inc edi
    dec ecx
    jne G3_339
    sub edi, ebp
    sub edi, ebp
    inc esi
    add edx, 0x4
    dec dword ptr [SpriteRasterRemainingColumns]
    jne G3_253
    lea edi, [edi+2*ebp]
    jmp G3_5b7
G3_35b:
    cmp byte ptr [esi], ah
    jne G3_25b
G3_363:
    inc esi
    add edi, dword ptr [edx]
    add edx, 0x4
G3_369:
    cmp byte ptr [esi], ah
    jne G3_299
G3_371:
    inc esi
    add edi, dword ptr [edx]
    add edx, 0x4
G3_377:
    cmp byte ptr [esi], ah
    jne G3_2d7
G3_37f:
    inc esi
    add edi, dword ptr [edx]
    add edx, 0x4
G3_385:
    cmp byte ptr [esi], ah
    jne G3_311
G3_389:
    inc esi
    add edi, dword ptr [edx]
    add edx, 0x4
    dec dword ptr [SpriteRasterRemainingColumns]
    jne G3_35b
    lea edi, [edi+2*ebp]
    jmp G3_5b7
G3_39f:
    mov ebx, dword ptr [SpriteRasterSourceColumns]
    and ebx, 0x3
    je G3_3c2
    dec ebx
    je G3_3b3
    dec ebx
    je G3_3b8
    dec ebx
    je G3_3bd
G3_3b3:
    jmp G3_4bc
G3_3b8:
    jmp G3_4ae
G3_3bd:
    jmp G3_4a0
G3_3c2:
    cmp byte ptr [esi], ah
    je G3_49a
G3_3ca:
    xor ebx, ebx
    mov bh, byte ptr [esi]
    mov bl, byte ptr [edi]
    add ebx, dword ptr [SpriteRasterRemapTable]
    mov al, byte ptr [ebx]
    mov ecx, dword ptr [edx]
G3_3da:
    mov byte ptr [edi], al
    inc edi
    dec ecx
    jne G3_3da
    add edi, ebp
    sub edi, dword ptr [edx]
    mov ecx, dword ptr [edx]
G3_3e6:
    mov byte ptr [edi], al
    inc edi
    dec ecx
    jne G3_3e6
    sub edi, ebp
    inc esi
    add edx, 0x4
    cmp byte ptr [esi], ah
    je G3_4a8
G3_3fa:
    xor ebx, ebx
    mov bh, byte ptr [esi]
    mov bl, byte ptr [edi]
    add ebx, dword ptr [SpriteRasterRemapTable]
    mov al, byte ptr [ebx]
    mov ecx, dword ptr [edx]
G3_40a:
    mov byte ptr [edi], al
    inc edi
    dec ecx
    jne G3_40a
    add edi, ebp
    sub edi, dword ptr [edx]
    mov ecx, dword ptr [edx]
G3_416:
    mov byte ptr [edi], al
    inc edi
    dec ecx
    jne G3_416
    sub edi, ebp
    inc esi
    add edx, 0x4
    cmp byte ptr [esi], ah
    je G3_4b6
G3_42a:
    xor ebx, ebx
    mov bh, byte ptr [esi]
    mov bl, byte ptr [edi]
    add ebx, dword ptr [SpriteRasterRemapTable]
    mov al, byte ptr [ebx]
    mov ecx, dword ptr [edx]
G3_43a:
    mov byte ptr [edi], al
    inc edi
    dec ecx
    jne G3_43a
    add edi, ebp
    sub edi, dword ptr [edx]
    mov ecx, dword ptr [edx]
G3_446:
    mov byte ptr [edi], al
    inc edi
    dec ecx
    jne G3_446
    sub edi, ebp
    inc esi
    add edx, 0x4
    cmp byte ptr [esi], ah
    je G3_4c0
G3_456:
    xor ebx, ebx
    mov bh, byte ptr [esi]
    mov bl, byte ptr [edi]
    add ebx, dword ptr [SpriteRasterRemapTable]
    mov al, byte ptr [ebx]
    mov ecx, dword ptr [edx]
G3_466:
    mov byte ptr [edi], al
    inc edi
    dec ecx
    jne G3_466
    add edi, ebp
    sub edi, dword ptr [edx]
    mov ecx, dword ptr [edx]
G3_472:
    mov byte ptr [edi], al
    inc edi
    dec ecx
    jne G3_472
    sub edi, ebp
    inc esi
    add edx, 0x4
    dec dword ptr [SpriteRasterRemainingColumns]
    jne G3_3c2
    lea edi, [edi+ebp]
    jmp G3_5b7
G3_492:
    cmp byte ptr [esi], ah
    jne G3_3ca
G3_49a:
    inc esi
    add edi, dword ptr [edx]
    add edx, 0x4
G3_4a0:
    cmp byte ptr [esi], ah
    jne G3_3fa
G3_4a8:
    inc esi
    add edi, dword ptr [edx]
    add edx, 0x4
G3_4ae:
    cmp byte ptr [esi], ah
    jne G3_42a
G3_4b6:
    inc esi
    add edi, dword ptr [edx]
    add edx, 0x4
G3_4bc:
    cmp byte ptr [esi], ah
    jne G3_456
G3_4c0:
    inc esi
    add edi, dword ptr [edx]
    add edx, 0x4
    dec dword ptr [SpriteRasterRemainingColumns]
    jne G3_492
    lea edi, [edi+ebp]
    jmp G3_5b7
G3_4d6:
    mov ebx, dword ptr [SpriteRasterSourceColumns]
    and ebx, 0x3
    je G3_4f9
    dec ebx
    je G3_4ea
    dec ebx
    je G3_4ef
    dec ebx
    je G3_4f4
G3_4ea:
    jmp G3_5a5
G3_4ef:
    jmp G3_59b
G3_4f4:
    jmp G3_591
G3_4f9:
    cmp byte ptr [esi], ah
    je G3_58b
G3_501:
    xor ebx, ebx
    mov bh, byte ptr [esi]
    mov bl, byte ptr [edi]
    add ebx, dword ptr [SpriteRasterRemapTable]
    mov al, byte ptr [ebx]
    mov ecx, dword ptr [edx]
G3_511:
    mov byte ptr [edi], al
    inc edi
    dec ecx
    jne G3_511
    inc esi
    add edx, 0x4
    cmp byte ptr [esi], ah
    je G3_595
G3_51f:
    xor ebx, ebx
    mov bh, byte ptr [esi]
    mov bl, byte ptr [edi]
    add ebx, dword ptr [SpriteRasterRemapTable]
    mov al, byte ptr [ebx]
    mov ecx, dword ptr [edx]
G3_52f:
    mov byte ptr [edi], al
    inc edi
    dec ecx
    jne G3_52f
    inc esi
    add edx, 0x4
    cmp byte ptr [esi], ah
    je G3_59f
G3_53d:
    xor ebx, ebx
    mov bh, byte ptr [esi]
    mov bl, byte ptr [edi]
    add ebx, dword ptr [SpriteRasterRemapTable]
    mov al, byte ptr [ebx]
    mov ecx, dword ptr [edx]
G3_54d:
    mov byte ptr [edi], al
    inc edi
    dec ecx
    jne G3_54d
    inc esi
    add edx, 0x4
    cmp byte ptr [esi], ah
    je G3_5a9
G3_55b:
    xor ebx, ebx
    mov bh, byte ptr [esi]
    mov bl, byte ptr [edi]
    add ebx, dword ptr [SpriteRasterRemapTable]
    mov al, byte ptr [ebx]
    mov ecx, dword ptr [edx]
G3_56b:
    mov byte ptr [edi], al
    inc edi
    dec ecx
    jne G3_56b
    inc esi
    add edx, 0x4
    dec dword ptr [SpriteRasterRemainingColumns]
    jne G3_4f9
    jmp G3_5b7
G3_583:
    cmp byte ptr [esi], ah
    jne G3_501
G3_58b:
    inc esi
    add edi, dword ptr [edx]
    add edx, 0x4
G3_591:
    cmp byte ptr [esi], ah
    jne G3_51f
G3_595:
    inc esi
    add edi, dword ptr [edx]
    add edx, 0x4
G3_59b:
    cmp byte ptr [esi], ah
    jne G3_53d
G3_59f:
    inc esi
    add edi, dword ptr [edx]
    add edx, 0x4
G3_5a5:
    cmp byte ptr [esi], ah
    jne G3_55b
G3_5a9:
    inc esi
    add edi, dword ptr [edx]
    add edx, 0x4
    dec dword ptr [SpriteRasterRemainingColumns]
    jne G3_583
G3_5b7:
    add esi, dword ptr [SpriteRasterSrcRowTail]
    add edi, dword ptr [SpriteRasterDestinationRowSkip]
    dec dword ptr [SpriteRasterSourceHeight]
    jne G3_40
    pop ebp
    popf
    pop esi
    pop edi
}
