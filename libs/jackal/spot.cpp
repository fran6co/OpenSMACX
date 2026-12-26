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
#include "spot.h"
#include "general.h"
#include "win.h"

/*
Purpose: Determine whether a point is inside an origin-and-dimensions rectangle.
// ORIGINAL: 0x005FA7A0 ?in_box@@YAHHHHHHH@Z 0x005FA7A0-0x005FA7DB BYTE_EXACT
// LEVER: four SEPARATE early-return guards (`if (x<left) return 0; ... if (x>=right) return 0; if (y<top) return 0; ...`) instead of the merged `x>=right || y<top`, and plain signed `+` instead of the `int_from_bits`/`uint32_t` bit-cast - the image never combines the two mid checks and never needs the cast. 0/25 -> BYTE_EXACT.
// size      59 bytes
// prototype
// callers   1   call targets   0
// kind      game
// flags     hidden;sp_ready;purged_ok
// calls     (none)
// notes     Runtime redirect installed by DllMain after byte-signature validation
Status: Complete
*/
int __cdecl in_box(int x, int y, int left, int top, int width, int height) {
    if (x < left) {
        return 0;
    }
    const int right = left + width;
    if (x >= right) {
        return 0;
    }
    if (y < top) {
        return 0;
    }
    const int bottom = top + height;
    return y < bottom;
}

/*
Purpose: Determine whether a point is inside a rectangle using Win32 edge semantics.
// ORIGINAL: 0x005FA7E0 ?in_box@@YAHHHPAURECT@@@Z 0x005FA7E0-0x005FA814 BYTE_EXACT
// symbol    ?in_box@@YAHHHPBUtagRECT@@@Z
// size      52 bytes
// prototype
// callers   24   call targets   0
// kind      game
// flags     hidden;sp_ready;purged_ok
// calls     (none)
// notes     Runtime redirect installed by DllMain after byte-signature validation
Return Value: Is the point inside the rectangle? true/false
Status: Complete

// LEVER: guard clauses, not one `&&` chain. The image is four independent
// tests, each with its OWN `xor eax,eax; ret` on failure - not a shared
// early-return block - and the last comparison returns straight out of a
// `setl` with no branch at all. A single boolean expression folds the four
// tests into shared control flow the image does not have.
*/
BOOL __cdecl in_box(int x, int y, const RECT *rect) {
    if (x < rect->left) {
        return FALSE;
    }
    if (x >= rect->right) {
        return FALSE;
    }
    if (y < rect->top) {
        return FALSE;
    }
    return y < rect->bottom;
}


/*
// ORIGINAL: 0x005FA820 ?clear@Spot@@QAEXXZ 0x005FA820-0x005FA82B BYTE_EXACT
// size      11 bytes
// prototype void (__thiscall ?clear@Spot@@QAEXXZ)(Spot* this)
// callers   0   call targets   0
// kind      game
// flags     hidden;sp_ready;purged_ok
// calls     (none)
*/
void Spot::clear() {
    max_count_ = 0;
    add_count_ = 0;
    spots_ = nullptr;
}

/*
Purpose: Shutdown the class instance.
// ORIGINAL: 0x005FA830 ?shutdown@Spot@@QAEXXZ 0x005FA830-0x005FA85E BYTE_EXACT
// body      libs/jackal/spot.cpp
// size      46 bytes
// prototype void (__thiscall ?shutdown@Spot@@QAEXXZ)(Spot* this)
// callers   9   call targets   1
// kind      game
// flags     hidden;sp_ready;purged_ok
// calls     0x00644EF2
Return Value: n/a
Status: Complete
*/
// The original external callers use a direct shutdown call; the owner-local
// init and destructor expand this same cleanup. Defining it before those
// callers permits that split without exposing the body in every owner TU.
void Spot::shutdown() {
    if (spots_) {
        free_if_set(spots_);
        spots_ = nullptr;
    }
    clear();
}

// ---------------------------------------------------------------------------
// Merged from the retired src/spot_recovery.cpp on 2026-08-20, following
// src/text_recovery.cpp, which went into text.cpp on 2026-08-15. A class's
// bodies in two translation units is not a neutral choice: which unit a
// piece compiles in decides what can be inlined into it.
// ---------------------------------------------------------------------------

