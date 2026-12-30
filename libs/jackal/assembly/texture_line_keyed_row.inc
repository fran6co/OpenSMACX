__asm {
    push esi
    push edi
    mov ebx, dword ptr [rx]
    cmp ebx, dword ptr [TextureRasterClipLeft]
    jle K_1198
    mov ecx, dword ptr [x]
    cmp ecx, dword ptr [TextureRasterClipRight]
    jge K_1198
    sub ebx, ecx
    jle K_1198
    shl ebx, 0x10
    mov eax, dword ptr [ru]
    sub eax, dword ptr [u]
    mov edx, eax
    sar edx, 0x10
    shl eax, 0x10
    idiv ebx
    mov dword ptr [du], eax
    mov ecx, 0x1
    and eax, eax
    jns K_fa0
    neg ecx
    test eax, 0xffff
    je K_fa0
    add eax, 0x10000
K_fa0:
    mov dword ptr [u_dir], ecx
    mov ecx, eax
    sar ecx, 0x10
    mov dword ptr [du_whole], ecx
    sar eax, 1
    add eax, dword ptr [u]
    mov dword ptr [u], eax
    mov eax, dword ptr [rv]
    sub eax, dword ptr [v]
    mov edx, eax
    sar edx, 0x10
    shl eax, 0x10
    idiv ebx
    mov dword ptr [dv], eax
    mov ecx, dword ptr [TextureRowPitchScratch]
    and eax, eax
    jns K_fe7
    neg ecx
    test eax, 0xffff
    je K_fe7
    add eax, 0x10000
K_fe7:
    mov dword ptr [TextureRasterSignedPitch], ecx
    mov ecx, eax
    sar eax, 0x10
    imul dword ptr [TextureRowPitchScratch]
    mov dword ptr [dv_step], eax
    sar ecx, 1
    add ecx, dword ptr [v]
    mov dword ptr [v], ecx
    mov ebx, dword ptr [rx]
    cmp ebx, dword ptr [TextureRasterClipRight]
    jl K_101a
    mov ebx, dword ptr [TextureRasterClipRight]
K_101a:
    mov edi, dword ptr [x]
    cmp edi, dword ptr [TextureRasterClipLeft]
    jge K_105d
    sub edi, dword ptr [TextureRasterClipLeft]
    neg edi
    mov eax, dword ptr [du]
    shl edi, 0x10
    imul edi
    shrd eax, edx, 0x10
    add eax, dword ptr [u]
    mov dword ptr [u], eax
    mov eax, dword ptr [dv]
    imul edi
    shrd eax, edx, 0x10
    add eax, dword ptr [v]
    mov dword ptr [v], eax
    mov edi, dword ptr [TextureRasterClipLeft]
    mov dword ptr [x], edi
K_105d:
    sub ebx, edi
    mov ecx, ebx
    add dword ptr [v], 0x8000
    xor eax, eax
    mov ax, word ptr [v+2]
    mov dx, word ptr [TextureRowPitchScratch]
    imul dx
    add dword ptr [u], 0x8000
    xor esi, esi
    mov si, word ptr [u+2]
    add esi, eax
    add esi, dword ptr [TextureRasterScratch544]
    mov eax, dword ptr [TextureRasterRowOffset]
    imul dword ptr [TextureRasterBufferStride]
    add eax, dword ptr [x]
    add eax, dword ptr [TextureRasterPixelBase]
    mov edi, eax
    cmp dword ptr [TextureRasterSignedPitch], 0x0
    jge K_10b5
    neg dword ptr [dv]
    not dword ptr [v]
K_10b5:
    cmp dword ptr [u_dir], 0x0
    jl K_1127
    mov ebx, dword ptr [u]
    shl ebx, 0x10
    mov bx, word ptr [v]
    shr bx, 1
    mov edx, dword ptr [du]
    shl edx, 0x10
    mov dx, word ptr [dv]
    shr dx, 1
    mov dword ptr [TextureRasterPackedStep], edx
    mov eax, dword ptr [du_whole]
    add eax, dword ptr [dv_step]
    mov dword ptr [TextureRasterScratch4B8], eax
    mov ah, byte ptr [TextureRasterLightThreshold]
    push ebp
    mov ebp, dword ptr [TextureRasterScratch4B8]
K_1102:
    mov al, byte ptr [esi]
    cmp al, ah
    je K_110a
    mov byte ptr [edi], al
K_110a:
    add ebx, dword ptr [TextureRasterPackedStep]
    adc esi, ebp
    test bh, 0x80
    je K_1120
    add esi, dword ptr [TextureRasterSignedPitch]
    and bh, 0x7f
K_1120:
    inc edi
    dec ecx
    jne K_1102
    pop ebp
    jmp K_1198
K_1127:
    mov edx, dword ptr [du]
    neg edx
    shl edx, 0x10
    mov dx, word ptr [dv]
    shr dx, 1
    mov dword ptr [TextureRasterPackedStep], edx
    mov ebx, dword ptr [u]
    not ebx
    shl ebx, 0x10
    mov bx, word ptr [v]
    shr dword ptr [v], 1
    mov eax, dword ptr [du_whole]
    add eax, dword ptr [dv_step]
    mov dword ptr [TextureRasterScratch4B8], eax
    neg dword ptr [TextureRasterScratch4B8]
    mov ah, byte ptr [TextureRasterLightThreshold]
    push ebp
    mov ebp, dword ptr [TextureRasterScratch4B8]
K_1175:
    mov al, byte ptr [esi]
    cmp al, ah
    je K_117d
    mov byte ptr [edi], al
K_117d:
    add ebx, dword ptr [TextureRasterPackedStep]
    sbb esi, ebp
    test bh, 0x80
    je K_1193
    add esi, dword ptr [TextureRasterSignedPitch]
    and bh, 0x7f
K_1193:
    inc edi
    dec ecx
    jne K_1175
    pop ebp
K_1198:
    pop edi
    pop esi
row_done:
}
