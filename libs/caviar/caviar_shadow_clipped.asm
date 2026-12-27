; CAVIAR_SHADOW_CLIPPED.ASM - draw the shadow of a part, clipped to a rectangle.
; See CAVIAR_SELFMOD.INC for the registers and the voxel stream.

        .386
        .model flat
        option casemap:none
        include caviar_selfmod.inc

; Stack arguments, with four registers saved.
arg_x       EQU <dword ptr [esp + 14h]>
arg_y       EQU <dword ptr [esp + 18h]>
arg_rect    EQU <dword ptr [esp + 1ch]>      ; left, top, right, bottom
arg_count   EQU <dword ptr [esp + 20h]>      ; voxels of a flat run
arg_stream  EQU <dword ptr [esp + 24h]>
arg_flags   EQU <dword ptr [esp + 28h]>      ; TREE, DROP_LAST, ONE_PIXEL

_SELFMOD SEGMENT PARA PUBLIC 'CODE'

; ORIGINAL: 0x00666A80 sub_666a80 0x00666A80-0x00666F68 BYTE_EXACT
; symbol    ?caviar_shadow_clipped@@YAXHHPBHIPBEH@Z
; kind      game
?caviar_shadow_clipped@@YAXHHPBHIPBEH@Z PROC PUBLIC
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
        mov edi, arg_stream
        mov eax, arg_flags
        mov dl, shadow_colour
        test eax, TREE
        je flat_run
        mov origin_x, esi
        mov origin_y, ebp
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
        rotate_shadow_offset
        jmp tree4_voxel
        ALIGN 16
tree4_first:
        add edi, NODE_SIZE
tree4_voxel:
        add esi, dword ptr [ebx*2 + delta_x]
        mov ecx, esi
        add ebp, dword ptr [ebx*2 + delta_y]
        sar ecx, 8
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
        mov bl, byte ptr [edi]
        add edi, 3
        and ebx, 0F8h
tree4_tl_pixel::
        mov byte ptr [ecx + PATCHED], dl
tree4_tr_pixel::
        mov byte ptr [ecx + PATCHED], dl
tree4_bl_pixel::
        mov byte ptr [ecx + PATCHED], dl
tree4_br_pixel::
        mov byte ptr [ecx + PATCHED], dl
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
        rotate_shadow_offset
        jmp tree1_voxel
        ALIGN 16
tree1_voxel:
        add esi, dword ptr [ebx*2 + delta_x]
        mov ecx, esi
        add ebp, dword ptr [ebx*2 + delta_y]
        sar ecx, 8
        cmp ecx, clip_left
        jl tree1_outside
        cmp ecx, clip_right
        jg tree1_outside
        mov eax, ebp
        sar eax, 8
        cmp eax, clip_top
        jl tree1_outside
        cmp eax, clip_bottom
        jg tree1_outside
tree1_row::
        add ecx, dword ptr [eax*4 + PATCHED]
        mov bl, byte ptr [edi]
        add edi, 3
        and ebx, 0F8h
tree1_pixel::
        mov byte ptr [ecx + PATCHED], dl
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
        and eax, 0F8h
        add esi, dword ptr [eax*2 + delta_x]
        add ebp, dword ptr [eax*2 + delta_y]
        mov ecx, esi
        and ecx, 0FFFFFF00h
        sar ecx, 8
        mov ebx, ebp
        sar ebx, 8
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
flat4_tl_pixel::
        mov byte ptr [ecx + PATCHED], dl
flat4_tr_pixel::
        mov byte ptr [ecx + PATCHED], dl
flat4_bl_pixel::
        mov byte ptr [ecx + PATCHED], dl
flat4_br_pixel::
        mov byte ptr [ecx + PATCHED], dl
flat4_next:
        add edi, 3
        dec esp
        jne flat4_voxel
        jmp done
; Off the edge. One pixel outside still shows: pull it back in.
flat4_edge:
        cmp ecx, clip_right
        jg flat4_next
        cmp ecx, clip_left_less_1
        jl flat4_next
        cmp ebx, clip_bottom
        jg flat4_next
        cmp ebx, clip_top_less_1
        jl flat4_next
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
        and eax, 0F8h
        add esi, dword ptr [eax*2 + delta_x]
        and ebx, 7FFh
        add ebp, dword ptr [eax*2 + delta_y]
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
flat1_row::
        mov ebx, dword ptr [ebx*4 + PATCHED]
        add ecx, ebx
flat1_pixel::
        mov byte ptr [ecx + PATCHED], dl
flat1_next:
        add edi, 3
        dec esp
        jne flat1_voxel
        jmp done
?caviar_shadow_clipped@@YAXHHPBHIPBEH@Z ENDP

; Write this draw's buffer, table and row step into the code above.
; kind      game
; ORIGINAL: 0x00666F68 sub_666f68 0x00666F68-0x00666FC1 BYTE_EXACT
; RECOVERY_BINDING: v1 {"evidence": ["pinned:terranx_original.exe:01901cbf7196b0c5d0df9540a029520f5df8fd9a6b343deef8b5663872805fcf", "source:src/caviar.cpp:vox_draw_scene copies descriptor slots 0/1/2, 3/4/5 and active ramp/palette before setup callback", "source:src/caviar.h:VoxRenderRecord::ramp_a_ptr_ is the per-record depth-row pointer table", "source:src/caviar_raster_kernels.inc:typed setup stages bind record depth rows, part inputs/output lanes, and shadow destination", "build/recovery/next-game-coverage-oct5/caviar-kernel-closure-oct6.md:original four setup call orders", "docs/recovery/ida9-functions.csv:shared helper 0x0066731C-0x00667375 remains a separate retained span on setup callback records"], "reason": "Replace this EXCLUDED S2d immediate-patch helper with a mapped typed setup operation. The four public setup callbacks preserve the pinned helper order; no executable-page writes are retained."}
; symbol    ?caviar_shadow_clipped_patch@@YAXXZ
?caviar_shadow_clipped_patch@@YAXXZ PROC PUBLIC
        mov eax, pixel_rows
        patch 3, tree1_row, tree4_row, flat1_row, flat4_row
        mov eax, shadow_buffer
        patch 2, tree1_pixel, tree4_tl_pixel, flat1_pixel, flat4_tl_pixel
        inc eax
        patch 2, tree4_tr_pixel, flat4_tr_pixel
        add eax, shadow_row_step
        patch 2, tree4_br_pixel, flat4_br_pixel
        dec eax
        patch 2, tree4_bl_pixel, flat4_bl_pixel
        ret
?caviar_shadow_clipped_patch@@YAXXZ ENDP

_SELFMOD ENDS

        END
