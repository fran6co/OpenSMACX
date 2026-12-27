; Caviar's hand-written colour fill and scaled sprite blitters.
; The five bodies run consecutively without compiler alignment from
; 0063AF60 through 0063B2CB. They use a 16-bit stack argument load,
; an explicit rotate and alignment tests, and stack-based loop counters.

        .386
        .model flat
        option casemap:none

; The blitters share three zero dwords in initialized data immediately
; following the scene messages. A C++ zero initializer puts them in BSS.
_DATA SEGMENT DWORD PUBLIC 'DATA'
PUBLIC ?CaviarBlitState@@3UCaviarBlitStateCandidate@@A
?CaviarBlitState@@3UCaviarBlitStateCandidate@@A DD 0, 0, 0
_DATA ENDS

dest_row     EQU ?CaviarBlitState@@3UCaviarBlitStateCandidate@@A
source_pitch EQU ?CaviarBlitState@@3UCaviarBlitStateCandidate@@A + 4
dest_pitch   EQU ?CaviarBlitState@@3UCaviarBlitStateCandidate@@A + 8

; The arguments of the four blitters, with four registers saved. The keyed
; pair takes one step for both axes, the remapping pair one for each.
dest_ptr     EQU <dword ptr [esp + 14h]>
source_ptr   EQU <dword ptr [esp + 18h]>
dest_x       EQU <dword ptr [esp + 1ch]>
dest_y       EQU <dword ptr [esp + 20h]>
columns      EQU <dword ptr [esp + 24h]>
rows         EQU <dword ptr [esp + 28h]>        ; counted down in place
step_x       EQU <dword ptr [esp + 2ch]>        ; 16.16
key_source_w EQU <dword ptr [esp + 30h]>
key_dest_w   EQU <dword ptr [esp + 34h]>
key_colour   EQU <[esp + 38h]>
map_step_y   EQU <dword ptr [esp + 30h]>        ; 16.16
map_source_w EQU <dword ptr [esp + 34h]>
map_dest_w   EQU <dword ptr [esp + 38h]>
map_table    EQU <dword ptr [esp + 3ch]>

save_regs MACRO
        push ebx
        push esi
        push edi
        push ebp
ENDM

restore_regs MACRO
        pop ebp
        pop edi
        pop esi
        pop ebx
ENDM

; Leave when the rectangle is empty.
check_size MACRO done
        mov eax, columns
        test eax, eax
        jle done
        mov eax, rows
        test eax, eax
        jle done
ENDM

; Write eax to `count` dwords at ebx.
fill_dwords MACRO count
        offs = 0
        REPT count
        mov dword ptr [ebx + offs], eax
        offs = offs + 4
        ENDM
ENDM

_TEXT SEGMENT DWORD PUBLIC 'CODE'

