// On entry: edx = TextureRasterLightStepB
__asm {
    push esi
    push edi
    mov ebx, dword ptr [end_row]
    cmp ebx, dword ptr [TextureRasterClipLeft]
    jle K_3a4
    mov ecx, dword ptr [start_row]
    cmp ecx, dword ptr [TextureRasterClipRight]
    jge K_3a4
    sub ebx, ecx
    jle K_3a4
    shl ebx, 0x10
    mov eax, dword ptr [TextureRasterLightStepB]
    sub eax, dword ptr [TextureRasterLightAccumB]
    shl eax, 0x8
    idiv ebx
    mov word ptr [TextureRasterLightPackA], ax
    mov eax, dword ptr [end_y]
    sub eax, dword ptr [acc_y]
    shl eax, 0x8
    mov edx, eax
    sar edx, 0x10
    shl eax, 0x10
    idiv ebx
    mov dword ptr [y_step], eax
    mov ecx, 0x1
    and eax, eax
    jns K_6e
    neg ecx
    test eax, 0xffff
    je K_6e
    add eax, 0x10000
K_6e:
    mov dword ptr [y_sign], ecx
    mov ecx, eax
    sar ecx, 0x10
    mov dword ptr [y_whole], ecx
    sar eax, 1
    add eax, dword ptr [acc_y]
    mov dword ptr [acc_y], eax
    mov eax, dword ptr [end_x]
    sub eax, dword ptr [acc_x]
    mov edx, eax
    sar edx, 0x10
    shl eax, 0x10
    idiv ebx
    mov dword ptr [x_step], eax
    mov ecx, dword ptr [TextureRowPitchScratch]
    and eax, eax
    jns K_b2
    neg ecx
    test eax, 0xffff
    je K_b2
    add eax, 0x10000
K_b2:
    mov dword ptr [TextureRasterSignedPitch], ecx
    mov ecx, eax
    sar eax, 0x10
    imul dword ptr [TextureRowPitchScratch]
    mov dword ptr [x_whole], eax
    sar ecx, 1
    add ecx, dword ptr [acc_x]
    mov dword ptr [acc_x], ecx
    mov ebx, dword ptr [end_row]
    cmp ebx, dword ptr [TextureRasterClipRight]
    jl K_e2
    mov ebx, dword ptr [TextureRasterClipRight]
K_e2:
    mov edi, dword ptr [start_row]
    cmp edi, dword ptr [TextureRasterClipLeft]
    jge K_13b
    sub edi, dword ptr [TextureRasterClipLeft]
    neg edi
    mov eax, dword ptr [y_step]
    shl edi, 0x10
    imul edi
    shrd eax, edx, 0x10
    add eax, dword ptr [acc_y]
    mov dword ptr [acc_y], eax
    mov eax, dword ptr [x_step]
    imul edi
    shrd eax, edx, 0x10
    add eax, dword ptr [acc_x]
    mov dword ptr [acc_x], eax
    xor eax, eax
    mov ax, word ptr [TextureRasterLightPackA]
    imul edi
    shrd eax, edx, 0x10
    add eax, dword ptr [TextureRasterLightAccumB]
    mov dword ptr [TextureRasterLightAccumB], eax
    mov edi, dword ptr [TextureRasterClipLeft]
    mov dword ptr [start_row], edi
K_13b:
    sub ebx, edi
    mov ecx, ebx
    xor eax, eax
    mov ax, word ptr [acc_x+2]
    mov dx, word ptr [TextureRowPitchScratch]
    imul dx
    xor esi, esi
    mov si, word ptr [acc_y+2]
    add esi, eax
    mov dword ptr [TextureRasterShadeCursor], esi
    add esi, dword ptr [TextureRasterScratch544]
    mov eax, dword ptr [TextureRasterShadeCursor]
    add eax, dword ptr [TextureRasterScratch554]
    mov dword ptr [TextureRasterShadeCursor], eax
    mov eax, dword ptr [TextureRasterRowOffset]
    imul dword ptr [TextureRasterBufferStride]
    add eax, dword ptr [start_row]
    add eax, dword ptr [TextureRasterPixelBase]
    mov edi, eax
    cmp dword ptr [TextureRasterSignedPitch], 0x0
    jge K_19b
    neg dword ptr [x_step]
    not dword ptr [acc_x]
K_19b:
    cmp dword ptr [y_sign], 0x0
    jl K_2b1
    mov ebx, dword ptr [acc_y]
    shl ebx, 0x10
    mov bx, word ptr [acc_x]
    shr bx, 1
    mov edx, dword ptr [y_step]
    shl edx, 0x10
    mov dx, word ptr [x_step]
    shr dx, 1
    mov eax, dword ptr [y_whole]
    add eax, dword ptr [x_whole]
    mov dword ptr [TextureRasterScratch4B8], eax
    push ebp
    mov ebp, dword ptr [TextureRasterScratch4B8]
    dec edi
    push ebx
    mov ebx, dword ptr [TextureRasterScratch55C]
    add bl, byte ptr [esi]
    jae K_1ec
    add ebx, 0x100
K_1ec:
    mov ebx, dword ptr [ebx]
    xor eax, eax
    and ebx, ebx
    je K_1fc
    mov eax, dword ptr [TextureRasterLightAccumB]
    shr eax, 0x8
K_1fc:
    pop ebx
    mov dword ptr [TextureRasterScratch4D8], eax
    mov eax, dword ptr [TextureRasterShadeCursor]
    movzx eax, byte ptr [eax]
    shl eax, 0x2
    add eax, dword ptr [TextureRasterScratch550]
    mov eax, dword ptr [eax]
    add eax, dword ptr [TextureRasterScratch4D8]
K_21b:
    mov ah, byte ptr [esi]
    inc edi
    add ah, al
    add ebx, edx
    jae K_22b
    inc dword ptr [TextureRasterShadeCursor]
    inc esi
K_22b:
    add dword ptr [TextureRasterShadeCursor], ebp
    add esi, ebp
    mov byte ptr [edi], ah
    test bh, 0x80
    je K_258
    and bh, 0x7f
    add esi, dword ptr [TextureRasterSignedPitch]
    mov dword ptr [TextureRasterScratch4D8], eax
    mov eax, dword ptr [TextureRasterSignedPitch]
    add dword ptr [TextureRasterShadeCursor], eax
    mov eax, dword ptr [TextureRasterScratch4D8]
K_258:
    push ebx
    mov ebx, dword ptr [TextureRasterScratch55C]
    add bl, byte ptr [esi]
    jae K_269
    add ebx, 0x100
K_269:
    mov ebx, dword ptr [ebx]
    xor eax, eax
    and ebx, ebx
    je K_285
    mov eax, dword ptr [TextureRasterLightAccumB]
    add ax, word ptr [TextureRasterLightPackA]
    mov dword ptr [TextureRasterLightAccumB], eax
    shr eax, 0x8
K_285:
    pop ebx
    mov dword ptr [TextureRasterScratch4D8], eax
    mov eax, dword ptr [TextureRasterShadeCursor]
    movzx eax, byte ptr [eax]
    shl eax, 0x2
    add eax, dword ptr [TextureRasterScratch550]
    mov eax, dword ptr [eax]
    add eax, dword ptr [TextureRasterScratch4D8]
    dec ecx
    jne K_21b
    pop ebp
    jmp K_3a4
K_2b1:
    mov edx, dword ptr [y_step]
    neg edx
    shl edx, 0x10
    mov dx, word ptr [x_step]
    shr dx, 1
    mov ebx, dword ptr [acc_y]
    not ebx
    shl ebx, 0x10
    mov bx, word ptr [acc_x]
    shr dword ptr [acc_x], 1
    mov eax, dword ptr [y_whole]
    add eax, dword ptr [x_whole]
    mov dword ptr [TextureRasterScratch4B8], eax
    neg dword ptr [TextureRasterScratch4B8]
    push ebp
    mov ebp, dword ptr [TextureRasterScratch4B8]
    dec edi
    push ebx
    mov ebx, dword ptr [TextureRasterScratch55C]
    add bl, byte ptr [esi]
    jae K_302
    add ebx, 0x100
K_302:
    mov ebx, dword ptr [ebx]
    xor eax, eax
    and ebx, ebx
    je K_312
    mov eax, dword ptr [TextureRasterLightAccumB]
    shr eax, 0x8
K_312:
    pop ebx
K_313:
    mov ah, byte ptr [esi]
    inc edi
    add ah, al
    add ebx, edx
    jae K_323
    inc esi
    inc dword ptr [TextureRasterShadeCursor]
K_323:
    sub esi, ebp
    sub dword ptr [TextureRasterShadeCursor], ebp
    mov byte ptr [edi], ah
    test bh, 0x80
    je K_350
    and bh, 0x7f
    add esi, dword ptr [TextureRasterSignedPitch]
    mov dword ptr [TextureRasterScratch4D8], eax
    mov eax, dword ptr [TextureRasterSignedPitch]
    add dword ptr [TextureRasterShadeCursor], eax
    mov eax, dword ptr [TextureRasterScratch4D8]
K_350:
    push ebx
    mov ebx, dword ptr [TextureRasterScratch55C]
    add bl, byte ptr [esi]
    jae K_361
    add ebx, 0x100
K_361:
    mov ebx, dword ptr [ebx]
    xor eax, eax
    and ebx, ebx
    je K_37d
    mov eax, dword ptr [TextureRasterLightAccumB]
    add ax, word ptr [TextureRasterLightPackA]
    mov dword ptr [TextureRasterLightAccumB], eax
    shr eax, 0x8
K_37d:
    pop ebx
    mov dword ptr [TextureRasterScratch4D8], eax
    mov eax, dword ptr [TextureRasterShadeCursor]
    movzx eax, byte ptr [eax]
    shl eax, 0x2
    add eax, dword ptr [TextureRasterScratch550]
    mov eax, dword ptr [eax]
    add eax, dword ptr [TextureRasterScratch4D8]
    dec ecx
    jne K_313
    pop ebp
K_3a4:
    pop edi
    pop esi
}
