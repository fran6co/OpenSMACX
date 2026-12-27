; CAVIAR_PART_2_CONTAINED.INC - draw one part into 16-bit colour, fully on screen.
;
; The including module names the two routines and gives the jump that skips a
; hidden pixel. See CAVIAR_SELFMOD.INC for the registers and the voxel stream.

; Stack arguments, with four registers saved.
arg_x       EQU <dword ptr [esp + 14h]>
arg_y       EQU <dword ptr [esp + 18h]>
arg_z       EQU <dword ptr [esp + 1ch]>      ; depth
arg_count   EQU <dword ptr [esp + 20h]>      ; voxels of a flat run
arg_stream  EQU <dword ptr [esp + 24h]>
arg_flags   EQU <dword ptr [esp + 28h]>      ; TREE, DROP_LAST, ONE_PIXEL

_SELFMOD SEGMENT PARA PUBLIC 'CODE'

draw_part PROC PUBLIC
        push ebp
        push esi
        push edi
        push ebx
        mov saved_esp, esp
        mov esi, arg_x
        mov ebp, arg_y
        mov edx, arg_z
        mov edi, arg_stream
        mov eax, arg_flags
        shl edx, 8
        test eax, TREE
        je flat_run
        mov origin_x, esi
        mov origin_y, ebp
        mov origin_z, edx
        mov esp, shade_row
        and eax, ONE_PIXEL
        jne tree1_node

; A tree of nodes, each voxel drawn as 2 x 2 pixels.
tree4_node:
        mov eax, dword ptr [edi]
        and eax, octant_mask
        je tree4_skip
        xor ebx, ebx
        mov bl, byte ptr [edi + node_code]
        and bl, 1Fh
        cmp bl, DELTAS
        jge tree4_offset
        shl ebx, 3
        jmp tree4_first
        ALIGN 16
; Not visible from this side: step over the node and its voxels.
tree4_skip:
        mov al, byte ptr [edi + node_code]
        and al, 80h
        jne done
        xor eax, eax
        mov al, byte ptr [edi + node_count]
        lea eax, [eax + eax*2 + NODE_SIZE + 3]
        add edi, eax
        mov ebx, octant_mask
        and ebx, dword ptr [edi]
        je tree4_skip
; The node starts away from the last voxel: rotate its offset.
tree4_offset:
        rotate_offset
        mov ecx, esi
        shl ecx, 18h
        mov eax, ebp
        mov cl, al
        sar ebp, 8
        sar esi, 8
        imul ebp, depth_row_step
        add ebp, esi
        rol edx, 10h
        and edx, 0FF00FFFFh
        jmp tree4_voxel
        ALIGN 16
tree4_first:
        add edi, NODE_SIZE
tree4_voxel:
        add ecx, dword ptr [ebx*2 + packed_xy]
        mov ah, byte ptr [edi]
        adc ebp, dword ptr [ebx*2 + packed_offset]
        mov al, byte ptr [edi + 1]
        test ch, ch
        je tree4_no_carry
        xor ch, ch
tree4_carry_row::
        add ebp, PATCHED
tree4_no_carry:
        and eax, 7FFh
        add edx, dword ptr [ebx*2 + packed_z]
        adc edx, 0
        mov bl, byte ptr [edi + 2]
        mov bh, byte ptr [esp + eax]
        add edi, 3
tree4_tl_test::
        cmp dx, word ptr [ebp*2 + PATCHED]
        jump_hidden tree4_colour2
tree4_tl_depth::
        mov word ptr [ebp*2 + PATCHED], dx
tree4_colour::
        mov ax, word ptr [ebx*2 + PATCHED]
tree4_tl_pixel::
        mov word ptr [ebp*2 + PATCHED], ax
tree4_colour2::
        mov ax, word ptr [ebx*2 + PATCHED]
        mov bl, byte ptr [edi - 3]
        plot16 tree4_tr, ebp
        plot16 tree4_bl, ebp
        plot16 tree4_br, ebp
tree4_drawn:
        and ebx, 0F8h
        and edx, 0FF00FFFFh
        cmp ebx, DELTAS * 8
        jl tree4_voxel
        jne tree4_node
done:
        mov esp, saved_esp
        pop ebx
        pop edi
        pop esi
        pop ebp
        ret

; The same tree, one pixel for each voxel.
tree1_node:
        mov eax, dword ptr [edi]
        and eax, octant_mask
        je tree1_skip
        xor ebx, ebx
        mov bl, byte ptr [edi + node_code]
        and bl, 1Fh
        cmp bl, DELTAS
        jge tree1_offset
        shl ebx, 3
        add edi, NODE_SIZE
        jmp tree1_voxel
; Not visible from this side: step over the node and its voxels.
tree1_skip:
        mov al, byte ptr [edi + node_code]
        and al, 80h
        jne done
        xor eax, eax
        mov al, byte ptr [edi + node_count]
        lea eax, [eax + eax*2 + NODE_SIZE + 3]
        add edi, eax
        mov ebx, octant_mask
        and ebx, dword ptr [edi]
        je tree1_skip
; The node starts away from the last voxel: rotate its offset.
tree1_offset:
        rotate_offset
        jmp tree1_voxel
        ALIGN 16
