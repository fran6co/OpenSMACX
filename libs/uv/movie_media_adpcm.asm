; uV ADPCM stereo and mono decoders. Both save all registers with PUSHAD.
        .386
        .387
        .model flat
        option casemap:none

; IMA ADPCM has 89 step sizes and a signed four-bit sample code.
; Shift each contribution separately to preserve the decoder's rounding.
AdpcmRow MACRO stepSize
        LOCAL nibble, delta
        nibble = 0
        REPT 16
                delta = stepSize SHR 3
                IF nibble AND 1
                        delta = delta + (stepSize SHR 2)
                ENDIF
                IF nibble AND 2
                        delta = delta + (stepSize SHR 1)
                ENDIF
                IF nibble AND 4
                        delta = delta + stepSize
                ENDIF
                IF nibble AND 8
                        DD -delta
                ELSE
                        DD delta
                ENDIF
                nibble = nibble + 1
        ENDM
ENDM

AdpcmDeltas MACRO
        IRP sizeValue, <7, 8, 9, 10, 11, 12, 13, 14, 16, 17, 19, 21, 23, 25, 28>
                AdpcmRow sizeValue
        ENDM
        IRP sizeValue, <31, 34, 37, 41, 45, 50, 55, 60, 66, 73, 80, 88, 97, 107, 118>
                AdpcmRow sizeValue
        ENDM
        IRP sizeValue, <130, 143, 157, 173, 190, 209, 230, 253, 279, 307, 337, 371, 408, 449, 494>
                AdpcmRow sizeValue
        ENDM
        IRP sizeValue, <544, 598, 658, 724, 796, 876, 963, 1060, 1166, 1282, 1411, 1552, 1707, 1878, 2066>
                AdpcmRow sizeValue
        ENDM
        IRP sizeValue, <2272, 2499, 2749, 3024, 3327, 3660, 4026, 4428, 4871, 5358, 5894, 6484, 7132, 7845, 8630>
                AdpcmRow sizeValue
        ENDM
        IRP sizeValue, <9493, 10442, 11487, 12635, 13899, 15289, 16818, 18500, 20350, 22385, 24623, 27086, 29794, 32767>
                AdpcmRow sizeValue
        ENDM
ENDM

; Both releases retain a copy with byte adjustments just before the
; coefficient table. No direct reference to this first copy is known.
_DATA SEGMENT DWORD PUBLIC 'DATA'
PUBLIC _media_adpcm_deltas, _media_adpcm_index_adjust
_media_adpcm_deltas LABEL DWORD
        AdpcmDeltas
_media_adpcm_index_adjust DB -1, -1, -1, -1, 2, 4, 6, 8

; C++ coefficient lookups at offsets 0 and 16 extend into the first
; delta row. The assembly decoders keep the step index in bytes.
PUBLIC ?MediaAdpcmTables@@3UMediaAdpcmStorage@@A
?MediaAdpcmTables@@3UMediaAdpcmStorage@@A LABEL DWORD
        DD 0, 240, 460, 392, 0, 0, -208, -220
adpcm_deltas LABEL DWORD
        AdpcmDeltas
adpcm_adjust DD -64, -64, -64, -64, 128, 256, 384, 512
predictor_left DD 0
predictor_right DD 0
step_index_left DD 0
step_index_right DD 0
_DATA ENDS

_TEXT SEGMENT DWORD PUBLIC 'CODE'

