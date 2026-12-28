/*
 * OpenSMACX - an open source clone of Sid Meier's Alpha Centauri.
 * Copyright (C) 2013-2021 Brendan Casey
 *
 * OpenSMACX is free software: you can redistribute it and / or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, either version 3 of the License, or
 * (at your option) any later version.
 *
 * OpenSMACX is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with OpenSMACX. If not, see <http://www.gnu.org/licenses/>.
 */
#include "stdafx.h"
#include "general.h"
#include "video.h"

/*
Purpose: Use the min and max parameters to bound the input.
// ORIGINAL: 0x00422F00 ?range@@YAHHHH@Z 0x00422F00-0x00422F1E BYTE_EXACT
// compile_context game/battlewin.cpp
// body      libs/jackal/general.h
// size      30 bytes
// prototype int (__cdecl ?range@@YAHHHH@Z)(int input, int min, int max)
// callers   10   call targets   0
// kind      game
// flags     frame;hidden;sp_ready;purged_ok
// calls     (none)
Return Value: Bounded input
Status: Complete
*/

// These three frame-based helpers occupy the consecutive Windows run
// between map_resample and the message routines. Their shared
// source file is inferred. The Mac build omits the run.
// Native592D70/592D90 prove four-byte accesses only. This behavior-derived
// scalar home does not assert the complete original allocation or lifetime.
// RECOVERY_OBJECT: v1 0x00945AEC ?StoredScaleAdjustment@@3HA
int StoredScaleAdjustment = 0;

// ORIGINAL: 0x00592D70 sub_592d70 0x00592D70-0x00592D88 BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["historical seed:src/recovered/00592d70.cpp", "task:owned-helper-coverage-batch", "Native592D70 writes945AEC, clamps nonpositive inputs to zero and returns the stored value. Names describe observed behavior only; containing allocation and lifecycle remain unknown."], "reason": "Recover a complete native helper through genuine source owners and SDK calls, preserving original identity, extent and historical obligations. Source home is not proof of original TU or complete-game acceptance."}
// symbol    ?set_scale_adjustment@@YAHH@Z
int __cdecl set_scale_adjustment(int value) {
    StoredScaleAdjustment = value;
    if (value <= 0) {
        value = 0;
        StoredScaleAdjustment = value;
    }
    return value;
}

// ORIGINAL: 0x00592D90 sub_592d90 0x00592D90-0x00592DAA BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["historical seed:src/recovered/00592d90.cpp", "task:owned-helper-coverage-batch", "Native592D90 reads945AEC, wraps(add16)*input at32bits and divides the signed product by16 toward zero. memcpy preserves signed representation without undefined C++ signed-overflow arithmetic. Seed zero-argument catalogue conflicts with observed [ebp+8] input; retain finding."], "reason": "Recover a complete native helper through genuine source owners and SDK calls, preserving original identity, extent and historical obligations. Source home is not proof of original TU or complete-game acceptance."}
// symbol    ?apply_scale_adjustment@@YAHH@Z
int __cdecl apply_scale_adjustment(int value) {
    // Original add/imul wrap at32bits before signed division truncates to zero.
    const unsigned int bits = (static_cast<unsigned int>(StoredScaleAdjustment) + 16u)
        * static_cast<unsigned int>(value);
    return static_cast<int>(bits) / 16;
}

/*
Purpose: Is a point inside an inclusive rectangle?

             mov eax,[ebp+8] / mov ecx,[ebp+0x10] / cmp eax,ecx / jl no
             cmp eax,[ebp+0x18] / jg no / mov eax,[ebp+0xc]
             mov ecx,[ebp+0x14] / cmp eax,ecx / jl no / cmp eax,[ebp+0x1c]
             jg no / mov eax,1 / ret     no: xor eax,eax / ret

         Six arguments in the order x, y, left, top, right, bottom - the two
         coordinates first and the bounds interleaved after, which is not the
         (left, top, right, bottom, x, y) an eye expects.

         `jl` and `jg` are SIGNED, and both bounds are INCLUSIVE: a point
         exactly on an edge is inside.

// HISTORICAL scaffold role: SCAFFOLD Transitional leaf collection, not completed genuine owner recovery; preserve body evidence during owner migration.
// ORIGINAL: 0x00592DB0 sub_592db0 0x00592DB0-0x00592DDC BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned terranx_original.exe SHA-256 01901cbf7196b0c5d0df9540a029520f5df8fd9a6b343deef8b5663872805fcf at 0x00592DB0: decoded complete span accesses only explicit stack arguments, without an ECX receiver or object storage.", "Source-owned general utility implementation; current source family placement does not establish the original translation unit.", "Whole file-backed PE examination found no HIGHLOW operand or raw E8-relative target for this entry; indirect calls and non-relocated references remain unresolved."], "reason": "Own the primitive-only operation as a complete source-level general utility. No class, global, object layout, or original source-TU identity is claimed."}
// symbol    ?point_in_inclusive_rect@@YAHHHHHHH@Z
// historical original marker: 0x00592DB0 sub_592db0 0x00592DB0-0x00592DDC BYTE_EXACT
// historical scaffold emitted-symbol hint: ?leaf_00592db0_redirect@@YAHHHHHHH@Z
// size      44 bytes
// prototype
// callers   0   call targets   0
// kind      game
// flags     frame;hidden;sp_ready;purged_ok
// calls     (none)
Return Value: 1 when inside, 0 otherwise
Status: Complete
*/

int __cdecl point_in_inclusive_rect(int x, int y, int left, int top,
                                   int right, int bottom) {
    if (x < left || x > right) {
        return 0;
    }
    if (y < top || y > bottom) {
        return 0;
    }
    return 1;
}
