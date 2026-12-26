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
#include "pushbutton.h"
#include "basepop.h"
#include "win.h"
#include <math.h>



/*
Purpose: Construct the BaseButton base, stage both virtual tables, then load
         the eighteen field defaults from the process table.
// ORIGINAL: 0x0062BF20 ??0PushButton@@QAE@XZ 0x0062BF20-0x0062C00E BYTE_EXACT
// PROMOTED from src/unrecovered/0062bf20.cpp, 2026-09-03. That scaffold's
//        blocker is now gone: `class PushButton` derives from BaseButton for
//        real and `BaseButton::BaseButton()` is defined OUT OF LINE, so the
//        implicit base construction is the image's own `call ??0BaseButton`
//        and the two vtable stores are the compiler's - no `new (this) T()`
//        and no operator-new call. What remains of the scaffold's
//        hand-written body is the eighteen field defaults.
// symbol    ??0PushButton@@QAE@XZ
// size      238 bytes
// prototype void (__thiscall ??0PushButton@@QAE@XZ)(PushButton* this)
// callers   3   call targets   1
// kind      game
// flags     hidden;sp_ready;purged_ok
// calls     0x00606F30
Status: Complete
*/
PushButton::PushButton() {
    left_edge_ = PushButtonDefaults[0];
    right_edge_ = PushButtonDefaults[1];
    top_edge_ = PushButtonDefaults[2];
    bottom_edge_ = PushButtonDefaults[3];
    top_left_corner_ = PushButtonDefaults[4];
    top_right_corner_ = PushButtonDefaults[5];
    bottom_left_corner_ = PushButtonDefaults[6];
    bottom_right_corner_ = PushButtonDefaults[7];
    center_piece_ = PushButtonDefaults[8];
    pressed_left_edge_ = PushButtonDefaults[9];
    pressed_right_edge_ = PushButtonDefaults[10];
    pressed_top_edge_ = PushButtonDefaults[11];
    pressed_bottom_edge_ = PushButtonDefaults[12];
    pressed_top_left_ = PushButtonDefaults[13];
    pressed_top_right_ = PushButtonDefaults[14];
    pressed_bottom_left_ = PushButtonDefaults[15];
    pressed_bottom_right_ = PushButtonDefaults[16];
    pressed_center_ = PushButtonDefaults[17];
}


/*
Purpose: Destroy PushButton through its real BaseButton subobject.
// ORIGINAL: 0x0062C010 ??1PushButton@@QAE@XZ 0x0062C010-0x0062C025 BYTE_EXACT
// The current hierarchy makes this virtual (UAE); the original catalogue
// spells QAE. Bind the actual emitted symbol rather than changing inheritance
// to fit that label. C++ owns vptr staging and the single base teardown.
// symbol    ??1PushButton@@UAE@XZ
// size      21 bytes
// prototype void (__thiscall ??1PushButton@@QAE@XZ)(PushButton* this)
// callers   7   call targets   0
// kind      game
// flags     hidden;sp_ready;purged_ok
// calls     (none)
*/
PushButton::~PushButton() {
}

// Reset the base first, then consume the current shared defaults. This is
// slot90 of the PushButton primary table, not part of its destructor.
// Superseded seed deleted; seed paths below are historical Git provenance.
// Historical seed observations (not fresh measurements or acceptance):
// LEVER: reinterpret_cast<BaseButton*>(this)->close() for the zero-offset base call, then 18 individual field-by-field assignments from the 18 fixed globals (fully unrolled in the original, no rep movsd), matching disasm order exactly.
// ORIGINAL: 0x0062C030 ?close@PushButton@@QAEXXZ 0x0062C030-0x0062C10C BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Original constructor62BF28 stages table670C60, whose slot90 targets complete body62C030..62C10C. GraphicWin ends at slot89; BaseButton introduces virtual void close and this body overrides it.", "Original62C033 calls BaseButton6070C0 directly before eighteen sequential default loads9BC118..9BC160 into existing fieldsAB8..B00. Source uses the existing PushButtonDefaults owner without caching across the base cleanup. Its load_interface producer remains unrecovered; this binding is not a full startup/storage-closure claim.", "Original62C010 destructor only stages tables and delegates to BaseButton destruction; no extra PushButton close belongs in the destructor. Preserve the exact seed identity/obligation while measuring the real void override."], "reason": "Recover the missing PushButton virtual cleanup in its genuine BaseButton hierarchy and owning translation unit."}
// symbol    ?close@PushButton@@UAEXXZ
void PushButton::close() {
    BaseButton::close();
    left_edge_ = PushButtonDefaults[0];
    right_edge_ = PushButtonDefaults[1];
    top_edge_ = PushButtonDefaults[2];
    bottom_edge_ = PushButtonDefaults[3];
    top_left_corner_ = PushButtonDefaults[4];
    top_right_corner_ = PushButtonDefaults[5];
    bottom_left_corner_ = PushButtonDefaults[6];
    bottom_right_corner_ = PushButtonDefaults[7];
    center_piece_ = PushButtonDefaults[8];
    pressed_left_edge_ = PushButtonDefaults[9];
    pressed_right_edge_ = PushButtonDefaults[10];
    pressed_top_edge_ = PushButtonDefaults[11];
    pressed_bottom_edge_ = PushButtonDefaults[12];
    pressed_top_left_ = PushButtonDefaults[13];
    pressed_top_right_ = PushButtonDefaults[14];
    pressed_bottom_left_ = PushButtonDefaults[15];
    pressed_bottom_right_ = PushButtonDefaults[16];
    pressed_center_ = PushButtonDefaults[17];
}