; ORIGINAL: 0x005CE640 sub_5ce640 0x005CE640-0x005CE6E3 FILE BYTE_EXACT
; symbol    ?media_decode_ima_mono@@YAXHPAEPAFHPAH2@Z
; size      163 bytes
; prototype
; callers   0   call targets   0
; kind      game
; flags     frame;hidden;sp_ready;purged_ok
; calls     (none)
; Purpose: Decode `sample_total - first_sample` samples of IMA ADPCM audio
;          into 16-bit output. `codes` is the packed nibble stream, `samples`
;          the destination; `predictor` and `step_index` are the caller's two
;          words of decoder state, both read AND written, so the decode
;          resumes where the previous block left off. Evidence for the
;          identification: `predicted` is clamped to [-32768, 32767], the
;          delta comes out of the 8x88 table at 0x006937B4 whose first row
;          (0,1,3,4,7,8,10,11) is exactly step 7 scaled by the three
;          magnitude bits, and the adjustment table is the IMA one.
; TRIED: earlier homed into general.cpp (original TU unproved) 2026-09-03 and reverted because
; its one binding was then thought evidence-free. It is not: image_data.py at
; 0x00694DF4 reads {-64,-64,-64,-64,128,256,384,512}, which is the IMA index
; adjustment {-1,-1,-1,-1,2,4,6,8} scaled by 64, and 0x1600 is 88 * 64. Named
; AdpcmIndexAdjust, 2026-09-06.
; TRIED: byte-exactness is out of reach here - the image's fourth instruction
; is `pushal` (0x60), which VC6 never emits for any C++ body; this is a
; handwritten_asm finding, so the ceiling is semantic equivalence.
; Hand-written asm (EA uV decoder module): pushad/popad + leave.
?media_decode_ima_mono@@YAXHPAEPAFHPAH2@Z PROC PUBLIC
        push ebp
        mov ebp, esp
        pushad
        xor ecx, ecx
        add ecx, dword ptr [ebp + 8]
        mov eax, dword ptr [ebp + 8]
        add dword ptr [ebp + 14h], eax
        mov eax, dword ptr [ebp + 1ch]
        mov eax, dword ptr [eax]
        mov edx, dword ptr [ebp + 18h]
        mov edx, dword ptr [edx]
        movsx edx, dx
        mov esi, dword ptr [ebp + 0ch]
        mov edi, dword ptr [ebp + 10h]
        xor ebx, ebx
m5ce640_5ce664:
        mov bl, byte ptr [esi]
        test ecx, 1
        jne m5ce640_5ce673
        shr bl, 4
        jmp m5ce640_5ce677
m5ce640_5ce673:
        and bl, 0fh
        inc esi
m5ce640_5ce677:
        add edx, dword ptr [eax + ebx*4 + adpcm_deltas]
        cmp edx, 7fffh
        jg m5ce640_5ce6d5
        cmp edx, 0ffff8000h
        jl m5ce640_5ce6dc
m5ce640_5ce68e:
        mov word ptr [edi], dx
        add edi, 2
        inc ecx
        and bl, 7
        add eax, dword ptr [ebx*4 + adpcm_adjust]
        cmp eax, 1600h
        jg m5ce640_5ce6bd
        cmp eax, 0
        jl m5ce640_5ce6c9
        cmp ecx, dword ptr [ebp + 14h]
        jl m5ce640_5ce664
m5ce640_5ce6b0:
        mov ecx, dword ptr [ebp + 18h]
        mov dword ptr [ecx], edx
        mov ecx, dword ptr [ebp + 1ch]
        mov dword ptr [ecx], eax
        popad
        leave
        ret
m5ce640_5ce6bd:
        mov eax, 1600h
        cmp ecx, dword ptr [ebp + 14h]
        jl m5ce640_5ce664
        jmp m5ce640_5ce6b0
m5ce640_5ce6c9:
        mov eax, 0
        cmp ecx, dword ptr [ebp + 14h]
        jl m5ce640_5ce664
        jmp m5ce640_5ce6b0
m5ce640_5ce6d5:
        mov edx, 7fffh
        jmp m5ce640_5ce68e
m5ce640_5ce6dc:
        mov edx, 0ffff8000h
        jmp m5ce640_5ce68e
?media_decode_ima_mono@@YAXHPAEPAFHPAH2@Z ENDP

; ORIGINAL: 0x005CE6E3 sub_5ce6e3 0x005CE6E3-0x005CE85A FILE BYTE_EXACT
; symbol    ?media_decode_ima_stereo@@YAXPAEPAFHPAH2@Z
; TRIED: earlier homed into general.cpp (original TU unproved) 2026-09-03 and reverted for one reason:
; its fixed-address bindings have no naming evidence. image_data.py reads
; 5 of them and every one is zero at load - runtime-filled lookup tables
; with no .data content, no string, no arithmetic identity beyond 'a table
; indexed here' - and none is modelled anywhere in src. The homing-first rule
; does not ask for them to be invented: an unclaimed body with evidence-free
; bindings waits for the class pass that measures it in context.
; TRIED: original uses `pushal`/`popal` around the whole body (5 stack args, no `this`); no portable C source form reproduces that register-save shape, so #0 mismatches in the prologue.
; The preceding fixed-address/naming objection is superseded by the shared
; MediaAdpcmTables owner above: its complete initial bytes and observed state
; offsets are verified. The pushal/popal matching limitation remains.
; size      375 bytes
; prototype
; callers   1   call targets   0
; kind      game
; flags     frame;hidden;sp_ready;purged_ok
; calls     (none)
; Hand-written asm (EA uV decoder module): pushad/popad + leave.
?media_decode_ima_stereo@@YAXPAEPAFHPAH2@Z PROC PUBLIC
        push ebp
        mov ebp, esp
        pushad
        xor ecx, ecx
        mov edx, dword ptr [ebp + 18h]
        mov edx, dword ptr [edx]
        movsx eax, dx
        mov dword ptr [step_index_left], eax
        shr edx, 10h
        movsx eax, dx
        mov dword ptr [step_index_right], eax
        mov edx, dword ptr [ebp + 14h]
        mov edx, dword ptr [edx]
        movsx eax, dx
        mov dword ptr [predictor_left], eax
        shr edx, 10h
        movsx eax, dx
        mov dword ptr [predictor_right], eax
        mov esi, dword ptr [ebp + 8]
        mov edi, dword ptr [ebp + 0ch]
        xor ebx, ebx
