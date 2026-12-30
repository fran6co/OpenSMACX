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
    jl K_e938
    mov ebx, dword ptr [TextureRasterClipRight]
K_e938:
    mov edi, dword ptr [TextureRasterSpanRight]
    cmp edi, dword ptr [TextureRasterClipLeft]
    jge K_e984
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
    mov edi, dword ptr [TextureRasterClipLeft]
    mov dword ptr [TextureRasterSpanRight], edi
K_e984:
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
K_ea2e:
    mov dword ptr [TextureRasterScratch4A4], edx
    mov dl, al
    and edx, 0xff
    add edx, dword ptr [TextureRasterScratch550]
    mov dl, byte ptr [edx]
    cmp dl, 0x0
    je K_ea67
    dec dl
    and edx, 0xff
    shl edx, 0x8
    add edx, dword ptr [TextureRasterPalette]
    mov al, byte ptr [edi]
    and eax, 0xff
    add edx, eax
    mov dl, byte ptr [edx]
    mov byte ptr [edi], dl
K_ea67:
    mov edx, dword ptr [TextureRasterScratch4A4]
    add edx, dword ptr [TextureRasterScratch528]
    sbb ebp, ebp
    add sp, dx
    adc esi, dword ptr [4*ebp + TextureRasterAlternateRows+4]
    inc edi
    mov al, byte ptr [ebx + esi]
    sub esp, 0x10000
    jns K_ea2e
    mov esp, dword ptr [TextureRasterSavedStack]
    pop ebp
span_done:
}
