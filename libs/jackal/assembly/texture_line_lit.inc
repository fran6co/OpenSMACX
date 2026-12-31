// On entry: edx = rx
__asm {
    mov ebx, dword ptr [rx]
    cmp ebx, dword ptr [TextureRasterClipLeft]
    jle row_done
    mov ecx, dword ptr [x]
    cmp ecx, dword ptr [TextureRasterClipRight]
    jge row_done
    sub ebx, ecx
    jle row_done
    shl ebx, 0x10
    mov eax, dword ptr [TextureRasterLightStepB]
    sub eax, dword ptr [TextureRasterLightAccumB]
    shl eax, 0x8
    idiv ebx
    mov word ptr [TextureRasterLightPackA], ax
    mov eax, dword ptr [ru]
    sub eax, dword ptr [u]
    mov edx, eax
    sar edx, 0x10
    shl eax, 0x10
    idiv ebx
    mov dword ptr [du], eax
    mov ecx, 0x1
    and eax, eax
    jns K_bd77
    neg ecx
    test eax, 0xffff
    je K_bd77
    add eax, 0x10000
K_bd77:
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
    jns K_bdbe
    neg ecx
    test eax, 0xffff
    je K_bdbe
    add eax, 0x10000
K_bdbe:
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
    jl K_bdee
    mov ebx, dword ptr [TextureRasterClipRight]
K_bdee:
    mov edi, dword ptr [x]
    cmp edi, dword ptr [TextureRasterClipLeft]
    jge K_be4a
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
    xor eax, eax
    mov ax, word ptr [TextureRasterLightPackA]
    imul edi
    shrd eax, edx, 0x10
    add eax, dword ptr [TextureRasterLightAccumB]
    mov dword ptr [TextureRasterLightAccumB], eax
    mov edi, dword ptr [TextureRasterClipLeft]
    mov dword ptr [x], edi
K_be4a:
    sub ebx, edi
    mov ecx, ebx
    xor eax, eax
    mov ax, word ptr [v+2]
    mov dx, word ptr [TextureRowPitchScratch]
    imul dx
    xor esi, esi
    mov si, word ptr [u+2]
    add esi, eax
    add esi, dword ptr [TextureRasterScratch544]
    mov edi, dword ptr [TextureRasterRowOffset]
    add edi, dword ptr [x]
    cmp dword ptr [TextureRasterSignedPitch], 0x0
    jge K_be87
    neg dword ptr [dv]
    not dword ptr [v]
K_be87:
    cmp dword ptr [u_dir], 0x0
    jl K_bf04
    mov ebx, dword ptr [u]
    shl ebx, 0x10
    mov bx, word ptr [v]
    shr bx, 1
    mov edx, dword ptr [du]
    shl edx, 0x10
    mov dx, word ptr [dv]
    shr dx, 1
    mov eax, dword ptr [du_whole]
    add eax, dword ptr [dv_step]
    mov dword ptr [TextureRasterScratch4B8], eax
    push ebp
    mov ebp, dword ptr [TextureRasterScratch4B8]
    dec edi
    mov eax, dword ptr [TextureRasterLightAccumB]
    shr eax, 0x8
K_bed1:
    mov ah, byte ptr [esi]
    inc edi
    add ah, al
    add ebx, edx
    adc esi, ebp
    mov byte ptr [edi], ah
    test bh, 0x80
    je K_beea
    and bh, 0x7f
    add esi, dword ptr [TextureRasterSignedPitch]
K_beea:
    mov eax, dword ptr [TextureRasterLightAccumB]
    add ax, word ptr [TextureRasterLightPackA]
    mov dword ptr [TextureRasterLightAccumB], eax
    shr eax, 0x8
    dec ecx
    jne K_bed1
    pop ebp
    jmp row_done
K_bf04:
    mov edx, dword ptr [du]
    neg edx
    shl edx, 0x10
    mov dx, word ptr [dv]
    shr dx, 1
    mov ebx, dword ptr [u]
    not ebx
    shl ebx, 0x10
    mov bx, word ptr [v]
    shr dword ptr [v], 1
    mov eax, dword ptr [du_whole]
    add eax, dword ptr [dv_step]
    mov dword ptr [TextureRasterScratch4B8], eax
    neg dword ptr [TextureRasterScratch4B8]
    push ebp
    mov ebp, dword ptr [TextureRasterScratch4B8]
    dec edi
    mov eax, dword ptr [TextureRasterLightAccumB]
    shr eax, 0x8
K_bf4f:
    mov ah, byte ptr [esi]
    inc edi
    add ah, al
    add ebx, edx
    sbb esi, ebp
    mov byte ptr [edi], ah
    test bh, 0x80
    je K_bf68
    and bh, 0x7f
    add esi, dword ptr [TextureRasterSignedPitch]
K_bf68:
    mov eax, dword ptr [TextureRasterLightAccumB]
    add ax, word ptr [TextureRasterLightPackA]
    mov dword ptr [TextureRasterLightAccumB], eax
    shr eax, 0x8
    dec ecx
    jne K_bf4f
    pop ebp
row_done:
}