m5ce6e3_5ce721:
        mov bl, byte ptr [esi]
        shr bl, 4
        mov eax, dword ptr [step_index_left]
        mov edx, dword ptr [predictor_left]
        add edx, dword ptr [eax + ebx*4 + adpcm_deltas]
        cmp edx, 7fffh
        jg m5ce6e3_5ce824
        cmp edx, 0ffff8000h
        jl m5ce6e3_5ce82e
m5ce6e3_5ce750:
        mov word ptr [edi + ecx*4], dx
        mov dword ptr [predictor_left], edx
        and bl, 7
        add eax, dword ptr [ebx*4 + adpcm_adjust]
        cmp eax, 1600h
        jg m5ce6e3_5ce810
        cmp eax, 0
        jl m5ce6e3_5ce81a
m5ce6e3_5ce778:
        mov dword ptr [step_index_left], eax
        mov bl, byte ptr [esi]
        and bl, 0fh
        mov eax, dword ptr [step_index_right]
        mov edx, dword ptr [predictor_right]
        add edx, dword ptr [eax + ebx*4 + adpcm_deltas]
        cmp edx, 7fffh
        jg m5ce6e3_5ce846
        cmp edx, 0ffff8000h
        jl m5ce6e3_5ce850
m5ce6e3_5ce7ac:
        mov word ptr [edi + ecx*4 + 2], dx
        mov dword ptr [predictor_right], edx
        and bl, 7
        add eax, dword ptr [ebx*4 + adpcm_adjust]
        cmp eax, 1600h
        jg m5ce6e3_5ce838
        cmp eax, 0
        jl m5ce6e3_5ce83f
m5ce6e3_5ce7cd:
        mov dword ptr [step_index_right], eax
        add ecx, 1
        inc esi
        cmp ecx, dword ptr [ebp + 10h]
        jl m5ce6e3_5ce721
        mov edx, dword ptr [predictor_right]
        shl edx, 10h
        mov ecx, dword ptr [predictor_left]
        mov dx, cx
        mov ecx, dword ptr [ebp + 14h]
        mov dword ptr [ecx], edx
        mov edx, dword ptr [step_index_right]
        shl edx, 10h
        mov ecx, dword ptr [step_index_left]
        mov dx, cx
        mov ecx, dword ptr [ebp + 18h]
        mov dword ptr [ecx], edx
        popad
        leave
        ret
m5ce6e3_5ce810:
        mov eax, 1600h
        jmp m5ce6e3_5ce778
m5ce6e3_5ce81a:
        mov eax, 0
        jmp m5ce6e3_5ce778
m5ce6e3_5ce824:
        mov edx, 7fffh
        jmp m5ce6e3_5ce750
m5ce6e3_5ce82e:
        mov edx, 0ffff8000h
        jmp m5ce6e3_5ce750
m5ce6e3_5ce838:
        mov eax, 1600h
        jmp m5ce6e3_5ce7cd
m5ce6e3_5ce83f:
        mov eax, 0
        jmp m5ce6e3_5ce7cd
m5ce6e3_5ce846:
        mov edx, 7fffh
        jmp m5ce6e3_5ce7ac
m5ce6e3_5ce850:
        mov edx, 0ffff8000h
        jmp m5ce6e3_5ce7ac
?media_decode_ima_stereo@@YAXPAEPAFHPAH2@Z ENDP

_TEXT ENDS
END
