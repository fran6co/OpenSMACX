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
#include "sprite.h"
#include "buffer.h"
#include "graphicwin.h"
#include "texture.h"
#include <new>
#include "general.h"   // mem_get, for the placeholder pixel
#include "heap.h"      // Heap::get, behind TexHeap::get_mem below
#include "filemap.h"   // Filemap, behind Sprite::save/load below
#include "filewin.h"
#include "spritebox.h"
#include <stdlib.h>
#include <vfw.h>

// ===== MANAGED GLOBALS - real objects, homed to their domain =====
// In the shipped image these live at fixed data addresses and are
// constructed before WinMain by the CRT's dynamic-initializer walk
// (winedbg-confirmed: walker return 0x00644EEB, table at 0x682568..).
// Here the same recovered constructors run through this build's own
// startup, and the matching destructors close them at exit. Addresses of
// the ones documented individually live beside their definitions.
// File-backed Sprite draw stages through this Buffer: original 0x005E4BC3,
// 0x005E4BFC and 0x005E4C09 use it for load_pcx, drawing and close.
// RECOVERY_OBJECT: v4 0x009B6080 ?g_BUFFER@@3VBuffer@@A target ?PcxWork@@3VBuffer@@A
Buffer PcxWork;

// ORIGINAL: 0x005E37B0 _$E51 0x005E37B0-0x005E37C6 FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x00682674 selects startup 0x005E37B0..0x005E37C6, which constructs the ordinary namespace-global Buffer at 0x009B6080 and registers finalizer 0x005E37D0..0x005E37DA. This separate lifetime has no cleanup guard.", "The existing g_BUFFER object and its source ownership remain unchanged. Its generated constructor registration and destructor references identify these compiler callbacks independently of private compiler label numbering.", "Original identities, full spans and historical claims remain unchanged. Static members add no instance fields. Current compiler symbols are binding facts, not historical debug names; complete original TU boundaries, linked storage placement and game fidelity remain unproved. Fresh strict measurement is required; this binding grants no claim."], "reason": "Bind the original lifetime to ordinary typed storage and its compiler-generated initialization/destruction, preserving guard, order and restoration obligations."}
// symbol    _$E116
// ORIGINAL: 0x005E37D0 _$E49 0x005E37D0-0x005E37DA FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot 0x00682674 selects startup 0x005E37B0..0x005E37C6, which constructs the ordinary namespace-global Buffer at 0x009B6080 and registers finalizer 0x005E37D0..0x005E37DA. This separate lifetime has no cleanup guard.", "The existing g_BUFFER object and its source ownership remain unchanged. Its generated constructor registration and destructor references identify these compiler callbacks independently of private compiler label numbering.", "Original identities, full spans and historical claims remain unchanged. Static members add no instance fields. Current compiler symbols are binding facts, not historical debug names; complete original TU boundaries, linked storage placement and game fidelity remain unproved. Fresh strict measurement is required; this binding grants no claim."], "reason": "Bind the original lifetime to ordinary typed storage and its compiler-generated initialization/destruction, preserving guard, order and restoration obligations."}
// symbol    _$E114

/*
Purpose: Initialize an empty sprite and charge its own size to the sprite
         memory total.
// ORIGINAL: 0x005E37E0 ??0Sprite@@QAE@XZ 0x005E37E0-0x005E3815 BYTE_EXACT
// size      53 bytes
// prototype void (__thiscall ??0Sprite@@QAE@XZ)(Sprite* this)
// callers   154   call targets   0
// kind      game
// flags     hidden;sp_ready;purged_ok
// calls     (none)
// notes     Runtime redirect installed by DllMain after byte-signature validation
Status: Complete
*/
Sprite::Sprite() {
    // The image interleaves the accounting update between the first two
    // field stores; plain member stores give that order.
    ppszFileName_ = 0;
    Sprite::memory_used_ = (int)(
        (unsigned int)Sprite::memory_used_ + sizeof(Sprite));
    pcBits_ = 0;
    iSpriteWidth2_ = 0;
    iSpriteWidth_ = 0;
    iSpriteHeight_ = 0;
    iWidth_ = 0;
    iHeight_ = 0;
    iLeftOffset_ = 0;
    iTopOffset_ = 0;
    cTransparentIndex_ = 9;
    fObj1Exists_ = 0;
}

/*
Purpose: Release a sprite's allocations, discount its pixel memory, and clear
         every field except the type byte.
// ORIGINAL: 0x005E3820 ?close@Sprite@@QAEXXZ 0x005E3820-0x005E3884 BYTE_EXACT
// size      100 bytes
// prototype void (__thiscall ?close@Sprite@@QAEXXZ)(Sprite* this)
// callers   111   call targets   1
// kind      game
// flags     hidden;sp_ready;purged_ok
// calls     0x00644EF2
// notes     Runtime redirect installed by DllMain after byte-signature validation
Status: Complete
*/
void Sprite::close() {
    // REAL MEMBERS, NOT A `volatile unsigned int *` ALIAS. Reading the object
    // through a volatile handle blocks VC6's memory-operand folding: the image
    // emits `cmp dword ptr [esi+0x28], edi` and `imul eax, dword ptr [esi+0x10]`
    // where an aliased read forces `mov` into a register first, which was four
    // extra instructions across this body.
    //
    // The pixel buffer is only owned, accounted, and released while the
    // borrowed flag at 0x28 is clear.
    if (fObj1Exists_ == 0 && pcBits_ != 0) {
        memory_used_ = memory_used_
            - iSpriteHeight_
                  * iSpriteWidth_;
        // A SECOND TEST OF THE SAME POINTER, which the image really does: it
        // re-tests `[esi+4]` at 0x005E3845 before the free, even though the
        // outer condition already proved it non-zero: general.h's
        // free_if_set, whose `je` target is the zero-store.
        free_if_set(pcBits_);
        pcBits_ = 0;
    }
    if (ppszFileName_ != 0) {
        free_if_set(ppszFileName_);
        ppszFileName_ = 0;
    }
    // The type byte at 0x08 is deliberately preserved. One chained statement
    // (stored right to left, so iSpriteWidth2_ first): written as eight
    // statements close() is over /Ob2's per-callee auto-inline cap
    // (MATCHING_GUIDE 2.1), yet the image expands it in extract and load.
    fObj1Exists_ = iTopOffset_ = iLeftOffset_ = iHeight_ = iWidth_ = iSpriteHeight_
        = iSpriteWidth_ = iSpriteWidth2_ = 0;
}

// ORIGINAL: 0x005E3890 ?init@Sprite@@QAEHPADHH@Z 0x005E3890-0x005E3953 FILE BYTE_EXACT
// Re-target a live sprite at a new PCX file: release the previous pixel block
// (charging its size back to Sprite::memory_used_) and file name, clear the
// geometry, copy the new name into heap storage, and store the requested
// width/height into both the source and the displayed dimension pairs.
int Sprite::init(char *filename, int width, int height) {
    if (filename == 0) {
        return 0x10;
    }
    if (fObj1Exists_ == 0 && pcBits_ != 0) {
        memory_used_ = memory_used_
            - iSpriteHeight_
                  * iSpriteWidth_;
        free_if_set(pcBits_);
        pcBits_ = 0;
    }
    if (ppszFileName_ != 0) {
        free_if_set(ppszFileName_);
        ppszFileName_ = 0;
    }
    iSpriteWidth2_ = 0;
    iSpriteWidth_ = 0;
    iSpriteHeight_ = 0;
    iWidth_ = 0;
    iHeight_ = 0;
    iLeftOffset_ = 0;
    iTopOffset_ = 0;
    fObj1Exists_ = 0;
    ppszFileName_ = (char *)mem_get(strlen(filename) + 1);
    if (ppszFileName_ == 0) {
        return 4;
    }
    ppszFileName_[0] = 0;
    strcat(ppszFileName_, filename);
    iSpriteWidth2_ = width;
    iSpriteWidth_ = width;
    iSpriteHeight_ = height;
    iWidth_ = width;
    iHeight_ = height;
    return 0;
}

/*
Purpose: Extract a sprite from a rectangle, rejecting a null region.
// ORIGINAL: 0x005E3960 ?extract@Sprite@@QAEHPAUBuffer@@HPAURECT@@PAUTexHeap@@@Z 0x005E3960-0x005E399E FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"reason":"The rectangle overload forwards its bounds to the source-owned coordinate extractor, returning 3 for a null rectangle.","evidence":["Original 0x005E3960-0x005E399E loads RECT.left/top/right/bottom, computes right-left and bottom-top, and calls 0x005E39A0.","src/sprite.cpp owns the coordinate overload at 0x005E39A0; git:2aca2e3f:src/recovered/units/005e3960.cpp retains the historical exact seed."]}
// symbol    ?extract@Sprite@@QAEHPAVBuffer@@HPAUtagRECT@@PAUTexHeap@@@Z
*/
int Sprite::extract(Buffer *buffer, int transparent, RECT *region, TexHeap *heap) {
    if (region == 0) {
        return 3;
    }
    return extract(buffer, transparent, region->left, region->top,
                   rect_width(region), rect_height(region),
                   heap);
}

/*
Purpose: Cut the width x height rectangle at (left, top) out of a locked
         buffer's pixels into this sprite, trimming the fully transparent
         border on all four sides, then allocate the trimmed pixel block from
         the sheet heap or the CRT and copy it across.
// ORIGINAL: 0x005E39A0 ?extract@Sprite@@QAEHPAUBuffer@@HHHHHPAUTexHeap@@@Z 0x005E39A0-0x005E3DF1 FILE BYTE_EXACT
// symbol    ?extract@Sprite@@QAEHPAVBuffer@@HHHHHPAUTexHeap@@@Z
// The image spells the buffer pointer `PAU` - Buffer as a STRUCT - where this
// tree declares `class Buffer`, and MSVC decorates the first-seen class-key.
// `Sprite::draw` carries the same fact for the same reason.
// TRIED: direct field-name transcription of Sprite::extract mirroring Ghidra's param_1[N]; frame-pointer/register allocation shape diverges at insn #0
// TRIED: first guard spelled `buffer == 0 || buffer->get_data() == 0`, as two
//   nested `if (x != 0)` blocks, and as one `x != 0 && y != 0` chain - all
//   three compile to the same 44 of 397 agreeing instructions (0.392 similar).
//   Flag sets scored by measure --all-flags: /c /O2 /Ob0 /Gy /GR- /GX is the
//   best at 44/397; every non-/Ob0 set is 7/397 or worse because the in-class
//   `get_data()` then inlines and its E8 disappears. /Ob0 is load-bearing.
// TRIED 2026-09-03, re-swept after sprite.h retyped cTransparentIndex_ to
//   unsigned char: the committed body is 17 of 397 (0.415 similar) at /O2
//   /Ob0 /GX, the same best set as before. The fold
//   `cTransparentIndex_ = transparent & 0xff` scores 12 of 397; the nested
//   two-`if` guard scores the same 17; the volatile-punned byte store scores
//   18 and was refused as source. The retype neither helped nor hurt here.
// TRIED: the receiver-spill fingerprint, not reached. The image never
//   enregisters `buffer`: it loads it fresh into volatile ecx at each of its
//   ten uses (`mov ecx, [esp+0x1c]`) and spends the callee-saved registers on
//   this=esi, width=ebx, height=edi, zero=ebp - `xor ebp,ebp` sits above the
//   first null test. Every spelling tried instead enregisters `buffer` into
//   ebx at the function's first statement (scheduled before the remaining
//   callee-saved pushes) and shifts every other role one register over
//   (this=ebp, width=esi, zero=edi), renaming every field access and call
//   receiver in the body at once. Same wall as the Palette receiver-spill
//   bodies: guard reordering and condition shape do not move it.
// size      1105 bytes
// prototype int (__thiscall ?extract@Sprite@@QAEHPAUBuffer@@HHHHHPAUTexHeap@@@Z)(Sprite* this, Buffer*, int, int, int, int, int, #120*)
// callers   29   call targets   8
// kind      game
// flags     hidden;sp_ready;purged_ok
// calls     0x005D4510 0x005E3373 0x005E33F3 0x005E34A3 0x005FD2B0 0x006353C0 0x00644EF2 0x00645930
Return Value: 0 extracted; 3 bad arguments or empty rectangle; 4 the CRT
              allocation failed; 7 the buffer would not lock; 9 the rectangle
              is entirely transparent
Status: Semantics transcribed from the image

The four scans walk the requested rectangle four ways: top down for the first
row with a visible pixel, bottom up for the last, and across the kept rows for
the first and last visible columns. `iTopOffset_` counts the rows the top scan
spent; `iSpriteHeight_` opens as the untrimmed height and each bottom-scan row
spends one; `iLeftOffset_` and the right-trim local mirror them on the columns.
The bounds come off `dib_.bmiHeader`, whose `biHeight` is NEGATIVE for a
top-down DIB - so the bottom bound really is `-biHeight`, and the
two-coordinate `get_data` rejects the same way.
*/
int Sprite::extract(Buffer *buffer, int transparent, int left, int top,
                    int width, int height, TexHeap *heap) {
    int stride;
    int col;
    int rows;
    int right_trim;
    int row_index;
    const unsigned char *pixels;

    // ONE LOAD, ONE EXIT: the image tests `buffer` against zero with the same
    // ecx load that then serves as the call's receiver, and both tests share
    // the `return 3` tail with the four guards further down. NESTED, not `||`:
    // the nesting is what ends `buffer`'s live range at the test.
    if (buffer != 0 && buffer->get_data() != 0) {
        // Sprite::close, expanded here by /Ob2 (0x005E39C4..0x005E3A22 is its
        // body instruction for instruction).
        close();

        if (width == 0) {
            return 3;
        }
        if (height == 0) {
            return 3;
        }
        if (left + width > (int)buffer->dib_.bmiHeader.biWidth) {
            return 3;
        }
        if (top + height > -(int)buffer->dib_.bmiHeader.biHeight) {
            return 3;
        }

        transparent &= 0xff;
        cTransparentIndex_ = (unsigned char)transparent;
        iWidth_ = width;
        iHeight_ = height;
        pixels = buffer->get_data(left, top);
        if (pixels == 0) {
            buffer->free_data(1);
            return 7;
        }
        stride = buffer->stride_;
        iTopOffset_ = 0;
        int found = 0;
        // TOP TRIM: walk down until a row carries a visible pixel.
        for (row_index = 0; row_index < height; row_index++) {
            for (col = 0; col < width; col++) {
                if (pixels[col] != transparent) {
                    found = 1;
                    break;
                }
            }
            if (found) {
                break;
            }
            pixels += stride;
            iTopOffset_++;
        }
        do_sound();
        if (iTopOffset_ == height) {
            buffer->free_data(2);
            return 9;
        }
        buffer->free_data(1);
        // BOTTOM TRIM: walk up from the last row, right to left, until a row
        // carries a visible pixel. The pointer arrives pre-decremented - the
        // image indexes `row[col]` off `pixels - 1`, not `pixels[col - 1]`.
        pixels = buffer->get_data(left, top + height - 1);
        iSpriteHeight_ = height - iTopOffset_;
        found = 0;
        for (row_index = 0; row_index < height; row_index++) {
            const unsigned char *from_right = pixels - 1;
            for (col = width; col > 0; col--) {
                if (from_right[col] != transparent) {
                    found = 1;
                    break;
                }
            }
            if (found) {
                break;
            }
            pixels -= stride;
            iSpriteHeight_--;
        }
        if (iSpriteHeight_ == 0) {
            buffer->free_data(2);
            return 9;
        }
        do_sound();
        buffer->free_data(1);
        // LEFT TRIM: on every kept row, find the first visible column. The
        // column and the right trim's count below are cleared before their
        // loops and again at the end of each row: the image clears them in
        // the preheader and the latch (`xor ecx,ecx` 0x5E3BE5/0x5E3C1E,
        // `xor edi,edi` 0x5E3C52/0x5E3C98), never at the top of the body.
        pixels = buffer->get_data(left, top + iTopOffset_);
        iLeftOffset_ = width;
        col = 0;
        for (rows = iSpriteHeight_; rows > 0; rows--) {
            for (; col < width; col++) {
                if (pixels[col] != transparent) {
                    break;
                }
            }
            if (col < iLeftOffset_) {
                iLeftOffset_ = col;
            }
            pixels += stride;
            col = 0;
        }
        do_sound();
        buffer->free_data(1);
        // RIGHT TRIM: on every kept row, count the transparent pixels at the end.
        // THIS scan indexes `pixels[col - 1]` - the image folds the -1 into the
        // addressing here, unlike the bottom trim above.
        pixels = buffer->get_data(left, top + iTopOffset_);
        right_trim = width;
        int counted = 0;
        for (rows = iSpriteHeight_; rows > 0; rows--) {
            for (col = width; col > 0; col--) {
                if (pixels[col - 1] != transparent) {
                    break;
                }
                counted++;
            }
            if (counted < right_trim) {
                right_trim = counted;
            }
            counted = 0;
            pixels += stride;
        }
        buffer->free_data(1);
        iSpriteWidth_ = width - iLeftOffset_ - right_trim;
        if (iSpriteWidth_ == 0) {
            buffer->free_data(1);
            return 9;
        }
        // The sheet heap is tried first and only when the caller named one. The
        // pixels then draw through the heap and `fObj1Exists_` says so; anything
        // else comes off the CRT as plain owned memory.
        pcBits_ = 0;
        if (heap != 0) {
            pcBits_ = (unsigned char *)heap->get_mem(iSpriteHeight_ * iSpriteWidth_);
            if (pcBits_ != 0) {
                fObj1Exists_ = 1;
            }
        }
        do_sound();
        if (pcBits_ == 0) {
            pcBits_ = (unsigned char *)mem_get(iSpriteWidth_ * iSpriteHeight_);
            if (pcBits_ == 0) {
                if (ppszFileName_ != 0) {
                    free_if_set(ppszFileName_);
                    ppszFileName_ = 0;
                }
                iSpriteWidth2_ = 0;
                iSpriteWidth_ = 0;
                iSpriteHeight_ = 0;
                iWidth_ = 0;
                iHeight_ = 0;
                iLeftOffset_ = 0;
                iTopOffset_ = 0;
        int found = 0;
                fObj1Exists_ = 0;
                buffer->free_data(1);
                return 4;
            }
            fObj1Exists_ = 0;
        }
        Sprite::memory_used_ += iSpriteWidth_ * iSpriteHeight_;
        pixels = buffer->get_data(left + iLeftOffset_, top + iTopOffset_);
        unsigned char *out = pcBits_;
        do_sound();
        rows = iSpriteHeight_;
        while (rows--) {
            memcpy(out, pixels, iSpriteWidth_);
            out += iSpriteWidth_;
            pixels += stride;
        }
        iSpriteWidth2_ = iSpriteWidth_;
        buffer->free_data(2);
        return 0;

    }
    return 3;
}

