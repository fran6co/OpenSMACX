; uV decoder output kernels. The palette and three pixel routines form
; a single unaligned run immediately after the /G6 decoder.
        .386
        .model flat
        option casemap:none

_TEXT SEGMENT DWORD PUBLIC 'CODE'

; ORIGINAL: 0x005D4240 sub_5d4240 0x005D4240-0x005D427C FILE BYTE_EXACT
; RECOVERY_BINDING: v1 {"evidence": ["pinned:terranx_original.exe:01901cbf7196b0c5d0df9540a029520f5df8fd9a6b343deef8b5663872805fcf:0x005D4240-0x005D427C: complete60-byte listing performs cli, selects DAC index0, writes256 RGB triplets from four-byte-spaced input, then sti", "build/recovery/palette-intrinsic-control-oct6.cpp: VC6 pragma intrinsic control has no unresolved helpers and emits physical cli/out/sti; it does not execute privileged I/O", "src/general.h: existing free __cdecl sub_5d4240(unsigned char*) declaration; source preserves that ABI rather than fabricating a Palette receiver or caller", "src/general.cpp: existing DOS/conio includes were specifically retained for this hardware routine"], "reason": "Own the original VGA DAC operation in the existing general hardware-helper TU. Preserve index selection, 256 four-byte-stride RGB conversions, output order and interrupt enable; retain the original full span/history while explicitly leaving pushad/popad volatile-register restoration as a native exactness obligation. No hardware port access is run by the host control."}
; symbol    ?media_set_vga_palette@@YAXPAE@Z
; Hand-written assembly routine: pushad/cli/out to the VGA DAC/sti/popad/leave.
?media_set_vga_palette@@YAXPAE@Z PROC PUBLIC
        push ebp
        mov ebp, esp
        push esi
        push edi
        pushad
        cli
        mov ebx, [ebp + 8]
        xor eax, eax
        mov edx, 3c8h
        out dx, al
        mov edx, 3c9h
        mov ecx, 100h
    dac_loop:
        mov al, [ebx]
        shr al, 2
        out dx, al
        mov al, [ebx + 1]
        shr al, 2
        out dx, al
        mov al, [ebx + 2]
        shr al, 2
        out dx, al
        add ebx, 4
        dec ecx
        jne dac_loop
        sti
        popad
        pop edi
        pop esi
        leave
        ret
?media_set_vga_palette@@YAXPAE@Z ENDP

; ORIGINAL: 0x005D427C sub_5d427c 0x005D427C-0x005D439F FILE BYTE_EXACT
; symbol    _media_refpack_decode
; TRIED: entry uses pushal/popal (all eight registers saved and restored) around the whole body with cld and only rep movsb/ rep movsd inside, which VC6 never emits for ordinary compiled C++ - this is very likely inline assembly in the original source, which the rules here bar reproducing. Transcribed Ghidra's decompilation (already a faithful read of the byte stream) into plain C++ instead: a byte-oriented decoder that walks a control word one bit at a time, alternating literal dword/byte copies from the source with back-reference copies from already-written output, matching an LZ-style unpacker. No `__asm`; this compiles but will not reach the original's register-saving shape.
; size      291 bytes
; callers   1   call targets   0
; kind      game
; flags     frame;hidden;sp_ready;purged_ok
; calls     (none)
; Hand-written asm (EA uV decoder module): pushad/popad + leave, cld/rep movsb.
_media_refpack_decode PROC PUBLIC
        push ebp
        mov ebp, esp
        add esp, -4
        push esi
        push edi
        pushad
        cld
        mov ecx, dword ptr [ebp + 10h]
        mov ebx, dword ptr [ebp + 8]
        mov edi, dword ptr [ebp + 0ch]
        mov dword ptr [ebp - 4], 0
        or ebx, ebx
        je m5d427c_5d4352
        mov ax, word ptr [ebx]
        lea ebx, [ebx + 2]
        and al, 1
        je m5d427c_5d42ab
        lea ebx, [ebx + 3]
m5d427c_5d42ab:
        xor eax, eax
        mov al, byte ptr [ebx]
        shl eax, 10h
        mov ah, byte ptr [ebx + 1]
        mov al, byte ptr [ebx + 2]
        lea ebx, [ebx + 3]
        mov dword ptr [ebp - 4], eax
        cmp ecx, 0
        je m5d427c_5d4352
        xor ecx, ecx
        jmp m5d427c_5d42ee
        nop
