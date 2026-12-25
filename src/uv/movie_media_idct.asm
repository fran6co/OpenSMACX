; uV coefficient reader and IDCT kernels. Internal calls pass live registers.
        .386
        .387
        .model flat
        option casemap:none

EXTERNDEF ?movie_media_conversion_tables@@3UMediaConversionTableStorage@@A:BYTE
EXTERNDEF ?movie_media_decoder_tables@@3UMediaDecoderTableStorage@@A:BYTE
EXTERNDEF ?movie_media_frame_bit_accumulator@@3IA:BYTE
EXTERNDEF ?movie_media_frame_bit_count@@3HA:BYTE
EXTERNDEF ?movie_media_frame_bit_cursor@@3PBEB:BYTE

$IDCT SEGMENT DWORD PUBLIC 'DATA'
PUBLIC ?movie_media_idct_storage@@3UMediaDecoderIdctStorage@@A
?movie_media_idct_storage@@3UMediaDecoderIdctStorage@@A LABEL BYTE
        DD 0, 0                 ; output pitch and current destination
        DD 4 DUP(0)             ; floating-point scratch
        DD 05A82799Ah           ; round(2^31 / sqrt(2))
        REAL4 0.541196100146197, 1.3065629648763766, 0.3826834323650898
        REAL4 6755399441055744.0
        DD 72 DUP(0)            ; butterfly intermediates
$IDCT ENDS

_TEXT SEGMENT DWORD PUBLIC 'CODE'

; ORIGINAL: 0x005CE85C sub_5ce85c 0x005CE85C-0x005CEA09 FILE BYTE_EXACT
; RECOVERY_BINDING: v1 {"evidence": ["recovery/tasks/movie-decoder-owner-oct5.json", "pinned caller/body and shared-storage review; fresh VC6 public symbol", "Keep the semantic C++ name; body state is explicitly passed and uses the shared typed tables/bit-state owners. Do not copy executable bytes, use original-address calls, or treat a provisional owner name as native mangling."], "reason": "Faithful semantic media decoder owner recovery with normalized custom-register helper interfaces. Original identities, spans and historical findings retained; no matching, runtime or game acceptance granted."}
; symbol    ?decode_coefficients@movie_decoder_huffman@@YAHXZ
; TRIED: MISMATCH #1 push/mov - the bit-reader state (accumulator, bits-available count, word cursor) that the original keeps in esi/edi/ebp for the whole function is modelled as ordinary locals written back once at the shared epilogue and at the single early-return branch; entry-frame shape differs first.
; Hand-written assembly in the original: it saves ECX/EDX alongside the
; callee-saved registers (VC6 never does) and keeps the reader cursor,
; accumulator and bit count in ESI/EDI/EBP for the whole walk. It works on
; the shared movie_media_decoder_tables reader/tables directly and ignores
; no argument (the six-block caller 0x005D2E70 pushes none).
; Offsets: +0x0 decoded words (DC at +0, AC from +4), +0x200 coefficient
; byte offsets, +0x300 primary, +0xB00/+0xF00 secondary tables, +0x1400
; scale words; the movie_media_frame_bit_cursor/_accumulator/_count globals
; hold the reader.
?decode_coefficients@movie_decoder_huffman@@YAHXZ PROC PUBLIC
        push ebx
    push ecx
    push edx
    push esi
    push edi
    push ebp
    mov esi, dword ptr [?movie_media_frame_bit_cursor@@3PBEB]
    mov edi, dword ptr [?movie_media_frame_bit_accumulator@@3IA]
    mov ebp, dword ptr [?movie_media_frame_bit_count@@3HA]
    mov eax, edi
    sar eax, 18h
    mov ebx, offset ?movie_media_decoder_tables@@3UMediaDecoderTableStorage@@A + 4
    imul dword ptr [?movie_media_decoder_tables@@3UMediaDecoderTableStorage@@A + 1400h]
    mov dword ptr [?movie_media_decoder_tables@@3UMediaDecoderTableStorage@@A], eax
    xor eax, eax
    shl edi, 8
    sub ebp, 8
    cmp ebp, 10h
    jge dc_cleared
    mov ax, word ptr [esi]
    mov ecx, 10h
    sub ecx, ebp
    add esi, 2
    shl eax, cl
    or edi, eax
    add ebp, 10h
  dc_cleared:
    xor eax, eax
    mov ecx, 7
  dc_clear_loop:
    mov dword ptr [ebx], eax
    mov dword ptr [ebx + 4], eax
    mov dword ptr [ebx + 8], eax
    mov dword ptr [ebx + 0ch], eax
    mov dword ptr [ebx + 10h], eax
    mov dword ptr [ebx + 14h], eax
    mov dword ptr [ebx + 18h], eax
    mov dword ptr [ebx + 1ch], eax
    mov dword ptr [ebx + 20h], eax
    add ebx, 24h
    dec ecx
    jne dc_clear_loop
    mov ebx, 1
  dc_next_symbol:
    mov eax, edi
    shr eax, 17h
    mov edx, dword ptr [?movie_media_decoder_tables@@3UMediaDecoderTableStorage@@A + 300h + eax*4]
    xor eax, eax
    cmp dl, 9
    jle dc_store
    cmp dl, 20h
    jae dc_long_class
    cmp dl, 10h
    jae dc_secondary_b
    shl edi, 9
    sub ebp, 9
    cmp ebp, 10h
    jge dc_secondary_a_ready
    mov ax, word ptr [esi]
    mov ecx, 10h
    sub ecx, ebp
    add esi, 2
    shl eax, cl
    or edi, eax
    add ebp, 10h
  dc_secondary_a_ready:
    mov eax, edi
    shr eax, 18h
    mov edx, dword ptr [?movie_media_decoder_tables@@3UMediaDecoderTableStorage@@A + 0b00h + eax*4]
    jmp dc_store
  dc_secondary_b:
    shl edi, 6
    sub ebp, 6
    cmp ebp, 10h
    jge dc_secondary_b_ready
    mov ax, word ptr [esi]
    mov ecx, 10h
    sub ecx, ebp
    add esi, 2
    shl eax, cl
    or edi, eax
    add ebp, 10h
  dc_secondary_b_ready:
    mov eax, edi
    shr eax, 18h
    mov edx, dword ptr [?movie_media_decoder_tables@@3UMediaDecoderTableStorage@@A + 0f00h + eax*4]
    jmp dc_store
  dc_long_class:
    cmp dl, 30h
    jae dc_terminal
    shl edi, 6
    sub ebp, 6
    cmp ebp, 10h
    jge dc_escape_ready
    mov ax, word ptr [esi]
    mov ecx, 10h
    sub ecx, ebp
    add esi, 2
    shl eax, cl
    or edi, eax
    add ebp, 10h
  dc_escape_ready:
    mov edx, edi
    and edx, 0ffff0000h
    or edx, 10h
    jmp dc_store
  dc_terminal:
    shl edi, 2
    sub ebp, 2
    cmp ebp, 10h
    jge dc_done
    mov ax, word ptr [esi]
    mov ecx, 10h
    sub ecx, ebp
    add esi, 2
    shl eax, cl
    or edi, eax
    add ebp, 10h
    jmp dc_done
  dc_store:
    mov eax, edx
    xor ecx, ecx
    shr eax, 10h
    mov cl, dl
    and eax, 3fh
    sub ebp, ecx
    add ebx, eax
    xor eax, eax
    shl edi, cl
    cmp ebp, 10h
    jge dc_store_ready
    mov ax, word ptr [esi]
    mov ecx, 10h
    sub ecx, ebp
    add esi, 2
    shl eax, cl
    or edi, eax
    add ebp, 10h
  dc_store_ready:
    mov ecx, dword ptr [?movie_media_decoder_tables@@3UMediaDecoderTableStorage@@A + 200h + ebx*4]
    mov eax, edx
    sar eax, 16h
    inc ebx
    imul dword ptr [?movie_media_decoder_tables@@3UMediaDecoderTableStorage@@A + 1400h + ecx]
    mov dword ptr [?movie_media_decoder_tables@@3UMediaDecoderTableStorage@@A + ecx], eax
    jmp dc_next_symbol
  dc_done:
    mov dword ptr [?movie_media_frame_bit_cursor@@3PBEB], esi
    mov dword ptr [?movie_media_frame_bit_accumulator@@3IA], edi
    mov dword ptr [?movie_media_frame_bit_count@@3HA], ebp
    mov eax, ebx
    pop ebp
    pop edi
    pop esi
    pop edx
    pop ecx
    pop ebx
    ret
