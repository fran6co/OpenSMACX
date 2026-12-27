; CAVIAR_SHADOW_CONTAINED.ASM - draw the shadow of a part, fully on screen.
; See CAVIAR_SELFMOD.INC for the registers and the voxel stream.

        .386
        .model flat
        option casemap:none
        include caviar_selfmod.inc

; Stack arguments, with four registers saved.
arg_x       EQU <dword ptr [esp + 14h]>
arg_y       EQU <dword ptr [esp + 18h]>
arg_count   EQU <dword ptr [esp + 1ch]>      ; voxels of a flat run
arg_stream  EQU <dword ptr [esp + 20h]>
arg_flags   EQU <dword ptr [esp + 24h]>      ; TREE, DROP_LAST, ONE_PIXEL

_SELFMOD SEGMENT PARA PUBLIC 'CODE'

; ORIGINAL: 0x00666FD0 sub_666fd0 0x00666FD0-0x0066731C BYTE_EXACT
; RECOVERY_BINDING: v1 {"evidence": ["pinned:terranx_original.exe:01901cbf7196b0c5d0df9540a029520f5df8fd9a6b343deef8b5663872805fcf", "build/recovery/caviar-owner-refresh-oct6/shadow-666fd0-boundary-evidence.md:217-reachable-instructions-831-bytes-13-padding-bytes", "source:src/caviar_raster_kernels.inc:caviar_shadow_kernel_candidate", "docs/recovery/ida9-functions.csv:neighbor-shared-helper-0x0066731C-0x00667375"], "reason": "Recover the contained-shadow callback on the genuine Caviar render record; local wrapper name is descriptive, not an original decorated symbol. Pinned reachable CFG and eight relocated dispatch pointers establish the entry; terminal branch ends exactly where the independently catalogued setup helper begins. Shared source kernel implements the callback, with x87 exceptional and allocation/lifetime fidelity still unresolved."}
; symbol    ?caviar_shadow_contained@@YAXHHIPBEH@Z
?caviar_shadow_contained@@YAXHHIPBEH@Z PROC PUBLIC
        push ebp
        push esi
        push edi
        push ebx
        mov saved_esp, esp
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
        rotate_shadow_offset
        jmp tree1_voxel
        ALIGN 16
tree1_voxel:
        add esi, dword ptr [ebx*2 + delta_x]
        mov ecx, esi
        add ebp, dword ptr [ebx*2 + delta_y]
        sar ecx, 8
        mov eax, ebp
        sar eax, 8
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
        and eax, 0F8h
        add esi, dword ptr [eax*2 + delta_x]
        and ebx, 7FFh
        add ebp, dword ptr [eax*2 + delta_y]
        mov ebx, ebp
        sar ebx, 8
        mov ecx, esi
        sar ecx, 8
flat1_row::
        mov ebx, dword ptr [ebx*4 + PATCHED]
        add ecx, ebx
flat1_pixel::
        mov byte ptr [ecx + PATCHED], dl
        add edi, 3
        dec esp
        jne flat1_voxel
        jmp done
?caviar_shadow_contained@@YAXHHIPBEH@Z ENDP

; Write this draw's buffer, table and row step into the code above.
; ORIGINAL: 0x0066731C sub_66731c 0x0066731C-0x00667375 BYTE_EXACT
; RECOVERY_BINDING: v1 {"evidence": ["pinned:terranx_original.exe:01901cbf7196b0c5d0df9540a029520f5df8fd9a6b343deef8b5663872805fcf", "pinned:jmp 0x0066731C at 0x0063AEEF, 0x0063AF0F, 0x0063AF2F and 0x0063AF4F ends each stub's own 0x14-byte span", "ida94-chunks.csv:0x0066731C-0x00667375 is catalogued as a chunk of each of 0x0063AEE0, 0x0063AF00, 0x0063AF20 and 0x0063AF40", "source:src/caviar/caviar_shadow_clipped.asm:sub_666f68 is the sibling patcher mapped on its own"], "reason": "The IDA-era seed attached the contained-shadow patcher 0x0066731C-0x00667375 as a function chunk of all four setup stubs; each stub ends in its own jmp to 0x0066731C, a separate routine closing the 0x00666FD0-0x00667375 _SELFMOD contribution, like its sibling patcher sub_666f68 in the clipped module."}
; symbol    ?caviar_shadow_contained_patch@@YAXXZ
?caviar_shadow_contained_patch@@YAXXZ PROC PUBLIC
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
?caviar_shadow_contained_patch@@YAXXZ ENDP

_SELFMOD ENDS

        END
