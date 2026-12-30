__asm {
    push esi
    push edi
    mov esi, src_ptr
    mov edi, dest_pixels
    mov ecx, BufferMaskGroupCount
    mov ebx, blit_lines
    mov al, byte ptr color
    mov edx, cols
    and edx, 3
    je entry_0
    dec edx
    je entry_1
    dec edx
    je entry_2
    dec edx
    je entry_3
entry_0:
    lea edx, skip_0
    jmp skip_0
entry_1:
    lea edx, skip_3
    inc ecx
    mov BufferMaskGroupCount, ecx
    jmp skip_3
entry_2:
    lea edx, skip_2
    inc ecx
    mov BufferMaskGroupCount, ecx
    jmp skip_2
entry_3:
    lea edx, skip_1
    inc ecx
    mov BufferMaskGroupCount, ecx
    jmp skip_1
row_start:
    jmp edx
copy_0:
    cmp [edi], al
    jne next_0
store_0:
    mov ah, [esi]
    mov [edi], ah
    inc esi
    inc edi
copy_1:
    cmp [edi], al
    jne next_1
store_1:
    mov ah, [esi]
    mov [edi], ah
    inc esi
    inc edi
    cmp [edi], al
    jne next_2
store_2:
    mov ah, [esi]
    mov [edi], ah
    inc esi
    inc edi
    cmp [edi], al
    jne next_3
store_3:
    mov ah, [esi]
    mov [edi], ah
    inc esi
    inc edi
    dec ecx
    jne copy_0
    jmp row_end
skip_0:
    cmp [edi], al
    je store_0
next_0:
    inc esi
    inc edi
skip_1:
    cmp [edi], al
    je store_1
next_1:
    inc esi
    inc edi
skip_2:
    cmp [edi], al
    je store_2
next_2:
    inc esi
    inc edi
skip_3:
    cmp [edi], al
    je store_3
next_3:
    inc esi
    inc edi
    dec ecx
    jne skip_0
row_end:
    mov ecx, BufferMaskGroupCount
    add esi, BufferMaskSourceRowGap
    add edi, MaskDestRowTail
    dec ebx
    jne row_start
    pop edi
    pop esi
}