?decode_coefficients@movie_decoder_huffman@@YAHXZ ENDP

; ORIGINAL: 0x005CEA09 sub_5cea09 0x005CEA09-0x005CEB12 FILE BYTE_EXACT
; RECOVERY_BINDING: v1 {"evidence": ["recovery/tasks/movie-decoder-owner-oct5.json", "pinned caller/body and shared-storage review; fresh VC6 public symbol", "Preserve the 16-call source-row and output-pitch progression while calling the mapped C++ 5CEB12 implementation for every row; do not inline a second lookup algorithm."], "reason": "Faithful semantic media decoder owner recovery with normalized custom-register helper interfaces. Original identities, spans and historical findings retained; no matching, runtime or game acceptance granted."}
; symbol    ?media_write_macroblock_8@@YAXPBE0PAEH@Z
; TRIED: byte-exactness is not reachable in standard C++ here - the 16 calls to media_write_row_pair_8() take NO explicit arguments; the original threads state between them entirely through the callee-saved registers esi/edi/ebp (incremented by 0x40/ 0x20/a caller-stack value between calls), which is a register-level calling convention no C++ source can express without __asm (forbidden). Landed as 16 unrolled calls with `void` return (the disassembly never sets eax before `ret`, contradicting the `int` in the given contract head) and the 4 IDA-guessed int parameters, unused since nothing in valid C++ can route them into esi/edi/ebp for the callee.
; Hand-written asm (EA uV decoder module): saves ecx/edx, passes esi/edi/ebp to a register-convention callee.
?media_write_macroblock_8@@YAXPBE0PAEH@Z PROC PUBLIC
        push ebx
        push ecx
        push edx
        push esi
        push edi
        push ebp
        mov esi, dword ptr [esp + 1ch]
        mov edi, dword ptr [esp + 20h]
        mov ebp, dword ptr [esp + 24h]
        xor ecx, ecx
        xor edx, edx
        call ?media_write_row_pair_8@@YAHPBE0PAI@Z
        mov eax, dword ptr [esp + 28h]
        add esi, 40h
        add ebp, eax
        call ?media_write_row_pair_8@@YAHPBE0PAI@Z
        mov eax, dword ptr [esp + 28h]
        add esi, 40h
        add edi, 20h
        add ebp, eax
        call ?media_write_row_pair_8@@YAHPBE0PAI@Z
        mov eax, dword ptr [esp + 28h]
        add esi, 40h
        add ebp, eax
        call ?media_write_row_pair_8@@YAHPBE0PAI@Z
        mov eax, dword ptr [esp + 28h]
        add esi, 40h
        add edi, 20h
        add ebp, eax
        call ?media_write_row_pair_8@@YAHPBE0PAI@Z
        mov eax, dword ptr [esp + 28h]
        add esi, 40h
        add ebp, eax
        call ?media_write_row_pair_8@@YAHPBE0PAI@Z
        mov eax, dword ptr [esp + 28h]
        add esi, 40h
        add edi, 20h
        add ebp, eax
        call ?media_write_row_pair_8@@YAHPBE0PAI@Z
        mov eax, dword ptr [esp + 28h]
        add esi, 40h
        add ebp, eax
        call ?media_write_row_pair_8@@YAHPBE0PAI@Z
        mov eax, dword ptr [esp + 28h]
        add esi, 40h
        add edi, 20h
        add ebp, eax
        call ?media_write_row_pair_8@@YAHPBE0PAI@Z
        mov eax, dword ptr [esp + 28h]
        add esi, 40h
        add ebp, eax
        call ?media_write_row_pair_8@@YAHPBE0PAI@Z
        mov eax, dword ptr [esp + 28h]
        add esi, 40h
        add edi, 20h
        add ebp, eax
        call ?media_write_row_pair_8@@YAHPBE0PAI@Z
        mov eax, dword ptr [esp + 28h]
        add esi, 40h
        add ebp, eax
        call ?media_write_row_pair_8@@YAHPBE0PAI@Z
        mov eax, dword ptr [esp + 28h]
        add esi, 40h
        add edi, 20h
        add ebp, eax
        call ?media_write_row_pair_8@@YAHPBE0PAI@Z
        mov eax, dword ptr [esp + 28h]
        add esi, 40h
        add ebp, eax
        call ?media_write_row_pair_8@@YAHPBE0PAI@Z
        mov eax, dword ptr [esp + 28h]
        add esi, 40h
        add edi, 20h
        add ebp, eax
        call ?media_write_row_pair_8@@YAHPBE0PAI@Z
        mov eax, dword ptr [esp + 28h]
        add esi, 40h
        add ebp, eax
        call ?media_write_row_pair_8@@YAHPBE0PAI@Z
        pop ebp
        pop edi
        pop esi
        pop edx
        pop ecx
        pop ebx
        ret