/*
// ORIGINAL: 0x005FA860 ??0Spot@@QAE@XZ 0x005FA860-0x005FA86D BYTE_EXACT
// size      13 bytes
// prototype void (__thiscall ??0Spot@@QAE@XZ)(Spot* this)
// callers   19   call targets   0
// kind      
// flags     
// calls     (none)
// notes     Staged hybrid export redirect calls the source-owned constructor
*/
Spot::Spot() {
    // IMAGE ORDER, not declaration order - an initialiser list runs
    // in the order the members are declared, and the image writes
    // the two counts before the pointer.
    max_count_ = 0;
    add_count_ = 0;
    spots_ = nullptr;
}

/*
// ORIGINAL: 0x005FA870 ??1Spot@@QAE@XZ 0x005FA870-0x005FA89E BYTE_EXACT
// size      46 bytes
// prototype void (__thiscall ??1Spot@@QAE@XZ)(Spot* this)
// callers   110   call targets   1
// kind      game
// flags     hidden;sp_ready;purged_ok
// calls     0x00644EF2
// notes     Staged hybrid export redirect calls the source-owned destructor
*/
Spot::~Spot() {
    shutdown();
}

/*
Purpose: Initialize the class instance with count.
// ORIGINAL: 0x005FA8A0 ?init@Spot@@QAEXH@Z 0x005FA8A0-0x005FA8F5 BYTE_EXACT
// size      85 bytes
// prototype void (__thiscall ?init@Spot@@QAEXH@Z)(Spot* this, int count)
// callers   20   call targets   2
// kind      game
// flags     hidden;sp_ready;purged_ok
// calls     0x005D4510 0x00644EF2
Return Value: n/a
Status: Complete
*/
void Spot::init(int count) {
    shutdown();
    spots_ = (SpotInternal *)mem_get(count * sizeof(SpotInternal));
    if (spots_) {
        max_count_ = count;
        add_count_ = 0;
    }
}

/*
Purpose: Search for a specific spot and replace the RECT value.
// ORIGINAL: 0x005FA900 ?replace@Spot@@QAEXHHHHHH@Z 0x005FA900-0x005FA956 BYTE_EXACT
// size      86 bytes
// prototype void (__thiscall ?replace@Spot@@QAEXHHHHHH@Z)(Spot* this, int position, int type, int left, int top, int length, int width)
// callers   0   call targets   0
// kind      game
// flags     sp_ready;purged_ok
// calls     (none)
Return Value: n/a
Status: Complete
*/
void Spot::replace(int position, int type, int left, int top, int length, int width) {
    for (int i = 0; i < add_count_; i++) {
        if (position == spots_[i].position && type == spots_[i].type) {
            RECT *const rect = &spots_[i].rect;
            rect->left = left;
            rect->top = top;
            rect->right = left + length;
            rect->bottom = top + width;
        }
    }
}

/*
Purpose: Add a new spot from the specified values.
// ORIGINAL: 0x005FA960 ?add@Spot@@QAEHHHHHHH@Z 0x005FA960-0x005FA9C0 BYTE_EXACT
// LEVER: rect-in-declaration-order the image STORES left, right, top, bottom (0x00, 0x08, 0x04, 0x0C) but the SOURCE writes them left, top, right, bottom - VC6 reorders, and writing the image's store order back into the source costs the whole body: 7 of 38 with left/right/top/bottom, BYTE_EXACT 38/38 with left/top/right/bottom. Do not read a store order off the listing and copy it here.
// LEVER: rect-pointer `RECT *const rect = &spots_[index].rect;` for the four RECT writes, then `spots_[index]` again for position and type. The image reads `[ecx]` three times (0x005FA981, 0x005FA9A9, 0x005FA9AF): the RECT run shares one base, the two trailing fields each re-read the member. A single `SpotInternal *` for all six collapses to 28 instructions.
// LEVER: index-local `const int index = add_count_; add_count_ = index + 1;` BEFORE the writes - the image stores the new count at 0x005FA983, ahead of every field. `return add_count_++;` at the tail scores 6 of 38.
// LEVER: signed-count `jl` at 0x005FA968, not `jae`: the guard compares the two counts as `int` even though both members are `uint32_t`.
// size      96 bytes
// prototype int (__thiscall ?add@Spot@@QAEHHHHHHH@Z)(Spot* this, int position, int type, int left, int top, int length, int width)
// callers   37   call targets   0
// kind      game
// flags     sp_ready;purged_ok
// calls     (none)
Return Value: Spot position on success otherwise -1 on error
Status: Complete
*/
int Spot::add(int position, int type, int left, int top, int length, int width) {
    const int index = add_count_;
    if (index >= max_count_) {
        return -1;
    }
    add_count_ = index + 1;
    RECT *const rect = &spots_[index].rect;
    rect->left = left;
    rect->top = top;
    rect->right = left + length;
    rect->bottom = top + width;
    spots_[index].position = position;
    spots_[index].type = type;
    return index;
}