m5d427c_5d42cc:
        and ecx, 3
        lea esi, [ebx + 2]
        rep movsb
        mov ebx, esi
        mov ch, dl
        mov cl, dh
        and edx, 1ch
        shr ch, 5
        shr edx, 2
        neg ecx
        lea esi, [edi + ecx - 1]
        lea ecx, [edx + 3]
        rep movsb
m5d427c_5d42ee:
        mov edx, dword ptr [ebx]
        or cl, dl
        jns m5d427c_5d42cc
m5d427c_5d42f4:
        add cl, cl
        js m5d427c_5d4328
        mov cl, dh
        shr ecx, 6
        and ecx, 3
        lea esi, [ebx + 3]
        rep movsb
        mov ebx, esi
        mov ecx, edx
        shr ecx, 10h
        mov ch, dh
        and ch, 3fh
        neg ecx
        lea esi, [edi + ecx - 1]
        and edx, 3fh
        lea ecx, [edx + 4]
        rep movsb
        mov edx, dword ptr [ebx]
        or cl, dl
        jns m5d427c_5d42cc
        jmp m5d427c_5d42f4
        nop
m5d427c_5d4328:
        add cl, cl
        jns m5d427c_5d435c
        cmp dl, 0fch
        jae m5d427c_5d4348
        and edx, 1fh
        lea ecx, [edx + 1]
        lea esi, [ebx + 1]
        rep movsd
        mov ebx, esi
        mov edx, dword ptr [ebx]
        or cl, dl
        jns m5d427c_5d42cc
        jmp m5d427c_5d42f4
        mov eax, eax
m5d427c_5d4348:
        mov ecx, edx
        and ecx, 3
        lea esi, [ebx + 1]
        rep movsb
m5d427c_5d4352:
        mov eax, dword ptr [ebp - 4]
        popad
        pop edi
        pop esi
        leave
        ret
        mov eax, eax
m5d427c_5d435c:
        mov ecx, edx
        and ecx, 3
        lea esi, [ebx + 4]
        rep movsb
        mov ebx, esi
        mov ecx, edx
        and ecx, 10h
        shl ecx, 0ch
        mov eax, edx
        shr eax, 8
        mov cl, ah
        mov ch, al
        neg ecx
        lea esi, [edi + ecx - 1]
        rol edx, 8
        shr dh, 2
        and edx, 3ffh
        lea ecx, [edx + 5]
        rep movsb
        mov edx, dword ptr [ebx]
        or cl, dl
        jns m5d427c_5d42cc
        jmp m5d427c_5d42f4
_media_refpack_decode ENDP

; ORIGINAL: 0x005D439F sub_5d439f 0x005D439F-0x005D4448 FILE BYTE_EXACT
; symbol    _media_unpack_block_indices
; size      169 bytes
; prototype
; callers   1   call targets   0
; kind      game
; flags     hidden;sp_ready;purged_ok
; calls     (none)
; The producer writes unsigned 32-bit index words; the native consumer
; interprets their stored bit patterns as signed indices.
; The old integer-only prototype was a disassembler guess. Callers pass two
; buffers and two counts in four dword stack slots, with no ecx receiver;
; the tail supplies no return value.
; Hand-written asm (EA uV decoder module): saves ecx/edx, shrd.
_media_unpack_block_indices PROC PUBLIC
        push esi
        push edi
        push ebp
        push ebx
        push ecx
        push edx
        mov ebx, 0
        mov ecx, dword ptr [esp + 28h]
        mov edx, dword ptr [esp + 24h]
        mov edi, dword ptr [esp + 1ch]
        mov esi, dword ptr [esp + 20h]
        push ecx
        mov eax, 1
        shl eax, cl
        sub edx, 4
        lea ebp, [eax - 1]
        jl m5d439f_5d441a
m5d439f_5d43ca:
        mov eax, ebx
        mov ecx, ebx
        shr eax, 3
        and ecx, 7
        mov eax, dword ptr [esi + eax]
        shrd eax, eax, cl
        mov ecx, eax
        and ecx, ebp
        mov dword ptr [edi], ecx
        mov ecx, dword ptr [esp]
        shrd eax, eax, cl
        and eax, ebp
        mov dword ptr [edi + 4], eax
        lea eax, [ebx + ecx*2]
        lea ecx, [ebx + ecx*2]
        shr eax, 3
        and ecx, 7
        mov eax, dword ptr [esi + eax]
        shrd eax, eax, cl
        mov ecx, eax
        and ecx, ebp
        mov dword ptr [edi + 8], ecx
        mov ecx, dword ptr [esp]
        shrd eax, eax, cl
        and eax, ebp
        mov dword ptr [edi + 0ch], eax
        add edi, 10h
        sub edx, 4
        lea ebx, [ebx + ecx*4]
        jge m5d439f_5d43ca
