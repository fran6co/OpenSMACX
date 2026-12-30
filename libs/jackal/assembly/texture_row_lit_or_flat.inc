__asm {
    mov ebx, dword ptr [TextureRasterSpanLeft]
    mov ecx, dword ptr [TextureRasterSpanRight]
    cmp ebx, dword ptr [TextureRasterClipLeft]
    jle span_done
    cmp ecx, dword ptr [TextureRasterClipRight]
    jge span_done
    sub ebx, ecx
    jle span_done
    shl ebx, 0x10
    mov ebx, dword ptr [TextureRasterSpanLeft]
    cmp ebx, dword ptr [TextureRasterClipRight]
    jl K_37eb
    mov ebx, dword ptr [TextureRasterClipRight]
K_37eb:
    mov edi, dword ptr [TextureRasterSpanRight]
    cmp edi, dword ptr [TextureRasterClipLeft]
    jge K_3850
    sub edi, dword ptr [TextureRasterClipLeft]
    neg edi
    mov eax, dword ptr [TextureRasterScratch4E4]
    shl edi, 0x10
    imul edi
    shrd eax, edx, 0x10
    add eax, dword ptr [TextureRasterUAccumulator]
    mov dword ptr [TextureRasterUAccumulator], eax
    mov eax, dword ptr [TextureRasterScratch4C8]
    imul edi
    shrd eax, edx, 0x10
    add dword ptr [TextureRasterVAccumulator], eax
    xor eax, eax
    mov ax, word ptr [TextureRasterLightPackA]
    imul edi
    shrd eax, edx, 0x8
    add eax, dword ptr [TextureRasterScratch498]
    mov dword ptr [TextureRasterScratch498], eax
    mov edi, dword ptr [TextureRasterClipLeft]
    mov dword ptr [TextureRasterSpanRight], edi
K_3850:
    sub ebx, edi
    mov ecx, ebx
    mov edi, dword ptr [TextureRasterSpanRight]
    add edi, dword ptr [TextureRasterRowOffset]
    test dword ptr [TextureRasterDither], 0x1
    jne K_387d
    mov ah, byte ptr [TextureRasterScratch494]
K_3872:
    mov byte ptr [edi], ah
    inc edi
    dec ecx
    jne K_3872
    jmp span_done
K_387d:
    mov esi, dword ptr [TextureRasterScratch544]
    xor edx, edx
    mov dx, word ptr [TextureRasterVAccumulator+2]
    mov eax, dword ptr [TextureRasterTextureWidth]
    imul edx
    add esi, eax
    xor edx, edx
    add dx, word ptr [TextureRasterUAccumulator+2]
    add esi, edx
    mov dword ptr [TextureRasterScratch504], esi
    xor esi, esi
    mov eax, dword ptr [TextureRasterScratch498]
    sar eax, 0x8
    mov dword ptr [TextureRasterScratch498], eax
    mov eax, dword ptr [TextureRasterScratch4C8]
    sar eax, 0x10
    mov edx, dword ptr [TextureRasterTextureWidth]
    imul edx
    mov edx, dword ptr [TextureRasterScratch4E4]
    sar edx, 0x10
    add eax, edx
    mov dword ptr [TextureRasterAlternateRows+4], eax
    mov edx, dword ptr [TextureRasterTextureWidth]
    add eax, edx
    mov dword ptr [TextureRasterAlternateRows], eax
    xor edx, edx
    mov dx, word ptr [TextureRasterScratch4C8]
    shl edx, 0x10
    mov dword ptr [TextureRasterScratch528], edx
    xor edx, edx
    mov dx, word ptr [TextureRasterVAccumulator]
    shl edx, 0x10
    mov dx, word ptr [TextureRasterScratch4E4]
    dec ecx
    shl ecx, 0x10
    mov cx, word ptr [TextureRasterUAccumulator]
    mov ebx, dword ptr [TextureRasterScratch504]
    push ebp
    mov dword ptr [TextureRasterSavedStack], esp
    mov esp, ecx
    mov al, byte ptr [ebx + esi]
    mov cx, word ptr [TextureRasterScratch498]
K_392b:
    add al, ch
    add edx, dword ptr [TextureRasterScratch528]
    sbb ebp, ebp
    mov byte ptr [edi], al
    add cx, word ptr [TextureRasterLightPackA]
    mov al, byte ptr [ebx + esi]
    add sp, dx
    adc esi, dword ptr [4*ebp + TextureRasterAlternateRows+4]
    inc edi
    sub esp, 0x10000
    jns K_392b
    mov esp, dword ptr [TextureRasterSavedStack]
    pop ebp
span_done:
}