/*
Purpose: Remove all spots at a specific position.
// ORIGINAL: 0x005FA9C0 ?kill_pos@Spot@@QAEXH@Z 0x005FA9C0-0x005FAA04 BYTE_EXACT
// LEVER: element-assign loop, NOT memcpy_s. The image is a `rep movsd` of 6 dwords per iteration with the bound re-read from `[edx+8]` - that is VC6 inlining `spots_[i] = spots_[i + 1]` for a 24-byte POD. The `memcpy_s(&spots_[position], size, &spots_[position + 1], size)` spelling scored 0/31.
// LEVER: `add_count_--` goes AFTER the copy loop, and both the pre-guard and the loop bound read `static_cast<int>(add_count_) - 1`. Decrementing first makes the image's `dec ecx` in the loop condition subtract twice.
// size      68 bytes
// prototype void (__thiscall ?kill_pos@Spot@@QAEXH@Z)(Spot* this, int position)
// callers   0   call targets   0
// kind      game
// flags     sp_ready;purged_ok
// calls     (none)
Return Value: n/a
Status: Complete
*/
void Spot::kill_pos(int position) {
    if (position < 0 || position >= add_count_) {
        return;
    }
    if (position < add_count_ - 1) {
        for (int i = position; i < add_count_ - 1; i++) {
            spots_[i] = spots_[i + 1];
        }
    }
    add_count_--;
}

/*
Purpose: Remove a specific spot.
The original scans backward and shifts complete elements after each match.
Historical experiments below concern a call-to-helper spelling, not a
requirement to inline a helper or evidence that the allocator gap is unavoidable.
// ORIGINAL: 0x005FAA10 ?kill_specific@Spot@@QAEXHH@Z 0x005FAA10-0x005FAA89 BYTE_EXACT
// LEVER: kill_pos must be `__forceinline` (and defined ABOVE this body) for the image's 54-instruction inlined copy to appear at all: without it the tree emits a `call` and scores 0/54 (32 instructions, 0.811). With it 0/54 (0.811) -> 28/54 (0.963).
// TRIED: `static_cast<int>(add_count_) - 1` for the loop initialiser; swapping the compares to `type == ... && position == ...`. Both identical to the tree's 28/54 (0.963). Remaining gap is one register: the image keeps `this` in `edx` (`mov edx,ecx`, same as the out-of-line kill_pos) and `ebx` free for the inlined copy index, where VC6 gives us `push ebx; mov ebx,ecx` and copies the index into `edx` instead. Pure allocator choice, not source form.
// size      121 bytes
// prototype void (__thiscall ?kill_specific@Spot@@QAEXHH@Z)(Spot* this, int position, int type)
// callers   0   call targets   0
// kind      game
// flags     hidden;sp_ready;purged_ok
// calls     (none)
Return Value: n/a
Status: Complete
*/
void Spot::kill_specific(int position, int type) {
    // Keep the original modulo-2^32 reverse start when count is INT_MIN.
    for (int i = static_cast<int>(static_cast<uint32_t>(add_count_) - 1u); i >= 0; i--) {
        if (spots_[i].position == position && spots_[i].type == type) {
            if (i >= 0 && i < add_count_) {
                for (int j = i; j < add_count_ - 1; j++) {
                    spots_[j] = spots_[j + 1];
                }
                add_count_--;
            }
        }
    }
}

/*
Purpose: Remove all spots of a specific type.
// ORIGINAL: 0x005FAA90 ?kill_type@Spot@@QAEXH@Z 0x005FAA90-0x005FAAFD BYTE_EXACT
// size      109 bytes
// prototype void (__thiscall ?kill_type@Spot@@QAEXH@Z)(Spot* this, int type)
// callers   25   call targets   0
// kind      game
// flags     hidden;sp_ready;purged_ok
// calls     (none)
Return Value: n/a
Status: Complete
*/
void Spot::kill_type(int type) {
    for (int i = add_count_ - 1; i >= 0; i--) {
        if (spots_[i].type == type) {
            if (i >= 0 && i < add_count_) {
                for (int j = i; j < add_count_ - 1; j++) {
                    spots_[j] = spots_[j + 1];
                }
                add_count_--;
            }
        }
    }
}