// The fill key follows Buffer's final ".pcx" literal and immediately precedes
// Sprite::scale_numerator_. Buffer reads the key when the caller passes -1.
// RECOVERY_OBJECT: v2 0x00696D14 0x00696D15 ?WinFillColour@@3EA 0x005D8650
unsigned char WinFillColour = 9;  // 0x00696D14, read from the image

// OBJECTS, NOT POINTERS: the image addresses 0x00696D18 and 0x00696D1C
// directly - `mov esi, dword ptr [0x696d18]` - where a pointer variable
// loads the pointer first.
// RECOVERY_OBJECT: v4 0x00696D18 0x00696D1C ?SpriteScaleNumerator@@3HA 0x005EB20F target ?scale_numerator_@Sprite@@2HA
int Sprite::scale_numerator_ = 1;  // 0x00696D18
// RECOVERY_OBJECT: v4 0x00696D1C 0x00696D20 ?SpriteScaleDenominator@@3HA 0x005EB20F target ?scale_denominator_@Sprite@@2HA
int Sprite::scale_denominator_ = 1;  // 0x00696D1C

// Blitters update the cache only after fill_scaling_table returns. Equal
// numerator/denominator bypasses this cache and uses the unscaled path.
// RECOVERY_OBJECT: v4 0x00696D20 0x00696D24 ?SpriteCachedScaleNumerator@@3HA 0x005E3E50 target ?cached_scale_numerator_@Sprite@@2HA
int Sprite::cached_scale_numerator_ = -1;
// RECOVERY_OBJECT: v4 0x00696D24 0x00696D28 ?SpriteCachedScaleDenominator@@3HA 0x005E3E50 target ?cached_scale_denominator_@Sprite@@2HA
int Sprite::cached_scale_denominator_ = -1;

// Both game images store 10.0f between the two cached scale values and
// the window colours. No direct reference survives. The type and placement
// with the sprite defaults are inferred. Sprite::scaling_ratio_ lives in BSS.
// RECOVERY_OBJECT: v4 0x00696D28 ?SpriteUnreferencedDefault@@3MA target ?unreferenced_default_@Sprite@@2MA
float Sprite::unreferenced_default_ = 10.0f;
// These TU globals use implicit static zero initialization. VC6 puts explicitly
// zeroed tables after the constructed file buffer, but the image places them
// before it. Names describe inferred roles, not recovered symbol spellings.
// Scaling ratios, clipping tables, and renderer clip state are distinct shared
// cells. The eight renderers share these counts, returned-table cursors and
// pitches. For example, 5E4DC6/4DD2 publish unit-clipped dimensions; 5E503C
// stores the X table before its null test, 5E51C5 advances the Y cursor, and
// 5E580D consumes the expansion source-row count. Early returns do not clear
// prior state. These cells start in the image's zero-filled data tail, not
// per-call zeroed storage. Other row-tail/dispatch scratch remains unresolved.
// RECOVERY_OBJECT: v4 0x009B3AB8 ?SpriteRasterYTable@@3PAHA target ?SpriteRasterYStepsCursor@@3PAHA
int *SpriteRasterYStepsCursor;
// Successful unit clipping publishes source then destination row tails
// (5E40AD/40BF); successful scaled helpers publish destination then source
// (5E436E/437F). Rejected paths retain prior values. Scaled source tails
// subtract the full source span, not destination width; every horizontal
// step, including the final X-table entry, contributes before the tail.
// Byte-offset arithmetic below preserves the 32-bit row displacement, not
// the original shrink selector-zero loop's 2^32-1 repeated pitch additions.
// RECOVERY_OBJECT: v4 0x009B3ABC ?SpriteRasterSourceRowTail@@3HA target ?SpriteRasterSrcRowTail@@3HA
int SpriteRasterSrcRowTail;
// The six later workers publish this cell only after both clipping helpers
// succeed (for example 5E5FEC and 5EA499); rejected, unit and shrink paths
// leave its prior value stale. The multi-table worker's [source][destination]
// lookup (5E9803/9805) needs a distinct typed row view. This spelling preserves
// both proven uses without claiming the original union declaration.
union SpriteRasterRemapPointer {
    unsigned char *single;
    unsigned char (*multi)[256];
};
// RECOVERY_OBJECT: v1 0x009B3AC0 ?SpriteRasterRemapTable@@3TSpriteRasterRemapPointer@@A
SpriteRasterRemapPointer SpriteRasterRemapTable;
// Saved computed-jump entry of the shrinking remap worker.
// RECOVERY_OBJECT: v4 0x009B3AC4 ?SpriteRasterShrinkEntry@@3HA target ?SpriteRasterShrinkStart@@3HA
int SpriteRasterShrinkStart;
// RECOVERY_OBJECT: v4 0x009B3AC8 ?SpriteRasterDestinationPitch@@3HA target ?SpriteRasterDestinationRowPitch@@3HA
int SpriteRasterDestinationRowPitch;
// RECOVERY_OBJECT: v4 0x009B3ACC ?SpriteRasterDestinationRowTail@@3HA target ?SpriteRasterDestinationRowSkip@@3HA
int SpriteRasterDestinationRowSkip;
// Zero storage the image reserves here without any reference; name inferred.
// RECOVERY_OBJECT: v1 0x009B3AD0 ?UnusedSpriteState@@3HA
int UnusedSpriteState;
// RECOVERY_OBJECT: v4 0x009B3AD4 ?SpriteRasterDestinationColumnCount@@3HA target ?SpriteRasterDestinationWidth@@3HA
int SpriteRasterDestinationWidth;
// RECOVERY_OBJECT: v4 0x009B3AD8 0x009B4758 ?SpriteScalingSteps@@3PAHA 0x005EB20F target ?SpriteScalingDeltas@@3PAHA
int SpriteScalingDeltas[SpriteScalingTableCount];
// RECOVERY_OBJECT: v4 0x009B4758 ?SpriteRasterGroupRemainder@@3HA target ?SpriteRasterTailCount@@3HA
int SpriteRasterTailCount;
// RECOVERY_OBJECT: v4 0x009B475C ?SpriteRasterSourceColumnCount@@3HA target ?SpriteRasterSourceColumns@@3HA
int SpriteRasterSourceColumns;
// RECOVERY_OBJECT: v4 0x009B4760 0x009B53E0 ?SpriteClippedYSteps@@3PAHA 0x005EABBF target ?SpriteRasterYDeltas@@3PAHA
int SpriteRasterYDeltas[SpriteScalingTableCount];
// RECOVERY_OBJECT: v4 0x009B53E0 ?SpriteRasterMonoColor@@3HA target ?SpriteRasterColorIndex@@3HA
int SpriteRasterColorIndex;
// Column countdown for expansion.
// RECOVERY_OBJECT: v4 0x009B53E4 ?SpriteRasterColumnCountdown@@3HA target ?SpriteRasterRemainingColumns@@3HA
int SpriteRasterRemainingColumns;
// RECOVERY_OBJECT: v4 0x009B53E8 ?SpriteRasterDestinationRowCount@@3HA target ?SpriteRasterOutputRowCount@@3HA
int SpriteRasterOutputRowCount;
// RECOVERY_OBJECT: v4 0x009B53EC 0x009B606C ?SpriteClippedXSteps@@3PAHA 0x005EAB0F target ?SpriteRasterXDeltas@@3PAHA
int SpriteRasterXDeltas[SpriteScalingTableCount];
// RECOVERY_OBJECT: v4 0x009B606C ?SpriteRasterXTable@@3PAHA target ?SpriteRasterColumnCursor@@3PAHA
int *SpriteRasterColumnCursor;
// RECOVERY_OBJECT: v4 0x009B6070 ?SpriteRasterSourcePitch@@3HA target ?SpriteRasterSrcRowBytes@@3HA
int SpriteRasterSrcRowBytes;
// RECOVERY_OBJECT: v4 0x009B6074 ?SpriteRasterSourceRowCount@@3HA target ?SpriteRasterSourceHeight@@3HA
int SpriteRasterSourceHeight;
// RECOVERY_OBJECT: v4 0x009B6078 ?SpriteRasterGroupCount@@3HA target ?SpriteRasterWholeGroups@@3HA
int SpriteRasterWholeGroups;

// Zero storage the image reserves here without any reference; name inferred.
// RECOVERY_OBJECT: v1 0x009B6608 ?UnusedSpriteMemoryValues@@3PAHA
int UnusedSpriteMemoryValues[4] = {0};
// Shared four-byte sprite-memory counter: the constructor at 0x005E37E6/
// 0x005E37EF reads/writes it, and close at 0x005E3833/0x005E383F updates
// the same scalar. Its original storage is in .data's loader-zero-filled
// tail, not a pointer into the executable. The constructor adds sizeof(Sprite);
// pixel-release paths subtract pixel area, so full accounting is still unclear.
// RECOVERY_OBJECT: v4 0x009B6618 0x009B661C ?SpriteMemoryUsed@@3HA 0x005E37E0 target ?memory_used_@Sprite@@2HA
int Sprite::memory_used_ = 0;
// RECOVERY_OBJECT: v4 0x009B661C 0x009B6620 ?SpriteMinimumScaledWidth@@3HA 0x005E3E50 target ?minimum_scaled_width_@Sprite@@2HA
int Sprite::minimum_scaled_width_ = 0;
// RECOVERY_OBJECT: v4 0x009B6620 0x009B6624 ?SpriteMinimumScaledHeight@@3HA 0x005E3E50 target ?minimum_scaled_height_@Sprite@@2HA
int Sprite::minimum_scaled_height_ = 0;
// RECOVERY_OBJECT: v4 0x009B6624 0x009B6628 ?SpriteScalingRatio@@3MA 0x005E3E50 target ?scaling_ratio_@Sprite@@2MA
float Sprite::scaling_ratio_ = 0.0f;

// Clip skips and transient pixel cursors are local, but counts, table cursors
// and pitches use the shared storage above. Pixel loops preserve source order,
// including overlapping source/destination and expansion replication.
// ORIGINAL: 0x005E3E00 ?draw_mono@Sprite@@QAEHPAUBuffer@@HHHHHH@Z 0x005E3E00-0x005E3E50 BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned5E3E00 saves696D18/1C, substitutes final two parameters, calls5E3E50 with destination/key/x/y/color, restores denominator then numerator and returns result. Retain the claimed same-span seed and its restoration obligation; this binding is not a new claim.", "Existing seed identity and extent retained against the pinned original; catalogue class/return spellings are provenance, not a substitute for emitted symbol facts or fresh measurements."], "reason": "Recover the genuine mono scaling overload rather than changing global layout or copying an opaque seed class."}
// symbol    ?draw_mono@Sprite@@QAEHPAVBuffer@@HHHHHH@Z
int Sprite::draw_mono(Buffer *destination, int transparent, int x, int y,
                      int color, int numerator, int denominator) {
    const int saved_numerator = Sprite::scale_numerator_;
    const int saved_denominator = Sprite::scale_denominator_;
    set_global_scale(numerator, denominator);
    const int result = draw_mono(destination, transparent, x, y, color);
    set_global_scale(saved_numerator, saved_denominator);
    return result;
}