// ORIGINAL: 0x0062C110 ?on_redraw@PushButton@@QAEXXZ 0x0062C110-0x0062C82D BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned PushButton table 0x670C60 slot 12 selects 0x62C110.", "The original body consumes all eighteen AB8..AFC words as Sprite receivers/tile arguments. pushbutton.cpp copies the table into those words; game.cpp publishes six borrowed sprite pointers and nulls the other twelve.", "The retained seed TRIED note documents the two parallel nine-sprite sets and pressed-state nesting; both branches remain in this source body."], "reason": "Recover the complete inherited-buffer painter in PushButton, using typed Sprite consumers and its actual BaseButton/GraphicWin hierarchy."}
// kind      game
// symbol    ?on_redraw@PushButton@@UAEXXZ
// TRIED: transcribed from Ghidra's decompile, fixing a real structural miss on the first pass - the sprite/tile draw block (0xac8!=0 branch) nests on `*(self+0xa9c)==0`, selecting between TWO parallel 9-draw sets (0xac8.. vs 0xaec..) that share one closing `tile()` call after the if/else, not one flat sequence. `this`-null guards (`-(uint)(this!=0)&buf`) are dropped in favour of `buf` directly - a member fn's `this` is never null, and the brief warns the ternary form of this idiom gets optimized away anyway. Frameless build compiles and matches through instr #2 (mov vs push) - not chased further, large member function with many null-guarded draws, landed for coverage.
void PushButton::on_redraw() {
    Win::callback_window_ = get_parent();
    if (HandleMain == 0 || get_parent() == 0) return;

    sync_to_palette(PaletteActive);
    RECT rectangle = *buffer_working_rect();
    fill(static_cast<int>(color_));

    if (top_left_corner_ != 0) {
        int draw_count = 0;
        expand_rect(&rectangle, -bevel_thickness_,
                               -bevel_thickness_);

        // Keep the original signed, top-down DIB member at each bottom/tile
        // coordinate site. The pinned body reloads biHeight and adds it to
        // Sprite heights before negating; pixel_height() is its positive
        // magnitude and changes those coordinates when substituted here.
        if (is_pressed_ == 0) {
            if (top_left_corner_ != 0) {
                draw_count = 1;
                top_left_corner_->draw(this, top_left_corner_->transparent_index(), 0, 0, 1, 1);
            }
            if (top_right_corner_ != 0) {
                ++draw_count;
                top_right_corner_->draw(this, top_right_corner_->transparent_index(),
                                 dib_.bmiHeader.biWidth - top_right_corner_->width(), 0, 1, 1);
            }
            if (bottom_left_corner_ != 0) {
                ++draw_count;
                bottom_left_corner_->draw(this, bottom_left_corner_->transparent_index(), 0,
                                 -(bottom_left_corner_->height() + dib_.bmiHeader.biHeight), 1, 1);
            }
            if (bottom_right_corner_ != 0) {
                ++draw_count;
                bottom_right_corner_->draw(this, bottom_right_corner_->transparent_index(),
                                 dib_.bmiHeader.biWidth - bottom_right_corner_->width(),
                                 -(bottom_right_corner_->height() + dib_.bmiHeader.biHeight), 1, 1);
            }
            if (left_edge_ != 0 && top_left_corner_ != 0 && bottom_left_corner_ != 0) {
                ++draw_count;
                tile(left_edge_, 0, 0, 0, top_left_corner_->height(), left_edge_->width(),
                     -(bottom_left_corner_->height() + dib_.bmiHeader.biHeight
                       + top_left_corner_->height()));
            }
            if (right_edge_ != 0 && top_right_corner_ != 0 && bottom_right_corner_ != 0) {
                ++draw_count;
                tile(right_edge_, 0, 0, dib_.bmiHeader.biWidth - right_edge_->width(),
                     top_right_corner_->height(), right_edge_->width(),
                     -(bottom_right_corner_->height() + dib_.bmiHeader.biHeight
                       + top_right_corner_->height()));
            }
            if (top_edge_ != 0 && top_left_corner_ != 0 && top_right_corner_ != 0) {
                ++draw_count;
                tile(top_edge_, 0, 0, top_left_corner_->width(), 0,
                     dib_.bmiHeader.biWidth - top_right_corner_->width() - top_left_corner_->width(),
                     top_edge_->height());
            }
            if (bottom_edge_ != 0 && bottom_left_corner_ != 0 && bottom_right_corner_ != 0) {
                ++draw_count;
                tile(bottom_edge_, 0, 0, bottom_left_corner_->width(),
                     -(dib_.bmiHeader.biHeight + bottom_edge_->height()),
                     dib_.bmiHeader.biWidth - bottom_right_corner_->width() - bottom_left_corner_->width(),
                     bottom_edge_->height());
            }
            if (center_piece_ != 0 && draw_count == 8) {
                tile(center_piece_, 0, 0, right_edge_->width(), top_edge_->height(),
                     dib_.bmiHeader.biWidth - left_edge_->width() - right_edge_->width(),
                     -(dib_.bmiHeader.biHeight + bottom_edge_->height()
                       + top_edge_->height()));
            }
        } else {
            offset_rect(&rectangle, bevel_thickness_, bevel_thickness_);
            if (pressed_top_left_ != 0) {
                draw_count = 1;
                pressed_top_left_->draw(this, pressed_top_left_->transparent_index(), 0, 0, 1, 1);
            }
            if (pressed_top_right_ != 0) {
                ++draw_count;
                pressed_top_right_->draw(this, pressed_top_right_->transparent_index(),
                                 dib_.bmiHeader.biWidth - pressed_top_right_->width(), 0, 1, 1);
            }
            if (pressed_bottom_left_ != 0) {
                ++draw_count;
                pressed_bottom_left_->draw(this, pressed_bottom_left_->transparent_index(), 0,
                                 -(pressed_bottom_left_->height() + dib_.bmiHeader.biHeight), 1, 1);
            }
            if (pressed_bottom_right_ != 0) {
                ++draw_count;
                pressed_bottom_right_->draw(this, pressed_bottom_right_->transparent_index(),
                                 dib_.bmiHeader.biWidth - pressed_bottom_right_->width(),
                                 -(pressed_bottom_right_->height() + dib_.bmiHeader.biHeight), 1, 1);
            }
            if (pressed_left_edge_ != 0 && pressed_top_left_ != 0 && pressed_bottom_left_ != 0) {
                ++draw_count;
                tile(pressed_left_edge_, 0, 0, 0, pressed_top_left_->height(), pressed_left_edge_->width(),
                     -(pressed_bottom_left_->height() + dib_.bmiHeader.biHeight
                       + pressed_top_left_->height()));
            }
            if (pressed_right_edge_ != 0 && pressed_top_right_ != 0 && pressed_bottom_right_ != 0) {
                ++draw_count;
                tile(pressed_right_edge_, 0, 0, dib_.bmiHeader.biWidth - pressed_right_edge_->width(),
                     pressed_top_right_->height(), pressed_right_edge_->width(),
                     -(pressed_bottom_right_->height() + dib_.bmiHeader.biHeight
                       + pressed_top_right_->height()));
            }
            if (pressed_top_edge_ != 0 && pressed_top_left_ != 0 && pressed_top_right_ != 0) {
                ++draw_count;
                tile(pressed_top_edge_, 0, 0, pressed_top_left_->width(), 0,
                     dib_.bmiHeader.biWidth - pressed_top_right_->width() - pressed_top_left_->width(),
                     pressed_top_edge_->height());
            }
            if (pressed_bottom_edge_ != 0 && pressed_bottom_left_ != 0 && pressed_bottom_right_ != 0) {
                ++draw_count;
                tile(pressed_bottom_edge_, 0, 0, pressed_bottom_left_->width(),
                     -(dib_.bmiHeader.biHeight + pressed_bottom_edge_->height()),
                     dib_.bmiHeader.biWidth - pressed_bottom_right_->width() - pressed_bottom_left_->width(),
                     pressed_bottom_edge_->height());
            }
            if (pressed_center_ != 0 && draw_count == 8) {
                tile(pressed_center_, 0, 0, pressed_right_edge_->width(), pressed_top_edge_->height(),
                     dib_.bmiHeader.biWidth - pressed_left_edge_->width() - pressed_right_edge_->width(),
                     -(dib_.bmiHeader.biHeight + pressed_bottom_edge_->height()
                       + pressed_top_edge_->height()));
            }
        }
    } else {
        int bevel_count = 0;
        if (frame_color_ != 0xFFFFFFFFU) {
            box(&rectangle, static_cast<int>(frame_color_),
                        static_cast<int>(frame_color_));
            expand_rect(&rectangle, -1, -1);
            // The image tests `not ecx; test ch,0x10` on the parent's flags
            // (0x0062C6D7); the Mac twin reads win_parent_ and iFlags_ directly.
            if ((~win_parent_->iFlags_ & 0x1000) &&
                is_dialog_focus() != 0) {
                box(&rectangle, static_cast<int>(frame_color_),
                            static_cast<int>(frame_color_));
                expand_rect(&rectangle, -1, -1);
                bevel_count = 1;
            }
        }

        if (is_pressed_ == 0) {
            while (bevel_count < bevel_thickness_) {
                box(&rectangle, static_cast<int>(bevel_upper_),
                            static_cast<int>(bevel_lower_));
                expand_rect(&rectangle, -1, -1);
                ++bevel_count;
            }
        } else {
            while (bevel_count < bevel_thickness_) {
                box(&rectangle, static_cast<int>(bevel_lower_),
                            static_cast<int>(bevel_upper_));
                expand_rect(&rectangle, -1, -1);
                ++bevel_count;
            }
            offset_rect(&rectangle, bevel_thickness_, bevel_thickness_);
        }
    }

    write_cent_l(name_, &rectangle);
}

