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
    jl K_ca22
    mov ebx, dword ptr [TextureRasterClipRight]
K_ca22:
    mov edi, dword ptr [TextureRasterSpanRight]
    cmp edi, dword ptr [TextureRasterClipLeft]
    jge K_ca6e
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
K_ca6e:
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
    push ebp
    mov ebp, ecx
    xor bp, bp
    shl ecx, 0x10
    sub ecx, 0x10000
K_cad3:
    mov ah, byte ptr [ebx]
    push edx
    push ecx
    mov ecx, dword ptr [TextureRasterScratch554]
    mov cx, bx
    xor edx, edx
    mov dl, byte ptr [ecx]
    add edx, dword ptr [TextureRasterScratch550]
    mov dl, byte ptr [edx]
    cmp dl, 0x0
    je K_cafa
    cmp dl, 0x1
    je K_caf8
    mov ah, dl
K_caf8:
    mov byte ptr [edi], ah
K_cafa:
    pop ecx
    pop edx
    add edx, esi
    adc bl, dl
    add eax, ebp
    adc bh, dh
    inc edi
    sub ecx, 0x10000
    jns K_cad3
    pop ebp
span_done:
}
