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
    jl K_2694
    mov ebx, dword ptr [TextureRasterClipRight]
K_2694:
    mov edi, dword ptr [TextureRasterSpanRight]
    cmp edi, dword ptr [TextureRasterClipLeft]
    jge K_26f9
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
K_26f9:
    sub ebx, edi
    mov ecx, ebx
    mov ebx, dword ptr [TextureRasterScratch544]
    mov bh, byte ptr [TextureRasterVAccumulator+2]
    add bl, byte ptr [TextureRasterUAccumulator+2]
    mov edi, dword ptr [TextureRasterRowOffset]
    add edi, dword ptr [TextureRasterSpanRight]
    mov eax, dword ptr [TextureRasterScratch498]
    sar eax, 0x8
    mov dword ptr [TextureRasterScratch498], eax
    mov edx, dword ptr [TextureRasterUAccumulator]
    shl edx, 0x10
    mov dh, byte ptr [TextureRasterScratch4C8+2]
    mov dl, byte ptr [TextureRasterScratch4E4+2]
    mov esi, dword ptr [TextureRasterScratch4E4]
    shl esi, 0x10
    mov eax, ecx
    mov ecx, dword ptr [TextureRasterScratch4C8]
    shl ecx, 0x10
    mov cx, ax
    mov eax, dword ptr [TextureRasterVAccumulator]
    shl eax, 0x10
    push ebp
    mov ebp, ecx
    xor bp, bp
    shl ecx, 0x10
    sub ecx, 0x10000
    mov cx, word ptr [TextureRasterScratch498]
K_2772:
    mov ah, byte ptr [ebx]
    push edx
    push ecx
    mov ecx, dword ptr [TextureRasterScratch554]
    mov cx, bx
    xor edx, edx
    mov dl, byte ptr [ecx]
    pop ecx
    add edx, dword ptr [TextureRasterScratch550]
    mov dl, byte ptr [edx]
    cmp dl, 0x0
    je K_279e
    cmp dl, 0x1
    je K_279a
    mov ah, dl
    sub ah, ch
K_279a:
    add ah, ch
    mov byte ptr [edi], ah
K_279e:
    pop edx
    add cx, word ptr [TextureRasterLightPackA]
    add edx, esi
    adc bl, dl
    add eax, ebp
    adc bh, dh
    inc edi
    sub ecx, 0x10000
    jns K_2772
    pop ebp
span_done:
}