?media_write_macroblock_8@@YAXPBE0PAEH@Z ENDP

; ORIGINAL: 0x005CEB12 sub_5ceb12 0x005CEB12-0x005CED1D FILE BYTE_EXACT
; symbol    ?media_write_row_pair_8@@YAHPBE0PAI@Z
; TRIED: no C-callable convention passes 3 pointers in esi/edi/ebp with zero prologue and no stack args - the original has no `push ebp`/frame at all and even leaves ecx/edx's high 24 bits as whatever the caller left them (Ghidra's CONCAT31 "uVar1/uVar2" tracking), which only a hand-written leaf/tail-continuation does. Landed as a real 3-pointer function reproducing the LUT-pack arithmetic; first divergence is the (unavoidable) prologue itself.
; working copy - scaffold materialised by --work
; size      523 bytes
; prototype
; callers   1   call targets   0
; kind      game
; flags     hidden;sp_ready;purged_ok
; calls     (none)


; Hand-written asm (EA uV decoder module): no prologue, esi/edi/ebp register inputs.
; Hand-written asm: no prologue, esi/edi/ebp register inputs, and eight stores
; spelled [ebp*1+disp32] (89 04 2D), the form the original assembler emitted.
?media_write_row_pair_8@@YAHPBE0PAI@Z PROC PUBLIC
        xor ebx, ebx
        xor eax, eax
        mov al, byte ptr [esi + 2]
        mov bl, byte ptr [edi + 2]
        mov cl, byte ptr [esi + 6]
        mov dl, byte ptr [edi + 102h]
        mov al, byte ptr [eax + ?movie_media_conversion_tables@@3UMediaConversionTableStorage@@A + 70ch]
        mov bl, byte ptr [ebx + ?movie_media_conversion_tables@@3UMediaConversionTableStorage@@A + 70ch]
        shl eax, 8
        mov cl, byte ptr [ecx + ?movie_media_conversion_tables@@3UMediaConversionTableStorage@@A + 70ch]
        shl ebx, 8
        mov dl, byte ptr [edx + ?movie_media_conversion_tables@@3UMediaConversionTableStorage@@A + 70ch]
        or eax, ecx
        or ebx, edx
        shl eax, 10h
        or eax, ebx
        xor ebx, ebx
        mov dword ptr [ebp*1 + 0], eax
        xor eax, eax
        mov al, byte ptr [esi + 0ah]
        mov bl, byte ptr [edi + 6]
        mov cl, byte ptr [esi + 0eh]
        mov dl, byte ptr [edi + 106h]
        mov al, byte ptr [eax + ?movie_media_conversion_tables@@3UMediaConversionTableStorage@@A + 70ch]
        mov bl, byte ptr [ebx + ?movie_media_conversion_tables@@3UMediaConversionTableStorage@@A + 70ch]
        shl eax, 8
        mov cl, byte ptr [ecx + ?movie_media_conversion_tables@@3UMediaConversionTableStorage@@A + 70ch]
        shl ebx, 8
        mov dl, byte ptr [edx + ?movie_media_conversion_tables@@3UMediaConversionTableStorage@@A + 70ch]
        or eax, ecx
        or ebx, edx
        shl eax, 10h
        or eax, ebx
        xor ebx, ebx
        mov dword ptr [ebp*1 + 4], eax
        xor eax, eax
        mov al, byte ptr [esi + 12h]
        mov bl, byte ptr [edi + 0ah]
        mov cl, byte ptr [esi + 16h]
        mov dl, byte ptr [edi + 10ah]
        mov al, byte ptr [eax + ?movie_media_conversion_tables@@3UMediaConversionTableStorage@@A + 70ch]
        mov bl, byte ptr [ebx + ?movie_media_conversion_tables@@3UMediaConversionTableStorage@@A + 70ch]
        shl eax, 8
        mov cl, byte ptr [ecx + ?movie_media_conversion_tables@@3UMediaConversionTableStorage@@A + 70ch]
        shl ebx, 8
        mov dl, byte ptr [edx + ?movie_media_conversion_tables@@3UMediaConversionTableStorage@@A + 70ch]
        or eax, ecx
        or ebx, edx
        shl eax, 10h
        or eax, ebx
        xor ebx, ebx
        mov dword ptr [ebp*1 + 8], eax
        xor eax, eax
        mov al, byte ptr [esi + 1ah]
        mov bl, byte ptr [edi + 0eh]
        mov cl, byte ptr [esi + 1eh]
        mov dl, byte ptr [edi + 10eh]
        mov al, byte ptr [eax + ?movie_media_conversion_tables@@3UMediaConversionTableStorage@@A + 70ch]
        mov bl, byte ptr [ebx + ?movie_media_conversion_tables@@3UMediaConversionTableStorage@@A + 70ch]
        shl eax, 8
        mov cl, byte ptr [ecx + ?movie_media_conversion_tables@@3UMediaConversionTableStorage@@A + 70ch]
        shl ebx, 8
        mov dl, byte ptr [edx + ?movie_media_conversion_tables@@3UMediaConversionTableStorage@@A + 70ch]
        or eax, ecx
        or ebx, edx
        shl eax, 10h
        or eax, ebx
        xor ebx, ebx
        mov dword ptr [ebp*1 + 0ch], eax
        xor eax, eax
        mov al, byte ptr [esi + 22h]
        mov bl, byte ptr [edi + 12h]
        mov cl, byte ptr [esi + 26h]
        mov dl, byte ptr [edi + 112h]
        mov al, byte ptr [eax + ?movie_media_conversion_tables@@3UMediaConversionTableStorage@@A + 70ch]
        mov bl, byte ptr [ebx + ?movie_media_conversion_tables@@3UMediaConversionTableStorage@@A + 70ch]
        shl eax, 8
        mov cl, byte ptr [ecx + ?movie_media_conversion_tables@@3UMediaConversionTableStorage@@A + 70ch]
        shl ebx, 8
        mov dl, byte ptr [edx + ?movie_media_conversion_tables@@3UMediaConversionTableStorage@@A + 70ch]
        or eax, ecx
        or ebx, edx
        shl eax, 10h
        or eax, ebx
        xor ebx, ebx
        mov dword ptr [ebp*1 + 10h], eax
        xor eax, eax
        mov al, byte ptr [esi + 2ah]
        mov bl, byte ptr [edi + 16h]
        mov cl, byte ptr [esi + 2eh]
        mov dl, byte ptr [edi + 116h]
        mov al, byte ptr [eax + ?movie_media_conversion_tables@@3UMediaConversionTableStorage@@A + 70ch]
        mov bl, byte ptr [ebx + ?movie_media_conversion_tables@@3UMediaConversionTableStorage@@A + 70ch]
        shl eax, 8
        mov cl, byte ptr [ecx + ?movie_media_conversion_tables@@3UMediaConversionTableStorage@@A + 70ch]
        shl ebx, 8
        mov dl, byte ptr [edx + ?movie_media_conversion_tables@@3UMediaConversionTableStorage@@A + 70ch]
        or eax, ecx
        or ebx, edx
        shl eax, 10h
        or eax, ebx
        xor ebx, ebx
        mov dword ptr [ebp*1 + 14h], eax
        xor eax, eax
        mov al, byte ptr [esi + 32h]
        mov bl, byte ptr [edi + 1ah]
        mov cl, byte ptr [esi + 36h]
        mov dl, byte ptr [edi + 11ah]
        mov al, byte ptr [eax + ?movie_media_conversion_tables@@3UMediaConversionTableStorage@@A + 70ch]
        mov bl, byte ptr [ebx + ?movie_media_conversion_tables@@3UMediaConversionTableStorage@@A + 70ch]
        shl eax, 8
        mov cl, byte ptr [ecx + ?movie_media_conversion_tables@@3UMediaConversionTableStorage@@A + 70ch]
        shl ebx, 8
        mov dl, byte ptr [edx + ?movie_media_conversion_tables@@3UMediaConversionTableStorage@@A + 70ch]
        or eax, ecx
        or ebx, edx
        shl eax, 10h
        or eax, ebx
        xor ebx, ebx
        mov dword ptr [ebp*1 + 18h], eax
        xor eax, eax
        mov al, byte ptr [esi + 3ah]
        mov bl, byte ptr [edi + 1eh]
        mov cl, byte ptr [esi + 3eh]
        mov dl, byte ptr [edi + 11eh]
        mov al, byte ptr [eax + ?movie_media_conversion_tables@@3UMediaConversionTableStorage@@A + 70ch]
        mov bl, byte ptr [ebx + ?movie_media_conversion_tables@@3UMediaConversionTableStorage@@A + 70ch]
        shl eax, 8
        mov cl, byte ptr [ecx + ?movie_media_conversion_tables@@3UMediaConversionTableStorage@@A + 70ch]
        shl ebx, 8
        mov dl, byte ptr [edx + ?movie_media_conversion_tables@@3UMediaConversionTableStorage@@A + 70ch]
        or eax, ecx
        or ebx, edx
        shl eax, 10h
        or eax, ebx
        xor ebx, ebx
        mov dword ptr [ebp*1 + 1ch], eax
        ret
