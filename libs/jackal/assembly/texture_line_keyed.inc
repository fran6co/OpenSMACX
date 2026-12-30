__asm {
    push esi
    push edi
    mov ebx, end_row
    cmp ebx, TextureRasterClipLeft
    jle span_done
    mov ecx, start_row
    cmp ecx, TextureRasterClipRight
    jge span_done
    sub ebx, ecx
    jle span_done
    shl ebx, 0x10
    mov eax, end_y
    sub eax, acc_y
    mov edx, eax
    sar edx, 0x10
    shl eax, 0x10
    idiv ebx
    mov y_step, eax
    mov ecx, 1
    and eax, eax
    jns y_rounded
    neg ecx
    test eax, 0xffff
    je y_rounded
    add eax, 0x10000
y_rounded:
    mov y_sign, ecx
    mov ecx, eax
    sar ecx, 0x10
    mov y_whole, ecx
    sar eax, 1
    add eax, acc_y
    mov acc_y, eax
    mov eax, end_x
    sub eax, acc_x
    mov edx, eax
    sar edx, 0x10
    shl eax, 0x10
    idiv ebx
    mov x_step, eax
    mov ecx, TextureRowPitchScratch
    and eax, eax
    jns x_rounded
    neg ecx
    test eax, 0xffff
    je x_rounded
    add eax, 0x10000
x_rounded:
    mov TextureRasterSignedPitch, ecx
    mov ecx, eax
    sar eax, 0x10
    imul TextureRowPitchScratch
    mov x_whole, eax
    sar ecx, 1
    add ecx, acc_x
    mov acc_x, ecx
    mov ebx, end_row
    cmp ebx, TextureRasterClipRight
    jl right_clipped
    mov ebx, TextureRasterClipRight
right_clipped:
    mov edi, start_row
    cmp edi, TextureRasterClipLeft
    jge left_clipped
    sub edi, TextureRasterClipLeft
    neg edi
    mov eax, y_step
    shl edi, 0x10
    imul edi
    shrd eax, edx, 0x10
    add eax, acc_y
    mov acc_y, eax
    mov eax, x_step
    imul edi
    shrd eax, edx, 0x10
    add eax, acc_x
    mov acc_x, eax
    mov edi, TextureRasterClipLeft
    mov start_row, edi
left_clipped:
    sub ebx, edi
    mov ecx, ebx
    add acc_x, 0x8000
    xor eax, eax
    mov ax, word ptr acc_x + 2
    mov dx, word ptr TextureRowPitchScratch
    imul dx
    add acc_y, 0x8000
    xor esi, esi
    mov si, word ptr acc_y + 2
    add esi, eax
    add esi, TextureRasterScratch544
    mov eax, TextureRasterRowOffset
    imul TextureRasterBufferStride
    add eax, start_row
    add eax, TextureRasterPixelBase
    mov edi, eax
    cmp TextureRasterSignedPitch, 0
    jge pitch_ready
    neg x_step
    not acc_x
pitch_ready:
    cmp y_sign, 0
    jl reverse_span
    mov ebx, acc_y
    shl ebx, 0x10
    mov bx, word ptr acc_x
    shr bx, 1
    mov edx, y_step
    shl edx, 0x10
    mov dx, word ptr x_step
    shr dx, 1
    mov TextureRasterPackedStep, edx
    mov eax, y_whole
    add eax, x_whole
    mov TextureRasterScratch4B8, eax
    mov ah, byte ptr TextureRasterLightThreshold
    push ebp
    mov ebp, TextureRasterScratch4B8
forward_pixel:
    mov al, [esi]
    cmp al, ah
    je forward_skip
    mov [edi], al
forward_skip:
    add ebx, TextureRasterPackedStep
    adc esi, ebp
    test bh, 0x80
    je forward_next
    add esi, TextureRasterSignedPitch
    and bh, 0x7f
forward_next:
    inc edi
    dec ecx
    jne forward_pixel
    pop ebp
    jmp span_done
reverse_span:
    mov edx, y_step
    neg edx
    shl edx, 0x10
    mov dx, word ptr x_step
    shr dx, 1
    mov TextureRasterPackedStep, edx
    mov ebx, acc_y
    not ebx
    shl ebx, 0x10
    mov bx, word ptr acc_x
    shr acc_x, 1
    mov eax, y_whole
    add eax, x_whole
    mov TextureRasterScratch4B8, eax
    neg TextureRasterScratch4B8
    mov ah, byte ptr TextureRasterLightThreshold
    push ebp
    mov ebp, TextureRasterScratch4B8
reverse_pixel:
    mov al, [esi]
    cmp al, ah
    je reverse_skip
    mov [edi], al
reverse_skip:
    add ebx, TextureRasterPackedStep
    sbb esi, ebp
    test bh, 0x80
    je reverse_next
    add esi, TextureRasterSignedPitch
    and bh, 0x7f
reverse_next:
    inc edi
    dec ecx
    jne reverse_pixel
    pop ebp
span_done:
    pop edi
    pop esi
}
