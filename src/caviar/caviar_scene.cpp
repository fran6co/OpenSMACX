/*
 * OpenSMACX - an open source clone of Sid Meier's Alpha Centauri.
 * Copyright (C) 2013-2021 Brendan Casey
 *
 * OpenSMACX is free software: you can redistribute it and / or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, either version 3 of the License, or
 * (at your option) any later version.
 */
// The scene unit appears to start at callback setup (0x006392E0).
// The error literals share one pool and the record count immediately
// precedes the projection state. The original source boundary is inferred.
// WORKAROUND(decl): VC5 orders a commutative x87 operand list, after CSE, by
// a key whose low half is a leaf's front-end symbol id; this unit's
// stdafx.h/windows.h prefix numbers CaviarSceneProjectionScratch near 0x3B8F,
// above the field loads' keys, so `context->state_.scale_ * view[i][j]` loaded
// the global first. Declaring the global before the headers gives it a low id
// and the image's `fld [esi+0x44]; fmul [global]` (VOX_SetSceneTransform
// 0x006396A0, 75 -> 41 fe rows; probe without headers flips at ~0x1A3). The
// original unit's own include set is unknown (vc5trace README, round 4).
struct CaviarSceneProjectionScratchCandidate;
extern CaviarSceneProjectionScratchCandidate CaviarSceneProjectionScratch;
#include "stdafx.h"
#include "caviar.h"
#include "caviar_io.h"
#include "caviar_cpu.h"
#include "vox_engine.h"
#include "vector.h"
// This library keeps its intrinsics (built /O2 on its own; the image has
// inline block copies, fsqrt/fsin/fcos here): undo stdafx.h's game-wide list.
#pragma intrinsic(memcpy, memset, sqrt, atan, atan2, pow, fabs, labs, exp, log, log10, tan, acos, asin, cosh, sinh, tanh, fmod)

#include <stddef.h>
#include <string.h>
#include "caviar_projection_state.h"

// THE SELF-MODIFYING RENDERERS' SHARED STATE. The `_SELFMOD` MASM modules
// (src/caviar/caviar_part_*.asm, src/caviar/caviar_shadow_*.asm) read and patch through
// these, so they have external linkage: an assembler cannot name a symbol in
// an anonymous namespace.

extern uint32_t vox_unk_9c0b78;
// Original 6395EC/6395F2 increments and 639680/63968D decrements this counter.
// Bind its observed start; an exclusive original allocation is not established.
// Extent: compiled sizeof 0x4; next mapped object at 0x009BE6A0.
// RECOVERY_OBJECT: v2 0x009BE69C 0x009BE6A0 ?vox_record_count@@3IA 0x006395EC
uint32_t vox_record_count = 0;  // 0x009BE69C, records created, bumped per create

// Pinned original initial bytes are zero. Runtime direction selection writes
// an interior pointer into one of the owned immutable row windows.
// RECOVERY_OBJECT: v1 0x009BE6A0 ?vox_projection_selected_angle_@@3PBEB
const uint8_t *vox_projection_selected_angle_ = 0;

// The draw currently accesses the 24-byte x86 window at 0x009BE6A4
// (CaviarDrawSetupPointerStorageCandidate, src/caviar/vox_engine.h).
// RECOVERY_OBJECT: v1 0x009BE6A4 ?vox_setup_copy_@@3UCaviarDrawSetupPointerStorageCandidate@@A
CaviarDrawSetupPointerStorageCandidate vox_setup_copy_ = {0};

// 0x009BE6BC. The render record's colour table, copied to where the helpers
// read it. 0x639EB2 stores it; every _SELFMOD patcher entry (0x6646FC,
// 0x664D52, ...) loads it first.
// RECOVERY_OBJECT: v1 0x009BE6BC ?vox_active_colour_table_@@3PAXA
void *vox_active_colour_table_ = 0;  // 0x009BE6BC
// 0x009BE6C0: the record's shadow table, copied where the shadow kernels read
// it (image 0x63F0B4 `mov eax,[ebx+0x54]; mov [0x9be6c0],eax`). Its only
// in-image reference outside _SELFMOD is this store.
// RECOVERY_OBJECT: v1 0x009BE6C0 ?vox_active_shadow_table_@@3PAXA
void *vox_active_shadow_table_ = 0;  // 0x009BE6C0


// These three contiguous dword slots form a useful typed source grouping.
// All four blitters share the destination cursor. Only the transparent and
// 16-bit scaled loops share destination_stride_bytes_; the two 8-bit scaled
// loops use their stride parameters. Only the transparent loop consumes
// source_row_bytes_. This does not assert original extent or class.
struct CaviarBlitStateCandidate {
    unsigned char * volatile destination_cursor_; // 0x00698B70
    uint32_t source_row_bytes_;                   // 0x00698B74
    uint32_t destination_stride_bytes_;           // 0x00698B78
};
typedef char CaviarBlitStateCandidate_is_12_bytes[
    sizeof(CaviarBlitStateCandidate) == 12 ? 1 : -1];
typedef char CaviarBlitStateCandidate_cursor_at_0[
    offsetof(CaviarBlitStateCandidate, destination_cursor_) == 0 ? 1 : -1];
typedef char CaviarBlitStateCandidate_source_pitch_at_4[
    offsetof(CaviarBlitStateCandidate, source_row_bytes_) == 4 ? 1 : -1];
typedef char CaviarBlitStateCandidate_destination_pitch_at_8[
    offsetof(CaviarBlitStateCandidate, destination_stride_bytes_) == 8 ? 1 : -1];

// The contiguous .data window at 0x00698B70..0x00698B78 is zero in the image.
// vox_blit_transparent initializes and consumes all three words; the three
// scaled blitters all share the cursor; only the 16-bit scaled blitter shares
// the destination-stride word. The two 8-bit loops use their stride parameters.
// The source-row-byte word is used only by vox_blit_transparent.

// RECOVERY_OBJECT: v3 0x00698B70 0x00698B74 ?vox_blit_cursor@@3IA 0x0063B11C member ?CaviarBlitState@@3UCaviarBlitStateCandidate@@A destination_cursor_
// RECOVERY_OBJECT: v3 0x00698B74 0x00698B78 ?vox_blit_row_bytes@@3IA 0x0063B072 member ?CaviarBlitState@@3UCaviarBlitStateCandidate@@A source_row_bytes_
// RECOVERY_OBJECT: v3 0x00698B78 0x00698B7C ?vox_blit_dst_stride@@3IA 0x0063B11C member ?CaviarBlitState@@3UCaviarBlitStateCandidate@@A destination_stride_bytes_
extern CaviarBlitStateCandidate CaviarBlitState;

// 0x009BE6C4. Set to 1 at the draw's entry and cleared on the way out; if the
// draw is entered while it is set the image spins on `jmp $+0` forever.
namespace {
uint8_t vox_scene_busy = 0;
} // namespace


// This mutable global starts with native rows (1,0,.1),(0,1,.1),(0,0,0).
// The builder changes cells [0][2] and [2][2], leaving [1][2] untouched.
// RECOVERY_OBJECT: v1 0x00698A78 ?CaviarProjectionShadowBasis@@3UVOX_Matrix@@A
VOX_Matrix CaviarProjectionShadowBasis = {
  {
    {1.0f, 0.0f, 0.1f},
    {0.0f, 1.0f, 0.1f},
    {0.0f, 0.0f, 0.0f}
  }
}; // 0x00698A78

