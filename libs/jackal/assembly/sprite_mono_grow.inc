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
    push ebp
    mov ebx, dword ptr [SpriteRasterSourceColumns]
    and ebx, 0x3
    je C_3a
    mov ecx, dword ptr [SpriteRasterWholeGroups]
    inc ecx
    mov dword ptr [SpriteRasterWholeGroups], ecx
C_3a:
    mov ecx, dword ptr [SpriteRasterYStepsCursor]
    mov al, byte ptr [ecx]
    add ecx, 0x4
    mov dword ptr [SpriteRasterYStepsCursor], ecx
    mov ebp, dword ptr [SpriteRasterWholeGroups]
    mov edx, dword ptr [SpriteRasterColumnCursor]
    cmp al, 0x1
    je C_43f
    cmp al, 0x2
    je C_341
    cmp al, 0x3
    je C_1f7
    mov al, byte ptr [SpriteRasterColorIndex]
    mov ebx, dword ptr [SpriteRasterSourceColumns]
    and ebx, 0x3
    je C_a9
    dec ebx
    je C_88
    dec ebx
    je C_93
    dec ebx
    je C_9e
C_88:
    mov ebx, dword ptr [SpriteRasterDestinationRowPitch]
    jmp C_1df
C_93:
    mov ebx, dword ptr [SpriteRasterDestinationRowPitch]
    jmp C_1d1
C_9e:
    mov ebx, dword ptr [SpriteRasterDestinationRowPitch]
    jmp C_1c3
C_a9:
    mov ebx, dword ptr [SpriteRasterDestinationRowPitch]
C_af:
    cmp byte ptr [esi], ah
    je C_1bd
C_b7:
    mov ecx, dword ptr [edx]
C_b9:
    mov byte ptr [edi], al
    inc edi
    dec ecx
    jne C_b9
    add edi, ebx
    sub edi, dword ptr [edx]
    mov ecx, dword ptr [edx]
C_c5:
    mov byte ptr [edi], al
    inc edi
    dec ecx
    jne C_c5
    add edi, ebx
    sub edi, dword ptr [edx]
    mov ecx, dword ptr [edx]
C_d1:
    mov byte ptr [edi], al
    inc edi
    dec ecx
    jne C_d1
    add edi, ebx
    sub edi, dword ptr [edx]
    mov ecx, dword ptr [edx]
C_dd:
    mov byte ptr [edi], al
    inc edi
    dec ecx
    jne C_dd
    sub edi, ebx
    sub edi, ebx
    sub edi, ebx
    inc esi
    add edx, 0x4
    cmp byte ptr [esi], ah
    je C_1cb
C_f5:
    mov ecx, dword ptr [edx]
C_f7:
    mov byte ptr [edi], al
    inc edi
    dec ecx
    jne C_f7
    add edi, ebx
    sub edi, dword ptr [edx]
    mov ecx, dword ptr [edx]
C_103:
    mov byte ptr [edi], al
    inc edi
    dec ecx
    jne C_103
    add edi, ebx
    sub edi, dword ptr [edx]
    mov ecx, dword ptr [edx]
C_10f:
    mov byte ptr [edi], al
    inc edi
    dec ecx
    jne C_10f
    add edi, ebx
    sub edi, dword ptr [edx]
    mov ecx, dword ptr [edx]
C_11b:
    mov byte ptr [edi], al
    inc edi
    dec ecx
    jne C_11b
    sub edi, ebx
    sub edi, ebx
    sub edi, ebx
    inc esi
    add edx, 0x4
    cmp byte ptr [esi], ah
    je C_1d9
C_133:
    mov ecx, dword ptr [edx]
C_135:
    mov byte ptr [edi], al
    inc edi
    dec ecx
    jne C_135
    add edi, ebx
    sub edi, dword ptr [edx]
    mov ecx, dword ptr [edx]
C_141:
    mov byte ptr [edi], al
    inc edi
    dec ecx
    jne C_141
    add edi, ebx
    sub edi, dword ptr [edx]
    mov ecx, dword ptr [edx]
C_14d:
    mov byte ptr [edi], al
    inc edi
    dec ecx
    jne C_14d
    add edi, ebx
    sub edi, dword ptr [edx]
    mov ecx, dword ptr [edx]