// RECOVERY_LITERAL: v2 merged 0x0066FDC8 0x0066FDD0 __real@8@40018000000000000000 0x005E3E50
// ORIGINAL: 0x005E3E50 ?draw_mono@Sprite@@QAEHPAUBuffer@@HHHH@Z 0x005E3E50-0x005E4ADA BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned3210-byte worker loads file-backed sprites through9B6080; software paths cover1:1, shrinking and expansion. Initial unscaled top skip uses logical width while subsequent rows use pitch. Scaled origins truncate coordinate+offset*ratio, not scaled coordinates. Preserve final free_data and source-byte/run ordering; shared clip counts, table cursors and pitches retain their original storage while transient pixel cursors remain local.", "Existing seed identity and extent retained against the pinned original; catalogue class/return spellings are provenance, not a substitute for emitted symbol facts or fresh measurements."], "reason": "Recover the monochrome sprite blitter through actual Sprite storage, Buffer locking and scale tables."}
// symbol    ?draw_mono@Sprite@@QAEHPAVBuffer@@HHHH@Z
// The eight workers take code-label addresses in inline assembly, so VC6
// compiles them without optimization, as the image shows. Their frame order
// then follows the local names (VC6 orders /Od locals by a name hash), which
// is why these locals have the names they have.
int Sprite::draw_mono(Buffer *destination, int transparent, int x, int y,
                      int color) {
    int result;
    int source_y;
    int source_col;
    RECT rc_clip;
    int dest_col_ofs;
    unsigned char *dest_ptr;
    RECT original;
    int start_x;
    char *pcx_name;
    unsigned char *source;
    int dest_y;
    int start_y;
    int w;
    int scaled_height;
    int scaled_cx;
    int s_top;
    int sc_left;
    int h;
    if (ppszFileName_ != 0) {
        pcx_name = ppszFileName_;
        result = PcxWork.load_pcx(pcx_name, 0, 10, 236);
        if (result != 0) {
            return result;
        }
        result = PcxWork.draw_mono(destination, transparent, x, y, color,
                                    Sprite::scale_numerator_, Sprite::scale_denominator_);
        PcxWork.close();
        return result;
    }
    if (pcBits_ == 0 || destination == 0 || destination->get_data() == 0) {
        return 3;
    }
    if (Sprite::scale_numerator_ != Sprite::scale_denominator_
        && (Sprite::cached_scale_numerator_ != Sprite::scale_numerator_
            || Sprite::cached_scale_denominator_ != Sprite::scale_denominator_)) {
        Sprite::scaling_ratio_ = (float)Sprite::scale_numerator_ / Sprite::scale_denominator_;
        if (Sprite::scaling_ratio_ > 4.0) {
            destination->free_data(1);
            return 0;
        }
        fill_scaling_table();
        Sprite::cached_scale_numerator_ = Sprite::scale_numerator_;
        Sprite::cached_scale_denominator_ = Sprite::scale_denominator_;
    }
    SpriteRasterColorIndex = (unsigned char)color;
    SpriteRasterSrcRowBytes = iSpriteWidth2_;
    SpriteRasterDestinationRowPitch = destination->stride_;
    source = pcBits_;
    if (Sprite::scale_numerator_ == Sprite::scale_denominator_) {
        h = iSpriteHeight_;
        w = iSpriteWidth_;
        start_y = y + iTopOffset_;
        start_x = x + iLeftOffset_;
        rc_clip.left = start_x;
        rc_clip.top = start_y;
        rc_clip.right = start_x + w;
        rc_clip.bottom = start_y + h;
        original = rc_clip;
        if (!IntersectRect(&rc_clip, &rc_clip, &destination->rect1_)) {
            destination->free_data(1);
            return 0;
        }
        // Deliberate original asymmetry: the clipped top skip uses the
        // logical width, while later rows advance by the pitch.
        source = pcBits_ + (rc_clip.left - original.left)
            + (rc_clip.top - original.top) * iSpriteWidth_;
        dest_ptr = (unsigned char *)destination->locked_bits_ + rc_clip.left
            + rc_clip.top * SpriteRasterDestinationRowPitch;
        SpriteRasterOutputRowCount = rect_height(&rc_clip);
        SpriteRasterDestinationWidth = rect_width(&rc_clip);
        SpriteRasterWholeGroups = SpriteRasterDestinationWidth >> 2;
        SpriteRasterSrcRowTail = SpriteRasterSrcRowBytes - SpriteRasterDestinationWidth;
        SpriteRasterDestinationRowSkip = SpriteRasterDestinationRowPitch - SpriteRasterDestinationWidth;
        // Hand-written assembly: computed `lea edx, label` / `jmp edx` entry
        // into an unrolled four-pixel keyed fill.
        #include "sprite_mono_plain.inc"
    } else {
        scaled_height = (int)(iSpriteHeight_ * Sprite::scaling_ratio_);
        scaled_cx = (int)(iSpriteWidth_ * Sprite::scaling_ratio_);
        s_top = (int)(y + iTopOffset_ * Sprite::scaling_ratio_);
        sc_left = (int)(x + iLeftOffset_ * Sprite::scaling_ratio_);
        rc_clip.left = sc_left;
        rc_clip.top = s_top;
        rc_clip.right = sc_left + scaled_cx;
        rc_clip.bottom = s_top + scaled_height;
        original = rc_clip;
        if (!IntersectRect(&rc_clip, &rc_clip, &destination->rect1_)) {
            destination->free_data(1);
            return 0;
        }
        rc_clip = original;
        dest_ptr = (unsigned char *)destination->locked_bits_ + rc_clip.left
            + rc_clip.top * SpriteRasterDestinationRowPitch;
        SpriteRasterDestinationRowPitch = destination->stride_;
        if (Sprite::scale_numerator_ < Sprite::scale_denominator_) {
            if (rect_width(&original) < Sprite::minimum_scaled_width_
                || rect_height(&original) < Sprite::minimum_scaled_height_) {
                destination->free_data(1);
                return 0;
            }
            IntersectRect(&rc_clip, &original, &destination->rect1_);
            SpriteRasterColumnCursor = get_clipped_x_table_shrink(&original, &rc_clip,
                &dest_col_ofs, &source_col, &SpriteRasterDestinationWidth,
                &SpriteRasterSourceColumns);
            if (SpriteRasterColumnCursor == 0) {
                destination->free_data(1);
                return 0;
            }
            SpriteRasterYStepsCursor = get_clipped_y_table_shrink(&original, &rc_clip,
                &dest_y, &source_y, &SpriteRasterOutputRowCount,
                &SpriteRasterSourceHeight);
            if (SpriteRasterYStepsCursor == 0) {
                destination->free_data(1);
                return 0;
            }
            SpriteRasterWholeGroups = SpriteRasterDestinationWidth >> 2;
            SpriteRasterDestinationRowSkip = SpriteRasterDestinationRowPitch - SpriteRasterDestinationWidth;
            SpriteRasterSrcRowTail = SpriteRasterSrcRowBytes - SpriteRasterSourceColumns;
            dest_ptr += dest_col_ofs + SpriteRasterDestinationRowPitch * dest_y;
            // Hand-written assembly: one-operand MUL row offset and computed
            // `jmp ebx` entry into an X-table stepped keyed fill.
            #include "sprite_mono_shrink.inc"
        } else {
            IntersectRect(&rc_clip, &original, &destination->rect1_);
            SpriteRasterColumnCursor = get_clipped_x_table_expand(&original, &rc_clip,
                &source_col, &dest_col_ofs, &SpriteRasterSourceColumns,
                &SpriteRasterDestinationWidth);
            if (SpriteRasterColumnCursor == 0) {
                destination->free_data(1);
                return 0;
            }
            SpriteRasterYStepsCursor = get_clipped_y_table_expand(&original, &rc_clip,
                &source_y, &dest_y, &SpriteRasterSourceHeight,
                &SpriteRasterOutputRowCount);
            if (SpriteRasterYStepsCursor == 0) {
                destination->free_data(1);
                return 0;
            }
            dest_ptr += dest_col_ofs + SpriteRasterDestinationRowPitch * dest_y;
            SpriteRasterDestinationRowSkip = SpriteRasterDestinationRowPitch - SpriteRasterDestinationWidth;
            SpriteRasterWholeGroups = SpriteRasterSourceColumns >> 2;
            SpriteRasterTailCount = SpriteRasterSourceColumns - (SpriteRasterWholeGroups << 2);
            SpriteRasterSrcRowTail = SpriteRasterSrcRowBytes - SpriteRasterSourceColumns;
            // Hand-written assembly: 16-bit PUSHF/POPF around CLD, EBP as the
            // row counter, and replicated expansion rows.
            #include "sprite_mono_grow.inc"
        }
    }
    destination->free_data(1);
    return 0;
}

/*
Purpose: Legacy stub; the original body returns 0 without reading its
         arguments.
// ORIGINAL: 0x005E4ADA ?UNK1@Sprite@@QAEHHHHHHHH@Z 0x005E4ADA-0x005E4ADF BYTE_EXACT
// symbol    ?draw_noop@Sprite@@QAEHPAVBuffer@@HHHHHH@Z
// size      5 bytes
// prototype int (__thiscall ?UNK1@Sprite@@QAEHHHHHHHH@Z)(Sprite* this, int, int, int, int, int, int, int)
// callers   1   call targets   0
// kind      game
// flags     hidden;sp_ready;purged_ok
// calls     (none)
Status: Complete
*/
int Sprite::draw_noop(Buffer *, int, int, int, int, int, int) {
    return 0;
}

/*
Purpose: Legacy stub; the original body returns 0 without reading its
         arguments.
// ORIGINAL: 0x005E4AEA ?UNK2@Sprite@@QAEHHHHHH@Z 0x005E4AEA-0x005E4AEF BYTE_EXACT
// symbol    ?draw_noop@Sprite@@QAEHPAVBuffer@@HHHH@Z
// size      5 bytes
// prototype int (__thiscall ?UNK2@Sprite@@QAEHHHHHH@Z)(Sprite* this, int, int, int, int, int)
// callers   1   call targets   0
// kind      game
// flags     hidden;sp_ready;purged_ok
// calls     (none)
Status: Complete
*/
int Sprite::draw_noop(Buffer *, int, int, int, int) {
    return 0;
}

/*
Purpose: Draw with a temporary scale and a destination remap table.
// ORIGINAL: 0x005E4AFA ?draw@Sprite@@QAEHPAUBuffer@@HHHHHH@Z 0x005E4AFA-0x005E4B4A FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"reason":"The seven-argument seed is a scale-substitution wrapper around the already source-owned table-remapping Sprite::draw overload; its final catalogued int is a pointer to the remap table.","evidence":["Original 0x005E4AFA-0x005E4B4A saves the dwords at 0x00696D18/1C, substitutes numerator/denominator, calls 0x005E9D44 and restores in reverse order.","src/sprite.cpp owns 0x005E9D44 and binds both scale globals; git:2aca2e3f:src/recovered/units/005e4afa.cpp retains the historical exact seed."]}
// symbol    ?draw@Sprite@@QAEHPAVBuffer@@HHHHHPAE@Z
*/
int Sprite::draw(Buffer *destination, int transparent, int x, int y,
                 int numerator, int denominator, unsigned char *table) {
    const int saved_numerator = Sprite::scale_numerator_;
    const int saved_denominator = Sprite::scale_denominator_;
    set_global_scale(numerator, denominator);
    const int result = draw(destination, transparent, x, y, table);
    set_global_scale(saved_numerator, saved_denominator);
    return result;
}

/*
Purpose: Draw the sprite with a temporarily substituted uniform scale ratio.
// ORIGINAL: 0x005E4B4A ?draw@Sprite@@QAEHPAUBuffer@@HHHHH@Z 0x005E4B4A-0x005E4B95 BYTE_EXACT
// symbol    ?draw@Sprite@@QAEHPAVBuffer@@HHHHH@Z
// size      75 bytes
// prototype int (__thiscall ?draw@Sprite@@QAEHPAUBuffer@@HHHHH@Z)(Sprite* this, Buffer*, int, int, int, int, int)
// callers   48   call targets   1
// kind      game
// flags     hidden;sp_ready;purged_ok
// calls     0x005E4B9A
Return Value: Whatever the four-argument overload returns
Status: Complete with a temporary dependency on the four-argument overload
*/
int Sprite::draw(Buffer *buffer, int a, int b, int c, int x, int y) {
    // The ratio is swapped for the duration of the call and restored in the
    // reverse order the legacy body uses.
    const int saved_numerator = scale_numerator_;
    const int saved_denominator = scale_denominator_;
    set_global_scale(x, y);
    const int result = draw(buffer, a, b, c);
    set_global_scale(saved_numerator, saved_denominator);
    return result;
}

// ORIGINAL: 0x005E4B9A ?draw@Sprite@@QAEHPAUBuffer@@HHH@Z 0x005E4B9A-0x005E5833 BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned worker loads file-backed sprites through Buffer9B6080, otherwise uses real destination lock/clip/pitch and the scale-table helpers. Initial top clipping uses pitch. Each expanded source byte is sampled once and replicated in the original per-source-pixel row order.", "Existing seed identity and extent retained against the pinned original; catalogue class/return spellings are provenance, not a substitute for emitted symbol facts or fresh measurements."], "reason": "Replace the original-address Sprite draw forwarder with genuine clipped transparent pixel copying."}
// symbol    ?draw@Sprite@@QAEHPAVBuffer@@HHH@Z
int Sprite::draw(Buffer *destination, int transparent, int x, int y) {
    int result;
    int source_y;
    int source_col;
    RECT rc_clip;
    int dest_col_ofs;
    unsigned char *dest_ptr;
    RECT original;
    int start_x;
    char *pcx_name;
    unsigned char *source;
    int dest_y;
    int start_y;
    int w;
    int scaled_height;
    int scaled_cx;
    int s_top;
    int sc_left;
    int h;
    if (ppszFileName_ != 0) {
        pcx_name = ppszFileName_;
        result = PcxWork.load_pcx(pcx_name, 0, 10, 236);
        if (result != 0) {
            return result;
        }
        result = PcxWork.draw(destination, transparent, x, y,
                               scale_numerator_, scale_denominator_);
        PcxWork.close();
        return result;
    }
    if (pcBits_ == 0 || destination == 0 || destination->get_data() == 0) {
        return 3;
    }
    if (scale_numerator_ != scale_denominator_
        && (cached_scale_numerator_ != scale_numerator_
            || cached_scale_denominator_ != scale_denominator_)) {
        scaling_ratio_ = (float)scale_numerator_ / scale_denominator_;
        if (scaling_ratio_ > 4.0) {
            destination->free_data(1);
            return 0;
        }
        fill_scaling_table();
        cached_scale_numerator_ = scale_numerator_;
        cached_scale_denominator_ = scale_denominator_;
    }
    transparent = (unsigned char)transparent;
    SpriteRasterSrcRowBytes = iSpriteWidth2_;
    SpriteRasterDestinationRowPitch = destination->stride_;
    source = pcBits_;
    if (scale_numerator_ == scale_denominator_) {
        h = iSpriteHeight_;
        w = iSpriteWidth_;
        start_y = y + iTopOffset_;
        start_x = x + iLeftOffset_;
        rc_clip.left = start_x;
        rc_clip.top = start_y;
        rc_clip.right = start_x + w;
        rc_clip.bottom = start_y + h;
        original = rc_clip;
        if (!IntersectRect(&rc_clip, &rc_clip, &destination->rect1_)) {
            destination->free_data(1);
            return 0;
        }
        source = pcBits_ + (rc_clip.left - original.left)
            + (rc_clip.top - original.top) * SpriteRasterSrcRowBytes;
        dest_ptr = (unsigned char *)destination->locked_bits_ + rc_clip.left
            + rc_clip.top * SpriteRasterDestinationRowPitch;
        SpriteRasterOutputRowCount = rect_height(&rc_clip);
        SpriteRasterDestinationWidth = rect_width(&rc_clip);
        SpriteRasterWholeGroups = SpriteRasterDestinationWidth >> 2;
        SpriteRasterSrcRowTail = SpriteRasterSrcRowBytes - SpriteRasterDestinationWidth;
        SpriteRasterDestinationRowSkip = SpriteRasterDestinationRowPitch - SpriteRasterDestinationWidth;
        // Hand-written assembly: computed `lea edx, label` / `jmp edx` entry
        // into an unrolled four-pixel keyed fill.
        #include "sprite_draw_plain.inc"
    } else {
        scaled_height = iSpriteHeight_ * scaling_ratio_;
        scaled_cx = iSpriteWidth_ * scaling_ratio_;
        s_top = y + iTopOffset_ * scaling_ratio_;
        sc_left = x + iLeftOffset_ * scaling_ratio_;
        rc_clip.left = sc_left;
        rc_clip.top = s_top;
        rc_clip.right = sc_left + scaled_cx;
        rc_clip.bottom = s_top + scaled_height;
        original = rc_clip;
        if (!IntersectRect(&rc_clip, &rc_clip, &destination->rect1_)) {
            destination->free_data(1);
            return 0;
        }
        rc_clip = original;
        dest_ptr = (unsigned char *)destination->locked_bits_ + rc_clip.left
            + rc_clip.top * SpriteRasterDestinationRowPitch;
        SpriteRasterDestinationRowPitch = destination->stride_;
        if (scale_numerator_ < scale_denominator_) {
            if (rect_width(&original) < minimum_scaled_width_
                || rect_height(&original) < minimum_scaled_height_) {
                destination->free_data(1);
                return 0;
            }
            IntersectRect(&rc_clip, &original, &destination->rect1_);
            SpriteRasterColumnCursor = get_clipped_x_table_shrink(&original, &rc_clip,
                &dest_col_ofs, &source_col, &SpriteRasterDestinationWidth,
                &SpriteRasterSourceColumns);
            if (SpriteRasterColumnCursor == 0) {
                destination->free_data(1);
                return 0;
            }
            SpriteRasterYStepsCursor = get_clipped_y_table_shrink(&original, &rc_clip,
                &dest_y, &source_y, &SpriteRasterOutputRowCount,
                &SpriteRasterSourceHeight);
            if (SpriteRasterYStepsCursor == 0) {
                destination->free_data(1);
                return 0;
            }
            SpriteRasterWholeGroups = SpriteRasterDestinationWidth >> 2;
            SpriteRasterDestinationRowSkip = SpriteRasterDestinationRowPitch - SpriteRasterDestinationWidth;
            SpriteRasterSrcRowTail = SpriteRasterSrcRowBytes - SpriteRasterSourceColumns;
            dest_ptr += dest_col_ofs + SpriteRasterDestinationRowPitch * dest_y;
            // Hand-written assembly: one-operand MUL row offset and computed
            // `jmp ebx` entry into an X-table stepped keyed fill.
            #include "sprite_draw_shrink.inc"
        } else {
            IntersectRect(&rc_clip, &original, &destination->rect1_);
            SpriteRasterColumnCursor = get_clipped_x_table_expand(&original, &rc_clip,
                &source_col, &dest_col_ofs, &SpriteRasterSourceColumns,
                &SpriteRasterDestinationWidth);
            if (SpriteRasterColumnCursor == 0) {
                destination->free_data(1);
                return 0;
            }
            SpriteRasterYStepsCursor = get_clipped_y_table_expand(&original, &rc_clip,
                &source_y, &dest_y, &SpriteRasterSourceHeight,
                &SpriteRasterOutputRowCount);
            if (SpriteRasterYStepsCursor == 0) {
                destination->free_data(1);
                return 0;
            }
            dest_ptr += dest_col_ofs + SpriteRasterDestinationRowPitch * dest_y;
            SpriteRasterDestinationRowSkip = SpriteRasterDestinationRowPitch - SpriteRasterDestinationWidth;
            SpriteRasterWholeGroups = SpriteRasterSourceColumns >> 2;
            SpriteRasterTailCount = SpriteRasterSourceColumns - (SpriteRasterWholeGroups << 2);
            SpriteRasterSrcRowTail = SpriteRasterSrcRowBytes - SpriteRasterSourceColumns;
            // Hand-written assembly: 16-bit PUSHF/POPF around CLD, EBP as the
            // row counter, and replicated expansion rows.
            #include "sprite_draw_grow.inc"
        }
    }
    destination->free_data(1);
    return 0;
}