?media_write_row_pair_8@@YAHPBE0PAI@Z ENDP


; ORIGINAL: 0x005CED1D sub_5ced1d 0x005CED1D-0x005CEE80 FILE BYTE_EXACT
; RECOVERY_BINDING: v1 {"reason":"The historical 0x005CEF8A bound included the complete separate sub_5cee80 transform. End this transform at its terminal RET; preserve both identities and their independently implemented behavior and unresolved ABI/precision obligations.","evidence":["pinned:0x005CED1D-0x005CEE80 complete instruction decode ending with RET at 0x005CEE7F; no branch leaves this body","pinned:independent sub_5cee80 begins exactly at 0x005CEE80, with its own complete 0x005CEE80-0x005CEF8A mapping","source:src/movie_media_decoder.cpp separate transform bodies; IDA and Ghidra agree on both entry/return boundaries"]}
; symbol    ?media_mad_idct_first_pass@@YAXPAH@Z
; size      355 bytes
; kind      game
; calls     (none)
; Hand-written asm (EA uV decoder module): no prologue, esi/edi register inputs.
?media_mad_idct_first_pass@@YAXPAH@Z PROC PUBLIC
        mov ebx, dword ptr [esi + 14h]
        mov eax, dword ptr [esi + 0ch]
        mov ecx, dword ptr [esi + 4]
        mov edx, dword ptr [esi + 1ch]
        or ecx, ebx
        or edx, eax
        mov edi, dword ptr [esi + 8]
        mov ebp, dword ptr [esi + 18h]
        or edx, ecx
        or edi, ebp
        mov ecx, dword ptr [esi + 10h]
        or edx, edi
        or edx, ecx
        je m5ced1d_5cee54
        mov ecx, dword ptr [esi + 4]
        mov edx, dword ptr [esi + 1ch]
        lea edi, [ebx + eax]
        sub ebx, eax
        lea eax, [ecx + edx]
        sub ecx, edx
        mov dword ptr [?movie_media_idct_storage@@3UMediaDecoderIdctStorage@@A + 8h], ebx
        mov dword ptr [?movie_media_idct_storage@@3UMediaDecoderIdctStorage@@A + 0ch], ecx
        lea ebp, [eax + edi]
        sub eax, edi
        fild dword ptr [?movie_media_idct_storage@@3UMediaDecoderIdctStorage@@A + 8h]
        fild dword ptr [?movie_media_idct_storage@@3UMediaDecoderIdctStorage@@A + 0ch]
        fld st(0)
        fmul dword ptr [?movie_media_idct_storage@@3UMediaDecoderIdctStorage@@A + 20h]
        fxch st(2)
        fadd st(1), st(0)
        fmul dword ptr [?movie_media_idct_storage@@3UMediaDecoderIdctStorage@@A + 1ch]
        fxch st(1)
        fmul dword ptr [?movie_media_idct_storage@@3UMediaDecoderIdctStorage@@A + 24h]
        imul dword ptr [?movie_media_idct_storage@@3UMediaDecoderIdctStorage@@A + 18h]
        fadd st(1), st(0)
        fsubp st(2), st
        fadd dword ptr [?movie_media_idct_storage@@3UMediaDecoderIdctStorage@@A + 28h]
        fxch st(1)
        fadd dword ptr [?movie_media_idct_storage@@3UMediaDecoderIdctStorage@@A + 28h]
        mov eax, dword ptr [esi + 8]
        mov ebx, dword ptr [esi + 18h]
        shl edx, 1
        fstp qword ptr [?movie_media_idct_storage@@3UMediaDecoderIdctStorage@@A + 10h]
        fstp qword ptr [?movie_media_idct_storage@@3UMediaDecoderIdctStorage@@A + 8h]
        mov ecx, dword ptr [?movie_media_idct_storage@@3UMediaDecoderIdctStorage@@A + 8h]
        mov edi, dword ptr [?movie_media_idct_storage@@3UMediaDecoderIdctStorage@@A + 10h]
        add ecx, edx
        add edx, edi
        add edi, ebp
        mov dword ptr [?movie_media_idct_storage@@3UMediaDecoderIdctStorage@@A + 0ch], ecx
        mov dword ptr [?movie_media_idct_storage@@3UMediaDecoderIdctStorage@@A + 10h], edx
        mov dword ptr [?movie_media_idct_storage@@3UMediaDecoderIdctStorage@@A + 14h], edi
        mov ecx, dword ptr [esi]
        mov edx, dword ptr [esi + 10h]
        lea esi, [eax + ebx]
        sub eax, ebx
        lea ebx, [ecx + edx]
        sub ecx, edx
        imul dword ptr [?movie_media_idct_storage@@3UMediaDecoderIdctStorage@@A + 18h]
        shl edx, 1
        mov edi, dword ptr [?movie_media_idct_storage@@3UMediaDecoderIdctStorage@@A + 4h]
        add esi, edx
        mov ebp, dword ptr [?movie_media_idct_storage@@3UMediaDecoderIdctStorage@@A + 0ch]
        lea eax, [ecx + edx]
        sub ecx, edx
        lea edx, [ebx + esi]
        sub ebx, esi
        lea esi, [ebp + ecx]
        sub ecx, ebp
        mov ebp, dword ptr [?movie_media_idct_storage@@3UMediaDecoderIdctStorage@@A + 8h]
        mov dword ptr [edi + 48h], esi
        mov esi, dword ptr [?movie_media_idct_storage@@3UMediaDecoderIdctStorage@@A + 10h]
        mov dword ptr [edi + 0b4h], ecx
        lea ecx, [ebp + ebx]
        sub ebx, ebp
        mov ebp, dword ptr [?movie_media_idct_storage@@3UMediaDecoderIdctStorage@@A + 14h]
        mov dword ptr [edi + 6ch], ecx
        mov dword ptr [edi + 90h], ebx
        lea ebx, [eax + esi]
        sub eax, esi
        lea ecx, [ebp + edx]
        sub edx, ebp
        mov dword ptr [edi], ecx
        mov dword ptr [edi + 24h], ebx
        mov dword ptr [edi + 0d8h], eax
        mov dword ptr [edi + 0fch], edx
        ret