// VC5 pools the two pointer initializers and the seven direct messages
// together after the scene matrix and writable error slots.
// RECOVERY_LITERAL: v1 0x00698AA8 0x00698ABF ??_C@_0BH@MNJM@Invalid?5shadow?5quality?$AA@ 0x00698AA0
// RECOVERY_LITERAL: v1 0x00698AC0 0x00698AD7 ??_C@_0BH@KPAG@Unsupported?5pixel?5size?$AA@ 0x00698A9C
// RECOVERY_LITERAL: v1 0x00698AD8 0x00698AE7 ??_C@_0P@IEGB@Setup?5is?5empty?$AA@ 0x006392E0
// RECOVERY_LITERAL: v1 0x00698AE8 0x00698AFA ??_C@_0BC@ILIH@CPU?5not?5supported?$AA@ 0x006392E0
// RECOVERY_LITERAL: v1 0x00698AFC 0x00698B0F ??_C@_0BD@FKFM@No?5setup?5parameter?$AA@ 0x006392E0
// RECOVERY_LITERAL: v1 0x00698B10 0x00698B29 ??_C@_0BJ@KCCA@No?5room?5for?5shadow?5table?$AA@ 0x006393C0
// RECOVERY_LITERAL: v1 0x00698B2C 0x00698B44 ??_C@_0BI@PLLP@No?5room?5for?5color?5table?$AA@ 0x006393C0
// RECOVERY_LITERAL: v1 0x00698B44 0x00698B58 ??_C@_0BE@IKBA@No?5room?5for?5handler?$AA@ 0x006393C0
// RECOVERY_LITERAL: v1 0x00698B58 0x00698B6E ??_C@_0BG@EDIP@No?5ColorTab?5parameter?$AA@ 0x006393C0
// RECOVERY_OBJECT: v2 0x00698A9C 0x00698AA0 _vox_msg_unsupported_pixel_slot 0x006393C0
static const char *vox_msg_unsupported_pixel_slot = "Unsupported pixel size";

/*
Purpose: Install the six vx_* file-IO callbacks and vet the machine's CPU rank.
         0 = accepted, 1 = rejected (init_class then shows CAVIAR_INVALIDCPU
         when the stored preference is also out of range).
// ORIGINAL: 0x006392E0 sub_6392e0 0x006392E0-0x0063937F FILE BYTE_EXACT
// symbol    ?vox_init_callbacks@@YADPBUVoxIoCallbacks@@H@Z
// The LEVER/TRIED measurements below are historical notes from the earlier
// integer-array/void-slot source model; this typed table supersedes that model.
// LEVER: the callback-table address must reach the memcpy intrinsic as a
//        LITERAL - a file-scope `void *const` variable compiles
//        `mov edi, dword ptr [var]` where the image folds `mov edi, 0x9c0b80`
//        (listing_diff, /O2 /GX). Macros, not const variables, for the slots.
// TRIED: `algo_flag == 0 || 5 < algo_flag` compiles `test al,al; je` against
//        the image's `test al,al; jbe` - SOLVED 2026-09-03: the test is the
//        RANGE form `CaviarVoxelAlgoFlag <= 0 || 5 < CaviarVoxelAlgoFlag` on
//        the global directly (init_class's copy of the same check reads
//        `cmp al,bl; jbe`, also an unsigned `<= 0`). With the old
//        `const uint8_t algo_flag` local the front end folded `<= 0` back to
//        `== 0`; testing the global does not. Remaining after that: ONLY the
//        edi save placement (6 differing runs, all edi).
// TRIED: the image pushes edi in the save block (instruction 3, hoisted above
//        the first `jne` by scheduling) and pops it on all four return paths,
//        while this tree's memcpy intrinsic push/pops edi around its own
//        rep movsd - image 58 instructions, this tree 55. No spelling tried
//        made VC6 dedicate edi as a callee-saved register here: caching the
//        table pointer in a local (`void *table = vox_callback_table;`)
//        folds away and changes nothing.
// TRIED: at the frameless sets this body is 8 of 58 with only those edi runs
//        differing, against 1 of 58 at the /Oy- sets - but the /Oy- variant
//        scores 0.941 similar against 0.920 and `measure` picks it, so the
//        banked tier reads worse than the body is. Same pattern on 0x63AF60
//        (7 of 96 frameless, 0 of 96 /Oy-).
*/
char __cdecl vox_init_callbacks(const VoxIoCallbacks *callbacks, int flag) {
    if (callbacks == 0) {
        VOX_SetErrorMessage("No setup parameter");
        return 1;
    }
    if (callbacks->allocate != 0 && callbacks->release != 0 &&
        callbacks->read != 0 && callbacks->write != 0 &&
        callbacks->seek != 0 && callbacks->tell != 0) {
        memcpy(&CaviarOutputMessageWindow, callbacks, sizeof(*callbacks));
        vox_detect_cpu();
        // The RANGE form, not `== 0`: the image branches `test al,al; jbe`
        // here and `cmp al,bl; jbe` in init_class - an unsigned `<= 0`
        // comparison, not an equality test. Spelled `== 0`, VC6 emits `je`
        // and the byte differs.
        if (CaviarVoxelAlgoFlag <= 0 || 5 < CaviarVoxelAlgoFlag) {
            VOX_SetErrorMessage("CPU not supported");
            return 1;
        }
        vox_user_chunk = 0;
        vox_unk_9c0b78 = 0;
        return 0;
    }
    VOX_SetErrorMessage("Setup is empty");
    return 1;
}


// RECOVERY_ASSOCIATED: v1 switch_targets 0x006393C0 0x00639614 0x00639628 0x006395B5
// 0x00639380, the engine's shutdown hook, is a nullsub - a function whose
// whole body is one `ret`. close_class calls it, so a body that does nothing
// is the faithful spelling; the engine module owns its definition.
// ORIGINAL: 0x00639380 nullsub_16 0x00639380-0x00639381 BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["pinned:0x00639380-0x00639381 is a single RET", "source:src/caviar.cpp Caviar::close_class calls vox_engine_close for the original shutdown hook", "pinned/current owner facts identify one original caller; the source body remains deliberately empty"], "reason": "Rehome the no-op shutdown-hook identity onto the already-called, out-of-line vox_engine_close owner; no separate adapter body is retained."}
// symbol    ?vox_engine_close@@YAXXZ
// kind      game
void vox_engine_close() {
}

/*
Purpose: Stage the engine's ERROR MESSAGE: copy the caller's string into
         the shared buffer vox_message_buffer (0x9C0D60). Named
         VOX_SetErrorMessage 2026-08-30 from the buffer's readers - the engine
         clears it to NUL before each use (0x0063830E), strlen-tests it and
         stages a default when empty (0x006383F1, "Error reading user data
         chunk"), and copies a staged default out of it wholesale
         (0x0063FA61) - every vox_* error path stages through here first.
         The
         catalogued nullary-int contract is wrong on both counts - the body
         reads a real stack argument, and `return 0;` would insert an
         `xor eax,eax` ahead of the expansion's `and ecx,3`.
// ORIGINAL: 0x00639390 sub_639390 0x00639390-0x006393B9 FILE BYTE_EXACT
// symbol    _VOX_SetErrorMessage
// size      41 bytes
// callers   12   call targets   0
// kind      game
// flags     hidden;sp_ready;purged_ok
// calls     (none)
//
// LEVER: stdafx.h's `#pragma function(strcpy)` makes every strcpy a call,
//        but the image INLINES this one (`repne scasb` + `rep movsd/movsb`
//        is VC6's /Oi expansion). A TU-local `#pragma intrinsic(strcpy)`
//        just above the body restores the expansion at exactly this one
//        site - destination as a literal `(char *)0x009C0D60` so the
//        immediate folds - and BYTE_EXACT fell out first try. The pragma
//        sits below every other body in this file, none of which calls
//        strcpy, so nothing else can move.
//
// PROMOTED from src/recovered/00639390.cpp.
Return Value: n/a
*/
// The image INLINES this one strcpy - the `repne scasb` + `rep movsd/movsb`
// tail is VC6's own /Oi expansion, and calling strcpy while discarding the
// result is what reproduces it. Every other string op in the shipped image
// is an out-of-line call, which is why stdafx.h turns the four string
// routines into calls tree-wide - so this one TU-local pragma restores the
// expansion exactly where the image has it. Placed below every other body
// in this file, none of which calls strcpy, so nothing else can move.
#if defined(_MSC_VER) && _MSC_VER <= 1200
#pragma intrinsic(strcpy)
#endif
// The engine's staged-message slot, 0x009C0D60 in the image - real storage
// now. Every error arm writes it via VOX_SetErrorMessage; the engine clears it,
// strlen-tests it and reads it back (0x0063830E/0x006383F1/0x0063FA61 - the
// last copies 27 bytes, so the slot holds at least that; the image's extent
// is unpinned, 0x100 is comfortable).