// ORIGINAL: 0x005E5833 ?draw_dest@Sprite@@QAEHPAUBuffer@@HHHPAE@Z 0x005E5833-0x005E6652 BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned worker tests transparency before source zero. Unit and shrink paths remap individual destination pixels for zero sources. Expansion5E6097/6268/63F3/6546 samples table[first destination] once per source pixel and replicates that cached color over its block. No file-backed load path exists in this worker.", "Existing seed identity and extent retained against the pinned original; catalogue class/return spellings are provenance, not a substitute for emitted symbol facts or fresh measurements."], "reason": "Replace the destination-remap Sprite forwarder with actual clipped pixel operations."}
// symbol    ?draw_dest@Sprite@@QAEHPAVBuffer@@HHHPAE@Z
int Sprite::draw_dest(Buffer *destination, int transparent, int x, int y,
                      unsigned char *table) {
    int source_y;
    int source_col;
    RECT rc_clip;
    int dest_col_ofs;
    unsigned char *dest_ptr;
    RECT original;
    int start_x;
    unsigned char *source;
    int dest_y;
    int start_y;
    int w;
    int scaled_height;
    int scaled_cx;
    int s_top;
    int sc_left;
    int h;
    if (pcBits_ == 0 || destination == 0 || destination->get_data() == 0) {
        return 3;
    }
    if (Sprite::scale_numerator_ != Sprite::scale_denominator_
        && (Sprite::cached_scale_numerator_ != Sprite::scale_numerator_
            || Sprite::cached_scale_denominator_ != Sprite::scale_denominator_)) {
        Sprite::scaling_ratio_ = (float)Sprite::scale_numerator_ / Sprite::scale_denominator_;
        if (Sprite::scaling_ratio_ > 4.0) {
            destination->free_data(1);
            return 0;
        }
        fill_scaling_table();
        Sprite::cached_scale_numerator_ = Sprite::scale_numerator_;
        Sprite::cached_scale_denominator_ = Sprite::scale_denominator_;
    }
    transparent = (unsigned char)transparent;
    SpriteRasterSrcRowBytes = iSpriteWidth2_;
    SpriteRasterDestinationRowPitch = destination->stride_;
    source = pcBits_;
    if (Sprite::scale_numerator_ == Sprite::scale_denominator_) {
        h = iSpriteHeight_;
        w = iSpriteWidth_;
        start_y = y + iTopOffset_;
        start_x = x + iLeftOffset_;
        rc_clip.left = start_x;
        rc_clip.top = start_y;
        rc_clip.right = start_x + w;
        rc_clip.bottom = start_y + h;
        original = rc_clip;
        if (!IntersectRect(&rc_clip, &rc_clip, &destination->rect1_)) {
            destination->free_data(1);
            return 0;
        }
        source = pcBits_ + (rc_clip.left - original.left)
            + (rc_clip.top - original.top) * SpriteRasterSrcRowBytes;
        dest_ptr = (unsigned char *)destination->locked_bits_ + rc_clip.left
            + rc_clip.top * SpriteRasterDestinationRowPitch;
        SpriteRasterOutputRowCount = rect_height(&rc_clip);
        SpriteRasterDestinationWidth = rect_width(&rc_clip);
        SpriteRasterWholeGroups = SpriteRasterDestinationWidth >> 2;
        SpriteRasterSrcRowTail = SpriteRasterSrcRowBytes - SpriteRasterDestinationWidth;
        SpriteRasterDestinationRowSkip = SpriteRasterDestinationRowPitch - SpriteRasterDestinationWidth;
        // Hand-written assembly: computed `lea edx, label` / `jmp edx` entry
        // into an unrolled four-pixel keyed fill.
        #include "sprite_dest_plain.inc"
    } else {
        scaled_height = (int)(iSpriteHeight_ * Sprite::scaling_ratio_);
        scaled_cx = (int)(iSpriteWidth_ * Sprite::scaling_ratio_);
        s_top = (int)(y + iTopOffset_ * Sprite::scaling_ratio_);
        sc_left = (int)(x + iLeftOffset_ * Sprite::scaling_ratio_);
        rc_clip.left = sc_left;
        rc_clip.top = s_top;
        rc_clip.right = sc_left + scaled_cx;
        rc_clip.bottom = s_top + scaled_height;
        original = rc_clip;
        if (!IntersectRect(&rc_clip, &rc_clip, &destination->rect1_)) {
            destination->free_data(1);
            return 0;
        }
        rc_clip = original;
        dest_ptr = (unsigned char *)destination->locked_bits_ + rc_clip.left
            + rc_clip.top * SpriteRasterDestinationRowPitch;
        SpriteRasterDestinationRowPitch = destination->stride_;
        if (Sprite::scale_numerator_ < Sprite::scale_denominator_) {
            if (rect_width(&original) < Sprite::minimum_scaled_width_
                || rect_height(&original) < Sprite::minimum_scaled_height_) {
                destination->free_data(1);
                return 0;
            }
            IntersectRect(&rc_clip, &original, &destination->rect1_);
            SpriteRasterColumnCursor = get_clipped_x_table_shrink(&original, &rc_clip,
                &dest_col_ofs, &source_col, &SpriteRasterDestinationWidth,
                &SpriteRasterSourceColumns);
            if (SpriteRasterColumnCursor == 0) {
                destination->free_data(1);
                return 0;
            }
            SpriteRasterYStepsCursor = get_clipped_y_table_shrink(&original, &rc_clip,
                &dest_y, &source_y, &SpriteRasterOutputRowCount,
                &SpriteRasterSourceHeight);
            if (SpriteRasterYStepsCursor == 0) {
                destination->free_data(1);
                return 0;
            }
            SpriteRasterWholeGroups = SpriteRasterDestinationWidth >> 2;
            SpriteRasterDestinationRowSkip = SpriteRasterDestinationRowPitch - SpriteRasterDestinationWidth;
            SpriteRasterSrcRowTail = SpriteRasterSrcRowBytes - SpriteRasterSourceColumns;
            dest_ptr += dest_col_ofs + SpriteRasterDestinationRowPitch * dest_y;
            // Hand-written assembly: one-operand MUL row offset and computed
            // `jmp ebx` entry into an X-table stepped keyed fill.
            #include "sprite_dest_shrink.inc"
        } else {
            IntersectRect(&rc_clip, &original, &destination->rect1_);
            SpriteRasterColumnCursor = get_clipped_x_table_expand(&original, &rc_clip,
                &source_col, &dest_col_ofs, &SpriteRasterSourceColumns,
                &SpriteRasterDestinationWidth);
            if (SpriteRasterColumnCursor == 0) {
                destination->free_data(1);
                return 0;
            }
            SpriteRasterYStepsCursor = get_clipped_y_table_expand(&original, &rc_clip,
                &source_y, &dest_y, &SpriteRasterSourceHeight,
                &SpriteRasterOutputRowCount);
            if (SpriteRasterYStepsCursor == 0) {
                destination->free_data(1);
                return 0;
            }
            dest_ptr += dest_col_ofs + SpriteRasterDestinationRowPitch * dest_y;
            SpriteRasterDestinationRowSkip = SpriteRasterDestinationRowPitch - SpriteRasterDestinationWidth;
            SpriteRasterWholeGroups = SpriteRasterSourceColumns >> 2;
            SpriteRasterTailCount = SpriteRasterSourceColumns - (SpriteRasterWholeGroups << 2);
            SpriteRasterSrcRowTail = SpriteRasterSrcRowBytes - SpriteRasterSourceColumns;
            SpriteRasterRemapTable.single = table;
            // Hand-written assembly: 16-bit PUSHF/POPF around CLD, EBP as the
            // row counter, and replicated expansion rows.
            #include "sprite_dest_grow.inc"
        }
    }
    destination->free_data(1);
    return 0;
}

/*
Purpose: Draw into a destination buffer with scale ratio x/y for this call, then
         restoring what was there. The five-argument overload does the work.
// ORIGINAL: 0x005E6652 ?draw_dest@Sprite@@QAEHPAUBuffer@@HHHHHPAE@Z 0x005E6652-0x005E66A2 BYTE_EXACT
// symbol    ?draw_dest@Sprite@@QAEHPAVBuffer@@HHHHHPAE@Z
// size      80 bytes
// prototype int (__thiscall ?draw_dest@Sprite@@QAEHPAUBuffer@@HHHHHPAE@Z)(Sprite* this, Buffer*, int, int, int, int, int, unsigned int8*)
// callers   1   call targets   1
// kind      game
// flags     hidden;sp_ready;purged_ok
// calls     0x005E5833
Status: Complete
*/
int Sprite::draw_dest(Buffer *buffer, int a, int b, int c, int x, int y,
                      unsigned char *bits) {
    const int saved_numerator = Sprite::scale_numerator_;
    const int saved_denominator = Sprite::scale_denominator_;
    set_global_scale(x, y);
    const int result = draw_dest(buffer, a, b, c, bits);
    set_global_scale(saved_numerator, saved_denominator);
    return result;
}

// ORIGINAL: 0x005E66A2 ?draw_dest_unk1@Sprite@@QAEHPAUBuffer@@HHPAE@Z 0x005E66A2-0x005E73CC BYTE_EXACT
// draw_dest's sibling with no transparency key of its own: the stencil is
// `source byte == 0 -> destination = table[destination]` (cmp byte ptr [esi],0
// at 0x005E68F1/0x005E6C29), so borrowed, keyed and zero destinations all
// remap wherever the source is zero. Everything else is the draw_dest family
// skeleton: the same scale preamble (the one float32 publication at 0x005E66FC,
// the 4.0 ceiling over the qword at 0x0066FDC8), source pitch for the initial
// 1:1 top clip, shrink/expand table helpers, and the final free_data.
// symbol    ?draw_dest_unk1@Sprite@@QAEHPAVBuffer@@HHPAE@Z
int Sprite::draw_dest_unk1(Buffer *destination, int x, int y,
                           unsigned char *table) {
    int source_y;
    int source_col;
    RECT rc_clip;
    int dest_col_ofs;
    unsigned char *dest_ptr;
    RECT original;
    int start_x;
    unsigned char *source;
    int dest_y;
    int start_y;
    int w;
    int scaled_height;
    int scaled_cx;
    int s_top;
    int sc_left;
    int h;
    if (pcBits_ == 0 || destination == 0 || destination->get_data() == 0) {
        return 3;
    }
    if (Sprite::scale_numerator_ != Sprite::scale_denominator_
        && (Sprite::cached_scale_numerator_ != Sprite::scale_numerator_
            || Sprite::cached_scale_denominator_ != Sprite::scale_denominator_)) {
        Sprite::scaling_ratio_ = (float)Sprite::scale_numerator_ / Sprite::scale_denominator_;
        if (Sprite::scaling_ratio_ > 4.0) {
            destination->free_data(1);
            return 0;
        }
        fill_scaling_table();
        Sprite::cached_scale_numerator_ = Sprite::scale_numerator_;
        Sprite::cached_scale_denominator_ = Sprite::scale_denominator_;
    }
    SpriteRasterSrcRowBytes = iSpriteWidth2_;
    SpriteRasterDestinationRowPitch = destination->stride_;
    source = pcBits_;
    if (Sprite::scale_numerator_ == Sprite::scale_denominator_) {
        h = iSpriteHeight_;
        w = iSpriteWidth_;
        start_y = y + iTopOffset_;
        start_x = x + iLeftOffset_;
        rc_clip.left = start_x;
        rc_clip.top = start_y;
        rc_clip.right = start_x + w;
        rc_clip.bottom = start_y + h;
        original = rc_clip;
        if (!IntersectRect(&rc_clip, &rc_clip, &destination->rect1_)) {
            destination->free_data(1);
            return 0;
        }
        source = pcBits_ + (rc_clip.left - original.left)
            + (rc_clip.top - original.top) * SpriteRasterSrcRowBytes;
        dest_ptr = (unsigned char *)destination->locked_bits_ + rc_clip.left
            + rc_clip.top * SpriteRasterDestinationRowPitch;
        SpriteRasterOutputRowCount = rect_height(&rc_clip);
        SpriteRasterDestinationWidth = rect_width(&rc_clip);
        SpriteRasterWholeGroups = SpriteRasterDestinationWidth >> 2;
        SpriteRasterSrcRowTail = SpriteRasterSrcRowBytes - SpriteRasterDestinationWidth;
        SpriteRasterDestinationRowSkip = SpriteRasterDestinationRowPitch - SpriteRasterDestinationWidth;
        // Hand-written assembly: computed `lea edx, label` / `jmp edx` entry
        // into an unrolled four-pixel keyed fill.
        #include "sprite_dest_unk1_plain.inc"
    } else {
        scaled_height = (int)(iSpriteHeight_ * Sprite::scaling_ratio_);
        scaled_cx = (int)(iSpriteWidth_ * Sprite::scaling_ratio_);
        s_top = (int)(y + iTopOffset_ * Sprite::scaling_ratio_);
        sc_left = (int)(x + iLeftOffset_ * Sprite::scaling_ratio_);
        rc_clip.left = sc_left;
        rc_clip.top = s_top;
        rc_clip.right = sc_left + scaled_cx;
        rc_clip.bottom = s_top + scaled_height;
        original = rc_clip;
        if (!IntersectRect(&rc_clip, &rc_clip, &destination->rect1_)) {
            destination->free_data(1);
            return 0;
        }
        rc_clip = original;
        dest_ptr = (unsigned char *)destination->locked_bits_ + rc_clip.left
            + rc_clip.top * SpriteRasterDestinationRowPitch;
        SpriteRasterDestinationRowPitch = destination->stride_;
        if (Sprite::scale_numerator_ < Sprite::scale_denominator_) {
            if (rect_width(&original) < Sprite::minimum_scaled_width_
                || rect_height(&original) < Sprite::minimum_scaled_height_) {
                destination->free_data(1);
                return 0;
            }
            IntersectRect(&rc_clip, &original, &destination->rect1_);
            SpriteRasterColumnCursor = get_clipped_x_table_shrink(&original, &rc_clip,
                &dest_col_ofs, &source_col, &SpriteRasterDestinationWidth,
                &SpriteRasterSourceColumns);
            if (SpriteRasterColumnCursor == 0) {
                destination->free_data(1);
                return 0;
            }
            SpriteRasterYStepsCursor = get_clipped_y_table_shrink(&original, &rc_clip,
                &dest_y, &source_y, &SpriteRasterOutputRowCount,
                &SpriteRasterSourceHeight);
            if (SpriteRasterYStepsCursor == 0) {
                destination->free_data(1);
                return 0;
            }
            SpriteRasterWholeGroups = SpriteRasterDestinationWidth >> 2;
            SpriteRasterDestinationRowSkip = SpriteRasterDestinationRowPitch - SpriteRasterDestinationWidth;
            SpriteRasterSrcRowTail = SpriteRasterSrcRowBytes - SpriteRasterSourceColumns;
            dest_ptr += dest_col_ofs + SpriteRasterDestinationRowPitch * dest_y;
            // Hand-written assembly: one-operand MUL row offset and computed
            // `jmp ebx` entry into an X-table stepped keyed fill.
            #include "sprite_dest_unk1_shrink.inc"
        } else {
            IntersectRect(&rc_clip, &original, &destination->rect1_);
            SpriteRasterColumnCursor = get_clipped_x_table_expand(&original, &rc_clip,
                &source_col, &dest_col_ofs, &SpriteRasterSourceColumns,
                &SpriteRasterDestinationWidth);
            if (SpriteRasterColumnCursor == 0) {
                destination->free_data(1);
                return 0;
            }
            SpriteRasterYStepsCursor = get_clipped_y_table_expand(&original, &rc_clip,
                &source_y, &dest_y, &SpriteRasterSourceHeight,
                &SpriteRasterOutputRowCount);
            if (SpriteRasterYStepsCursor == 0) {
                destination->free_data(1);
                return 0;
            }
            dest_ptr += dest_col_ofs + SpriteRasterDestinationRowPitch * dest_y;
            SpriteRasterDestinationRowSkip = SpriteRasterDestinationRowPitch - SpriteRasterDestinationWidth;
            SpriteRasterWholeGroups = SpriteRasterSourceColumns >> 2;
            SpriteRasterTailCount = SpriteRasterSourceColumns - (SpriteRasterWholeGroups << 2);
            SpriteRasterSrcRowTail = SpriteRasterSrcRowBytes - SpriteRasterSourceColumns;
            SpriteRasterRemapTable.single = table;
            // Hand-written assembly: 16-bit PUSHF/POPF around CLD, EBP as the
            // row counter, and replicated expansion rows.
            #include "sprite_dest_unk1_grow.inc"
        }
    }
    destination->free_data(1);
    return 0;
}

