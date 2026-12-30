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
    jl K_31db
    mov ebx, dword ptr [TextureRasterClipRight]
K_31db:
    mov edi, dword ptr [TextureRasterSpanRight]
    cmp edi, dword ptr [TextureRasterClipLeft]
    jge K_3240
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
K_3240:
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
    mov ah, byte ptr [TextureRasterLightThreshold]
    push ebp
    mov dword ptr [TextureRasterSavedStack], esp
    mov esp, ecx
    mov al, byte ptr [ebx + esi]
    test dword ptr [TextureRasterDither], 0x1
    je K_333f
    mov cx, word ptr [TextureRasterScratch498]
K_3310:
    add edx, dword ptr [TextureRasterScratch528]
    sbb ebp, ebp
    cmp al, ah
    je K_3320
    add al, ch
    mov byte ptr [edi], al
K_3320:
    add cx, word ptr [TextureRasterLightPackA]
    add sp, dx
    adc esi, dword ptr [4*ebp + TextureRasterAlternateRows+4]
    inc edi
    mov al, byte ptr [ebx + esi]
    sub esp, 0x10000
    jns K_3310
    jmp K_3369
K_333f:
    mov cl, byte ptr [TextureRasterScratch494]
K_3345:
    add edx, dword ptr [TextureRasterScratch528]
    sbb ebp, ebp
    cmp al, ah
    je K_3353
    mov byte ptr [edi], cl
K_3353:
    add sp, dx
    adc esi, dword ptr [4*ebp + TextureRasterAlternateRows+4]
    inc edi
    mov al, byte ptr [ebx + esi]
    sub esp, 0x10000
    jns K_3345
K_3369:
    mov esp, dword ptr [TextureRasterSavedStack]
    pop ebp
span_done:
}