/*
Purpose: Check if the coordinates fall inside a spot. If so, return information about the spot.
// ORIGINAL: 0x005FAB00 ?check@Spot@@QAEHHHPAH0@Z 0x005FAB00-0x005FAB69 BYTE_EXACT
// LEVER: infinite-`for` with an EXPLICIT second guard. The image's loop tail is `test eax,eax; jl <exit>; jmp <top>` - a conditional jump to the shared `-1` epilogue followed by an UNCONDITIONAL jump back - which only a source whose loop condition is stated as a guard inside the body produces. `for (int i = offset; i >= 0; i--)` compiles the inverted `jge <top>` and scores 20/46 (0.857); spelling `i--;` then `if (i < 0) return -1;` is 46/46.
// size      105 bytes
// prototype int (__thiscall ?check@Spot@@QAEHHHPAH0@Z)(Spot* this, int xCoord, int yCoord, int* spotPos, int* spotType)
// callers   49   call targets   0
// kind      game
// flags     hidden;sp_ready;purged_ok
// calls     (none)
Return Value: Spot position on success otherwise -1 on error
Status: Complete
*/
int Spot::check(int x, int y, int *spot_pos, int *spot_type) {
    int i = add_count_ - 1;
    if (i < 0) {
        return -1;
    }
    for (;;) {
        if (x >= spots_[i].rect.left && x < spots_[i].rect.right && y >= spots_[i].rect.top
            && y < spots_[i].rect.bottom) {
            if (spot_pos) {
                *spot_pos = spots_[i].position;
            }
            if (spot_type) {
                *spot_type = spots_[i].type;
            }
            return i;
        }
        i--;
        if (i < 0) {
            return -1;
        }
    }
}

/*
Purpose: Check if the coordinates fall within a spot. If so, return information about the spot.
// ORIGINAL: 0x005FAB70 ?check@Spot@@QAEHHHPAH0PAURECT@@@Z 0x005FAB70-0x005FABFF BYTE_EXACT
// LEVER: same infinite-`for` + explicit `if (i < 0) return -1;` guard as the 4-arg overload above - `for (int i = offset; i >= 0; i--)` scored 20/60, this is 60/60.
// symbol    ?check@Spot@@QAEHHHPAH0PAUtagRECT@@@Z
// size      143 bytes
// prototype int (__thiscall ?check@Spot@@QAEHHHPAH0PAURECT@@@Z)(Spot* this, int xCoord, int yCoord, int* spotPos, int* spotType, RECT* spotRect)
// callers   0   call targets   0
// kind      game
// flags     hidden;sp_ready;purged_ok
// calls     (none)
Return Value: Spot position on success otherwise -1 on error
Status: Complete
*/
int Spot::check(int x, int y, int *spot_pos, int *spot_type, RECT *spot_rect) {
    int i = add_count_ - 1;
    if (i < 0) {
        return -1;
    }
    for (;;) {
        if (x >= spots_[i].rect.left && x < spots_[i].rect.right && y >= spots_[i].rect.top
            && y < spots_[i].rect.bottom) {
            if (spot_pos) {
                *spot_pos = spots_[i].position;
            }
            if (spot_type) {
                *spot_type = spots_[i].type;
            }
            if (spot_rect) {
                *spot_rect = spots_[i].rect;
            }
            return i;
        }
        i--;
        if (i < 0) {
            return -1;
        }
    }
}

/*
Purpose: Get the RECT for a specific spot.
// ORIGINAL: 0x005FAC00 ?get_rect@Spot@@QAEHHHPAURECT@@@Z 0x005FAC00-0x005FAC5B BYTE_EXACT
// symbol    ?get_rect@Spot@@QAEHHHPAUtagRECT@@@Z
// size      91 bytes
// prototype int (__thiscall ?get_rect@Spot@@QAEHHHPAURECT@@@Z)(Spot* this, int position, int type, RECT* spotRect)
// callers   2   call targets   0
// kind      game
// flags     sp_ready;purged_ok
// calls     (none)
Return Value: Spot position on success otherwise -1 on error
Status: Complete
*/
int Spot::get_rect(int position, int type, RECT *spot_rect) {
    // This source expression historically subtracts in the 32-bit unsigned
    // domain before converting back to int; retain INT_MIN wrap behavior.
    int offset = static_cast<int>(static_cast<uint32_t>(add_count_) - 1u);
    if (offset < 0) {
        return -1;
    }
    for (int i = offset; i >= 0; i--) {
        if (spots_[i].position == position && spots_[i].type == type) {
            if (spot_rect) {
                *spot_rect = spots_[i].rect;
            }
            return i;
        }
    }
    return -1;
}