C_159:
    mov byte ptr [edi], al
    inc edi
    dec ecx
    jne C_159
    sub edi, ebx
    sub edi, ebx
    sub edi, ebx
    inc esi
    add edx, 0x4
    cmp byte ptr [esi], ah
    je C_1e3
C_16d:
    mov ecx, dword ptr [edx]
C_16f:
    mov byte ptr [edi], al
    inc edi
    dec ecx
    jne C_16f
    add edi, ebx
    sub edi, dword ptr [edx]
    mov ecx, dword ptr [edx]
C_17b:
    mov byte ptr [edi], al
    inc edi
    dec ecx
    jne C_17b
    add edi, ebx
    sub edi, dword ptr [edx]
    mov ecx, dword ptr [edx]
C_187:
    mov byte ptr [edi], al
    inc edi
    dec ecx
    jne C_187
    add edi, ebx
    sub edi, dword ptr [edx]
    mov ecx, dword ptr [edx]
C_193:
    mov byte ptr [edi], al
    inc edi
    dec ecx
    jne C_193
    sub edi, ebx
    sub edi, ebx
    sub edi, ebx
    inc esi
    add edx, 0x4
    dec ebp
    jne C_af
    lea edi, [edi+2*ebx]
    lea edi, [edi+ebx]
    jmp C_4e6
C_1b5:
    cmp byte ptr [esi], ah
    jne C_b7
C_1bd:
    inc esi
    add edi, dword ptr [edx]
    add edx, 0x4
C_1c3:
    cmp byte ptr [esi], ah
    jne C_f5
C_1cb:
    inc esi
    add edi, dword ptr [edx]
    add edx, 0x4
C_1d1:
    cmp byte ptr [esi], ah
    jne C_133
C_1d9:
    inc esi
    add edi, dword ptr [edx]
    add edx, 0x4
C_1df:
    cmp byte ptr [esi], ah
    jne C_16d
C_1e3:
    inc esi
    add edi, dword ptr [edx]
    add edx, 0x4
    dec ebp
    jne C_1b5
    lea edi, [edi+2*ebx]
    lea edi, [edi+ebx]
    jmp C_4e6
C_1f7:
    mov al, byte ptr [SpriteRasterColorIndex]
    mov ebx, dword ptr [SpriteRasterSourceColumns]
    and ebx, 0x3
    je C_231
    dec ebx
    je C_210
    dec ebx
    je C_21b
    dec ebx
    je C_226
C_210:
    mov ebx, dword ptr [SpriteRasterDestinationRowPitch]
    jmp C_32c
C_21b:
    mov ebx, dword ptr [SpriteRasterDestinationRowPitch]
    jmp C_31e
C_226:
    mov ebx, dword ptr [SpriteRasterDestinationRowPitch]
    jmp C_310
C_231:
    mov ebx, dword ptr [SpriteRasterDestinationRowPitch]
C_237:
    cmp byte ptr [esi], ah
    je C_30a
C_23f:
    mov ecx, dword ptr [edx]
C_241:
    mov byte ptr [edi], al
    inc edi
    dec ecx
    jne C_241
    add edi, ebx
    sub edi, dword ptr [edx]
    mov ecx, dword ptr [edx]
C_24d:
    mov byte ptr [edi], al
    inc edi
    dec ecx
    jne C_24d
    add edi, ebx
    sub edi, dword ptr [edx]
    mov ecx, dword ptr [edx]
C_259:
    mov byte ptr [edi], al
    inc edi
    dec ecx
    jne C_259
    sub edi, ebx
    sub edi, ebx
    inc esi
    add edx, 0x4
    cmp byte ptr [esi], ah
    je C_318
C_26f:
    mov ecx, dword ptr [edx]
C_271:
    mov byte ptr [edi], al
    inc edi
    dec ecx
    jne C_271
    add edi, ebx
    sub edi, dword ptr [edx]
    mov ecx, dword ptr [edx]
C_27d:
    mov byte ptr [edi], al
    inc edi
    dec ecx
    jne C_27d
    add edi, ebx
    sub edi, dword ptr [edx]
    mov ecx, dword ptr [edx]
C_289:
    mov byte ptr [edi], al
    inc edi
    dec ecx
    jne C_289
    sub edi, ebx
    sub edi, ebx
    inc esi
    add edx, 0x4
    cmp byte ptr [esi], ah
    je C_326
C_29f:
    mov ecx, dword ptr [edx]