; Purpose: Fill a destination with a 16-bit colour repeated `count` times. The
;          alignment cascade burns 1 or 2 leading bytes so the bulk runs on
;          dwords, then an unrolled 16/8/4/2/1 remainder.
; ORIGINAL: 0x0063AF60 sub_63af60 0x0063AF60-0x0063B072 FILE BYTE_EXACT
; symbol    ?vox_fill_colour_table@@YAXPAXKK@Z
; LEVER: the fold is spelled on the RAW parameter, `(value << 16) +
;        (value & 0xffff)`, with `+` not `|` - that is what reproduces the
;        image's mov-copy/shl/and/add sequence (an earlier 16-bit pun of the
;        parameter widened back to a 32-bit load and moved the `and` ahead of
;        the copy; similarity 0.534 -> 0.613 on the rewrite).
; LEVER: `_rotr(fill, 1)` gives the image's single `ror eax, 1`; the
;        shift-or spelling `(fill >> 1) | (fill << 31)` compiles to
;        shl/shr/or across two registers.
; TRIED: the image's 16-bit argument load `mov ax, word ptr [esp+0xc]` with
;        its `and eax, 0xffff` DEFERRED to the fold is not reachable from
;        ANSI C++: an `unsigned short` parameter movzx's (prior artifact
;        note), and a pun through the parameter's address widened anyway.
;        MEASURED 2026-09-03 and still not reachable: narrowing the parameter
;        through an `unsigned short` local (`unsigned short v = (unsigned
;        short)value;` then `(v << 16) + v`, the promotion supplying the mask
;        the image's `and eax,0xffff` performs) - const and non-const both -
;        still compiles `mov ecx, dword ptr [esp+8]; and ecx,0xffff`, a FULL
;        dword load with the mask folded in. VC6 narrows the mask, not the
;        load. It did cut the /O2 body 106 -> 102 instructions, so the fold
;        is a shade closer, but the 16-bit load itself stays out of reach.
; TRIED: the odd-path dword loop as a plain `while` and as a guarded
;        `do/while` both drift from the image's shr/je + dec/jne loop - VC6
;        converts the store loop to rep stosd (+ push/pop edi) or lea forms,
;        and the pointer lands in esi rather than the image's ebx.
; Hand-written asm: 16-bit argument load, ror eax,1 and or edx,edx tests (MASM module, unaligned).
?vox_fill_colour_table@@YAXPAXKK@Z PROC PUBLIC
        push ebx
        mov ax, word ptr [esp + 0ch]
        mov ebx, dword ptr [esp + 8]
        mov ecx, dword ptr [esp + 10h]
        mov edx, eax
        shl edx, 10h
        and eax, 0ffffh
        add eax, edx
        test ebx, 1
        je fill_even
        shl ecx, 1
        mov byte ptr [ebx], al
        dec ecx
        inc ebx
        ror eax, 1
        mov edx, 3
        and edx, ecx
        shr ecx, 2
        je fill_odd_word
fill_odd_loop:
        mov dword ptr [ebx], eax
        add ebx, 4
        dec ecx
        jne fill_odd_loop
fill_odd_word:
        test edx, 2
        je fill_odd_byte
        mov word ptr [ebx], ax
        add ebx, 2
fill_odd_byte:
        test edx, 1
        je fill_done
        mov byte ptr [ebx], al
        jmp fill_done
fill_even:
        test ebx, 2
        je fill_aligned
        mov word ptr [ebx], ax
        dec ecx
        add ebx, 2
fill_aligned:
        mov edx, 1
        and edx, ecx
        shr ecx, 1
        je fill_last_word
        sub ecx, 10h
        jl fill_8
fill_16_loop:
        fill_dwords 16
        add ebx, 40h
        sub ecx, 10h
        jge fill_16_loop
fill_8:
        add ecx, 8
        jl fill_4
        fill_dwords 8
        add ebx, 20h
        sub ecx, 8
fill_4:
        add ecx, 4
        jl fill_2
        fill_dwords 4
        add ebx, 10h
        sub ecx, 4
fill_2:
        add ecx, 2
        jl fill_1
        fill_dwords 2
        add ebx, 8
        sub ecx, 2
fill_1:
        inc ecx
        jl fill_last_word
        mov dword ptr [ebx], eax
        add ebx, 4
fill_last_word:
        or edx, edx
        je fill_done
        mov word ptr [ebx], ax
fill_done:
        pop ebx
        ret
?vox_fill_colour_table@@YAXPAXKK@Z ENDP

; Purpose: Blit a 16-bit source rectangle into the scene, skipping the
;          transparent key. The destination is the framebuffer at
;          framebuffer + (dest_y * dest_width + dest_x) * 2, the source is
;          walked with a 16.16 fixed-point step whose whole part indexes the
;          row (source_width*2 bytes per source row) and whose fraction
;          accumulates in a scratch pair. The three .data slots at
;          0x00698B70..0x00698B78 hold the cursor and the two strides, so the
;          next call resumes where this one stopped.
; ORIGINAL: 0x0063B072 sub_63b072 0x0063B072-0x0063B11C FILE BYTE_EXACT
; symbol    _vox_blit_transparent
; size      170 bytes
; callers   0   call targets   0
; kind      game
; flags     sp_ready;purged_ok
; //
; HOMED from src/unrecovered/0063b072.cpp. Its three bindings are the scratch
; slots named from the body's own arithmetic - g_00698b70 is the cursor the
; inner loop stores through and the outer loop advances by the stride in
; g_00698b78, and g_00698b74 is the source row length in bytes (the source
; argument's width, shifted once).
; NAMED 2026-09-04 from the same arithmetic: the per-pixel `if (value !=
;        key) store` is a colour-key blit, and the render record's function
;        slots (vox_size1_aligned_6c and friends) point into this run of
;        code, so this is one of the engine's inner loops.
; TRIED: `unsigned int acc_x` / `unsigned acc_y` are the image's own ecx/edx
;        16.16 accumulators; spelling them `int` emits sar where the image
;        has shr.
; TRIED: 0 of 53 - the image pushes ebx/esi/edi/ebp and keeps the row count,
;        the cursor and both accumulators in them for the whole double loop,
;        while this tree spills the cursor and re-reads the two stride slots
;        per iteration (62 instructions against 53). The callee-save wall
;        again: no spelling - cached stride locals, a cursor advanced without
;        the global, `short` against `unsigned short` for the pixel read -
;        made VC6 dedicate the four registers. /c /O2 /Gy /GR- /GX.
; Return Value: n/a
; Hand-written asm: callee-saved quad push, esp-relative args, dec-memory loop counter (MASM module, unaligned).
_vox_blit_transparent PROC PUBLIC
        save_regs
        check_size blit16_done
        mov esi, source_ptr
        mov edi, dest_ptr
        mov eax, key_source_w
        shl eax, 1
        mov dword ptr [source_pitch], eax
        mov eax, key_dest_w
        shl eax, 1
        mov dword ptr [dest_pitch], eax
        mov eax, dest_y
        imul eax, key_dest_w
        add eax, dest_x
        shl eax, 1
        add edi, eax
        mov dword ptr [dest_row], edi
        xor edx, edx
blit16_row:
        xor ecx, ecx
        mov edi, dword ptr [dest_row]
        mov ebp, columns
blit16_pixel:
        mov ebx, ecx
        shr ebx, 10h
        mov ax, word ptr [esi + ebx*2]
        cmp ax, word ptr key_colour
        je blit16_skip
        mov word ptr [edi], ax
blit16_skip:
        add edi, 2
        add ecx, step_x
        dec ebp
        jne blit16_pixel
        mov eax, dword ptr [dest_pitch]
        add dword ptr [dest_row], eax
        add edx, step_x
        mov eax, edx
        shr eax, 10h
        imul eax, dword ptr [source_pitch]
        add esi, eax
        and edx, 0ffffh
        dec rows
        jne blit16_row
blit16_done:
        restore_regs
        ret
_vox_blit_transparent ENDP

; Purpose: Walk a scaled sprite into a 16-bit destination through a palette:
;          for each destination pixel whose source byte is non-zero, replace
;          the existing pixel with palette[current pixel].
;          The destination cursor and byte stride live in the two shared
;          voxel-blit slots caviar.cpp owns; the cursor is re-read from the
;          slot every row, exactly as the original re-reads it, so anything
;          else writing the slot between rows is seen.
; ORIGINAL: 0x0063B11C sub_63b11c 0x0063B11C-0x0063B1BF FILE BYTE_EXACT
; RECOVERY_BINDING: v1 {"evidence":["pinned:0x0063B11C-0x0063B1BF:four callee-saved pushes then plain RET; after saves stack +0x14/+0x18 are destination/source, +0x1C/+0x20 x/y, +0x24/+0x28 width/height, +0x2C/+0x30 16.16 x/y steps, +0x34/+0x38 source-byte/destination-word pitches, +0x3C palette","pinned:0x0063B11C:nonzero source-byte gate; reads destination word, indexes palette by that word, stores the result","pinned:0x0063B11C:reads/writes 0x00698B70 cursor and 0x00698B78 stride; 0x0063B072 uses the same state words","source:src/caviar.cpp:CaviarBlitStateCandidate and vox_blit_transparent own the typed shared state"],"reason":"Own this standalone global C-ABI 16-bit blitter in the Caviar renderer component based on its stack contract and shared-state effects; leave incoming selector/caller routes unresolved and claim no C++ class or complete caller domain."}
; symbol   _sub_63b11c
; size      163 bytes
; prototype
; callers   0   call targets   0
; kind      game
; flags     sp_ready;purged_ok
; calls     (none)
; Return Value: n/a
; Status: Complete
; Hand-written asm: callee-saved quad push, esp-relative args, dec-memory loop counter (MASM module, unaligned).
_sub_63b11c PROC PUBLIC
        save_regs
        check_size remap16_done
        mov esi, source_ptr
        mov edi, dest_ptr
        mov ebx, map_table
        mov eax, map_dest_w
        shl eax, 1
        mov dword ptr [dest_pitch], eax
        mov eax, dest_y
        imul eax, map_dest_w
        add eax, dest_x
        shl eax, 1
        add edi, eax
        mov dword ptr [dest_row], edi
        xor edx, edx
remap16_row:
        xor ecx, ecx
        mov edi, dword ptr [dest_row]
        mov ebp, columns
remap16_pixel:
        mov eax, ecx
        shr eax, 10h
        cmp byte ptr [esi + eax], 0
        je remap16_skip
        mov ax, word ptr [edi]
        mov ax, word ptr [ebx + eax*2]
        mov word ptr [edi], ax
remap16_skip:
        add edi, 2
        add ecx, step_x
        dec ebp
        jne remap16_pixel
        mov eax, dword ptr [dest_pitch]
        add dword ptr [dest_row], eax
        add edx, map_step_y
        mov eax, edx
        shr eax, 10h
        imul eax, map_source_w
        add esi, eax
        and edx, 0ffffh
        dec rows
        jne remap16_row
remap16_done:
        restore_regs
        ret
_sub_63b11c ENDP

; Purpose: Walk a scaled sprite into an 8-bit destination, skipping the one
;          transparent source byte value.
;          The same shared cursor slot carries the destination pointer, and
;          is re-read every row like its 16-bit sibling above.
; ORIGINAL: 0x0063B1BF sub_63b1bf 0x0063B1BF-0x0063B241 FILE BYTE_EXACT
; RECOVERY_BINDING: v1 {"evidence":["pinned:0x0063B1BF-0x0063B241:four callee-saved pushes then plain RET; after saves stack +0x14/+0x18 are destination/source, +0x1C/+0x20 x/y, +0x24/+0x28 width/height, +0x2C fixed-point step, +0x30/+0x34 source/destination byte pitches, +0x38 transparent byte","pinned:0x0063B1BF:loads source byte, preserves destination for transparent matches, otherwise stores the source byte","pinned:0x0063B1BF:reads/writes 0x00698B70 cursor; sibling 0x0063B072 initializes and consumes the same cursor state","source:src/caviar.cpp:CaviarBlitStateCandidate and vox_blit_transparent own the typed shared state"],"reason":"Own this standalone global C-ABI 8-bit keyed blitter in the Caviar renderer component based on its stack contract and shared-state effects; leave incoming selector/caller routes unresolved and claim no C++ class or complete caller domain."}
; symbol   _sub_63b1bf
; size      130 bytes
; prototype
; callers   0   call targets   0
; kind      game
; flags     sp_ready;purged_ok
; calls     (none)
; Return Value: n/a
; Status: Complete
; Hand-written asm: callee-saved quad push, esp-relative args, dec-memory loop counter (MASM module, unaligned).
_sub_63b1bf PROC PUBLIC
        save_regs
        check_size blit8_done
        mov esi, source_ptr
        mov edi, dest_ptr
        mov eax, dest_y
        imul eax, key_dest_w
        add eax, dest_x
        add edi, eax
        mov dword ptr [dest_row], edi
        xor edx, edx
blit8_row:
        xor ecx, ecx
        mov edi, dword ptr [dest_row]
        mov ebp, columns
blit8_pixel:
        mov ebx, ecx
        shr ebx, 10h
        mov al, byte ptr [esi + ebx]
        cmp al, byte ptr key_colour
        je blit8_skip
        mov byte ptr [edi], al
blit8_skip:
        inc edi
        add ecx, step_x
        dec ebp
        jne blit8_pixel
        mov eax, key_dest_w
        add dword ptr [dest_row], eax
        add edx, step_x
        mov eax, edx
        shr eax, 10h
        imul eax, key_source_w
        add esi, eax
        and edx, 0ffffh
        dec rows
        jne blit8_row
blit8_done:
        restore_regs
        ret
_sub_63b1bf ENDP

; Purpose: Walk a scaled sprite into an 8-bit destination through a shading
;          table: each non-zero source byte replaces the destination byte
;          with table[destination byte].
; ORIGINAL: 0x0063B241 sub_63b241 0x0063B241-0x0063B2CB FILE BYTE_EXACT
; RECOVERY_BINDING: v1 {"evidence":["pinned:0x0063B241-0x0063B2CB:four callee-saved pushes then plain RET; after saves stack +0x14/+0x18 are destination/source, +0x1C/+0x20 x/y, +0x24/+0x28 width/height, +0x2C/+0x30 16.16 x/y steps, +0x34/+0x38 source/destination byte pitches, +0x3C lookup table","pinned:0x0063B241:nonzero source-byte gate; reads destination byte, indexes table by that byte, stores the result","pinned:0x0063B241:reads/writes 0x00698B70 cursor; 0x0063B072 initializes and consumes the cursor and pitch words","source:src/caviar.cpp:CaviarBlitStateCandidate and vox_blit_transparent own the typed shared state"],"reason":"Own this standalone global C-ABI 8-bit table blitter in the Caviar renderer component based on its stack contract and shared-state effects; leave incoming selector/caller routes unresolved and claim no C++ class or complete caller domain."}
; symbol   _sub_63b241
; size      138 bytes
; prototype
; callers   0   call targets   0
; kind      game
; flags     sp_ready;purged_ok
; calls     (none)
; Return Value: n/a
; Status: Complete
; Hand-written asm: callee-saved quad push, esp-relative args, dec-memory loop counter (MASM module, unaligned).
_sub_63b241 PROC PUBLIC
        save_regs
        check_size remap8_done
        mov esi, source_ptr
        mov edi, dest_ptr
        mov ebx, map_table
        mov eax, dest_y
        imul eax, map_dest_w
        add eax, dest_x
        add edi, eax
        mov dword ptr [dest_row], edi
        xor edx, edx
remap8_row:
        xor ecx, ecx
        mov edi, dword ptr [dest_row]
        mov ebp, columns
remap8_pixel:
        mov eax, ecx
        shr eax, 10h
        cmp byte ptr [esi + eax], 0
        je remap8_skip
        xor eax, eax
        mov al, byte ptr [edi]
        mov al, byte ptr [ebx + eax]
        mov byte ptr [edi], al
remap8_skip:
        inc edi
        add ecx, step_x
        dec ebp
        jne remap8_pixel
        mov eax, map_dest_w
        add dword ptr [dest_row], eax
        add edx, map_step_y
        mov eax, edx
        shr eax, 10h
        imul eax, map_source_w
        add esi, eax
        and edx, 0ffffh
        dec rows
        jne remap8_row
remap8_done:
        restore_regs
        ret
_sub_63b241 ENDP

_TEXT ENDS
END