extern "C" void __cdecl VOX_SetErrorMessage(const char *message) {
    strcpy(CaviarOutputMessageWindow.message_, message);
}
// Restore stdafx.h's out-of-line strcpy for the bodies that follow.
#if defined(_MSC_VER) && _MSC_VER <= 1200
#pragma function(strcpy)
#endif


/*
Purpose: Create the scene render record: allocate it, copy the colour and
         shadow tables for the descriptor's pixel size, fill the clip bounds
         and viewport extents, then run the per-CPU-rank init handler. The
         record pointer, or 0 on any failure.
// ORIGINAL: 0x006393C0 sub_6393c0 0x006393C0-0x00639612 FILE BYTE_EXACT
// symbol    ?VOX_NewScnRenderHnd@@YAPAUVoxRenderRecord@@HPAX0PAUCaviarSceneSetupDescriptorCandidate@@H@Z
// NAMED RETURN 2026-08-30: the catalogue's K (unsigned long) decorates a
// pointer - the body allocates a VoxRenderRecord and every caller stores it
// as one; the return register carries the same dword either way.
// LEVER: the alloc/free slots must be MACROS on the raw addresses: a const
//        pointer variable compiles `mov eax,[var]; call dword ptr [eax]`
//        where the image calls `call dword ptr [0x9c0b80]` straight through
//        the slot (listing_diff, /O2 /GX).
// LEVER: the pixel-size dispatch is a switch with grouped cases - case 1/2
//        and 3/5 reproduce the image's dec/je/dec/je chain (an if/else-if
//        chain compiles cmp/jne; 0x0063AE20's marker says the same), and the
//        algo switch's five-entry jump table with one range check falls out
//        of the same spelling on *CaviarVoxelAlgoFlag.
// TRIED: the image keeps `xor ebp, ebp` live for EVERY null test and zero
//        store (cmp reg,ebp / mov [ebx+N],ebp); every spelling tried emits
//        test/imm forms instead - the persistent zero register is the main
//        remaining divergence and no source shape reached it.
// TRIED: per-case constant memcpys duplicate the shadow-table rep movsd the
//        image merges across the two pixel sizes (`mov ecx,0x8000; jmp L;
//        mov ecx,0x40; L: mov edi,eax; rep movsd`); a merged variable-size
//        memcpy would call the CRT instead - neither matches.
// TRIED: pixel_size as uint8_t and as unsigned int; the uint8_t spelling
//        reads the byte straight into al, the image widens through edx
//        (xor edx,edx / mov dl,[eax+0x20] / mov eax,edx).
*/
VoxRenderRecord *__cdecl VOX_NewScnRenderHnd(
    int setup_id, void *setup_data, void *shadow_data,
    CaviarSceneSetupDescriptorCandidate *setup_block, int size_code) {
    if (setup_data == 0) {
        VOX_SetErrorMessage("No ColorTab parameter");
        return 0;
    }
    VoxRenderRecord *record = (VoxRenderRecord *)vox_alloc_slot(0x80);
    if (record == 0) {
        VOX_SetErrorMessage("No room for handler");
        return 0;
    }
    memset(record, 0, sizeof(VoxRenderRecord));
    record->setup_id_ = setup_id;
    record->setup_block_ = setup_block;
    record->setup_size_code_ = (uint8_t)size_code;

    // unsigned int, not uint8_t: the image zeroes a register and reads the
    // byte into its low half (xor edx,edx / mov dl,[eax+0x20]) before the
    // dispatch, which is the widening of a 32-bit local.
    const unsigned int pixel_size = setup_block->pixel_size_;
    switch (pixel_size) {
    case 1:
        record->colour_table_ = (void *)vox_alloc_slot(0x1800);
        if (record->colour_table_ == 0) {
            VOX_SetErrorMessage("No room for color table");
            return 0;
        }
        memcpy(record->colour_table_, setup_data, 0x1800);
        if (shadow_data != 0) {
            record->shadow_table_ = (void *)vox_alloc_slot(0x100);
            if (record->shadow_table_ == 0) {
                VOX_SetErrorMessage("No room for shadow table");
                vox_free_slot(record->colour_table_);
                return 0;
            }
            memcpy(record->shadow_table_, shadow_data, 0x100);
        }
        break;
    case 2:
        record->colour_table_ = (void *)vox_alloc_slot(0x3000);
        if (record->colour_table_ == 0) {
            VOX_SetErrorMessage("No room for color table");
            return 0;
        }
        memcpy(record->colour_table_, setup_data, 0x3000);
        if (shadow_data != 0) {
            record->shadow_table_ = (void *)vox_alloc_slot(0x20000);
            if (record->shadow_table_ == 0) {
                VOX_SetErrorMessage("No room for shadow table");
                vox_free_slot(record->colour_table_);
                return 0;
            }
            memcpy(record->shadow_table_, shadow_data, 0x20000);
        }
        break;
    default:
        VOX_SetErrorMessage(vox_msg_unsupported_pixel_slot);
        return 0;
    }

    // 0x00639547-0x00639578: both clip windows start empty, their mins at
    // +0x7FFF and maxes at -0x7FFF, extents and the draw origin at 0.
    record->primary_clip_.left_ = 0x7FFF;
    record->primary_clip_.top_ = 0x7FFF;
    record->primary_clip_.right_ = -0x7FFF;
    record->primary_clip_.bottom_ = -0x7FFF;
    record->primary_clip_.width_ = 0;
    record->primary_clip_.height_ = 0;
    record->secondary_clip_.left_ = 0x7FFF;
    record->secondary_clip_.top_ = 0x7FFF;
    record->secondary_clip_.right_ = -0x7FFF;
    record->secondary_clip_.bottom_ = -0x7FFF;
    record->secondary_clip_.width_ = 0;
    record->secondary_clip_.height_ = 0;
    record->draw_.left_ = 0;
    record->draw_.top_ = 0;

    // Original bound setup sign-extends each low word. The descriptor's
    // full dwords still control the later row-table allocation path.
    record->draw_.right_ =
        static_cast<int>(static_cast<int16_t>(static_cast<uint16_t>(
            setup_block->colour_width_))) - 1;
    record->draw_.bottom_ =
        static_cast<int>(static_cast<int16_t>(static_cast<uint16_t>(
            setup_block->height_))) - 1;
    if (record->draw_.right_ >= 0 && record->draw_.bottom_ >= 0) {
        record->draw_.width_ = record->draw_.right_ + 1;
        record->draw_.height_ = record->draw_.bottom_ + 1;
    } else {
        record->draw_.width_ = 0;
        record->draw_.height_ = 0;
    }

    switch (CaviarVoxelAlgoFlag) {
    case 1:
    case 2:
    case 4:
        set_pentium_callbacks(record);
        break;
    case 3:
    case 5:
        set_pentmmx_callbacks(record);
        break;
    default:
        VOX_SetErrorMessage("CPU not supported");
        return 0;
    }
    record->ramp_a_ptr_ = 0;
    record->ramp_b_ptr_ = 0;
    if (setup_block->colour_width_ != 0 && setup_block->height_ != 0 &&
        VOX_MakeBufStrAddrTab(record) != 0) {
        return 0;
    }
    vox_record_count += 1;
    return record;
}