// ORIGINAL: 0x005E73CC ?draw_dest_unk1@Sprite@@QAEHPAVBuffer@@HHHHPAE@Z 0x005E73CC-0x005E741C BYTE_EXACT
// The wider draw overloads' scale substitution: saves 696D18/696D1C, installs
// the last two int arguments, calls the four-argument worker and restores
// denominator then numerator (5E73CC..5E741B). The BYTE_EXACT above was
// banked by `recover record` from the tree-style body as landed (fresh
// measure 2026-09-26, 22/22 instructions) with the seed's historical bytes
// intact; the seed then left with this sub-batch like its siblings.
// symbol    ?draw_dest_unk1@Sprite@@QAEHPAVBuffer@@HHHHPAE@Z
int Sprite::draw_dest_unk1(Buffer *destination, int x, int y, int numerator,
                           int denominator, unsigned char *table) {
    const int saved_numerator = Sprite::scale_numerator_;
    const int saved_denominator = Sprite::scale_denominator_;
    set_global_scale(numerator, denominator);
    const int result = draw_dest_unk1(destination, x, y, table);
    set_global_scale(saved_numerator, saved_denominator);
    return result;
}

// ORIGINAL: 0x005E741C ?draw_dest_source@Sprite@@QAEHPAUBuffer@@HHHPAE@Z 0x005E741C-0x005E811C BYTE_EXACT
// The name is the archive's, not the image's: the worker REMAPS DESTINATIONS.
// Where a source byte is not the transparency key the destination pixel goes
// through the table (`mov bl,[edi]; mov bl,[ebp+ebx]` at 0x005E7672/0x005E79A2
// /0x005E7C07) - unlike draw_dest there is no `source == 0` fallback writing
// the source through, and unlike draw_dest_unk1 the key byte is live. Seven-
// argument 0x005E811C forwards here after substituting its scale pair.
// symbol    ?draw_dest_source@Sprite@@QAEHPAVBuffer@@HHHPAE@Z
int Sprite::draw_dest_source(Buffer *destination, int transparent, int x, int y,
                             unsigned char *table) {
    int source_y;
    int source_col;
    RECT rc_clip;
    int dest_col_ofs;
    unsigned char *dest_ptr;
    RECT original;
    int start_x;
    unsigned char *source;
    int dest_y;
    int start_y;
    int w;
    int scaled_height;
    int scaled_cx;
    int s_top;
    int sc_left;
    int h;
    if (pcBits_ == 0 || destination == 0 || destination->get_data() == 0) {
        return 3;
    }
    if (Sprite::scale_numerator_ != Sprite::scale_denominator_
        && (Sprite::cached_scale_numerator_ != Sprite::scale_numerator_
            || Sprite::cached_scale_denominator_ != Sprite::scale_denominator_)) {
        Sprite::scaling_ratio_ = (float)Sprite::scale_numerator_ / Sprite::scale_denominator_;
        if (Sprite::scaling_ratio_ > 4.0) {
            destination->free_data(1);
            return 0;
        }
        fill_scaling_table();
        Sprite::cached_scale_numerator_ = Sprite::scale_numerator_;
        Sprite::cached_scale_denominator_ = Sprite::scale_denominator_;
    }
    SpriteRasterSrcRowBytes = iSpriteWidth2_;
    SpriteRasterDestinationRowPitch = destination->stride_;
    source = pcBits_;
    if (Sprite::scale_numerator_ == Sprite::scale_denominator_) {
        h = iSpriteHeight_;
        w = iSpriteWidth_;
        start_y = y + iTopOffset_;
        start_x = x + iLeftOffset_;
        rc_clip.left = start_x;
        rc_clip.top = start_y;
        rc_clip.right = start_x + w;
        rc_clip.bottom = start_y + h;
        original = rc_clip;
        if (!IntersectRect(&rc_clip, &rc_clip, &destination->rect1_)) {
            destination->free_data(1);
            return 0;
        }
        source = pcBits_ + (rc_clip.left - original.left)
            + (rc_clip.top - original.top) * SpriteRasterSrcRowBytes;
        dest_ptr = (unsigned char *)destination->locked_bits_ + rc_clip.left
            + rc_clip.top * SpriteRasterDestinationRowPitch;
        SpriteRasterOutputRowCount = rect_height(&rc_clip);
        SpriteRasterDestinationWidth = rect_width(&rc_clip);
        SpriteRasterWholeGroups = SpriteRasterDestinationWidth >> 2;
        SpriteRasterSrcRowTail = SpriteRasterSrcRowBytes - SpriteRasterDestinationWidth;
        SpriteRasterDestinationRowSkip = SpriteRasterDestinationRowPitch - SpriteRasterDestinationWidth;
        // Hand-written assembly: computed `lea edx, label` / `jmp edx` entry
        // into an unrolled four-pixel keyed fill.
        #include "sprite_dest_source_plain.inc"
    } else {
        scaled_height = (int)(iSpriteHeight_ * Sprite::scaling_ratio_);
        scaled_cx = (int)(iSpriteWidth_ * Sprite::scaling_ratio_);
        s_top = (int)(y + iTopOffset_ * Sprite::scaling_ratio_);
        sc_left = (int)(x + iLeftOffset_ * Sprite::scaling_ratio_);
        rc_clip.left = sc_left;
        rc_clip.top = s_top;
        rc_clip.right = sc_left + scaled_cx;
        rc_clip.bottom = s_top + scaled_height;
        original = rc_clip;
        if (!IntersectRect(&rc_clip, &rc_clip, &destination->rect1_)) {
            destination->free_data(1);
            return 0;
        }
        rc_clip = original;
        dest_ptr = (unsigned char *)destination->locked_bits_ + rc_clip.left
            + rc_clip.top * SpriteRasterDestinationRowPitch;
        SpriteRasterDestinationRowPitch = destination->stride_;
        if (Sprite::scale_numerator_ < Sprite::scale_denominator_) {
            if (rect_width(&original) < Sprite::minimum_scaled_width_
                || rect_height(&original) < Sprite::minimum_scaled_height_) {
                destination->free_data(1);
                return 0;
            }
            IntersectRect(&rc_clip, &original, &destination->rect1_);
            SpriteRasterColumnCursor = get_clipped_x_table_shrink(&original, &rc_clip,
                &dest_col_ofs, &source_col, &SpriteRasterDestinationWidth,
                &SpriteRasterSourceColumns);
            if (SpriteRasterColumnCursor == 0) {
                destination->free_data(1);
                return 0;
            }
            SpriteRasterYStepsCursor = get_clipped_y_table_shrink(&original, &rc_clip,
                &dest_y, &source_y, &SpriteRasterOutputRowCount,
                &SpriteRasterSourceHeight);
            if (SpriteRasterYStepsCursor == 0) {
                destination->free_data(1);
                return 0;
            }
            SpriteRasterWholeGroups = SpriteRasterDestinationWidth >> 2;
            SpriteRasterDestinationRowSkip = SpriteRasterDestinationRowPitch - SpriteRasterDestinationWidth;
            SpriteRasterSrcRowTail = SpriteRasterSrcRowBytes - SpriteRasterSourceColumns;
            dest_ptr += dest_col_ofs + SpriteRasterDestinationRowPitch * dest_y;
            // Hand-written assembly: one-operand MUL row offset and computed
            // `jmp ebx` entry into an X-table stepped keyed fill.
            #include "sprite_dest_source_shrink.inc"
        } else {
            IntersectRect(&rc_clip, &original, &destination->rect1_);
            SpriteRasterColumnCursor = get_clipped_x_table_expand(&original, &rc_clip,
                &source_col, &dest_col_ofs, &SpriteRasterSourceColumns,
                &SpriteRasterDestinationWidth);
            if (SpriteRasterColumnCursor == 0) {
                destination->free_data(1);
                return 0;
            }
            SpriteRasterYStepsCursor = get_clipped_y_table_expand(&original, &rc_clip,
                &source_y, &dest_y, &SpriteRasterSourceHeight,
                &SpriteRasterOutputRowCount);
            if (SpriteRasterYStepsCursor == 0) {
                destination->free_data(1);
                return 0;
            }
            dest_ptr += dest_col_ofs + SpriteRasterDestinationRowPitch * dest_y;
            SpriteRasterDestinationRowSkip = SpriteRasterDestinationRowPitch - SpriteRasterDestinationWidth;
            SpriteRasterWholeGroups = SpriteRasterSourceColumns >> 2;
            SpriteRasterTailCount = SpriteRasterSourceColumns - (SpriteRasterWholeGroups << 2);
            SpriteRasterSrcRowTail = SpriteRasterSrcRowBytes - SpriteRasterSourceColumns;
            SpriteRasterRemapTable.single = table;
            // Hand-written assembly: 16-bit PUSHF/POPF around CLD, EBP as the
            // row counter, and replicated expansion rows.
            #include "sprite_dest_source_grow.inc"
        }
    }
    destination->free_data(1);
    return 0;
}

/*
Purpose: Draw with destination-source remapping under a temporary scale.
// ORIGINAL: 0x005E811C ?draw_dest_source@Sprite@@QAEHPAUBuffer@@HHHHHPAE@Z 0x005E811C-0x005E816C FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"reason":"The seven-argument seed substitutes the scale pair around the already source-owned destination-source remapping overload.","evidence":["Original 0x005E811C-0x005E816C saves 0x00696D18/1C, calls the five-argument overload at 0x005E741C and restores the two globals in reverse order.","src/sprite.cpp owns the callee and typed scale globals; git:2aca2e3f:src/recovered/units/005e811c.cpp retains the historical exact seed."]}
// symbol    ?draw_dest_source@Sprite@@QAEHPAVBuffer@@HHHHHPAE@Z
*/
int Sprite::draw_dest_source(Buffer *destination, int transparent, int x, int y,
                             int numerator, int denominator,
                             unsigned char *table) {
    const int saved_numerator = Sprite::scale_numerator_;
    const int saved_denominator = Sprite::scale_denominator_;
    set_global_scale(numerator, denominator);
    const int result = draw_dest_source(destination, transparent, x, y, table);
    set_global_scale(saved_numerator, saved_denominator);
    return result;
}

/*
Purpose: Draw into a destination buffer through the unk2 worker with ratio x/y,
         substituting the pair into the class scale for the duration of
         the call. Byte for byte the same wrapper as draw_dest above.
// ORIGINAL: 0x005E816C ?draw_dest_unk2@Sprite@@QAEHPAUBuffer@@HHHHHPAE@Z 0x005E816C-0x005E81BC BYTE_EXACT
// symbol    ?draw_dest_unk2@Sprite@@QAEHPAVBuffer@@HHHHHPAE@Z
// size      80 bytes
// prototype int (__thiscall ?draw_dest_unk2@Sprite@@QAEHPAUBuffer@@HHHHHPAE@Z)(Sprite* this, Buffer*, int, int, int, int, int, unsigned int8*)
// callers   1   call targets   1
// kind      game
// flags     hidden;sp_ready;purged_ok
// calls     0x005E81BC
Status: Complete
*/
int Sprite::draw_dest_unk2(Buffer *buffer, int a, int b, int c, int x, int y,
                           unsigned char *bits) {
    const int saved_numerator = Sprite::scale_numerator_;
    const int saved_denominator = Sprite::scale_denominator_;
    set_global_scale(x, y);
    const int result = draw_dest_unk2(buffer, a, b, c, bits);
    set_global_scale(saved_numerator, saved_denominator);
    return result;
}

