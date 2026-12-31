// On entry: edx = end_row
__asm {
    push esi
    push edi
    mov ebx, dword ptr [end_row]
    cmp ebx, dword ptr [TextureRasterClipLeft]
    jle L_310
    mov ecx, dword ptr [start_row]
    cmp ecx, dword ptr [TextureRasterClipRight]
    jge L_310
    sub ebx, ecx
    jle L_310
    shl ebx, 0x10
    mov eax, dword ptr [TextureRasterLightStepB]
    sub eax, dword ptr [TextureRasterLightAccumB]
    shl eax, 0x8
    idiv ebx
    mov word ptr [TextureRasterLightPackA], ax
    mov eax, dword ptr [end_y]
    sub eax, dword ptr [acc_y]
    mov edx, eax
    sar edx, 0x10
    shl eax, 0x10
    idiv ebx
    mov dword ptr [y_step], eax
    mov ecx, 0x1
    and eax, eax
    jns L_6b
    neg ecx
    test eax, 0xffff
    je L_6b
    add eax, 0x10000
L_6b:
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
    jns L_a9
    neg ecx
    test eax, 0xffff
    je L_a9
    add eax, 0x10000
L_a9:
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
    jl L_d6
    mov ebx, dword ptr [TextureRasterClipRight]
L_d6:
    mov edi, dword ptr [start_row]
    cmp edi, dword ptr [TextureRasterClipLeft]
    jge L_12c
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
L_12c:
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
    jge L_189
    neg dword ptr [x_step]
    not dword ptr [acc_x]
L_189:
    cmp dword ptr [y_sign], 0x0
    jl L_25e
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
    mov eax, dword ptr [TextureRasterLightAccumB]
    shr eax, 0x8
    mov dword ptr [TextureRasterScratch4D8], eax
    mov eax, dword ptr [TextureRasterShadeCursor]
    movzx eax, byte ptr [eax]
    shl eax, 0x2
    add eax, dword ptr [TextureRasterScratch550]
    mov eax, dword ptr [eax]
    add eax, dword ptr [TextureRasterScratch4D8]
L_1e6:
    mov ah, byte ptr [esi]
    inc edi
    add ah, al
    add ebx, edx
    jae L_1f6
    inc dword ptr [TextureRasterShadeCursor]
    inc esi
L_1f6:
    add dword ptr [TextureRasterShadeCursor], ebp
    add esi, ebp
    mov byte ptr [edi], ah
    test bh, 0x80
    je L_223
    and bh, 0x7f
    add esi, dword ptr [TextureRasterSignedPitch]
    mov dword ptr [TextureRasterScratch4D8], eax
    mov eax, dword ptr [TextureRasterSignedPitch]
    add dword ptr [TextureRasterShadeCursor], eax
    mov eax, dword ptr [TextureRasterScratch4D8]
L_223:
    mov eax, dword ptr [TextureRasterLightAccumB]
    add ax, word ptr [TextureRasterLightPackA]
    mov dword ptr [TextureRasterLightAccumB], eax
    shr eax, 0x8
    mov dword ptr [TextureRasterScratch4D8], eax
    mov eax, dword ptr [TextureRasterShadeCursor]
    movzx eax, byte ptr [eax]
    shl eax, 0x2
    add eax, dword ptr [TextureRasterScratch550]
    mov eax, dword ptr [eax]
    add eax, dword ptr [TextureRasterScratch4D8]
    dec ecx
    jne L_1e6
    pop ebp
    jmp L_310
L_25e:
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
    mov eax, dword ptr [TextureRasterLightAccumB]
    shr eax, 0x8
L_29d:
    mov ah, byte ptr [esi]
    inc edi
    add ah, al
    add ebx, edx
    jae L_2ad
    inc esi
    inc dword ptr [TextureRasterShadeCursor]
L_2ad:
    sub esi, ebp
    sub dword ptr [TextureRasterShadeCursor], ebp
    mov byte ptr [edi], ah
    test bh, 0x80
    je L_2da
    and bh, 0x7f
    add esi, dword ptr [TextureRasterSignedPitch]
    mov dword ptr [TextureRasterScratch4D8], eax
    mov eax, dword ptr [TextureRasterSignedPitch]
    add dword ptr [TextureRasterShadeCursor], eax
    mov eax, dword ptr [TextureRasterScratch4D8]
L_2da:
    mov eax, dword ptr [TextureRasterLightAccumB]
    add ax, word ptr [TextureRasterLightPackA]
    mov dword ptr [TextureRasterLightAccumB], eax
    shr eax, 0x8
    mov dword ptr [TextureRasterScratch4D8], eax
    mov eax, dword ptr [TextureRasterShadeCursor]
    movzx eax, byte ptr [eax]
    shl eax, 0x2
    add eax, dword ptr [TextureRasterScratch550]
    mov eax, dword ptr [eax]
    add eax, dword ptr [TextureRasterScratch4D8]
    dec ecx
    jne L_29d
    pop ebp
L_310:
    pop edi
    pop esi
}