/*
Purpose: Release a render record and the four tables it owns, then drop the
         count of records in existence. The colour and shadow tables and the
         two ramp pointer arrays are each freed only when non-null; the record
         itself is freed whatever it holds.
// ORIGINAL: 0x00639630 sub_639630 0x00639630-0x00639694 BYTE_EXACT
// symbol    ?VOX_DeleteScnRenderHnd@@YAXPAUVoxRenderRecord@@@Z
// size      100 bytes
// prototype void (__cdecl sub_639630)(int param_1)
// callers   1   call targets   0
// kind      game
// flags     hidden;sp_ready;purged_ok
// indirect  0x0063963D 0x0063964E 0x0063965F 0x00639670 0x0063967A
//
// Historical homing evidence (2026-09-05): the record it tears down is the one VoxRenderRecord
// models and its caller is Caviar::close_class. Every release still uses
// the engine's live release callback, shared with caviar_free_record.
Return Value: n/a
Status: Complete
*/
void __cdecl VOX_DeleteScnRenderHnd(VoxRenderRecord *record) {
    if (record->colour_table_ != 0) {
        CaviarOutputMessageWindow.io_release_(record->colour_table_);
    }
    if (record->shadow_table_ != 0) {
        CaviarOutputMessageWindow.io_release_(record->shadow_table_);
    }
    if (record->ramp_a_ptr_ != 0) {
        CaviarOutputMessageWindow.io_release_(record->ramp_a_ptr_);
    }
    if (record->ramp_b_ptr_ != 0) {
        CaviarOutputMessageWindow.io_release_(record->ramp_b_ptr_);
    }
    CaviarOutputMessageWindow.io_release_(record);
    if (vox_record_count != 0) {
        --vox_record_count;
    }
}

// 0x00671010 (0.5f, the visibility cut) and 0x00671014 (128.0f, the shadow
// radius scale) are this unit's float literals, written at their uses.

// 0x006396A0. Six arguments, two of them the same output buffer - the draw
// computes one address twice and pushes both. Leaves a float on the FPU stack
// that the draw discards (`fstp st(0)` at 0x639E9F).

// Complete typed-source candidate for 0x6396A0.  The seed's `p1` is ESI,
// hence arg2/context; arg1 remains the record and supplies setup_block_.
// Callee return is the final x87 value; the caller discards it.  Its two
// output pointers are intentionally independent formals because native code
// writes both even though the mapped caller passes the same address.
extern CaviarSceneProjectionScratchCandidate CaviarSceneProjectionScratch;