// ORIGINAL: 0x005E81BC ?draw_dest_unk2@Sprite@@QAEHPAUBuffer@@HHHPAE@Z 0x005E81BC-0x005E8FA5 FILE BYTE_EXACT
// symbol    ?draw_dest_unk2@Sprite@@QAEHPAVBuffer@@HHHPAE@Z
// Stencil remap: at unit scale, non-key/nonzero source pixels select table[dst].
// The shrink Duff walk instead selects table[src], with the original asymmetric
// zero test: lane zero maps nonzero, while the other three lanes map zero.
// A partial group enters at lane 4-(width%4); each row restarts that same lane.
// Expansion skips key/zero source pixels. Its one/two/three-row kernels map
// table[src], but the default four-row kernel samples table[first destination]
// once per source pixel and replicates that mapped value across its output run.
// The original saves/restores FLAGS around its unrolled assembly. Recovering
// that code generation and complete shared-scratch alias behavior remains
// matching debt; this C++ loop is not a claim of whole-span equivalence.
// TRIED (seed): two indirect back-edges (jmp edx @0x5E8420, jmp [0x9B3AC4]
//         @0x5E8766) are Duff's-device dispatch; rewritten as a
//         switch(remainder) on the loop-invariant state. The row-repeat count
//         loop @0x5E87F8-0x5E8817 (esi += stride, N-1 times from a y-table
//         byte) is a case Ghidra silently dropped; reconstructed from raw
//         bytes.
int Sprite::draw_dest_unk2(Buffer *destination, int transparent, int x, int y,
                           unsigned char *table) {
    int source_y;
    int source_col;
    RECT rc_clip;
    int dest_col_ofs;
    unsigned char *dest_ptr;
    RECT original;
    int start_x;
    unsigned char *source;
    int dest_y;
    int start_y;
    int w;
    int scaled_height;
    int scaled_cx;
    int s_top;
    int sc_left;
    int h;
    if (pcBits_ == 0 || destination == 0 || destination->get_data() == 0) {
        return 3;
    }
    if (Sprite::scale_numerator_ != Sprite::scale_denominator_
        && (Sprite::cached_scale_numerator_ != Sprite::scale_numerator_
            || Sprite::cached_scale_denominator_ != Sprite::scale_denominator_)) {
        Sprite::scaling_ratio_ = (float)Sprite::scale_numerator_ / Sprite::scale_denominator_;
        if (Sprite::scaling_ratio_ > 4.0) {
            destination->free_data(1);
            return 0;
        }
        fill_scaling_table();
        Sprite::cached_scale_numerator_ = Sprite::scale_numerator_;
        Sprite::cached_scale_denominator_ = Sprite::scale_denominator_;
    }
    transparent = (unsigned char)transparent;
    SpriteRasterSrcRowBytes = iSpriteWidth2_;
    SpriteRasterDestinationRowPitch = destination->stride_;
    source = pcBits_;
    if (Sprite::scale_numerator_ == Sprite::scale_denominator_) {
        h = iSpriteHeight_;
        w = iSpriteWidth_;
        start_y = y + iTopOffset_;
        start_x = x + iLeftOffset_;
        rc_clip.left = start_x;
        rc_clip.top = start_y;
        rc_clip.right = start_x + w;
        rc_clip.bottom = start_y + h;
        original = rc_clip;
        if (!IntersectRect(&rc_clip, &rc_clip, &destination->rect1_)) {
            destination->free_data(1);
            return 0;
        }
        source = pcBits_ + (rc_clip.left - original.left)
            + (rc_clip.top - original.top) * SpriteRasterSrcRowBytes;
        dest_ptr = (unsigned char *)destination->locked_bits_ + rc_clip.left
            + rc_clip.top * SpriteRasterDestinationRowPitch;
        SpriteRasterOutputRowCount = rect_height(&rc_clip);
        SpriteRasterDestinationWidth = rect_width(&rc_clip);
        SpriteRasterWholeGroups = SpriteRasterDestinationWidth >> 2;
        SpriteRasterSrcRowTail = SpriteRasterSrcRowBytes - SpriteRasterDestinationWidth;
        SpriteRasterDestinationRowSkip = SpriteRasterDestinationRowPitch - SpriteRasterDestinationWidth;
        // Hand-written assembly: computed `lea edx, label` / `jmp edx` entry
        // into an unrolled four-pixel keyed fill.
        #include "sprite_dest_unk2_plain.inc"
    } else {
        scaled_height = (int)(iSpriteHeight_ * Sprite::scaling_ratio_);
        scaled_cx = (int)(iSpriteWidth_ * Sprite::scaling_ratio_);
        s_top = (int)(y + iTopOffset_ * Sprite::scaling_ratio_);
        sc_left = (int)(x + iLeftOffset_ * Sprite::scaling_ratio_);
        rc_clip.left = sc_left;
        rc_clip.top = s_top;
        rc_clip.right = sc_left + scaled_cx;
        rc_clip.bottom = s_top + scaled_height;
        original = rc_clip;
        if (!IntersectRect(&rc_clip, &rc_clip, &destination->rect1_)) {
            destination->free_data(1);
            return 0;
        }
        rc_clip = original;
        dest_ptr = (unsigned char *)destination->locked_bits_ + rc_clip.left
            + rc_clip.top * SpriteRasterDestinationRowPitch;
        SpriteRasterDestinationRowPitch = destination->stride_;
        if (Sprite::scale_numerator_ < Sprite::scale_denominator_) {
            if (rect_width(&original) < Sprite::minimum_scaled_width_
                || rect_height(&original) < Sprite::minimum_scaled_height_) {
                destination->free_data(1);
                return 0;
            }
            IntersectRect(&rc_clip, &original, &destination->rect1_);
            SpriteRasterColumnCursor = get_clipped_x_table_shrink(&original, &rc_clip,
                &dest_col_ofs, &source_col, &SpriteRasterDestinationWidth,
                &SpriteRasterSourceColumns);
            if (SpriteRasterColumnCursor == 0) {
                destination->free_data(1);
                return 0;
            }
            SpriteRasterYStepsCursor = get_clipped_y_table_shrink(&original, &rc_clip,
                &dest_y, &source_y, &SpriteRasterOutputRowCount,
                &SpriteRasterSourceHeight);
            if (SpriteRasterYStepsCursor == 0) {
                destination->free_data(1);
                return 0;
            }
            SpriteRasterWholeGroups = SpriteRasterDestinationWidth >> 2;
            SpriteRasterDestinationRowSkip = SpriteRasterDestinationRowPitch - SpriteRasterDestinationWidth;
            SpriteRasterSrcRowTail = SpriteRasterSrcRowBytes - SpriteRasterSourceColumns;
            dest_ptr += dest_col_ofs + SpriteRasterDestinationRowPitch * dest_y;
            // Hand-written assembly: one-operand MUL row offset and computed
            // `jmp ebx` entry into an X-table stepped keyed fill.
            #include "sprite_dest_unk2_shrink.inc"
        } else {
            IntersectRect(&rc_clip, &original, &destination->rect1_);
            SpriteRasterColumnCursor = get_clipped_x_table_expand(&original, &rc_clip,
                &source_col, &dest_col_ofs, &SpriteRasterSourceColumns,
                &SpriteRasterDestinationWidth);
            if (SpriteRasterColumnCursor == 0) {
                destination->free_data(1);
                return 0;
            }
            SpriteRasterYStepsCursor = get_clipped_y_table_expand(&original, &rc_clip,
                &source_y, &dest_y, &SpriteRasterSourceHeight,
                &SpriteRasterOutputRowCount);
            if (SpriteRasterYStepsCursor == 0) {
                destination->free_data(1);
                return 0;
            }
            dest_ptr += dest_col_ofs + SpriteRasterDestinationRowPitch * dest_y;
            SpriteRasterDestinationRowSkip = SpriteRasterDestinationRowPitch - SpriteRasterDestinationWidth;
            SpriteRasterWholeGroups = SpriteRasterSourceColumns >> 2;
            SpriteRasterTailCount = SpriteRasterSourceColumns - (SpriteRasterWholeGroups << 2);
            SpriteRasterSrcRowTail = SpriteRasterSrcRowBytes - SpriteRasterSourceColumns;
            SpriteRasterRemapTable.single = table;
            // Hand-written assembly: 16-bit PUSHF/POPF around CLD, EBP as the
            // row counter, and replicated expansion rows.
            #include "sprite_dest_unk2_grow.inc"
        }
    }
    destination->free_data(1);
    return 0;
}

/*
Purpose: Draw into a destination buffer through the multi-table worker with
         ratio x/y, substituting the pair into the class scale for the
         duration of the call. Byte for byte the same wrapper as draw_dest
         above.
// ORIGINAL: 0x005E8FA5 ?draw_multi_table_dest@Sprite@@QAEHPAUBuffer@@HHHHHPAE@Z 0x005E8FA5-0x005E8FF5 BYTE_EXACT
// symbol    ?draw_multi_table_dest@Sprite@@QAEHPAVBuffer@@HHHHHPAY0BAA@E@Z
// size      80 bytes
// prototype int (__thiscall ?draw_multi_table_dest@Sprite@@QAEHPAUBuffer@@HHHHHPAE@Z)(Sprite* this, Buffer*, int, int, int, int, int, unsigned int8*)
// callers   1   call targets   1
// kind      game
// flags     hidden;sp_ready;purged_ok
// calls     0x005E8FF5
Status: Complete
*/
int Sprite::draw_multi_table_dest(Buffer *buffer, int a, int b, int c, int x,
                                  int y, ColorTable *bits) {
    const int saved_numerator = Sprite::scale_numerator_;
    const int saved_denominator = Sprite::scale_denominator_;
    set_global_scale(x, y);
    const int result = draw_multi_table_dest(buffer, a, b, c, bits);
    set_global_scale(saved_numerator, saved_denominator);
    return result;
}

// ORIGINAL: 0x005E8FF5 ?draw_multi_table_dest@Sprite@@QAEHPAUBuffer@@HHHPAE@Z 0x005E8FF5-0x005E9D44 FILE BYTE_EXACT
// symbol    ?draw_multi_table_dest@Sprite@@QAEHPAVBuffer@@HHHPAY0BAA@E@Z
// draw_dest's 16-bit-table sibling: every drawn destination pixel samples the
// 256-byte row selected by the source pixel at the destination pixel column,
// and the transparency key
// compares SIGNED (the image's `char` loads). The original's inner copy loop
// is a hand-unrolled Duff's device that computes its own re-entry address at
// runtime; this body keeps the guard clauses, the scale-ratio gate and the
// rect intersection and performs the same per-pixel operation with plain
// nested loops. The seed's scaled walkers dropped the y-table row repeats and
// the per-run replication; the family's verified walk (see draw_dest above)
// supplies both, and the disassembly at 0x005E929A..0x005E92AC (the seed's
// four re-entry labels) is the same sampler.
// TRIED (forwarder): the remaining specialized Sprite workers were reached
// through this forwarder until the body landed here beside its family.
// HAND-WRITTEN ASSEMBLY IN THE ORIGINAL: pushf/popf around the unrolled copy
// - semantic equivalence is the honest ceiling; the answer is not `__asm`.
int Sprite::draw_multi_table_dest(Buffer *destination, int transparent, int x,
                                  int y, ColorTable *multi_table) {
    int source_y;
    int source_col;
    RECT rc_clip;
    int dest_col_ofs;
    unsigned char *dest_ptr;
    RECT original;
    int start_x;
    unsigned char *source;
    int dest_y;
    int start_y;
    int w;
    int scaled_height;
    int scaled_cx;
    int s_top;
    int sc_left;
    int h;
    if (pcBits_ == 0 || destination == 0 || destination->get_data() == 0) {
        return 3;
    }
    if (Sprite::scale_numerator_ != Sprite::scale_denominator_
        && (Sprite::cached_scale_numerator_ != Sprite::scale_numerator_
            || Sprite::cached_scale_denominator_ != Sprite::scale_denominator_)) {
        Sprite::scaling_ratio_ = (float)Sprite::scale_numerator_ / Sprite::scale_denominator_;
        if (Sprite::scaling_ratio_ > 4.0) {
            destination->free_data(1);
            return 0;
        }
        fill_scaling_table();
        Sprite::cached_scale_numerator_ = Sprite::scale_numerator_;
        Sprite::cached_scale_denominator_ = Sprite::scale_denominator_;
    }
    transparent = (unsigned char)transparent;
    SpriteRasterSrcRowBytes = iSpriteWidth2_;
    SpriteRasterDestinationRowPitch = destination->stride_;
    source = pcBits_;
    if (Sprite::scale_numerator_ == Sprite::scale_denominator_) {
        h = iSpriteHeight_;
        w = iSpriteWidth_;
        start_y = y + iTopOffset_;
        start_x = x + iLeftOffset_;
        rc_clip.left = start_x;
        rc_clip.top = start_y;
        rc_clip.right = start_x + w;
        rc_clip.bottom = start_y + h;
        original = rc_clip;
        if (!IntersectRect(&rc_clip, &rc_clip, &destination->rect1_)) {
            destination->free_data(1);
            return 0;
        }
        source = pcBits_ + (rc_clip.left - original.left)
            + (rc_clip.top - original.top) * SpriteRasterSrcRowBytes;
        dest_ptr = (unsigned char *)destination->locked_bits_ + rc_clip.left
            + rc_clip.top * SpriteRasterDestinationRowPitch;
        SpriteRasterOutputRowCount = rect_height(&rc_clip);
        SpriteRasterDestinationWidth = rect_width(&rc_clip);
        SpriteRasterWholeGroups = SpriteRasterDestinationWidth >> 2;
        SpriteRasterSrcRowTail = SpriteRasterSrcRowBytes - SpriteRasterDestinationWidth;
        SpriteRasterDestinationRowSkip = SpriteRasterDestinationRowPitch - SpriteRasterDestinationWidth;
        // Hand-written assembly: computed `lea edx, label` / `jmp edx` entry
        // into an unrolled four-pixel keyed fill.
        #include "sprite_multi_table_dest_plain.inc"
    } else {
        scaled_height = (int)(iSpriteHeight_ * Sprite::scaling_ratio_);
        scaled_cx = (int)(iSpriteWidth_ * Sprite::scaling_ratio_);
        s_top = (int)(y + iTopOffset_ * Sprite::scaling_ratio_);
        sc_left = (int)(x + iLeftOffset_ * Sprite::scaling_ratio_);
        rc_clip.left = sc_left;
        rc_clip.top = s_top;
        rc_clip.right = sc_left + scaled_cx;
        rc_clip.bottom = s_top + scaled_height;
        original = rc_clip;
        if (!IntersectRect(&rc_clip, &rc_clip, &destination->rect1_)) {
            destination->free_data(1);
            return 0;
        }
        rc_clip = original;
        dest_ptr = (unsigned char *)destination->locked_bits_ + rc_clip.left
            + rc_clip.top * SpriteRasterDestinationRowPitch;
        SpriteRasterDestinationRowPitch = destination->stride_;
        if (Sprite::scale_numerator_ < Sprite::scale_denominator_) {
            if (rect_width(&original) < Sprite::minimum_scaled_width_
                || rect_height(&original) < Sprite::minimum_scaled_height_) {
                destination->free_data(1);
                return 0;
            }
            IntersectRect(&rc_clip, &original, &destination->rect1_);
            SpriteRasterColumnCursor = get_clipped_x_table_shrink(&original, &rc_clip,
                &dest_col_ofs, &source_col, &SpriteRasterDestinationWidth,
                &SpriteRasterSourceColumns);
            if (SpriteRasterColumnCursor == 0) {
                destination->free_data(1);
                return 0;
            }
            SpriteRasterYStepsCursor = get_clipped_y_table_shrink(&original, &rc_clip,
                &dest_y, &source_y, &SpriteRasterOutputRowCount,
                &SpriteRasterSourceHeight);
            if (SpriteRasterYStepsCursor == 0) {
                destination->free_data(1);
                return 0;
            }
            SpriteRasterWholeGroups = SpriteRasterDestinationWidth >> 2;
            SpriteRasterDestinationRowSkip = SpriteRasterDestinationRowPitch - SpriteRasterDestinationWidth;
            SpriteRasterSrcRowTail = SpriteRasterSrcRowBytes - SpriteRasterSourceColumns;
            dest_ptr += dest_col_ofs + SpriteRasterDestinationRowPitch * dest_y;
            // Hand-written assembly: one-operand MUL row offset and computed
            // `jmp ebx` entry into an X-table stepped keyed fill.
            #include "sprite_multi_table_dest_shrink.inc"
        } else {
            IntersectRect(&rc_clip, &original, &destination->rect1_);
            SpriteRasterColumnCursor = get_clipped_x_table_expand(&original, &rc_clip,
                &source_col, &dest_col_ofs, &SpriteRasterSourceColumns,
                &SpriteRasterDestinationWidth);
            if (SpriteRasterColumnCursor == 0) {
                destination->free_data(1);
                return 0;
            }
            SpriteRasterYStepsCursor = get_clipped_y_table_expand(&original, &rc_clip,
                &source_y, &dest_y, &SpriteRasterSourceHeight,
                &SpriteRasterOutputRowCount);
            if (SpriteRasterYStepsCursor == 0) {
                destination->free_data(1);
                return 0;
            }
            dest_ptr += dest_col_ofs + SpriteRasterDestinationRowPitch * dest_y;
            SpriteRasterDestinationRowSkip = SpriteRasterDestinationRowPitch - SpriteRasterDestinationWidth;
            SpriteRasterWholeGroups = SpriteRasterSourceColumns >> 2;
            SpriteRasterTailCount = SpriteRasterSourceColumns - (SpriteRasterWholeGroups << 2);
            SpriteRasterSrcRowTail = SpriteRasterSrcRowBytes - SpriteRasterSourceColumns;
            SpriteRasterRemapTable.multi = multi_table;
            // Hand-written assembly: 16-bit PUSHF/POPF around CLD, EBP as the
            // row counter, and replicated expansion rows.
            #include "sprite_multi_table_dest_grow.inc"
        }
    }
    destination->free_data(1);
    return 0;
}