tree1_voxel:
        add esi, dword ptr [ebx*2 + delta_x]
        mov ah, byte ptr [edi]
        add ebp, dword ptr [ebx*2 + delta_y]
        mov al, byte ptr [edi + 1]
        add edx, dword ptr [ebx*2 + delta_z]
        mov ecx, esi
        sar ecx, 7
        mov bl, byte ptr [edi + 2]
        and eax, 7FFh
        and ecx, 0FFFFFFFEh
        ror edx, 10h
        mov bh, byte ptr [esp + eax]
        mov eax, ebp
        sar eax, 8
tree1_row::
        add ecx, dword ptr [eax*4 + PATCHED]
tree1_colour::
        mov ax, word ptr [ebx*2 + PATCHED]
        mov bl, byte ptr [edi]
        add edi, 3
        and ebx, 0F8h
        plot16_at tree1, 0
tree1_drawn:
        rol edx, 10h
        cmp ebx, DELTAS * 8
        jl tree1_voxel
        jne tree1_node
        jmp done

; A flat run of voxels. esp counts them down.
flat_run:
        mov esp, arg_count
        test eax, DROP_LAST
        je flat_count
        dec esp
flat_count:
        and eax, ONE_PIXEL
        jne flat1
        xor eax, eax
        xor ebx, ebx
flat4_voxel:
        mov al, byte ptr [edi]
        mov bh, al
        mov bl, byte ptr [edi + 1]
        mov ecx, shade_row
        and eax, 0F8h
        add esi, dword ptr [eax*2 + delta_x]
        and ebx, 7FFh
        mov bh, byte ptr [ecx + ebx]
        mov bl, byte ptr [edi + 2]
        add ebp, dword ptr [eax*2 + delta_y]
        add edx, dword ptr [eax*2 + delta_z]
flat4_colour::
        mov ax, word ptr [ebx*2 + PATCHED]
        mov ecx, esi
        and ecx, 0FFFFFF00h
        sar ecx, 7
        mov ebx, ebp
        sar ebx, 8
        ror edx, 10h
flat4_row::
        mov ebx, dword ptr [ebx*4 + PATCHED]
        add ecx, ebx
        plot16_at flat4_tl, 0
        plot16_at flat4_tr, 2
        plot16_below flat4_bl
        plot16_below flat4_br
flat4_drawn:
        rol edx, 10h
        add edi, 3
        dec esp
        jne flat4_voxel
        jmp done

; The flat run, one pixel for each voxel.
flat1:
        xor eax, eax
        xor ebx, ebx
flat1_voxel:
        mov al, byte ptr [edi]
        mov bh, al
        mov bl, byte ptr [edi + 1]
        mov ecx, shade_row
        and eax, 0F8h
        add esi, dword ptr [eax*2 + delta_x]
        and ebx, 7FFh
        mov bh, byte ptr [ecx + ebx]
        mov bl, byte ptr [edi + 2]
        add ebp, dword ptr [eax*2 + delta_y]
        add edx, dword ptr [eax*2 + delta_z]
flat1_colour::
        mov ax, word ptr [ebx*2 + PATCHED]
        mov ebx, ebp
        sar ebx, 8
        mov ecx, esi
        sar ecx, 7
        and ecx, 0FFFFFFFEh
        ror edx, 10h
flat1_row::
        mov ebx, dword ptr [ebx*4 + PATCHED]
        add ecx, ebx
        plot16_at flat1, 0
flat1_drawn:
        rol edx, 10h
        add edi, 3
        dec esp
        jne flat1_voxel
        jmp done
draw_part ENDP

; Write this draw's buffers, tables and row steps into the code above.
patch_part PROC PUBLIC
        mov eax, colour_table
        patch 4, tree4_colour, tree4_colour2, tree1_colour, flat4_colour
        patch 4, flat1_colour
        mov eax, depth_rows
        patch 3, tree1_row, flat4_row, flat1_row
        mov eax, depth_to_colour
        patch 3, tree1_pixel, flat4_tl_pixel, flat1_pixel
        add eax, 2
        patch 3, flat4_tr_pixel
        mov eax, colour_row_step
        shl eax, 1
        patch 3, flat4_bl_test, flat4_bl_depth
        add eax, 2
        patch 3, flat4_br_test, flat4_br_depth
        add eax, depth_to_colour
        patch 3, flat4_br_pixel
        sub eax, 2
        patch 3, flat4_bl_pixel
        mov eax, depth_buffer
        patch 4, tree4_tl_test, tree4_tl_depth
        add eax, 2
        patch 4, tree4_tr_test, tree4_tr_depth
        add eax, depth_row_step
        add eax, depth_row_step
        patch 4, tree4_br_test, tree4_br_depth
        sub eax, 2
        patch 4, tree4_bl_test, tree4_bl_depth
        mov eax, colour_buffer
        patch 4, tree4_tl_pixel
        add eax, 2
        patch 4, tree4_tr_pixel
        add eax, colour_row_step
        add eax, colour_row_step
        patch 4, tree4_br_pixel
        sub eax, 2
        patch 4, tree4_bl_pixel
        mov eax, depth_row_step
        patch 2, tree4_carry_row
        ret
patch_part ENDP

_SELFMOD ENDS