m5ced1d_5cee54:
        mov eax, dword ptr [esi]
        mov edi, dword ptr [?movie_media_idct_storage@@3UMediaDecoderIdctStorage@@A + 4h]
        mov dword ptr [edi], eax
        mov dword ptr [edi + 24h], eax
        mov dword ptr [edi + 48h], eax
        mov dword ptr [edi + 6ch], eax
        mov dword ptr [edi + 90h], eax
        mov dword ptr [edi + 0b4h], eax
        mov dword ptr [edi + 0d8h], eax
        mov dword ptr [edi + 0fch], eax
        ret
?media_mad_idct_first_pass@@YAXPAH@Z ENDP

; ORIGINAL: 0x005CEE80 sub_5cee80 0x005CEE80-0x005CEF8A FILE BYTE_EXACT
; symbol    ?media_mad_idct_second_pass@@YAXPAH@Z
; size      266 bytes
; prototype void (__cdecl sub_5cee80)(int *src)
; callers   1   call targets   0
; kind      game
; flags     hidden;sp_ready;purged_ok
; calls     (none)
; Hand-written asm (EA uV decoder module): no prologue, esi/edi register inputs.
?media_mad_idct_second_pass@@YAXPAH@Z PROC PUBLIC
        mov ebx, dword ptr [esi + 14h]
        mov eax, dword ptr [esi + 0ch]
        mov ecx, dword ptr [esi + 4]
        mov edx, dword ptr [esi + 1ch]
        lea edi, [ebx + eax]
        sub ebx, eax
        lea eax, [ecx + edx]
        sub ecx, edx
        mov dword ptr [?movie_media_idct_storage@@3UMediaDecoderIdctStorage@@A + 8h], ebx
        mov dword ptr [?movie_media_idct_storage@@3UMediaDecoderIdctStorage@@A + 0ch], ecx
        lea ebp, [eax + edi]
        sub eax, edi
        fild dword ptr [?movie_media_idct_storage@@3UMediaDecoderIdctStorage@@A + 8h]
        fild dword ptr [?movie_media_idct_storage@@3UMediaDecoderIdctStorage@@A + 0ch]
        fld st(0)
        fmul dword ptr [?movie_media_idct_storage@@3UMediaDecoderIdctStorage@@A + 20h]
        fxch st(2)
        fadd st(1), st(0)
        fmul dword ptr [?movie_media_idct_storage@@3UMediaDecoderIdctStorage@@A + 1ch]
        fxch st(1)
        fmul dword ptr [?movie_media_idct_storage@@3UMediaDecoderIdctStorage@@A + 24h]
        imul dword ptr [?movie_media_idct_storage@@3UMediaDecoderIdctStorage@@A + 18h]
        fadd st(1), st(0)
        fsubp st(2), st
        fadd dword ptr [?movie_media_idct_storage@@3UMediaDecoderIdctStorage@@A + 28h]
        fxch st(1)
        fadd dword ptr [?movie_media_idct_storage@@3UMediaDecoderIdctStorage@@A + 28h]
        mov eax, dword ptr [esi + 8]
        mov ebx, dword ptr [esi + 18h]
        shl edx, 1
        fstp qword ptr [?movie_media_idct_storage@@3UMediaDecoderIdctStorage@@A + 10h]
        fstp qword ptr [?movie_media_idct_storage@@3UMediaDecoderIdctStorage@@A + 8h]
        mov ecx, dword ptr [?movie_media_idct_storage@@3UMediaDecoderIdctStorage@@A + 8h]
        mov edi, dword ptr [?movie_media_idct_storage@@3UMediaDecoderIdctStorage@@A + 10h]
        add ecx, edx
        add edx, edi
        add edi, ebp
        mov dword ptr [?movie_media_idct_storage@@3UMediaDecoderIdctStorage@@A + 0ch], ecx
        mov dword ptr [?movie_media_idct_storage@@3UMediaDecoderIdctStorage@@A + 10h], edx
        mov dword ptr [?movie_media_idct_storage@@3UMediaDecoderIdctStorage@@A + 14h], edi
        mov ecx, dword ptr [esi]
        mov edx, dword ptr [esi + 10h]
        lea esi, [eax + ebx]
        sub eax, ebx
        lea ebx, [ecx + edx]
        sub ecx, edx
        imul dword ptr [?movie_media_idct_storage@@3UMediaDecoderIdctStorage@@A + 18h]
        shl edx, 1
        mov edi, dword ptr [?movie_media_idct_storage@@3UMediaDecoderIdctStorage@@A + 4h]
        add esi, edx
        mov ebp, dword ptr [?movie_media_idct_storage@@3UMediaDecoderIdctStorage@@A + 0ch]
        lea eax, [ecx + edx]
        sub ecx, edx
        lea edx, [ebx + esi]
        sub ebx, esi
        lea esi, [ebp + ecx]
        sub ecx, ebp
        mov ebp, dword ptr [?movie_media_idct_storage@@3UMediaDecoderIdctStorage@@A + 8h]
        mov dword ptr [edi + 8], esi
        mov esi, dword ptr [?movie_media_idct_storage@@3UMediaDecoderIdctStorage@@A + 10h]
        mov dword ptr [edi + 14h], ecx
        lea ecx, [ebp + ebx]
        sub ebx, ebp
        mov ebp, dword ptr [?movie_media_idct_storage@@3UMediaDecoderIdctStorage@@A + 14h]
        mov dword ptr [edi + 0ch], ecx
        mov dword ptr [edi + 10h], ebx
        lea ebx, [eax + esi]
        sub eax, esi
        lea ecx, [ebp + edx]
        sub edx, ebp
        mov dword ptr [edi], ecx
        mov dword ptr [edi + 4], ebx
        mov dword ptr [edi + 18h], eax
        mov dword ptr [edi + 1ch], edx
        ret