// ORIGINAL: 0x005E9D44 ?draw@Sprite@@QAEHPAUBuffer@@HHHPAE@Z 0x005E9D44-0x005EAAFF BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Terrain loader calls4522AF/45238B select this five-argument worker. Unlike plain Sprite draw it has no filename-load branch. Unit/shrink compare the low-byte key then map every other source value, including zero; expansion also skips zero.", "Expansion consumes the low byte of each Y selector:1/2/3 repeats that many rows, all other values repeat4. Four-row lookups5EA54D/5EA5A0/5EA5F3/5EA646 alone read table[first destination pixel], while other modes read table[source]. Map once per source pixel before row-major replication, preserving live source/destination/table overlap.", "Unit clipping reloads pcBits afterward with the earlier pitch. Scaled clipping retains preclip source bits and post-first-clip destination bits; original-position base uses the old pitch, traversal the reloaded pitch. Retain shared float32 ratio/cache and genuine helper owners.", "This structured kernel assumes valid buffers/tables, positive bounded scaling and ordinary fitting geometry. Zero low-byte shrink steps have a pathological original wrap loop. Extreme x87 cancellation, altered FP environment and asynchronous aliases of historical assembly scratch are not established by the portable spelling. No original bug fix is authorized. Preserve the full seed in src/unrecovered/005e9d44.cpp."], "reason": "Recover the complete source-remap Sprite worker used by terrain-sheet conversion, using genuine members, clipped-table helpers and typed Buffer access."}
// symbol    ?draw@Sprite@@QAEHPAVBuffer@@HHHPAE@Z
int Sprite::draw(Buffer *destination, int transparent, int x, int y,
                 unsigned char *table) {
    int source_y;
    int source_col;
    RECT rc_clip;
    int dest_col_ofs;
    unsigned char *dest_ptr;
    RECT original;
    int start_x;
    unsigned char *source;
    int dest_y;
    int start_y;
    int w;
    int scaled_height;
    int scaled_cx;
    int s_top;
    int sc_left;
    int h;
    if (pcBits_ == 0 || destination == 0 || destination->get_data() == 0) {
        return 3;
    }
    if (Sprite::scale_numerator_ != Sprite::scale_denominator_
        && (Sprite::cached_scale_numerator_ != Sprite::scale_numerator_
            || Sprite::cached_scale_denominator_ != Sprite::scale_denominator_)) {
        Sprite::scaling_ratio_ = (float)Sprite::scale_numerator_ / Sprite::scale_denominator_;
        if (Sprite::scaling_ratio_ > 4.0) {
            destination->free_data(1);
            return 0;
        }
        fill_scaling_table();
        Sprite::cached_scale_numerator_ = Sprite::scale_numerator_;
        Sprite::cached_scale_denominator_ = Sprite::scale_denominator_;
    }
    transparent = (unsigned char)transparent;
    SpriteRasterSrcRowBytes = iSpriteWidth2_;
    SpriteRasterDestinationRowPitch = destination->stride_;
    source = pcBits_;
    if (Sprite::scale_numerator_ == Sprite::scale_denominator_) {
        h = iSpriteHeight_;
        w = iSpriteWidth_;
        start_y = y + iTopOffset_;
        start_x = x + iLeftOffset_;
        rc_clip.left = start_x;
        rc_clip.top = start_y;
        rc_clip.right = start_x + w;
        rc_clip.bottom = start_y + h;
        original = rc_clip;
        if (!IntersectRect(&rc_clip, &rc_clip, &destination->rect1_)) {
            destination->free_data(1);
            return 0;
        }
        source = pcBits_ + (rc_clip.left - original.left)
            + (rc_clip.top - original.top) * SpriteRasterSrcRowBytes;
        dest_ptr = (unsigned char *)destination->locked_bits_ + rc_clip.left
            + rc_clip.top * SpriteRasterDestinationRowPitch;
        SpriteRasterOutputRowCount = rect_height(&rc_clip);
        SpriteRasterDestinationWidth = rect_width(&rc_clip);
        SpriteRasterWholeGroups = SpriteRasterDestinationWidth >> 2;
        SpriteRasterSrcRowTail = SpriteRasterSrcRowBytes - SpriteRasterDestinationWidth;
        SpriteRasterDestinationRowSkip = SpriteRasterDestinationRowPitch - SpriteRasterDestinationWidth;
        // Hand-written assembly: computed `lea edx, label` / `jmp edx` entry
        // into an unrolled four-pixel keyed fill.
        #include "sprite_table_plain.inc"
    } else {
        scaled_height = (int)(iSpriteHeight_ * Sprite::scaling_ratio_);
        scaled_cx = (int)(iSpriteWidth_ * Sprite::scaling_ratio_);
        s_top = (int)(y + iTopOffset_ * Sprite::scaling_ratio_);
        sc_left = (int)(x + iLeftOffset_ * Sprite::scaling_ratio_);
        rc_clip.left = sc_left;
        rc_clip.top = s_top;
        rc_clip.right = sc_left + scaled_cx;
        rc_clip.bottom = s_top + scaled_height;
        original = rc_clip;
        if (!IntersectRect(&rc_clip, &rc_clip, &destination->rect1_)) {
            destination->free_data(1);
            return 0;
        }
        rc_clip = original;
        dest_ptr = (unsigned char *)destination->locked_bits_ + rc_clip.left
            + rc_clip.top * SpriteRasterDestinationRowPitch;
        SpriteRasterDestinationRowPitch = destination->stride_;
        if (Sprite::scale_numerator_ < Sprite::scale_denominator_) {
            if (rect_width(&original) < Sprite::minimum_scaled_width_
                || rect_height(&original) < Sprite::minimum_scaled_height_) {
                destination->free_data(1);
                return 0;
            }
            IntersectRect(&rc_clip, &original, &destination->rect1_);
            SpriteRasterColumnCursor = get_clipped_x_table_shrink(&original, &rc_clip,
                &dest_col_ofs, &source_col, &SpriteRasterDestinationWidth,
                &SpriteRasterSourceColumns);
            if (SpriteRasterColumnCursor == 0) {
                destination->free_data(1);
                return 0;
            }
            SpriteRasterYStepsCursor = get_clipped_y_table_shrink(&original, &rc_clip,
                &dest_y, &source_y, &SpriteRasterOutputRowCount,
                &SpriteRasterSourceHeight);
            if (SpriteRasterYStepsCursor == 0) {
                destination->free_data(1);
                return 0;
            }
            SpriteRasterWholeGroups = SpriteRasterDestinationWidth >> 2;
            SpriteRasterDestinationRowSkip = SpriteRasterDestinationRowPitch - SpriteRasterDestinationWidth;
            SpriteRasterSrcRowTail = SpriteRasterSrcRowBytes - SpriteRasterSourceColumns;
            dest_ptr += dest_col_ofs + SpriteRasterDestinationRowPitch * dest_y;
            // Hand-written assembly: one-operand MUL row offset and computed
            // `jmp ebx` entry into an X-table stepped keyed fill.
            #include "sprite_table_shrink.inc"
        } else {
            IntersectRect(&rc_clip, &original, &destination->rect1_);
            SpriteRasterColumnCursor = get_clipped_x_table_expand(&original, &rc_clip,
                &source_col, &dest_col_ofs, &SpriteRasterSourceColumns,
                &SpriteRasterDestinationWidth);
            if (SpriteRasterColumnCursor == 0) {
                destination->free_data(1);
                return 0;
            }
            SpriteRasterYStepsCursor = get_clipped_y_table_expand(&original, &rc_clip,
                &source_y, &dest_y, &SpriteRasterSourceHeight,
                &SpriteRasterOutputRowCount);
            if (SpriteRasterYStepsCursor == 0) {
                destination->free_data(1);
                return 0;
            }
            dest_ptr += dest_col_ofs + SpriteRasterDestinationRowPitch * dest_y;
            SpriteRasterDestinationRowSkip = SpriteRasterDestinationRowPitch - SpriteRasterDestinationWidth;
            SpriteRasterWholeGroups = SpriteRasterSourceColumns >> 2;
            SpriteRasterTailCount = SpriteRasterSourceColumns - (SpriteRasterWholeGroups << 2);
            SpriteRasterSrcRowTail = SpriteRasterSrcRowBytes - SpriteRasterSourceColumns;
            SpriteRasterRemapTable.single = table;
            // Hand-written assembly: 16-bit PUSHF/POPF around CLD, EBP as the
            // row counter, and replicated expansion rows.
            #include "sprite_dest_unk2_grow.inc"
        }
    }
    destination->free_data(1);
    return 0;
}

/*
Purpose: Unknown; the legacy implementation ignores its arguments and returns.
// ORIGINAL: 0x005EAAFF ?UNK3@Sprite@@QAEXHH@Z 0x005EAAFF-0x005EAB02 BYTE_EXACT
// symbol    ?stub3@Sprite@@QAEXHH@Z
// size      3 bytes
// prototype void (__thiscall ?UNK3@Sprite@@QAEXHH@Z)(Sprite* this, int, int)
// callers   0   call targets   0
// kind      game
// flags     hidden;sp_ready;purged_ok
// calls     (none)
Return Value: n/a
Status: Complete
*/
void Sprite::stub3(int, int) {
}

// ORIGINAL: 0x005EAB0F ?get_clipped_x_table_expand@Sprite@@QAEHPAURECT@@PAURECT@@PAHPAHPAHPAH@Z 0x005EAB0F-0x005EABB7 BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Original returns9B53EC and caller5E5244 consumes EAX as an int-table pointer. It clips partial first/last runs and reports source and destination extents, retaining ordered alias-visible output stores.", "Existing seed identity and extent retained against the pinned original; catalogue class/return spellings are provenance, not a substitute for emitted symbol facts or fresh measurements."], "reason": "Recover expansion clipping as a typed pointer to the actual X run table."}
// symbol    ?get_clipped_x_table_expand@Sprite@@QAEPAHPAUtagRECT@@0PAH111@Z
// Capture rectangle-derived values before writes; the caller can alias
// source_skip with a RECT coordinate.
int *Sprite::get_clipped_x_table_expand(RECT *full, RECT *clipped, int *source_skip,
    int *destination_skip, int *source_count, int *destination_count) {
    const int skip = clipped->left - full->left;
    int extent = rect_width(clipped);
    if (extent == 0) return 0;
    *destination_count = extent;
    *destination_skip = skip;
    int index = 0;
    int adjusted_skip = skip;
    while (adjusted_skip > 0) { adjusted_skip -= SpriteScalingDeltas[index]; ++index; }
    const int *input = SpriteScalingDeltas + index;
    int count;
    int *output;
    if (adjusted_skip < 0) {
        const int remaining = -adjusted_skip;
        extent -= remaining;
        SpriteRasterXDeltas[0] = remaining;
        output = SpriteRasterXDeltas + 1;
        *source_skip = index - 1;
        count = 1;
    } else {
        output = SpriteRasterXDeltas;
        *source_skip = index;
        count = 0;
    }
    while (extent > 0) {
        const int step = *input++;
        *output++ = step;
        extent -= step;
        ++count;
    }
    if (extent < 0) {
        --output;
        *output += extent;
    }
    *source_count = count;
    return SpriteRasterXDeltas;
}

// ---------------------------------------------------------------------------
// DEFINED IN THE HEADER, CLAIMED HERE.
//
// These pieces are written in-class so the image's own inlining reproduces -
// a constructor or destructor the compiler is expected to fold into its
// caller. A marker cannot live beside them: `decomp.reader` globs `*.cpp`
// and `*.c`, and a comparison compiles a TRANSLATION UNIT, so a marker in a
// header could be neither read nor measured. VC6 emits each of them into
// this unit's object as its own COMDAT anyway, which is what the comparison
// pulls out, and the `body` fact says where to go to edit one.
//
// The ratchet still covers the header: this unit includes it, so breaking an
// in-class body here fails the claim below. Measured, not assumed.
// ---------------------------------------------------------------------------

// ORIGINAL: 0x005EABBF ?get_clipped_y_table_expand@Sprite@@QAEHPAURECT@@PAURECT@@PAHPAHPAHPAH@Z 0x005EABBF-0x005EAC69 BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Original returns9B4760 and caller5E5285 consumes EAX as an int-table pointer. Top/bottom coordinate counterpart of5EAB0F with its own scratch table.", "Existing seed identity and extent retained against the pinned original; catalogue class/return spellings are provenance, not a substitute for emitted symbol facts or fresh measurements."], "reason": "Recover expansion clipping as a typed pointer to the independent Y run table."}
// symbol    ?get_clipped_y_table_expand@Sprite@@QAEPAHPAUtagRECT@@0PAH111@Z
// Preserve the X routine's ordered stores and partial head/tail handling for
// the independent Y scratch table.
int *Sprite::get_clipped_y_table_expand(RECT *full, RECT *clipped, int *source_skip,
    int *destination_skip, int *source_count, int *destination_count) {
    const int skip = clipped->top - full->top;
    int extent = rect_height(clipped);
    if (extent == 0) return 0;
    *destination_count = extent;
    *destination_skip = skip;
    int index = 0;
    int adjusted_skip = skip;
    while (adjusted_skip > 0) { adjusted_skip -= SpriteScalingDeltas[index]; ++index; }
    const int *input = SpriteScalingDeltas + index;
    int count;
    int *output;
    if (adjusted_skip < 0) {
        const int remaining = -adjusted_skip;
        extent -= remaining;
        SpriteRasterYDeltas[0] = remaining;
        output = SpriteRasterYDeltas + 1;
        *source_skip = index - 1;
        count = 1;
    } else {
        output = SpriteRasterYDeltas;
        *source_skip = index;
        count = 0;
    }
    while (extent > 0) {
        const int step = *input++;
        *output++ = step;
        extent -= step;
        ++count;
    }
    if (extent < 0) {
        --output;
        *output += extent;
    }
    *source_count = count;
    return SpriteRasterYDeltas;
}

// ORIGINAL: 0x005EAC6F ?get_clipped_x_table_shrink@Sprite@@QAEHPAURECT@@PAURECT@@PAHPAHPAHPAH@Z 0x005EAC6F-0x005EACFB BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Original computes source prefix skip and total source advances from9B3AD8; returned9B53EC is consumed as a pointer by5E503C. Output roles differ from expansion and retain alias-visible writes.", "Existing seed identity and extent retained against the pinned original; catalogue class/return spellings are provenance, not a substitute for emitted symbol facts or fresh measurements."], "reason": "Recover shrinking X clipping using actual source-advance entries."}
// symbol    ?get_clipped_x_table_shrink@Sprite@@QAEPAHPAUtagRECT@@0PAH111@Z
// The zero-extent return precedes output writes; nonpositive extents retain
// the original signed loop behavior.
int *Sprite::get_clipped_x_table_shrink(RECT *full, RECT *clipped, int *destination_skip,
    int *source_skip, int *destination_count, int *source_count) {
    const int skip = clipped->left - full->left;
    const int extent = rect_width(clipped);
    if (extent == 0) return 0;
    *destination_skip = skip;
    *destination_count = extent;
    *source_skip = 0;
    int index;
    for (index = 0; index < skip; ++index) {
        *source_skip += SpriteScalingDeltas[index];
    }
    *source_count = 0;
    for (int i = 0; i < extent; ++i) {
        SpriteRasterXDeltas[i] = SpriteScalingDeltas[i + index];
        *source_count += SpriteScalingDeltas[i + index];
    }
    return SpriteRasterXDeltas;
}

// SpriteList's entry virtuals close this unit: 0x005EB29F and 0x005EB32F keep
// the 16-byte phase of Sprite::create_blank .. fill_scaling_table
// (0x005EAAFF..0x005EB20F, all at xxxF) and window.cpp starts aligned at
// 0x005EB350, so they are part of sprite.cpp's own contribution.

// ORIGINAL: 0x005EACFF ?get_clipped_y_table_shrink@Sprite@@QAEHPAURECT@@PAURECT@@PAHPAHPAHPAH@Z 0x005EACFF-0x005EAD8D BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Original top/bottom counterpart of5EAC6F returns9B4760. Callers read one int entry per row but pixel kernels explicitly consume its low byte.", "Existing seed identity and extent retained against the pinned original; catalogue class/return spellings are provenance, not a substitute for emitted symbol facts or fresh measurements."], "reason": "Recover shrinking Y clipping with an independent source-advance table."}
// symbol    ?get_clipped_y_table_shrink@Sprite@@QAEPAHPAUtagRECT@@0PAH111@Z
// Keep the same no-write zero-extent return and signed iteration as X.
int *Sprite::get_clipped_y_table_shrink(RECT *full, RECT *clipped, int *destination_skip,
    int *source_skip, int *destination_count, int *source_count) {
    const int skip = clipped->top - full->top;
    const int extent = rect_height(clipped);
    if (extent == 0) return 0;
    *destination_skip = skip;
    *destination_count = extent;
    *source_skip = 0;
    int index;
    for (index = 0; index < skip; ++index) {
        *source_skip += SpriteScalingDeltas[index];
    }
    *source_count = 0;
    for (int i = 0; i < extent; ++i) {
        SpriteRasterYDeltas[i] = SpriteScalingDeltas[i + index];
        *source_count += SpriteScalingDeltas[i + index];
    }
    return SpriteRasterYDeltas;
}

/*
Purpose: Unknown; the legacy implementation ignores its arguments and returns.
// ORIGINAL: 0x005EAD8F ?UNK4@Sprite@@QAEXHH@Z 0x005EAD8F-0x005EAD92 BYTE_EXACT
// symbol    ?stub4@Sprite@@QAEXHH@Z
// size      3 bytes
// prototype void (__thiscall ?UNK4@Sprite@@QAEXHH@Z)(Sprite* this, int, int)
// callers   0   call targets   0
// kind      game
// flags     hidden;sp_ready;purged_ok
// calls     (none)
Return Value: n/a
Status: Complete
*/
void Sprite::stub4(int, int) {
}

// File-format view, not a recovered runtime class. Original persistence
// places stride immediately after the transparency byte, without padding.
#pragma pack(push, 1)
// File scalar access must retain byte alignment, including the stride at 0x19.
struct SpriteFileInt {
    int value;
};
struct SpriteFileHeader {
    int sprite_width;
    int sprite_height;
    int width;
    int height;
    int left_offset;
    int top_offset;
    unsigned char transparent_index;
    int stride;
};
#pragma pack(pop)

