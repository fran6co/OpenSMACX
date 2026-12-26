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

UVA_DATA SEGMENT DWORD PUBLIC 'DATA'
PUBLIC ?movie_media_transform_workspace@@3UMediaTransformWorkspace@@A
?movie_media_transform_workspace@@3UMediaTransformWorkspace@@A LABEL BYTE
        DD 384 DUP(0)           ; six 8x8 blocks
        DD 135 DUP(0)           ; row and butterfly temporaries
UVA_DATA ENDS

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
; The coefficient tables follow the workspace and conversion tables even
; though the MAD kernels precede the C++ frame decoder in the code section.
UVA_DATA$MAD SEGMENT DWORD PUBLIC 'DATA'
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
; media_read_block advances the coefficient index by run + 1 and reads the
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
UVA_DATA$MAD ENDS

_TEXT SEGMENT DWORD PUBLIC 'CODE'

; ORIGINAL: 0x005CF150 sub_5cf150 0x005CF150-0x005CF2F0 FILE BYTE_EXACT
; RECOVERY_BINDING: v1 {"evidence": ["pinned terranx_original.exe SHA-256 01901cbf7196b0c5d0df9540a029520f5df8fd9a6b343deef8b5663872805fcf; mapped span 005CF150-005CF2F0", "pinned dispatch table at 009C9AA8 targets 005CF1CE/239/1AC/26A/1DB/226/1BC/26A; run arms read distinct A8/A4/A0 windows", "both native exits write ESI/EBP/ECX to 009C5920/28/24 and return EDI without restoring it; 5CF2F0 consumes those outputs after five calls", "existing movie_media_decoder.cpp shared workspace, scale and transform-bit-state owners; stack workspace pushes are cleaned by callers and not read in the 416-byte body", "historical leaf source comments preserved verbatim immediately before this mapping; new C++ wrapper/helper does not claim a measured symbol or ABI"], "reason": "Source-owned full implementation of the mapped 5CF150 transform; its normalized return carries the original post-call register state to the six-step 5CF2F0 decoder. This is not native custom-register ABI evidence."}
; symbol    ?media_load_block@@YA?AUMediaTransformRegisterContinuation@@XZ
; TRIED: The old leaf source transcript was not register-faithful. The mapped function now owns the full eight-way implementation; its C++ result normalizes the native ESI/EBP/ECX/EDI continuation and does not claim the unknown external custom-register ABI.
; Hand-written asm (EA uV decoder module): no prologue, clobbers esi/ebp unsaved, register-convention outputs, imul/shl/shr/adc rounding.
; Hand-written asm: no prologue, clobbers esi/ebp unsaved, register-convention
; outputs, imul/shl/shr/adc rounding, and a code-pointer jump table.
?media_load_block@@YA?AUMediaTransformRegisterContinuation@@XZ PROC PUBLIC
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
?media_load_block@@YA?AUMediaTransformRegisterContinuation@@XZ ENDP