?media_mad_idct_second_pass@@YAXPAH@Z ENDP

; ORIGINAL: 0x005CEF8A sub_5cef8a 0x005CEF8A-0x005CF11D FILE BYTE_EXACT
; symbol    ?media_mad_idct_block@@YAXPAEH@Z
; size      403 bytes
; prototype void (__cdecl sub_5cef8a)(int, int)
; callers   1   call targets   2
; kind      game
; flags     hidden;sp_ready;purged_ok
; calls     0x005CED1D 0x005CEE80
; Hand-written asm (EA uV decoder module): saves ecx/edx, passes esi/edi to register-convention callees.
?media_mad_idct_block@@YAXPAEH@Z PROC PUBLIC
        push ebx
        push ecx
        push edx
        push esi
        push edi
        push ebp
        mov eax, dword ptr [esp + 1ch]
        mov edx, dword ptr [esp + 20h]
        shl edx, 2
        mov dword ptr [?movie_media_idct_storage@@3UMediaDecoderIdctStorage@@A], edx
        push eax
        mov esi, offset ?movie_media_decoder_tables@@3UMediaDecoderTableStorage@@A
        mov dword ptr [?movie_media_idct_storage@@3UMediaDecoderIdctStorage@@A + 4h], offset ?movie_media_idct_storage@@3UMediaDecoderIdctStorage@@A + 2ch
        call ?media_mad_idct_first_pass@@YAXPAH@Z
        mov esi, offset ?movie_media_decoder_tables@@3UMediaDecoderTableStorage@@A + 20h
        mov dword ptr [?movie_media_idct_storage@@3UMediaDecoderIdctStorage@@A + 4h], offset ?movie_media_idct_storage@@3UMediaDecoderIdctStorage@@A + 30h
        call ?media_mad_idct_first_pass@@YAXPAH@Z
        mov esi, offset ?movie_media_decoder_tables@@3UMediaDecoderTableStorage@@A + 40h
        mov dword ptr [?movie_media_idct_storage@@3UMediaDecoderIdctStorage@@A + 4h], offset ?movie_media_idct_storage@@3UMediaDecoderIdctStorage@@A + 34h
        call ?media_mad_idct_first_pass@@YAXPAH@Z
        mov esi, offset ?movie_media_decoder_tables@@3UMediaDecoderTableStorage@@A + 60h
        mov dword ptr [?movie_media_idct_storage@@3UMediaDecoderIdctStorage@@A + 4h], offset ?movie_media_idct_storage@@3UMediaDecoderIdctStorage@@A + 38h
        call ?media_mad_idct_first_pass@@YAXPAH@Z
        mov esi, offset ?movie_media_decoder_tables@@3UMediaDecoderTableStorage@@A + 80h
        mov dword ptr [?movie_media_idct_storage@@3UMediaDecoderIdctStorage@@A + 4h], offset ?movie_media_idct_storage@@3UMediaDecoderIdctStorage@@A + 3ch
        call ?media_mad_idct_first_pass@@YAXPAH@Z
        mov esi, offset ?movie_media_decoder_tables@@3UMediaDecoderTableStorage@@A + 0a0h
        mov dword ptr [?movie_media_idct_storage@@3UMediaDecoderIdctStorage@@A + 4h], offset ?movie_media_idct_storage@@3UMediaDecoderIdctStorage@@A + 40h
        call ?media_mad_idct_first_pass@@YAXPAH@Z
        mov esi, offset ?movie_media_decoder_tables@@3UMediaDecoderTableStorage@@A + 0c0h
        mov dword ptr [?movie_media_idct_storage@@3UMediaDecoderIdctStorage@@A + 4h], offset ?movie_media_idct_storage@@3UMediaDecoderIdctStorage@@A + 44h
        call ?media_mad_idct_first_pass@@YAXPAH@Z
        mov esi, offset ?movie_media_decoder_tables@@3UMediaDecoderTableStorage@@A + 0e0h
        mov dword ptr [?movie_media_idct_storage@@3UMediaDecoderIdctStorage@@A + 4h], offset ?movie_media_idct_storage@@3UMediaDecoderIdctStorage@@A + 48h
        call ?media_mad_idct_first_pass@@YAXPAH@Z
        pop eax
        mov esi, offset ?movie_media_idct_storage@@3UMediaDecoderIdctStorage@@A + 2ch
        mov dword ptr [?movie_media_idct_storage@@3UMediaDecoderIdctStorage@@A + 4h], eax
        call ?media_mad_idct_second_pass@@YAXPAH@Z
        mov eax, dword ptr [?movie_media_idct_storage@@3UMediaDecoderIdctStorage@@A + 4h]
        mov edx, dword ptr [?movie_media_idct_storage@@3UMediaDecoderIdctStorage@@A]
        add eax, edx
        mov esi, offset ?movie_media_idct_storage@@3UMediaDecoderIdctStorage@@A + 50h
        mov dword ptr [?movie_media_idct_storage@@3UMediaDecoderIdctStorage@@A + 4h], eax
        call ?media_mad_idct_second_pass@@YAXPAH@Z
        mov eax, dword ptr [?movie_media_idct_storage@@3UMediaDecoderIdctStorage@@A + 4h]
        mov edx, dword ptr [?movie_media_idct_storage@@3UMediaDecoderIdctStorage@@A]
        add eax, edx
        mov esi, offset ?movie_media_idct_storage@@3UMediaDecoderIdctStorage@@A + 74h
        mov dword ptr [?movie_media_idct_storage@@3UMediaDecoderIdctStorage@@A + 4h], eax
        call ?media_mad_idct_second_pass@@YAXPAH@Z
        mov eax, dword ptr [?movie_media_idct_storage@@3UMediaDecoderIdctStorage@@A + 4h]
        mov edx, dword ptr [?movie_media_idct_storage@@3UMediaDecoderIdctStorage@@A]
        add eax, edx
        mov esi, offset ?movie_media_idct_storage@@3UMediaDecoderIdctStorage@@A + 98h
        mov dword ptr [?movie_media_idct_storage@@3UMediaDecoderIdctStorage@@A + 4h], eax
        call ?media_mad_idct_second_pass@@YAXPAH@Z
        mov eax, dword ptr [?movie_media_idct_storage@@3UMediaDecoderIdctStorage@@A + 4h]
        mov edx, dword ptr [?movie_media_idct_storage@@3UMediaDecoderIdctStorage@@A]
        add eax, edx
        mov esi, offset ?movie_media_idct_storage@@3UMediaDecoderIdctStorage@@A + 0bch
        mov dword ptr [?movie_media_idct_storage@@3UMediaDecoderIdctStorage@@A + 4h], eax
        call ?media_mad_idct_second_pass@@YAXPAH@Z
        mov eax, dword ptr [?movie_media_idct_storage@@3UMediaDecoderIdctStorage@@A + 4h]
        mov edx, dword ptr [?movie_media_idct_storage@@3UMediaDecoderIdctStorage@@A]
        add eax, edx
        mov esi, offset ?movie_media_idct_storage@@3UMediaDecoderIdctStorage@@A + 0e0h
        mov dword ptr [?movie_media_idct_storage@@3UMediaDecoderIdctStorage@@A + 4h], eax
        call ?media_mad_idct_second_pass@@YAXPAH@Z
        mov eax, dword ptr [?movie_media_idct_storage@@3UMediaDecoderIdctStorage@@A + 4h]
        mov edx, dword ptr [?movie_media_idct_storage@@3UMediaDecoderIdctStorage@@A]
        add eax, edx
        mov esi, offset ?movie_media_idct_storage@@3UMediaDecoderIdctStorage@@A + 104h
        mov dword ptr [?movie_media_idct_storage@@3UMediaDecoderIdctStorage@@A + 4h], eax
        call ?media_mad_idct_second_pass@@YAXPAH@Z
        mov eax, dword ptr [?movie_media_idct_storage@@3UMediaDecoderIdctStorage@@A + 4h]
        mov edx, dword ptr [?movie_media_idct_storage@@3UMediaDecoderIdctStorage@@A]
        add eax, edx
        mov esi, offset ?movie_media_idct_storage@@3UMediaDecoderIdctStorage@@A + 128h
        mov dword ptr [?movie_media_idct_storage@@3UMediaDecoderIdctStorage@@A + 4h], eax
        call ?media_mad_idct_second_pass@@YAXPAH@Z
        pop ebp
        pop edi
        pop esi
        pop edx
        pop ecx
        pop ebx
        ret
?media_mad_idct_block@@YAXPAEH@Z ENDP

_TEXT ENDS
END