// ORIGINAL: 0x005EAD9F ?change_color@Sprite@@QAEHHH@Z 0x005EAD9F-0x005EAE4E BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Original5EADA5 tests the pixel pointer; null returns7.5EADBC multiplies height by stride, not source or display width.5EADFA skips all work when the four-byte group count is zero, including non-null one-to-three-byte buffers; preserve that asymmetry rather than the seed full-scan loop.", "For valid nonnegative allocated sprite sizes, original unrolled byte comparisons and tail replace only matches after masking both colors to8bits. No transparency/metadata change or service call occurs; borrowed pixels are modified too. Malformed dimensions/overflowed allocation domains are not established as safe. Genuine C++ loop remains unclaimed; no assembly or copied machine code."], "reason": "Recover the sprite pixel recoloring service using the genuine owned/borrowed pixel pointer and stride."}
int Sprite::change_color(int old_color, int new_color) {
    if (pcBits_ == 0) {
        return 7;
    }
    unsigned char *pixels;
    int group_count;
    int tail_count;
    old_color = (unsigned char)old_color;
    pixels = pcBits_;
    group_count = (iSpriteHeight_ * iSpriteWidth2_) >> 2;
    new_color = (unsigned char)new_color;
    tail_count = (iSpriteHeight_ * iSpriteWidth2_) - (group_count << 2);
    // Hand-written assembly: unrolled compare chains with `loop`, `and ecx,ecx` tests, mov ah writes.
    // A zero group count skips the tail too; a negative product wraps the LOOP count.
    #include "sprite_change_color.inc"
    return 0;
}

// ===== MANAGED GLOBALS - real objects, homed to their domain =====
// In the shipped image these live at fixed data addresses and are
// constructed before WinMain by the CRT's dynamic-initializer walk
// (winedbg-confirmed: walker return 0x00644EEB, table at 0x682568..).
// Here the same recovered constructors run through this build's own
// startup, and the matching destructors close them at exit.

// ORIGINAL: 0x005EAE4F ?copy@Sprite@@QAEHPAUSprite@@@Z 0x005EAE4F-0x005EAF34 BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["5EAE57 checks source bits before touching destination.5EAE6C..5EAEC4 performs the same owned/borrowed cleanup and field clearing as Sprite::close, preserving the transparent key.5EAEC7 captures wrapped32bit stride*height only after cleanup; allocation pointer publishes before null failure4.", "5EAEEA rereads source bits after allocation;5EAEF5..5EAF29 reads metadata after memcpy, writes dimensions/offsets/key, clears borrowed status and copies stride last. Original has no pixel-allocation increment to SpriteMemoryUsed and no self/null destination guard. Valid pixel allocations and ordinary C++ memcpy domains remain required; no behavioral repair is invented."], "reason": "Recover source.copy(destination) through Sprite ownership and close semantics, retaining original allocation failure and metadata observation order."}
// symbol    ?copy@Sprite@@QAEHPAV1@@Z
int Sprite::copy(Sprite *destination) {
    if (pcBits_ == 0) {
        return 7;
    }
    if (destination->fObj1Exists_ == 0 && destination->pcBits_ != 0) {
        memory_used_ = memory_used_
            - destination->iSpriteHeight_
                  * destination->iSpriteWidth_;
        free_if_set(destination->pcBits_);
        destination->pcBits_ = 0;
    }
    if (destination->ppszFileName_ != 0) {
        free_if_set(destination->ppszFileName_);
        destination->ppszFileName_ = 0;
    }
    destination->iSpriteWidth2_ = 0;
    destination->iSpriteWidth_ = 0;
    destination->iSpriteHeight_ = 0;
    destination->iWidth_ = 0;
    destination->iHeight_ = 0;
    destination->iLeftOffset_ = 0;
    destination->iTopOffset_ = 0;
    destination->fObj1Exists_ = 0;
    unsigned int size = iSpriteWidth2_;
    size *= iSpriteHeight_;
    unsigned char *pixels = (unsigned char *)mem_get(size);
    destination->pcBits_ = pixels;
    if (pixels == 0) {
        return 4;
    }
    memcpy(pixels, pcBits_, size);
    // These are fresh source reads AFTER copying, not a saved descriptor.
    // The original does not charge this allocation to Sprite::memory_used_.
    destination->iSpriteWidth_ = iSpriteWidth_;
    destination->iSpriteHeight_ = iSpriteHeight_;
    destination->iWidth_ = iWidth_;
    destination->iHeight_ = iHeight_;
    destination->iLeftOffset_ = iLeftOffset_;
    destination->iTopOffset_ = iTopOffset_;
    destination->cTransparentIndex_ = cTransparentIndex_;
    destination->fObj1Exists_ = 0;
    destination->iSpriteWidth2_ = iSpriteWidth2_;
    return 0;
}

/*
Purpose: Turn the sprite into a one-pixel placeholder of the given extent.
// ORIGINAL: 0x005EAF3F ?create_blank@Sprite@@QAEHHHH@Z 0x005EAF3F-0x005EAF86 BYTE_EXACT
// LEVER: `iHeight_ = height` sits BETWEEN the two zero stores, not after
//   them. The image loads height into edx at the function's second
//   instruction and keeps it live across the whole body, so height's first
//   source use has to be early; but its STORE is the second-to-last. Slotting
//   the statement between `iLeftOffset_ = 0` and `iTopOffset_ = 0` does both
//   at once - the load hoists to the top and the store schedules down to
//   0x005EAF68, immediately before the depth byte store. Statement order
//   alone, no temps: 23/25 -> 25/25.
// size      71 bytes
// prototype int (__thiscall ?create_blank@Sprite@@QAEHHHH@Z)(Sprite* this, int, int, int)
// kind      game
// calls     0x005D4510
Return Value: No errors (0); allocation failed (4)
Status: Complete

PROMOTED FROM src/recovered/units/005eaf3f.cpp, which wrote every field as
`iWidth_`.

ONE BYTE OF PIXELS. The sheet is 1x1 and the extent is whatever the caller
asked for, so this is a placeholder that draws a single colour - and
`iSpriteWidth2_` takes the width while `iSpriteWidth_` takes 1, which is the
pair the drawing code reads as "sheet stride" and "frame width".
*/
// Sprite::init_class (net_session_picker.cpp, another unit) calls this out
// of line; it sees only the declaration.
int Sprite::create_blank(int width, int height, int depth) {
    iWidth_ = width;
    iSpriteWidth2_ = width;
    iSpriteWidth_ = 1;
    iSpriteHeight_ = 1;
    iLeftOffset_ = 0;
    iHeight_ = height;
    iTopOffset_ = 0;
    cTransparentIndex_ = depth;
    pcBits_ = (unsigned char *)mem_get(1);
    return pcBits_ ? 0 : 4;
}

// ORIGINAL: 0x005EAF8F ?save@Sprite@@QAEHH@Z 0x005EAF8F-0x005EB0B2;0x00662C30-0x00662C42 BYTE_EXACT
// symbol    ?save@Sprite@@QAEHPBD@Z
// Writes the sprite to a Filemap-mapped file: six metadata ints, the
// transparency byte, the stride int - deliberately UNALIGNED, at offset
// 0x19 (the image stores it with mov after the byte, no alignment padding) -
// then the pixel block at 0x1D. The allocation adds 0x2C, independently of
// this packed prefix and the height*stride copy count. The stack-local Filemap is
// the image's SEH try/finally (0x00662C30/0x00662C38, __CxxFrameHandler):
// every early return runs its destructor without an explicit close.
// Calls 0x00628380 (ctor) 0x00628650 (create) 0x006287C0 (close)
// 0x006283E0 (dtor) 0x00645930 (memcpy).
int Sprite::save(const char *filename) {
    Filemap fm;
    if (pcBits_ == 0) {
        return 7;
    }
    SpriteFileHeader *header = (SpriteFileHeader *)fm.create(
        filename,
        (unsigned int)iSpriteWidth_ *
            (unsigned int)iSpriteHeight_ + 0x2cu, 1);
    if (header == 0) {
        return 4;
    }
    SpriteFileInt *cursor = (SpriteFileInt *)header;
    cursor++->value = iSpriteWidth_;
    cursor++->value = iSpriteHeight_;
    cursor++->value = iWidth_;
    cursor++->value = iHeight_;
    cursor++->value = iLeftOffset_;
    cursor++->value = iTopOffset_;
    unsigned char *byte_cursor = (unsigned char *)cursor;
    *byte_cursor++ = cTransparentIndex_;
    cursor = (SpriteFileInt *)byte_cursor;
    cursor++->value = iSpriteWidth2_;
    memcpy(cursor, pcBits_,
           iSpriteHeight_ * iSpriteWidth2_);
    fm.close();
    return 0;
}

// ORIGINAL: 0x005EB0BF ?load@Sprite@@QAEHH@Z 0x005EB0BF-0x005EB205;0x00662C42-0x00662C54 BYTE_EXACT
// symbol    ?load@Sprite@@QAEHPBD@Z
// close()'s cleanup as the head (borrowed pixels survive it, owned pixels
// are released and charged back through 0x009B6618, the name is freed, and
// like close() the transparency byte at 0x08 is not among the zero stores),
// then the save() header parse in reverse into the EXISTING pcBits_. The image
// never allocates: memcpy targets whatever pcBits_ still holds, so a sprite
// without borrowed pixels hands memcpy a null destination - no guard exists
// in the original and none is invented here. The unaligned stride read at
// 0x19 mirrors save()'s store. Calls 0x00628380 (ctor) 0x00628540 (open)
// 0x006283E0 (dtor) 0x006287C0 (close) 0x00644EF2 (free) 0x00645930 (memcpy).
int Sprite::load(const char *filename) {
    Filemap fm;
    // Sprite::close, expanded by /Ob2 as in extract.
    close();
    const SpriteFileHeader *header = (const SpriteFileHeader *)(
        fm.open(filename, 1));
    if (header == 0) {
        return 6;
    }
    const SpriteFileInt *cursor = (const SpriteFileInt *)header;
    iSpriteWidth_ = cursor++->value;
    iSpriteHeight_ = cursor++->value;
    iWidth_ = cursor++->value;
    iHeight_ = cursor++->value;
    iLeftOffset_ = cursor++->value;
    iTopOffset_ = cursor++->value;
    // No named byte cursor: the byte is read and the cursor stepped in place.
    // A `byte_cursor` local cost the image's stride copy (mov edx, ecx at
    // 0x005EB1BF) before the stride store (3 -> 0 fe rows).
    cTransparentIndex_ = *(const unsigned char *)cursor;
    cursor = (const SpriteFileInt *)(
        (const unsigned char *)cursor + 1);
    iSpriteWidth2_ = cursor++->value;
    memcpy(pcBits_, cursor, iSpriteWidth2_ * iSpriteHeight_);
    fm.close();
    return 0;
}

// ORIGINAL: 0x005EB20F ?fill_scaling_table@Sprite@@QAEXXZ 0x005EB20F-0x005EB294 BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned5EB20F..5EB294 divides larger by smaller scale operands, biases error by quotient parity, and fills9B3AD8 until9B4758. Integer error operations wrap32bits before signed branches; cache publication belongs to callers.", "Existing seed identity and extent retained against the pinned original; catalogue class/return spellings are provenance, not a substitute for emitted symbol facts or fresh measurements."], "reason": "Recover the shared800-entry scale-step table generator with its original quotient-parity phase."}
void Sprite::fill_scaling_table() {
    const int larger = scale_numerator_ > scale_denominator_
        ? scale_numerator_ : scale_denominator_;
    const int smaller = scale_numerator_ < scale_denominator_
        ? scale_numerator_ : scale_denominator_;
    int quotient, twice_remainder, twice_divisor, error;
    if (smaller > 1) {
        quotient = larger / smaller;
        twice_remainder = (larger % smaller) * 2u;
        twice_divisor = smaller * 2u;
        error = (twice_remainder >> 1) -
                                 twice_divisor;
    } else {
        quotient = larger;
        error = twice_divisor = twice_remainder = 0;
    }
    // Original integer error accumulation wraps at 32 bits before its signed
    // branch. Positive scale operands alone do not guarantee no overflow.
    if (quotient & 1)
        error += larger;
    int i = 0;
    if (smaller == 1) {
        for (i = 0; i < SpriteScalingTableCount; ++i) {
            SpriteScalingDeltas[i] = quotient;
        }
    } else {
        for (i = 0; i < SpriteScalingTableCount; ++i) {
            error += twice_remainder;
            SpriteScalingDeltas[i] = quotient;
            if (error > 0) {
                error -= twice_divisor;
                SpriteScalingDeltas[i] = quotient + 1u;
            }
        }
    }
}

// ORIGINAL: 0x005EB29F ?fill_entry@SpriteList@@QAEHPAUSpriteStruct@@@Z 0x005EB29F-0x005EB320 FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["git:1240d9eead700ef28006f35018fca68d1123defd:src/unrecovered/005eb29f.cpp", "pinned:SpriteList tables6708A0/6708A4;6116E0 calls611730 with virtual-baseview+28", "pinned:SpriteListBase tables66943C/669438 and list fields +8..+18; StringStruct independently uses 6693A4/6693A0", "source:src/spritebox.h;source:src/stringstruct.h", "source:recovery/tests/test_spritelist_base_lifetime.py", "historical-source:recovery/tests/test_sprite_list_lifecycle_actual_source.py"], "reason": "Recover SpriteList's typed payload insertion on its own ring owner and distinct polymorphic string/sprite payload siblings. SpriteListBase is modeled as a sibling owner with the compatible ring layout and virtual allocation base; combined constructor and destructor table-stage evidence supports this model, while transient constructor-stage elision remains possible. Preserve original identities, spans and historical claims; the original 611730 walk and current lifecycle structure remain matching obligations. The historical kill_entry int-return contract remains unresolved for unknown indirect callers; the current void hook follows observed result-discarding callers without inventing a return."}
// symbol    ?fill_entry@SpriteList@@UAEHPAUSpriteStruct@@@Z
// Historical seed finding: int8 catalogue spelling means char, not signed char; PAD/PAC mangling distinction
// Historical seed finding: generated verification scaffold is not product source
// Historical seed finding: writes sprite at payload+4, label at +8, metadata at +C; null source writes zero label and metadata
// Historical seed finding: allocator is list+0x18; allocation failure returns 4 after payload label pointer was stored
// Historical seed finding: calls/callee evidence at 0x5D4510, 0x5D4680, 0x6453E0, 0x645470
int SpriteList::fill_entry(SpriteStruct *payload) {
    payload->sprite_ = pending_sprite_;
    if (pending_label_ == 0) {
        payload->label_ = 0;
    } else {
        char *copy;
        if (allocator_ != 0) {
            copy = (char *)allocator_->get(strlen(pending_label_) + 1);
        } else {
            copy = (char *)mem_get(strlen(pending_label_) + 1);
        }
        payload->label_ = copy;
        if (copy == 0) return 4;
        *copy = '\0';
        strcat(payload->label_, pending_label_);
    }
    payload->field_C_ = field_24_;
    return 0;
}

// ORIGINAL: 0x005EB32F ?kill_entry@SpriteList@@QAEHPAUSpriteStruct@@@Z 0x005EB32F-0x005EB34B FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["git:1240d9eead700ef28006f35018fca68d1123defd:src/recovered/units/005eb32f.cpp", "pinned:SpriteList tables6708A0/6708A4;6116E0 calls611730 with virtual-baseview+28", "pinned:SpriteListBase tables66943C/669438 and list fields +8..+18; StringStruct independently uses 6693A4/6693A0", "source:src/spritebox.h;source:src/stringstruct.h", "source:recovery/tests/test_spritelist_base_lifetime.py", "historical-source:recovery/tests/test_sprite_list_lifecycle_actual_source.py"], "reason": "Recover SpriteList's typed payload removal on its own ring owner and distinct polymorphic string/sprite payload siblings. SpriteListBase is modeled as a sibling owner with the compatible ring layout and virtual allocation base; combined constructor and destructor table-stage evidence supports this model, while transient constructor-stage elision remains possible. Preserve original identities, spans and historical claims. The historical kill_entry int-return contract remains unresolved for unknown indirect callers; the current void hook follows observed result-discarding callers without inventing a return."}
// symbol    ?kill_entry@SpriteList@@UAEXPAUSpriteStruct@@@Z
// Historical seed finding: historical body reads allocator at +0x18, payload label at +8, frees only when allocator is null
// Historical seed finding: catalogue records one _free call at 0x644EF2
// Historical seed finding: guard-vs-early-return source-form note: a second ret4 changed the matched shape
// Historical seed finding: same-polarity guards, ternary lowering, loop lowering and dummy-member-pointer advice are seed lessons, not current behavior mandates
// Historical seed finding: all observed mapped direct virtual callers discard EAX; indirect caller domain and original return contract remain unresolved
// Historical seed finding: the old claim does not establish current source equivalence
void SpriteList::kill_entry(SpriteStruct *payload) {
    if (allocator_ == 0) {
        if (payload->label_ != 0) {
            free_if_set(payload->label_);
        }
    }
}
