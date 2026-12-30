__asm {
    push edi
    mov ebx, right
    cmp ebx, PolygonClipLeft
    jle span_done
    mov ecx, left
    cmp ecx, PolygonClipRight
    jge span_done
    sub ebx, ecx
    jle span_done
    mov ecx, right
    cmp ecx, PolygonClipRight
    jl right_clipped
    mov ecx, PolygonClipRight
    mov right, ecx
right_clipped:
    mov edi, left
    cmp edi, PolygonClipLeft
    jge left_clipped
    mov edi, PolygonClipLeft
    mov left, edi
left_clipped:
    sub ecx, edi
    jle span_done
    mov eax, PolygonY.coordinate
    imul PolygonPitch
    add eax, left
    add eax, PolygonPixels
    mov edi, eax
    mov ebx, PolygonRemap
span_remap:
    xor edx, edx
    mov dl, [edi]
    add edx, ebx
    mov al, [edx]
    mov [edi], al
    inc edi
    dec ecx
    jne span_remap
span_done:
    pop edi
}
