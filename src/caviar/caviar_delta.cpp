/*
 * OpenSMACX - an open source clone of Sid Meier's Alpha Centauri.
 * Copyright (C) 2013-2021 Brendan Casey
 *
 * OpenSMACX is free software: you can redistribute it and / or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, either version 3 of the License, or
 * (at your option) any later version.
 */
// The VOX library's delta-table builder, 0x006404F0..0x00640A42 in the image,
// the last body of the raster range. Inferred unit boundary: it is split from
// caviar_raster.cpp because its code needs a small declaration set, not
// because the original boundary is known.
//
// WORKAROUND(decl): VC5 orders the operands of a sum, and of an address, by a
// key whose low half is a leaf's front-end symbol id (BACKEND5 11.8, 11.9).
// Two orders here need ids that only a small unit gives:
// - the z cell sums pair like the image's only while bit 8 of
//   CaviarFixedPointProjection's id is clear (with the game headers first it
//   is about 0x3914, set);
// - the loop's [edi+ecx+K] needs the cursor `cell` to sort after the
//   negated-base temporary (key 0x10486), so its id must be below 0x486;
//   after stdafx.h/caviar.h it is 0x3DF6, and even vox_engine.h alone gives
//   0xA05 ([ecx+edi+K], 2 fe rows).
// So this unit declares only what the function reads: the original library
// was C with its own small headers, whose exact declaration set is unknown.
// The fixed-width names stand in for its types (stdafx.h's vc6_compat.h costs
// too many ids).
typedef short int16_t;
typedef int int32_t;
typedef unsigned int uint32_t;
typedef unsigned char uint8_t;
#include "caviar_projection.h"
#include "vox_setup.h"

extern CaviarFixedPointProjectionMatrix CaviarFixedPointProjection;
extern CaviarKernelProjectionWindowCandidate CaviarKernelProjectionWindow;
extern CaviarOutputMessageWindowCandidate CaviarOutputMessageWindow;

// Shorthands for the fixed-point basis (0x9C0A40..0x9C0A57) and the 26
// neighbour cells (0x9C0840, stride 16). The image rereads the basis globals
// (movsx/mov from 0x9C0A40/46/4C) instead of spilling them, so they are read
// directly, not copied into locals.
#define PROJ_X0 ((int)CaviarFixedPointProjection.word_00_)
#define PROJ_X1 ((int)CaviarFixedPointProjection.word_02_)
#define PROJ_X2 ((int)CaviarFixedPointProjection.word_04_)
#define PROJ_Y0 ((int)CaviarFixedPointProjection.word_06_)
#define PROJ_Y1 ((int)CaviarFixedPointProjection.word_08_)
#define PROJ_Y2 ((int)CaviarFixedPointProjection.word_0A_)
#define PROJ_Z0 (CaviarFixedPointProjection.dword_0C_)
#define PROJ_Z1 (CaviarFixedPointProjection.dword_10_)
#define PROJ_Z2 (CaviarFixedPointProjection.dword_14_)
#define PROJ_CELL(i) (CaviarKernelProjectionWindow.current_views_.cells_[i])

