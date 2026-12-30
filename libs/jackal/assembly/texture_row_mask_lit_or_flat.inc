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
    jl K_43e8
    mov ebx, dword ptr [TextureRasterClipRight]
K_43e8:
    mov edi, dword ptr [TextureRasterSpanRight]
    cmp edi, dword ptr [TextureRasterClipLeft]
    jge K_444d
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
K_444d:
    sub ebx, edi
    mov ecx, ebx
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
    sub esi, dword ptr [TextureRasterScratch544]
    mov edi, dword ptr [TextureRasterScratch554]
    add edi, esi
    mov dword ptr [TextureRasterShadeCursor], edi
    xor esi, esi
    mov edi, dword ptr [TextureRasterSpanRight]
    add edi, dword ptr [TextureRasterRowOffset]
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
    test dword ptr [TextureRasterDither], 0x1
    je K_4588
    mov cx, word ptr [TextureRasterScratch498]
K_452b:
    mov dword ptr [TextureRasterScratch4A4], edx
    mov edx, dword ptr [TextureRasterShadeCursor]
    add edx, esi
    mov dl, byte ptr [edx]
    and edx, 0xff
    add edx, dword ptr [TextureRasterScratch550]
    mov dl, byte ptr [edx]
    cmp dl, 0x0
    je K_455b
    cmp dl, 0x1
    je K_4557
    mov al, dl
    sub al, ch
K_4557:
    add al, ch
    mov byte ptr [edi], al
K_455b:
    mov edx, dword ptr [TextureRasterScratch4A4]
    add cx, word ptr [TextureRasterLightPackA]
    add edx, dword ptr [TextureRasterScratch528]
    sbb ebp, ebp
    add sp, dx
    adc esi, dword ptr [4*ebp + TextureRasterAlternateRows+4]
    inc edi
    mov al, byte ptr [ebx + esi]
    sub esp, 0x10000
    jns K_452b
    jmp K_45d7
K_4588:
    mov cl, byte ptr [TextureRasterScratch494]
K_458e:
    mov dword ptr [TextureRasterScratch4A4], edx
    mov edx, dword ptr [TextureRasterShadeCursor]
    add edx, esi
    mov dl, byte ptr [edx]
    and edx, 0xff
    add edx, dword ptr [TextureRasterScratch550]
    mov dl, byte ptr [edx]
    cmp dl, 0x0
    je K_45b3
    mov byte ptr [edi], cl
K_45b3:
    mov edx, dword ptr [TextureRasterScratch4A4]
    add edx, dword ptr [TextureRasterScratch528]
    sbb ebp, ebp
    add sp, dx
    adc esi, dword ptr [4*ebp + TextureRasterAlternateRows+4]
    inc edi
    mov al, byte ptr [ebx + esi]
    sub esp, 0x10000
    jns K_458e
K_45d7:
    mov esp, dword ptr [TextureRasterSavedStack]
    pop ebp
span_done:
}