// RECOVERY_LITERAL: v1 0x00670FF8 0x00670FFC $T15622 0x006396A0
// RECOVERY_LITERAL: v1 0x00670FFC 0x00671000 $T15623 0x006396A0
// RECOVERY_LITERAL: v1 0x00671000 0x00671004 $T15624 0x006396A0
// RECOVERY_LITERAL: v1 0x00671004 0x00671008 $T15625 0x006396A0
// RECOVERY_LITERAL: v1 0x00671008 0x0067100C $T15626 0x006396A0
// RECOVERY_LITERAL: v1 0x0067100C 0x00671010 $T15627 0x006396A0
// ORIGINAL: 0x006396A0 sub_6396a0 0x006396A0-0x00639E54 BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned original identity/name/span and complete historical lesson run are transported from the matching seed record by match_recovery.source.", "The staged typed definition is uniquely found by match_recovery.source.reader.function_line and compiles in the coordinator's three-TU VC6 overlay.", "The emitted symbol is read from the coordinator's fresh native COFF observation log; it is not inferred from the C++ spelling.", "Caviar data access windows and initialization remain separate coordinator-owned object-mapping obligations; this transfer creates no allocation-bound or initializer claim."], "reason": "Rehome this complete pinned original identity from its generated seed file to the typed Caviar renderer owner; preserve the original span and seed lesson history without asserting BYTE_EXACT. The old FILE interpretation is converted to a function BODY because the new owner contains multiple original identities."}
// symbol    ?VOX_SetSceneTransform@@YAMPAUVoxRenderRecord@@PAUCaviarSceneContext@@PAUVoxCameraBlock@@HPAM3@Z
// TRIED: dense FPU tile/sprite-projection math, esp-relative (frameless) args - tracked esp displacement by hand across every sub/add esp to resolve which [esp+N] occurrences are the same real argument vs reused scratch slots (found Ghidra's own decompile conflated two different pointers under one "param_1", corrected to p1+4 vs p1+0xc). Signature changed to float(int,int,int,int,float*,float*) - FPU return, matches trailing fld+ret with no output slot. Compiles, sim 0.61 framed/frameless (tied). fxch-heavy FPU scheduling makes byte-exact implausible by hand; not retried given size (1972 bytes).
float __cdecl VOX_SetSceneTransform(
    VoxRenderRecord *record, CaviarSceneContext *context,
    VoxCameraBlock *camera, int step, float *output_a, float *output_b) {
    // The constants below are this unit's float literals (0x670FF8..0x67100C);
    // the image stores 1.0f and the epsilons as immediates (0x639AE6,
    // 0x639B08, 0x639B31), which named const objects would not give.
    VOX_MatMult(camera->camera_.rotation.values,
                          context->state_.scene_rotation_.values,
                          CaviarSceneProjectionScratch.view_scene_matrix_.values);
    // 0x6396C1: the nine cells, unrolled, each re-reading the scene scale.
    CaviarSceneProjectionScratch.view_scene_matrix_.values[0][0] =
        context->state_.scale_ * CaviarSceneProjectionScratch.view_scene_matrix_.values[0][0];
    CaviarSceneProjectionScratch.view_scene_matrix_.values[0][1] =
        context->state_.scale_ * CaviarSceneProjectionScratch.view_scene_matrix_.values[0][1];
    CaviarSceneProjectionScratch.view_scene_matrix_.values[0][2] =
        context->state_.scale_ * CaviarSceneProjectionScratch.view_scene_matrix_.values[0][2];
    CaviarSceneProjectionScratch.view_scene_matrix_.values[1][0] =
        context->state_.scale_ * CaviarSceneProjectionScratch.view_scene_matrix_.values[1][0];
    CaviarSceneProjectionScratch.view_scene_matrix_.values[1][1] =
        context->state_.scale_ * CaviarSceneProjectionScratch.view_scene_matrix_.values[1][1];
    CaviarSceneProjectionScratch.view_scene_matrix_.values[1][2] =
        context->state_.scale_ * CaviarSceneProjectionScratch.view_scene_matrix_.values[1][2];
    CaviarSceneProjectionScratch.view_scene_matrix_.values[2][0] =
        context->state_.scale_ * CaviarSceneProjectionScratch.view_scene_matrix_.values[2][0];
    CaviarSceneProjectionScratch.view_scene_matrix_.values[2][1] =
        context->state_.scale_ * CaviarSceneProjectionScratch.view_scene_matrix_.values[2][1];
    CaviarSceneProjectionScratch.view_scene_matrix_.values[2][2] =
        context->state_.scale_ * CaviarSceneProjectionScratch.view_scene_matrix_.values[2][2];

    VOX_Vect relative;
    vec3_subtract(context->state_.scene_offset_.values,
                  camera->camera_.position.values, relative.values);
    VOX_MatVect(camera->camera_.rotation.values, relative.values,
                          CaviarSceneProjectionScratch.camera_offset_.values);

    // Native accesses the first instance's vector stream without an empty
    // table guard. Preserve that precondition and the selected step.
    VOX_Vect projected;
    VOX_MatVect(CaviarSceneProjectionScratch.view_scene_matrix_.values,
                          context->state_.instances_[0].instance_vector_[step].values,
                          projected.values);
    VOX_VectAdd(projected.values, CaviarSceneProjectionScratch.camera_offset_.values,
               projected.values);

    // 0x6397BB: the perspective term is the camera block's first lead float
    // (+0x34), not its scaling (+0x30), which only enters the scale below.
    if (projected.values[2] > 0.0f && camera->bounds_.lead_[0] > 0.0f) {
        CaviarSceneProjectionScratch.perspective_factor_ =
            1.0f / (projected.values[2] * camera->bounds_.lead_[0] - -1.0f);
    } else {
        CaviarSceneProjectionScratch.perspective_factor_ = 1.0f;
    }
    CaviarSceneProjectionScratch.projected_scale_ =
        camera->camera_.scaling * context->projection_scale_ *
        CaviarSceneProjectionScratch.perspective_factor_;
    CaviarSceneProjectionScratch.viewport_aspect_ =
        (camera->bounds_.lead_[4] - camera->bounds_.lead_[3]) /
        (camera->bounds_.lead_[2] - camera->bounds_.lead_[1]);

    // The first two rows and the first two offset components take the
    // projected scale (each written `cell * scale`, as the SMAC 1.5.2 Mac
    // twin multiplies); the third row is handled with the aspect below.
    CaviarSceneProjectionScratch.view_scene_matrix_.values[0][0] =
        CaviarSceneProjectionScratch.view_scene_matrix_.values[0][0] * CaviarSceneProjectionScratch.projected_scale_;
    CaviarSceneProjectionScratch.view_scene_matrix_.values[0][1] =
        CaviarSceneProjectionScratch.view_scene_matrix_.values[0][1] * CaviarSceneProjectionScratch.projected_scale_;
    CaviarSceneProjectionScratch.view_scene_matrix_.values[0][2] =
        CaviarSceneProjectionScratch.view_scene_matrix_.values[0][2] * CaviarSceneProjectionScratch.projected_scale_;
    CaviarSceneProjectionScratch.view_scene_matrix_.values[1][0] =
        CaviarSceneProjectionScratch.view_scene_matrix_.values[1][0] * CaviarSceneProjectionScratch.projected_scale_;
    CaviarSceneProjectionScratch.view_scene_matrix_.values[1][1] =
        CaviarSceneProjectionScratch.view_scene_matrix_.values[1][1] * CaviarSceneProjectionScratch.projected_scale_;
    CaviarSceneProjectionScratch.view_scene_matrix_.values[1][2] =
        CaviarSceneProjectionScratch.view_scene_matrix_.values[1][2] * CaviarSceneProjectionScratch.projected_scale_;
    CaviarSceneProjectionScratch.camera_offset_.values[0] =
        CaviarSceneProjectionScratch.camera_offset_.values[0] * CaviarSceneProjectionScratch.projected_scale_;
    CaviarSceneProjectionScratch.camera_offset_.values[1] =
        CaviarSceneProjectionScratch.camera_offset_.values[1] * CaviarSceneProjectionScratch.projected_scale_;

    const float half_width =
        static_cast<float>(record->setup_block_->colour_width_ >> 1) - -0.5f;
    const float half_height =
        static_cast<float>(record->setup_block_->height_ >> 1) - -0.5f;
    CaviarSceneProjectionScratch.camera_offset_.values[0] =
        context->projection_offset_x_ * context->projection_scale_ +
        context->screen_offset_x_ + half_width +
        CaviarSceneProjectionScratch.camera_offset_.values[0];
    CaviarSceneProjectionScratch.camera_offset_.values[1] =
        context->projection_offset_y_ * context->projection_scale_ +
        context->screen_offset_y_ + half_height +
        CaviarSceneProjectionScratch.camera_offset_.values[1];
    CaviarSceneProjectionScratch.camera_offset_.values[2] =
        CaviarSceneProjectionScratch.camera_offset_.values[2] - camera->bounds_.lead_[1];

    // 0x639972 tests the record's orientation bit. Both arms scale the third
    // row and the depth offset by the aspect, the odd arm by its negation (the
    // SMAC 1.5.2 Mac twin's `fneg` then `fmuls`; written `-(x * aspect)`
    // instead: 34 -> 23 fe rows the other way), then each arm adds its own
    // depth bound.
    if ((record->setup_id_ & 1) != 0) {
        CaviarSceneProjectionScratch.view_scene_matrix_.values[2][0] =
            CaviarSceneProjectionScratch.view_scene_matrix_.values[2][0] * -CaviarSceneProjectionScratch.viewport_aspect_;
        CaviarSceneProjectionScratch.view_scene_matrix_.values[2][1] =
            CaviarSceneProjectionScratch.view_scene_matrix_.values[2][1] * -CaviarSceneProjectionScratch.viewport_aspect_;
        CaviarSceneProjectionScratch.view_scene_matrix_.values[2][2] =
            CaviarSceneProjectionScratch.view_scene_matrix_.values[2][2] * -CaviarSceneProjectionScratch.viewport_aspect_;
        CaviarSceneProjectionScratch.camera_offset_.values[2] =
            CaviarSceneProjectionScratch.camera_offset_.values[2] * -CaviarSceneProjectionScratch.viewport_aspect_;
        CaviarSceneProjectionScratch.camera_offset_.values[2] =
            context->projection_offset_z_ + camera->bounds_.lead_[4] +
            CaviarSceneProjectionScratch.camera_offset_.values[2];
    } else {
        CaviarSceneProjectionScratch.view_scene_matrix_.values[2][0] =
            CaviarSceneProjectionScratch.view_scene_matrix_.values[2][0] * CaviarSceneProjectionScratch.viewport_aspect_;
        CaviarSceneProjectionScratch.view_scene_matrix_.values[2][1] =
            CaviarSceneProjectionScratch.view_scene_matrix_.values[2][1] * CaviarSceneProjectionScratch.viewport_aspect_;
        CaviarSceneProjectionScratch.view_scene_matrix_.values[2][2] =
            CaviarSceneProjectionScratch.view_scene_matrix_.values[2][2] * CaviarSceneProjectionScratch.viewport_aspect_;
        CaviarSceneProjectionScratch.camera_offset_.values[2] =
            CaviarSceneProjectionScratch.camera_offset_.values[2] * CaviarSceneProjectionScratch.viewport_aspect_;
        CaviarSceneProjectionScratch.camera_offset_.values[2] =
            context->projection_offset_z_ + camera->bounds_.lead_[3] +
            CaviarSceneProjectionScratch.camera_offset_.values[2];
    }

    CaviarSceneProjectionScratch.projected_scale_ =
        context->state_.scale_ * CaviarSceneProjectionScratch.projected_scale_;
    CaviarSceneProjectionScratch.viewport_aspect_ =
        context->state_.scale_ * CaviarSceneProjectionScratch.viewport_aspect_;
    CaviarSceneProjectionScratch.part_clip_.left_ =
        (int)floor(camera->bounds_.values_[0] * context->projection_scale_);
    CaviarSceneProjectionScratch.part_clip_.top_ =
        (int)floor(camera->bounds_.values_[1] * context->projection_scale_);
    CaviarSceneProjectionScratch.part_clip_.width_ =
        (int)floor((camera->bounds_.values_[4] + 1) * context->projection_scale_) + 1;
    CaviarSceneProjectionScratch.part_clip_.height_ =
        (int)floor((camera->bounds_.values_[5] + 1) * context->projection_scale_) + 1;
    CaviarSceneProjectionScratch.part_clip_.right_ =
        CaviarSceneProjectionScratch.part_clip_.left_ +
        CaviarSceneProjectionScratch.part_clip_.width_ - 1;
    CaviarSceneProjectionScratch.part_clip_.bottom_ =
        CaviarSceneProjectionScratch.part_clip_.top_ +
        CaviarSceneProjectionScratch.part_clip_.height_ - 1;

    if (context->shadow_enabled_ != 0 && record->setup_block_->shadow_buffer_ != 0) {
        if (-0.000001f < context->shadow_vector_.values[2] &&
            context->shadow_vector_.values[2] < 0.0f) {
            context->shadow_vector_.values[2] = -0.000001f;
        } else if (0.0f <= context->shadow_vector_.values[2] &&
                   context->shadow_vector_.values[2] < 0.000001f) {
            context->shadow_vector_.values[2] = 0.000001f;
        }

        const float inverse_z = 1.0f / context->shadow_vector_.values[2];
        const float shadow_x = context->shadow_vector_.values[0] * inverse_z;
        const float shadow_y = context->shadow_vector_.values[1] * inverse_z;
        CaviarProjectionShadowBasis.values[0][2] = -shadow_x;
        // Native 0x639B77 stores to +0x14 ([1][2]).
        CaviarProjectionShadowBasis.values[1][2] = -shadow_y;
        VOX_MatVect(CaviarProjectionShadowBasis.values,
                              context->state_.scene_offset_.values,
                              CaviarSceneProjectionScratch.shadow_centre_.values);
        CaviarSceneProjectionScratch.shadow_centre_.values[0] =
            shadow_x * context->shadow_origin_adjustment_ +
            CaviarSceneProjectionScratch.shadow_centre_.values[0];
        CaviarSceneProjectionScratch.shadow_centre_.values[1] =
            shadow_y * context->shadow_origin_adjustment_ +
            CaviarSceneProjectionScratch.shadow_centre_.values[1];
        CaviarSceneProjectionScratch.shadow_centre_.values[2] =
            context->shadow_origin_adjustment_ +
            CaviarSceneProjectionScratch.shadow_centre_.values[2];

        vec3_subtract(CaviarSceneProjectionScratch.shadow_centre_.values,
                      camera->camera_.position.values, relative.values);
        VOX_MatVect(camera->camera_.rotation.values, relative.values,
                              CaviarSceneProjectionScratch.shadow_centre_.values);

        VOX_Matrix shadow_axes;
        VOX_MatMult(camera->camera_.rotation.values,
                              CaviarProjectionShadowBasis.values,
                              shadow_axes.values);
        VOX_MatMult(shadow_axes.values,
                              context->state_.scene_rotation_.values,
                              CaviarSceneProjectionScratch.shadow_matrix_.values);
        const float shadow_scale = context->state_.scale_ * camera->camera_.scaling *
                                   CaviarSceneProjectionScratch.perspective_factor_;
        const float scale_x = shadow_scale * context->shadow_scale_x_;
        CaviarSceneProjectionScratch.shadow_centre_.values[0] =
            scale_x * CaviarSceneProjectionScratch.shadow_centre_.values[0];
        CaviarSceneProjectionScratch.shadow_matrix_.values[0][0] =
            scale_x * CaviarSceneProjectionScratch.shadow_matrix_.values[0][0];
        CaviarSceneProjectionScratch.shadow_matrix_.values[0][1] =
            scale_x * CaviarSceneProjectionScratch.shadow_matrix_.values[0][1];
        CaviarSceneProjectionScratch.shadow_matrix_.values[0][2] =
            scale_x * CaviarSceneProjectionScratch.shadow_matrix_.values[0][2];
        const float scale_y = shadow_scale * context->shadow_scale_y_;
        CaviarSceneProjectionScratch.shadow_centre_.values[1] =
            scale_y * CaviarSceneProjectionScratch.shadow_centre_.values[1];
        CaviarSceneProjectionScratch.shadow_matrix_.values[1][0] =
            scale_y * CaviarSceneProjectionScratch.shadow_matrix_.values[1][0];
        CaviarSceneProjectionScratch.shadow_matrix_.values[1][1] =
            scale_y * CaviarSceneProjectionScratch.shadow_matrix_.values[1][1];
        CaviarSceneProjectionScratch.shadow_matrix_.values[1][2] =
            scale_y * CaviarSceneProjectionScratch.shadow_matrix_.values[1][2];
        CaviarSceneProjectionScratch.shadow_centre_.values[0] =
            context->projection_offset_x_ * context->shadow_scale_x_ +
            context->shadow_screen_offset_x_ + half_width +
            CaviarSceneProjectionScratch.shadow_centre_.values[0];
        CaviarSceneProjectionScratch.shadow_centre_.values[1] =
            context->projection_offset_y_ * context->shadow_scale_y_ +
            context->shadow_screen_offset_y_ + half_height +
            CaviarSceneProjectionScratch.shadow_centre_.values[1];

        CaviarSceneProjectionScratch.shadow_radius_x_ = static_cast<float>(hypot(
            CaviarSceneProjectionScratch.shadow_matrix_.values[0][0],
            CaviarSceneProjectionScratch.shadow_matrix_.values[0][2]));
        // Native 0x639D0B: the second radius reads [1][1] and [1][2].
        CaviarSceneProjectionScratch.shadow_radius_y_ = static_cast<float>(hypot(
            CaviarSceneProjectionScratch.shadow_matrix_.values[1][1],
            CaviarSceneProjectionScratch.shadow_matrix_.values[1][2]));
        if (CaviarSceneProjectionScratch.shadow_radius_x_ < 0.000001f)
            CaviarSceneProjectionScratch.shadow_radius_x_ = 0.000001f;
        if (CaviarSceneProjectionScratch.shadow_radius_y_ < 0.000001f)
            CaviarSceneProjectionScratch.shadow_radius_y_ = 0.000001f;
        *output_a = CaviarSceneProjectionScratch.shadow_radius_x_;
        *output_b = CaviarSceneProjectionScratch.shadow_radius_y_;

        CaviarSceneProjectionScratch.shadow_clip_.left_ =
            (int)floor(camera->bounds_.values_[0] * context->shadow_scale_x_);
        CaviarSceneProjectionScratch.shadow_clip_.top_ =
            (int)floor(camera->bounds_.values_[1] * context->shadow_scale_y_);
        CaviarSceneProjectionScratch.shadow_clip_.width_ =
            (int)floor((camera->bounds_.values_[4] + 1) * context->shadow_scale_x_) + 1;
        CaviarSceneProjectionScratch.shadow_clip_.height_ =
            (int)floor((camera->bounds_.values_[5] + 1) * context->shadow_scale_y_) + 1;
        CaviarSceneProjectionScratch.shadow_clip_.right_ =
            CaviarSceneProjectionScratch.shadow_clip_.left_ +
            CaviarSceneProjectionScratch.shadow_clip_.width_ - 1;
        CaviarSceneProjectionScratch.shadow_clip_.bottom_ =
            CaviarSceneProjectionScratch.shadow_clip_.top_ +
            CaviarSceneProjectionScratch.shadow_clip_.height_ - 1;
    }
    return CaviarSceneProjectionScratch.projected_scale_;
}