m5d439f_5d441a:
        add edx, 3
        jl m5d439f_5d443e
m5d439f_5d441f:
        mov eax, ebx
        mov ecx, ebx
        shr eax, 3
        and ecx, 7
        mov eax, dword ptr [esi + eax]
        shrd eax, eax, cl
        and eax, ebp
        mov dword ptr [edi], eax
        add ebx, dword ptr [esp]
        sub edx, 1
        lea edi, [edi + 4]
        jge m5d439f_5d441f
m5d439f_5d443e:
        add esp, 4
        pop edx
        pop ecx
        pop ebx
        pop ebp
        pop edi
        pop esi
        ret
_media_unpack_block_indices ENDP

; ORIGINAL: 0x005D4448 sub_5d4448 0x005D4448-0x005D44FC FILE BYTE_EXACT
; symbol    _media_compose_motion_frame
; TRIED: byte-exact - `pushal`/`popal` at entry has no C++ spelling (documented wall). Landed the nested do/while-with-goto gather loop structurally instead: 9 stack args, an outer per-run counter reset from a saved [ebp+0x24] and an inner index-table lookup vs a direct 16-byte-stride struct-array fallback.
; size      180 bytes
; prototype
; callers   1   call targets   0
; kind      game
; flags     frame;hidden;sp_ready;purged_ok
; calls     (none)
; The unsigned index allocation is consumed as signed native indices; memcpy
; preserves the original bit patterns and signed comparisons without aligned typed loads.
; Hand-written asm (EA uV decoder module): pushad/popad + leave.
_media_compose_motion_frame PROC PUBLIC
        push ebp
        mov ebp, esp
        add esp, -0ch
        push ebx
        push esi
        push edi
        pushad
        mov eax, dword ptr [ebp + 24h]
        mov dword ptr [ebp - 4], eax
        mov eax, dword ptr [ebp + 1ch]
        mov ebx, dword ptr [ebp + 14h]
        shl ebx, 4
        sub eax, ebx
        mov dword ptr [ebp - 8], eax
        mov eax, dword ptr [ebp + 0ch]
        sub eax, dword ptr [ebp + 10h]
        mov dword ptr [ebp - 0ch], eax
        mov edx, dword ptr [ebp + 20h]
        lea ecx, [edx + edx*2]
        mov esi, dword ptr [ebp + 8]
        mov edi, dword ptr [ebp + 10h]
m5d4448_5d447b:
        mov eax, dword ptr [ebp - 4]
        mov dword ptr [ebp + 24h], eax
        jmp m5d4448_5d4484
        nop
m5d4448_5d4484:
        mov eax, dword ptr [esi]
        add esi, 4
        cmp eax, dword ptr [ebp + 14h]
        jge m5d4448_5d44c2
m5d4448_5d448e:
        mov ebx, dword ptr [ebp + 18h]
        mov ebx, dword ptr [ebx + eax*4]
        add ebx, dword ptr [ebp - 0ch]
        add ebx, edi
        mov eax, dword ptr [ebx]
        mov dword ptr [edi], eax
        mov eax, dword ptr [ebx + edx]
        mov dword ptr [edi + edx], eax
        mov eax, dword ptr [ebx + edx*2]
        mov dword ptr [edi + edx*2], eax
        mov eax, dword ptr [ebx + ecx]
        mov dword ptr [edi + ecx], eax
        add edi, 4
        sub dword ptr [ebp + 24h], 1
        jle m5d4448_5d44ee
        mov eax, dword ptr [esi]
        add esi, 4
        cmp eax, dword ptr [ebp + 14h]
        jl m5d4448_5d448e
m5d4448_5d44c2:
        mov ebx, dword ptr [ebp - 8]
        lea eax, [eax*8]
        lea ebx, [ebx + eax*2]
        mov eax, dword ptr [ebx]
        mov dword ptr [edi], eax
        mov eax, dword ptr [ebx + 4]
        mov dword ptr [edi + edx], eax
        mov eax, dword ptr [ebx + 8]
        mov dword ptr [edi + edx*2], eax
        mov eax, dword ptr [ebx + 0ch]
        mov dword ptr [edi + ecx], eax
        add edi, 4
        sub dword ptr [ebp + 24h], 1
        jg m5d4448_5d4484
m5d4448_5d44ee:
        add edi, ecx
        sub dword ptr [ebp + 28h], 1
        jg m5d4448_5d447b
        popad
        pop edi
        pop esi
        pop ebx
        leave
        ret
_media_compose_motion_frame ENDP

_TEXT ENDS
END
