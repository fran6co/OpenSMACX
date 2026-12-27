; CAVIAR_PART_1_CLIPPED.INC - draw one part into 8-bit colour, clipped to a rectangle.
;
; The including module names the two routines and gives the jump that skips a
; hidden pixel. See CAVIAR_SELFMOD.INC for the registers and the voxel stream.

; Stack arguments, with four registers saved.
arg_x       EQU <dword ptr [esp + 14h]>
arg_y       EQU <dword ptr [esp + 18h]>
arg_z       EQU <dword ptr [esp + 1ch]>      ; depth
arg_rect    EQU <dword ptr [esp + 20h]>      ; left, top, right, bottom
arg_count   EQU <dword ptr [esp + 24h]>      ; voxels of a flat run
arg_stream  EQU <dword ptr [esp + 28h]>
arg_flags   EQU <dword ptr [esp + 2ch]>      ; TREE, DROP_LAST, ONE_PIXEL

_SELFMOD SEGMENT PARA PUBLIC 'CODE'

draw_part PROC PUBLIC
        push ebp
        push esi
        push edi
        push ebx
        mov saved_esp, esp
        mov edi, arg_rect
        mov eax, dword ptr [edi]
        mov clip_left, eax
        dec eax
        mov clip_left_less_1, eax
        mov eax, dword ptr [edi + 4]
        mov clip_top, eax
        dec eax
        mov clip_top_less_1, eax
        mov eax, dword ptr [edi + 8]
        mov clip_right, eax
        mov eax, dword ptr [edi + 0Ch]
        mov clip_bottom, eax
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
        jmp tree4_voxel
        ALIGN 16
tree4_first:
        add edi, NODE_SIZE
tree4_voxel:
        add esi, dword ptr [ebx*2 + delta_x]
        mov ah, byte ptr [edi]
        add ebp, dword ptr [ebx*2 + delta_y]
        mov al, byte ptr [edi + 1]
        add edx, dword ptr [ebx*2 + delta_z]
        mov ecx, esi
        and eax, 7FFh
        sar ecx, 8
        mov bl, byte ptr [edi + 2]
        ror edx, 10h
        mov bh, byte ptr [esp + eax]
        mov eax, ebp
        sar eax, 8
        cmp ecx, clip_right
        jge tree4_edge
        cmp ecx, clip_left
        jl tree4_edge
        cmp eax, clip_bottom
        jge tree4_edge
        cmp eax, clip_top
        jl tree4_edge
tree4_row::
        add ecx, dword ptr [eax*4 + PATCHED]
tree4_colour::
        mov al, byte ptr [ebx + PATCHED]
        mov bl, byte ptr [edi]
        add edi, 3
        and ebx, 0F8h
        plot8 tree4_tl, ecx
        plot8 tree4_tr, ecx
        plot8 tree4_bl, ecx
        plot8 tree4_br, ecx
tree4_drawn:
        rol edx, 10h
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
; Off the edge. One pixel outside still shows: pull it back in.
tree4_edge:
        cmp ecx, clip_right
        jg tree4_outside
        cmp ecx, clip_left_less_1
        jl tree4_outside
        cmp eax, clip_bottom
        jg tree4_outside
        cmp eax, clip_top_less_1
        jl tree4_outside
        cmp ecx, clip_right
        jl tree4_edge_left
        dec ecx
        jmp tree4_edge_y
tree4_edge_left:
        cmp ecx, clip_left_less_1
        jg tree4_edge_y
        inc ecx
tree4_edge_y:
        cmp eax, clip_bottom
        jl tree4_edge_top
        dec eax
        jmp tree4_row
tree4_edge_top:
        cmp eax, clip_top_less_1
        jg tree4_row
        inc eax
        jmp tree4_row
; Too far out: only step to the next voxel.
tree4_outside:
        mov bl, byte ptr [edi]
        add edi, 3
        and ebx, 0F8h
        rol edx, 10h
        cmp ebx, DELTAS * 8
        jl tree4_voxel
        jne tree4_node
        jmp done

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
        ALIGN 16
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
        sar ecx, 8
        mov bl, byte ptr [edi + 2]
        and eax, 7FFh
        cmp ecx, clip_left
        jl tree1_outside
        cmp ecx, clip_right
        jg tree1_outside
        ror edx, 10h
        mov bh, byte ptr [esp + eax]
        mov eax, ebp
        sar eax, 8
        cmp eax, clip_top
        jl tree1_outside
        cmp eax, clip_bottom
        jg tree1_outside