/*
Purpose: Draw the scene. Refuses to re-enter, stages the record and the
         renderer's state into the engine's scratch, calls the record's setup
         callback, and walks the instance table: for every part whose byte at
         the caller's step is not flagged, composes its position and rotation
         with the view, walks its level-of-detail chain, and either hands the
         part to the record's per-object callback or, when the shadow byte on
         the state asks for it, draws the part and its shadow through the
         second view.
// RECOVERY_LITERAL: v1 0x00671010 0x00671014 $T15639 0x00639E60
// RECOVERY_LITERAL: v1 0x00671014 0x00671018 $T15640 0x00639E60
// ORIGINAL: 0x00639E60 sub_639e60 0x00639E60-0x0063A279 FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned 0x00639FA9 seeds local ESP+0x10 with 1 and 0x00639FC9 clears it above the LOD cut. At 0x0063A1EC three outstanding matrix-multiply arguments make ESP+0x1C that same local; cleanup at 0x0063A1F0 removes 0x0C bytes, then 0x0063A1FB pushes the scalar as argument 5 to 0x0063F000 at 0x0063A23B.", "The main and shadow passes consume the same precomputed visibility, including shadow-only paths. Existing caller bounds checks and callback ordering are unchanged; the former bounds-pointer argument incorrectly forced the shadow low flag on."], "reason": "Pass the computed scalar LOD visibility to shadow rendering, not the address of the camera bounds."}
// symbol    ?VOX_RenderScene@@YAXPAUVoxRenderRecord@@PAUCaviarSceneContext@@PAUVoxCameraBlock@@H@Z
// size      1049 bytes
// callers   2   call targets   9
// kind      game
// flags     hidden;sp_ready;purged_ok
// calls     0x00627E20 0x006280E0 0x00628150 0x006282E0 0x006385D0 0x006396A0 0x0063A280 0x0063E950 0x0063F000
// indirect  0x00639F25 0x0063A0AF 0x0063A0EE
//
// HOMED 2026-09-06 from the file-local stand-in this definition replaces.
//
// THE FOUR ARGUMENTS ARE THE RENDERER'S OWN BLOCKS. The image's call sites
// (0x639E8F and 0x63A207) push the created record, `this + 0x18`, `this + 0xA5`
// and a step, so the three pointers are the render record, the state block
// VoxSceneState models, and the camera plus the channel bounds that follow it
// in Caviar - VoxCameraBlock.
//
// BUG IN THE ORIGINAL: the re-entrancy guard is `je` over a `jmp $+0` - a
//        two-byte jump to itself at 0x639E70 - so a second entry SPINS rather
//        than returning. Reproduced as written: the guard is live whenever
//        the draw is entered re-entrantly, and returning early would be a
//        different program.
// LEVER: the image's 0x44-byte frame reuses the position/part buffers for
//        the shadow, walks the LOD chain after the position, re-reads the
//        node's extent for each unrolled matrix product, forms the Y span
//        only after the X tests, and multiplies by literal constants
//        (0.78 -> 0.976). Residual: local slot order and the guard's
//        `test` against our `cmp`.
*/
void __cdecl VOX_RenderScene(VoxRenderRecord *record, CaviarSceneContext *context,
                            VoxCameraBlock *view, int step) {
    // The staging helper's two shadow-radius outputs. The image computes one
    // address and pushes it for both trailing arguments, so the second
    // store overwrites the first.
    float staged;

    if (vox_scene_busy != 0) {
        for (;;) {
            // The image's own `jmp 0x639e70`.
        }
    }
    vox_scene_busy = 1;

    VOX_SetSceneTransform(record, context, view, step, &staged, &staged);
    VOX_GetSceneDirtyRect(record, context, view, step);

    vox_active_colour_table_ = record->colour_table_;
    CaviarKernelProjectionWindow.current_views_.tail_.active_ramp_a_ = record->ramp_a_ptr_;
    vox_active_ramp_b_ = record->ramp_b_ptr_;
    CaviarKernelProjectionWindow.current_views_.tail_.active_size_code_ = record->setup_size_code_;
    CaviarKernelProjectionWindow.current_views_.tail_.vox_scene_extent_ =
        static_cast<uint32_t>(reinterpret_cast<uintptr_t>(
            record->setup_block_->colour_buffer_)) -
        static_cast<uint32_t>(reinterpret_cast<uintptr_t>(
            record->setup_block_->depth_buffer_));
    vox_setup_copy_.colour_row_step_ = static_cast<uint32_t>(
        record->setup_block_->colour_row_step_);
    vox_setup_copy_.depth_row_step_ = static_cast<uint32_t>(
        record->setup_block_->depth_row_step_);
    vox_setup_copy_.shadow_row_step_ = static_cast<uint32_t>(
        record->setup_block_->shadow_row_step_);
    vox_setup_copy_.colour_buffer_ = record->setup_block_->colour_buffer_;
    vox_setup_copy_.depth_buffer_ = record->setup_block_->depth_buffer_;
    vox_setup_copy_.shadow_buffer_ = record->setup_block_->shadow_buffer_;

    // The record's own setup hook, called once before the walk.
    record->setup_callback_();

    for (int index = 0; index < context->state_.instance_count_; ++index) {
        VoxInstance &instance = context->state_.instances_[index];
        if ((instance.instance_colour_[step] & 0x80) != 0) {
            continue;
        }
        CvrShape *node = context->state_.instance_steps_[index].shape_;

        // The part's world position: its own vector through the view's
        // rotation, plus the view's offset.
        VOX_Vect position;
        VOX_MatVect(CaviarSceneProjectionScratch.view_scene_matrix_.values,
                              instance.instance_vector_[step].values,
                              position.values);
        VOX_VectAdd(position.values, CaviarSceneProjectionScratch.camera_offset_.values, position.values);

        // 0x639F99 walks the level-of-detail chain after the position.
        node = vox_walk_scaled_chain(
            node, CaviarSceneProjectionScratch.projected_scale_);

        // The level-of-detail cut decides whether the part is drawn at all:
        // the image seeds the flag with 1 and clears it when the walked
        // node's extent, scaled by the cut, is past the visibility cut.
        const float extent = node->scale_;
        int visible = 1;
        // 0x639F9E loads the scale before the extent is spilled.
        const float cut = CaviarSceneProjectionScratch.projected_scale_;
        if (cut * extent > 0.5f) {
            visible = 0;
        }

        // A clipped body can still cast a shadow. The original branch at
        // 0x639FEA skips only the main pass, reaching the live shadow gate.
        VOX_Matrix part;
        if (VOX_ObjectOutView(&position, extent, view) == 0) {
            // The part's rotation is the view's rotation times its own, scaled
            // by the walked node's extent.
            VOX_MatMult(CaviarSceneProjectionScratch.view_scene_matrix_.values,
                                  instance.instance_matrix_[step].values,
                                  part.values);
            // 0x63A00E re-reads the node's extent for each of the nine
            // products, unrolled.
            part.values[0][0] = part.values[0][0] * node->scale_;
            part.values[0][1] = part.values[0][1] * node->scale_;
            part.values[0][2] = part.values[0][2] * node->scale_;
            part.values[1][0] = part.values[1][0] * node->scale_;
            part.values[1][1] = part.values[1][1] * node->scale_;
            part.values[1][2] = part.values[1][2] * node->scale_;
            part.values[2][0] = part.values[2][0] * node->scale_;
            part.values[2][1] = part.values[2][1] * node->scale_;
            part.values[2][2] = part.values[2][2] * node->scale_;

            // The slot's second argument is this instance-table index, not the
            // animation step used above to select the instance's vectors/matrix.
            // The bounds pointer is the six-int window at view + 0x48; direction
            // is the context's light vector at +0x48.
            if (VoxRenderRecord::ObjectStartCallback callback =
                    record->object_start_callback_) {
                callback(record, index, &position, &part,
                         view->bounds_.values_, &context->light_vector_);
            }
            VXR_RenderPartDirect(record, node, &position, &part, &view->camera_.rotation,
                          &context->light_vector_, node->scale_, visible);

            // Read +0x5C after drawing: VXR_RenderPartDirect may change this slot, and
            // the original edge tests the post-draw value before calling it.
            if (VoxRenderRecord::PostPartCallback callback =
                    record->post_part_callback_) {
                callback(record, index);
            }
        }

        // The shadow pass, when the state asks for it and the record's
        // descriptor block names a shadow.
        // The image reuses the position and part buffers for the shadow.
        if (context->shadow_enabled_ != 0 &&
            record->setup_block_->shadow_buffer_ != 0) {
            VOX_Vect &shadow = position;
            VOX_MatVect(caviar_scene_shadow_matrix_view(CaviarSceneProjectionScratch).values,
                                  instance.instance_vector_[step].values,
                                  shadow.values);
            VOX_VectAdd(shadow.values, CaviarSceneProjectionScratch.shadow_centre_.values, shadow.values);

            const float radius = node->scale_ * 128.0f;
            const float span_x = radius * CaviarSceneProjectionScratch.shadow_radius_x_;
            // Preserve the original unordered-X acceptance and ordered lower-Y
            // test rather than normalizing all four comparisons to <=. The
            // image forms the Y span only once X has passed (0x63A188).
            if (!(-span_x > shadow.values[0]) &&
                !(shadow.values[0] >
                    static_cast<float>(view->bounds_.values_[4]) + span_x)) {
            const float span_y = radius * CaviarSceneProjectionScratch.shadow_radius_y_;
            if (shadow.values[1] >= -span_y &&
                !(shadow.values[1] >
                    static_cast<float>(view->bounds_.values_[5]) + span_y)) {
                VOX_Matrix &shadow_part = part;
                VOX_MatMult(caviar_scene_shadow_matrix_view(CaviarSceneProjectionScratch).values,
                                      instance.instance_matrix_[step].values,
                                      shadow_part.values);
                // The shadow renderer scales only the first two rows.
                shadow_part.values[0][0] = shadow_part.values[0][0] * node->scale_;
                shadow_part.values[0][1] = shadow_part.values[0][1] * node->scale_;
                shadow_part.values[0][2] = shadow_part.values[0][2] * node->scale_;
                shadow_part.values[1][0] = shadow_part.values[1][0] * node->scale_;
                shadow_part.values[1][1] = shadow_part.values[1][1] * node->scale_;
                shadow_part.values[1][2] = shadow_part.values[1][2] * node->scale_;
                VXR_RenderShadowDirect(record, node, &shadow, &shadow_part, visible);
            }
            }
        }
    }

    vox_scene_busy = 0;
}

