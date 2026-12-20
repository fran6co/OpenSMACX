; MOVIE_MEDIA_DECODER_UV.ASM - the EA uV decoder's hand-written MASM kernels.
;
; These routines were written in assembly in the original (AGENTS.md, "Inline
; assembly"): private esi/edi/ebp register conventions, no prologue, and
; encodings or data VC6 inline asm cannot reproduce. Assembled by Microsoft ML
; 6.11d (-coff); see cmake/toolchains/vc6.cmake and recovery/environment/wine.py.
;
; The C++ declarations that callers use name these procedures by their
; mangled spellings, so the procedures are declared with exactly those names.

        .386
        .model flat
        option casemap:none

EXTERNDEF ?movie_media_conversion_tables@@3UMediaConversionTableStorage@@A:BYTE
EXTERNDEF ?movie_media_transform_workspace@@3UMediaTransformWorkspace@@A:BYTE

; The MAD decoder tables begin at 009C314C, DWORD aligned after the
; IDCT workspace. VC6 would align this large aggregate to eight bytes.
$MAD SEGMENT DWORD PUBLIC 'DATA'
PUBLIC ?movie_media_decoder_tables@@3UMediaDecoderTableStorage@@A
?movie_media_decoder_tables@@3UMediaDecoderTableStorage@@A LABEL BYTE
        DD 64 DUP(0)            ; decoded coefficients
; Prescale[x,y] = round(8192 * a[x] * a[y]), where a[0] = 1 and
; a[k] = 1 / (sqrt(2) * cos(k * pi / 16)) for k = 1..7.
        DD 8192, 5906, 6270, 6967, 8192, 10426, 15137, 29692
        DD 5906, 4258, 4520, 5023, 5906, 7517, 10913, 21407
        DD 6270, 4520, 4799, 5332, 6270, 7980, 11585, 22725
        DD 6967, 5023, 5332, 5925, 6967, 8867, 12873, 25251
        DD 8192, 5906, 6270, 6967, 8192, 10426, 15137, 29692
        DD 10426, 7517, 7980, 8867, 10426, 13270, 19266, 37791
        DD 15137, 10913, 11585, 12873, 15137, 19266, 27969, 54864
        DD 29692, 21407, 22725, 25251, 29692, 37791, 54864, 107619
; Byte offsets of a column-first zigzag through an 8 by 8 DWORD block.
        DD 0, 32, 4, 8, 36, 64, 96, 68
        DD 40, 12, 16, 44, 72, 100, 128, 160
        DD 132, 104, 76, 48, 20, 24, 52, 80
        DD 108, 136, 164, 192, 224, 196, 168, 140
        DD 112, 84, 56, 28, 60, 88, 116, 144
        DD 172, 200, 228, 232, 204, 176, 148, 120
        DD 92, 124, 152, 180, 208, 236, 240, 212
        DD 184, 156, 188, 216, 244, 248, 220, 252
        DD 512 DUP(0)           ; primary symbol lookup
        DD 256 DUP(0)           ; secondary A
        DD 256 DUP(0)           ; secondary B
        DD 64 DUP(0)            ; block prefixes
        DD 64 DUP(0)            ; decoded coefficient scales
$MAD ENDS

; UVA_DATA is the uV module's own data section in the original image.
UVA_DATA SEGMENT DWORD PUBLIC 'DATA'
; The transform constants and Huffman tables span 009C9594..009C9AA8.
PUBLIC ?movie_media_coefficient_tables@@3UMediaCoefficientTableStorage@@A
?movie_media_coefficient_tables@@3UMediaCoefficientTableStorage@@A LABEL BYTE
; IDCT butterfly constants shared with the MAD decoder. The fixed point
; multiplier is round(2^31 / sqrt(2)), followed by the single precision
; sine and cosine factors and the bias used for rounding.
        DD 05A82799Ah
        REAL4 0.541196100146197, 1.3065629648763766, 0.3826834323650898
        REAL4 6755399441055744.0

; DC stays at zero. The remaining indices consume the zigzag in reverse.
        DD 0, 63, 55, 62, 61, 54, 47, 39
        DD 46, 53, 60, 59, 52, 45, 38, 31
        DD 23, 30, 37, 44, 51, 58, 57, 50
        DD 43, 36, 29, 22, 15, 7, 14, 21
        DD 28, 35, 42, 49, 56, 48, 41, 34
        DD 27, 20, 13, 6, 5, 12, 19, 26
        DD 33, 40, 32, 25, 18, 11, 4, 3
        DD 10, 17, 24, 16, 9, 2, 1, 8

; MPEG DCT coefficient table zero (ISO/IEC 13818-2, B-14).
; sub_5d0d82 advances the coefficient index by run + 1 and reads the
; sign separately. Replicate short codes for every unused suffix.
ACEntry MACRO prefixBits, zeroRun, magnitude, copies
        DD copies DUP ((prefixBits SHL 16) OR ((zeroRun + 1) SHL 8) OR magnitude)
ENDM

; 4-bit lookup, indices 4..15
        ACEntry 4, 0, 2, 1
        ACEntry 4, 2, 1, 1
        ACEntry 3, 1, 1, 2
        ACEntry 2, 64, 0, 4        ; end of block
        ACEntry 2, 0, 1, 4

; 8-bit lookup, indices 4..63
        ACEntry 6, 65, 0, 4        ; escape
        ACEntry 7, 2, 2, 2
        ACEntry 7, 9, 1, 2
        ACEntry 7, 0, 4, 2
        ACEntry 7, 8, 1, 2
        ACEntry 6, 7, 1, 4
        ACEntry 6, 6, 1, 4
        ACEntry 6, 1, 2, 4
        ACEntry 6, 5, 1, 4
        ACEntry 8, 13, 1, 1
        ACEntry 8, 0, 6, 1
        ACEntry 8, 12, 1, 1
        ACEntry 8, 11, 1, 1
        ACEntry 8, 3, 2, 1
        ACEntry 8, 1, 3, 1
        ACEntry 8, 0, 5, 1
        ACEntry 8, 10, 1, 1
        ACEntry 5, 0, 3, 8
        ACEntry 5, 4, 1, 8
        ACEntry 5, 3, 1, 8

; 10-bit lookup, indices 8..15
        ACEntry 10, 16, 1, 1
        ACEntry 10, 5, 2, 1
        ACEntry 10, 0, 7, 1
        ACEntry 10, 2, 3, 1
        ACEntry 10, 1, 4, 1
        ACEntry 10, 15, 1, 1
        ACEntry 10, 14, 1, 1
        ACEntry 10, 4, 2, 1

; 12-bit lookup, indices 16..31
        ACEntry 12, 0, 11, 1
        ACEntry 12, 8, 2, 1
        ACEntry 12, 4, 3, 1
        ACEntry 12, 0, 10, 1
        ACEntry 12, 2, 4, 1
        ACEntry 12, 7, 2, 1
        ACEntry 12, 21, 1, 1
        ACEntry 12, 20, 1, 1
        ACEntry 12, 0, 9, 1
        ACEntry 12, 19, 1, 1
        ACEntry 12, 18, 1, 1
        ACEntry 12, 1, 5, 1
        ACEntry 12, 3, 3, 1
        ACEntry 12, 0, 8, 1
        ACEntry 12, 6, 2, 1
        ACEntry 12, 17, 1, 1

; 13-bit lookup, indices 16..31
        ACEntry 13, 10, 2, 1
        ACEntry 13, 9, 2, 1
        ACEntry 13, 5, 3, 1
        ACEntry 13, 3, 4, 1
        ACEntry 13, 2, 5, 1
        ACEntry 13, 1, 7, 1
        ACEntry 13, 1, 6, 1
        FOR item, <15,14,13,12>
            ACEntry 13, 0, item, 1
        ENDM
        FOR item, <26,25,24,23,22>
            ACEntry 13, item, 1, 1
        ENDM

; 14-bit lookup, indices 16..31
        FOR item, <31,30,29,28,27,26,25,24,23,22,21,20,19,18,17,16>
            ACEntry 14, 0, item, 1
        ENDM

; 15-bit lookup, indices 16..31
        FOR item, <40,39,38,37,36,35,34,33,32>
            ACEntry 15, 0, item, 1
        ENDM
        FOR item, <14,13,12,11,10,9,8>
            ACEntry 15, 1, item, 1
        ENDM

; 16-bit lookup, indices 16..31
        FOR item, <18,17,16,15>
            ACEntry 16, 1, item, 1
        ENDM
        ACEntry 16, 6, 3, 1
        FOR item, <16,15,14,13,12,11>
            ACEntry 16, item, 2, 1
        ENDM
        FOR item, <31,30,29,28,27>
            ACEntry 16, item, 1, 1
        ENDM

; DC size tables (B-12 and B-13) for 7-bit luma and 8-bit chroma
; lookahead. The high nibble is the delta size and the low nibble
; counts prefix bits. An all-ones index gives the decoder's zero entry.
DCEntry MACRO lookahead, deltaBits, prefixBits
        DB (1 SHL (lookahead - prefixBits)) DUP ((deltaBits SHL 4) OR prefixBits)
ENDM
        DCEntry 7, 1, 2
        DCEntry 7, 2, 2
        DCEntry 7, 0, 3
        DCEntry 7, 3, 3
        DCEntry 7, 4, 3
        DCEntry 7, 5, 4
        DCEntry 7, 6, 5
        DCEntry 7, 7, 6
        DCEntry 7, 8, 7
        DB 0
        DCEntry 8, 0, 2
        DCEntry 8, 1, 2
        DCEntry 8, 2, 2
        FOR item, <3,4,5,6,7,8>
            DCEntry 8, item, item
        ENDM
        DB 0

; 0x009C9AA8: the low three accumulator bits select one of eight run arms.
movie_uv_coefficient_run_dispatch \
        DD m5cf150_5cf1ce, m5cf150_5cf239, m5cf150_5cf1ac, m5cf150_5cf26a, m5cf150_5cf1db, m5cf150_5cf226, m5cf150_5cf1bc, m5cf150_5cf26a
UVA_DATA ENDS

_TEXT SEGMENT DWORD PUBLIC 'CODE'

; ORIGINAL: 0x005CF150 sub_5cf150 0x005CF150-0x005CF2F0 FILE BYTE_EXACT
; RECOVERY_BINDING: v1 {"evidence": ["pinned terranx_original.exe SHA-256 01901cbf7196b0c5d0df9540a029520f5df8fd9a6b343deef8b5663872805fcf; mapped span 005CF150-005CF2F0", "pinned dispatch table at 009C9AA8 targets 005CF1CE/239/1AC/26A/1DB/226/1BC/26A; run arms read distinct A8/A4/A0 windows", "both native exits write ESI/EBP/ECX to 009C5920/28/24 and return EDI without restoring it; 5CF2F0 consumes those outputs after five calls", "existing movie_media_decoder.cpp shared workspace, scale and transform-bit-state owners; stack workspace pushes are cleaned by callers and not read in the 416-byte body", "historical leaf source comments preserved verbatim immediately before this mapping; new C++ wrapper/helper does not claim a measured symbol or ABI"], "reason": "Source-owned full implementation of the mapped 5CF150 transform; its normalized return carries the original post-call register state to the six-step 5CF2F0 decoder. This is not native custom-register ABI evidence."}
; symbol    ?sub_5cf150@@YA?AUMediaTransformRegisterContinuation@@XZ
; TRIED: The old leaf source transcript was not register-faithful. The mapped function now owns the full eight-way implementation; its C++ result normalizes the native ESI/EBP/ECX/EDI continuation and does not claim the unknown external custom-register ABI.
; Hand-written asm (EA uV decoder module): no prologue, clobbers esi/ebp unsaved, register-convention outputs, imul/shl/shr/adc rounding.
; Hand-written asm: no prologue, clobbers esi/ebp unsaved, register-convention
; outputs, imul/shl/shr/adc rounding, and a code-pointer jump table.
?sub_5cf150@@YA?AUMediaTransformRegisterContinuation@@XZ PROC PUBLIC
        mov eax, dword ptr [?movie_media_conversion_tables@@3UMediaConversionTableStorage@@A + 108h]
        mov esi, dword ptr [?movie_media_conversion_tables@@3UMediaConversionTableStorage@@A + 100h]
        shl eax, 18h
        mov ebp, dword ptr [?movie_media_conversion_tables@@3UMediaConversionTableStorage@@A + 108h]
        sar eax, 8
        mov ecx, dword ptr [?movie_media_conversion_tables@@3UMediaConversionTableStorage@@A + 104h]
        imul dword ptr [?movie_media_conversion_tables@@3UMediaConversionTableStorage@@A]
        shl edx, 10h
        xor ebx, ebx
        shr eax, 10h
        mov edi, 3fh
        adc eax, edx
        mov dword ptr [?movie_media_transform_workspace@@3UMediaTransformWorkspace@@A + 600h], eax
        xor eax, eax
        shr ebp, 8
        mov al, byte ptr [esi]
        inc esi
        sub ecx, 8
        shl eax, cl
        add ecx, 8
        or ebp, eax
m5cf150_5cf199::
        mov eax, ebp
        mov ebx, dword ptr [edi*4 + ?movie_media_coefficient_tables@@3UMediaCoefficientTableStorage@@A + 14h]
        and eax, 7
        jmp dword ptr [eax*4 + movie_uv_coefficient_run_dispatch]
m5cf150_5cf1ac::
        mov eax, dword ptr [ebx*4 + ?movie_media_conversion_tables@@3UMediaConversionTableStorage@@A]
        mov dword ptr [ebx*4 + ?movie_media_transform_workspace@@3UMediaTransformWorkspace@@A + 600h], eax
        jmp m5cf150_5cf1f9
m5cf150_5cf1bc::
        mov eax, dword ptr [ebx*4 + ?movie_media_conversion_tables@@3UMediaConversionTableStorage@@A]
        neg eax
        mov dword ptr [ebx*4 + ?movie_media_transform_workspace@@3UMediaTransformWorkspace@@A + 600h], eax
        jmp m5cf150_5cf1f9
m5cf150_5cf1ce::
        mov dword ptr [ebx*4 + ?movie_media_transform_workspace@@3UMediaTransformWorkspace@@A + 600h], 0
        jmp m5cf150_5cf1f9
m5cf150_5cf1db::
        mov dword ptr [ebx*4 + ?movie_media_transform_workspace@@3UMediaTransformWorkspace@@A + 600h], 0
        mov ebx, dword ptr [edi*4 + ?movie_media_coefficient_tables@@3UMediaCoefficientTableStorage@@A + 10h]
        dec edi
        mov dword ptr [ebx*4 + ?movie_media_transform_workspace@@3UMediaTransformWorkspace@@A + 600h], 0
m5cf150_5cf1f9::
        shr ebp, 3
        sub ecx, 3
        cmp ecx, 8
        jge m5cf150_5cf210
        xor eax, eax
        mov al, byte ptr [esi]
        inc esi
        shl eax, cl
        add ecx, 8
        or ebp, eax
m5cf150_5cf210::
        dec edi
        jg m5cf150_5cf199
        mov dword ptr [?movie_media_conversion_tables@@3UMediaConversionTableStorage@@A + 100h], esi
        mov dword ptr [?movie_media_conversion_tables@@3UMediaConversionTableStorage@@A + 108h], ebp
        mov dword ptr [?movie_media_conversion_tables@@3UMediaConversionTableStorage@@A + 104h], ecx
        ret
m5cf150_5cf226::
        mov dword ptr [ebx*4 + ?movie_media_transform_workspace@@3UMediaTransformWorkspace@@A + 600h], 0
        mov ebx, dword ptr [edi*4 + ?movie_media_coefficient_tables@@3UMediaCoefficientTableStorage@@A + 10h]
        dec edi
m5cf150_5cf239::
        mov eax, ebp
        xor edx, edx
        and eax, 0ffh
        shr eax, 3
m5cf150_5cf245::
        mov dword ptr [ebx*4 + ?movie_media_transform_workspace@@3UMediaTransformWorkspace@@A + 600h], edx
        mov ebx, dword ptr [edi*4 + ?movie_media_coefficient_tables@@3UMediaCoefficientTableStorage@@A + 10h]
        mov dword ptr [ebx*4 + ?movie_media_transform_workspace@@3UMediaTransformWorkspace@@A + 600h], edx
        mov ebx, dword ptr [edi*4 + ?movie_media_coefficient_tables@@3UMediaCoefficientTableStorage@@A + 0ch]
        sub edi, 2
        dec eax
        jne m5cf150_5cf245
        inc edi
        jmp m5cf150_5cf2c4
m5cf150_5cf26a::
        mov eax, ebp
        and eax, 0fch
        cmp eax, 0fch
        je m5cf150_5cf296
        shl eax, 18h
        sar eax, 0ah
        imul dword ptr [ebx*4 + ?movie_media_conversion_tables@@3UMediaConversionTableStorage@@A]
        shl edx, 10h
        shr eax, 10h
        adc eax, edx
        mov dword ptr [ebx*4 + ?movie_media_transform_workspace@@3UMediaTransformWorkspace@@A + 600h], eax
        jmp m5cf150_5cf2c4
m5cf150_5cf296::
        shr ebp, 8
        mov al, byte ptr [esi]
        inc esi
        sub ecx, 8
        shl eax, cl
        add ecx, 8
        or ebp, eax
        mov eax, ebp
        shl eax, 18h
        sar eax, 8
        imul dword ptr [ebx*4 + ?movie_media_conversion_tables@@3UMediaConversionTableStorage@@A]
        shl edx, 10h
        shr eax, 10h
        adc eax, edx
        mov dword ptr [ebx*4 + ?movie_media_transform_workspace@@3UMediaTransformWorkspace@@A + 600h], eax
m5cf150_5cf2c4::
        shr ebp, 8
        xor eax, eax
        mov al, byte ptr [esi]
        inc esi
        sub ecx, 8
        shl eax, cl
        add ecx, 8
        or ebp, eax
        dec edi
        jg m5cf150_5cf199
        mov dword ptr [?movie_media_conversion_tables@@3UMediaConversionTableStorage@@A + 100h], esi
        mov dword ptr [?movie_media_conversion_tables@@3UMediaConversionTableStorage@@A + 108h], ebp
        mov dword ptr [?movie_media_conversion_tables@@3UMediaConversionTableStorage@@A + 104h], ecx
        ret
?sub_5cf150@@YA?AUMediaTransformRegisterContinuation@@XZ ENDP

; ORIGINAL: 0x005CEB12 sub_5ceb12 0x005CEB12-0x005CED1D FILE BYTE_EXACT
; symbol    ?sub_5ceb12@@YAHPBE0PAI@Z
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
?sub_5ceb12@@YAHPBE0PAI@Z PROC PUBLIC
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
?sub_5ceb12@@YAHPBE0PAI@Z ENDP

_TEXT ENDS

        END