C_2a1:
    mov byte ptr [edi], al
    inc edi
    dec ecx
    jne C_2a1
    add edi, ebx
    sub edi, dword ptr [edx]
    mov ecx, dword ptr [edx]
C_2ad:
    mov byte ptr [edi], al
    inc edi
    dec ecx
    jne C_2ad
    add edi, ebx
    sub edi, dword ptr [edx]
    mov ecx, dword ptr [edx]
C_2b9:
    mov byte ptr [edi], al
    inc edi
    dec ecx
    jne C_2b9
    sub edi, ebx
    sub edi, ebx
    inc esi
    add edx, 0x4
    cmp byte ptr [esi], ah
    je C_330
C_2cb:
    mov ecx, dword ptr [edx]
C_2cd:
    mov byte ptr [edi], al
    inc edi
    dec ecx
    jne C_2cd
    add edi, ebx
    sub edi, dword ptr [edx]
    mov ecx, dword ptr [edx]
C_2d9:
    mov byte ptr [edi], al
    inc edi
    dec ecx
    jne C_2d9
    add edi, ebx
    sub edi, dword ptr [edx]
    mov ecx, dword ptr [edx]
C_2e5:
    mov byte ptr [edi], al
    inc edi
    dec ecx
    jne C_2e5
    sub edi, ebx
    sub edi, ebx
    inc esi
    add edx, 0x4
    dec ebp
    jne C_237
    lea edi, [edi+2*ebx]
    jmp C_4e6
C_302:
    cmp byte ptr [esi], ah
    jne C_23f
C_30a:
    inc esi
    add edi, dword ptr [edx]
    add edx, 0x4
C_310:
    cmp byte ptr [esi], ah
    jne C_26f
C_318:
    inc esi
    add edi, dword ptr [edx]
    add edx, 0x4
C_31e:
    cmp byte ptr [esi], ah
    jne C_29f
C_326:
    inc esi
    add edi, dword ptr [edx]
    add edx, 0x4
C_32c:
    cmp byte ptr [esi], ah
    jne C_2cb
C_330:
    inc esi
    add edi, dword ptr [edx]
    add edx, 0x4
    dec ebp
    jne C_302
    lea edi, [edi+2*ebx]
    jmp C_4e6
C_341:
    mov al, byte ptr [SpriteRasterColorIndex]
    mov ebx, dword ptr [SpriteRasterSourceColumns]
    and ebx, 0x3
    je C_37b
    dec ebx
    je C_35a
    dec ebx
    je C_365
    dec ebx
    je C_370
C_35a:
    mov ebx, dword ptr [SpriteRasterDestinationRowPitch]
    jmp C_42a
C_365:
    mov ebx, dword ptr [SpriteRasterDestinationRowPitch]
    jmp C_420
C_370:
    mov ebx, dword ptr [SpriteRasterDestinationRowPitch]
    jmp C_416
C_37b:
    mov ebx, dword ptr [SpriteRasterDestinationRowPitch]
C_381:
    cmp byte ptr [esi], ah
    je C_410
C_389:
    mov ecx, dword ptr [edx]
C_38b:
    mov byte ptr [edi], al
    inc edi
    dec ecx
    jne C_38b
    add edi, ebx
    sub edi, dword ptr [edx]
    mov ecx, dword ptr [edx]
C_397:
    mov byte ptr [edi], al
    inc edi
    dec ecx
    jne C_397
    sub edi, ebx
    inc esi
    add edx, 0x4
    cmp byte ptr [esi], ah
    je C_41a
C_3a7:
    mov ecx, dword ptr [edx]
C_3a9:
    mov byte ptr [edi], al
    inc edi
    dec ecx
    jne C_3a9
    add edi, ebx
    sub edi, dword ptr [edx]
    mov ecx, dword ptr [edx]
C_3b5:
    mov byte ptr [edi], al
    inc edi
    dec ecx
    jne C_3b5
    sub edi, ebx
    inc esi
    add edx, 0x4
    cmp byte ptr [esi], ah
    je C_424
C_3c5:
    mov ecx, dword ptr [edx]
C_3c7:
    mov byte ptr [edi], al
    inc edi
    dec ecx
    jne C_3c7
    add edi, ebx
    sub edi, dword ptr [edx]
    mov ecx, dword ptr [edx]
C_3d3:
    mov byte ptr [edi], al
    inc edi
    dec ecx
    jne C_3d3
    sub edi, ebx
    inc esi
    add edx, 0x4
    cmp byte ptr [esi], ah
    je C_42e