// Native 0x63A280 traverses variable-size shapes through the typed shared
// projection owner; original allocation capacities remain unproved.
// ORIGINAL: 0x0063A280 sub_63a280 0x0063A280-0x0063A6F0 BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned original identity/name/span and complete historical lesson run are transported from the matching seed record by match_recovery.source.", "The staged typed definition is uniquely found by match_recovery.source.reader.function_line and compiles in the coordinator's three-TU VC6 overlay.", "The emitted symbol is read from the coordinator's fresh native COFF observation log; it is not inferred from the C++ spelling.", "Caviar data access windows and initialization remain separate coordinator-owned object-mapping obligations; this transfer creates no allocation-bound or initializer claim."], "reason": "Rehome this complete pinned original identity from its generated seed file to the typed Caviar renderer owner; preserve the original span and seed lesson history without asserting BYTE_EXACT. The old FILE interpretation is converted to a function BODY because the new owner contains multiple original identities."}
// symbol    ?VOX_GetSceneDirtyRect@@YAXPAUVoxRenderRecord@@PAUCaviarSceneContext@@PAUVoxCameraBlock@@H@Z
// TRIED: __cdecl(int,int,int,int) direct transcription of the Ghidra decompile (per-item bbox accumulation via sub_6280e0/628150/ 6385d0/6282e0/627e20/63f5e0, two parallel min/max passes for two bbox slots at param_1+8 and param_1+0x20); diverges at insn #13, no-frame ESP-relative local layout not reproduced
void __cdecl VOX_GetSceneDirtyRect(
    VoxRenderRecord *record, CaviarSceneContext *context,
    VoxCameraBlock *camera, int step) {
    // The image builds both windows in local six-int blocks (left, top,
    // right, bottom, width, height) and block-copies them into the record
    // (rep movsd at 0x63A6AB and 0x63A6E3). One clip block at +0x7C receives
    // every part's window.
    CaviarRenderClipWindowCandidate primary;
    CaviarRenderClipWindowCandidate secondary;
    CaviarRenderClipWindowCandidate box;
    primary.top_ = primary.left_ = secondary.top_ = secondary.left_ = 0x7fff;
    primary.bottom_ = primary.right_ = secondary.bottom_ = secondary.right_ = -0x7fff;

    for (int index = 0; index < context->state_.instance_count_; ++index) {
        VoxInstance &instance = context->state_.instances_[index];
        if ((instance.instance_colour_[step] & 0x80) != 0) continue;

        CvrShape *shape = context->state_.instance_steps_[index].shape_;

        // The image reuses the position and part buffers for the shadow.
        VOX_Vect position;
        VOX_MatVect(CaviarSceneProjectionScratch.view_scene_matrix_.values,
                              instance.instance_vector_[step].values,
                              position.values);
        VOX_VectAdd(position.values, CaviarSceneProjectionScratch.camera_offset_.values,
                   position.values);

        // 0x63A335 walks the level-of-detail chain after the position.
        shape = vox_walk_scaled_chain(shape, CaviarSceneProjectionScratch.projected_scale_);

        VOX_Matrix part;
        if (!VOX_ObjectOutView(&position, shape->scale_, camera)) {
            VOX_MatMult(CaviarSceneProjectionScratch.view_scene_matrix_.values,
                                  instance.instance_matrix_[step].values,
                                  part.values);
            part.values[0][0] = part.values[0][0] * shape->scale_;
            part.values[0][1] = part.values[0][1] * shape->scale_;
            part.values[0][2] = part.values[0][2] * shape->scale_;
            part.values[1][0] = part.values[1][0] * shape->scale_;
            part.values[1][1] = part.values[1][1] * shape->scale_;
            part.values[1][2] = part.values[1][2] * shape->scale_;
            part.values[2][0] = part.values[2][0] * shape->scale_;
            part.values[2][1] = part.values[2][1] * shape->scale_;
            part.values[2][2] = part.values[2][2] * shape->scale_;

            VXR_GetObjectDirtyRect(record, shape, &position, &part,
                              &CaviarSceneProjectionScratch.part_clip_, &box.left_);
            if (box.width_ != 0 && box.height_ != 0) {
                if (primary.left_ > box.left_) primary.left_ = box.left_;
                if (primary.top_ > box.top_) primary.top_ = box.top_;
                if (primary.right_ < box.right_) primary.right_ = box.right_;
                if (primary.bottom_ < box.bottom_) primary.bottom_ = box.bottom_;
            }
        }

        if (context->shadow_enabled_ != 0 &&
            record->setup_block_->shadow_buffer_ != 0) {
            VOX_Vect &shadow = position;
            VOX_MatVect(caviar_scene_shadow_matrix_view(CaviarSceneProjectionScratch).values,
                                  instance.instance_vector_[step].values,
                                  shadow.values);
            VOX_VectAdd(shadow.values, CaviarSceneProjectionScratch.shadow_centre_.values,
                       shadow.values);
            const float radius = shape->scale_ * 128.0f;
            const float span_x = radius * CaviarSceneProjectionScratch.shadow_radius_x_;
            // The x87 branches reject ordered X overflow, but admit unordered
            // X comparisons. The lower Y test alone rejects unordered values.
            if (!(-span_x > shadow.values[0]) &&
                !(shadow.values[0] >
                    static_cast<float>(camera->bounds_.values_[4]) + span_x)) {
                const float span_y = radius * CaviarSceneProjectionScratch.shadow_radius_y_;
                if (shadow.values[1] >= -span_y &&
                    !(shadow.values[1] >
                        static_cast<float>(camera->bounds_.values_[5]) + span_y)) {
                    VOX_Matrix &shadow_part = part;
                    VOX_MatMult(caviar_scene_shadow_matrix_view(CaviarSceneProjectionScratch).values,
                                          instance.instance_matrix_[step].values,
                                          shadow_part.values);
                    // The shadow renderer scales only the first two rows.
                    shadow_part.values[0][0] = shadow_part.values[0][0] * shape->scale_;
                    shadow_part.values[0][1] = shadow_part.values[0][1] * shape->scale_;
                    shadow_part.values[0][2] = shadow_part.values[0][2] * shape->scale_;
                    shadow_part.values[1][0] = shadow_part.values[1][0] * shape->scale_;
                    shadow_part.values[1][1] = shadow_part.values[1][1] * shape->scale_;
                    shadow_part.values[1][2] = shadow_part.values[1][2] * shape->scale_;

                    VXR_GetObjectDirtyRect(record, shape, &shadow, &shadow_part,
                                      &CaviarSceneProjectionScratch.shadow_clip_, &box.left_);
                    if (box.width_ != 0 && box.height_ != 0) {
                        if (secondary.left_ > box.left_) secondary.left_ = box.left_;
                        if (secondary.top_ > box.top_) secondary.top_ = box.top_;
                        if (secondary.right_ < box.right_) secondary.right_ = box.right_;
                        if (secondary.bottom_ < box.bottom_) secondary.bottom_ = box.bottom_;
                    }
                }
            }
        }
    }

    if (primary.right_ >= 0 && primary.bottom_ >= 0) {
        primary.width_ = primary.right_ - primary.left_ + 1;
        primary.height_ = primary.bottom_ - primary.top_ + 1;
    } else {
        primary.width_ = 0;
        primary.height_ = 0;
    }
    record->primary_clip_ = primary;
    if (secondary.right_ >= 0 && secondary.bottom_ >= 0) {
        secondary.width_ = secondary.right_ - secondary.left_ + 1;
        secondary.height_ = secondary.bottom_ - secondary.top_ + 1;
    } else {
        secondary.width_ = 0;
        secondary.height_ = 0;
    }
    record->secondary_clip_ = secondary;
}

// The base game has this setter between the scene bounds and vxs_get_box
// (terran.exe 0x006554F0). The expansion keeps its message pointer,
// initial quality, string and comparison constants but omits the function.
// The name is descriptive. There is no terranx function address to claim.
// RECOVERY_OBJECT: v1 0x00698AA0 _vox_invalid_shadow_quality
static const char *vox_invalid_shadow_quality = "Invalid shadow quality";
// RECOVERY_OBJECT: v1 0x00698AA4 _vox_shadow_quality
static float vox_shadow_quality = 1.0f;

extern "C" char __cdecl VOX_SetShadowQuality(float quality) {
    if (quality < 0.0f) {
        VOX_SetErrorMessage(vox_invalid_shadow_quality);
        return 1;
    }
    if (quality == 0.0) quality = 1.0e-30f;
    vox_shadow_quality = quality;
    return 0;
}
