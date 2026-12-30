__asm {
    mov ebx, GouraudEndX
    mov ecx, BufferGouraudXStart
    cmp ebx, BufferGouraudClipLeft
    jle span_done
    cmp ecx, BufferGouraudClipRight
    jge span_done
    sub ebx, ecx
    jle span_done
    shl ebx, 0x10
    mov ebx, GouraudEndX
    cmp ebx, BufferGouraudClipRight
    jl right_clipped
    mov ebx, BufferGouraudClipRight
right_clipped:
    mov edi, BufferGouraudXStart
    cmp edi, BufferGouraudClipLeft
    jge left_clipped
    sub edi, BufferGouraudClipLeft
    neg edi
    xor eax, eax
    mov ax, BufferGouraudDelta
    imul edi
    shrd eax, edx, 8
    add eax, BufferGouraudIntensity
    mov BufferGouraudIntensity, eax
    mov edi, BufferGouraudClipLeft
    mov BufferGouraudXStart, edi
left_clipped:
    sub ebx, edi
    mov ecx, ebx
    mov edi, dword ptr [GouraudLineY]
    add edi, BufferGouraudXStart
    mov eax, BufferGouraudIntensity
    shr eax, 8
    mov bx, BufferGouraudDelta
    mov esi, BufferGouraudMode
    xor edx, edx
    mov dh, byte ptr [BufferGouraudMode]
    push ebp
    mov ebp, ecx
    mov cl, GouraudPixelAlpha
pixel:
    mov byte ptr [edi], ah
    add ax, bx
    inc edi
    dec ebp
    jns pixel
    pop ebp
span_done:
}