; ORIGINAL: 0x005CF2F0 sub_5cf2f0 0x005CF2F0-0x005CF5C7 FILE BYTE_EXACT
; RECOVERY_BINDING: v1 {"evidence": ["pinned terranx_original.exe SHA-256 01901cbf7196b0c5d0df9540a029520f5df8fd9a6b343deef8b5663872805fcf; mapped span 005CF2F0-005CF5C7", "original instruction/register dataflow: EBP bit buffer, EDI live bit cursor, ESI receiver; four 0x19 table lookups update +0x100, then two 0x18 lookups update +0x104/+0x108; after each helper call the next ESI/EBP/EDI are the returned clobbered registers", "5CF150 native eight-way dispatch targets at 005CF1CE/239/1AC/26A/1DB/226/1BC/26A; run keys 1 and 5 use distinct A8/A4/A0 indexed windows and distinct EDI update order", "movie_media_decoder.cpp shared typed bit-window/VLC helpers and MediaDecoderContext fields; coefficient table byte window is words+0x394 (128 bytes) and words+0x414 (256 bytes)", "mapped 005CF150 source definition consumes no stack arguments; original call sites set workspace operands but the callee uses shared source-owned conversion state", "recover inspect 005CF2F0 --callers: no callers among mapped spans; external/register-ABI caller remains unknown"], "reason": "Typed source owner for the mapped six-delta predictor decoder; the source API explicitly models the mutated cursor and real decoder context. This is not original custom-register ABI evidence or a byte-match claim."}
; symbol    ?media_load_macroblock@@YA?AUMediaTransformRegisterContinuation@@PBEKAAUMediaDecoderContext@@@Z
; TRIED: no conventional signature can match - no prologue at all, and edi/esi/ebp are read as inputs pre-loaded by the caller (Ghidra: unaff_EBP/unaff_ESI/unaff_EDI), same shape as the established 0x005D1B88 case. Landed as an explicit 3-pointer __cdecl function reproducing the algorithm exactly (six unrolled Huffman-decode-and-advance blocks, matching the original's own unrolling) - MISMATCH from instruction #0 (prologue) is expected and cannot be closed without __asm.
; TRIED: Post-call ESI-derived predictor accesses are raw byte dword effects; the returned address is not asserted to name a MediaDecoderContext.
; The original entry's EBP/EDI/ESI are respectively the bit-buffer pointer,
; live bit cursor, and MediaDecoderContext receiver. Each 5CF150 call then
; overwrites those registers with its shared transform reader's accumulator,
; coefficient index, and cursor. Carry those actual source-owned values back
; into the next iteration; do not keep the entry values live across a call.
; Original entry convention: no prologue; inputs arrive in EBP/EDI/ESI;
; this source signature is semantic normalization, not original-ABI evidence.
; Hand-written asm (EA uV decoder module): no prologue, esi/edi/ebx/ebp register inputs.
?media_load_macroblock@@YA?AUMediaTransformRegisterContinuation@@PBEKAAUMediaDecoderContext@@@Z PROC PUBLIC
        mov edx, edi
        shr edx, 5
        mov ecx, edi
        mov eax, dword ptr [ebp + edx*4]
        mov edx, dword ptr [ebp + edx*4 + 4]
        shld eax, edx, cl
        shr eax, 19h
        movzx ebx, byte ptr [eax + ?movie_media_coefficient_tables@@3UMediaCoefficientTableStorage@@A + 394h]
        mov edx, ebx
        shr ebx, 4
        and edx, 0fh
        xor eax, eax
        add edi, edx
        cmp ebx, 0
        je m5cf2f0_5cf34c
        mov edx, edi
        mov ecx, edi
        shr edx, 5
        mov eax, dword ptr [ebp + edx*4]
        mov edx, dword ptr [ebp + edx*4 + 4]
        shld eax, edx, cl
        mov ecx, 20h
        sub ecx, ebx
        add edi, ebx
        shr eax, cl
        mov ecx, ebx
        dec ebx
        bt eax, ebx
        jb m5cf2f0_5cf34c
        mov edx, 1
        shl edx, cl
        dec edx
        sub eax, edx
m5cf2f0_5cf34c:
        mov ebx, dword ptr [esi + 100h]
        add eax, ebx
        mov dword ptr [esi + 100h], eax
        push 40h
        push offset ?movie_media_transform_workspace@@3UMediaTransformWorkspace@@A
        call ?media_load_block@@YA?AUMediaTransformRegisterContinuation@@XZ
        add esp, 8
        mov edx, edi
        shr edx, 5
        mov ecx, edi
        mov eax, dword ptr [ebp + edx*4]
        mov edx, dword ptr [ebp + edx*4 + 4]
        shld eax, edx, cl
        shr eax, 19h
        movzx ebx, byte ptr [eax + ?movie_media_coefficient_tables@@3UMediaCoefficientTableStorage@@A + 394h]
        mov edx, ebx
        shr ebx, 4
        and edx, 0fh
        xor eax, eax
        add edi, edx
        cmp ebx, 0
        je m5cf2f0_5cf3c5
        mov edx, edi
        mov ecx, edi
        shr edx, 5
        mov eax, dword ptr [ebp + edx*4]
        mov edx, dword ptr [ebp + edx*4 + 4]
        shld eax, edx, cl
        mov ecx, 20h
        sub ecx, ebx
        add edi, ebx
        shr eax, cl
        mov ecx, ebx
        dec ebx
        bt eax, ebx
        jb m5cf2f0_5cf3c5
        mov edx, 1
        shl edx, cl
        dec edx
        sub eax, edx
m5cf2f0_5cf3c5:
        mov ebx, dword ptr [esi + 100h]
        add eax, ebx
        mov dword ptr [esi + 100h], eax
        push 40h
        push offset ?movie_media_transform_workspace@@3UMediaTransformWorkspace@@A + 20h
        call ?media_load_block@@YA?AUMediaTransformRegisterContinuation@@XZ
        add esp, 8
        mov edx, edi
        shr edx, 5
        mov ecx, edi
        mov eax, dword ptr [ebp + edx*4]
        mov edx, dword ptr [ebp + edx*4 + 4]
        shld eax, edx, cl
        shr eax, 19h
        movzx ebx, byte ptr [eax + ?movie_media_coefficient_tables@@3UMediaCoefficientTableStorage@@A + 394h]
        mov edx, ebx
        shr ebx, 4
        and edx, 0fh
        xor eax, eax
        add edi, edx
        cmp ebx, 0
        je m5cf2f0_5cf43e
        mov edx, edi
        mov ecx, edi
        shr edx, 5
        mov eax, dword ptr [ebp + edx*4]
        mov edx, dword ptr [ebp + edx*4 + 4]
        shld eax, edx, cl
        mov ecx, 20h
        sub ecx, ebx
        add edi, ebx
        shr eax, cl
        mov ecx, ebx
        dec ebx
        bt eax, ebx
        jb m5cf2f0_5cf43e
        mov edx, 1
        shl edx, cl
        dec edx
        sub eax, edx
m5cf2f0_5cf43e:
        mov ebx, dword ptr [esi + 100h]
        add eax, ebx
        mov dword ptr [esi + 100h], eax
        push 40h
        push offset ?movie_media_transform_workspace@@3UMediaTransformWorkspace@@A + 200h
        call ?media_load_block@@YA?AUMediaTransformRegisterContinuation@@XZ
        add esp, 8
        mov edx, edi
        shr edx, 5
        mov ecx, edi
        mov eax, dword ptr [ebp + edx*4]
        mov edx, dword ptr [ebp + edx*4 + 4]
        shld eax, edx, cl
        shr eax, 19h
        movzx ebx, byte ptr [eax + ?movie_media_coefficient_tables@@3UMediaCoefficientTableStorage@@A + 394h]
        mov edx, ebx
        shr ebx, 4
        and edx, 0fh
        xor eax, eax
        add edi, edx
        cmp ebx, 0
        je m5cf2f0_5cf4b7
        mov edx, edi
        mov ecx, edi
        shr edx, 5
        mov eax, dword ptr [ebp + edx*4]
        mov edx, dword ptr [ebp + edx*4 + 4]
        shld eax, edx, cl
        mov ecx, 20h
        sub ecx, ebx
        add edi, ebx
        shr eax, cl
        mov ecx, ebx
        dec ebx
        bt eax, ebx
        jb m5cf2f0_5cf4b7
        mov edx, 1
        shl edx, cl
        dec edx
        sub eax, edx
m5cf2f0_5cf4b7:
        mov ebx, dword ptr [esi + 100h]
        add eax, ebx
        mov dword ptr [esi + 100h], eax
        push 40h
        push offset ?movie_media_transform_workspace@@3UMediaTransformWorkspace@@A + 220h
        call ?media_load_block@@YA?AUMediaTransformRegisterContinuation@@XZ
        add esp, 8
        mov edx, edi
        shr edx, 5
        mov ecx, edi
        mov eax, dword ptr [ebp + edx*4]
        mov edx, dword ptr [ebp + edx*4 + 4]
        shld eax, edx, cl
        shr eax, 18h
        movzx ebx, byte ptr [eax + ?movie_media_coefficient_tables@@3UMediaCoefficientTableStorage@@A + 414h]
        mov edx, ebx
        shr ebx, 4
        and edx, 0fh
        xor eax, eax
        add edi, edx
        cmp ebx, 0
        je m5cf2f0_5cf530
        mov edx, edi
        mov ecx, edi
        shr edx, 5
        mov eax, dword ptr [ebp + edx*4]
        mov edx, dword ptr [ebp + edx*4 + 4]
        shld eax, edx, cl
        mov ecx, 20h
        sub ecx, ebx
        add edi, ebx
        shr eax, cl
        mov ecx, ebx
        dec ebx
        bt eax, ebx
        jb m5cf2f0_5cf530
        mov edx, 1
        shl edx, cl
        dec edx
        sub eax, edx
m5cf2f0_5cf530:
        mov ebx, dword ptr [esi + 104h]
        add eax, ebx
        mov dword ptr [esi + 104h], eax
        push 20h
        push offset ?movie_media_transform_workspace@@3UMediaTransformWorkspace@@A + 400h
        call ?media_load_block@@YA?AUMediaTransformRegisterContinuation@@XZ
        add esp, 8
        mov edx, edi
        shr edx, 5
        mov ecx, edi
        mov eax, dword ptr [ebp + edx*4]
        mov edx, dword ptr [ebp + edx*4 + 4]
        shld eax, edx, cl
        shr eax, 18h
        movzx ebx, byte ptr [eax + ?movie_media_coefficient_tables@@3UMediaCoefficientTableStorage@@A + 414h]
        mov edx, ebx
        shr ebx, 4
        and edx, 0fh
        xor eax, eax
        add edi, edx
        cmp ebx, 0
        je m5cf2f0_5cf5a9
        mov edx, edi
        mov ecx, edi
        shr edx, 5
        mov eax, dword ptr [ebp + edx*4]
        mov edx, dword ptr [ebp + edx*4 + 4]
        shld eax, edx, cl
        mov ecx, 20h
        sub ecx, ebx
        add edi, ebx
        shr eax, cl
        mov ecx, ebx
        dec ebx
        bt eax, ebx
        jb m5cf2f0_5cf5a9
        mov edx, 1
        shl edx, cl
        dec edx
        sub eax, edx
m5cf2f0_5cf5a9:
        mov ebx, dword ptr [esi + 108h]
        add eax, ebx
        mov dword ptr [esi + 108h], eax
        push 20h
        push offset ?movie_media_transform_workspace@@3UMediaTransformWorkspace@@A + 500h
        call ?media_load_block@@YA?AUMediaTransformRegisterContinuation@@XZ
        add esp, 8
        ret
?media_load_macroblock@@YA?AUMediaTransformRegisterContinuation@@PBEKAAUMediaDecoderContext@@@Z ENDP

; ORIGINAL: 0x005CF5C7 OutputPixelRow 0x005CF5C7-0x005CF852 FILE BYTE_EXACT
; RECOVERY_BINDING: v1 {"evidence": ["recovery/tasks/movie-decoder-owner-oct5.json", "pinned caller/body and shared-storage review; fresh VC6 public symbol", "Use the single MediaConversionTableStorage owner and its observed three 128-DWORD output banks; preserve the row's 8-pair lookup order. No independent table copy."], "reason": "Faithful semantic media decoder owner recovery with normalized custom-register helper interfaces. Original identities, spans and historical findings retained; no matching, runtime or game acceptance granted."}
; symbol    ?OutputPixelRow@@YAXAAUMediaConversionTableStorage@@PAHPBI2@Z
; TRIED: earlier homed into general.cpp (original TU unproved) 2026-09-03 and reverted for one reason:
; TRIED: zero-arg contract head - the body has no prologue and reads esi/edi/ebx as pre-loaded pointers with no load from any fixed address, i.e. a register-passing convention no standard C signature reproduces without __asm; recast as three explicit pointer params (diverges at instr #1, a normal push-args prologue vs none)
; Hand-written asm (EA uV decoder module): no prologue, esi/edi/ebx/ebp register inputs.
?OutputPixelRow@@YAXAAUMediaConversionTableStorage@@PAHPBI2@Z PROC PUBLIC
        mov ecx, dword ptr [edi]
        mov eax, dword ptr [esi]
        mov edx, dword ptr [esi + 4]
        shr eax, 11h
        mov ecx, dword ptr [ebx]
        shr edx, 11h
        mov ebp, dword ptr [ebx + 100h]
        shr ecx, 11h
        and eax, 7fh
        shr ebp, 11h
        and edx, 7fh
        and ecx, 7fh
        and ebp, 7fh
        mov eax, dword ptr [eax*4 + ?movie_media_conversion_tables@@3UMediaConversionTableStorage@@A + 10ch]
        mov edx, dword ptr [edx*4 + ?movie_media_conversion_tables@@3UMediaConversionTableStorage@@A + 10ch]
        mov ecx, dword ptr [ecx*4 + ?movie_media_conversion_tables@@3UMediaConversionTableStorage@@A + 50ch]
        mov ebp, dword ptr [ebp*4 + ?movie_media_conversion_tables@@3UMediaConversionTableStorage@@A + 30ch]
        add eax, ecx
        add edx, ecx
        add eax, ebp
        add edx, ebp
        mov dword ptr [edi], eax
        mov dword ptr [edi + 4], edx
        mov eax, dword ptr [esi + 8]
        mov edx, dword ptr [esi + 0ch]
        shr eax, 11h
        mov ecx, dword ptr [ebx + 4]
        shr edx, 11h
        mov ebp, dword ptr [ebx + 104h]
        shr ecx, 11h
        and eax, 7fh
        shr ebp, 11h
        and edx, 7fh
        and ecx, 7fh
        and ebp, 7fh
        mov eax, dword ptr [eax*4 + ?movie_media_conversion_tables@@3UMediaConversionTableStorage@@A + 10ch]
        mov edx, dword ptr [edx*4 + ?movie_media_conversion_tables@@3UMediaConversionTableStorage@@A + 10ch]
        mov ecx, dword ptr [ecx*4 + ?movie_media_conversion_tables@@3UMediaConversionTableStorage@@A + 50ch]
        mov ebp, dword ptr [ebp*4 + ?movie_media_conversion_tables@@3UMediaConversionTableStorage@@A + 30ch]
        add eax, ecx
        add edx, ecx
        add eax, ebp
        add edx, ebp
        mov dword ptr [edi + 8], eax
        mov dword ptr [edi + 0ch], edx
        mov eax, dword ptr [esi + 10h]
        mov edx, dword ptr [esi + 14h]
        shr eax, 11h
        mov ecx, dword ptr [ebx + 8]
        shr edx, 11h
        mov ebp, dword ptr [ebx + 108h]
        shr ecx, 11h
        and eax, 7fh
        shr ebp, 11h
        and edx, 7fh
        and ecx, 7fh
        and ebp, 7fh
        mov eax, dword ptr [eax*4 + ?movie_media_conversion_tables@@3UMediaConversionTableStorage@@A + 10ch]
        mov edx, dword ptr [edx*4 + ?movie_media_conversion_tables@@3UMediaConversionTableStorage@@A + 10ch]
        mov ecx, dword ptr [ecx*4 + ?movie_media_conversion_tables@@3UMediaConversionTableStorage@@A + 50ch]
        mov ebp, dword ptr [ebp*4 + ?movie_media_conversion_tables@@3UMediaConversionTableStorage@@A + 30ch]
        add eax, ecx
        add edx, ecx
        add eax, ebp
        add edx, ebp
        mov dword ptr [edi + 10h], eax
        mov dword ptr [edi + 14h], edx
        mov eax, dword ptr [esi + 18h]
        mov edx, dword ptr [esi + 1ch]
        shr eax, 11h
        mov ecx, dword ptr [ebx + 0ch]
        shr edx, 11h
        mov ebp, dword ptr [ebx + 10ch]
        shr ecx, 11h
        and eax, 7fh
        shr ebp, 11h
        and edx, 7fh
        and ecx, 7fh
        and ebp, 7fh
        mov eax, dword ptr [eax*4 + ?movie_media_conversion_tables@@3UMediaConversionTableStorage@@A + 10ch]
        mov edx, dword ptr [edx*4 + ?movie_media_conversion_tables@@3UMediaConversionTableStorage@@A + 10ch]
        mov ecx, dword ptr [ecx*4 + ?movie_media_conversion_tables@@3UMediaConversionTableStorage@@A + 50ch]
        mov ebp, dword ptr [ebp*4 + ?movie_media_conversion_tables@@3UMediaConversionTableStorage@@A + 30ch]
        add eax, ecx
        add edx, ecx
        add eax, ebp
        add edx, ebp
        mov dword ptr [edi + 18h], eax
        mov dword ptr [edi + 1ch], edx
        mov ecx, dword ptr [edi + 20h]
        mov eax, dword ptr [esi + 20h]
        mov edx, dword ptr [esi + 24h]
        shr eax, 11h
        mov ecx, dword ptr [ebx + 10h]
        shr edx, 11h
        mov ebp, dword ptr [ebx + 110h]
        shr ecx, 11h
        and eax, 7fh
        shr ebp, 11h
        and edx, 7fh
        and ecx, 7fh
        and ebp, 7fh
        mov eax, dword ptr [eax*4 + ?movie_media_conversion_tables@@3UMediaConversionTableStorage@@A + 10ch]
        mov edx, dword ptr [edx*4 + ?movie_media_conversion_tables@@3UMediaConversionTableStorage@@A + 10ch]
        mov ecx, dword ptr [ecx*4 + ?movie_media_conversion_tables@@3UMediaConversionTableStorage@@A + 50ch]
        mov ebp, dword ptr [ebp*4 + ?movie_media_conversion_tables@@3UMediaConversionTableStorage@@A + 30ch]
        add eax, ecx
        add edx, ecx
        add eax, ebp
        add edx, ebp
        mov dword ptr [edi + 20h], eax
        mov dword ptr [edi + 24h], edx
        mov eax, dword ptr [esi + 28h]
        mov edx, dword ptr [esi + 2ch]
        shr eax, 11h
        mov ecx, dword ptr [ebx + 14h]
        shr edx, 11h
        mov ebp, dword ptr [ebx + 114h]
        shr ecx, 11h
        and eax, 7fh
        shr ebp, 11h
        and edx, 7fh
        and ecx, 7fh
        and ebp, 7fh
        mov eax, dword ptr [eax*4 + ?movie_media_conversion_tables@@3UMediaConversionTableStorage@@A + 10ch]
        mov edx, dword ptr [edx*4 + ?movie_media_conversion_tables@@3UMediaConversionTableStorage@@A + 10ch]
        mov ecx, dword ptr [ecx*4 + ?movie_media_conversion_tables@@3UMediaConversionTableStorage@@A + 50ch]
        mov ebp, dword ptr [ebp*4 + ?movie_media_conversion_tables@@3UMediaConversionTableStorage@@A + 30ch]
        add eax, ecx
        add edx, ecx
        add eax, ebp
        add edx, ebp
        mov dword ptr [edi + 28h], eax
        mov dword ptr [edi + 2ch], edx
        mov eax, dword ptr [esi + 30h]
        mov edx, dword ptr [esi + 34h]
        shr eax, 11h
        mov ecx, dword ptr [ebx + 18h]
        shr edx, 11h
        mov ebp, dword ptr [ebx + 118h]
        shr ecx, 11h
        and eax, 7fh
        shr ebp, 11h
        and edx, 7fh
        and ecx, 7fh
        and ebp, 7fh
        mov eax, dword ptr [eax*4 + ?movie_media_conversion_tables@@3UMediaConversionTableStorage@@A + 10ch]
        mov edx, dword ptr [edx*4 + ?movie_media_conversion_tables@@3UMediaConversionTableStorage@@A + 10ch]
        mov ecx, dword ptr [ecx*4 + ?movie_media_conversion_tables@@3UMediaConversionTableStorage@@A + 50ch]
        mov ebp, dword ptr [ebp*4 + ?movie_media_conversion_tables@@3UMediaConversionTableStorage@@A + 30ch]
        add eax, ecx
        add edx, ecx
        add eax, ebp
        add edx, ebp
        mov dword ptr [edi + 30h], eax
        mov dword ptr [edi + 34h], edx
        mov eax, dword ptr [esi + 38h]
        mov edx, dword ptr [esi + 3ch]
        shr eax, 11h
        mov ecx, dword ptr [ebx + 1ch]
        shr edx, 11h
        mov ebp, dword ptr [ebx + 11ch]
        shr ecx, 11h
        and eax, 7fh
        shr ebp, 11h
        and edx, 7fh
        and ecx, 7fh
        and ebp, 7fh
        mov eax, dword ptr [eax*4 + ?movie_media_conversion_tables@@3UMediaConversionTableStorage@@A + 10ch]
        mov edx, dword ptr [edx*4 + ?movie_media_conversion_tables@@3UMediaConversionTableStorage@@A + 10ch]
        mov ecx, dword ptr [ecx*4 + ?movie_media_conversion_tables@@3UMediaConversionTableStorage@@A + 50ch]
        mov ebp, dword ptr [ebp*4 + ?movie_media_conversion_tables@@3UMediaConversionTableStorage@@A + 30ch]
        add eax, ecx
        add edx, ecx
        add eax, ebp
        add edx, ebp
        mov dword ptr [edi + 38h], eax
        mov dword ptr [edi + 3ch], edx
        ret
?OutputPixelRow@@YAXAAUMediaConversionTableStorage@@PAHPBI2@Z ENDP

; ORIGINAL: 0x005CF852 OutputPixelRow16 0x005CF852-0x005CFAED FILE BYTE_EXACT
; RECOVERY_BINDING: v1 {"evidence": ["recovery/tasks/movie-decoder-owner-oct5.json", "pinned caller/body and shared-storage review; fresh VC6 public symbol", "Use the same shared three-bank owner and lookup schedule as the 32-bit row, with the observed 16-bit destination stores."], "reason": "Faithful semantic media decoder owner recovery with normalized custom-register helper interfaces. Original identities, spans and historical findings retained; no matching, runtime or game acceptance granted."}
; symbol    ?OutputPixelRow16@@YAXAAUMediaConversionTableStorage@@PAFPBI2@Z
; TRIED: earlier homed into general.cpp (original TU unproved) 2026-09-03 and reverted for one reason:
; TRIED: zero-arg contract head - same register-in/register-out shape as 0x005CF5C7; recast as three explicit pointer params (diverges at instr #1, a normal push-args prologue vs none)
; Hand-written asm (EA uV decoder module): no prologue, esi/edi/ebx/ebp register inputs.
?OutputPixelRow16@@YAXAAUMediaConversionTableStorage@@PAFPBI2@Z PROC PUBLIC
        mov ecx, dword ptr [edi]
        mov eax, dword ptr [esi]
        mov edx, dword ptr [esi + 4]
        shr eax, 11h
        mov ecx, dword ptr [ebx]
        shr edx, 11h
        mov ebp, dword ptr [ebx + 100h]
        shr ecx, 11h
        and eax, 7fh
        shr ebp, 11h
        and edx, 7fh
        and ecx, 7fh
        and ebp, 7fh
        mov eax, dword ptr [eax*4 + ?movie_media_conversion_tables@@3UMediaConversionTableStorage@@A + 10ch]
        mov edx, dword ptr [edx*4 + ?movie_media_conversion_tables@@3UMediaConversionTableStorage@@A + 10ch]
        mov ecx, dword ptr [ecx*4 + ?movie_media_conversion_tables@@3UMediaConversionTableStorage@@A + 50ch]
        mov ebp, dword ptr [ebp*4 + ?movie_media_conversion_tables@@3UMediaConversionTableStorage@@A + 30ch]
        add eax, ecx
        add edx, ecx
        add eax, ebp
        add edx, ebp
        mov word ptr [edi], ax
        mov word ptr [edi + 2], dx
        mov eax, dword ptr [esi + 8]
        mov edx, dword ptr [esi + 0ch]
        shr eax, 11h
        mov ecx, dword ptr [ebx + 4]
        shr edx, 11h
        mov ebp, dword ptr [ebx + 104h]
        shr ecx, 11h
        and eax, 7fh
        shr ebp, 11h
        and edx, 7fh
        and ecx, 7fh
        and ebp, 7fh
        mov eax, dword ptr [eax*4 + ?movie_media_conversion_tables@@3UMediaConversionTableStorage@@A + 10ch]
        mov edx, dword ptr [edx*4 + ?movie_media_conversion_tables@@3UMediaConversionTableStorage@@A + 10ch]
        mov ecx, dword ptr [ecx*4 + ?movie_media_conversion_tables@@3UMediaConversionTableStorage@@A + 50ch]
        mov ebp, dword ptr [ebp*4 + ?movie_media_conversion_tables@@3UMediaConversionTableStorage@@A + 30ch]
        add eax, ecx
        add edx, ecx
        add eax, ebp
        add edx, ebp
        mov word ptr [edi + 4], ax
        mov word ptr [edi + 6], dx
        mov eax, dword ptr [esi + 10h]
        mov edx, dword ptr [esi + 14h]
        shr eax, 11h
        mov ecx, dword ptr [ebx + 8]
        shr edx, 11h
        mov ebp, dword ptr [ebx + 108h]
        shr ecx, 11h
        and eax, 7fh
        shr ebp, 11h
        and edx, 7fh
        and ecx, 7fh
        and ebp, 7fh
        mov eax, dword ptr [eax*4 + ?movie_media_conversion_tables@@3UMediaConversionTableStorage@@A + 10ch]
        mov edx, dword ptr [edx*4 + ?movie_media_conversion_tables@@3UMediaConversionTableStorage@@A + 10ch]
        mov ecx, dword ptr [ecx*4 + ?movie_media_conversion_tables@@3UMediaConversionTableStorage@@A + 50ch]
        mov ebp, dword ptr [ebp*4 + ?movie_media_conversion_tables@@3UMediaConversionTableStorage@@A + 30ch]
        add eax, ecx
        add edx, ecx
        add eax, ebp
        add edx, ebp
        mov word ptr [edi + 8], ax
        mov word ptr [edi + 0ah], dx
        mov eax, dword ptr [esi + 18h]
        mov edx, dword ptr [esi + 1ch]
        shr eax, 11h
        mov ecx, dword ptr [ebx + 0ch]
        shr edx, 11h
        mov ebp, dword ptr [ebx + 10ch]
        shr ecx, 11h
        and eax, 7fh
        shr ebp, 11h
        and edx, 7fh
        and ecx, 7fh
        and ebp, 7fh
        mov eax, dword ptr [eax*4 + ?movie_media_conversion_tables@@3UMediaConversionTableStorage@@A + 10ch]
        mov edx, dword ptr [edx*4 + ?movie_media_conversion_tables@@3UMediaConversionTableStorage@@A + 10ch]
        mov ecx, dword ptr [ecx*4 + ?movie_media_conversion_tables@@3UMediaConversionTableStorage@@A + 50ch]
        mov ebp, dword ptr [ebp*4 + ?movie_media_conversion_tables@@3UMediaConversionTableStorage@@A + 30ch]
        add eax, ecx
        add edx, ecx
        add eax, ebp
        add edx, ebp
        mov word ptr [edi + 0ch], ax
        mov word ptr [edi + 0eh], dx
        mov ecx, dword ptr [edi + 20h]
        mov eax, dword ptr [esi + 20h]
        mov edx, dword ptr [esi + 24h]
        shr eax, 11h
        mov ecx, dword ptr [ebx + 10h]
        shr edx, 11h
        mov ebp, dword ptr [ebx + 110h]
        shr ecx, 11h
        and eax, 7fh
        shr ebp, 11h
        and edx, 7fh
        and ecx, 7fh
        and ebp, 7fh
        mov eax, dword ptr [eax*4 + ?movie_media_conversion_tables@@3UMediaConversionTableStorage@@A + 10ch]
        mov edx, dword ptr [edx*4 + ?movie_media_conversion_tables@@3UMediaConversionTableStorage@@A + 10ch]
        mov ecx, dword ptr [ecx*4 + ?movie_media_conversion_tables@@3UMediaConversionTableStorage@@A + 50ch]
        mov ebp, dword ptr [ebp*4 + ?movie_media_conversion_tables@@3UMediaConversionTableStorage@@A + 30ch]
        add eax, ecx
        add edx, ecx
        add eax, ebp
        add edx, ebp
        mov word ptr [edi + 10h], ax
        mov word ptr [edi + 12h], dx
        mov eax, dword ptr [esi + 28h]
        mov edx, dword ptr [esi + 2ch]
        shr eax, 11h
        mov ecx, dword ptr [ebx + 14h]
        shr edx, 11h
        mov ebp, dword ptr [ebx + 114h]
        shr ecx, 11h
        and eax, 7fh
        shr ebp, 11h
        and edx, 7fh
        and ecx, 7fh
        and ebp, 7fh
        mov eax, dword ptr [eax*4 + ?movie_media_conversion_tables@@3UMediaConversionTableStorage@@A + 10ch]
        mov edx, dword ptr [edx*4 + ?movie_media_conversion_tables@@3UMediaConversionTableStorage@@A + 10ch]
        mov ecx, dword ptr [ecx*4 + ?movie_media_conversion_tables@@3UMediaConversionTableStorage@@A + 50ch]
        mov ebp, dword ptr [ebp*4 + ?movie_media_conversion_tables@@3UMediaConversionTableStorage@@A + 30ch]
        add eax, ecx
        add edx, ecx
        add eax, ebp
        add edx, ebp
        mov word ptr [edi + 14h], ax
        mov word ptr [edi + 16h], dx
        mov eax, dword ptr [esi + 30h]
        mov edx, dword ptr [esi + 34h]
        shr eax, 11h
        mov ecx, dword ptr [ebx + 18h]
        shr edx, 11h
        mov ebp, dword ptr [ebx + 118h]
        shr ecx, 11h
        and eax, 7fh
        shr ebp, 11h
        and edx, 7fh
        and ecx, 7fh
        and ebp, 7fh
        mov eax, dword ptr [eax*4 + ?movie_media_conversion_tables@@3UMediaConversionTableStorage@@A + 10ch]
        mov edx, dword ptr [edx*4 + ?movie_media_conversion_tables@@3UMediaConversionTableStorage@@A + 10ch]
        mov ecx, dword ptr [ecx*4 + ?movie_media_conversion_tables@@3UMediaConversionTableStorage@@A + 50ch]
        mov ebp, dword ptr [ebp*4 + ?movie_media_conversion_tables@@3UMediaConversionTableStorage@@A + 30ch]
        add eax, ecx
        add edx, ecx
        add eax, ebp
        add edx, ebp
        mov word ptr [edi + 18h], ax
        mov word ptr [edi + 1ah], dx
        mov eax, dword ptr [esi + 38h]
        mov edx, dword ptr [esi + 3ch]
        shr eax, 11h
        mov ecx, dword ptr [ebx + 1ch]
        shr edx, 11h
        mov ebp, dword ptr [ebx + 11ch]
        shr ecx, 11h
        and eax, 7fh
        shr ebp, 11h
        and edx, 7fh
        and ecx, 7fh
        and ebp, 7fh
        mov eax, dword ptr [eax*4 + ?movie_media_conversion_tables@@3UMediaConversionTableStorage@@A + 10ch]
        mov edx, dword ptr [edx*4 + ?movie_media_conversion_tables@@3UMediaConversionTableStorage@@A + 10ch]
        mov ecx, dword ptr [ecx*4 + ?movie_media_conversion_tables@@3UMediaConversionTableStorage@@A + 50ch]
        mov ebp, dword ptr [ebp*4 + ?movie_media_conversion_tables@@3UMediaConversionTableStorage@@A + 30ch]
        add eax, ecx
        add edx, ecx
        add eax, ebp
        add edx, ebp
        mov word ptr [edi + 1ch], ax
        mov word ptr [edi + 1eh], dx
        ret
?OutputPixelRow16@@YAXAAUMediaConversionTableStorage@@PAFPBI2@Z ENDP

; ORIGINAL: 0x005CFAED sub_5cfaed 0x005CFAED-0x005D02CC FILE BYTE_EXACT
; TRIED: signature changed to (unsigned char *, int, int) - the disasm reads 3 stack args ([esp+0x38] at entry, [esp+0x20]/[esp+0x24] after the scratch frame is released), not the 0-arg contract. The body is a mechanically-generated 1:1 transcription (script-derived from the raw disassembly, not hand-typed, to avoid transcription error over ~150 near-identical calls): 6x (media_load_block(); 8x media_idct_first_pass; 8x media_idct_second_pass) then 16x OutputPixelRow with an `edi` accumulator stepped by param3. media_idct_first_pass/media_idct_second_pass/OutputPixelRow all pass their SECOND (and for OutputPixelRow, first/third) operand through ESI/EDI/EBX with NO stack push at those call sites - a register convention this rewrite cannot reproduce without inline asm (banned), so it passes the same values as ordinary arguments instead. Low similarity (sim ~0.1-0.3 across all four builds) is a direct, expected consequence of that convention mismatch, not a structural error - every call target, argument value and order is transcribed 1:1 from the disassembly. Landed for coverage; TRIED as byte-exact without __asm.
; symbol    ?media_decode_tile_32@@YAXPAE0H@Z
; kind      game
; Hand-written asm (EA uV decoder module): saves ecx/edx with the callee-saved set, register-convention callees.
?media_decode_tile_32@@YAXPAE0H@Z PROC PUBLIC
        push ebx
        push ecx
        push edx
        push esi
        push edi
        push ebp
        sub esp, 1ch
        mov esi, dword ptr [esp + 38h]
        xor eax, eax
        mov al, byte ptr [esi]
        inc esi
        mov dword ptr [?movie_media_conversion_tables@@3UMediaConversionTableStorage@@A + 100h], esi
        mov dword ptr [?movie_media_conversion_tables@@3UMediaConversionTableStorage@@A + 108h], eax
        mov dword ptr [?movie_media_conversion_tables@@3UMediaConversionTableStorage@@A + 104h], 8
        call ?media_load_block@@YA?AUMediaTransformRegisterContinuation@@XZ
        mov esi, offset ?movie_media_transform_workspace@@3UMediaTransformWorkspace@@A + 600h
        mov dword ptr [esp], offset ?movie_media_transform_workspace@@3UMediaTransformWorkspace@@A + 700h
        call _media_idct_first_pass
        mov esi, offset ?movie_media_transform_workspace@@3UMediaTransformWorkspace@@A + 620h
        mov dword ptr [esp], offset ?movie_media_transform_workspace@@3UMediaTransformWorkspace@@A + 704h
        call _media_idct_first_pass
        mov esi, offset ?movie_media_transform_workspace@@3UMediaTransformWorkspace@@A + 640h
        mov dword ptr [esp], offset ?movie_media_transform_workspace@@3UMediaTransformWorkspace@@A + 708h
        call _media_idct_first_pass
        mov esi, offset ?movie_media_transform_workspace@@3UMediaTransformWorkspace@@A + 660h
        mov dword ptr [esp], offset ?movie_media_transform_workspace@@3UMediaTransformWorkspace@@A + 70ch
        call _media_idct_first_pass
        mov esi, offset ?movie_media_transform_workspace@@3UMediaTransformWorkspace@@A + 680h
        mov dword ptr [esp], offset ?movie_media_transform_workspace@@3UMediaTransformWorkspace@@A + 710h
        call _media_idct_first_pass
        mov esi, offset ?movie_media_transform_workspace@@3UMediaTransformWorkspace@@A + 6a0h
        mov dword ptr [esp], offset ?movie_media_transform_workspace@@3UMediaTransformWorkspace@@A + 714h
        call _media_idct_first_pass
        mov esi, offset ?movie_media_transform_workspace@@3UMediaTransformWorkspace@@A + 6c0h
        mov dword ptr [esp], offset ?movie_media_transform_workspace@@3UMediaTransformWorkspace@@A + 718h
        call _media_idct_first_pass
        mov esi, offset ?movie_media_transform_workspace@@3UMediaTransformWorkspace@@A + 6e0h
        mov dword ptr [esp], offset ?movie_media_transform_workspace@@3UMediaTransformWorkspace@@A + 71ch
        call _media_idct_first_pass
        mov esi, offset ?movie_media_transform_workspace@@3UMediaTransformWorkspace@@A + 700h
        mov dword ptr [esp], offset ?movie_media_transform_workspace@@3UMediaTransformWorkspace@@A
        call _media_idct_second_pass
        mov esi, offset ?movie_media_transform_workspace@@3UMediaTransformWorkspace@@A + 724h
        mov dword ptr [esp], offset ?movie_media_transform_workspace@@3UMediaTransformWorkspace@@A + 40h
        call _media_idct_second_pass
        mov esi, offset ?movie_media_transform_workspace@@3UMediaTransformWorkspace@@A + 748h
        mov dword ptr [esp], offset ?movie_media_transform_workspace@@3UMediaTransformWorkspace@@A + 80h
        call _media_idct_second_pass
        mov esi, offset ?movie_media_transform_workspace@@3UMediaTransformWorkspace@@A + 76ch
        mov dword ptr [esp], offset ?movie_media_transform_workspace@@3UMediaTransformWorkspace@@A + 0c0h
        call _media_idct_second_pass
        mov esi, offset ?movie_media_transform_workspace@@3UMediaTransformWorkspace@@A + 790h
        mov dword ptr [esp], offset ?movie_media_transform_workspace@@3UMediaTransformWorkspace@@A + 100h
        call _media_idct_second_pass
        mov esi, offset ?movie_media_transform_workspace@@3UMediaTransformWorkspace@@A + 7b4h
        mov dword ptr [esp], offset ?movie_media_transform_workspace@@3UMediaTransformWorkspace@@A + 140h
        call _media_idct_second_pass
        mov esi, offset ?movie_media_transform_workspace@@3UMediaTransformWorkspace@@A + 7d8h
        mov dword ptr [esp], offset ?movie_media_transform_workspace@@3UMediaTransformWorkspace@@A + 180h
        call _media_idct_second_pass
        mov esi, offset ?movie_media_transform_workspace@@3UMediaTransformWorkspace@@A + 7fch
        mov dword ptr [esp], offset ?movie_media_transform_workspace@@3UMediaTransformWorkspace@@A + 1c0h
        call _media_idct_second_pass
        call ?media_load_block@@YA?AUMediaTransformRegisterContinuation@@XZ
        mov esi, offset ?movie_media_transform_workspace@@3UMediaTransformWorkspace@@A + 600h
        mov dword ptr [esp], offset ?movie_media_transform_workspace@@3UMediaTransformWorkspace@@A + 700h
        call _media_idct_first_pass
        mov esi, offset ?movie_media_transform_workspace@@3UMediaTransformWorkspace@@A + 620h
        mov dword ptr [esp], offset ?movie_media_transform_workspace@@3UMediaTransformWorkspace@@A + 704h
        call _media_idct_first_pass
        mov esi, offset ?movie_media_transform_workspace@@3UMediaTransformWorkspace@@A + 640h
        mov dword ptr [esp], offset ?movie_media_transform_workspace@@3UMediaTransformWorkspace@@A + 708h
        call _media_idct_first_pass
        mov esi, offset ?movie_media_transform_workspace@@3UMediaTransformWorkspace@@A + 660h
        mov dword ptr [esp], offset ?movie_media_transform_workspace@@3UMediaTransformWorkspace@@A + 70ch
        call _media_idct_first_pass
        mov esi, offset ?movie_media_transform_workspace@@3UMediaTransformWorkspace@@A + 680h
        mov dword ptr [esp], offset ?movie_media_transform_workspace@@3UMediaTransformWorkspace@@A + 710h
        call _media_idct_first_pass
        mov esi, offset ?movie_media_transform_workspace@@3UMediaTransformWorkspace@@A + 6a0h
        mov dword ptr [esp], offset ?movie_media_transform_workspace@@3UMediaTransformWorkspace@@A + 714h
        call _media_idct_first_pass
        mov esi, offset ?movie_media_transform_workspace@@3UMediaTransformWorkspace@@A + 6c0h
        mov dword ptr [esp], offset ?movie_media_transform_workspace@@3UMediaTransformWorkspace@@A + 718h
        call _media_idct_first_pass
        mov esi, offset ?movie_media_transform_workspace@@3UMediaTransformWorkspace@@A + 6e0h
        mov dword ptr [esp], offset ?movie_media_transform_workspace@@3UMediaTransformWorkspace@@A + 71ch
        call _media_idct_first_pass
        mov esi, offset ?movie_media_transform_workspace@@3UMediaTransformWorkspace@@A + 700h
        mov dword ptr [esp], offset ?movie_media_transform_workspace@@3UMediaTransformWorkspace@@A + 20h
        call _media_idct_second_pass
        mov esi, offset ?movie_media_transform_workspace@@3UMediaTransformWorkspace@@A + 724h
        mov dword ptr [esp], offset ?movie_media_transform_workspace@@3UMediaTransformWorkspace@@A + 60h
        call _media_idct_second_pass
        mov esi, offset ?movie_media_transform_workspace@@3UMediaTransformWorkspace@@A + 748h
        mov dword ptr [esp], offset ?movie_media_transform_workspace@@3UMediaTransformWorkspace@@A + 0a0h
        call _media_idct_second_pass
        mov esi, offset ?movie_media_transform_workspace@@3UMediaTransformWorkspace@@A + 76ch
        mov dword ptr [esp], offset ?movie_media_transform_workspace@@3UMediaTransformWorkspace@@A + 0e0h
        call _media_idct_second_pass
        mov esi, offset ?movie_media_transform_workspace@@3UMediaTransformWorkspace@@A + 790h
        mov dword ptr [esp], offset ?movie_media_transform_workspace@@3UMediaTransformWorkspace@@A + 120h
        call _media_idct_second_pass
        mov esi, offset ?movie_media_transform_workspace@@3UMediaTransformWorkspace@@A + 7b4h
        mov dword ptr [esp], offset ?movie_media_transform_workspace@@3UMediaTransformWorkspace@@A + 160h
        call _media_idct_second_pass
        mov esi, offset ?movie_media_transform_workspace@@3UMediaTransformWorkspace@@A + 7d8h
        mov dword ptr [esp], offset ?movie_media_transform_workspace@@3UMediaTransformWorkspace@@A + 1a0h
        call _media_idct_second_pass
        mov esi, offset ?movie_media_transform_workspace@@3UMediaTransformWorkspace@@A + 7fch
        mov dword ptr [esp], offset ?movie_media_transform_workspace@@3UMediaTransformWorkspace@@A + 1e0h
        call _media_idct_second_pass
        call ?media_load_block@@YA?AUMediaTransformRegisterContinuation@@XZ
        mov esi, offset ?movie_media_transform_workspace@@3UMediaTransformWorkspace@@A + 600h
        mov dword ptr [esp], offset ?movie_media_transform_workspace@@3UMediaTransformWorkspace@@A + 700h
        call _media_idct_first_pass
        mov esi, offset ?movie_media_transform_workspace@@3UMediaTransformWorkspace@@A + 620h
        mov dword ptr [esp], offset ?movie_media_transform_workspace@@3UMediaTransformWorkspace@@A + 704h
        call _media_idct_first_pass
        mov esi, offset ?movie_media_transform_workspace@@3UMediaTransformWorkspace@@A + 640h
        mov dword ptr [esp], offset ?movie_media_transform_workspace@@3UMediaTransformWorkspace@@A + 708h
        call _media_idct_first_pass
        mov esi, offset ?movie_media_transform_workspace@@3UMediaTransformWorkspace@@A + 660h
        mov dword ptr [esp], offset ?movie_media_transform_workspace@@3UMediaTransformWorkspace@@A + 70ch
        call _media_idct_first_pass
        mov esi, offset ?movie_media_transform_workspace@@3UMediaTransformWorkspace@@A + 680h
        mov dword ptr [esp], offset ?movie_media_transform_workspace@@3UMediaTransformWorkspace@@A + 710h
        call _media_idct_first_pass
        mov esi, offset ?movie_media_transform_workspace@@3UMediaTransformWorkspace@@A + 6a0h
        mov dword ptr [esp], offset ?movie_media_transform_workspace@@3UMediaTransformWorkspace@@A + 714h
        call _media_idct_first_pass
        mov esi, offset ?movie_media_transform_workspace@@3UMediaTransformWorkspace@@A + 6c0h
        mov dword ptr [esp], offset ?movie_media_transform_workspace@@3UMediaTransformWorkspace@@A + 718h
        call _media_idct_first_pass
        mov esi, offset ?movie_media_transform_workspace@@3UMediaTransformWorkspace@@A + 6e0h
        mov dword ptr [esp], offset ?movie_media_transform_workspace@@3UMediaTransformWorkspace@@A + 71ch
        call _media_idct_first_pass
        mov esi, offset ?movie_media_transform_workspace@@3UMediaTransformWorkspace@@A + 700h
        mov dword ptr [esp], offset ?movie_media_transform_workspace@@3UMediaTransformWorkspace@@A + 200h
        call _media_idct_second_pass
        mov esi, offset ?movie_media_transform_workspace@@3UMediaTransformWorkspace@@A + 724h
        mov dword ptr [esp], offset ?movie_media_transform_workspace@@3UMediaTransformWorkspace@@A + 240h
        call _media_idct_second_pass
        mov esi, offset ?movie_media_transform_workspace@@3UMediaTransformWorkspace@@A + 748h
        mov dword ptr [esp], offset ?movie_media_transform_workspace@@3UMediaTransformWorkspace@@A + 280h
        call _media_idct_second_pass
        mov esi, offset ?movie_media_transform_workspace@@3UMediaTransformWorkspace@@A + 76ch
        mov dword ptr [esp], offset ?movie_media_transform_workspace@@3UMediaTransformWorkspace@@A + 2c0h
        call _media_idct_second_pass
        mov esi, offset ?movie_media_transform_workspace@@3UMediaTransformWorkspace@@A + 790h
        mov dword ptr [esp], offset ?movie_media_transform_workspace@@3UMediaTransformWorkspace@@A + 300h
        call _media_idct_second_pass
        mov esi, offset ?movie_media_transform_workspace@@3UMediaTransformWorkspace@@A + 7b4h
        mov dword ptr [esp], offset ?movie_media_transform_workspace@@3UMediaTransformWorkspace@@A + 340h
        call _media_idct_second_pass
        mov esi, offset ?movie_media_transform_workspace@@3UMediaTransformWorkspace@@A + 7d8h
        mov dword ptr [esp], offset ?movie_media_transform_workspace@@3UMediaTransformWorkspace@@A + 380h
        call _media_idct_second_pass
        mov esi, offset ?movie_media_transform_workspace@@3UMediaTransformWorkspace@@A + 7fch
        mov dword ptr [esp], offset ?movie_media_transform_workspace@@3UMediaTransformWorkspace@@A + 3c0h
        call _media_idct_second_pass
        call ?media_load_block@@YA?AUMediaTransformRegisterContinuation@@XZ
        mov esi, offset ?movie_media_transform_workspace@@3UMediaTransformWorkspace@@A + 600h
        mov dword ptr [esp], offset ?movie_media_transform_workspace@@3UMediaTransformWorkspace@@A + 700h
        call _media_idct_first_pass
        mov esi, offset ?movie_media_transform_workspace@@3UMediaTransformWorkspace@@A + 620h
        mov dword ptr [esp], offset ?movie_media_transform_workspace@@3UMediaTransformWorkspace@@A + 704h
        call _media_idct_first_pass
        mov esi, offset ?movie_media_transform_workspace@@3UMediaTransformWorkspace@@A + 640h
        mov dword ptr [esp], offset ?movie_media_transform_workspace@@3UMediaTransformWorkspace@@A + 708h
        call _media_idct_first_pass
        mov esi, offset ?movie_media_transform_workspace@@3UMediaTransformWorkspace@@A + 660h
        mov dword ptr [esp], offset ?movie_media_transform_workspace@@3UMediaTransformWorkspace@@A + 70ch
        call _media_idct_first_pass
        mov esi, offset ?movie_media_transform_workspace@@3UMediaTransformWorkspace@@A + 680h
        mov dword ptr [esp], offset ?movie_media_transform_workspace@@3UMediaTransformWorkspace@@A + 710h
        call _media_idct_first_pass
        mov esi, offset ?movie_media_transform_workspace@@3UMediaTransformWorkspace@@A + 6a0h
        mov dword ptr [esp], offset ?movie_media_transform_workspace@@3UMediaTransformWorkspace@@A + 714h
        call _media_idct_first_pass
        mov esi, offset ?movie_media_transform_workspace@@3UMediaTransformWorkspace@@A + 6c0h
        mov dword ptr [esp], offset ?movie_media_transform_workspace@@3UMediaTransformWorkspace@@A + 718h
        call _media_idct_first_pass
        mov esi, offset ?movie_media_transform_workspace@@3UMediaTransformWorkspace@@A + 6e0h
        mov dword ptr [esp], offset ?movie_media_transform_workspace@@3UMediaTransformWorkspace@@A + 71ch
        call _media_idct_first_pass
        mov esi, offset ?movie_media_transform_workspace@@3UMediaTransformWorkspace@@A + 700h
        mov dword ptr [esp], offset ?movie_media_transform_workspace@@3UMediaTransformWorkspace@@A + 220h
        call _media_idct_second_pass
        mov esi, offset ?movie_media_transform_workspace@@3UMediaTransformWorkspace@@A + 724h
        mov dword ptr [esp], offset ?movie_media_transform_workspace@@3UMediaTransformWorkspace@@A + 260h
        call _media_idct_second_pass
        mov esi, offset ?movie_media_transform_workspace@@3UMediaTransformWorkspace@@A + 748h
        mov dword ptr [esp], offset ?movie_media_transform_workspace@@3UMediaTransformWorkspace@@A + 2a0h
        call _media_idct_second_pass
        mov esi, offset ?movie_media_transform_workspace@@3UMediaTransformWorkspace@@A + 76ch
        mov dword ptr [esp], offset ?movie_media_transform_workspace@@3UMediaTransformWorkspace@@A + 2e0h
        call _media_idct_second_pass
        mov esi, offset ?movie_media_transform_workspace@@3UMediaTransformWorkspace@@A + 790h
        mov dword ptr [esp], offset ?movie_media_transform_workspace@@3UMediaTransformWorkspace@@A + 320h
        call _media_idct_second_pass
        mov esi, offset ?movie_media_transform_workspace@@3UMediaTransformWorkspace@@A + 7b4h
        mov dword ptr [esp], offset ?movie_media_transform_workspace@@3UMediaTransformWorkspace@@A + 360h
        call _media_idct_second_pass
        mov esi, offset ?movie_media_transform_workspace@@3UMediaTransformWorkspace@@A + 7d8h
        mov dword ptr [esp], offset ?movie_media_transform_workspace@@3UMediaTransformWorkspace@@A + 3a0h
        call _media_idct_second_pass
        mov esi, offset ?movie_media_transform_workspace@@3UMediaTransformWorkspace@@A + 7fch
        mov dword ptr [esp], offset ?movie_media_transform_workspace@@3UMediaTransformWorkspace@@A + 3e0h
        call _media_idct_second_pass
        call ?media_load_block@@YA?AUMediaTransformRegisterContinuation@@XZ
        mov esi, offset ?movie_media_transform_workspace@@3UMediaTransformWorkspace@@A + 600h
        mov dword ptr [esp], offset ?movie_media_transform_workspace@@3UMediaTransformWorkspace@@A + 700h
        call _media_idct_first_pass
        mov esi, offset ?movie_media_transform_workspace@@3UMediaTransformWorkspace@@A + 620h
        mov dword ptr [esp], offset ?movie_media_transform_workspace@@3UMediaTransformWorkspace@@A + 704h
        call _media_idct_first_pass
        mov esi, offset ?movie_media_transform_workspace@@3UMediaTransformWorkspace@@A + 640h
        mov dword ptr [esp], offset ?movie_media_transform_workspace@@3UMediaTransformWorkspace@@A + 708h
        call _media_idct_first_pass
        mov esi, offset ?movie_media_transform_workspace@@3UMediaTransformWorkspace@@A + 660h
        mov dword ptr [esp], offset ?movie_media_transform_workspace@@3UMediaTransformWorkspace@@A + 70ch
        call _media_idct_first_pass
        mov esi, offset ?movie_media_transform_workspace@@3UMediaTransformWorkspace@@A + 680h
        mov dword ptr [esp], offset ?movie_media_transform_workspace@@3UMediaTransformWorkspace@@A + 710h
        call _media_idct_first_pass
        mov esi, offset ?movie_media_transform_workspace@@3UMediaTransformWorkspace@@A + 6a0h
        mov dword ptr [esp], offset ?movie_media_transform_workspace@@3UMediaTransformWorkspace@@A + 714h
        call _media_idct_first_pass
        mov esi, offset ?movie_media_transform_workspace@@3UMediaTransformWorkspace@@A + 6c0h
        mov dword ptr [esp], offset ?movie_media_transform_workspace@@3UMediaTransformWorkspace@@A + 718h
        call _media_idct_first_pass
        mov esi, offset ?movie_media_transform_workspace@@3UMediaTransformWorkspace@@A + 6e0h
        mov dword ptr [esp], offset ?movie_media_transform_workspace@@3UMediaTransformWorkspace@@A + 71ch
        call _media_idct_first_pass
        mov esi, offset ?movie_media_transform_workspace@@3UMediaTransformWorkspace@@A + 700h
        mov dword ptr [esp], offset ?movie_media_transform_workspace@@3UMediaTransformWorkspace@@A + 400h
        call _media_idct_second_pass
        mov esi, offset ?movie_media_transform_workspace@@3UMediaTransformWorkspace@@A + 724h
        mov dword ptr [esp], offset ?movie_media_transform_workspace@@3UMediaTransformWorkspace@@A + 420h
        call _media_idct_second_pass
        mov esi, offset ?movie_media_transform_workspace@@3UMediaTransformWorkspace@@A + 748h
        mov dword ptr [esp], offset ?movie_media_transform_workspace@@3UMediaTransformWorkspace@@A + 440h
        call _media_idct_second_pass
        mov esi, offset ?movie_media_transform_workspace@@3UMediaTransformWorkspace@@A + 76ch
        mov dword ptr [esp], offset ?movie_media_transform_workspace@@3UMediaTransformWorkspace@@A + 460h
        call _media_idct_second_pass
        mov esi, offset ?movie_media_transform_workspace@@3UMediaTransformWorkspace@@A + 790h
        mov dword ptr [esp], offset ?movie_media_transform_workspace@@3UMediaTransformWorkspace@@A + 480h
        call _media_idct_second_pass
        mov esi, offset ?movie_media_transform_workspace@@3UMediaTransformWorkspace@@A + 7b4h
        mov dword ptr [esp], offset ?movie_media_transform_workspace@@3UMediaTransformWorkspace@@A + 4a0h
        call _media_idct_second_pass
        mov esi, offset ?movie_media_transform_workspace@@3UMediaTransformWorkspace@@A + 7d8h
        mov dword ptr [esp], offset ?movie_media_transform_workspace@@3UMediaTransformWorkspace@@A + 4c0h
        call _media_idct_second_pass
        mov esi, offset ?movie_media_transform_workspace@@3UMediaTransformWorkspace@@A + 7fch
        mov dword ptr [esp], offset ?movie_media_transform_workspace@@3UMediaTransformWorkspace@@A + 4e0h
        call _media_idct_second_pass
        call ?media_load_block@@YA?AUMediaTransformRegisterContinuation@@XZ
        mov esi, offset ?movie_media_transform_workspace@@3UMediaTransformWorkspace@@A + 600h
        mov dword ptr [esp], offset ?movie_media_transform_workspace@@3UMediaTransformWorkspace@@A + 700h
        call _media_idct_first_pass
        mov esi, offset ?movie_media_transform_workspace@@3UMediaTransformWorkspace@@A + 620h
        mov dword ptr [esp], offset ?movie_media_transform_workspace@@3UMediaTransformWorkspace@@A + 704h
        call _media_idct_first_pass
        mov esi, offset ?movie_media_transform_workspace@@3UMediaTransformWorkspace@@A + 640h
        mov dword ptr [esp], offset ?movie_media_transform_workspace@@3UMediaTransformWorkspace@@A + 708h
        call _media_idct_first_pass
        mov esi, offset ?movie_media_transform_workspace@@3UMediaTransformWorkspace@@A + 660h
        mov dword ptr [esp], offset ?movie_media_transform_workspace@@3UMediaTransformWorkspace@@A + 70ch
        call _media_idct_first_pass
        mov esi, offset ?movie_media_transform_workspace@@3UMediaTransformWorkspace@@A + 680h
        mov dword ptr [esp], offset ?movie_media_transform_workspace@@3UMediaTransformWorkspace@@A + 710h
        call _media_idct_first_pass
        mov esi, offset ?movie_media_transform_workspace@@3UMediaTransformWorkspace@@A + 6a0h
        mov dword ptr [esp], offset ?movie_media_transform_workspace@@3UMediaTransformWorkspace@@A + 714h
        call _media_idct_first_pass
        mov esi, offset ?movie_media_transform_workspace@@3UMediaTransformWorkspace@@A + 6c0h
        mov dword ptr [esp], offset ?movie_media_transform_workspace@@3UMediaTransformWorkspace@@A + 718h
        call _media_idct_first_pass
        mov esi, offset ?movie_media_transform_workspace@@3UMediaTransformWorkspace@@A + 6e0h
        mov dword ptr [esp], offset ?movie_media_transform_workspace@@3UMediaTransformWorkspace@@A + 71ch
        call _media_idct_first_pass
        mov esi, offset ?movie_media_transform_workspace@@3UMediaTransformWorkspace@@A + 700h
        mov dword ptr [esp], offset ?movie_media_transform_workspace@@3UMediaTransformWorkspace@@A + 500h
        call _media_idct_second_pass
        mov esi, offset ?movie_media_transform_workspace@@3UMediaTransformWorkspace@@A + 724h
        mov dword ptr [esp], offset ?movie_media_transform_workspace@@3UMediaTransformWorkspace@@A + 520h
        call _media_idct_second_pass
        mov esi, offset ?movie_media_transform_workspace@@3UMediaTransformWorkspace@@A + 748h
        mov dword ptr [esp], offset ?movie_media_transform_workspace@@3UMediaTransformWorkspace@@A + 540h
        call _media_idct_second_pass
        mov esi, offset ?movie_media_transform_workspace@@3UMediaTransformWorkspace@@A + 76ch
        mov dword ptr [esp], offset ?movie_media_transform_workspace@@3UMediaTransformWorkspace@@A + 560h
        call _media_idct_second_pass
        mov esi, offset ?movie_media_transform_workspace@@3UMediaTransformWorkspace@@A + 790h
        mov dword ptr [esp], offset ?movie_media_transform_workspace@@3UMediaTransformWorkspace@@A + 580h
        call _media_idct_second_pass
        mov esi, offset ?movie_media_transform_workspace@@3UMediaTransformWorkspace@@A + 7b4h
        mov dword ptr [esp], offset ?movie_media_transform_workspace@@3UMediaTransformWorkspace@@A + 5a0h
        call _media_idct_second_pass
        mov esi, offset ?movie_media_transform_workspace@@3UMediaTransformWorkspace@@A + 7d8h
        mov dword ptr [esp], offset ?movie_media_transform_workspace@@3UMediaTransformWorkspace@@A + 5c0h
        call _media_idct_second_pass
        mov esi, offset ?movie_media_transform_workspace@@3UMediaTransformWorkspace@@A + 7fch
        mov dword ptr [esp], offset ?movie_media_transform_workspace@@3UMediaTransformWorkspace@@A + 5e0h
        call _media_idct_second_pass
        add esp, 1ch
        mov edi, dword ptr [esp + 20h]
        mov esi, offset ?movie_media_transform_workspace@@3UMediaTransformWorkspace@@A
        mov ebx, offset ?movie_media_transform_workspace@@3UMediaTransformWorkspace@@A + 400h
        call ?OutputPixelRow@@YAXAAUMediaConversionTableStorage@@PAHPBI2@Z
        add edi, dword ptr [esp + 24h]
        mov esi, offset ?movie_media_transform_workspace@@3UMediaTransformWorkspace@@A + 40h
        mov ebx, offset ?movie_media_transform_workspace@@3UMediaTransformWorkspace@@A + 400h
        call ?OutputPixelRow@@YAXAAUMediaConversionTableStorage@@PAHPBI2@Z
        add edi, dword ptr [esp + 24h]
        mov esi, offset ?movie_media_transform_workspace@@3UMediaTransformWorkspace@@A + 80h
        mov ebx, offset ?movie_media_transform_workspace@@3UMediaTransformWorkspace@@A + 420h
        call ?OutputPixelRow@@YAXAAUMediaConversionTableStorage@@PAHPBI2@Z
        add edi, dword ptr [esp + 24h]
        mov esi, offset ?movie_media_transform_workspace@@3UMediaTransformWorkspace@@A + 0c0h
        mov ebx, offset ?movie_media_transform_workspace@@3UMediaTransformWorkspace@@A + 420h
        call ?OutputPixelRow@@YAXAAUMediaConversionTableStorage@@PAHPBI2@Z
        add edi, dword ptr [esp + 24h]
        mov esi, offset ?movie_media_transform_workspace@@3UMediaTransformWorkspace@@A + 100h
        mov ebx, offset ?movie_media_transform_workspace@@3UMediaTransformWorkspace@@A + 440h
        call ?OutputPixelRow@@YAXAAUMediaConversionTableStorage@@PAHPBI2@Z
        add edi, dword ptr [esp + 24h]
        mov esi, offset ?movie_media_transform_workspace@@3UMediaTransformWorkspace@@A + 140h
        mov ebx, offset ?movie_media_transform_workspace@@3UMediaTransformWorkspace@@A + 440h
        call ?OutputPixelRow@@YAXAAUMediaConversionTableStorage@@PAHPBI2@Z
        add edi, dword ptr [esp + 24h]
        mov esi, offset ?movie_media_transform_workspace@@3UMediaTransformWorkspace@@A + 180h
        mov ebx, offset ?movie_media_transform_workspace@@3UMediaTransformWorkspace@@A + 460h
        call ?OutputPixelRow@@YAXAAUMediaConversionTableStorage@@PAHPBI2@Z
        add edi, dword ptr [esp + 24h]
        mov esi, offset ?movie_media_transform_workspace@@3UMediaTransformWorkspace@@A + 1c0h
        mov ebx, offset ?movie_media_transform_workspace@@3UMediaTransformWorkspace@@A + 460h
        call ?OutputPixelRow@@YAXAAUMediaConversionTableStorage@@PAHPBI2@Z
        add edi, dword ptr [esp + 24h]
        mov esi, offset ?movie_media_transform_workspace@@3UMediaTransformWorkspace@@A + 200h
        mov ebx, offset ?movie_media_transform_workspace@@3UMediaTransformWorkspace@@A + 480h
        call ?OutputPixelRow@@YAXAAUMediaConversionTableStorage@@PAHPBI2@Z
        add edi, dword ptr [esp + 24h]
        mov esi, offset ?movie_media_transform_workspace@@3UMediaTransformWorkspace@@A + 240h
        mov ebx, offset ?movie_media_transform_workspace@@3UMediaTransformWorkspace@@A + 480h
        call ?OutputPixelRow@@YAXAAUMediaConversionTableStorage@@PAHPBI2@Z
        add edi, dword ptr [esp + 24h]
        mov esi, offset ?movie_media_transform_workspace@@3UMediaTransformWorkspace@@A + 280h
        mov ebx, offset ?movie_media_transform_workspace@@3UMediaTransformWorkspace@@A + 4a0h
        call ?OutputPixelRow@@YAXAAUMediaConversionTableStorage@@PAHPBI2@Z
        add edi, dword ptr [esp + 24h]
        mov esi, offset ?movie_media_transform_workspace@@3UMediaTransformWorkspace@@A + 2c0h
        mov ebx, offset ?movie_media_transform_workspace@@3UMediaTransformWorkspace@@A + 4a0h
        call ?OutputPixelRow@@YAXAAUMediaConversionTableStorage@@PAHPBI2@Z
        add edi, dword ptr [esp + 24h]
        mov esi, offset ?movie_media_transform_workspace@@3UMediaTransformWorkspace@@A + 300h
        mov ebx, offset ?movie_media_transform_workspace@@3UMediaTransformWorkspace@@A + 4c0h
        call ?OutputPixelRow@@YAXAAUMediaConversionTableStorage@@PAHPBI2@Z
        add edi, dword ptr [esp + 24h]
        mov esi, offset ?movie_media_transform_workspace@@3UMediaTransformWorkspace@@A + 340h
        mov ebx, offset ?movie_media_transform_workspace@@3UMediaTransformWorkspace@@A + 4c0h
        call ?OutputPixelRow@@YAXAAUMediaConversionTableStorage@@PAHPBI2@Z
        add edi, dword ptr [esp + 24h]
        mov esi, offset ?movie_media_transform_workspace@@3UMediaTransformWorkspace@@A + 380h
        mov ebx, offset ?movie_media_transform_workspace@@3UMediaTransformWorkspace@@A + 4e0h
        call ?OutputPixelRow@@YAXAAUMediaConversionTableStorage@@PAHPBI2@Z
        add edi, dword ptr [esp + 24h]
        mov esi, offset ?movie_media_transform_workspace@@3UMediaTransformWorkspace@@A + 3c0h
        mov ebx, offset ?movie_media_transform_workspace@@3UMediaTransformWorkspace@@A + 4e0h
        call ?OutputPixelRow@@YAXAAUMediaConversionTableStorage@@PAHPBI2@Z
        pop ebp
        pop edi
        pop esi
        pop edx
        pop ecx
        pop ebx
        ret
?media_decode_tile_32@@YAXPAE0H@Z ENDP

; ORIGINAL: 0x005D02CC sub_5d02cc 0x005D02CC-0x005D0AAB FILE BYTE_EXACT
; TRIED: the callees use a custom register convention (row/block ptr in esi, the single stack arg written once to a fixed [esp] slot instead of pushed per call; OutputPixelRow16 takes esi/ebx/edi with no stack args at all) that no standard C++ calling convention expresses without __asm. Landed all 96 media_idct_first_pass/media_idct_second_pass calls plus the 16 OutputPixelRow16 calls with the right addresses/order as plain cdecl(void*,void*[,void*]) - compiles, right call graph, but sim only ~0.12 since every call site's instruction shape differs. Signature changed to (unsigned char*, void*, int) from the disasm's 3-arg use (a1=byte* string, a2=dest, a3=row stride). Not retried given the convention mismatch is structural, not a wording issue.
; symbol    ?media_decode_tile_16@@YAXPAEPAXH@Z
; kind      game
; Hand-written asm (EA uV decoder module): saves ecx/edx with the callee-saved set, register-convention callees.
?media_decode_tile_16@@YAXPAEPAXH@Z PROC PUBLIC
        push ebx
        push ecx
        push edx
        push esi
        push edi
        push ebp
        sub esp, 1ch
        mov esi, dword ptr [esp + 38h]
        xor eax, eax
        mov al, byte ptr [esi]
        inc esi
        mov dword ptr [?movie_media_conversion_tables@@3UMediaConversionTableStorage@@A + 100h], esi
        mov dword ptr [?movie_media_conversion_tables@@3UMediaConversionTableStorage@@A + 108h], eax
        mov dword ptr [?movie_media_conversion_tables@@3UMediaConversionTableStorage@@A + 104h], 8
        call ?media_load_block@@YA?AUMediaTransformRegisterContinuation@@XZ
        mov esi, offset ?movie_media_transform_workspace@@3UMediaTransformWorkspace@@A + 600h
        mov dword ptr [esp], offset ?movie_media_transform_workspace@@3UMediaTransformWorkspace@@A + 700h
        call _media_idct_first_pass
        mov esi, offset ?movie_media_transform_workspace@@3UMediaTransformWorkspace@@A + 620h
        mov dword ptr [esp], offset ?movie_media_transform_workspace@@3UMediaTransformWorkspace@@A + 704h
        call _media_idct_first_pass
        mov esi, offset ?movie_media_transform_workspace@@3UMediaTransformWorkspace@@A + 640h
        mov dword ptr [esp], offset ?movie_media_transform_workspace@@3UMediaTransformWorkspace@@A + 708h
        call _media_idct_first_pass
        mov esi, offset ?movie_media_transform_workspace@@3UMediaTransformWorkspace@@A + 660h
        mov dword ptr [esp], offset ?movie_media_transform_workspace@@3UMediaTransformWorkspace@@A + 70ch
        call _media_idct_first_pass
        mov esi, offset ?movie_media_transform_workspace@@3UMediaTransformWorkspace@@A + 680h
        mov dword ptr [esp], offset ?movie_media_transform_workspace@@3UMediaTransformWorkspace@@A + 710h
        call _media_idct_first_pass
        mov esi, offset ?movie_media_transform_workspace@@3UMediaTransformWorkspace@@A + 6a0h
        mov dword ptr [esp], offset ?movie_media_transform_workspace@@3UMediaTransformWorkspace@@A + 714h
        call _media_idct_first_pass
        mov esi, offset ?movie_media_transform_workspace@@3UMediaTransformWorkspace@@A + 6c0h
        mov dword ptr [esp], offset ?movie_media_transform_workspace@@3UMediaTransformWorkspace@@A + 718h
        call _media_idct_first_pass
        mov esi, offset ?movie_media_transform_workspace@@3UMediaTransformWorkspace@@A + 6e0h
        mov dword ptr [esp], offset ?movie_media_transform_workspace@@3UMediaTransformWorkspace@@A + 71ch
        call _media_idct_first_pass
        mov esi, offset ?movie_media_transform_workspace@@3UMediaTransformWorkspace@@A + 700h
        mov dword ptr [esp], offset ?movie_media_transform_workspace@@3UMediaTransformWorkspace@@A
        call _media_idct_second_pass
        mov esi, offset ?movie_media_transform_workspace@@3UMediaTransformWorkspace@@A + 724h
        mov dword ptr [esp], offset ?movie_media_transform_workspace@@3UMediaTransformWorkspace@@A + 40h
        call _media_idct_second_pass
        mov esi, offset ?movie_media_transform_workspace@@3UMediaTransformWorkspace@@A + 748h
        mov dword ptr [esp], offset ?movie_media_transform_workspace@@3UMediaTransformWorkspace@@A + 80h
        call _media_idct_second_pass
        mov esi, offset ?movie_media_transform_workspace@@3UMediaTransformWorkspace@@A + 76ch
        mov dword ptr [esp], offset ?movie_media_transform_workspace@@3UMediaTransformWorkspace@@A + 0c0h
        call _media_idct_second_pass
        mov esi, offset ?movie_media_transform_workspace@@3UMediaTransformWorkspace@@A + 790h
        mov dword ptr [esp], offset ?movie_media_transform_workspace@@3UMediaTransformWorkspace@@A + 100h
        call _media_idct_second_pass
        mov esi, offset ?movie_media_transform_workspace@@3UMediaTransformWorkspace@@A + 7b4h
        mov dword ptr [esp], offset ?movie_media_transform_workspace@@3UMediaTransformWorkspace@@A + 140h
        call _media_idct_second_pass
        mov esi, offset ?movie_media_transform_workspace@@3UMediaTransformWorkspace@@A + 7d8h
        mov dword ptr [esp], offset ?movie_media_transform_workspace@@3UMediaTransformWorkspace@@A + 180h
        call _media_idct_second_pass
        mov esi, offset ?movie_media_transform_workspace@@3UMediaTransformWorkspace@@A + 7fch
        mov dword ptr [esp], offset ?movie_media_transform_workspace@@3UMediaTransformWorkspace@@A + 1c0h
        call _media_idct_second_pass
        call ?media_load_block@@YA?AUMediaTransformRegisterContinuation@@XZ
        mov esi, offset ?movie_media_transform_workspace@@3UMediaTransformWorkspace@@A + 600h
        mov dword ptr [esp], offset ?movie_media_transform_workspace@@3UMediaTransformWorkspace@@A + 700h
        call _media_idct_first_pass
        mov esi, offset ?movie_media_transform_workspace@@3UMediaTransformWorkspace@@A + 620h
        mov dword ptr [esp], offset ?movie_media_transform_workspace@@3UMediaTransformWorkspace@@A + 704h
        call _media_idct_first_pass
        mov esi, offset ?movie_media_transform_workspace@@3UMediaTransformWorkspace@@A + 640h
        mov dword ptr [esp], offset ?movie_media_transform_workspace@@3UMediaTransformWorkspace@@A + 708h
        call _media_idct_first_pass
        mov esi, offset ?movie_media_transform_workspace@@3UMediaTransformWorkspace@@A + 660h
        mov dword ptr [esp], offset ?movie_media_transform_workspace@@3UMediaTransformWorkspace@@A + 70ch
        call _media_idct_first_pass
        mov esi, offset ?movie_media_transform_workspace@@3UMediaTransformWorkspace@@A + 680h
        mov dword ptr [esp], offset ?movie_media_transform_workspace@@3UMediaTransformWorkspace@@A + 710h
        call _media_idct_first_pass
        mov esi, offset ?movie_media_transform_workspace@@3UMediaTransformWorkspace@@A + 6a0h
        mov dword ptr [esp], offset ?movie_media_transform_workspace@@3UMediaTransformWorkspace@@A + 714h
        call _media_idct_first_pass
        mov esi, offset ?movie_media_transform_workspace@@3UMediaTransformWorkspace@@A + 6c0h
        mov dword ptr [esp], offset ?movie_media_transform_workspace@@3UMediaTransformWorkspace@@A + 718h
        call _media_idct_first_pass
        mov esi, offset ?movie_media_transform_workspace@@3UMediaTransformWorkspace@@A + 6e0h
        mov dword ptr [esp], offset ?movie_media_transform_workspace@@3UMediaTransformWorkspace@@A + 71ch
        call _media_idct_first_pass
        mov esi, offset ?movie_media_transform_workspace@@3UMediaTransformWorkspace@@A + 700h
        mov dword ptr [esp], offset ?movie_media_transform_workspace@@3UMediaTransformWorkspace@@A + 20h
        call _media_idct_second_pass
        mov esi, offset ?movie_media_transform_workspace@@3UMediaTransformWorkspace@@A + 724h
        mov dword ptr [esp], offset ?movie_media_transform_workspace@@3UMediaTransformWorkspace@@A + 60h
        call _media_idct_second_pass
        mov esi, offset ?movie_media_transform_workspace@@3UMediaTransformWorkspace@@A + 748h
        mov dword ptr [esp], offset ?movie_media_transform_workspace@@3UMediaTransformWorkspace@@A + 0a0h
        call _media_idct_second_pass
        mov esi, offset ?movie_media_transform_workspace@@3UMediaTransformWorkspace@@A + 76ch
        mov dword ptr [esp], offset ?movie_media_transform_workspace@@3UMediaTransformWorkspace@@A + 0e0h
        call _media_idct_second_pass
        mov esi, offset ?movie_media_transform_workspace@@3UMediaTransformWorkspace@@A + 790h
        mov dword ptr [esp], offset ?movie_media_transform_workspace@@3UMediaTransformWorkspace@@A + 120h
        call _media_idct_second_pass
        mov esi, offset ?movie_media_transform_workspace@@3UMediaTransformWorkspace@@A + 7b4h
        mov dword ptr [esp], offset ?movie_media_transform_workspace@@3UMediaTransformWorkspace@@A + 160h
        call _media_idct_second_pass
        mov esi, offset ?movie_media_transform_workspace@@3UMediaTransformWorkspace@@A + 7d8h
        mov dword ptr [esp], offset ?movie_media_transform_workspace@@3UMediaTransformWorkspace@@A + 1a0h
        call _media_idct_second_pass
        mov esi, offset ?movie_media_transform_workspace@@3UMediaTransformWorkspace@@A + 7fch
        mov dword ptr [esp], offset ?movie_media_transform_workspace@@3UMediaTransformWorkspace@@A + 1e0h
        call _media_idct_second_pass
        call ?media_load_block@@YA?AUMediaTransformRegisterContinuation@@XZ
        mov esi, offset ?movie_media_transform_workspace@@3UMediaTransformWorkspace@@A + 600h
        mov dword ptr [esp], offset ?movie_media_transform_workspace@@3UMediaTransformWorkspace@@A + 700h
        call _media_idct_first_pass
        mov esi, offset ?movie_media_transform_workspace@@3UMediaTransformWorkspace@@A + 620h
        mov dword ptr [esp], offset ?movie_media_transform_workspace@@3UMediaTransformWorkspace@@A + 704h
        call _media_idct_first_pass
        mov esi, offset ?movie_media_transform_workspace@@3UMediaTransformWorkspace@@A + 640h
        mov dword ptr [esp], offset ?movie_media_transform_workspace@@3UMediaTransformWorkspace@@A + 708h
        call _media_idct_first_pass
        mov esi, offset ?movie_media_transform_workspace@@3UMediaTransformWorkspace@@A + 660h
        mov dword ptr [esp], offset ?movie_media_transform_workspace@@3UMediaTransformWorkspace@@A + 70ch
        call _media_idct_first_pass
        mov esi, offset ?movie_media_transform_workspace@@3UMediaTransformWorkspace@@A + 680h
        mov dword ptr [esp], offset ?movie_media_transform_workspace@@3UMediaTransformWorkspace@@A + 710h
        call _media_idct_first_pass
        mov esi, offset ?movie_media_transform_workspace@@3UMediaTransformWorkspace@@A + 6a0h
        mov dword ptr [esp], offset ?movie_media_transform_workspace@@3UMediaTransformWorkspace@@A + 714h
        call _media_idct_first_pass
        mov esi, offset ?movie_media_transform_workspace@@3UMediaTransformWorkspace@@A + 6c0h
        mov dword ptr [esp], offset ?movie_media_transform_workspace@@3UMediaTransformWorkspace@@A + 718h
        call _media_idct_first_pass
        mov esi, offset ?movie_media_transform_workspace@@3UMediaTransformWorkspace@@A + 6e0h
        mov dword ptr [esp], offset ?movie_media_transform_workspace@@3UMediaTransformWorkspace@@A + 71ch
        call _media_idct_first_pass
        mov esi, offset ?movie_media_transform_workspace@@3UMediaTransformWorkspace@@A + 700h
        mov dword ptr [esp], offset ?movie_media_transform_workspace@@3UMediaTransformWorkspace@@A + 200h
        call _media_idct_second_pass
        mov esi, offset ?movie_media_transform_workspace@@3UMediaTransformWorkspace@@A + 724h
        mov dword ptr [esp], offset ?movie_media_transform_workspace@@3UMediaTransformWorkspace@@A + 240h
        call _media_idct_second_pass
        mov esi, offset ?movie_media_transform_workspace@@3UMediaTransformWorkspace@@A + 748h
        mov dword ptr [esp], offset ?movie_media_transform_workspace@@3UMediaTransformWorkspace@@A + 280h
        call _media_idct_second_pass
        mov esi, offset ?movie_media_transform_workspace@@3UMediaTransformWorkspace@@A + 76ch
        mov dword ptr [esp], offset ?movie_media_transform_workspace@@3UMediaTransformWorkspace@@A + 2c0h
        call _media_idct_second_pass
        mov esi, offset ?movie_media_transform_workspace@@3UMediaTransformWorkspace@@A + 790h
        mov dword ptr [esp], offset ?movie_media_transform_workspace@@3UMediaTransformWorkspace@@A + 300h
        call _media_idct_second_pass
        mov esi, offset ?movie_media_transform_workspace@@3UMediaTransformWorkspace@@A + 7b4h
        mov dword ptr [esp], offset ?movie_media_transform_workspace@@3UMediaTransformWorkspace@@A + 340h
        call _media_idct_second_pass
        mov esi, offset ?movie_media_transform_workspace@@3UMediaTransformWorkspace@@A + 7d8h
        mov dword ptr [esp], offset ?movie_media_transform_workspace@@3UMediaTransformWorkspace@@A + 380h
        call _media_idct_second_pass
        mov esi, offset ?movie_media_transform_workspace@@3UMediaTransformWorkspace@@A + 7fch
        mov dword ptr [esp], offset ?movie_media_transform_workspace@@3UMediaTransformWorkspace@@A + 3c0h
        call _media_idct_second_pass
        call ?media_load_block@@YA?AUMediaTransformRegisterContinuation@@XZ
        mov esi, offset ?movie_media_transform_workspace@@3UMediaTransformWorkspace@@A + 600h
        mov dword ptr [esp], offset ?movie_media_transform_workspace@@3UMediaTransformWorkspace@@A + 700h
        call _media_idct_first_pass
        mov esi, offset ?movie_media_transform_workspace@@3UMediaTransformWorkspace@@A + 620h
        mov dword ptr [esp], offset ?movie_media_transform_workspace@@3UMediaTransformWorkspace@@A + 704h
        call _media_idct_first_pass
        mov esi, offset ?movie_media_transform_workspace@@3UMediaTransformWorkspace@@A + 640h
        mov dword ptr [esp], offset ?movie_media_transform_workspace@@3UMediaTransformWorkspace@@A + 708h
        call _media_idct_first_pass
        mov esi, offset ?movie_media_transform_workspace@@3UMediaTransformWorkspace@@A + 660h
        mov dword ptr [esp], offset ?movie_media_transform_workspace@@3UMediaTransformWorkspace@@A + 70ch
        call _media_idct_first_pass
        mov esi, offset ?movie_media_transform_workspace@@3UMediaTransformWorkspace@@A + 680h
        mov dword ptr [esp], offset ?movie_media_transform_workspace@@3UMediaTransformWorkspace@@A + 710h
        call _media_idct_first_pass
        mov esi, offset ?movie_media_transform_workspace@@3UMediaTransformWorkspace@@A + 6a0h
        mov dword ptr [esp], offset ?movie_media_transform_workspace@@3UMediaTransformWorkspace@@A + 714h
        call _media_idct_first_pass
        mov esi, offset ?movie_media_transform_workspace@@3UMediaTransformWorkspace@@A + 6c0h
        mov dword ptr [esp], offset ?movie_media_transform_workspace@@3UMediaTransformWorkspace@@A + 718h
        call _media_idct_first_pass
        mov esi, offset ?movie_media_transform_workspace@@3UMediaTransformWorkspace@@A + 6e0h
        mov dword ptr [esp], offset ?movie_media_transform_workspace@@3UMediaTransformWorkspace@@A + 71ch
        call _media_idct_first_pass
        mov esi, offset ?movie_media_transform_workspace@@3UMediaTransformWorkspace@@A + 700h
        mov dword ptr [esp], offset ?movie_media_transform_workspace@@3UMediaTransformWorkspace@@A + 220h
        call _media_idct_second_pass
        mov esi, offset ?movie_media_transform_workspace@@3UMediaTransformWorkspace@@A + 724h
        mov dword ptr [esp], offset ?movie_media_transform_workspace@@3UMediaTransformWorkspace@@A + 260h
        call _media_idct_second_pass
        mov esi, offset ?movie_media_transform_workspace@@3UMediaTransformWorkspace@@A + 748h
        mov dword ptr [esp], offset ?movie_media_transform_workspace@@3UMediaTransformWorkspace@@A + 2a0h
        call _media_idct_second_pass
        mov esi, offset ?movie_media_transform_workspace@@3UMediaTransformWorkspace@@A + 76ch
        mov dword ptr [esp], offset ?movie_media_transform_workspace@@3UMediaTransformWorkspace@@A + 2e0h
        call _media_idct_second_pass
        mov esi, offset ?movie_media_transform_workspace@@3UMediaTransformWorkspace@@A + 790h
        mov dword ptr [esp], offset ?movie_media_transform_workspace@@3UMediaTransformWorkspace@@A + 320h
        call _media_idct_second_pass
        mov esi, offset ?movie_media_transform_workspace@@3UMediaTransformWorkspace@@A + 7b4h
        mov dword ptr [esp], offset ?movie_media_transform_workspace@@3UMediaTransformWorkspace@@A + 360h
        call _media_idct_second_pass
        mov esi, offset ?movie_media_transform_workspace@@3UMediaTransformWorkspace@@A + 7d8h
        mov dword ptr [esp], offset ?movie_media_transform_workspace@@3UMediaTransformWorkspace@@A + 3a0h
        call _media_idct_second_pass
        mov esi, offset ?movie_media_transform_workspace@@3UMediaTransformWorkspace@@A + 7fch
        mov dword ptr [esp], offset ?movie_media_transform_workspace@@3UMediaTransformWorkspace@@A + 3e0h
        call _media_idct_second_pass
        call ?media_load_block@@YA?AUMediaTransformRegisterContinuation@@XZ
        mov esi, offset ?movie_media_transform_workspace@@3UMediaTransformWorkspace@@A + 600h
        mov dword ptr [esp], offset ?movie_media_transform_workspace@@3UMediaTransformWorkspace@@A + 700h
        call _media_idct_first_pass
        mov esi, offset ?movie_media_transform_workspace@@3UMediaTransformWorkspace@@A + 620h
        mov dword ptr [esp], offset ?movie_media_transform_workspace@@3UMediaTransformWorkspace@@A + 704h
        call _media_idct_first_pass
        mov esi, offset ?movie_media_transform_workspace@@3UMediaTransformWorkspace@@A + 640h
        mov dword ptr [esp], offset ?movie_media_transform_workspace@@3UMediaTransformWorkspace@@A + 708h
        call _media_idct_first_pass
        mov esi, offset ?movie_media_transform_workspace@@3UMediaTransformWorkspace@@A + 660h
        mov dword ptr [esp], offset ?movie_media_transform_workspace@@3UMediaTransformWorkspace@@A + 70ch
        call _media_idct_first_pass
        mov esi, offset ?movie_media_transform_workspace@@3UMediaTransformWorkspace@@A + 680h
        mov dword ptr [esp], offset ?movie_media_transform_workspace@@3UMediaTransformWorkspace@@A + 710h
        call _media_idct_first_pass
        mov esi, offset ?movie_media_transform_workspace@@3UMediaTransformWorkspace@@A + 6a0h
        mov dword ptr [esp], offset ?movie_media_transform_workspace@@3UMediaTransformWorkspace@@A + 714h
        call _media_idct_first_pass
        mov esi, offset ?movie_media_transform_workspace@@3UMediaTransformWorkspace@@A + 6c0h
        mov dword ptr [esp], offset ?movie_media_transform_workspace@@3UMediaTransformWorkspace@@A + 718h
        call _media_idct_first_pass
        mov esi, offset ?movie_media_transform_workspace@@3UMediaTransformWorkspace@@A + 6e0h
        mov dword ptr [esp], offset ?movie_media_transform_workspace@@3UMediaTransformWorkspace@@A + 71ch
        call _media_idct_first_pass
        mov esi, offset ?movie_media_transform_workspace@@3UMediaTransformWorkspace@@A + 700h
        mov dword ptr [esp], offset ?movie_media_transform_workspace@@3UMediaTransformWorkspace@@A + 400h
        call _media_idct_second_pass
        mov esi, offset ?movie_media_transform_workspace@@3UMediaTransformWorkspace@@A + 724h
        mov dword ptr [esp], offset ?movie_media_transform_workspace@@3UMediaTransformWorkspace@@A + 420h
        call _media_idct_second_pass
        mov esi, offset ?movie_media_transform_workspace@@3UMediaTransformWorkspace@@A + 748h
        mov dword ptr [esp], offset ?movie_media_transform_workspace@@3UMediaTransformWorkspace@@A + 440h
        call _media_idct_second_pass
        mov esi, offset ?movie_media_transform_workspace@@3UMediaTransformWorkspace@@A + 76ch
        mov dword ptr [esp], offset ?movie_media_transform_workspace@@3UMediaTransformWorkspace@@A + 460h
        call _media_idct_second_pass
        mov esi, offset ?movie_media_transform_workspace@@3UMediaTransformWorkspace@@A + 790h
        mov dword ptr [esp], offset ?movie_media_transform_workspace@@3UMediaTransformWorkspace@@A + 480h
        call _media_idct_second_pass
        mov esi, offset ?movie_media_transform_workspace@@3UMediaTransformWorkspace@@A + 7b4h
        mov dword ptr [esp], offset ?movie_media_transform_workspace@@3UMediaTransformWorkspace@@A + 4a0h
        call _media_idct_second_pass
        mov esi, offset ?movie_media_transform_workspace@@3UMediaTransformWorkspace@@A + 7d8h
        mov dword ptr [esp], offset ?movie_media_transform_workspace@@3UMediaTransformWorkspace@@A + 4c0h
        call _media_idct_second_pass
        mov esi, offset ?movie_media_transform_workspace@@3UMediaTransformWorkspace@@A + 7fch
        mov dword ptr [esp], offset ?movie_media_transform_workspace@@3UMediaTransformWorkspace@@A + 4e0h
        call _media_idct_second_pass
        call ?media_load_block@@YA?AUMediaTransformRegisterContinuation@@XZ
        mov esi, offset ?movie_media_transform_workspace@@3UMediaTransformWorkspace@@A + 600h
        mov dword ptr [esp], offset ?movie_media_transform_workspace@@3UMediaTransformWorkspace@@A + 700h
        call _media_idct_first_pass
        mov esi, offset ?movie_media_transform_workspace@@3UMediaTransformWorkspace@@A + 620h
        mov dword ptr [esp], offset ?movie_media_transform_workspace@@3UMediaTransformWorkspace@@A + 704h
        call _media_idct_first_pass
        mov esi, offset ?movie_media_transform_workspace@@3UMediaTransformWorkspace@@A + 640h
        mov dword ptr [esp], offset ?movie_media_transform_workspace@@3UMediaTransformWorkspace@@A + 708h
        call _media_idct_first_pass
        mov esi, offset ?movie_media_transform_workspace@@3UMediaTransformWorkspace@@A + 660h
        mov dword ptr [esp], offset ?movie_media_transform_workspace@@3UMediaTransformWorkspace@@A + 70ch
        call _media_idct_first_pass
        mov esi, offset ?movie_media_transform_workspace@@3UMediaTransformWorkspace@@A + 680h
        mov dword ptr [esp], offset ?movie_media_transform_workspace@@3UMediaTransformWorkspace@@A + 710h
        call _media_idct_first_pass
        mov esi, offset ?movie_media_transform_workspace@@3UMediaTransformWorkspace@@A + 6a0h
        mov dword ptr [esp], offset ?movie_media_transform_workspace@@3UMediaTransformWorkspace@@A + 714h
        call _media_idct_first_pass
        mov esi, offset ?movie_media_transform_workspace@@3UMediaTransformWorkspace@@A + 6c0h
        mov dword ptr [esp], offset ?movie_media_transform_workspace@@3UMediaTransformWorkspace@@A + 718h
        call _media_idct_first_pass
        mov esi, offset ?movie_media_transform_workspace@@3UMediaTransformWorkspace@@A + 6e0h
        mov dword ptr [esp], offset ?movie_media_transform_workspace@@3UMediaTransformWorkspace@@A + 71ch
        call _media_idct_first_pass
        mov esi, offset ?movie_media_transform_workspace@@3UMediaTransformWorkspace@@A + 700h
        mov dword ptr [esp], offset ?movie_media_transform_workspace@@3UMediaTransformWorkspace@@A + 500h
        call _media_idct_second_pass
        mov esi, offset ?movie_media_transform_workspace@@3UMediaTransformWorkspace@@A + 724h
        mov dword ptr [esp], offset ?movie_media_transform_workspace@@3UMediaTransformWorkspace@@A + 520h
        call _media_idct_second_pass
        mov esi, offset ?movie_media_transform_workspace@@3UMediaTransformWorkspace@@A + 748h
        mov dword ptr [esp], offset ?movie_media_transform_workspace@@3UMediaTransformWorkspace@@A + 540h
        call _media_idct_second_pass
        mov esi, offset ?movie_media_transform_workspace@@3UMediaTransformWorkspace@@A + 76ch
        mov dword ptr [esp], offset ?movie_media_transform_workspace@@3UMediaTransformWorkspace@@A + 560h
        call _media_idct_second_pass
        mov esi, offset ?movie_media_transform_workspace@@3UMediaTransformWorkspace@@A + 790h
        mov dword ptr [esp], offset ?movie_media_transform_workspace@@3UMediaTransformWorkspace@@A + 580h
        call _media_idct_second_pass
        mov esi, offset ?movie_media_transform_workspace@@3UMediaTransformWorkspace@@A + 7b4h
        mov dword ptr [esp], offset ?movie_media_transform_workspace@@3UMediaTransformWorkspace@@A + 5a0h
        call _media_idct_second_pass
        mov esi, offset ?movie_media_transform_workspace@@3UMediaTransformWorkspace@@A + 7d8h
        mov dword ptr [esp], offset ?movie_media_transform_workspace@@3UMediaTransformWorkspace@@A + 5c0h
        call _media_idct_second_pass
        mov esi, offset ?movie_media_transform_workspace@@3UMediaTransformWorkspace@@A + 7fch
        mov dword ptr [esp], offset ?movie_media_transform_workspace@@3UMediaTransformWorkspace@@A + 5e0h
        call _media_idct_second_pass
        add esp, 1ch
        mov edi, dword ptr [esp + 20h]
        mov esi, offset ?movie_media_transform_workspace@@3UMediaTransformWorkspace@@A
        mov ebx, offset ?movie_media_transform_workspace@@3UMediaTransformWorkspace@@A + 400h
        call ?OutputPixelRow16@@YAXAAUMediaConversionTableStorage@@PAFPBI2@Z
        add edi, dword ptr [esp + 24h]
        mov esi, offset ?movie_media_transform_workspace@@3UMediaTransformWorkspace@@A + 40h
        mov ebx, offset ?movie_media_transform_workspace@@3UMediaTransformWorkspace@@A + 400h
        call ?OutputPixelRow16@@YAXAAUMediaConversionTableStorage@@PAFPBI2@Z
        add edi, dword ptr [esp + 24h]
        mov esi, offset ?movie_media_transform_workspace@@3UMediaTransformWorkspace@@A + 80h
        mov ebx, offset ?movie_media_transform_workspace@@3UMediaTransformWorkspace@@A + 420h
        call ?OutputPixelRow16@@YAXAAUMediaConversionTableStorage@@PAFPBI2@Z
        add edi, dword ptr [esp + 24h]
        mov esi, offset ?movie_media_transform_workspace@@3UMediaTransformWorkspace@@A + 0c0h
        mov ebx, offset ?movie_media_transform_workspace@@3UMediaTransformWorkspace@@A + 420h
        call ?OutputPixelRow16@@YAXAAUMediaConversionTableStorage@@PAFPBI2@Z
        add edi, dword ptr [esp + 24h]
        mov esi, offset ?movie_media_transform_workspace@@3UMediaTransformWorkspace@@A + 100h
        mov ebx, offset ?movie_media_transform_workspace@@3UMediaTransformWorkspace@@A + 440h
        call ?OutputPixelRow16@@YAXAAUMediaConversionTableStorage@@PAFPBI2@Z
        add edi, dword ptr [esp + 24h]
        mov esi, offset ?movie_media_transform_workspace@@3UMediaTransformWorkspace@@A + 140h
        mov ebx, offset ?movie_media_transform_workspace@@3UMediaTransformWorkspace@@A + 440h
        call ?OutputPixelRow16@@YAXAAUMediaConversionTableStorage@@PAFPBI2@Z
        add edi, dword ptr [esp + 24h]
        mov esi, offset ?movie_media_transform_workspace@@3UMediaTransformWorkspace@@A + 180h
        mov ebx, offset ?movie_media_transform_workspace@@3UMediaTransformWorkspace@@A + 460h
        call ?OutputPixelRow16@@YAXAAUMediaConversionTableStorage@@PAFPBI2@Z
        add edi, dword ptr [esp + 24h]
        mov esi, offset ?movie_media_transform_workspace@@3UMediaTransformWorkspace@@A + 1c0h
        mov ebx, offset ?movie_media_transform_workspace@@3UMediaTransformWorkspace@@A + 460h
        call ?OutputPixelRow16@@YAXAAUMediaConversionTableStorage@@PAFPBI2@Z
        add edi, dword ptr [esp + 24h]
        mov esi, offset ?movie_media_transform_workspace@@3UMediaTransformWorkspace@@A + 200h
        mov ebx, offset ?movie_media_transform_workspace@@3UMediaTransformWorkspace@@A + 480h
        call ?OutputPixelRow16@@YAXAAUMediaConversionTableStorage@@PAFPBI2@Z
        add edi, dword ptr [esp + 24h]
        mov esi, offset ?movie_media_transform_workspace@@3UMediaTransformWorkspace@@A + 240h
        mov ebx, offset ?movie_media_transform_workspace@@3UMediaTransformWorkspace@@A + 480h
        call ?OutputPixelRow16@@YAXAAUMediaConversionTableStorage@@PAFPBI2@Z
        add edi, dword ptr [esp + 24h]
        mov esi, offset ?movie_media_transform_workspace@@3UMediaTransformWorkspace@@A + 280h
        mov ebx, offset ?movie_media_transform_workspace@@3UMediaTransformWorkspace@@A + 4a0h
        call ?OutputPixelRow16@@YAXAAUMediaConversionTableStorage@@PAFPBI2@Z
        add edi, dword ptr [esp + 24h]
        mov esi, offset ?movie_media_transform_workspace@@3UMediaTransformWorkspace@@A + 2c0h
        mov ebx, offset ?movie_media_transform_workspace@@3UMediaTransformWorkspace@@A + 4a0h
        call ?OutputPixelRow16@@YAXAAUMediaConversionTableStorage@@PAFPBI2@Z
        add edi, dword ptr [esp + 24h]
        mov esi, offset ?movie_media_transform_workspace@@3UMediaTransformWorkspace@@A + 300h
        mov ebx, offset ?movie_media_transform_workspace@@3UMediaTransformWorkspace@@A + 4c0h
        call ?OutputPixelRow16@@YAXAAUMediaConversionTableStorage@@PAFPBI2@Z
        add edi, dword ptr [esp + 24h]
        mov esi, offset ?movie_media_transform_workspace@@3UMediaTransformWorkspace@@A + 340h
        mov ebx, offset ?movie_media_transform_workspace@@3UMediaTransformWorkspace@@A + 4c0h
        call ?OutputPixelRow16@@YAXAAUMediaConversionTableStorage@@PAFPBI2@Z
        add edi, dword ptr [esp + 24h]
        mov esi, offset ?movie_media_transform_workspace@@3UMediaTransformWorkspace@@A + 380h
        mov ebx, offset ?movie_media_transform_workspace@@3UMediaTransformWorkspace@@A + 4e0h
        call ?OutputPixelRow16@@YAXAAUMediaConversionTableStorage@@PAFPBI2@Z
        add edi, dword ptr [esp + 24h]
        mov esi, offset ?movie_media_transform_workspace@@3UMediaTransformWorkspace@@A + 3c0h
        mov ebx, offset ?movie_media_transform_workspace@@3UMediaTransformWorkspace@@A + 4e0h
        call ?OutputPixelRow16@@YAXAAUMediaConversionTableStorage@@PAFPBI2@Z
        pop ebp
        pop edi
        pop esi
        pop edx
        pop ecx
        pop ebx
        ret
?media_decode_tile_16@@YAXPAEPAXH@Z ENDP

; ORIGINAL: 0x005D0AAB sub_5d0aab 0x005D0AAB-0x005D0D82 FILE BYTE_EXACT
; RECOVERY_BINDING: v1 {"evidence": ["recovery/tasks/movie-decoder-owner-oct5.json", "Caller 0x5D127E reserves 0x800 bytes at S, then CALL 0x5D0AAB at 0x5D1297 pushes its return address. The producer has no stack prologue, so its ESP is S-4.", "Producer LEAs ESP+4,+0x24,+0x204,+0x224,+0x404,+0x504 address caller word offsets 0,8,128,136,256,320. Its first four row pitches are 0x40 bytes and the last two are 0x20 bytes.", "Consumer 0x5D12A9 starts at S and 0x5D253E reads its first word. Original transform/fill paths write that word; the former source +1 displacement was a frame-translation error, not original uninitialized behavior. Existing local DC product/store and scratch extent remain unchanged."], "reason": "Normalize the six output destinations against the caller-owned scratch frame, accounting for the CALL return address. Retain predictor updates, captured input/cursor and the sixth original fallthrough as an explicit normalized source call."}
; symbol    ?media_read_macroblock@@YAKPAUMediaDecoderContext@@PAKPBEK@Z
; TRIED: no prologue/epilogue in the original (falls into 0x5D0D82, no ret) - edi/esi/ebp are register-passed by one caller sharing its frame; no standalone C parameter list can receive that, so byte-exactness is not reachable here. Modelled as static globals a companion routine would set instead.
; Hand-written asm (EA uV decoder module): no prologue, esi/edi/ebx/ebp register inputs.
?media_read_macroblock@@YAKPAUMediaDecoderContext@@PAKPBEK@Z PROC PUBLIC
        mov edx, edi
        shr edx, 5
        mov ecx, edi
        mov eax, dword ptr [ebp + edx*4]
        mov edx, dword ptr [ebp + edx*4 + 4]
        shld eax, edx, cl
        shr eax, 19h
        movzx ebx, byte ptr [eax + ?movie_media_coefficient_tables@@3UMediaCoefficientTableStorage@@A + 394h]
        mov edx, ebx
        shr ebx, 4
        and edx, 0fh
        xor eax, eax
        add edi, edx
        cmp ebx, 0
        je m5d0aab_5d0b07
        mov edx, edi
        mov ecx, edi
        shr edx, 5
        mov eax, dword ptr [ebp + edx*4]
        mov edx, dword ptr [ebp + edx*4 + 4]
        shld eax, edx, cl
        mov ecx, 20h
        sub ecx, ebx
        add edi, ebx
        shr eax, cl
        mov ecx, ebx
        dec ebx
        bt eax, ebx
        jb m5d0aab_5d0b07
        mov edx, 1
        shl edx, cl
        dec edx
        sub eax, edx
m5d0aab_5d0b07:
        mov ebx, dword ptr [esi + 100h]
        add eax, ebx
        mov dword ptr [esi + 100h], eax
        mov ecx, 40h
        lea edx, [esp + 4]
        call ?media_read_block@@YAKPAUMediaDecoderContext@@KPBEPAEHK@Z
        mov edx, edi
        shr edx, 5
        mov ecx, edi
        mov eax, dword ptr [ebp + edx*4]
        mov edx, dword ptr [ebp + edx*4 + 4]
        shld eax, edx, cl
        shr eax, 19h
        movzx ebx, byte ptr [eax + ?movie_media_coefficient_tables@@3UMediaCoefficientTableStorage@@A + 394h]
        mov edx, ebx
        shr ebx, 4
        and edx, 0fh
        xor eax, eax
        add edi, edx
        cmp ebx, 0
        je m5d0aab_5d0b7f
        mov edx, edi
        mov ecx, edi
        shr edx, 5
        mov eax, dword ptr [ebp + edx*4]
        mov edx, dword ptr [ebp + edx*4 + 4]
        shld eax, edx, cl
        mov ecx, 20h
        sub ecx, ebx
        add edi, ebx
        shr eax, cl
        mov ecx, ebx
        dec ebx
        bt eax, ebx
        jb m5d0aab_5d0b7f
        mov edx, 1
        shl edx, cl
        dec edx
        sub eax, edx
m5d0aab_5d0b7f:
        mov ebx, dword ptr [esi + 100h]
        add eax, ebx
        mov dword ptr [esi + 100h], eax
        mov ecx, 40h
        lea edx, [esp + 24h]
        call ?media_read_block@@YAKPAUMediaDecoderContext@@KPBEPAEHK@Z
        mov edx, edi
        shr edx, 5
        mov ecx, edi
        mov eax, dword ptr [ebp + edx*4]
        mov edx, dword ptr [ebp + edx*4 + 4]
        shld eax, edx, cl
        shr eax, 19h
        movzx ebx, byte ptr [eax + ?movie_media_coefficient_tables@@3UMediaCoefficientTableStorage@@A + 394h]
        mov edx, ebx
        shr ebx, 4
        and edx, 0fh
        xor eax, eax
        add edi, edx
        cmp ebx, 0
        je m5d0aab_5d0bf7
        mov edx, edi
        mov ecx, edi
        shr edx, 5
        mov eax, dword ptr [ebp + edx*4]
        mov edx, dword ptr [ebp + edx*4 + 4]
        shld eax, edx, cl
        mov ecx, 20h
        sub ecx, ebx
        add edi, ebx
        shr eax, cl
        mov ecx, ebx
        dec ebx
        bt eax, ebx
        jb m5d0aab_5d0bf7
        mov edx, 1
        shl edx, cl
        dec edx
        sub eax, edx
m5d0aab_5d0bf7:
        mov ebx, dword ptr [esi + 100h]
        add eax, ebx
        mov dword ptr [esi + 100h], eax
        mov ecx, 40h
        lea edx, [esp + 204h]
        call ?media_read_block@@YAKPAUMediaDecoderContext@@KPBEPAEHK@Z
        mov edx, edi
        shr edx, 5
        mov ecx, edi
        mov eax, dword ptr [ebp + edx*4]
        mov edx, dword ptr [ebp + edx*4 + 4]
        shld eax, edx, cl
        shr eax, 19h
        movzx ebx, byte ptr [eax + ?movie_media_coefficient_tables@@3UMediaCoefficientTableStorage@@A + 394h]
        mov edx, ebx
        shr ebx, 4
        and edx, 0fh
        xor eax, eax
        add edi, edx
        cmp ebx, 0
        je m5d0aab_5d0c72
        mov edx, edi
        mov ecx, edi
        shr edx, 5
        mov eax, dword ptr [ebp + edx*4]
        mov edx, dword ptr [ebp + edx*4 + 4]
        shld eax, edx, cl
        mov ecx, 20h
        sub ecx, ebx
        add edi, ebx
        shr eax, cl
        mov ecx, ebx
        dec ebx
        bt eax, ebx
        jb m5d0aab_5d0c72
        mov edx, 1
        shl edx, cl
        dec edx
        sub eax, edx
m5d0aab_5d0c72:
        mov ebx, dword ptr [esi + 100h]
        add eax, ebx
        mov dword ptr [esi + 100h], eax
        mov ecx, 40h
        lea edx, [esp + 224h]
        call ?media_read_block@@YAKPAUMediaDecoderContext@@KPBEPAEHK@Z
        mov edx, edi
        shr edx, 5
        mov ecx, edi
        mov eax, dword ptr [ebp + edx*4]
        mov edx, dword ptr [ebp + edx*4 + 4]
        shld eax, edx, cl
        shr eax, 18h
        movzx ebx, byte ptr [eax + ?movie_media_coefficient_tables@@3UMediaCoefficientTableStorage@@A + 414h]
        mov edx, ebx
        shr ebx, 4
        and edx, 0fh
        xor eax, eax
        add edi, edx
        cmp ebx, 0
        je m5d0aab_5d0ced
        mov edx, edi
        mov ecx, edi
        shr edx, 5
        mov eax, dword ptr [ebp + edx*4]
        mov edx, dword ptr [ebp + edx*4 + 4]
        shld eax, edx, cl
        mov ecx, 20h
        sub ecx, ebx
        add edi, ebx
        shr eax, cl
        mov ecx, ebx
        dec ebx
        bt eax, ebx
        jb m5d0aab_5d0ced
        mov edx, 1
        shl edx, cl
        dec edx
        sub eax, edx
m5d0aab_5d0ced:
        mov ebx, dword ptr [esi + 104h]
        add eax, ebx
        mov dword ptr [esi + 104h], eax
        mov ecx, 20h
        lea edx, [esp + 404h]
        call ?media_read_block@@YAKPAUMediaDecoderContext@@KPBEPAEHK@Z
        mov edx, edi
        shr edx, 5
        mov ecx, edi
        mov eax, dword ptr [ebp + edx*4]
        mov edx, dword ptr [ebp + edx*4 + 4]
        shld eax, edx, cl
        shr eax, 18h
        movzx ebx, byte ptr [eax + ?movie_media_coefficient_tables@@3UMediaCoefficientTableStorage@@A + 414h]
        mov edx, ebx
        shr ebx, 4
        and edx, 0fh
        xor eax, eax
        add edi, edx
        cmp ebx, 0
        je m5d0aab_5d0d68
        mov edx, edi
        mov ecx, edi
        shr edx, 5
        mov eax, dword ptr [ebp + edx*4]
        mov edx, dword ptr [ebp + edx*4 + 4]
        shld eax, edx, cl
        mov ecx, 20h
        sub ecx, ebx
        add edi, ebx
        shr eax, cl
        mov ecx, ebx
        dec ebx
        bt eax, ebx
        jb m5d0aab_5d0d68
        mov edx, 1
        shl edx, cl
        dec edx
        sub eax, edx
m5d0aab_5d0d68:
        mov ebx, dword ptr [esi + 108h]
        add eax, ebx
        mov dword ptr [esi + 108h], eax
        mov ecx, 20h
        lea edx, [esp + 504h]
?media_read_macroblock@@YAKPAUMediaDecoderContext@@PAKPBEK@Z ENDP

; ORIGINAL: 0x005D0D82 sub_5d0d82 0x005D0D82-0x005D1278 FILE BYTE_EXACT
; RECOVERY_BINDING: v1 {"evidence": ["recovery/tasks/movie-decoder-owner-oct5.json", "pinned caller/body and shared-storage review; fresh VC6 public symbol", "Complete typed VLC/range decode plus 8 row and 8 column transforms. Reuse the shared 325-DWORD accessed coefficient window and mapped sub_5d29e1/sub_5d2c0a; retain the observed fill branch and caller-supplied output pitch."], "reason": "Faithful semantic media decoder owner recovery with normalized custom-register helper interfaces. Original identities, spans and historical findings retained; no matching, runtime or game acceptance granted."}
; symbol    ?media_read_block@@YAKPAUMediaDecoderContext@@KPBEPAEHK@Z
; TRIED: judged on its own disassembly (a prior batch-10 note on this file was removed as recorded-on-a-placeholder; this supersedes it with fresh evidence). This is genuinely register-passing on BOTH sides - entry and its two callees - not just parameter count: - entry: `push ecx; push edx; sub esp,0x300` then the body reads `esi` (`mov edx,[esi]` at 0x5D0D8C, later `unaff_ESI[idx]`), `edi` (`unaff_EDI>>5` / `unaff_EDI&0x1f` as a bitstream bit-cursor from the first instruction that touches it, 0x5D0DB4), `ebp` (`[ebp+(edi>>5)*4]` at 0x5D0DBB, a bitstream data base) and `eax` (`imul edx` at 0x5D0D91 multiplies THE INCOMING eax, never loaded from anywhere) - Ghidra's own decompile names all four unaff_EBP/unaff_ESI/unaff_EDI/in_EAX, i.e. its dataflow analysis independently found no definition for them inside this function either. ecx/edx ARE ordinary __fastcall params (pushed to [esp] then reloaded near the tail at 0x5D10D8/0x5D1196), so the two-argument part alone would be expressible - it is the extra four registers that are not. - callees: the eight `call 0x5d29e1` sites (0x5D1057..0x5D10D3) and eight `call 0x5d2c0a` sites (0x5D10E6..0x5D117E) each set up ONLY `esi`/`edi` immediately before the call (`lea esi,[esp+N]; lea edi,[esp+M]; call`) - no ecx/edx/stack push at all. No MSVC convention (cdecl/stdcall/fastcall/thiscall) passes arguments in esi/edi, so even a correct internal transcription of media_read_block could not legally CALL its own two helpers from standard C++. This is two independent, compounding blockers (the entry contract and the call sites inside it), and both require `__asm`/`_emit` to express, which the rules bar outright regardless of effort spent. Left the compiling placeholder in place (MISMATCH #0, same divergence point any body would hit given the prologue itself can't match) rather than writing an untestable ~150-line transcription whose only achievable tier is identical to what is already there.
; Historical placeholder-era facts/table findings (retained; storage is now source-owned):
; Historical emitted symbol    ?media_read_block@@YAHXZ
; size      1270 bytes
; prototype
; callers   1   call targets   2
; kind      game
; flags     hidden;sp_ready;purged_ok
; calls     0x005D29E1 0x005D2C0A
;
; TABLES this body reads, recorded here because the placeholder does not
; reference them and so carries no binding (naming them would bind names to
; nothing): 0x009C9698 a Huffman escape length/value table indexed by a
; 15-bit code >> 0xd; 0x009C95AC a small index-remap table indexed by a
; decoded code length, feeding the weight array; plus six short lookup
; tables selected by leading-zero-count-style range checks
; (0x800/0x400/0x200/0x100/0x80/0x40/0x20). The whole function is a
; Huffman/range-coded bitstream decoder over a 64-entry int weight table -
; the DCT-coefficient stage of the movie codec, to judge by the table shapes
; and the 64-int output.
; Hand-written asm (EA uV decoder module): no prologue, esi/edi/ebx/ebp register inputs.
?media_read_block@@YAKPAUMediaDecoderContext@@KPBEPAEHK@Z PROC PUBLIC
        push ecx
        push edx
        sub esp, 300h
        xor ebx, ebx
        mov edx, dword ptr [esi]
        lea ecx, [esp]
        imul edx
        mov dword ptr [ecx + 4], ebx
        mov dword ptr [ecx + 8], ebx
        mov dword ptr [ecx + 0ch], ebx
        mov dword ptr [ecx + 10h], ebx
        mov dword ptr [ecx + 14h], ebx
        mov dword ptr [ecx + 18h], ebx
        mov dword ptr [ecx + 1ch], ebx
        mov dword ptr [ecx + 20h], ebx
        mov dword ptr [ecx + 24h], ebx
        mov dword ptr [ecx + 28h], ebx
        mov dword ptr [ecx + 2ch], ebx
        mov dword ptr [ecx + 30h], ebx
        mov dword ptr [ecx + 34h], ebx
        mov dword ptr [ecx + 38h], ebx
        mov dword ptr [ecx + 3ch], ebx
        mov dword ptr [ecx + 40h], ebx
        mov dword ptr [ecx + 44h], ebx
        mov dword ptr [ecx + 48h], ebx
        mov dword ptr [ecx + 4ch], ebx
        mov dword ptr [ecx + 50h], ebx
        mov dword ptr [ecx + 54h], ebx
        mov dword ptr [ecx + 58h], ebx
        mov dword ptr [ecx + 5ch], ebx
        mov dword ptr [ecx + 60h], ebx
        mov dword ptr [ecx + 64h], ebx
        mov dword ptr [ecx + 68h], ebx
        mov dword ptr [ecx + 6ch], ebx
        mov dword ptr [ecx + 70h], ebx
        mov dword ptr [ecx + 74h], ebx
        mov dword ptr [ecx + 78h], ebx
        mov dword ptr [ecx + 7ch], ebx
        mov dword ptr [ecx + 80h], ebx
        mov dword ptr [ecx + 84h], ebx
        mov dword ptr [ecx + 88h], ebx
        mov dword ptr [ecx + 8ch], ebx
        mov dword ptr [ecx + 90h], ebx
        mov dword ptr [ecx + 94h], ebx
        mov dword ptr [ecx + 98h], ebx
        mov dword ptr [ecx + 9ch], ebx
        mov dword ptr [ecx + 0a0h], ebx
        mov dword ptr [ecx + 0a4h], ebx
        mov dword ptr [ecx + 0a8h], ebx
        mov dword ptr [ecx + 0ach], ebx
        mov dword ptr [ecx + 0b0h], ebx
        mov dword ptr [ecx + 0b4h], ebx
        mov dword ptr [ecx + 0b8h], ebx
        mov dword ptr [ecx + 0bch], ebx
        mov dword ptr [ecx + 0c0h], ebx
        mov dword ptr [ecx + 0c4h], ebx
        mov dword ptr [ecx + 0c8h], ebx
        mov dword ptr [ecx + 0cch], ebx
        mov dword ptr [ecx + 0d0h], ebx
        mov dword ptr [ecx + 0d4h], ebx
        mov dword ptr [ecx + 0d8h], ebx
        mov dword ptr [ecx + 0dch], ebx
        mov dword ptr [ecx + 0e0h], ebx
        mov dword ptr [ecx + 0e4h], ebx
        mov dword ptr [ecx + 0e8h], ebx
        mov dword ptr [ecx + 0ech], ebx
        mov dword ptr [ecx + 0f0h], ebx
        mov dword ptr [ecx + 0f4h], ebx
        mov dword ptr [ecx + 0f8h], ebx
        mov dword ptr [ecx + 0fch], ebx
        mov dword ptr [ecx], eax
        mov bl, 3fh
        mov edx, edi
        shr edx, 5
        mov ecx, edi
        mov eax, dword ptr [ebp + edx*4]
        mov edx, dword ptr [ebp + edx*4 + 4]
        shld eax, edx, cl
        shr eax, 0fh
        mov ecx, eax
        cmp eax, 8000h
        jl m5d0d82_5d0f34
m5d0d82_5d0ed2:
        shr eax, 0dh
        mov edx, dword ptr [eax*4 + ?movie_media_coefficient_tables@@3UMediaCoefficientTableStorage@@A + 104h]
m5d0d82_5d0edc:
        mov eax, edx
        shr edx, 10h
        add edi, edx
        cmp ah, 41h
        je m5d0d82_5d1040
        ja m5d0d82_5d0fc7
        neg edx
        sub bl, ah
        add edx, 10h
        and eax, 0ffh
        inc edi
        bt ecx, edx
        jae m5d0d82_5d0f06
        neg eax
m5d0d82_5d0f06:
        mov ecx, dword ptr [ebx*4 + ?movie_media_coefficient_tables@@3UMediaCoefficientTableStorage@@A + 18h]
        mov edx, dword ptr [esi + ecx*4]
        imul eax, edx
        mov dword ptr [esp + ecx*4], eax
        mov edx, edi
        shr edx, 5
        mov ecx, edi
        mov eax, dword ptr [ebp + edx*4]
        mov edx, dword ptr [ebp + edx*4 + 4]
        shld eax, edx, cl
        shr eax, 0fh
        mov ecx, eax
        cmp eax, 8000h
        jge m5d0d82_5d0ed2
m5d0d82_5d0f34:
        cmp eax, 800h
        jl m5d0d82_5d0f47
        shr eax, 9
        mov edx, dword ptr [eax*4 + ?movie_media_coefficient_tables@@3UMediaCoefficientTableStorage@@A + 134h]
        jmp m5d0d82_5d0edc
m5d0d82_5d0f47:
        cmp eax, 400h
        jl m5d0d82_5d0f5a
        shr eax, 7
        mov edx, dword ptr [eax*4 + ?movie_media_coefficient_tables@@3UMediaCoefficientTableStorage@@A + 214h]
        jmp m5d0d82_5d0edc
m5d0d82_5d0f5a:
        cmp eax, 200h
        jl m5d0d82_5d0f70
        shr eax, 5
        mov edx, dword ptr [eax*4 + ?movie_media_coefficient_tables@@3UMediaCoefficientTableStorage@@A + 214h]
        jmp m5d0d82_5d0edc
m5d0d82_5d0f70:
        cmp eax, 100h
        jl m5d0d82_5d0f86
        shr eax, 4
        mov edx, dword ptr [eax*4 + ?movie_media_coefficient_tables@@3UMediaCoefficientTableStorage@@A + 254h]
        jmp m5d0d82_5d0edc
m5d0d82_5d0f86:
        cmp eax, 80h
        jl m5d0d82_5d0f9c
        shr eax, 3
        mov edx, dword ptr [eax*4 + ?movie_media_coefficient_tables@@3UMediaCoefficientTableStorage@@A + 294h]
        jmp m5d0d82_5d0edc
m5d0d82_5d0f9c:
        cmp eax, 40h
        jl m5d0d82_5d0fb0
        shr eax, 2
        mov edx, dword ptr [eax*4 + ?movie_media_coefficient_tables@@3UMediaCoefficientTableStorage@@A + 2d4h]
        jmp m5d0d82_5d0edc
m5d0d82_5d0fb0:
        cmp eax, 20h
        jl m5d0d82_5d1040
        shr eax, 1
        mov edx, dword ptr [eax*4 + ?movie_media_coefficient_tables@@3UMediaCoefficientTableStorage@@A + 314h]
        jmp m5d0d82_5d0edc
m5d0d82_5d0fc7:
        mov edx, edi
        mov ecx, edi
        shr edx, 5
        mov eax, dword ptr [ebp + edx*4]
        mov edx, dword ptr [ebp + edx*4 + 4]
        shld eax, edx, cl
        shr eax, 12h
        add edi, 0eh
        sub bl, ah
        dec bl
        and eax, 0ffh
        jne m5d0d82_5d1007
        mov edx, edi
        mov ecx, edi
        shr edx, 5
        mov eax, dword ptr [ebp + edx*4]
        mov edx, dword ptr [ebp + edx*4 + 4]
        shld eax, edx, cl
        shr eax, 18h
        add edi, 8
        jmp m5d0d82_5d0f06
m5d0d82_5d1007:
        cmp eax, 80h
        jne m5d0d82_5d1030
        mov edx, edi
        mov ecx, edi
        shr edx, 5
        mov eax, dword ptr [ebp + edx*4]
        mov edx, dword ptr [ebp + edx*4 + 4]
        shld eax, edx, cl
        shr eax, 18h
        add edi, 8
        sub eax, 100h
        jmp m5d0d82_5d0f06
m5d0d82_5d1030:
        jle m5d0d82_5d0f06
        sub eax, 100h
        jmp m5d0d82_5d0f06
m5d0d82_5d1040:
        cmp bl, 3fh
        je m5d0d82_5d1193
        push esi
        push ebp
        push edi
        lea esi, [esp + 0ch]
        lea edi, [esp + 10ch]
        call _media_idct_first_pass
        lea esi, [esp + 2ch]
        lea edi, [esp + 110h]
        call _media_idct_first_pass
        lea esi, [esp + 4ch]
        lea edi, [esp + 114h]
        call _media_idct_first_pass
        lea esi, [esp + 6ch]
        lea edi, [esp + 118h]
        call _media_idct_first_pass
        lea esi, [esp + 8ch]
        lea edi, [esp + 11ch]
        call _media_idct_first_pass
        lea esi, [esp + 0ach]
        lea edi, [esp + 120h]
        call _media_idct_first_pass
        lea esi, [esp + 0cch]
        lea edi, [esp + 124h]
        call _media_idct_first_pass
        lea esi, [esp + 0ech]
        lea edi, [esp + 128h]
        call _media_idct_first_pass
        mov edi, dword ptr [esp + 30ch]
        lea esi, [esp + 10ch]
        call _media_idct_second_pass_scaled
        mov eax, dword ptr [esp + 310h]
        add edi, eax
        lea esi, [esp + 130h]
        call _media_idct_second_pass_scaled
        mov eax, dword ptr [esp + 310h]
        add edi, eax
        lea esi, [esp + 154h]
        call _media_idct_second_pass_scaled
        mov eax, dword ptr [esp + 310h]
        add edi, eax
        lea esi, [esp + 178h]
        call _media_idct_second_pass_scaled
        mov eax, dword ptr [esp + 310h]
        add edi, eax
        lea esi, [esp + 19ch]
        call _media_idct_second_pass_scaled
        mov eax, dword ptr [esp + 310h]
        add edi, eax
        lea esi, [esp + 1c0h]
        call _media_idct_second_pass_scaled
        mov eax, dword ptr [esp + 310h]
        add edi, eax
        lea esi, [esp + 1e4h]
        call _media_idct_second_pass_scaled
        mov eax, dword ptr [esp + 310h]
        add edi, eax
        lea esi, [esp + 208h]
        call _media_idct_second_pass_scaled
        mov eax, dword ptr [esp + 310h]
        add edi, eax
        pop edi
        pop ebp
        pop esi
        add esp, 300h
        pop edx
        pop ecx
        ret
m5d0d82_5d1193:
        mov eax, dword ptr [esp]
        mov edx, dword ptr [esp + 300h]
        sar eax, 11h
        mov ebx, dword ptr [esp + 304h]
        mov dword ptr [edx], eax
        mov dword ptr [edx + 4], eax
        mov dword ptr [edx + 8], eax
        mov dword ptr [edx + 0ch], eax
        mov dword ptr [edx + 10h], eax
        mov dword ptr [edx + 14h], eax
        mov dword ptr [edx + 18h], eax
        mov dword ptr [edx + 1ch], eax
        add edx, ebx
        mov dword ptr [edx], eax
        mov dword ptr [edx + 4], eax
        mov dword ptr [edx + 8], eax
        mov dword ptr [edx + 0ch], eax
        mov dword ptr [edx + 10h], eax
        mov dword ptr [edx + 14h], eax
        mov dword ptr [edx + 18h], eax
        mov dword ptr [edx + 1ch], eax
        add edx, ebx
        mov dword ptr [edx], eax
        mov dword ptr [edx + 4], eax
        mov dword ptr [edx + 8], eax
        mov dword ptr [edx + 0ch], eax
        mov dword ptr [edx + 10h], eax
        mov dword ptr [edx + 14h], eax
        mov dword ptr [edx + 18h], eax
        mov dword ptr [edx + 1ch], eax
        add edx, ebx
        mov dword ptr [edx], eax
        mov dword ptr [edx + 4], eax
        mov dword ptr [edx + 8], eax
        mov dword ptr [edx + 0ch], eax
        mov dword ptr [edx + 10h], eax
        mov dword ptr [edx + 14h], eax
        mov dword ptr [edx + 18h], eax
        mov dword ptr [edx + 1ch], eax
        add edx, ebx
        mov dword ptr [edx], eax
        mov dword ptr [edx + 4], eax
        mov dword ptr [edx + 8], eax
        mov dword ptr [edx + 0ch], eax
        mov dword ptr [edx + 10h], eax
        mov dword ptr [edx + 14h], eax
        mov dword ptr [edx + 18h], eax
        mov dword ptr [edx + 1ch], eax
        add edx, ebx
        mov dword ptr [edx], eax
        mov dword ptr [edx + 4], eax
        mov dword ptr [edx + 8], eax
        mov dword ptr [edx + 0ch], eax
        mov dword ptr [edx + 10h], eax
        mov dword ptr [edx + 14h], eax
        mov dword ptr [edx + 18h], eax
        mov dword ptr [edx + 1ch], eax
        add edx, ebx
        mov dword ptr [edx], eax
        mov dword ptr [edx + 4], eax
        mov dword ptr [edx + 8], eax
        mov dword ptr [edx + 0ch], eax
        mov dword ptr [edx + 10h], eax
        mov dword ptr [edx + 14h], eax
        mov dword ptr [edx + 18h], eax
        mov dword ptr [edx + 1ch], eax
        add edx, ebx
        mov dword ptr [edx], eax
        mov dword ptr [edx + 4], eax
        mov dword ptr [edx + 8], eax
        mov dword ptr [edx + 0ch], eax
        mov dword ptr [edx + 10h], eax
        mov dword ptr [edx + 14h], eax
        mov dword ptr [edx + 18h], eax
        mov dword ptr [edx + 1ch], eax
        add edx, ebx
        add esp, 300h
        pop edx
        pop ecx
        ret
?media_read_block@@YAKPAUMediaDecoderContext@@KPBEPAEHK@Z ENDP

; ORIGINAL: 0x005D1278 sub_5d1278 0x005D1278-0x005D1466 FILE BYTE_EXACT
; RECOVERY_BINDING: v1 {"evidence": ["recovery/tasks/movie-decoder-owner-oct5.json", "Pinned input is the runtime+0x3F8 decoder context. Capture input/cursor once, decode the six blocks, publish context+0x204, then emit sixteen rows through 0x5D2536.", "The source DWORD scratch rows at offsets row*16 and 256+(row/2)*8 reproduce the existing byte offsets without cross-type pointer casts. Retain 512 words and original byte pitch; the source interface is not a recovered private register ABI."], "reason": "Use direct raw-word rows and a byte destination for the existing packed-row helper while preserving bitstream capture/commit and the original sixteen-row conversion sequence."}
; symbol    ?media_decode_block_8@@YAXPAEHPAUMediaDecoderContext@@@Z
; TRIED: media_write_row_8/media_read_macroblock take no C-expressible params (register- implicit edi/esi/ebp with no prologue); the esi/edi/ebp setup before each bare call cannot be threaded through a normal argument list without __asm, so the calls below are faithful in COUNT and ORDER, not operands.
; Hand-written asm (EA uV decoder module): saves ecx/edx with the callee-saved set, register-convention callees.
?media_decode_block_8@@YAXPAEHPAUMediaDecoderContext@@@Z PROC PUBLIC
        push ebx
        push ecx
        push edx
        push esi
        push edi
        push ebp
        sub esp, 800h
        mov esi, dword ptr [esp + 824h]
        mov ebp, dword ptr [esi + 200h]
        mov edi, dword ptr [esi + 204h]
        call ?media_read_macroblock@@YAKPAUMediaDecoderContext@@PAKPBEK@Z
        mov dword ptr [esi + 204h], edi
        mov ebp, dword ptr [esp + 81ch]
        lea esi, [esp]
        lea edi, [esp + 400h]
        call ?media_write_row_8@@YAXPAK0PAE@Z
        mov eax, dword ptr [esp + 820h]
        lea esi, [esp + 40h]
        lea edi, [esp + 400h]
        add ebp, eax
        call ?media_write_row_8@@YAXPAK0PAE@Z
        mov eax, dword ptr [esp + 820h]
        lea esi, [esp + 80h]
        lea edi, [esp + 420h]
        add ebp, eax
        call ?media_write_row_8@@YAXPAK0PAE@Z
        mov eax, dword ptr [esp + 820h]
        lea esi, [esp + 0c0h]
        lea edi, [esp + 420h]
        add ebp, eax
        call ?media_write_row_8@@YAXPAK0PAE@Z
        mov eax, dword ptr [esp + 820h]
        lea esi, [esp + 100h]
        lea edi, [esp + 440h]
        add ebp, eax
        call ?media_write_row_8@@YAXPAK0PAE@Z
        mov eax, dword ptr [esp + 820h]
        lea esi, [esp + 140h]
        lea edi, [esp + 440h]
        add ebp, eax
        call ?media_write_row_8@@YAXPAK0PAE@Z
        mov eax, dword ptr [esp + 820h]
        lea esi, [esp + 180h]
        lea edi, [esp + 460h]
        add ebp, eax
        call ?media_write_row_8@@YAXPAK0PAE@Z
        mov eax, dword ptr [esp + 820h]
        lea esi, [esp + 1c0h]
        lea edi, [esp + 460h]
        add ebp, eax
        call ?media_write_row_8@@YAXPAK0PAE@Z
        mov eax, dword ptr [esp + 820h]
        lea esi, [esp + 200h]
        lea edi, [esp + 480h]
        add ebp, eax
        call ?media_write_row_8@@YAXPAK0PAE@Z
        mov eax, dword ptr [esp + 820h]
        lea esi, [esp + 240h]
        lea edi, [esp + 480h]
        add ebp, eax
        call ?media_write_row_8@@YAXPAK0PAE@Z
        mov eax, dword ptr [esp + 820h]
        lea esi, [esp + 280h]
        lea edi, [esp + 4a0h]
        add ebp, eax
        call ?media_write_row_8@@YAXPAK0PAE@Z
        mov eax, dword ptr [esp + 820h]
        lea esi, [esp + 2c0h]
        lea edi, [esp + 4a0h]
        add ebp, eax
        call ?media_write_row_8@@YAXPAK0PAE@Z
        mov eax, dword ptr [esp + 820h]
        lea esi, [esp + 300h]
        lea edi, [esp + 4c0h]
        add ebp, eax
        call ?media_write_row_8@@YAXPAK0PAE@Z
        mov eax, dword ptr [esp + 820h]
        lea esi, [esp + 340h]
        lea edi, [esp + 4c0h]
        add ebp, eax
        call ?media_write_row_8@@YAXPAK0PAE@Z
        mov eax, dword ptr [esp + 820h]
        lea esi, [esp + 380h]
        lea edi, [esp + 4e0h]
        add ebp, eax
        call ?media_write_row_8@@YAXPAK0PAE@Z
        mov eax, dword ptr [esp + 820h]
        lea esi, [esp + 3c0h]
        lea edi, [esp + 4e0h]
        add ebp, eax
        call ?media_write_row_8@@YAXPAK0PAE@Z
        add esp, 800h
        pop ebp
        pop edi
        pop esi
        pop edx
        pop ecx
        pop ebx
        ret
?media_decode_block_8@@YAXPAEHPAUMediaDecoderContext@@@Z ENDP

; ORIGINAL: 0x005D1466 sub_5d1466 0x005D1466-0x005D1654 FILE BYTE_EXACT
; RECOVERY_BINDING: v1 {"evidence": ["recovery/tasks/movie-decoder-owner-oct5.json", "pinned caller/body and shared-storage review; fresh VC6 public symbol", "Store the advanced +0x204 cursor after composed decode, then execute sixteen 5D2037 output calls using the saved stack pitch/output arguments."], "reason": "Faithful semantic media decoder owner recovery with normalized custom-register helper interfaces. Original identities, spans and historical findings retained; no matching, runtime or game acceptance granted."}
; symbol    ?media_decode_block_16_table@@YAXPAEHPAUMediaDecoderContext@@@Z
; TRIED: callee (media_write_row_16_table) takes its args in esi/edi/ebp with no stack push before `call` - no cdecl/fastcall signature the compiler can be told to use reproduces that register setup without __asm, which is barred. Landed with plausible field offsets and call count/order; prologue register save order and the per-call register loads do not match.
; Hand-written asm (EA uV decoder module): saves ecx/edx with the callee-saved set, register-convention callees.
?media_decode_block_16_table@@YAXPAEHPAUMediaDecoderContext@@@Z PROC PUBLIC
        push ebx
        push ecx
        push edx
        push esi
        push edi
        push ebp
        sub esp, 800h
        mov esi, dword ptr [esp + 824h]
        mov ebp, dword ptr [esi + 200h]
        mov edi, dword ptr [esi + 204h]
        call ?media_read_macroblock@@YAKPAUMediaDecoderContext@@PAKPBEK@Z
        mov dword ptr [esi + 204h], edi
        mov ebp, dword ptr [esp + 81ch]
        lea esi, [esp]
        lea edi, [esp + 400h]
        call ?media_write_row_16_table@@YAXPAH0PAI@Z
        mov eax, dword ptr [esp + 820h]
        lea esi, [esp + 40h]
        lea edi, [esp + 400h]
        add ebp, eax
        call ?media_write_row_16_table@@YAXPAH0PAI@Z
        mov eax, dword ptr [esp + 820h]
        lea esi, [esp + 80h]
        lea edi, [esp + 420h]
        add ebp, eax
        call ?media_write_row_16_table@@YAXPAH0PAI@Z
        mov eax, dword ptr [esp + 820h]
        lea esi, [esp + 0c0h]
        lea edi, [esp + 420h]
        add ebp, eax
        call ?media_write_row_16_table@@YAXPAH0PAI@Z
        mov eax, dword ptr [esp + 820h]
        lea esi, [esp + 100h]
        lea edi, [esp + 440h]
        add ebp, eax
        call ?media_write_row_16_table@@YAXPAH0PAI@Z
        mov eax, dword ptr [esp + 820h]
        lea esi, [esp + 140h]
        lea edi, [esp + 440h]
        add ebp, eax
        call ?media_write_row_16_table@@YAXPAH0PAI@Z
        mov eax, dword ptr [esp + 820h]
        lea esi, [esp + 180h]
        lea edi, [esp + 460h]
        add ebp, eax
        call ?media_write_row_16_table@@YAXPAH0PAI@Z
        mov eax, dword ptr [esp + 820h]
        lea esi, [esp + 1c0h]
        lea edi, [esp + 460h]
        add ebp, eax
        call ?media_write_row_16_table@@YAXPAH0PAI@Z
        mov eax, dword ptr [esp + 820h]
        lea esi, [esp + 200h]
        lea edi, [esp + 480h]
        add ebp, eax
        call ?media_write_row_16_table@@YAXPAH0PAI@Z
        mov eax, dword ptr [esp + 820h]
        lea esi, [esp + 240h]
        lea edi, [esp + 480h]
        add ebp, eax
        call ?media_write_row_16_table@@YAXPAH0PAI@Z
        mov eax, dword ptr [esp + 820h]
        lea esi, [esp + 280h]
        lea edi, [esp + 4a0h]
        add ebp, eax
        call ?media_write_row_16_table@@YAXPAH0PAI@Z
        mov eax, dword ptr [esp + 820h]
        lea esi, [esp + 2c0h]
        lea edi, [esp + 4a0h]
        add ebp, eax
        call ?media_write_row_16_table@@YAXPAH0PAI@Z
        mov eax, dword ptr [esp + 820h]
        lea esi, [esp + 300h]
        lea edi, [esp + 4c0h]
        add ebp, eax
        call ?media_write_row_16_table@@YAXPAH0PAI@Z
        mov eax, dword ptr [esp + 820h]
        lea esi, [esp + 340h]
        lea edi, [esp + 4c0h]
        add ebp, eax
        call ?media_write_row_16_table@@YAXPAH0PAI@Z
        mov eax, dword ptr [esp + 820h]
        lea esi, [esp + 380h]
        lea edi, [esp + 4e0h]
        add ebp, eax
        call ?media_write_row_16_table@@YAXPAH0PAI@Z
        mov eax, dword ptr [esp + 820h]
        lea esi, [esp + 3c0h]
        lea edi, [esp + 4e0h]
        add ebp, eax
        call ?media_write_row_16_table@@YAXPAH0PAI@Z
        add esp, 800h
        pop ebp
        pop edi
        pop esi
        pop edx
        pop ecx
        pop ebx
        ret
?media_decode_block_16_table@@YAXPAEHPAUMediaDecoderContext@@@Z ENDP

; ORIGINAL: 0x005D1654 sub_5d1654 0x005D1654-0x005D1842 FILE BYTE_EXACT
; RECOVERY_BINDING: v1 {"evidence": ["recovery/tasks/movie-decoder-owner-oct5.json", "pinned caller/body and shared-storage review; fresh VC6 public symbol", "Store the advanced +0x204 cursor after six-block decode, then execute sixteen 5D1B88 output calls."], "reason": "Faithful semantic media decoder owner recovery with normalized custom-register helper interfaces. Original identities, spans and historical findings retained; no matching, runtime or game acceptance granted."}
; symbol    ?media_decode_block_32_table@@YAXPAEHPAUMediaDecoderContext@@@Z
; TRIED: callee (media_write_row_32_table) takes its args in esi/edi/ebp with no stack push before `call` - no cdecl/fastcall signature the compiler can be told to use reproduces that register setup without __asm, which is barred. Landed with plausible field offsets and call count/order; prologue register save order and the per-call register loads do not match.
; Hand-written asm (EA uV decoder module): saves ecx/edx with the callee-saved set, register-convention callees.
?media_decode_block_32_table@@YAXPAEHPAUMediaDecoderContext@@@Z PROC PUBLIC
        push ebx
        push ecx
        push edx
        push esi
        push edi
        push ebp
        sub esp, 800h
        mov esi, dword ptr [esp + 824h]
        mov ebp, dword ptr [esi + 200h]
        mov edi, dword ptr [esi + 204h]
        call ?media_read_macroblock@@YAKPAUMediaDecoderContext@@PAKPBEK@Z
        mov dword ptr [esi + 204h], edi
        mov ebp, dword ptr [esp + 81ch]
        lea esi, [esp]
        lea edi, [esp + 400h]
        call ?media_write_row_32_table@@YAXPAIPAH1@Z
        mov eax, dword ptr [esp + 820h]
        lea esi, [esp + 40h]
        lea edi, [esp + 400h]
        add ebp, eax
        call ?media_write_row_32_table@@YAXPAIPAH1@Z
        mov eax, dword ptr [esp + 820h]
        lea esi, [esp + 80h]
        lea edi, [esp + 420h]
        add ebp, eax
        call ?media_write_row_32_table@@YAXPAIPAH1@Z
        mov eax, dword ptr [esp + 820h]
        lea esi, [esp + 0c0h]
        lea edi, [esp + 420h]
        add ebp, eax
        call ?media_write_row_32_table@@YAXPAIPAH1@Z
        mov eax, dword ptr [esp + 820h]
        lea esi, [esp + 100h]
        lea edi, [esp + 440h]
        add ebp, eax
        call ?media_write_row_32_table@@YAXPAIPAH1@Z
        mov eax, dword ptr [esp + 820h]
        lea esi, [esp + 140h]
        lea edi, [esp + 440h]
        add ebp, eax
        call ?media_write_row_32_table@@YAXPAIPAH1@Z
        mov eax, dword ptr [esp + 820h]
        lea esi, [esp + 180h]
        lea edi, [esp + 460h]
        add ebp, eax
        call ?media_write_row_32_table@@YAXPAIPAH1@Z
        mov eax, dword ptr [esp + 820h]
        lea esi, [esp + 1c0h]
        lea edi, [esp + 460h]
        add ebp, eax
        call ?media_write_row_32_table@@YAXPAIPAH1@Z
        mov eax, dword ptr [esp + 820h]
        lea esi, [esp + 200h]
        lea edi, [esp + 480h]
        add ebp, eax
        call ?media_write_row_32_table@@YAXPAIPAH1@Z
        mov eax, dword ptr [esp + 820h]
        lea esi, [esp + 240h]
        lea edi, [esp + 480h]
        add ebp, eax
        call ?media_write_row_32_table@@YAXPAIPAH1@Z
        mov eax, dword ptr [esp + 820h]
        lea esi, [esp + 280h]
        lea edi, [esp + 4a0h]
        add ebp, eax
        call ?media_write_row_32_table@@YAXPAIPAH1@Z
        mov eax, dword ptr [esp + 820h]
        lea esi, [esp + 2c0h]
        lea edi, [esp + 4a0h]
        add ebp, eax
        call ?media_write_row_32_table@@YAXPAIPAH1@Z
        mov eax, dword ptr [esp + 820h]
        lea esi, [esp + 300h]
        lea edi, [esp + 4c0h]
        add ebp, eax
        call ?media_write_row_32_table@@YAXPAIPAH1@Z
        mov eax, dword ptr [esp + 820h]
        lea esi, [esp + 340h]
        lea edi, [esp + 4c0h]
        add ebp, eax
        call ?media_write_row_32_table@@YAXPAIPAH1@Z
        mov eax, dword ptr [esp + 820h]
        lea esi, [esp + 380h]
        lea edi, [esp + 4e0h]
        add ebp, eax
        call ?media_write_row_32_table@@YAXPAIPAH1@Z
        mov eax, dword ptr [esp + 820h]
        lea esi, [esp + 3c0h]
        lea edi, [esp + 4e0h]
        add ebp, eax
        call ?media_write_row_32_table@@YAXPAIPAH1@Z
        add esp, 800h
        pop ebp
        pop edi
        pop esi
        pop edx
        pop ecx
        pop ebx
        ret
?media_decode_block_32_table@@YAXPAEHPAUMediaDecoderContext@@@Z ENDP

; ORIGINAL: 0x005D1842 sub_5d1842 0x005D1842-0x005D1A30 FILE BYTE_EXACT
; RECOVERY_BINDING: v1 {"evidence": ["recovery/tasks/movie-decoder-owner-oct5.json", "pinned caller/body and shared-storage review; fresh VC6 public symbol", "Store the advanced +0x204 cursor after six-block decode, then execute sixteen 5CF852 row outputs."], "reason": "Faithful semantic media decoder owner recovery with normalized custom-register helper interfaces. Original identities, spans and historical findings retained; no matching, runtime or game acceptance granted."}
; symbol    ?media_decode_block_16@@YAXPAEHPAUMediaDecoderContext@@@Z
; TRIED: callee (OutputPixelRow16) takes its args in esi/edi/ebp with no stack push before `call` - no cdecl/fastcall signature the compiler can be told to use reproduces that register setup without __asm, which is barred. Landed with plausible field offsets and call count/order; prologue register save order and the per-call register loads do not match.
; Hand-written asm (EA uV decoder module): saves ecx/edx with the callee-saved set, register-convention callees.
?media_decode_block_16@@YAXPAEHPAUMediaDecoderContext@@@Z PROC PUBLIC
        push ebx
        push ecx
        push edx
        push esi
        push edi
        push ebp
        sub esp, 800h
        mov esi, dword ptr [esp + 824h]
        mov ebp, dword ptr [esi + 200h]
        mov edi, dword ptr [esi + 204h]
        call ?media_read_macroblock@@YAKPAUMediaDecoderContext@@PAKPBEK@Z
        mov dword ptr [esi + 204h], edi
        mov edi, dword ptr [esp + 81ch]
        lea esi, [esp]
        lea ebx, [esp + 400h]
        call ?OutputPixelRow16@@YAXAAUMediaConversionTableStorage@@PAFPBI2@Z
        mov eax, dword ptr [esp + 820h]
        lea esi, [esp + 40h]
        lea ebx, [esp + 400h]
        add edi, eax
        call ?OutputPixelRow16@@YAXAAUMediaConversionTableStorage@@PAFPBI2@Z
        mov eax, dword ptr [esp + 820h]
        lea esi, [esp + 80h]
        lea ebx, [esp + 420h]
        add edi, eax
        call ?OutputPixelRow16@@YAXAAUMediaConversionTableStorage@@PAFPBI2@Z
        mov eax, dword ptr [esp + 820h]
        lea esi, [esp + 0c0h]
        lea ebx, [esp + 420h]
        add edi, eax
        call ?OutputPixelRow16@@YAXAAUMediaConversionTableStorage@@PAFPBI2@Z
        mov eax, dword ptr [esp + 820h]
        lea esi, [esp + 100h]
        lea ebx, [esp + 440h]
        add edi, eax
        call ?OutputPixelRow16@@YAXAAUMediaConversionTableStorage@@PAFPBI2@Z
        mov eax, dword ptr [esp + 820h]
        lea esi, [esp + 140h]
        lea ebx, [esp + 440h]
        add edi, eax
        call ?OutputPixelRow16@@YAXAAUMediaConversionTableStorage@@PAFPBI2@Z
        mov eax, dword ptr [esp + 820h]
        lea esi, [esp + 180h]
        lea ebx, [esp + 460h]
        add edi, eax
        call ?OutputPixelRow16@@YAXAAUMediaConversionTableStorage@@PAFPBI2@Z
        mov eax, dword ptr [esp + 820h]
        lea esi, [esp + 1c0h]
        lea ebx, [esp + 460h]
        add edi, eax
        call ?OutputPixelRow16@@YAXAAUMediaConversionTableStorage@@PAFPBI2@Z
        mov eax, dword ptr [esp + 820h]
        lea esi, [esp + 200h]
        lea ebx, [esp + 480h]
        add edi, eax
        call ?OutputPixelRow16@@YAXAAUMediaConversionTableStorage@@PAFPBI2@Z
        mov eax, dword ptr [esp + 820h]
        lea esi, [esp + 240h]
        lea ebx, [esp + 480h]
        add edi, eax
        call ?OutputPixelRow16@@YAXAAUMediaConversionTableStorage@@PAFPBI2@Z
        mov eax, dword ptr [esp + 820h]
        lea esi, [esp + 280h]
        lea ebx, [esp + 4a0h]
        add edi, eax
        call ?OutputPixelRow16@@YAXAAUMediaConversionTableStorage@@PAFPBI2@Z
        mov eax, dword ptr [esp + 820h]
        lea esi, [esp + 2c0h]
        lea ebx, [esp + 4a0h]
        add edi, eax
        call ?OutputPixelRow16@@YAXAAUMediaConversionTableStorage@@PAFPBI2@Z
        mov eax, dword ptr [esp + 820h]
        lea esi, [esp + 300h]
        lea ebx, [esp + 4c0h]
        add edi, eax
        call ?OutputPixelRow16@@YAXAAUMediaConversionTableStorage@@PAFPBI2@Z
        mov eax, dword ptr [esp + 820h]
        lea esi, [esp + 340h]
        lea ebx, [esp + 4c0h]
        add edi, eax
        call ?OutputPixelRow16@@YAXAAUMediaConversionTableStorage@@PAFPBI2@Z
        mov eax, dword ptr [esp + 820h]
        lea esi, [esp + 380h]
        lea ebx, [esp + 4e0h]
        add edi, eax
        call ?OutputPixelRow16@@YAXAAUMediaConversionTableStorage@@PAFPBI2@Z
        mov eax, dword ptr [esp + 820h]
        lea esi, [esp + 3c0h]
        lea ebx, [esp + 4e0h]
        add edi, eax
        call ?OutputPixelRow16@@YAXAAUMediaConversionTableStorage@@PAFPBI2@Z
        add esp, 800h
        pop ebp
        pop edi
        pop esi
        pop edx
        pop ecx
        pop ebx
        ret
?media_decode_block_16@@YAXPAEHPAUMediaDecoderContext@@@Z ENDP

; ORIGINAL: 0x005D1A30 sub_5d1a30 0x005D1A30-0x005D1B88 FILE BYTE_EXACT
; RECOVERY_BINDING: v1 {"evidence": ["recovery/tasks/movie-decoder-owner-oct5.json", "pinned caller/body and shared-storage review; fresh VC6 public symbol", "Store the advanced +0x204 cursor after six-block decode, then execute sixteen 5CF5C7 row outputs."], "reason": "Faithful semantic media decoder owner recovery with normalized custom-register helper interfaces. Original identities, spans and historical findings retained; no matching, runtime or game acceptance granted."}
; symbol    ?media_decode_block_32@@YAXPAEHPAUMediaDecoderContext@@@Z
; TRIED: OutputPixelRow (0x005CF5C7) is itself unrecovered and takes its row source/dest through esi/ebx/edi set by the caller before each call - a register-argument convention with no C++ expression that isn't __asm. Transcribed as 16 nullary calls in source order, matching call count/topology, not the per-call register setup.
; Hand-written asm (EA uV decoder module): saves ecx/edx with the callee-saved set, register-convention callees.
?media_decode_block_32@@YAXPAEHPAUMediaDecoderContext@@@Z PROC PUBLIC
        push ebx
        push ecx
        push edx
        push esi
        push edi
        push ebp
        mov esi, dword ptr [esp + 24h]
        mov ebp, dword ptr [esi + 200h]
        mov edi, dword ptr [esi + 204h]
        call ?media_read_macroblock@@YAKPAUMediaDecoderContext@@PAKPBEK@Z
        mov dword ptr [esi + 204h], edi
        mov edi, dword ptr [esp + 1ch]
        mov esi, offset ?movie_media_transform_workspace@@3UMediaTransformWorkspace@@A
        mov ebx, offset ?movie_media_transform_workspace@@3UMediaTransformWorkspace@@A + 400h
        call ?OutputPixelRow@@YAXAAUMediaConversionTableStorage@@PAHPBI2@Z
        add edi, dword ptr [esp + 20h]
        mov esi, offset ?movie_media_transform_workspace@@3UMediaTransformWorkspace@@A + 40h
        mov ebx, offset ?movie_media_transform_workspace@@3UMediaTransformWorkspace@@A + 400h
        call ?OutputPixelRow@@YAXAAUMediaConversionTableStorage@@PAHPBI2@Z
        add edi, dword ptr [esp + 20h]
        mov esi, offset ?movie_media_transform_workspace@@3UMediaTransformWorkspace@@A + 80h
        mov ebx, offset ?movie_media_transform_workspace@@3UMediaTransformWorkspace@@A + 420h
        call ?OutputPixelRow@@YAXAAUMediaConversionTableStorage@@PAHPBI2@Z
        add edi, dword ptr [esp + 20h]
        mov esi, offset ?movie_media_transform_workspace@@3UMediaTransformWorkspace@@A + 0c0h
        mov ebx, offset ?movie_media_transform_workspace@@3UMediaTransformWorkspace@@A + 420h
        call ?OutputPixelRow@@YAXAAUMediaConversionTableStorage@@PAHPBI2@Z
        add edi, dword ptr [esp + 20h]
        mov esi, offset ?movie_media_transform_workspace@@3UMediaTransformWorkspace@@A + 100h
        mov ebx, offset ?movie_media_transform_workspace@@3UMediaTransformWorkspace@@A + 440h
        call ?OutputPixelRow@@YAXAAUMediaConversionTableStorage@@PAHPBI2@Z
        add edi, dword ptr [esp + 20h]
        mov esi, offset ?movie_media_transform_workspace@@3UMediaTransformWorkspace@@A + 140h
        mov ebx, offset ?movie_media_transform_workspace@@3UMediaTransformWorkspace@@A + 440h
        call ?OutputPixelRow@@YAXAAUMediaConversionTableStorage@@PAHPBI2@Z
        add edi, dword ptr [esp + 20h]
        mov esi, offset ?movie_media_transform_workspace@@3UMediaTransformWorkspace@@A + 180h
        mov ebx, offset ?movie_media_transform_workspace@@3UMediaTransformWorkspace@@A + 460h
        call ?OutputPixelRow@@YAXAAUMediaConversionTableStorage@@PAHPBI2@Z
        add edi, dword ptr [esp + 20h]
        mov esi, offset ?movie_media_transform_workspace@@3UMediaTransformWorkspace@@A + 1c0h
        mov ebx, offset ?movie_media_transform_workspace@@3UMediaTransformWorkspace@@A + 460h
        call ?OutputPixelRow@@YAXAAUMediaConversionTableStorage@@PAHPBI2@Z
        add edi, dword ptr [esp + 20h]
        mov esi, offset ?movie_media_transform_workspace@@3UMediaTransformWorkspace@@A + 200h
        mov ebx, offset ?movie_media_transform_workspace@@3UMediaTransformWorkspace@@A + 480h
        call ?OutputPixelRow@@YAXAAUMediaConversionTableStorage@@PAHPBI2@Z
        add edi, dword ptr [esp + 20h]
        mov esi, offset ?movie_media_transform_workspace@@3UMediaTransformWorkspace@@A + 240h
        mov ebx, offset ?movie_media_transform_workspace@@3UMediaTransformWorkspace@@A + 480h
        call ?OutputPixelRow@@YAXAAUMediaConversionTableStorage@@PAHPBI2@Z
        add edi, dword ptr [esp + 20h]
        mov esi, offset ?movie_media_transform_workspace@@3UMediaTransformWorkspace@@A + 280h
        mov ebx, offset ?movie_media_transform_workspace@@3UMediaTransformWorkspace@@A + 4a0h
        call ?OutputPixelRow@@YAXAAUMediaConversionTableStorage@@PAHPBI2@Z
        add edi, dword ptr [esp + 20h]
        mov esi, offset ?movie_media_transform_workspace@@3UMediaTransformWorkspace@@A + 2c0h
        mov ebx, offset ?movie_media_transform_workspace@@3UMediaTransformWorkspace@@A + 4a0h
        call ?OutputPixelRow@@YAXAAUMediaConversionTableStorage@@PAHPBI2@Z
        add edi, dword ptr [esp + 20h]
        mov esi, offset ?movie_media_transform_workspace@@3UMediaTransformWorkspace@@A + 300h
        mov ebx, offset ?movie_media_transform_workspace@@3UMediaTransformWorkspace@@A + 4c0h
        call ?OutputPixelRow@@YAXAAUMediaConversionTableStorage@@PAHPBI2@Z
        add edi, dword ptr [esp + 20h]
        mov esi, offset ?movie_media_transform_workspace@@3UMediaTransformWorkspace@@A + 340h
        mov ebx, offset ?movie_media_transform_workspace@@3UMediaTransformWorkspace@@A + 4c0h
        call ?OutputPixelRow@@YAXAAUMediaConversionTableStorage@@PAHPBI2@Z
        add edi, dword ptr [esp + 20h]
        mov esi, offset ?movie_media_transform_workspace@@3UMediaTransformWorkspace@@A + 380h
        mov ebx, offset ?movie_media_transform_workspace@@3UMediaTransformWorkspace@@A + 4e0h
        call ?OutputPixelRow@@YAXAAUMediaConversionTableStorage@@PAHPBI2@Z
        add edi, dword ptr [esp + 20h]
        mov esi, offset ?movie_media_transform_workspace@@3UMediaTransformWorkspace@@A + 3c0h
        mov ebx, offset ?movie_media_transform_workspace@@3UMediaTransformWorkspace@@A + 4e0h
        call ?OutputPixelRow@@YAXAAUMediaConversionTableStorage@@PAHPBI2@Z
        pop ebp
        pop edi
        pop esi
        pop edx
        pop ecx
        pop ebx
        ret
?media_decode_block_32@@YAXPAEHPAUMediaDecoderContext@@@Z ENDP

; ORIGINAL: 0x005D1B88 sub_5d1b88 0x005D1B88-0x005D2037 FILE BYTE_EXACT
; symbol    ?media_write_row_32_table@@YAXPAIPAH1@Z
; TRIED: earlier homed into general.cpp (original TU unproved) 2026-09-03 and reverted for one reason:
; its fixed-address bindings have no naming evidence. image_data.py reads
; 6 of them and every one is zero at load - runtime-filled lookup tables
; with no .data content, no string, no arithmetic identity beyond 'a table
; indexed here' - and none is modelled anywhere in src. The homing-first rule
; does not ask for them to be invented: an unclaimed body with evidence-free
; bindings waits for the class pass that measures it in context.
; TRIED: no conventional signature can match - the original has NO prologue/epilogue and reads esi/edi/ebp as inputs set up by the CALLER (Ghidra: unaff_ESI/unaff_EDI/unaff_EBP), which is not a calling convention VC6 can target without __asm/naked (barred). Landed as a 3-pointer __cdecl function with an 8-iteration loop reproducing the exact table math (16 unrolled blocks in the original, all structurally identical) so the algorithm is faithfully documented even though the prologue can never match.
; size      1199 bytes
; prototype
; callers   1   call targets   0
; kind      game
; flags     hidden;sp_ready;purged_ok
; calls     (none)
; ESI holds 16 data indices, EDI holds two 8-DWORD selector streams at
; offsets 0 and 64, and EBP receives 16 output DWORDs. DWORD accumulation
; preserves the original x86 modulo-2^32 additions after the LUT reads.
; Hand-written asm (EA uV decoder module): no prologue, esi/edi/ebx/ebp register inputs.
?media_write_row_32_table@@YAXPAIPAH1@Z PROC PUBLIC
        mov eax, dword ptr [esi]
        mov ebx, dword ptr [edi]
        mov edx, dword ptr [edi + 100h]
        mov eax, dword ptr [eax*4 + ?movie_media_conversion_tables@@3UMediaConversionTableStorage@@A + 1b0ch]
        mov ebx, dword ptr [ebx*4 + ?movie_media_conversion_tables@@3UMediaConversionTableStorage@@A + 230ch]
        mov edx, dword ptr [edx*4 + ?movie_media_conversion_tables@@3UMediaConversionTableStorage@@A + 2b0ch]
        add eax, edx
        add edx, ebx
        add ebx, eax
        mov eax, ebx
        mov ecx, ebx
        shr ebx, 17h
        and eax, 0ff800h
        shr eax, 0bh
        and ecx, 1ffh
        mov ebx, dword ptr [ebx*4 + ?movie_media_conversion_tables@@3UMediaConversionTableStorage@@A + 2f0ch]
        mov eax, dword ptr [eax*4 + ?movie_media_conversion_tables@@3UMediaConversionTableStorage@@A + 33d4h]
        mov ecx, dword ptr [ecx*4 + ?movie_media_conversion_tables@@3UMediaConversionTableStorage@@A + 37ech]
        or eax, ebx
        mov ebx, dword ptr [esi + 4]
        or eax, ecx
        mov dword ptr [ebp], eax
        mov ecx, dword ptr [ebx*4 + ?movie_media_conversion_tables@@3UMediaConversionTableStorage@@A + 1b0ch]
        add ecx, edx
        mov edx, ecx
        mov ebx, ecx
        and ecx, 0ff800h
        shr edx, 17h
        and ebx, 1ffh
        shr ecx, 0bh
        mov edx, dword ptr [edx*4 + ?movie_media_conversion_tables@@3UMediaConversionTableStorage@@A + 2f0ch]
        mov ebx, dword ptr [ebx*4 + ?movie_media_conversion_tables@@3UMediaConversionTableStorage@@A + 37ech]
        mov ecx, dword ptr [ecx*4 + ?movie_media_conversion_tables@@3UMediaConversionTableStorage@@A + 33d4h]
        or edx, ebx
        or edx, ecx
        mov dword ptr [ebp + 4], edx
        mov eax, dword ptr [esi + 8]
        mov ebx, dword ptr [edi + 4]
        mov edx, dword ptr [edi + 104h]
        mov eax, dword ptr [eax*4 + ?movie_media_conversion_tables@@3UMediaConversionTableStorage@@A + 1b0ch]
        mov ebx, dword ptr [ebx*4 + ?movie_media_conversion_tables@@3UMediaConversionTableStorage@@A + 230ch]
        mov edx, dword ptr [edx*4 + ?movie_media_conversion_tables@@3UMediaConversionTableStorage@@A + 2b0ch]
        add eax, edx
        add edx, ebx
        add ebx, eax
        mov eax, ebx
        mov ecx, ebx
        shr ebx, 17h
        and eax, 0ff800h
        shr eax, 0bh
        and ecx, 1ffh
        mov ebx, dword ptr [ebx*4 + ?movie_media_conversion_tables@@3UMediaConversionTableStorage@@A + 2f0ch]
        mov eax, dword ptr [eax*4 + ?movie_media_conversion_tables@@3UMediaConversionTableStorage@@A + 33d4h]
        mov ecx, dword ptr [ecx*4 + ?movie_media_conversion_tables@@3UMediaConversionTableStorage@@A + 37ech]
        or eax, ebx
        mov ebx, dword ptr [esi + 0ch]
        or eax, ecx
        mov dword ptr [ebp + 8], eax
        mov ecx, dword ptr [ebx*4 + ?movie_media_conversion_tables@@3UMediaConversionTableStorage@@A + 1b0ch]
        add ecx, edx
        mov edx, ecx
        mov ebx, ecx
        and ecx, 0ff800h
        shr edx, 17h
        and ebx, 1ffh
        shr ecx, 0bh
        mov edx, dword ptr [edx*4 + ?movie_media_conversion_tables@@3UMediaConversionTableStorage@@A + 2f0ch]
        mov ebx, dword ptr [ebx*4 + ?movie_media_conversion_tables@@3UMediaConversionTableStorage@@A + 37ech]
        mov ecx, dword ptr [ecx*4 + ?movie_media_conversion_tables@@3UMediaConversionTableStorage@@A + 33d4h]
        or edx, ebx
        or edx, ecx
        mov dword ptr [ebp + 0ch], edx
        mov eax, dword ptr [esi + 10h]
        mov ebx, dword ptr [edi + 8]
        mov edx, dword ptr [edi + 108h]
        mov eax, dword ptr [eax*4 + ?movie_media_conversion_tables@@3UMediaConversionTableStorage@@A + 1b0ch]
        mov ebx, dword ptr [ebx*4 + ?movie_media_conversion_tables@@3UMediaConversionTableStorage@@A + 230ch]
        mov edx, dword ptr [edx*4 + ?movie_media_conversion_tables@@3UMediaConversionTableStorage@@A + 2b0ch]
        add eax, edx
        add edx, ebx
        add ebx, eax
        mov eax, ebx
        mov ecx, ebx
        shr ebx, 17h
        and eax, 0ff800h
        shr eax, 0bh
        and ecx, 1ffh
        mov ebx, dword ptr [ebx*4 + ?movie_media_conversion_tables@@3UMediaConversionTableStorage@@A + 2f0ch]
        mov eax, dword ptr [eax*4 + ?movie_media_conversion_tables@@3UMediaConversionTableStorage@@A + 33d4h]
        mov ecx, dword ptr [ecx*4 + ?movie_media_conversion_tables@@3UMediaConversionTableStorage@@A + 37ech]
        or eax, ebx
        mov ebx, dword ptr [esi + 14h]
        or eax, ecx
        mov dword ptr [ebp + 10h], eax
        mov ecx, dword ptr [ebx*4 + ?movie_media_conversion_tables@@3UMediaConversionTableStorage@@A + 1b0ch]
        add ecx, edx
        mov edx, ecx
        mov ebx, ecx
        and ecx, 0ff800h
        shr edx, 17h
        and ebx, 1ffh
        shr ecx, 0bh
        mov edx, dword ptr [edx*4 + ?movie_media_conversion_tables@@3UMediaConversionTableStorage@@A + 2f0ch]
        mov ebx, dword ptr [ebx*4 + ?movie_media_conversion_tables@@3UMediaConversionTableStorage@@A + 37ech]
        mov ecx, dword ptr [ecx*4 + ?movie_media_conversion_tables@@3UMediaConversionTableStorage@@A + 33d4h]
        or edx, ebx
        or edx, ecx
        mov dword ptr [ebp + 14h], edx
        mov eax, dword ptr [esi + 18h]
        mov ebx, dword ptr [edi + 0ch]
        mov edx, dword ptr [edi + 10ch]
        mov eax, dword ptr [eax*4 + ?movie_media_conversion_tables@@3UMediaConversionTableStorage@@A + 1b0ch]
        mov ebx, dword ptr [ebx*4 + ?movie_media_conversion_tables@@3UMediaConversionTableStorage@@A + 230ch]
        mov edx, dword ptr [edx*4 + ?movie_media_conversion_tables@@3UMediaConversionTableStorage@@A + 2b0ch]
        add eax, edx
        add edx, ebx
        add ebx, eax
        mov eax, ebx
        mov ecx, ebx
        shr ebx, 17h
        and eax, 0ff800h
        shr eax, 0bh
        and ecx, 1ffh
        mov ebx, dword ptr [ebx*4 + ?movie_media_conversion_tables@@3UMediaConversionTableStorage@@A + 2f0ch]
        mov eax, dword ptr [eax*4 + ?movie_media_conversion_tables@@3UMediaConversionTableStorage@@A + 33d4h]
        mov ecx, dword ptr [ecx*4 + ?movie_media_conversion_tables@@3UMediaConversionTableStorage@@A + 37ech]
        or eax, ebx
        mov ebx, dword ptr [esi + 1ch]
        or eax, ecx
        mov dword ptr [ebp + 18h], eax
        mov ecx, dword ptr [ebx*4 + ?movie_media_conversion_tables@@3UMediaConversionTableStorage@@A + 1b0ch]
        add ecx, edx
        mov edx, ecx
        mov ebx, ecx
        and ecx, 0ff800h
        shr edx, 17h
        and ebx, 1ffh
        shr ecx, 0bh
        mov edx, dword ptr [edx*4 + ?movie_media_conversion_tables@@3UMediaConversionTableStorage@@A + 2f0ch]
        mov ebx, dword ptr [ebx*4 + ?movie_media_conversion_tables@@3UMediaConversionTableStorage@@A + 37ech]
        mov ecx, dword ptr [ecx*4 + ?movie_media_conversion_tables@@3UMediaConversionTableStorage@@A + 33d4h]
        or edx, ebx
        or edx, ecx
        mov dword ptr [ebp + 1ch], edx
        mov eax, dword ptr [esi + 20h]
        mov ebx, dword ptr [edi + 10h]
        mov edx, dword ptr [edi + 110h]
        mov eax, dword ptr [eax*4 + ?movie_media_conversion_tables@@3UMediaConversionTableStorage@@A + 1b0ch]
        mov ebx, dword ptr [ebx*4 + ?movie_media_conversion_tables@@3UMediaConversionTableStorage@@A + 230ch]
        mov edx, dword ptr [edx*4 + ?movie_media_conversion_tables@@3UMediaConversionTableStorage@@A + 2b0ch]
        add eax, edx
        add edx, ebx
        add ebx, eax
        mov eax, ebx
        mov ecx, ebx
        shr ebx, 17h
        and eax, 0ff800h
        shr eax, 0bh
        and ecx, 1ffh
        mov ebx, dword ptr [ebx*4 + ?movie_media_conversion_tables@@3UMediaConversionTableStorage@@A + 2f0ch]
        mov eax, dword ptr [eax*4 + ?movie_media_conversion_tables@@3UMediaConversionTableStorage@@A + 33d4h]
        mov ecx, dword ptr [ecx*4 + ?movie_media_conversion_tables@@3UMediaConversionTableStorage@@A + 37ech]
        or eax, ebx
        mov ebx, dword ptr [esi + 24h]
        or eax, ecx
        mov dword ptr [ebp + 20h], eax
        mov ecx, dword ptr [ebx*4 + ?movie_media_conversion_tables@@3UMediaConversionTableStorage@@A + 1b0ch]
        add ecx, edx
        mov edx, ecx
        mov ebx, ecx
        and ecx, 0ff800h
        shr edx, 17h
        and ebx, 1ffh
        shr ecx, 0bh
        mov edx, dword ptr [edx*4 + ?movie_media_conversion_tables@@3UMediaConversionTableStorage@@A + 2f0ch]
        mov ebx, dword ptr [ebx*4 + ?movie_media_conversion_tables@@3UMediaConversionTableStorage@@A + 37ech]
        mov ecx, dword ptr [ecx*4 + ?movie_media_conversion_tables@@3UMediaConversionTableStorage@@A + 33d4h]
        or edx, ebx
        or edx, ecx
        mov dword ptr [ebp + 24h], edx
        mov eax, dword ptr [esi + 28h]
        mov ebx, dword ptr [edi + 14h]
        mov edx, dword ptr [edi + 114h]
        mov eax, dword ptr [eax*4 + ?movie_media_conversion_tables@@3UMediaConversionTableStorage@@A + 1b0ch]
        mov ebx, dword ptr [ebx*4 + ?movie_media_conversion_tables@@3UMediaConversionTableStorage@@A + 230ch]
        mov edx, dword ptr [edx*4 + ?movie_media_conversion_tables@@3UMediaConversionTableStorage@@A + 2b0ch]
        add eax, edx
        add edx, ebx
        add ebx, eax
        mov eax, ebx
        mov ecx, ebx
        shr ebx, 17h
        and eax, 0ff800h
        shr eax, 0bh
        and ecx, 1ffh
        mov ebx, dword ptr [ebx*4 + ?movie_media_conversion_tables@@3UMediaConversionTableStorage@@A + 2f0ch]
        mov eax, dword ptr [eax*4 + ?movie_media_conversion_tables@@3UMediaConversionTableStorage@@A + 33d4h]
        mov ecx, dword ptr [ecx*4 + ?movie_media_conversion_tables@@3UMediaConversionTableStorage@@A + 37ech]
        or eax, ebx
        mov ebx, dword ptr [esi + 2ch]
        or eax, ecx
        mov dword ptr [ebp + 28h], eax
        mov ecx, dword ptr [ebx*4 + ?movie_media_conversion_tables@@3UMediaConversionTableStorage@@A + 1b0ch]
        add ecx, edx
        mov edx, ecx
        mov ebx, ecx
        and ecx, 0ff800h
        shr edx, 17h
        and ebx, 1ffh
        shr ecx, 0bh
        mov edx, dword ptr [edx*4 + ?movie_media_conversion_tables@@3UMediaConversionTableStorage@@A + 2f0ch]
        mov ebx, dword ptr [ebx*4 + ?movie_media_conversion_tables@@3UMediaConversionTableStorage@@A + 37ech]
        mov ecx, dword ptr [ecx*4 + ?movie_media_conversion_tables@@3UMediaConversionTableStorage@@A + 33d4h]
        or edx, ebx
        or edx, ecx
        mov dword ptr [ebp + 2ch], edx
        mov eax, dword ptr [esi + 30h]
        mov ebx, dword ptr [edi + 18h]
        mov edx, dword ptr [edi + 118h]
        mov eax, dword ptr [eax*4 + ?movie_media_conversion_tables@@3UMediaConversionTableStorage@@A + 1b0ch]
        mov ebx, dword ptr [ebx*4 + ?movie_media_conversion_tables@@3UMediaConversionTableStorage@@A + 230ch]
        mov edx, dword ptr [edx*4 + ?movie_media_conversion_tables@@3UMediaConversionTableStorage@@A + 2b0ch]
        add eax, edx
        add edx, ebx
        add ebx, eax
        mov eax, ebx
        mov ecx, ebx
        shr ebx, 17h
        and eax, 0ff800h
        shr eax, 0bh
        and ecx, 1ffh
        mov ebx, dword ptr [ebx*4 + ?movie_media_conversion_tables@@3UMediaConversionTableStorage@@A + 2f0ch]
        mov eax, dword ptr [eax*4 + ?movie_media_conversion_tables@@3UMediaConversionTableStorage@@A + 33d4h]
        mov ecx, dword ptr [ecx*4 + ?movie_media_conversion_tables@@3UMediaConversionTableStorage@@A + 37ech]
        or eax, ebx
        mov ebx, dword ptr [esi + 34h]
        or eax, ecx
        mov dword ptr [ebp + 30h], eax
        mov ecx, dword ptr [ebx*4 + ?movie_media_conversion_tables@@3UMediaConversionTableStorage@@A + 1b0ch]
        add ecx, edx
        mov edx, ecx
        mov ebx, ecx
        and ecx, 0ff800h
        shr edx, 17h
        and ebx, 1ffh
        shr ecx, 0bh
        mov edx, dword ptr [edx*4 + ?movie_media_conversion_tables@@3UMediaConversionTableStorage@@A + 2f0ch]
        mov ebx, dword ptr [ebx*4 + ?movie_media_conversion_tables@@3UMediaConversionTableStorage@@A + 37ech]
        mov ecx, dword ptr [ecx*4 + ?movie_media_conversion_tables@@3UMediaConversionTableStorage@@A + 33d4h]
        or edx, ebx
        or edx, ecx
        mov dword ptr [ebp + 34h], edx
        mov eax, dword ptr [esi + 38h]
        mov ebx, dword ptr [edi + 1ch]
        mov edx, dword ptr [edi + 11ch]
        mov eax, dword ptr [eax*4 + ?movie_media_conversion_tables@@3UMediaConversionTableStorage@@A + 1b0ch]
        mov ebx, dword ptr [ebx*4 + ?movie_media_conversion_tables@@3UMediaConversionTableStorage@@A + 230ch]
        mov edx, dword ptr [edx*4 + ?movie_media_conversion_tables@@3UMediaConversionTableStorage@@A + 2b0ch]
        add eax, edx
        add edx, ebx
        add ebx, eax
        mov eax, ebx
        mov ecx, ebx
        shr ebx, 17h
        and eax, 0ff800h
        shr eax, 0bh
        and ecx, 1ffh
        mov ebx, dword ptr [ebx*4 + ?movie_media_conversion_tables@@3UMediaConversionTableStorage@@A + 2f0ch]
        mov eax, dword ptr [eax*4 + ?movie_media_conversion_tables@@3UMediaConversionTableStorage@@A + 33d4h]
        mov ecx, dword ptr [ecx*4 + ?movie_media_conversion_tables@@3UMediaConversionTableStorage@@A + 37ech]
        or eax, ebx
        mov ebx, dword ptr [esi + 3ch]
        or eax, ecx
        mov dword ptr [ebp + 38h], eax
        mov ecx, dword ptr [ebx*4 + ?movie_media_conversion_tables@@3UMediaConversionTableStorage@@A + 1b0ch]
        add ecx, edx
        mov edx, ecx
        mov ebx, ecx
        and ecx, 0ff800h
        shr edx, 17h
        and ebx, 1ffh
        shr ecx, 0bh
        mov edx, dword ptr [edx*4 + ?movie_media_conversion_tables@@3UMediaConversionTableStorage@@A + 2f0ch]
        mov ebx, dword ptr [ebx*4 + ?movie_media_conversion_tables@@3UMediaConversionTableStorage@@A + 37ech]
        mov ecx, dword ptr [ecx*4 + ?movie_media_conversion_tables@@3UMediaConversionTableStorage@@A + 33d4h]
        or edx, ebx
        or edx, ecx
        mov dword ptr [ebp + 3ch], edx
        ret
?media_write_row_32_table@@YAXPAIPAH1@Z ENDP

; ORIGINAL: 0x005D2037 sub_5d2037 0x005D2037-0x005D2536 FILE BYTE_EXACT
; symbol    ?media_write_row_16_table@@YAXPAH0PAI@Z
; TRIED: nullary per the contract head - no [esp+N]/[ebp+N] read exists anywhere in the body, but esi/edi/ebp are read from the very first instruction with no prologue and no assignment into them first, so nullary leaves the data unreachable. Proposed a 3-pointer signature (data/tables/out standing in for esi/edi/ebp) so the 8 unrolled DES-style S-box rounds compile and read correctly; this is a PROPOSAL, not decoded evidence - no standard calling convention passes 3 live registers with zero prologue, so BYTE_EXACT is structurally unreachable here short of __asm (refused). MISMATCH #0 is the prologue itself.
; size      1279 bytes
; prototype
; callers   1   call targets   0
; kind      game
; flags     hidden;sp_ready;purged_ok
; calls     (none)
; Hand-written asm (EA uV decoder module): no prologue, esi/edi/ebx/ebp register inputs.
?media_write_row_16_table@@YAXPAH0PAI@Z PROC PUBLIC
        mov eax, dword ptr [esi]
        mov ebx, dword ptr [edi]
        mov edx, dword ptr [edi + 100h]
        mov eax, dword ptr [eax*4 + ?movie_media_conversion_tables@@3UMediaConversionTableStorage@@A + 1b0ch]
        mov ebx, dword ptr [ebx*4 + ?movie_media_conversion_tables@@3UMediaConversionTableStorage@@A + 230ch]
        mov edx, dword ptr [edx*4 + ?movie_media_conversion_tables@@3UMediaConversionTableStorage@@A + 2b0ch]
        add eax, edx
        add edx, ebx
        add ebx, eax
        mov eax, ebx
        mov ecx, ebx
        shr ebx, 17h
        and eax, 0ff800h
        shr eax, 0bh
        and ecx, 1ffh
        mov ebx, dword ptr [ebx*4 + ?movie_media_conversion_tables@@3UMediaConversionTableStorage@@A + 2f0ch]
        mov eax, dword ptr [eax*4 + ?movie_media_conversion_tables@@3UMediaConversionTableStorage@@A + 33d4h]
        mov ecx, dword ptr [ecx*4 + ?movie_media_conversion_tables@@3UMediaConversionTableStorage@@A + 37ech]
        or eax, ebx
        mov ebx, dword ptr [esi + 4]
        or eax, ecx
        and eax, 0ffffh
        mov ecx, dword ptr [ebx*4 + ?movie_media_conversion_tables@@3UMediaConversionTableStorage@@A + 1b0ch]
        add ecx, edx
        mov edx, ecx
        mov ebx, ecx
        and ecx, 0ff800h
        shr edx, 17h
        and ebx, 1ffh
        shr ecx, 0bh
        mov edx, dword ptr [edx*4 + ?movie_media_conversion_tables@@3UMediaConversionTableStorage@@A + 2f0ch]
        mov ebx, dword ptr [ebx*4 + ?movie_media_conversion_tables@@3UMediaConversionTableStorage@@A + 37ech]
        mov ecx, dword ptr [ecx*4 + ?movie_media_conversion_tables@@3UMediaConversionTableStorage@@A + 33d4h]
        or edx, ebx
        or edx, ecx
        and edx, 0ffff0000h
        or edx, eax
        mov dword ptr [ebp], edx
        mov eax, dword ptr [esi + 8]
        mov ebx, dword ptr [edi + 4]
        mov edx, dword ptr [edi + 104h]
        mov eax, dword ptr [eax*4 + ?movie_media_conversion_tables@@3UMediaConversionTableStorage@@A + 1b0ch]
        mov ebx, dword ptr [ebx*4 + ?movie_media_conversion_tables@@3UMediaConversionTableStorage@@A + 230ch]
        mov edx, dword ptr [edx*4 + ?movie_media_conversion_tables@@3UMediaConversionTableStorage@@A + 2b0ch]
        add eax, edx
        add edx, ebx
        add ebx, eax
        mov eax, ebx
        mov ecx, ebx
        shr ebx, 17h
        and eax, 0ff800h
        shr eax, 0bh
        and ecx, 1ffh
        mov ebx, dword ptr [ebx*4 + ?movie_media_conversion_tables@@3UMediaConversionTableStorage@@A + 2f0ch]
        mov eax, dword ptr [eax*4 + ?movie_media_conversion_tables@@3UMediaConversionTableStorage@@A + 33d4h]
        mov ecx, dword ptr [ecx*4 + ?movie_media_conversion_tables@@3UMediaConversionTableStorage@@A + 37ech]
        or eax, ebx
        mov ebx, dword ptr [esi + 0ch]
        or eax, ecx
        and eax, 0ffffh
        mov ecx, dword ptr [ebx*4 + ?movie_media_conversion_tables@@3UMediaConversionTableStorage@@A + 1b0ch]
        add ecx, edx
        mov edx, ecx
        mov ebx, ecx
        and ecx, 0ff800h
        shr edx, 17h
        and ebx, 1ffh
        shr ecx, 0bh
        mov edx, dword ptr [edx*4 + ?movie_media_conversion_tables@@3UMediaConversionTableStorage@@A + 2f0ch]
        mov ebx, dword ptr [ebx*4 + ?movie_media_conversion_tables@@3UMediaConversionTableStorage@@A + 37ech]
        mov ecx, dword ptr [ecx*4 + ?movie_media_conversion_tables@@3UMediaConversionTableStorage@@A + 33d4h]
        or edx, ebx
        or edx, ecx
        and edx, 0ffff0000h
        or edx, eax
        mov dword ptr [ebp + 4], edx
        mov eax, dword ptr [esi + 10h]
        mov ebx, dword ptr [edi + 8]
        mov edx, dword ptr [edi + 108h]
        mov eax, dword ptr [eax*4 + ?movie_media_conversion_tables@@3UMediaConversionTableStorage@@A + 1b0ch]
        mov ebx, dword ptr [ebx*4 + ?movie_media_conversion_tables@@3UMediaConversionTableStorage@@A + 230ch]
        mov edx, dword ptr [edx*4 + ?movie_media_conversion_tables@@3UMediaConversionTableStorage@@A + 2b0ch]
        add eax, edx
        add edx, ebx
        add ebx, eax
        mov eax, ebx
        mov ecx, ebx
        shr ebx, 17h
        and eax, 0ff800h
        shr eax, 0bh
        and ecx, 1ffh
        mov ebx, dword ptr [ebx*4 + ?movie_media_conversion_tables@@3UMediaConversionTableStorage@@A + 2f0ch]
        mov eax, dword ptr [eax*4 + ?movie_media_conversion_tables@@3UMediaConversionTableStorage@@A + 33d4h]
        mov ecx, dword ptr [ecx*4 + ?movie_media_conversion_tables@@3UMediaConversionTableStorage@@A + 37ech]
        or eax, ebx
        mov ebx, dword ptr [esi + 14h]
        or eax, ecx
        and eax, 0ffffh
        mov ecx, dword ptr [ebx*4 + ?movie_media_conversion_tables@@3UMediaConversionTableStorage@@A + 1b0ch]
        add ecx, edx
        mov edx, ecx
        mov ebx, ecx
        and ecx, 0ff800h
        shr edx, 17h
        and ebx, 1ffh
        shr ecx, 0bh
        mov edx, dword ptr [edx*4 + ?movie_media_conversion_tables@@3UMediaConversionTableStorage@@A + 2f0ch]
        mov ebx, dword ptr [ebx*4 + ?movie_media_conversion_tables@@3UMediaConversionTableStorage@@A + 37ech]
        mov ecx, dword ptr [ecx*4 + ?movie_media_conversion_tables@@3UMediaConversionTableStorage@@A + 33d4h]
        or edx, ebx
        or edx, ecx
        and edx, 0ffff0000h
        or edx, eax
        mov dword ptr [ebp + 8], edx
        mov eax, dword ptr [esi + 18h]
        mov ebx, dword ptr [edi + 0ch]
        mov edx, dword ptr [edi + 10ch]
        mov eax, dword ptr [eax*4 + ?movie_media_conversion_tables@@3UMediaConversionTableStorage@@A + 1b0ch]
        mov ebx, dword ptr [ebx*4 + ?movie_media_conversion_tables@@3UMediaConversionTableStorage@@A + 230ch]
        mov edx, dword ptr [edx*4 + ?movie_media_conversion_tables@@3UMediaConversionTableStorage@@A + 2b0ch]
        add eax, edx
        add edx, ebx
        add ebx, eax
        mov eax, ebx
        mov ecx, ebx
        shr ebx, 17h
        and eax, 0ff800h
        shr eax, 0bh
        and ecx, 1ffh
        mov ebx, dword ptr [ebx*4 + ?movie_media_conversion_tables@@3UMediaConversionTableStorage@@A + 2f0ch]
        mov eax, dword ptr [eax*4 + ?movie_media_conversion_tables@@3UMediaConversionTableStorage@@A + 33d4h]
        mov ecx, dword ptr [ecx*4 + ?movie_media_conversion_tables@@3UMediaConversionTableStorage@@A + 37ech]
        or eax, ebx
        mov ebx, dword ptr [esi + 1ch]
        or eax, ecx
        and eax, 0ffffh
        mov ecx, dword ptr [ebx*4 + ?movie_media_conversion_tables@@3UMediaConversionTableStorage@@A + 1b0ch]
        add ecx, edx
        mov edx, ecx
        mov ebx, ecx
        and ecx, 0ff800h
        shr edx, 17h
        and ebx, 1ffh
        shr ecx, 0bh
        mov edx, dword ptr [edx*4 + ?movie_media_conversion_tables@@3UMediaConversionTableStorage@@A + 2f0ch]
        mov ebx, dword ptr [ebx*4 + ?movie_media_conversion_tables@@3UMediaConversionTableStorage@@A + 37ech]
        mov ecx, dword ptr [ecx*4 + ?movie_media_conversion_tables@@3UMediaConversionTableStorage@@A + 33d4h]
        or edx, ebx
        or edx, ecx
        and edx, 0ffff0000h
        or edx, eax
        mov dword ptr [ebp + 0ch], edx
        mov eax, dword ptr [esi + 20h]
        mov ebx, dword ptr [edi + 10h]
        mov edx, dword ptr [edi + 110h]
        mov eax, dword ptr [eax*4 + ?movie_media_conversion_tables@@3UMediaConversionTableStorage@@A + 1b0ch]
        mov ebx, dword ptr [ebx*4 + ?movie_media_conversion_tables@@3UMediaConversionTableStorage@@A + 230ch]
        mov edx, dword ptr [edx*4 + ?movie_media_conversion_tables@@3UMediaConversionTableStorage@@A + 2b0ch]
        add eax, edx
        add edx, ebx
        add ebx, eax
        mov eax, ebx
        mov ecx, ebx
        shr ebx, 17h
        and eax, 0ff800h
        shr eax, 0bh
        and ecx, 1ffh
        mov ebx, dword ptr [ebx*4 + ?movie_media_conversion_tables@@3UMediaConversionTableStorage@@A + 2f0ch]
        mov eax, dword ptr [eax*4 + ?movie_media_conversion_tables@@3UMediaConversionTableStorage@@A + 33d4h]
        mov ecx, dword ptr [ecx*4 + ?movie_media_conversion_tables@@3UMediaConversionTableStorage@@A + 37ech]
        or eax, ebx
        mov ebx, dword ptr [esi + 24h]
        or eax, ecx
        and eax, 0ffffh
        mov ecx, dword ptr [ebx*4 + ?movie_media_conversion_tables@@3UMediaConversionTableStorage@@A + 1b0ch]
        add ecx, edx
        mov edx, ecx
        mov ebx, ecx
        and ecx, 0ff800h
        shr edx, 17h
        and ebx, 1ffh
        shr ecx, 0bh
        mov edx, dword ptr [edx*4 + ?movie_media_conversion_tables@@3UMediaConversionTableStorage@@A + 2f0ch]
        mov ebx, dword ptr [ebx*4 + ?movie_media_conversion_tables@@3UMediaConversionTableStorage@@A + 37ech]
        mov ecx, dword ptr [ecx*4 + ?movie_media_conversion_tables@@3UMediaConversionTableStorage@@A + 33d4h]
        or edx, ebx
        or edx, ecx
        and edx, 0ffff0000h
        or edx, eax
        mov dword ptr [ebp + 10h], edx
        mov eax, dword ptr [esi + 28h]
        mov ebx, dword ptr [edi + 14h]
        mov edx, dword ptr [edi + 114h]
        mov eax, dword ptr [eax*4 + ?movie_media_conversion_tables@@3UMediaConversionTableStorage@@A + 1b0ch]
        mov ebx, dword ptr [ebx*4 + ?movie_media_conversion_tables@@3UMediaConversionTableStorage@@A + 230ch]
        mov edx, dword ptr [edx*4 + ?movie_media_conversion_tables@@3UMediaConversionTableStorage@@A + 2b0ch]
        add eax, edx
        add edx, ebx
        add ebx, eax
        mov eax, ebx
        mov ecx, ebx
        shr ebx, 17h
        and eax, 0ff800h
        shr eax, 0bh
        and ecx, 1ffh
        mov ebx, dword ptr [ebx*4 + ?movie_media_conversion_tables@@3UMediaConversionTableStorage@@A + 2f0ch]
        mov eax, dword ptr [eax*4 + ?movie_media_conversion_tables@@3UMediaConversionTableStorage@@A + 33d4h]
        mov ecx, dword ptr [ecx*4 + ?movie_media_conversion_tables@@3UMediaConversionTableStorage@@A + 37ech]
        or eax, ebx
        mov ebx, dword ptr [esi + 2ch]
        or eax, ecx
        and eax, 0ffffh
        mov ecx, dword ptr [ebx*4 + ?movie_media_conversion_tables@@3UMediaConversionTableStorage@@A + 1b0ch]
        add ecx, edx
        mov edx, ecx
        mov ebx, ecx
        and ecx, 0ff800h
        shr edx, 17h
        and ebx, 1ffh
        shr ecx, 0bh
        mov edx, dword ptr [edx*4 + ?movie_media_conversion_tables@@3UMediaConversionTableStorage@@A + 2f0ch]
        mov ebx, dword ptr [ebx*4 + ?movie_media_conversion_tables@@3UMediaConversionTableStorage@@A + 37ech]
        mov ecx, dword ptr [ecx*4 + ?movie_media_conversion_tables@@3UMediaConversionTableStorage@@A + 33d4h]
        or edx, ebx
        or edx, ecx
        and edx, 0ffff0000h
        or edx, eax
        mov dword ptr [ebp + 14h], edx
        mov eax, dword ptr [esi + 30h]
        mov ebx, dword ptr [edi + 18h]
        mov edx, dword ptr [edi + 118h]
        mov eax, dword ptr [eax*4 + ?movie_media_conversion_tables@@3UMediaConversionTableStorage@@A + 1b0ch]
        mov ebx, dword ptr [ebx*4 + ?movie_media_conversion_tables@@3UMediaConversionTableStorage@@A + 230ch]
        mov edx, dword ptr [edx*4 + ?movie_media_conversion_tables@@3UMediaConversionTableStorage@@A + 2b0ch]
        add eax, edx
        add edx, ebx
        add ebx, eax
        mov eax, ebx
        mov ecx, ebx
        shr ebx, 17h
        and eax, 0ff800h
        shr eax, 0bh
        and ecx, 1ffh
        mov ebx, dword ptr [ebx*4 + ?movie_media_conversion_tables@@3UMediaConversionTableStorage@@A + 2f0ch]
        mov eax, dword ptr [eax*4 + ?movie_media_conversion_tables@@3UMediaConversionTableStorage@@A + 33d4h]
        mov ecx, dword ptr [ecx*4 + ?movie_media_conversion_tables@@3UMediaConversionTableStorage@@A + 37ech]
        or eax, ebx
        mov ebx, dword ptr [esi + 34h]
        or eax, ecx
        and eax, 0ffffh
        mov ecx, dword ptr [ebx*4 + ?movie_media_conversion_tables@@3UMediaConversionTableStorage@@A + 1b0ch]
        add ecx, edx
        mov edx, ecx
        mov ebx, ecx
        and ecx, 0ff800h
        shr edx, 17h
        and ebx, 1ffh
        shr ecx, 0bh
        mov edx, dword ptr [edx*4 + ?movie_media_conversion_tables@@3UMediaConversionTableStorage@@A + 2f0ch]
        mov ebx, dword ptr [ebx*4 + ?movie_media_conversion_tables@@3UMediaConversionTableStorage@@A + 37ech]
        mov ecx, dword ptr [ecx*4 + ?movie_media_conversion_tables@@3UMediaConversionTableStorage@@A + 33d4h]
        or edx, ebx
        or edx, ecx
        and edx, 0ffff0000h
        or edx, eax
        mov dword ptr [ebp + 18h], edx
        mov eax, dword ptr [esi + 38h]
        mov ebx, dword ptr [edi + 1ch]
        mov edx, dword ptr [edi + 11ch]
        mov eax, dword ptr [eax*4 + ?movie_media_conversion_tables@@3UMediaConversionTableStorage@@A + 1b0ch]
        mov ebx, dword ptr [ebx*4 + ?movie_media_conversion_tables@@3UMediaConversionTableStorage@@A + 230ch]
        mov edx, dword ptr [edx*4 + ?movie_media_conversion_tables@@3UMediaConversionTableStorage@@A + 2b0ch]
        add eax, edx
        add edx, ebx
        add ebx, eax
        mov eax, ebx
        mov ecx, ebx
        shr ebx, 17h
        and eax, 0ff800h
        shr eax, 0bh
        and ecx, 1ffh
        mov ebx, dword ptr [ebx*4 + ?movie_media_conversion_tables@@3UMediaConversionTableStorage@@A + 2f0ch]
        mov eax, dword ptr [eax*4 + ?movie_media_conversion_tables@@3UMediaConversionTableStorage@@A + 33d4h]
        mov ecx, dword ptr [ecx*4 + ?movie_media_conversion_tables@@3UMediaConversionTableStorage@@A + 37ech]
        or eax, ebx
        mov ebx, dword ptr [esi + 3ch]
        or eax, ecx
        and eax, 0ffffh
        mov ecx, dword ptr [ebx*4 + ?movie_media_conversion_tables@@3UMediaConversionTableStorage@@A + 1b0ch]
        add ecx, edx
        mov edx, ecx
        mov ebx, ecx
        and ecx, 0ff800h
        shr edx, 17h
        and ebx, 1ffh
        shr ecx, 0bh
        mov edx, dword ptr [edx*4 + ?movie_media_conversion_tables@@3UMediaConversionTableStorage@@A + 2f0ch]
        mov ebx, dword ptr [ebx*4 + ?movie_media_conversion_tables@@3UMediaConversionTableStorage@@A + 37ech]
        mov ecx, dword ptr [ecx*4 + ?movie_media_conversion_tables@@3UMediaConversionTableStorage@@A + 33d4h]
        or edx, ebx
        or edx, ecx
        and edx, 0ffff0000h
        or edx, eax
        mov dword ptr [ebp + 1ch], edx
        ret
?media_write_row_16_table@@YAXPAH0PAI@Z ENDP

; ORIGINAL: 0x005D2536 sub_5d2536 0x005D2536-0x005D271D FILE BYTE_EXACT
; RECOVERY_BINDING: v1 {"evidence": ["Pinned 0x5D2536 reads ESI/EDI coefficient and selector words and stores through EBP at byte offsets 0,4,...,0x1C.", "Current sole caller 0x5D1278 owns DWORD[512]; its coefficient rows are word offsets row*16 and selector pairs are 256+(row/2)*8. Output is BYTE base plus row*byte pitch, without an int-array/alignment contract.", "The normalized source retains the target VC6 thirty-two-bit word-to-int conversion before the existing wrapping address calculation, with no mask, clamp or added initialization."], "reason": "Use the actual caller-owned raw-word scratch and byte-pitched output for the normalized packed-row interface. Preserve the four volatile input reads, their signed index interpretation, unchecked lookup arithmetic and eight packed stores; this does not establish the original hidden-register ABI or nominal parameter types."}
; symbol    ?media_write_row_8@@YAXPAK0PAE@Z
; TRIED: earlier homed into general.cpp (original TU unproved) 2026-09-03 and reverted for one reason:
; its fixed-address bindings have no naming evidence. image_data.py reads
; 1 of them and every one is zero at load - runtime-filled lookup tables
; with no .data content, no string, no arithmetic identity beyond 'a table
; indexed here' - and none is modelled anywhere in src. The homing-first rule
; does not ask for them to be invented: an unclaimed body with evidence-free
; bindings waits for the class pass that measures it in context.
; TRIED: no C++ calling convention passes edi/esi/ebp as params with no prologue; __asm is banned, so the register-implicit entry (no push/pop, bare ret) cannot be reproduced byte-exact. Reshaped as three pointer params for a faithful (non-exact) transcription.
; size      487 bytes
; prototype
; callers   1   call targets   0
; kind      game
; flags     hidden;sp_ready;purged_ok
; calls     (none)
; ESI supplies 16 coefficient indices; EDI supplies 8 lower and 8 upper
; selector indices at offsets 0 and 64; EBP receives eight packed DWORDs.
; Hand-written asm (EA uV decoder module): no prologue, esi/edi/ebx/ebp register inputs.
?media_write_row_8@@YAXPAK0PAE@Z PROC PUBLIC
        mov eax, dword ptr [edi + 100h]
        mov ebx, dword ptr [edi]
        mov edx, dword ptr [esi]
        mov ecx, dword ptr [esi + 4]
        mov eax, dword ptr [eax*8 + ?movie_media_conversion_tables@@3UMediaConversionTableStorage@@A + 0f0ch]
        shl eax, 8
        mov ebx, dword ptr [ebx*8 + ?movie_media_conversion_tables@@3UMediaConversionTableStorage@@A + 0f0ch]
        mov ecx, dword ptr [ecx*8 + ?movie_media_conversion_tables@@3UMediaConversionTableStorage@@A + 0f0ch]
        shl ebx, 8
        mov edx, dword ptr [edx*8 + ?movie_media_conversion_tables@@3UMediaConversionTableStorage@@A + 0f0ch]
        or eax, ecx
        or ebx, edx
        shl eax, 10h
        or eax, ebx
        mov dword ptr [ebp], eax
        mov eax, dword ptr [edi + 104h]
        mov ebx, dword ptr [edi + 4]
        mov edx, dword ptr [esi + 8]
        mov ecx, dword ptr [esi + 0ch]
        mov eax, dword ptr [eax*8 + ?movie_media_conversion_tables@@3UMediaConversionTableStorage@@A + 0f0ch]
        shl eax, 8
        mov ebx, dword ptr [ebx*8 + ?movie_media_conversion_tables@@3UMediaConversionTableStorage@@A + 0f0ch]
        mov ecx, dword ptr [ecx*8 + ?movie_media_conversion_tables@@3UMediaConversionTableStorage@@A + 0f0ch]
        shl ebx, 8
        mov edx, dword ptr [edx*8 + ?movie_media_conversion_tables@@3UMediaConversionTableStorage@@A + 0f0ch]
        or eax, ecx
        or ebx, edx
        shl eax, 10h
        or eax, ebx
        mov dword ptr [ebp + 4], eax
        mov eax, dword ptr [edi + 108h]
        mov ebx, dword ptr [edi + 8]
        mov edx, dword ptr [esi + 10h]
        mov ecx, dword ptr [esi + 14h]
        mov eax, dword ptr [eax*8 + ?movie_media_conversion_tables@@3UMediaConversionTableStorage@@A + 0f0ch]
        shl eax, 8
        mov ebx, dword ptr [ebx*8 + ?movie_media_conversion_tables@@3UMediaConversionTableStorage@@A + 0f0ch]
        mov ecx, dword ptr [ecx*8 + ?movie_media_conversion_tables@@3UMediaConversionTableStorage@@A + 0f0ch]
        shl ebx, 8
        mov edx, dword ptr [edx*8 + ?movie_media_conversion_tables@@3UMediaConversionTableStorage@@A + 0f0ch]
        or eax, ecx
        or ebx, edx
        shl eax, 10h
        or eax, ebx
        mov dword ptr [ebp + 8], eax
        mov eax, dword ptr [edi + 10ch]
        mov ebx, dword ptr [edi + 0ch]
        mov edx, dword ptr [esi + 18h]
        mov ecx, dword ptr [esi + 1ch]
        mov eax, dword ptr [eax*8 + ?movie_media_conversion_tables@@3UMediaConversionTableStorage@@A + 0f0ch]
        shl eax, 8
        mov ebx, dword ptr [ebx*8 + ?movie_media_conversion_tables@@3UMediaConversionTableStorage@@A + 0f0ch]
        mov ecx, dword ptr [ecx*8 + ?movie_media_conversion_tables@@3UMediaConversionTableStorage@@A + 0f0ch]
        shl ebx, 8
        mov edx, dword ptr [edx*8 + ?movie_media_conversion_tables@@3UMediaConversionTableStorage@@A + 0f0ch]
        or eax, ecx
        or ebx, edx
        shl eax, 10h
        or eax, ebx
        mov dword ptr [ebp + 0ch], eax
        mov eax, dword ptr [edi + 110h]
        mov ebx, dword ptr [edi + 10h]
        mov edx, dword ptr [esi + 20h]
        mov ecx, dword ptr [esi + 24h]
        mov eax, dword ptr [eax*8 + ?movie_media_conversion_tables@@3UMediaConversionTableStorage@@A + 0f0ch]
        shl eax, 8
        mov ebx, dword ptr [ebx*8 + ?movie_media_conversion_tables@@3UMediaConversionTableStorage@@A + 0f0ch]
        mov ecx, dword ptr [ecx*8 + ?movie_media_conversion_tables@@3UMediaConversionTableStorage@@A + 0f0ch]
        shl ebx, 8
        mov edx, dword ptr [edx*8 + ?movie_media_conversion_tables@@3UMediaConversionTableStorage@@A + 0f0ch]
        or eax, ecx
        or ebx, edx
        shl eax, 10h
        or eax, ebx
        mov dword ptr [ebp + 10h], eax
        mov eax, dword ptr [edi + 114h]
        mov ebx, dword ptr [edi + 14h]
        mov edx, dword ptr [esi + 28h]
        mov ecx, dword ptr [esi + 2ch]
        mov eax, dword ptr [eax*8 + ?movie_media_conversion_tables@@3UMediaConversionTableStorage@@A + 0f0ch]
        shl eax, 8
        mov ebx, dword ptr [ebx*8 + ?movie_media_conversion_tables@@3UMediaConversionTableStorage@@A + 0f0ch]
        mov ecx, dword ptr [ecx*8 + ?movie_media_conversion_tables@@3UMediaConversionTableStorage@@A + 0f0ch]
        shl ebx, 8
        mov edx, dword ptr [edx*8 + ?movie_media_conversion_tables@@3UMediaConversionTableStorage@@A + 0f0ch]
        or eax, ecx
        or ebx, edx
        shl eax, 10h
        or eax, ebx
        mov dword ptr [ebp + 14h], eax
        mov eax, dword ptr [edi + 118h]
        mov ebx, dword ptr [edi + 18h]
        mov edx, dword ptr [esi + 30h]
        mov ecx, dword ptr [esi + 34h]
        mov eax, dword ptr [eax*8 + ?movie_media_conversion_tables@@3UMediaConversionTableStorage@@A + 0f0ch]
        shl eax, 8
        mov ebx, dword ptr [ebx*8 + ?movie_media_conversion_tables@@3UMediaConversionTableStorage@@A + 0f0ch]
        mov ecx, dword ptr [ecx*8 + ?movie_media_conversion_tables@@3UMediaConversionTableStorage@@A + 0f0ch]
        shl ebx, 8
        mov edx, dword ptr [edx*8 + ?movie_media_conversion_tables@@3UMediaConversionTableStorage@@A + 0f0ch]
        or eax, ecx
        or ebx, edx
        shl eax, 10h
        or eax, ebx
        mov dword ptr [ebp + 18h], eax
        mov eax, dword ptr [edi + 11ch]
        mov ebx, dword ptr [edi + 1ch]
        mov edx, dword ptr [esi + 38h]
        mov ecx, dword ptr [esi + 3ch]
        mov eax, dword ptr [eax*8 + ?movie_media_conversion_tables@@3UMediaConversionTableStorage@@A + 0f0ch]
        shl eax, 8
        mov ebx, dword ptr [ebx*8 + ?movie_media_conversion_tables@@3UMediaConversionTableStorage@@A + 0f0ch]
        mov ecx, dword ptr [ecx*8 + ?movie_media_conversion_tables@@3UMediaConversionTableStorage@@A + 0f0ch]
        shl ebx, 8
        mov edx, dword ptr [edx*8 + ?movie_media_conversion_tables@@3UMediaConversionTableStorage@@A + 0f0ch]
        or eax, ecx
        or ebx, edx
        shl eax, 10h
        or eax, ebx
        mov dword ptr [ebp + 1ch], eax
        ret
?media_write_row_8@@YAXPAK0PAE@Z ENDP

; ORIGINAL: 0x005D271D sub_5d271d 0x005D271D-0x005D2761 FILE BYTE_EXACT
; symbol    _media_double_pixels
; size      68 bytes
; prototype
; callers   1   call targets   0
; kind      game
; flags     hidden;sp_ready;purged_ok
; calls     (none)
; Each source dword is 4 bytes b0..b3 (little-endian); each byte is
; written out twice adjacently to the destination (2x horizontal pixel
; doubling: b0,b0,b1,b1,b2,b2,b3,b3), 4 source bytes producing 8
; destination bytes per iteration.
;
; The original assembles each destination dword in a register via
; 8/16-bit sub-register moves (mov bl,ah / mov bh,ah / shl ebx,0x10 /
; mov bl,al / mov bh,al) before a single 32-bit store. Every arithmetic
; rendering tried here (shift-or splat, multiply-by-0x101 splat) makes
; VC6 emit `and`/`imul`/extra `shl`+`or` chains instead of reproducing
; that register shuffle, so this settles for the byte-store form below,
; which is shorter and closer in instruction count than the arithmetic
; attempts (26 mnemonics / 0.73 similarity, vs 34-43 / 0.58-0.6 for the
; splat versions) even though it stores 8 bytes individually rather
; than 2 dwords.
; Hand-written asm (EA uV decoder module): saves ecx/edx, private register use.
_media_double_pixels PROC PUBLIC
        push ebx
        push ecx
        push edx
        push esi
        push edi
        push ebp
        mov esi, dword ptr [esp + 1ch]
        mov edi, dword ptr [esp + 20h]
        mov ecx, dword ptr [esp + 24h]
m5d271d_5d272f:
        mov eax, dword ptr [esi]
        add esi, 4
        mov bl, ah
        mov bh, ah
        shl ebx, 10h
        mov bl, al
        mov bh, al
        mov dword ptr [edi], ebx
        shr eax, 10h
        mov bl, ah
        mov bh, ah
        shl ebx, 10h
        mov bl, al
        mov bh, al
        mov dword ptr [edi + 4], ebx
        add edi, 8
        sub ecx, 4
        jne m5d271d_5d272f
        pop ebp
        pop edi
        pop esi
        pop edx
        pop ecx
        pop ebx
        ret
_media_double_pixels ENDP

; ORIGINAL: 0x005D2761 sub_5d2761 0x005D2761-0x005D2834 FILE BYTE_EXACT
; symbol    ?media_convert_pixels@@YAXPAI0H@Z
; LEVER: the four tbl_ globals are four of EIGHT 0x400-byte tables laid
;         end to end at 0x009C672C + k*0x400 for k = 0..7, all ZERO in the
;         file and filled at run time (image_data.py reads 0 at every one).
;         0x5CC4E0..0x5CC590 is their builder: a 0x100-iteration loop with
;         variable-count shifts (sar/shl by cl) writing through
;         `mov [edi+0x9c7f2c]` - a canonical VLC/Huffman code table
;         builder, not a cipher S-box. media_convert_pixels consumes four of them by
;         byte-lane, which is a decode-table lookup, so the whole
;         0x005CE85C..0x005D4502 span is a block-DCT movie decoder and not
;         part of the DirectDraw half of this TU.
; TRIED: original prologue saves 6 registers (ebx,ecx,edx,esi,edi,ebp); plain __cdecl(uint*,uint*,int) body only pressures 1-2, so the reservation never reproduces. Explicit per-register temps for each S-box term didn't move it either.
; size      211 bytes
; prototype
; callers   1   call targets   0
; kind      game
; flags     hidden;sp_ready;purged_ok
; calls     (none)
; The observed row-pack callers use a void callback and ignore any result;
; the original source-level prototype remains unproven.
; Hand-written asm (EA uV decoder module): saves ecx/edx, private register use.
?media_convert_pixels@@YAXPAI0H@Z PROC PUBLIC
        push ebx
        push ecx
        push edx
        push esi
        push edi
        push ebp
        mov esi, dword ptr [esp + 1ch]
        mov edx, dword ptr [esp + 20h]
m5d2761_5d276f:
        mov eax, dword ptr [esi]
        xor ebx, ebx
        mov bl, al
        mov edi, eax
        shr edi, 18h
        and eax, 0ff00h
        shr eax, 8
        mov ebp, dword ptr [ebx*4 + ?movie_media_conversion_tables@@3UMediaConversionTableStorage@@A + 270ch]
        mov edi, dword ptr [edi*4 + ?movie_media_conversion_tables@@3UMediaConversionTableStorage@@A + 170ch]
        add esi, 4
        mov eax, dword ptr [eax*4 + ?movie_media_conversion_tables@@3UMediaConversionTableStorage@@A + 1f0ch]
        add edi, ebp
        add ebp, eax
        add eax, edi
        mov ecx, eax
        mov edi, eax
        shr eax, 17h
        and ecx, 0ff800h
        shr ecx, 0bh
        and edi, 1ffh
        mov eax, dword ptr [eax*4 + ?movie_media_conversion_tables@@3UMediaConversionTableStorage@@A + 2f0ch]
        mov bl, byte ptr [esi - 2]
        mov ecx, dword ptr [ecx*4 + ?movie_media_conversion_tables@@3UMediaConversionTableStorage@@A + 33d4h]
        mov edi, dword ptr [edi*4 + ?movie_media_conversion_tables@@3UMediaConversionTableStorage@@A + 37ech]
        add eax, ecx
        mov ebx, dword ptr [ebx*4 + ?movie_media_conversion_tables@@3UMediaConversionTableStorage@@A + 170ch]
        add eax, edi
        add ebx, ebp
        mov ebp, eax
        mov eax, ebx
        mov edi, ebx
        and ebx, 0ff800h
        shr eax, 17h
        and edi, 1ffh
        shr ebx, 0bh
        mov ecx, dword ptr [esp + 24h]
        mov eax, dword ptr [eax*4 + ?movie_media_conversion_tables@@3UMediaConversionTableStorage@@A + 2f0ch]
        mov edi, dword ptr [edi*4 + ?movie_media_conversion_tables@@3UMediaConversionTableStorage@@A + 37ech]
        mov ebx, dword ptr [ebx*4 + ?movie_media_conversion_tables@@3UMediaConversionTableStorage@@A + 33d4h]
        add eax, edi
        add eax, ebx
        and ebp, 0ffffh
        and eax, 0ffff0000h
        or eax, ebp
        dec ecx
        mov dword ptr [edx], eax
        lea edx, [edx + 4]
        mov dword ptr [esp + 24h], ecx
        jne m5d2761_5d276f
        pop ebp
        pop edi
        pop esi
        pop edx
        pop ecx
        pop ebx
        ret
?media_convert_pixels@@YAXPAI0H@Z ENDP

; ORIGINAL: 0x005D2834 sub_5d2834 0x005D2834-0x005D2901 FILE BYTE_EXACT
; symbol    ?media_convert_pixels_doubled@@YAHPAIPAHH@Z
; TRIED: literal Ghidra-order locals (uVar1/uVar2) and inline expr order both produce a tight 191-byte body without the 6-register push prologue the original has; register pressure not reproduced.
; size      205 bytes
; prototype
; callers   0   call targets   0
; kind      game
; flags     hidden;sp_ready;purged_ok
; calls     (none)
; Hand-written asm (EA uV decoder module): saves ecx/edx, private register use.
?media_convert_pixels_doubled@@YAHPAIPAHH@Z PROC PUBLIC
        push ebx
        push ecx
        push edx
        push esi
        push edi
        push ebp
        mov eax, dword ptr [esp + 1ch]
        mov edx, dword ptr [esp + 20h]
        mov ebx, dword ptr [esp + 24h]
        mov esi, eax
m5d2834_5d2848:
        mov eax, dword ptr [esi]
        xor ebx, ebx
        mov bl, al
        mov edi, eax
        shr edi, 18h
        and eax, 0ff00h
        shr eax, 8
        mov ebp, dword ptr [ebx*4 + ?movie_media_conversion_tables@@3UMediaConversionTableStorage@@A + 270ch]
        mov edi, dword ptr [edi*4 + ?movie_media_conversion_tables@@3UMediaConversionTableStorage@@A + 170ch]
        add esi, 4
        mov eax, dword ptr [eax*4 + ?movie_media_conversion_tables@@3UMediaConversionTableStorage@@A + 1f0ch]
        add edi, ebp
        add ebp, eax
        add eax, edi
        mov ecx, eax
        mov edi, eax
        shr eax, 17h
        and ecx, 0ff800h
        shr ecx, 0bh
        and edi, 1ffh
        mov eax, dword ptr [eax*4 + ?movie_media_conversion_tables@@3UMediaConversionTableStorage@@A + 2f0ch]
        mov bl, byte ptr [esi - 2]
        mov ecx, dword ptr [ecx*4 + ?movie_media_conversion_tables@@3UMediaConversionTableStorage@@A + 33d4h]
        mov edi, dword ptr [edi*4 + ?movie_media_conversion_tables@@3UMediaConversionTableStorage@@A + 37ech]
        add eax, ecx
        mov ebx, dword ptr [ebx*4 + ?movie_media_conversion_tables@@3UMediaConversionTableStorage@@A + 170ch]
        add eax, edi
        add ebx, ebp
        mov dword ptr [edx], eax
        mov eax, ebx
        mov edi, ebx
        and ebx, 0ff800h
        shr eax, 17h
        and edi, 1ffh
        shr ebx, 0bh
        mov ecx, dword ptr [esp + 24h]
        mov eax, dword ptr [eax*4 + ?movie_media_conversion_tables@@3UMediaConversionTableStorage@@A + 2f0ch]
        mov edi, dword ptr [edi*4 + ?movie_media_conversion_tables@@3UMediaConversionTableStorage@@A + 37ech]
        mov ebx, dword ptr [ebx*4 + ?movie_media_conversion_tables@@3UMediaConversionTableStorage@@A + 33d4h]
        add eax, edi
        add eax, ebx
        dec ecx
        mov dword ptr [edx + 4], eax
        lea edx, [edx + 8]
        mov dword ptr [esp + 24h], ecx
        jne m5d2834_5d2848
        pop ebp
        pop edi
        pop esi
        pop edx
        pop ecx
        pop ebx
        ret
?media_convert_pixels_doubled@@YAHPAIPAHH@Z ENDP

; ORIGINAL: 0x005D2901 sub_5d2901 0x005D2901-0x005D29E1 FILE BYTE_EXACT
; symbol    ?media_convert_pixels_averaged@@YAHPAH00H@Z
; TRIED: extern int name[] for the six indexed lookup tables (same tables as the sibling media_convert_pixels_doubled at 0x005D2834), not the given `static int *const` - these are used as `table[idx]`, an indexed base. Signature widened to the IDA-guessed 4 params (int*,int*,int*,int) since the given head has none.
; TRIED: could not reproduce the 6-register push prologue (push ebx,ecx,edx,esi,edi,ebp - ecx/edx pushed as scratch stack slots, not preservation); same wall the sibling function at 0x005D2834 hit. Hoisting the shared table_7f2c+table_772c subexpression into named locals `a`/`b` (to force it live across both blend computations, matching the original's edx reuse) made similarity slightly worse (0.61 -> 0.60), not better.
; size      224 bytes
; prototype
; callers   0   call targets   0
; kind      game
; flags     hidden;sp_ready;purged_ok
; calls     (none)
; Hand-written asm (EA uV decoder module): saves ecx/edx, private register use.
?media_convert_pixels_averaged@@YAHPAH00H@Z PROC PUBLIC
        push ebx
        push ecx
        push edx
        push esi
        push edi
        push ebp
        mov esi, dword ptr [esp + 1ch]
        mov edi, dword ptr [esp + 20h]
        mov ebx, dword ptr [esp + 24h]
m5d2901_5d2913:
        mov eax, dword ptr [esi]
        mov edx, dword ptr [edi]
        add eax, edx
        add esi, 4
        shr eax, 1
        add edi, 4
        and eax, 7f7f7f7fh
        xor edx, edx
        mov ecx, eax
        mov ebp, eax
        shr ecx, 8
        mov dl, al
        shr ebp, 10h
        and ecx, 0ffh
        shr eax, 18h
        mov edx, dword ptr [edx*4 + ?movie_media_conversion_tables@@3UMediaConversionTableStorage@@A + 270ch]
        and ebp, 0ffh
        mov ecx, dword ptr [ecx*4 + ?movie_media_conversion_tables@@3UMediaConversionTableStorage@@A + 1f0ch]
        add edx, ecx
        mov eax, dword ptr [eax*4 + ?movie_media_conversion_tables@@3UMediaConversionTableStorage@@A + 170ch]
        add eax, edx
        mov ebp, dword ptr [ebp*4 + ?movie_media_conversion_tables@@3UMediaConversionTableStorage@@A + 170ch]
        add ebp, edx
        mov edx, eax
        shr edx, 17h
        mov ecx, eax
        shr ecx, 0bh
        and eax, 1ffh
        mov edx, dword ptr [edx*4 + ?movie_media_conversion_tables@@3UMediaConversionTableStorage@@A + 2f0ch]
        and ecx, 1ffh
        mov eax, dword ptr [eax*4 + ?movie_media_conversion_tables@@3UMediaConversionTableStorage@@A + 37ech]
        add ebx, 8
        mov ecx, dword ptr [ecx*4 + ?movie_media_conversion_tables@@3UMediaConversionTableStorage@@A + 33d4h]
        add eax, edx
        add eax, ecx
        mov edx, ebp
        shr edx, 17h
        mov dword ptr [ebx - 8], eax
        mov eax, ebp
        and ebp, 1ffh
        shr eax, 0bh
        mov edx, dword ptr [edx*4 + ?movie_media_conversion_tables@@3UMediaConversionTableStorage@@A + 2f0ch]
        and eax, 1ffh
        mov ebp, dword ptr [ebp*4 + ?movie_media_conversion_tables@@3UMediaConversionTableStorage@@A + 37ech]
        add edx, ebp
        mov ecx, dword ptr [esp + 28h]
        mov eax, dword ptr [eax*4 + ?movie_media_conversion_tables@@3UMediaConversionTableStorage@@A + 33d4h]
        add eax, edx
        dec ecx
        nop
        mov dword ptr [esp + 28h], ecx
        mov dword ptr [ebx - 4], eax
        jne m5d2901_5d2913
        pop ebp
        pop edi
        pop esi
        pop edx
        pop ecx
        pop ebx
        ret
?media_convert_pixels_averaged@@YAHPAH00H@Z ENDP

; ORIGINAL: 0x005D29E1 sub_5d29e1 0x005D29E1-0x005D2B20 FILE BYTE_EXACT
; RECOVERY_BINDING: v1 {"evidence": ["Pinned005D29E1..005D2B20 full decode ends RET; eight destination offsets are [0, 36, 72, 108, 144, 180, 216, 252]; SAR17 count is 0. The row variant has an AC-zero broadcast path; dense siblings differ by eight final SAR17 reductions.", "Current ordinary extern-C declaration sub_5d29e1 has the unique independently owned COFF COMDAT _sub_5d29e1 in the qualified production object; only its current emitted-name fact is corrected.", "The stripped original provides no nominal name/type proof. Original ESI/EDI entry contracts and the current normalized cdecl mismatch remain recovery obligations; historical asm-only assertions are unproved hypotheses, not exclusions. No byte, ABI, lifetime or complete-behavior claim is granted."], "reason": "Retain the original butterfly identity and spans while selecting its actual current emitted symbol for strict observation."}
; symbol    _media_idct_first_pass
; TRIED: this is not addressable with a normal calling convention - the body reads unaff_ESI/unaff_EDI with no stack access and no register setup of its own (first instruction is `push edi`, `mov ebx,[esi+0x14]` immediately after), so the 3 callers must be pre-loading esi/edi before `call`ing in. That is an interprocedural register-allocation artifact of compiling the 3 call sites and this body together as one translation unit; it cannot be reproduced by compiling this function alone under any ordinary C++ signature, since VC6 only picks a non-standard register ABI for an internal-linkage callee when it can see all of its callers. Declared it as a plain two-pointer __cdecl function instead (src, dst) for a faithful, compiling body. Also not reproduced: the fadd-then- reinterpret-low-dword pattern for double->int (`fstp qword ptr`, then `mov` of the low 4 bytes) is the classic magic- number float truncation trick that avoids calling `_ftol`; mimicked with a raw double-then-reinterpret-cast here. Best reached: MISMATCH, edit_count 7, 455 bytes vs 319 - the whole prologue/epilogue and call sequencing differ because of the calling-convention gap above.
; size      319 bytes
; prototype
; callers   3   call targets   0
; kind      game
; flags     hidden;sp_ready;purged_ok
; calls     (none)
; Hand-written asm (EA uV decoder module): no prologue, esi/edi/ebx/ebp register inputs.
_media_idct_first_pass PROC PUBLIC
        push edi
        mov ebx, dword ptr [esi + 14h]
        mov eax, dword ptr [esi + 0ch]
        mov ecx, dword ptr [esi + 4]
        mov edx, dword ptr [esi + 1ch]
        mov edi, dword ptr [esi + 8]
        mov ebp, dword ptr [esi + 18h]
        or edi, ebx
        or ebp, eax
        or edi, ecx
        or ebp, edx
        or ebp, edi
        mov edi, dword ptr [esi + 10h]
        or ebp, edi
        je m5d29e1_5d2af9
        sub esp, 20h
        lea edi, [ebx + eax]
        sub ebx, eax
        lea eax, [ecx + edx]
        sub ecx, edx
        mov dword ptr [esp + 8], ebx
        mov dword ptr [esp + 0ch], ecx
        lea ebp, [eax + edi]
        sub eax, edi
        fild dword ptr [esp + 8]
        fild dword ptr [esp + 0ch]
        fld st(0)
        fmul dword ptr [?movie_media_coefficient_tables@@3UMediaCoefficientTableStorage@@A + 8h]
        fxch st(2)
        fadd st(1), st(0)
        fmul dword ptr [?movie_media_coefficient_tables@@3UMediaCoefficientTableStorage@@A + 4h]
        fxch st(1)
        fmul dword ptr [?movie_media_coefficient_tables@@3UMediaCoefficientTableStorage@@A + 0ch]
        imul dword ptr [?movie_media_coefficient_tables@@3UMediaCoefficientTableStorage@@A]
        fadd st(1), st(0)
        fsubp st(2), st
        fadd dword ptr [?movie_media_coefficient_tables@@3UMediaCoefficientTableStorage@@A + 10h]
        fxch st(1)
        fadd dword ptr [?movie_media_coefficient_tables@@3UMediaCoefficientTableStorage@@A + 10h]
        mov eax, dword ptr [esi + 8]
        mov ebx, dword ptr [esi + 18h]
        shl edx, 1
        fstp qword ptr [esp + 10h]
        fstp qword ptr [esp + 8]
        mov ecx, dword ptr [esp + 8]
        mov edi, dword ptr [esp + 10h]
        add ecx, edx
        add edx, edi
        add edi, ebp
        mov dword ptr [esp + 0ch], ecx
        mov dword ptr [esp + 10h], edx
        mov dword ptr [esp + 14h], edi
        mov ecx, dword ptr [esi]
        mov edx, dword ptr [esi + 10h]
        lea esi, [eax + ebx]
        sub eax, ebx
        lea ebx, [ecx + edx]
        sub ecx, edx
        imul dword ptr [?movie_media_coefficient_tables@@3UMediaCoefficientTableStorage@@A]
        shl edx, 1
        mov edi, dword ptr [esp + 20h]
        add esi, edx
        mov ebp, dword ptr [esp + 0ch]
        lea eax, [ecx + edx]
        sub ecx, edx
        lea edx, [ebx + esi]
        sub ebx, esi
        lea esi, [ebp + ecx]
        sub ecx, ebp
        mov ebp, dword ptr [esp + 8]
        mov dword ptr [edi + 48h], esi
        mov esi, dword ptr [esp + 10h]
        mov dword ptr [edi + 0b4h], ecx
        lea ecx, [ebp + ebx]
        sub ebx, ebp
        mov ebp, dword ptr [esp + 14h]
        add esp, 24h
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
m5d29e1_5d2af9:
        pop edi
        mov eax, dword ptr [esi]
        mov dword ptr [edi], eax
        mov dword ptr [edi + 24h], eax
        mov dword ptr [edi + 48h], eax
        mov dword ptr [edi + 6ch], eax
        mov dword ptr [edi + 90h], eax
        mov dword ptr [edi + 0b4h], eax
        mov dword ptr [edi + 0d8h], eax
        mov dword ptr [edi + 0fch], eax
        ret
_media_idct_first_pass ENDP

; ORIGINAL: 0x005D2B20 sub_5d2b20 0x005D2B20-0x005D2C0A FILE BYTE_EXACT
; RECOVERY_BINDING: v1 {"evidence": ["Pinned005D2B20..005D2C0A full decode ends RET; eight destination offsets are [0, 4, 8, 12, 16, 20, 24, 28]; SAR17 count is 0. The row variant has an AC-zero broadcast path; dense siblings differ by eight final SAR17 reductions.", "Current ordinary extern-C declaration sub_5d2b20 has the unique independently owned COFF COMDAT _sub_5d2b20 in the qualified production object; only its current emitted-name fact is corrected.", "The stripped original provides no nominal name/type proof. Original ESI/EDI entry contracts and the current normalized cdecl mismatch remain recovery obligations; historical asm-only assertions are unproved hypotheses, not exclusions. No byte, ABI, lifetime or complete-behavior claim is granted."], "reason": "Retain the original butterfly identity and spans while selecting its actual current emitted symbol for strict observation."}
; symbol    _media_idct_second_pass
; TRIED: BYTE_EXACT is likely structurally unreachable here without `__asm` (banned). The disassembly reads `esi` as an 8-int input array from instruction #1 (`mov ebx,[esi+0x14]`) and NEVER writes esi before that first read anywhere in the function - Ghidra names it `unaff_ESI` for exactly this reason. That means the real calling convention hands this function its input array already sitting in esi, which none of __cdecl/__stdcall/__fastcall/__thiscall can express - every standard convention either uses the stack or ecx/edx for the first argument, never esi with zero setup. This is plausible as a compiler-chosen convention specific to this internal, 2-caller helper (proven safe only in the context of its real callers, which this recovery unit does not see), but nothing in valid VC6 C++ can request it. Landed body takes the input array as a normal second parameter instead (MISMATCH from the very first instruction, since the prologue differs immediately) so the arithmetic shape is on record: an 8-point butterfly (pairwise sum/difference of src[0],src[2],src[4], src[6] and separately src[1],src[3],src[5],src[7]) combining one `__int64` fixed-point multiply-by-IdctSin45Q31 (the `imul dword ptr [addr]` high-dword-times-2 pattern) with float arithmetic against IdctInv2CosPi8/IdctInv2Cos3Pi8/IdctCos3Pi8, each float result added to IdctAanScale and reduced to an int via `fstp qword` followed by reading only the low dword - this looks like the classic "magic-constant" double-to-int rounding idiom (add a bias, read the mantissa's low bits) but a plain `(int)(double)expr` cast was NOT enough to reproduce it; the exact bias/rounding trick was not reverse-engineered.
; size      234 bytes
; prototype
; callers   2   call targets   0
; kind
; flags
; calls     (none)
; Hand-written asm (EA uV decoder module): no prologue, esi/edi/ebx/ebp register inputs.
_media_idct_second_pass PROC PUBLIC
        mov ebx, dword ptr [esi + 14h]
        mov eax, dword ptr [esi + 0ch]
        mov ecx, dword ptr [esi + 4]
        mov edx, dword ptr [esi + 1ch]
        lea edi, [ebx + eax]
        sub ebx, eax
        lea eax, [ecx + edx]
        sub ecx, edx
        mov dword ptr [esp + 8], ebx
        mov dword ptr [esp + 0ch], ecx
        lea ebp, [eax + edi]
        sub eax, edi
        fild dword ptr [esp + 8]
        fild dword ptr [esp + 0ch]
        fld st(0)
        fmul dword ptr [?movie_media_coefficient_tables@@3UMediaCoefficientTableStorage@@A + 8h]
        fxch st(2)
        fadd st(1), st(0)
        fmul dword ptr [?movie_media_coefficient_tables@@3UMediaCoefficientTableStorage@@A + 4h]
        fxch st(1)
        fmul dword ptr [?movie_media_coefficient_tables@@3UMediaCoefficientTableStorage@@A + 0ch]
        imul dword ptr [?movie_media_coefficient_tables@@3UMediaCoefficientTableStorage@@A]
        fadd st(1), st(0)
        fsubp st(2), st
        fadd dword ptr [?movie_media_coefficient_tables@@3UMediaCoefficientTableStorage@@A + 10h]
        fxch st(1)
        fadd dword ptr [?movie_media_coefficient_tables@@3UMediaCoefficientTableStorage@@A + 10h]
        mov eax, dword ptr [esi + 8]
        mov ebx, dword ptr [esi + 18h]
        shl edx, 1
        fstp qword ptr [esp + 10h]
        fstp qword ptr [esp + 8]
        mov ecx, dword ptr [esp + 8]
        mov edi, dword ptr [esp + 10h]
        add ecx, edx
        add edx, edi
        add edi, ebp
        mov dword ptr [esp + 0ch], ecx
        mov dword ptr [esp + 10h], edx
        mov dword ptr [esp + 14h], edi
        mov ecx, dword ptr [esi]
        mov edx, dword ptr [esi + 10h]
        lea esi, [eax + ebx]
        sub eax, ebx
        lea ebx, [ecx + edx]
        sub ecx, edx
        imul dword ptr [?movie_media_coefficient_tables@@3UMediaCoefficientTableStorage@@A]
        shl edx, 1
        mov edi, dword ptr [esp + 4]
        add esi, edx
        mov ebp, dword ptr [esp + 0ch]
        lea eax, [ecx + edx]
        sub ecx, edx
        lea edx, [ebx + esi]
        sub ebx, esi
        lea esi, [ebp + ecx]
        sub ecx, ebp
        mov ebp, dword ptr [esp + 8]
        mov dword ptr [edi + 8], esi
        mov esi, dword ptr [esp + 10h]
        mov dword ptr [edi + 14h], ecx
        lea ecx, [ebp + ebx]
        sub ebx, ebp
        mov ebp, dword ptr [esp + 14h]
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
_media_idct_second_pass ENDP

; ORIGINAL: 0x005D2C0A sub_5d2c0a 0x005D2C0A-0x005D2D13 FILE BYTE_EXACT
; RECOVERY_BINDING: v1 {"evidence": ["Pinned005D2C0A..005D2D13 full decode ends RET; eight destination offsets are [0, 4, 8, 12, 16, 20, 24, 28]; SAR17 count is 8. The row variant has an AC-zero broadcast path; dense siblings differ by eight final SAR17 reductions.", "Current ordinary extern-C declaration sub_5d2c0a has the unique independently owned COFF COMDAT _sub_5d2c0a in the qualified production object; only its current emitted-name fact is corrected.", "The stripped original provides no nominal name/type proof. Original ESI/EDI entry contracts and the current normalized cdecl mismatch remain recovery obligations; historical asm-only assertions are unproved hypotheses, not exclusions. No byte, ABI, lifetime or complete-behavior claim is granted."], "reason": "Retain the original butterfly identity and spans while selecting its actual current emitted symbol for strict observation."}
; symbol    _media_idct_second_pass_scaled
; TRIED: BYTE_EXACT is structurally unreachable here without `__asm` (banned), same finding as the sibling 8-point butterfly at 0x005D2B20 (see the sibling 0x005D2B20 body (homed here)): the disassembly reads `esi` (src) from the very first real instruction and `edi` (dst, saved via `push edi` at entry and reloaded from the stack near the end) with no stack setup for either, which none of __cdecl/__stdcall/__fastcall/__thiscall can request. Landed as `media_idct_second_pass_scaled(int *dst, int *src)` (MISMATCH from instruction 0, the prologue) so the arithmetic is on record: identical sum/difference/`__int64` fixed-point-multiply butterfly to the sibling, but every combined pair is additionally scaled by `>> 17` before it is stored, which the sibling's version does not do.
; size      265 bytes
; prototype
; callers   1   call targets   0
; kind      game
; flags     hidden;sp_ready;purged_ok
; calls     (none)
; Hand-written asm (EA uV decoder module): no prologue, esi/edi/ebx/ebp register inputs.
_media_idct_second_pass_scaled PROC PUBLIC
        push edi
        mov ebx, dword ptr [esi + 14h]
        mov eax, dword ptr [esi + 0ch]
        mov ecx, dword ptr [esi + 4]
        mov edx, dword ptr [esi + 1ch]
        sub esp, 20h
        lea edi, [ebx + eax]
        sub ebx, eax
        lea eax, [ecx + edx]
        sub ecx, edx
        mov dword ptr [esp + 8], ebx
        mov dword ptr [esp + 0ch], ecx
        lea ebp, [eax + edi]
        sub eax, edi
        fild dword ptr [esp + 8]
        fild dword ptr [esp + 0ch]
        fld st(0)
        fmul dword ptr [?movie_media_coefficient_tables@@3UMediaCoefficientTableStorage@@A + 8h]
        fxch st(2)
        fadd st(1), st(0)
        fmul dword ptr [?movie_media_coefficient_tables@@3UMediaCoefficientTableStorage@@A + 4h]
        fxch st(1)
        fmul dword ptr [?movie_media_coefficient_tables@@3UMediaCoefficientTableStorage@@A + 0ch]
        imul dword ptr [?movie_media_coefficient_tables@@3UMediaCoefficientTableStorage@@A]
        fadd st(1), st(0)
        fsubp st(2), st
        fadd dword ptr [?movie_media_coefficient_tables@@3UMediaCoefficientTableStorage@@A + 10h]
        fxch st(1)
        fadd dword ptr [?movie_media_coefficient_tables@@3UMediaCoefficientTableStorage@@A + 10h]
        mov eax, dword ptr [esi + 8]
        mov ebx, dword ptr [esi + 18h]
        shl edx, 1
        fstp qword ptr [esp + 10h]
        fstp qword ptr [esp + 8]
        mov ecx, dword ptr [esp + 8]
        mov edi, dword ptr [esp + 10h]
        add ecx, edx
        add edx, edi
        add edi, ebp
        mov dword ptr [esp + 0ch], ecx
        mov dword ptr [esp + 10h], edx
        mov dword ptr [esp + 14h], edi
        mov ecx, dword ptr [esi]
        mov edx, dword ptr [esi + 10h]
        lea esi, [eax + ebx]
        sub eax, ebx
        lea ebx, [ecx + edx]
        sub ecx, edx
        imul dword ptr [?movie_media_coefficient_tables@@3UMediaCoefficientTableStorage@@A]
        shl edx, 1
        mov edi, dword ptr [esp + 20h]
        add esi, edx
        mov ebp, dword ptr [esp + 0ch]
        lea eax, [ecx + edx]
        sub ecx, edx
        lea edx, [ebx + esi]
        sub ebx, esi
        lea esi, [ebp + ecx]
        sub ecx, ebp
        sar esi, 11h
        mov ebp, dword ptr [esp + 8]
        sar ecx, 11h
        mov dword ptr [edi + 8], esi
        mov esi, dword ptr [esp + 10h]
        mov dword ptr [edi + 14h], ecx
        lea ecx, [ebp + ebx]
        sub ebx, ebp
        sar ecx, 11h
        mov ebp, dword ptr [esp + 14h]
        sar ebx, 11h
        add esp, 24h
        mov dword ptr [edi + 0ch], ecx
        mov dword ptr [edi + 10h], ebx
        lea ebx, [eax + esi]
        sub eax, esi
        lea ecx, [ebp + edx]
        sar ecx, 11h
        sub edx, ebp
        sar ebx, 11h
        mov dword ptr [edi], ecx
        sar eax, 11h
        mov dword ptr [edi + 4], ebx
        sar edx, 11h
        mov dword ptr [edi + 18h], eax
        mov dword ptr [edi + 1ch], edx
        ret
_media_idct_second_pass_scaled ENDP
_TEXT ENDS
END