// ORIGINAL: 0x0062C830 ??_GPushButton@@UAEPAXI@Z 0x0062C830-0x0062C84E FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["historical deleting-thunk source src/deleting_thunks.cpp; original full spans retained: 0x0062C830-0x0062C84E", "Pinned class constructor ??0PushButton@@QAE@XZ at 0x0062BF20 stores original class/view table VA 0x670c60 at 0x0062BF28 (mov dword ptr [esi], 0x670c60); the current genuine owner vftable ??_7PushButton@@6BWin@@@ selects generated ??_GPushButton@@UAEPAXI@Z in slot 0 (+0x0) through weak entry ??_EPushButton@@UAEPAXI@Z (mode 2).", "Pinned ??_GPushButton@@UAEPAXI@Z at 0x0062C830 calls the source-mapped ??1PushButton@@QAE@XZ at 0x0062C010, then tests byte ptr [esp + 8], 1; je 0x62c848 bypasses scalar delete when bit 0 is clear, while bit 0 set calls 0x0064557F; it save original this; call destructor; delete only when flags bit 0 is set; return saved this with ret 4.", "The real class lifetime is owned by src/pushbutton.cpp; its compiler-emitted deleting symbol and vftable slot carry this original identity. Hand-written adapter bodies with live adjustor callers remain until those callers are independently qualified and transferred. The linked weak/COMDAT copy is not used to choose source ownership.", "the source writer preserves the historical mapping's exactness state (historical exactness obligation retained); current compiler extent is not asserted equal to the original span"], "reason": "Bind the original PushButton scalar deleting-destructor identity to the actual compiler-emitted class deleting destructor in its genuine PushButton owner translation unit. The original constructor's pinned vptr store and the current owner's physical table slot identify this class/view; no callback/thunk body is hand-authored here."}
// symbol    ??_GPushButton@@UAEPAXI@Z
// kind      game
// The zero-init .bss table PushButton's constructor loads its field defaults
// from. Zero at load in the image, as here - the same idiom as
// BaseButtonA94Default (basebutton.cpp) and `Log Logging` (log.cpp).
// RECOVERY_OBJECT: v1 0x009BC118 ?PushButtonDefaults@@3PAPAVSprite@@A
Sprite *PushButtonDefaults[18];  // 0x009BC118

/*
Purpose: Step the receiver back to the subobject ??_GPushButton@@UAEPAXI@Z
         expects, then forward unchanged.
// ORIGINAL: 0x0062C850 ??_GPushButton@@WEEE@AEPAXI@Z 0x0062C850-0x0062C85B BYTE_EXACT
// symbol    ??_EPushButton@@WEEE@AEPAXI@Z
// CORRECTED from ??3PushButton@@SAXPAXI@Z
//   11 bytes, `sub ecx, 0x444; jmp 0x0062C830` into
//   ??_GPushButton@@UAEPAXI@Z, which executes `ret 4`; no stack access
//   and the receiver stays in ECX. `WEEE@` re-demangles to
//   adjustor{1092} and 1092 == 0x444, the constant subtracted
// size      11 bytes
// prototype 
// callers   0   call targets   0
// kind      game
// flags     hidden;sp_ready;purged_ok
// calls     (none)
Return Value: the forwarded call's
Status: Complete
*/