// ORIGINAL: 0x006404F0 sub_6404f0 0x006404F0-0x00640A42 BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned original entry and seed span transported by the native source writer; current symbol observed from the VC6 source overlay.", "The four-helper closure uses real shared Caviar projection storage and existing vector/matrix owners, not executable-address aliases.", "The projection builder at 0x640A27 advances its cursor before storing: packed rows begin at 0x9C0BA0, with fields at offsets0/4/8 and stride16, disjoint from callbacks at 0x9C0B80..0x9C0B94. This supersedes the earlier overlapping-output interpretation.", "Source arrays describe accessed windows, not proven original allocation bounds or original class names; remaining draw/setup callers are still unfinished."], "reason": "Complete typed Caviar helper in the existing renderer owner; preserve native branch/store order and historical restoration obligations."}
// symbol    ?fill_delta_tab_ex@@YAXXZ
// TRIED: this is SMACX's own isometric-tile offset-table builder, not zlib/CRT - checked, no recognisable library algorithm. Read a 6-short/3-int source record at 0x9C0A40, fanned it out formula- for-formula (per the Ghidra decomp, cross-checked against the disassembly's add/sub/shl/neg chains) into ~80 fixed-address cells declared by the scaffold, then transcribed the closing 26-iteration (0x1A) table walk with raw int*/uint* pointer arithmetic over 0x9C0840/0x9C0BA8. Compiles and is formula- faithful but MISMATCHES at instruction #0 (`sub esp,0x34` vs a `push`-first prologue) - at this size (~200 instructions, 79 scratch cells) the compiler's register/stack-slot allocation diverges from the first instruction, and chasing it further is a search this pass's budget does not cover.
void __cdecl fill_delta_tab_ex() {
    int i;

    // Cell (a,b,c) = a*basis0 + b*basis1 + c*basis2, a,b,c in {-1,0,1},
    // c fastest, (0,0,0) omitted. z is kept in 24.8 fixed point.
    // Each cell is written as the plain signed sum, terms in basis order -
    // the SMAC 1.5.2 Mac fill_delta_tab_ex's formulas (-b0 - b1 + b2 reads
    // there as b2 - (b0 + b1), -b0 + b1 - b2 as (b1 - b0) - b2). VC5
    // re-associates each sum: grouping is flattened, and the terms are
    // ordered by their keys (see the WORKAROUND(decl) at the top of the file),
    // so with the image's key order the plain basis-order spelling gives the
    // image's pair temporaries.
    // The three unit cells' float copies follow each component's store, as
    // on the Mac and in the image (the fild of cells 13 and 15 precede the
    // cell 16..21 stores, 0x640817..0x6408EA): 364 -> 281 fe rows with the
    // image's 0x34 frame. `* 256` for the z shift gives 258 rows but a 0x30
    // frame (one pair temporary fewer), so the shift stays.
    PROJ_CELL(0).x_ = -PROJ_X0 - PROJ_X1 - PROJ_X2;
    PROJ_CELL(0).y_ = -PROJ_Y0 - PROJ_Y1 - PROJ_Y2;
    PROJ_CELL(0).z_ = (-PROJ_Z0 - PROJ_Z1 - PROJ_Z2) << 8;
    PROJ_CELL(1).x_ = -PROJ_X0 - PROJ_X1;
    PROJ_CELL(1).y_ = -PROJ_Y0 - PROJ_Y1;
    PROJ_CELL(1).z_ = (-PROJ_Z0 - PROJ_Z1) << 8;
    PROJ_CELL(2).x_ = -PROJ_X0 - PROJ_X1 + PROJ_X2;
    PROJ_CELL(2).y_ = -PROJ_Y0 - PROJ_Y1 + PROJ_Y2;
    PROJ_CELL(2).z_ = (-PROJ_Z0 - PROJ_Z1 + PROJ_Z2) << 8;
    PROJ_CELL(3).x_ = -PROJ_X0 - PROJ_X2;
    PROJ_CELL(3).y_ = -PROJ_Y0 - PROJ_Y2;
    PROJ_CELL(3).z_ = (-PROJ_Z0 - PROJ_Z2) << 8;
    PROJ_CELL(4).x_ = -PROJ_X0;
    PROJ_CELL(4).y_ = -PROJ_Y0;
    PROJ_CELL(4).z_ = -PROJ_Z0 << 8;
    PROJ_CELL(5).x_ = -PROJ_X0 + PROJ_X2;
    PROJ_CELL(5).y_ = -PROJ_Y0 + PROJ_Y2;
    PROJ_CELL(5).z_ = (-PROJ_Z0 + PROJ_Z2) << 8;
    PROJ_CELL(6).x_ = -PROJ_X0 + PROJ_X1 - PROJ_X2;
    PROJ_CELL(6).y_ = -PROJ_Y0 + PROJ_Y1 - PROJ_Y2;
    PROJ_CELL(6).z_ = (-PROJ_Z0 + PROJ_Z1 - PROJ_Z2) << 8;
    PROJ_CELL(7).x_ = -PROJ_X0 + PROJ_X1;
    PROJ_CELL(7).y_ = -PROJ_Y0 + PROJ_Y1;
    PROJ_CELL(7).z_ = (-PROJ_Z0 + PROJ_Z1) << 8;
    PROJ_CELL(8).x_ = -PROJ_X0 + PROJ_X1 + PROJ_X2;
    PROJ_CELL(8).y_ = -PROJ_Y0 + PROJ_Y1 + PROJ_Y2;
    PROJ_CELL(8).z_ = (-PROJ_Z0 + PROJ_Z1 + PROJ_Z2) << 8;
    PROJ_CELL(9).x_ = -PROJ_X1 - PROJ_X2;
    PROJ_CELL(9).y_ = -PROJ_Y1 - PROJ_Y2;
    PROJ_CELL(9).z_ = (-PROJ_Z1 - PROJ_Z2) << 8;
    PROJ_CELL(10).x_ = -PROJ_X1;
    PROJ_CELL(10).y_ = -PROJ_Y1;
    PROJ_CELL(10).z_ = -PROJ_Z1 << 8;
    PROJ_CELL(11).x_ = -PROJ_X1 + PROJ_X2;
    PROJ_CELL(11).y_ = -PROJ_Y1 + PROJ_Y2;
    PROJ_CELL(11).z_ = (-PROJ_Z1 + PROJ_Z2) << 8;
    PROJ_CELL(12).x_ = -PROJ_X2;
    PROJ_CELL(12).y_ = -PROJ_Y2;
    PROJ_CELL(12).z_ = -PROJ_Z2 << 8;
    PROJ_CELL(13).x_ = PROJ_X2;
    CaviarKernelProjectionWindow.current_views_.tail_.scratch_ec_ = (float)PROJ_CELL(13).x_;
    PROJ_CELL(13).y_ = PROJ_Y2;
    CaviarKernelProjectionWindow.current_views_.tail_.scratch_e0_ = (float)PROJ_CELL(13).y_;
    PROJ_CELL(13).z_ = PROJ_Z2 << 8;
    CaviarKernelProjectionWindow.current_views_.tail_.scratch_fc_ = (float)PROJ_CELL(13).z_;
    PROJ_CELL(14).x_ = PROJ_X1 - PROJ_X2;
    PROJ_CELL(14).y_ = PROJ_Y1 - PROJ_Y2;
    PROJ_CELL(14).z_ = (PROJ_Z1 - PROJ_Z2) << 8;
    PROJ_CELL(15).x_ = PROJ_X1;
    CaviarKernelProjectionWindow.current_views_.tail_.scratch_f0_ = (float)PROJ_CELL(15).x_;
    PROJ_CELL(15).y_ = PROJ_Y1;
    CaviarKernelProjectionWindow.current_views_.tail_.scratch_e4_ = (float)PROJ_CELL(15).y_;
    PROJ_CELL(15).z_ = PROJ_Z1 << 8;
    CaviarKernelProjectionWindow.current_views_.tail_.scratch_a00_ = (float)PROJ_CELL(15).z_;
    PROJ_CELL(16).x_ = PROJ_X1 + PROJ_X2;
    PROJ_CELL(16).y_ = PROJ_Y1 + PROJ_Y2;
    PROJ_CELL(16).z_ = (PROJ_Z1 + PROJ_Z2) << 8;
    PROJ_CELL(17).x_ = PROJ_X0 - PROJ_X1 - PROJ_X2;
    PROJ_CELL(17).y_ = PROJ_Y0 - PROJ_Y1 - PROJ_Y2;
    PROJ_CELL(17).z_ = (PROJ_Z0 - PROJ_Z1 - PROJ_Z2) << 8;
    PROJ_CELL(18).x_ = PROJ_X0 - PROJ_X1;
    PROJ_CELL(18).y_ = PROJ_Y0 - PROJ_Y1;
    PROJ_CELL(18).z_ = (PROJ_Z0 - PROJ_Z1) << 8;
    PROJ_CELL(19).x_ = PROJ_X0 - PROJ_X1 + PROJ_X2;
    PROJ_CELL(19).y_ = PROJ_Y0 - PROJ_Y1 + PROJ_Y2;
    PROJ_CELL(19).z_ = (PROJ_Z0 - PROJ_Z1 + PROJ_Z2) << 8;
    PROJ_CELL(20).x_ = PROJ_X0 - PROJ_X2;
    PROJ_CELL(20).y_ = PROJ_Y0 - PROJ_Y2;
    PROJ_CELL(20).z_ = (PROJ_Z0 - PROJ_Z2) << 8;
    PROJ_CELL(21).x_ = PROJ_X0;
    CaviarKernelProjectionWindow.current_views_.tail_.scratch_f4_ = (float)PROJ_CELL(21).x_;
    PROJ_CELL(21).y_ = PROJ_Y0;
    CaviarKernelProjectionWindow.current_views_.tail_.scratch_e8_ = (float)PROJ_CELL(21).y_;
    PROJ_CELL(21).z_ = PROJ_Z0 << 8;
    CaviarKernelProjectionWindow.current_views_.tail_.scratch_a04_ = (float)PROJ_CELL(21).z_;
    PROJ_CELL(22).x_ = PROJ_X0 + PROJ_X2;
    PROJ_CELL(22).y_ = PROJ_Y0 + PROJ_Y2;
    PROJ_CELL(22).z_ = (PROJ_Z0 + PROJ_Z2) << 8;
    PROJ_CELL(23).x_ = PROJ_X0 + PROJ_X1 - PROJ_X2;
    PROJ_CELL(23).y_ = PROJ_Y0 + PROJ_Y1 - PROJ_Y2;
    PROJ_CELL(23).z_ = (PROJ_Z0 + PROJ_Z1 - PROJ_Z2) << 8;
    PROJ_CELL(24).x_ = PROJ_X0 + PROJ_X1;
    PROJ_CELL(24).y_ = PROJ_Y0 + PROJ_Y1;
    PROJ_CELL(24).z_ = (PROJ_Z0 + PROJ_Z1) << 8;
    PROJ_CELL(25).x_ = PROJ_X0 + PROJ_X1 + PROJ_X2;
    PROJ_CELL(25).y_ = PROJ_Y0 + PROJ_Y1 + PROJ_Y2;
    PROJ_CELL(25).z_ = (PROJ_Z0 + PROJ_Z1 + PROJ_Z2) << 8;

    // 6409E3..640A38: a cell cursor (ecx, with edi = -&cells[0] for the
    // [edi+ecx+K] accesses) and a row cursor (esi), with the 26-trip counter
    // kept as a dec/jne slot. Of the 64 pointer/index mixes of the six
    // accesses only both cursors give the counter; an index loop lets VC6
    // test one shared byte offset instead (cmp eax, 0x1A0). The stores
    // follow the row's field order, packed_x, depth, packed_z, as in the Mac
    // twin (stw 0/4/8(r23)): with depth first the cell cursor took the depth
    // store and the row cursor packed_x (18 -> 2 fe rows; the last 2, the
    // base/index order of [edi+ecx+K], are the cursor id of this unit's
    // WORKAROUND(decl)).
    CaviarProjectionCell *cell = &PROJ_CELL(0);
    CaviarProjectionOutputRowCandidate *row = CaviarOutputMessageWindow.projection_rows_;
    for (i = 0; i < 0x1A; i++, cell++, row++) {
        (*row).packed_x_ =
            ((*cell).x_ << 24) + ((*cell).y_ & 0xff);
        (*row).depth_offset_ =
            ((*cell).y_ >> 8) * (int32_t)vox_setup_copy_.depth_row_step_ +
            ((*cell).x_ >> 8);
        (*row).packed_z_ =
            (((uint32_t)(*cell).z_ >> 16) + ((*cell).z_ << 16)) & 0xff00ffff;
    }
}
#undef PROJ_CELL
#undef PROJ_Z2
#undef PROJ_Z1
#undef PROJ_Z0
#undef PROJ_Y2
#undef PROJ_Y1
#undef PROJ_Y0
#undef PROJ_X2
#undef PROJ_X1
#undef PROJ_X0
