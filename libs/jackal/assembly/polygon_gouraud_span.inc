__asm {
    mov ebx, PolygonSpanRight
    mov ecx, PolygonSpanLeft
    cmp ebx, PolygonClipLeft
    jle span_done
    cmp ecx, PolygonClipRight
    jge span_done
    sub ebx, ecx
    jle span_done
    shl ebx, 0x10
    mov ebx, PolygonSpanRight
    cmp ebx, PolygonClipRight
    jl right_clipped
    mov ebx, PolygonClipRight
right_clipped:
    mov edi, PolygonSpanLeft
    cmp edi, PolygonClipLeft
    jge left_clipped
    sub edi, PolygonClipLeft
    neg edi
    xor eax, eax
    mov ax, PolygonLightStep
    imul edi
    shrd eax, edx, 8
    add eax, PolygonLight
    mov PolygonLight, eax
    mov edi, PolygonClipLeft
    mov PolygonSpanLeft, edi
left_clipped:
    sub ebx, edi
    mov ecx, ebx
    mov edi, dword ptr [PolygonY]
    add edi, PolygonSpanLeft
    mov eax, PolygonLight
    shr eax, 8
    mov bx, PolygonLightStep
pixel:
    mov byte ptr [edi], ah
    add ax, bx
    inc edi
    dec ecx
    jns pixel
span_done:
}