C_3e3:
    mov ecx, dword ptr [edx]
C_3e5:
    mov byte ptr [edi], al
    inc edi
    dec ecx
    jne C_3e5
    add edi, ebx
    sub edi, dword ptr [edx]
    mov ecx, dword ptr [edx]
C_3f1:
    mov byte ptr [edi], al
    inc edi
    dec ecx
    jne C_3f1
    sub edi, ebx
    inc esi
    add edx, 0x4
    dec ebp
    jne C_381
    lea edi, [edi+ebx]
    jmp C_4e6
C_408:
    cmp byte ptr [esi], ah
    jne C_389
C_410:
    inc esi
    add edi, dword ptr [edx]
    add edx, 0x4
C_416:
    cmp byte ptr [esi], ah
    jne C_3a7
C_41a:
    inc esi
    add edi, dword ptr [edx]
    add edx, 0x4
C_420:
    cmp byte ptr [esi], ah
    jne C_3c5
C_424:
    inc esi
    add edi, dword ptr [edx]
    add edx, 0x4
C_42a:
    cmp byte ptr [esi], ah
    jne C_3e3
C_42e:
    inc esi
    add edi, dword ptr [edx]
    add edx, 0x4
    dec ebp
    jne C_408
    lea edi, [edi+ebx]
    jmp C_4e6
C_43f:
    mov al, byte ptr [SpriteRasterColorIndex]
    mov ebx, dword ptr [SpriteRasterSourceColumns]
    and ebx, 0x3
    je C_470
    dec ebx
    je C_458
    dec ebx
    je C_460
    dec ebx
    je C_468
C_458:
    mov ebx, dword ptr [SpriteRasterDestinationRowPitch]
    jmp C_4d9
C_460:
    mov ebx, dword ptr [SpriteRasterDestinationRowPitch]
    jmp C_4cf
C_468:
    mov ebx, dword ptr [SpriteRasterDestinationRowPitch]
    jmp C_4c5
C_470:
    mov ebx, dword ptr [SpriteRasterDestinationRowPitch]
C_476:
    cmp byte ptr [esi], ah
    je C_4bf
C_47a:
    mov ecx, dword ptr [edx]
C_47c:
    mov byte ptr [edi], al
    inc edi
    dec ecx
    jne C_47c
    inc esi
    add edx, 0x4
    cmp byte ptr [esi], ah
    je C_4c9
C_48a:
    mov ecx, dword ptr [edx]
C_48c:
    mov byte ptr [edi], al
    inc edi
    dec ecx
    jne C_48c
    inc esi
    add edx, 0x4
    cmp byte ptr [esi], ah
    je C_4d3
C_49a:
    mov ecx, dword ptr [edx]
C_49c:
    mov byte ptr [edi], al
    inc edi
    dec ecx
    jne C_49c
    inc esi
    add edx, 0x4
    cmp byte ptr [esi], ah
    je C_4dd
C_4aa:
    mov ecx, dword ptr [edx]
C_4ac:
    mov byte ptr [edi], al
    inc edi
    dec ecx
    jne C_4ac
    inc esi
    add edx, 0x4
    dec ebp
    jne C_476
    jmp C_4e6
C_4bb:
    cmp byte ptr [esi], ah
    jne C_47a
C_4bf:
    inc esi
    add edi, dword ptr [edx]
    add edx, 0x4
C_4c5:
    cmp byte ptr [esi], ah
    jne C_48a
C_4c9:
    inc esi
    add edi, dword ptr [edx]
    add edx, 0x4
C_4cf:
    cmp byte ptr [esi], ah
    jne C_49a
C_4d3:
    inc esi
    add edi, dword ptr [edx]
    add edx, 0x4
C_4d9:
    cmp byte ptr [esi], ah
    jne C_4aa
C_4dd:
    inc esi
    add edi, dword ptr [edx]
    add edx, 0x4
    dec ebp
    jne C_4bb
C_4e6:
    add esi, dword ptr [SpriteRasterSrcRowTail]
    add edi, dword ptr [SpriteRasterDestinationRowSkip]
    mov ecx, dword ptr [SpriteRasterSourceHeight]
    dec ecx
    mov dword ptr [SpriteRasterSourceHeight], ecx
    jne C_3a
    pop ebp
    popf
    pop esi
    pop edi
}