; BUG(original): nothing patches this address.
        add ecx, dword ptr [eax*4 + PATCHED]
tree1_colour::
        mov al, byte ptr [ebx + PATCHED]
        mov bl, byte ptr [edi]
        add edi, 3
        and ebx, 0F8h
        plot8 tree1, ecx
tree1_drawn:
        rol edx, 10h
        cmp ebx, DELTAS * 8
        jl tree1_voxel
        jne tree1_node
        jmp done
; Off the edge: only step to the next voxel.
tree1_outside:
        mov bl, byte ptr [edi]
        add edi, 3
        and ebx, 0F8h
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
        mov al, byte ptr [ebx + PATCHED]
        mov ecx, esi
        and ecx, 0FFFFFF00h
        sar ecx, 8
        mov ebx, ebp
        sar ebx, 8
        ror edx, 10h
        cmp ecx, clip_right
        jge flat4_edge
        cmp ecx, clip_left
        jl flat4_edge
        cmp ebx, clip_bottom
        jge flat4_edge
        cmp ebx, clip_top
        jl flat4_edge
flat4_row::
        mov ebx, dword ptr [ebx*4 + PATCHED]
        add ecx, ebx
        plot8 flat4_tl, ecx
        plot8 flat4_tr, ecx
        plot8 flat4_bl, ecx
        plot8 flat4_br, ecx
flat4_drawn:
        rol edx, 10h
        add edi, 3
        dec esp
        jne flat4_voxel
        jmp done
; Off the edge. One pixel outside still shows: pull it back in.
flat4_edge:
        cmp ecx, clip_right
        jg flat4_drawn
        cmp ecx, clip_left_less_1
        jl flat4_drawn
        cmp ebx, clip_bottom
        jg flat4_drawn
        cmp ebx, clip_top_less_1
        jl flat4_drawn
        cmp ecx, clip_right
        jl flat4_edge_left
        dec ecx
        jmp flat4_edge_y
flat4_edge_left:
        cmp ecx, clip_left_less_1
        jg flat4_edge_y
        inc ecx
flat4_edge_y:
        cmp ebx, clip_bottom
        jl flat4_edge_top
        dec ebx
        jmp flat4_row
flat4_edge_top:
        cmp ebx, clip_top_less_1
        jg flat4_row
        inc ebx
        jmp flat4_row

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
        mov al, byte ptr [ebx + PATCHED]
        mov ebx, ebp
        sar ebx, 8
        cmp ebx, clip_bottom
        jge flat1_next
        cmp ebx, clip_top
        jl flat1_next
        mov ecx, esi
        sar ecx, 8
        cmp ecx, clip_right
        jge flat1_next
        cmp ecx, clip_left
        jl flat1_next
        ror edx, 10h
flat1_row::
        mov ebx, dword ptr [ebx*4 + PATCHED]
        add ecx, ebx
        plot8 flat1, ecx
flat1_drawn:
        rol edx, 10h
flat1_next:
        add edi, 3
        dec esp
        jne flat1_voxel
        jmp done
draw_part ENDP

; Write this draw's buffers, tables and row steps into the code above.
patch_part PROC PUBLIC
        mov eax, colour_table
        patch 2, tree4_colour, tree1_colour, flat4_colour, flat1_colour
        mov eax, pixel_rows
        patch 3, tree4_row, flat4_row, flat1_row
        mov eax, depth_buffer
        patch 4, tree4_tl_test, tree4_tl_depth, tree1_test, tree1_depth
        patch 4, flat4_tl_test, flat4_tl_depth, flat1_test, flat1_depth
        add eax, 2
        patch 4, tree4_tr_test, tree4_tr_depth, flat4_tr_test, flat4_tr_depth
        add eax, depth_row_step
        add eax, depth_row_step
        patch 4, tree4_br_test, tree4_br_depth, flat4_br_test, flat4_br_depth
        sub eax, 2
        patch 4, tree4_bl_test, tree4_bl_depth, flat4_bl_test, flat4_bl_depth
        mov eax, colour_buffer
        patch 2, tree4_tl_pixel, tree1_pixel, flat4_tl_pixel, flat1_pixel
        inc eax
        patch 2, tree4_tr_pixel, flat4_tr_pixel
        add eax, colour_row_step
        patch 2, tree4_br_pixel, flat4_br_pixel
        dec eax
        patch 2, tree4_bl_pixel, flat4_bl_pixel
        ret
patch_part ENDP

_SELFMOD ENDS
