__asm {
    mov ebx, dword ptr [TextureRasterSpanLeft]
    cmp ebx, dword ptr [TextureRasterClipLeft]
    jle span_done
    mov ecx, dword ptr [TextureRasterSpanRight]
    cmp ecx, dword ptr [TextureRasterClipRight]
    jge span_done
    sub ebx, ecx
    jle span_done
    shl ebx, 0x10
    mov ebx, dword ptr [TextureRasterSpanLeft]
    cmp ebx, dword ptr [TextureRasterClipRight]
    jl S_43
    mov ebx, dword ptr [TextureRasterClipRight]
S_43:
    mov edi, dword ptr [TextureRasterSpanRight]
    cmp edi, dword ptr [TextureRasterClipLeft]
    jge S_8f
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
S_8f:
    sub ebx, edi
    mov ecx, ebx
    mov ebx, dword ptr [TextureRasterScratch544]
    mov bh, byte ptr [TextureRasterVAccumulator+2]
    add bl, byte ptr [TextureRasterUAccumulator+2]
    mov edi, dword ptr [TextureRasterRowOffset]
    add edi, dword ptr [TextureRasterSpanRight]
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
    mov ah, byte ptr [TextureRasterLightThreshold]
    push ebp
    mov ebp, ecx
    xor bp, bp
    and ecx, 0xffff
S_f7:
    mov al, byte ptr [ebx]
    add edx, esi
    mov byte ptr [edi], al
    lea ecx, [ecx]
    adc bl, dl
    add eax, ebp
    adc bh, dh
    inc edi
    dec ecx
    jns S_f7
    pop ebp
span_done:
}
