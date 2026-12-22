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
#include "font_metrics.h"
#include "interface_fonts.h"
#include "basepop.h"
#include "classlist_constructor.h"
#include "stringstruct.h"  // StringAllocationHeap; the staged vbtable constants
#include "prodpicker.h"
#include "rectangle_operations.h"
#include "general.h"  // range used by veh.h's inline helpers
#include "veh.h"
#include "alpha.h"    // label_get
#include "base.h"     // BaseCurrent, BaseIDCurrentSelected
#include "basewin.h"  // the production window's owning Buffer geometry
#include "tutwin.h"   // TutWinBaseWindow owns that real BaseWin subobject
#include "map.h"      // mandate_color
#include "mapwin.h"   // shared caption scaling slots
#include "console.h"  // ConsoleGlobal owns the original modal parent window
#include "game.h"     // GameState, multiplayer state
#include "technology.h" // has_tech
#include "pulldown.h"
#include "netdaemon.h" // synch_proto
#include "strings.h"  // StringTemp, StringTable
#include "buffer.h"   // BoxSpriteParams, InterfaceBoxStyles
#include <cstring>
#include <vfw.h>

// Inferred predecessor of the fixed five-column layout in calculate().
// Both Windows builds retain this table before the picker strings. Like
// PickTech's columns_by_count, it favors wide grids. For 1..25 items,
// choose up to five columns, at least as many as rows, minimizing empty
// cells and breaking ties toward more columns. No direct reader is known.
// RECOVERY_OBJECT: v1 0x00686D84 ?ProdPickerColumnsByCount@@3PAHA
int ProdPickerColumnsByCount[26] = {
    0,
    1, 2, 3, 4, 5,
    3, 4, 4, 3, 5,
    4, 4, 5, 5, 5,
    4, 5, 5, 5, 5,
    5, 5, 5, 5, 5
};

void __cdecl slide_show(GraphicWin *window, int mode);
void __cdecl slide_hide(GraphicWin *window, int mode);
void __cdecl scroll_show(GraphicWin *window, Scroll *scroll);
void __cdecl scroll_hide(GraphicWin *window, Scroll *scroll);

/*
Purpose: Step the receiver back to the subobject ??_GProdPicker@@UAEPAXI@Z
         expects, then forward unchanged.
// ORIGINAL: 0x00421970 ??_GProdPicker@@WEEE@AEPAXI@Z 0x00421970-0x0042197B BYTE_EXACT
// symbol    ??_EProdPicker@@WEEE@AEPAXI@Z
// CORRECTED from ??3ProdPicker@@SAXPAXI@Z
//   11 bytes, `sub ecx, 0x444; jmp 0x004213A0` into
//   ??_GProdPicker@@UAEPAXI@Z, which executes `ret 4`; no stack access
//   and the receiver stays in ECX. `WEEE@` re-demangles to
//   adjustor{1092} and 1092 == 0x444, the constant subtracted
// size      11 bytes
// prototype
// callers   0   call targets   0
// kind      game
// flags     sp_ready;purged_ok
// calls     (none)
Return Value: the forwarded call's
Status: Complete
*/

// The three 0x30-byte blocks at 0xA780/0xA7B0/0xA7E0 - read once as unnamed
// "generic sub-objects" staged through a computed adjustor - are StringLists
// (see prodpicker.h): prod_picker_unknown_a7_block's store sequence is
// StringList's compiler-emitted construction, stage for stage. The helper
// and basepop.cpp's hand copies of the tables (BasePopVbtable,
// BasePopStageTables6693A0/6698C0) are gone; prod_a_/prod_b_/prod_c_ build
// from the declaration.

/*
// ORIGINAL: 0x00492420 ??0ProdPicker@@QAE@XZ 0x00492420-0x004926AD;0x00658B70-0x00658C09 BYTE_EXACT
// TRIED: register allocation - compiled body agrees on the SEH prologue
//            (7/7) then diverges at the push ebx/esi/edi save order; VC6
//            chose a different callee-save order for this body's register
//            pressure. MISMATCH, 11/127 instructions agree. The three
//            0x30-byte sub-objects at 0xA780/0xA7B0/0xA7E0 were reproduced
//            at their raw offset (prod_picker_unknown_a7_block) until the
//            StringList identification; the per-block instruction
//            SCHEDULING (which register holds the vtable pointer, when it
//            gets reloaded) varies between the three in the image in a way
//            plain repeated C++ does not reproduce.
// TRIED: real declared members (Sprite[3]/Font x4/Time/FlatButton[9]/
//            Scroll/Caviar) built implicitly instead of placement-new
//            measured WORSE, 8/127 against the raw-storage baseline's 11/127.
//            That byte-only experiment is superseded: the class now has a
//            verified same-size typed layout and real lifetime, so the lower
//            constructor score is retained as a restoration obligation rather
//            than a reason to keep explicit placement-new.
// size      806 bytes
// prototype void (__thiscall ??0ProdPicker@@QAE@XZ)(ProdPicker* this)
// callers   1   call targets   7
// kind      game
// flags     frame;sp_ready;purged_ok
// calls     0x005D4CF0 0x006051D0 0x006161D0 0x00616DA0 0x00618EA0 0x006456E4 0x006457C2
*/
// C++ constructs the GraphicWin base before these typed members;
// declaration order follows the image's subobject order. Their destructors
// similarly own teardown after this destructor body.
ProdPicker::ProdPicker() {
    field_A830_ = 0x86;
    field_A834_ = 0x86;
    field_A14_ = 0;
    default_row_height_ = 0x6C;
    field_A83C_ = 0x5E;
}

/*
Purpose: Close the picker - clear the field at 0xA14 that marks it live, then
         run the GraphicWin close it inherits.
// ORIGINAL: 0x004926B0 ?close@ProdPicker@@QAEXXZ 0x004926B0-0x004926BF BYTE_EXACT
// size      15 bytes
// prototype void (__thiscall ?close@ProdPicker@@QAEXXZ)(ProdPicker* this)
// callers   2   call targets   0
// kind      game
// flags     sp_ready;purged_ok
// calls     (none)
Return Value: n/a
Status: Complete
*/
void ProdPicker::close() {
    field_A14_ = 0;
    GraphicWin::close();
}

// Superseded seed deleted; seed paths below are historical Git provenance.
// ORIGINAL: 0x004926C0 ?show@ProdPicker@@QAEXH@Z 0x004926C0-0x00492735 FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["src/recovered/units/004926c0.cpp", "Pinned original coordinator review: actual label-pointer dereference, camera word3F48F5C3, static cdecl callback ABI, row-end clamps and modal-parent/button suppression order."], "reason": "Recover ProdPicker owner behavior through existing window bases, owned StringLists/controls and typed Base/Caviar camera state; preserve historical seed identity and extents as restoration obligations, not current match claims."}
// symbol    ?show@ProdPicker@@UAEXH@Z
void ProdPicker::show(int) {
    if (is_visible() != 0) return;

    if (queue_slot_ != 0) {
        TutWinBaseWindow.flatButtons_[20].set_pressed_visual(1);
        TutWinBaseWindow.flatButtons_[20].redraw();
    }
    if (TutWinBaseWindow.is_visible() == 0)
        slide_show(this, 0);
    if (visible_capacity_ < production_count_)
        scroll_show(this, &scroll_);
    Win::show(2);
}

// Superseded seed deleted; seed paths below are historical Git provenance.
// ORIGINAL: 0x00492740 ?hide@ProdPicker@@QAEXXZ 0x00492740-0x004927B1 FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["src/recovered/units/00492740.cpp", "Pinned original coordinator review: actual label-pointer dereference, camera word3F48F5C3, static cdecl callback ABI, row-end clamps and modal-parent/button suppression order."], "reason": "Recover ProdPicker owner behavior through existing window bases, owned StringLists/controls and typed Base/Caviar camera state; preserve historical seed identity and extents as restoration obligations, not current match claims."}
// symbol    ?hide@ProdPicker@@UAEXXZ
void ProdPicker::hide() {
    if (is_visible() == 0) return;

    if (queue_slot_ != 0) {
        TutWinBaseWindow.flatButtons_[20].set_pressed_visual(0);
        TutWinBaseWindow.flatButtons_[20].redraw();
    }
    if (visible_capacity_ < production_count_)
        scroll_hide(this, &scroll_);
    if (TutWinBaseWindow.is_visible() == 0)
        slide_hide(this, 0);
    Win::hide();
}

// WORKAROUND(inline): budget pads for draw_item. The image expands the
// prod_c_ current_text -> current_entry pair twice and then calls
// current_entry from prod_b_'s current_text (pass-2 room runs out there);
// ours has room to spare, so the original spent more /Ob2 budget before it
// than this body does. 15 charged sites at the function head with the dead
// list store below (14 or fewer expand prod_b_'s current_entry, 16 shift
// later sites); the real inline sites are still unknown.
static int prodpicker_pad_sink;
static inline void prodpicker_pad(int v) {
    if (v == 1) prodpicker_pad_sink = v;
    if (v == 2) prodpicker_pad_sink = 5;
    if (v == 3) prodpicker_pad_sink = v + 1;
    if (v == 4) prodpicker_pad_sink = 9;
}

// Preview rotation and model scale share the two float literals in BaseWin::draw_production.
// RECOVERY_LITERAL: v2 merged 0x0066AA2C 0x0066AA30 __real@4@3ff98ee7a70000000000 0x004927C0
// RECOVERY_LITERAL: v2 merged 0x0066AA30 0x0066AA34 __real@4@3ff4b780340000000000 0x004927C0
// ORIGINAL: 0x004927C0 ?draw_item@ProdPicker@@QAEXHH@Z 0x004927C0-0x00492F9F BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["source:src/unrecovered/004927c0.cpp", "source:src/prodpicker.h", "source:src/stringstruct.h", "source:src/buffer.h", "source:src/sprite.h", "source:src/veh.h"], "reason": "Paint production-picker cells through typed item lists, buffer/base services, sprite tables and Caviar rendering; preserve observed wrapped icon and panel-style data views."}
// TRIED: direct translation of Ghidra's (already-clean) pseudocode into RD()-based offset access, matching the bounds check / grid position calc / set_clip+ box_sprite / three seek-list blocks / mandate_color+wrap_cent name draw / veh_fake+veh_draw+Caviar render-or-Sprite::draw_mono branch / veh_cost string; MISMATCH #0 (prologue/frame) not chased further. Typed source now measures 583 compiled instructions versus 672 original, with first divergence in stack-frame setup. The original sign-based icon dispatch conflicts with the positive IDs visible from StringList::current_id(); this source preserves the ID unchanged and leaves that producer/consumer discrepancy unresolved.
void ProdPicker::draw_item(int item, int update) {
    if ((item < first_visible_ || item >= first_visible_ + visible_capacity_) != 0) return;
    // WORKAROUND(inline): see prodpicker_pad.
    prodpicker_pad(0);
    prodpicker_pad(0);
    prodpicker_pad(0);
    prodpicker_pad(0);
    prodpicker_pad(0);
    prodpicker_pad(0);
    prodpicker_pad(0);
    prodpicker_pad(0);
    prodpicker_pad(0);
    prodpicker_pad(0);
    prodpicker_pad(0);
    prodpicker_pad(0);
    prodpicker_pad(0);
    prodpicker_pad(0);
    prodpicker_pad(0);

    // Function scope: the image gives it a slot of its own ([ebp-0x38]);
    // block-local it packed with the vehicle arm's float temporaries.
    BOOL has_cost;
    // One size for both arms: the image keeps it in one slot ([ebp-0x18]).
    int size;
    RECT cell;
    set_rectangle_dimensions(&cell, 0x17, 0, cell_width_, row_height_);
    // WORKAROUND(decl): the image homes `item - first` in color's slot
    // ([ebp-0x1c]); reusing color for it reproduces that (24 -> 20 rows).
    int color = item - first_visible_;
    offset_rect(&cell, color % column_count_ * cell_width_,
                color / column_count_ * row_height_);
    offset_rect(&cell, 4, 4);
    cell.right -= 3;
    cell.bottom -= 3;
    RECT update_area = cell;

    set_clip(&cell);
    box_sprite(&cell, &InterfaceBoxStyles[selected_item_ == item ? 2 : 0]);
    if (item >= production_count_) return;

    cell.left++;
    cell.right--;
    cell.top++;
    cell.bottom--;

    // WORKAROUND(decl): a dead ClassList field store anywhere before the
    // second seek_pos expansion gives that expansion the image's negative-arm
    // tail (`mov ecx,[count]; mov eax,ebx; add eax,ecx`) under the shared
    // walk counter of ClassList::seek_pos (944e770084), while the first and
    // third keep `mov eax,[count]; add eax,ebx`. Any of head_/current_/
    // entry_count_/current_position_ of any of the three lists works before
    // the second site, none after it; other members, locals and reads do
    // not. It shifts the /Ob2 budget by one pad (15 above). The original
    // statement it stands for is unknown (the Mac calls seek_pos out of line
    // three times in a row).
    prod_c_.current_ = prod_c_.current_;
    prod_a_.seek_pos(item);
    prod_c_.seek_pos(item);
    prod_b_.seek_pos(item);

    int id = prod_a_.current_id();
    const uint32_t flags = prod_a_.current_flags();
    if (!(flags & 0x20)) id = -id;
    StringTemp[0] = 0;
    color = mandate_color(flags & 0xF);
    StringTemp[1] = 0;
    set_text_color(color, -1, 1, 1);
    set_font(&font1_, 0, 0, 0);

    RECT area = cell;
    area.bottom = area.top + font_line_advance(font1_) * 3;
    offset_rect(&area, 0, 5);
    wrap_cent(prod_a_.current_text(), &area);

    font3_.unk_1_ = 3;
    set_text_color(0xA1, -1, 1, 1);
    set_font(&font3_, 0, 0, 0);
    area = cell;
    area.left += 2;
    area.right -= 2;
    area.top = area.bottom - wrap_height(
        prod_c_.current_text(),
        area.right - area.left);
    wrap_cent(prod_c_.current_text(), &area);
    area.bottom = area.top;
    area.top -= font_line_advance(font3_);
    // Image 0x00492BC5: one head test (the receiver formed before it) that
    // also skips write_cent_l's null test: StringList::current_text, its
    // current_entry called out of line (0x00402530).
    write_cent_l(prod_b_.current_text(), &area);

    if (id >= 0) {
        size = row_height_ * 2 / 3;
        const int model = size * 75 / 100;
        const int veh_id = veh_fake(id, BaseCurrent->faction_id_current);
        if (selected_item_ == item) {
            color = blink_color_;
        } else {
            color = 0;
        }
        MapWinCaptionScale = size;
        MapWinCaptionDivisor = 100;
        if (veh_draw(this, veh_id,
                     (cell.right - cell.left) / 2 - size / 2 + cell.left,
                     (cell.bottom - cell.top) / 2 - model / 2 + cell.top,
                     1, 0xCC, 0)) {
            caviar_.reset_objects();
            vehdraw_construct_vehicle(veh_id, &caviar_);
            caviar_.set_scaling(size * 0.000699999975040555f);
            caviar_.set_scene_rotation((color + 0x1E) * 0.017444444820284843f, 0, 0);
            caviar_.render(this, (cell.right - cell.left) / 2 + cell.left,
                           (cell.bottom - cell.top) / 2 + cell.top, 0);
        }
        MapWinCaptionScale = -1;
        MapWinCaptionDivisor = -1;
        veh_cost(id, BaseIDCurrentSelected, &has_cost);
        if (has_cost) {
            set_font(&font3_, 0, 0, 0);
            set_text_color(0xFA, -1, 1, 1);
            StringTemp[0] = 0;
            strcat(StringTemp, label_get(185));
            strcat(StringTemp, " +");
            const int factor = prototype_factor(id);
            char number[80];
            itoa(factor, number, 10);
            strcat(StringTemp, number);
            say_percent();
            write_cent_l(StringTemp, &cell);
        }
    } else {
        id = -id;
        size = row_height_ * 3 / 7;
        if (id < 70) {
            g_FACILITY_ICON_SPRITES[id].draw_mono(this,
                (cell.right - cell.left) / 2 - size / 2 + cell.left,
                (cell.bottom - cell.top) / 2 - size / 2 + cell.top,
                color, size, g_FACILITY_ICON_SPRITES[0].width());
        } else {
            g_SECRET_PROJECT_ICON_SPRITES[id - 70].draw_mono(this,
                (cell.right - cell.left) / 2 - size / 2 + cell.left,
                (cell.bottom - cell.top) / 2 - size / 2 + cell.top,
                color, size, g_SECRET_PROJECT_ICON_SPRITES[0].width());
        }
    }

    if (selected_item_ == item) box(&cell, 0xFF, 0xFF);
    // Buffer::restore_clip: the image forms &rect2_ off the Buffer base
    // (`lea edx,[edi+0x30]`), as the Mac's set_clip(buffer + 0x30).
    restore_clip();
    if (update) soft_update(&update_area);
}

// The inline edbc_unit/edbc_fac switches keep their tables after the body.
// TMPASSOC switch_targets 0x00492FA0 0x00493A70 0x00493A94 0x004934B8
// TMPASSOC switch_targets 0x00492FA0 0x00493A94 0x00493AA4 0x0049389C
// TMPASSOC switch_selector 0x00492FA0 0x00493AA4 0x00493AE6 0x00493896
// RECOVERY_ASSOCIATED: v1 switch_targets 0x00492FA0 0x00493A70 0x00493A94 0x004934B8
// RECOVERY_ASSOCIATED: v1 switch_targets 0x00492FA0 0x00493A94 0x00493AA4 0x0049389C
// RECOVERY_ASSOCIATED: v1 switch_selector 0x00492FA0 0x00493AA4 0x00493AE6 0x00493896
// ORIGINAL: 0x00492FA0 ?calculate@ProdPicker@@QAEXXZ 0x00492FA0-0x00493A6D FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["git:276d612614085e5d57743cf8cc92903d9468e346:src/unrecovered/00492fa0.cpp", "Pinned original coordinator review: actual label-pointer dereference, camera word3F48F5C3, static cdecl callback ABI, row-end clamps and modal-parent/button suppression order."], "reason": "Recover ProdPicker owner behavior through existing window bases, owned StringLists/controls and typed Base/Caviar camera state; preserve historical seed identity and extents as restoration obligations, not current match claims."}
// TRIED: void return confirmed (0,1,2,3 are switch-derived flag bits; 9999/999999 are itoa() display clamps, not status codes - the single `ret` has no `mov eax,K` before it, eax at exit is whatever Font::init() last returned). Structural transcription via named ProdPicker::field_XXXX_ members instead of raw pointer casts didn't close the divergence; prologue shape differs (#0 push vs sub) from local layout, not a wrong op.
// RECOVERY_LITERAL: v2 merged 0x00682E9C 0x00682E9E ??_C@_01GFI@?$CI?$AA@ 0x00492FA0
// RECOVERY_LITERAL: v1 0x00686DF0 0x00686DF2 $SG62387 0x00492FA0
// RECOVERY_LITERAL: v2 merged 0x00682E98 0x00682E9A ??_C@_01KMMP@?$CJ?$AA@ 0x00492FA0
// RECOVERY_LITERAL: v1 0x00686DF4 0x00686DF6 $SG62391 0x00492FA0
// RECOVERY_LITERAL: v1 0x00686DF8 0x00686DFA $SG62392 0x00492FA0
// RECOVERY_LITERAL: v2 merged 0x00682820 0x00682822 ??_C@_01FCOA@?5?$AA@ 0x00492FA0
// RECOVERY_LITERAL: v1 0x00686DFC 0x00686DFE $SG62425 0x00492FA0
// RECOVERY_LITERAL: v1 0x00686E00 0x00686E02 $SG62426 0x00492FA0
void ProdPicker::calculate() {
    int has_proto_cost = 0;
    const int base_id = BaseIDCurrentSelected;
    char name[256];
    char stats[256];
    char effect[256];
    char active[80];
    char queued[80];

    prod_a_.init(0);
    prod_b_.init(0);
    prod_c_.init(0);
    production_count_ = 0;
    selected_item_ = -1;
    first_visible_ = 0;

    const int queued_id = BaseCurrent->queue_production_id[queue_slot_];
    const int last_id = BaseCurrent->production_id_last;
    proto_sort(picker_faction_);

    // A faction with any researched prerequisite above its current weapon,
    // armor, or chassis technology receives the editor's upgrade action.
    int found = 0;
    int i;
    for (i = 0; i < MaxWeaponNum; i++) {
        if (Weapon[i].offense_rating > 1 && has_tech(Weapon[i].preq_tech, picker_faction_)) {
            found = 1;
            break;
        }
    }
    for (i = 0; !found && i < MaxArmorNum; i++) {
        if (Armor[i].defense_rating > 1 && has_tech(Armor[i].preq_tech, picker_faction_)) {
            found = 1;
        }
    }
    for (i = 0; !found && i < MaxChassisNum; i++) {
        if (Chassis[i].speed > 1 && has_tech(Chassis[i].preq_tech, picker_faction_)) {
            found = 1;
        }
    }

    for (i = 0; i < 128; i++) {
        const int id = ProtoSortIds[i];
        if (!veh_avail(id, picker_faction_, BaseIDCurrentSelected)) continue;

        int flags = 0;
        name[0] = 0;
        strcat(name, VehPrototypes[id].veh_name);
        if (GameDataStateStorage.fields_.game_state_ & 0x80) {
            paren_on(name);
            itoa(PlayersData[picker_faction_].proto_id_active[id], active, 10);
            strcat(name, active);
            strcat(name, "/");
            itoa(PlayersData[picker_faction_].proto_id_queue[id], queued, 10);
            strcat(name, queued);
            paren_off(name);
        }

        stats[0] = 0;
        int cost = cost_factor(BaseCurrent->faction_id_current, 1, -1)
            * VehPrototypes[id].cost;
        int proto_cost = cost_factor(BaseCurrent->faction_id_current, 1, -1)
            * veh_cost(id, BaseIDCurrentSelected, &has_proto_cost);
        if (BaseCurrent->surplus[RSC_MINERALS] <= 0) {
            strcat(stats, "-");
            strcat(stats, label_get(67));
            strcat(stats, "-");
        } else {
            if (!queue_slot_) {
                if (base_making(id, BaseIDCurrentSelected)
                        != base_making(last_id, BaseIDCurrentSelected)
                    && PlayersData[picker_faction_].diff_level > 1) {
                    const int minerals =
                        BaseCurrent->minerals_accumulated_2 > static_cast<int>(Rules.retool_exemption)
                        ? (BaseCurrent->minerals_accumulated_2 - static_cast<int>(Rules.retool_exemption))
                            * (100 - static_cast<int>(Rules.retool_pct_pen_prod_chg)) / 100
                            + static_cast<int>(Rules.retool_exemption)
                        : BaseCurrent->minerals_accumulated_2;
                    cost -= minerals;
                    proto_cost -= minerals;
                } else {
                    cost -= BaseCurrent->minerals_accumulated_2;
                    proto_cost -= BaseCurrent->minerals_accumulated_2;
                }
            }
            char turns[80];
            itoa(range((BaseCurrent->surplus[RSC_MINERALS] + proto_cost - 1)
                        / BaseCurrent->surplus[RSC_MINERALS], 0, 999999),
                  turns, 10);
            strcat(stats, turns);
            if (cost != proto_cost && VehPrototypes[id].plan != 8) {
                paren_on(stats);
                char retool[80];
                itoa(range((BaseCurrent->surplus[RSC_MINERALS] + cost - 1)
                            / BaseCurrent->surplus[RSC_MINERALS], 0, 999999),
                      retool, 10);
                strcat(stats, retool);
                paren_off(stats);
            }
            strcat_space(stats);
            strcat(stats, label_get(49));
        }

        effect[0] = 0;
        say_stats_3(effect, id);
        if (has_proto_cost) flags = 0x80;
        {
            const int kind = edbc_unit(id) | flags | 0x20;
            StringList *list = &prod_a_;
            list->pending_text_ = name;
            list->field_20_ = kind;
            list->field_24_ = 0;
            list->add(id);
        }
        {
            StringList *list = &prod_b_;
            list->pending_text_ = stats;
            list->field_20_ = 0;
            list->field_24_ = 0;
            list->add(0);
        }
        {
            StringList *list = &prod_c_;
            list->pending_text_ = effect;
            list->field_20_ = 0;
            list->field_24_ = 0;
            list->add(0);
        }
        if (id == queued_id) selected_item_ = production_count_;
        production_count_++;
    }

    for (i = 1; i < MaxFacilityNum; i++) {
        if (!facility_avail(i, BaseCurrent->faction_id_current, base_id, queue_slot_)) continue;

        name[0] = 0;
        if (i == 1) {
            paren_on(name);
            strcat(name, label_get(140));
            paren_off(name);
            strcat_space(name);
        }
        strcat(name, table_text(Facility[i].name));

        stats[0] = 0;
        int cost = cost_factor(BaseCurrent->faction_id_current, 1, -1) * Facility[i].cost;
        if (!queue_slot_) {
            if (base_making(-i, BaseIDCurrentSelected) != base_making(last_id, BaseIDCurrentSelected)
                && PlayersData[picker_faction_].diff_level > 1) {
                cost -= BaseCurrent->minerals_accumulated / 2;
            } else {
                cost -= BaseCurrent->minerals_accumulated;
            }
        }
        if (i == 0x45) {
            char half[80];
            itoa(range((BaseCurrent->surplus[RSC_MINERALS] + 1) / 2, 0, 9999), half, 10);
            strcat(stats, half);
            strcat_space(stats);
            strcat(stats, label_get(36));
            strcat_space(stats);
            strcat(stats, label_get(153));
        } else {
            const int surplus = BaseCurrent->surplus[RSC_MINERALS];
            if (surplus <= 0) {
                strcat(stats, "-");
                strcat(stats, label_get(67));
                strcat(stats, "-");
            } else {
                char turns[80];
                itoa((cost + surplus - 1) / surplus, turns, 10);
                strcat(stats, turns);
                strcat_space(stats);
                strcat(stats, label_get(49));
            }
        }

        effect[0] = 0;
        if (strlen(StringTable.get(Facility[i].effect))) {
            strcat(effect, table_text(Facility[i].effect));
        }
        {
            const int kind = edbc_fac(i) | 0x10;
            StringList *list = &prod_a_;
            list->pending_text_ = name;
            list->field_20_ = kind;
            list->field_24_ = 0;
            list->add(i);
        }
        {
            StringList *list = &prod_b_;
            list->pending_text_ = stats;
            list->field_20_ = 0;
            list->field_24_ = 0;
            list->add(0);
        }
        {
            StringList *list = &prod_c_;
            list->pending_text_ = effect;
            list->field_20_ = 0;
            list->field_24_ = 0;
            list->add(0);
        }
        if (-i == queued_id) selected_item_ = production_count_;
        production_count_++;
    }

    if (production_count_) {
        panel_width_ = TutWinBaseWindow.pixel_width();
        panel_height_ = TutWinBaseWindow.pixel_height();
        const int avail = panel_width_ - 0x51;
        column_count_ = 5;
        visible_rows_ = (WinScreenWidth > 800) + 3;
        cell_width_ = avail / column_count_;
        row_height_ = default_row_height_;
        column_count_ = avail / cell_width_;
        visible_capacity_ = column_count_ * visible_rows_;
        font1_.init(DefaultFontFace, 0xC, 1);
        int size = cell_width_ / 15;
        if (size < 0x18) size = 0x18;
        font2_.init(DefaultFontFace, size, 1);
        size = cell_width_ / 15;
        if (size < 10) size = 10;
        font3_.init(DefaultFontFace, size, 0);
        font4_.init(DefaultFontFace, 0xE, 1);
    }
}

// RECOVERY_ASSOCIATED: v1 switch_targets 0x00493AF0 0x00493B4C 0x00493B70 0x00493B2B
// The original 0x009AB892/+0x009AB898 reads are plan and flags members of
// the 0x34-byte VehPrototypes entries, not independent address constants.
// ORIGINAL: 0x00493AF0 ?edbc_unit@ProdPicker@@QAEHH@Z 0x00493AF0-0x00493B4A FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["git:f2a0f5dd:src/unrecovered/00493af0.cpp", "source:src/veh.h:VehPrototype"], "reason": "Recover prototype category selection through the source-owned prototype array and its named plan/flags members."}
int ProdPicker::edbc_unit(int prototype_id) {
    if (prototype_id >= 0x40 && (VehPrototypes[prototype_id].flags & 4) == 0)
        return 1;
    switch (VehPrototypes[prototype_id].plan) {
    case 3: case 7: case 8:
        return 0;
    case 9: case 10:
        return 2;
    case 11:
        return 1;
    default:
        return 3;
    }
}

// The production editor groups facilities into four display categories.
// RECOVERY_ASSOCIATED: v1 switch_targets 0x00493B70 0x00493BB4 0x00493BC4 0x00493B94
// RECOVERY_ASSOCIATED: v1 switch_selector 0x00493B70 0x00493BC4 0x00493C06 0x00493B8E
// ORIGINAL: 0x00493B70 ?edbc_fac@ProdPicker@@QAEHH@Z 0x00493B70-0x00493BB3 FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["git:f2a0f5dd:src/recovered/units/00493b70.cpp", "source:src/prodpicker.h"], "reason": "Home the category mapping in the real ProdPicker owner; this method reads no object storage and needs no fixed-image binding."}
int ProdPicker::edbc_fac(int facility_id) {
    if (facility_id >= 0x46) return 1;
    switch (facility_id) {
    case 4: case 0x1B: case 0x1C: case 0x1D: case 0x1E: case 0x44:
        return 3;
    case 3: case 0x1F: case 0x20:
        return 0;
    case 8: case 0xF: case 0x10: case 0x11:
        return 1;
    default:
        return 2;
    }
}

/*
Purpose: Unknown; the legacy implementation ignores its arguments and returns 1.
// ORIGINAL: 0x00493C10 ?UNK1@ProdPicker@@QAEHH@Z 0x00493C10-0x00493C18 BYTE_EXACT
// size      8 bytes
// prototype int (__thiscall ?UNK1@ProdPicker@@QAEHH@Z)(ProdPicker* this, int)
// callers   0   call targets   0
// kind      game
// flags     hidden;sp_ready;purged_ok
// calls     (none)
Return Value: 1, always
Status: Complete
*/
int ProdPicker::UNK1(int) {
    return 1;
}

// The constructor owns a Scroll at +0x7120, currently explicit storage to
// preserve construction order. Wheel events are delivered to that object.
// ORIGINAL: 0x00493C20 ?on_mousewheel@ProdPicker@@QAEXH@Z 0x00493C20-0x00493C68 FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["git:b2de7f29042d247ee9b448c814029bbbbc35f230:src/recovered/units/00493c20.cpp", "source:src/prodpicker.h", "source:src/scroll.h"], "reason": "Dispatch each wheel step through the real embedded Scroll. Preserve the original wrapped negative count and its nonpositive INT_MIN no-step path; retain the original identity, spans, historical claim and virtual member ABI."}
// symbol    ?on_mousewheel@ProdPicker@@UAEXH@Z
// Current virtual override emits UAE; retain the catalogued QAE identity above.
// kind      game
void ProdPicker::on_mousewheel(int delta) {
    if (delta < 0) {
        const int count = static_cast<int>(
            0U - static_cast<unsigned int>(delta));
        if (count > 0) {
            Scroll *const scroll = &scroll_;
            int remaining = count;
            do {
                scroll->on_mousewheel_down(1);
            } while (--remaining != 0);
        }
    } else if (delta > 0) {
        Scroll *const scroll = &scroll_;
        int remaining = delta;
        do {
            scroll->on_mousewheel_up(1);
        } while (--remaining != 0);
    }
}

// ORIGINAL: 0x00493C70 ?on_redraw@ProdPicker@@QAEXXZ 0x00493C70-0x00493CA6 BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["git:b2de7f29042d247ee9b448c814029bbbbc35f230:src/recovered/00493c70.cpp"], "reason": "Home the redraw callback in ProdPicker; it repaints exactly the currently visible item interval through the typed draw_item operation. Superseded scaffold retired at user request; historical claims and seed findings are transferred, not freshly granted. Current matching/restoration and any documented unfinished stages remain obligations."}
// kind      game
// symbol    ?on_redraw@ProdPicker@@UAEXXZ
void ProdPicker::on_redraw() {
    int item = static_cast<int>(first_visible_);
    for (; item < first_visible_ + visible_capacity_; ++item) {
        draw_item(item, 0);
    }
}

// ORIGINAL: 0x00493CB0 ?on_scrolled@ProdPicker@@QAEXHH@Z 0x00493CB0-0x00493E6F BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["source:src/recovered/units/00493cb0.cpp", "source:src/prodpicker.h", "source:src/buffer.h", "source:src/win.h", "pinned original own table 0x0066A250, pointer word at +0xC0, identifies original entry 0x00493CB0", "source:src/win.h inherited virtual interface; actual emitted method ?vslot_48@ProdPicker@@UAEXHH@Z in primary Win table ??_7ProdPicker@@6BWin@@@"], "reason": "Scroll the displayed item window using measured picker geometry, its real Buffer blit operation, draw_item, and inherited redraw virtual. The original own Win table binds this entry as virtual slot 48. Use genuine member dispatch, not an opaque redirect; retain the catalogued original spelling as historical evidence. The previous on_scrolled definition is the class slot-48 target; renaming connects the unchanged body to its real virtual slot."}
// symbol    ?on_scrolled@ProdPicker@@UAEXHH@Z
void ProdPicker::on_scrolled(int, int position) {
    const int oldPosition = first_visible_;
    first_visible_ = column_count_ * position;
    // ABS of the difference: the macro's negative arm compiles to the
    // reversed subtraction, so an INT_MIN distance stays negative.
    int distance = ABS(first_visible_ - oldPosition);
    if (distance > column_count_) {
        redraw();
    } else if (first_visible_ < oldPosition) {
        // The list moves down one row: the rows are copied from the list
        // rectangle to a copy of it shifted by a row, and the vacated first
        // row is redrawn. The shifted copy is the rectangle the image keeps
        // in memory (0x10 frame); the list rectangle itself folds away.
        RECT list;
        RECT moved;
        restore_clip();
        set_rectangle_dimensions(&list, 0x15, 4, cell_width_ * column_count_ + 2,
                                 (visible_rows_ - 1) * row_height_);
        list.right += 2;
        moved = list;
        offset_rect(&moved, 0, row_height_);
        copy(this, list.left, list.top, moved.left, moved.top,
             moved.right - moved.left, moved.bottom - moved.top);

        for (int item = first_visible_; item < first_visible_ + column_count_;
             ++item) {
            draw_item(item, 0);
        }
    } else if (first_visible_ > oldPosition) {
        // The list moves up one row: the shifted copy is now the source.
        RECT list;
        RECT moved;
        restore_clip();
        set_rectangle_dimensions(&list, 0x15, 4, cell_width_ * column_count_ + 2,
                                 (visible_rows_ - 1) * row_height_);
        list.right += 2;
        moved = list;
        offset_rect(&moved, 0, row_height_);
        copy(this, moved.left, moved.top, list.left, list.top,
             list.right - list.left, list.bottom - list.top);

        const int first = (visible_rows_ - 1) * column_count_
            + first_visible_;
        for (int item = first; item < column_count_ + first; ++item) {
            draw_item(item, 0);
        }
    }
    soft_update();
}

/*
Purpose: ?on_scrolling@ProdPicker@@QAEXHH@Z - dispatch to slot 0xc0 of this object's OWN
         vtable, forwarding 2 argument(s).
// ORIGINAL: 0x00493E70 ?on_scrolling@ProdPicker@@QAEXHH@Z 0x00493E70-0x00493E87 BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["pinned original own table 0x0066A250, pointer word at +0xC4, identifies original entry 0x00493E70", "source:src/win.h inherited virtual interface; actual emitted method ?vslot_49@ProdPicker@@UAEXHH@Z in primary Win table ??_7ProdPicker@@6BWin@@@"], "reason": "The original own Win table binds this entry as virtual slot 49. Use genuine member dispatch, not an opaque redirect; retain the catalogued original spelling as historical evidence."}
// symbol    ?on_scrolling@ProdPicker@@UAEXHH@Z
// size      23 bytes
// prototype void (__thiscall ?on_scrolling@ProdPicker@@QAEXHH@Z)(ProdPicker* this, int, int)
// callers   0   call targets   0
// kind      game
// flags     frame;sp_ready;purged_ok
// calls     (none)
// indirect  0x00493E7D
Return Value: n/a
Status: Complete
*/
void ProdPicker::on_scrolling(int code, int position) {
  on_scrolled(code, position);
}

/*
Purpose: Unknown; the legacy implementation ignores its arguments and returns.
// ORIGINAL: 0x00493E90 ?on_mouse_move@ProdPicker@@QAEXHH@Z 0x00493E90-0x00493E93 BYTE_EXACT
// symbol    ?on_mouse_move@ProdPicker@@UAEXHH@Z
// size      3 bytes
// prototype void (__thiscall ?on_mouse_move@ProdPicker@@QAEXHH@Z)(ProdPicker* this, int, int)
// callers   0   call targets   0
// kind      game
// flags     hidden;sp_ready;purged_ok
// calls     (none)
Return Value: n/a
Status: Complete
*/
void ProdPicker::on_mouse_move(int, int) {
}

// Superseded seed deleted; seed paths below are historical Git provenance.
// ORIGINAL: 0x00493EA0 ?on_right_click@ProdPicker@@QAEXHH@Z 0x00493EA0-0x0049419F;0x00658C09-0x00658C1E FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["src/recovered/units/00493ea0.cpp", "Pinned original coordinator review: actual label-pointer dereference, camera word3F48F5C3, static cdecl callback ABI, row-end clamps and modal-parent/button suppression order."], "reason": "Recover ProdPicker owner behavior through existing window bases, owned StringLists/controls and typed Base/Caviar camera state; preserve historical seed identity and extents as restoration obligations, not current match claims."}
// symbol    ?on_right_click@ProdPicker@@UAEXHH@Z
void ProdPicker::on_right_click(int x, int y) {
    PullDown menu;
    on_left_click(x, y);
    client_to_screen(&x, &y);

    // The seek result is ignored: a failed bound leaves the cursor where it
    // was and the flag test still reads it.
    prod_a_.seek_pos(selected_item_);
    const uint32_t flags = prod_a_.current_flags();
    const int productionId = (flags & 0x20) != 0
        ? prod_a_.current_id() : -1;

    menu.init();
    if (queue_slot_ == 0)
        menu.add_item(5, StringTable.get(Labels.strings_ptr[0x1148 / 4]));
    menu.add_item(4, StringTable.get(Labels.strings_ptr[0x1144 / 4]));
    // Faction-designed prototypes (id >= 0x40) always offer the obsolete row.
    if (productionId >= 0
        && (productionId >= 0x40
            || (Weapon[VehPrototypes[productionId].weapon_id].offense_rating >= 0
                && productionId != 0x0F))) {
        menu.add_item(1, StringTable.get(Labels.strings_ptr[0xE40 / 4]));
    }
    if (!IsMultiplayerNet)
        menu.add_item(3, StringTable.get(Labels.strings_ptr[0x1140 / 4]));
    menu.add_item(2, StringTable.get(Labels.strings_ptr[0x8FC / 4]));
    menu.show(x, y, 0);

    const int selectedItem = menu.get_selected();
    // Native's signed upper-bound check admits cancellation (-1), whose
    // items_[-1].id is GraphicWin's word at +0xA0C (original behaviour).
    const uint32_t action = selectedItem < 0x40
        ? static_cast<uint32_t>(menu.item_id(selectedItem)) : 0xffffffffU;

    // Original SUB EAX,1 wraps for every 32-bit callback/item word.
    switch (action - 1U) {
    case 0:
    {
        VehPrototypes[productionId].obsolete_factions |=
            static_cast<uint8_t>(1U << BaseCurrent->faction_id_current);
        synch_proto(productionId);
        calculate();
        redraw();
        break;
    }
    case 1:
        on_button_clicked(0);
        break;
    case 2:
    {
        for (int proto = 0; proto < MaxVehProtoNum; ++proto) {
            if (VehPrototypes[proto].flags & PROTO_ACTIVE)
                VehPrototypes[proto].obsolete_factions &= static_cast<uint8_t>(
                    ~(1U << BaseCurrent->faction_id_current));
        }
        calculate();
        redraw();
        break;
    }
    case 3:
        on_button_clicked(5);
        break;
    case 4:
        on_button_clicked(-1);
        break;
    default:
        break;
    }
}

// ORIGINAL: 0x004941C0 ?on_left_click@ProdPicker@@QAEXHH@Z 0x004941C0-0x0049422F BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["source:src/recovered/units/004941c0.cpp", "source:src/prodpicker.h", "source:src/prodpicker.cpp"], "reason": "Apply the click-to-grid selection through the picker’s measured geometry and redraw both changed cells through draw_item and GraphicWin."}
// symbol    ?on_left_click@ProdPicker@@UAEXHH@Z
void ProdPicker::on_left_click(int x, int y) {
    const uint32_t oldSelection = selected_item_;
    selected_item_ = first_visible_ + (y / row_height_ * column_count_ + x / cell_width_);
    if (oldSelection != selected_item_) {
        blink_color_ = 0;
        draw_item(static_cast<int>(oldSelection), 0);
        draw_item(static_cast<int>(selected_item_), 0);
        soft_update();
    }
}

// ORIGINAL: 0x00494230 ?on_left_double_click@ProdPicker@@QAEXHH@Z 0x00494230-0x00494271 BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["git:f30e8c53a1277c18e33f96dcc5c056bdb9a890e6:src/recovered/units/00494230.cpp", "source:src/win.h:Win::on_left_click (candidate spelling for the inherited Win slot-19 callback; fresh emitted-symbol evidence is pending)", "source:src/prodpicker.h:ProdPicker::on_button_clicked"], "reason": "Home the measured left double click event in ProdPicker and forward its notification and button selection through inherited virtual behavior."}
// symbol    ?on_left_double_click@ProdPicker@@UAEXHH@Z
void ProdPicker::on_left_double_click(int x, int y) {
    on_left_click(x, y);
    if (queue_slot_ == 0) {
        on_button_clicked(-1);
    } else {
        on_button_clicked(5);
    }
}

// The legacy keyboard handler is a direct ProdPicker operation (not a Win
// virtual override). Its second argument is the key code; the first is unused.
// Superseded seed deleted; seed paths below are historical Git provenance.
// Historical seed observations (not fresh measurements or acceptance):
// TRIED: a straight port of the jump-table switch (12 case labels, two cross-case gotos folded away algebraically once traced by hand) - matches semantics and field offsets (confirmed against param_1[N] * 4 in the Ghidra dump) but the compiler's jump table shape/ordering diverges early; not chased further.
// RECOVERY_ASSOCIATED: v1 switch_targets 0x00494280 0x00494548 0x0049456C 0x004942AF
// RECOVERY_ASSOCIATED: v1 switch_selector 0x00494280 0x0049456C 0x004945B4 0x004942A9
// ORIGINAL: 0x00494280 ?on_key_click@ProdPicker@@QAEHHH@Z 0x00494280-0x00494545 FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["src/unrecovered/00494280.cpp", "Pinned original coordinator review: actual label-pointer dereference, camera word3F48F5C3, static cdecl callback ABI, row-end clamps and modal-parent/button suppression order."], "reason": "Recover ProdPicker owner behavior through existing window bases, owned StringLists/controls and typed Base/Caviar camera state; preserve historical seed identity and extents as restoration obligations, not current match claims."}
// symbol    ?on_key_click@ProdPicker@@UAEHHH@Z
int ProdPicker::on_key_click(int repeat, int key) {
    (void)repeat;
    const int oldFirst = first_visible_;
    const int oldSelection = selected_item_;

    switch (key) {
    case 0x26: // Up; keypad 8
    case 0x68:
    {
        const int step = column_count_;
        if (oldSelection < step) return 1;
        int current;
        do {
            current = selected_item_ - step;
            selected_item_ = current;
        } while (current >= visible_capacity_ + oldFirst);
        if (current < oldFirst) {
            first_visible_ = oldFirst - step;
            scroll_.set_pos(scroll_.position() - 1);
        }
        break;
    }
    case 0x28: // Down; keypad 2
    case 0x62:
    {
        const int step = column_count_;
        if (oldSelection > production_count_ - step - 1) {
            if (production_count_ <= visible_capacity_) return 1;
            scroll_.set_pos(scroll_.position() + 1);
            first_visible_ = scroll_.position() * column_count_;
        } else {
            do {
                selected_item_ += step;
            } while (selected_item_ < oldFirst);
            const int current = selected_item_;
            if (current >= visible_capacity_ + oldFirst) {
                first_visible_ = step + oldFirst;
                scroll_.set_pos(scroll_.position() + 1);
            }
        }
        break;
    }
    case 0x25: // Left; keypad 4
    case 100:
    {
        const int first = (oldSelection / column_count_) * column_count_;
        int last = first + column_count_ - 1;
        if (last >= production_count_ - 1) last = production_count_ - 1;
        selected_item_ = oldSelection - 1;
        selected_item_ = range(selected_item_, first, last);
        break;
    }
    case 0x27: // Right; keypad 6
    case 0x66:
    {
        const int first = (oldSelection / column_count_) * column_count_;
        int last = first + column_count_ - 1;
        if (last >= production_count_ - 1) last = production_count_ - 1;
        selected_item_ = oldSelection + 1;
        selected_item_ = range(selected_item_, first, last);
        break;
    }
    case 0x23: // End
        selected_item_ = production_count_ - 1;
        if (visible_capacity_ < production_count_)
            first_visible_ = (selected_item_ / column_count_ + 1)
                * column_count_ - visible_capacity_;
        scroll_.set_pos(first_visible_ / column_count_);
        break;
    case 0x24: // Home
        scroll_.set_pos(0);
        first_visible_ = 0;
        selected_item_ = 0;
        break;
    case 0x21: // Page Up
        if (production_count_ <= visible_capacity_) return 1;
        scroll_.set_pos(scroll_.position() - scroll_.paging());
        first_visible_ = column_count_ * scroll_.position();
        break;
    case 0x22: // Page Down
        if (production_count_ <= visible_capacity_) return 1;
        scroll_.set_pos(scroll_.paging() + scroll_.position());
        first_visible_ = column_count_ * scroll_.position();
        break;
    }

    if (oldFirst != first_visible_) {
        blink_color_ = 0;
        redraw();
    } else if (oldSelection != selected_item_) {
        blink_color_ = 0;
        draw_item(oldSelection, 0);
        draw_item(selected_item_, 0);
    }
    soft_update();
    return 1;
}

/*
Purpose: Unknown; the legacy implementation is a constant return that returns.
// ORIGINAL: 0x004945C0 ?on_redraw_nc@ProdPicker@@QAEXPAURECT@@H@Z 0x004945C0-0x004945C3 BYTE_EXACT
// symbol    ?on_redraw_nc@ProdPicker@@UAEXPAUtagRECT@@H@Z
// size      3 bytes
// prototype void (__thiscall ?on_redraw_nc@ProdPicker@@QAEXPAURECT@@H@Z)(ProdPicker* this, RECT*, int)
// callers   0   call targets   0
// kind      game
// flags     hidden;sp_ready;purged_ok
// calls     (none)
Return Value: n/a
Status: Complete
*/
void ProdPicker::on_redraw_nc(RECT *, int) {
}

// Superseded seed deleted; seed paths below are historical Git provenance.
// Historical seed observations (not fresh measurements or acceptance):
// TRIED: `switch(a1)` with case 2 falling through to case 7 reproduces the jump-table dispatch; MISMATCH remains in the prologue (push esi/edi ordering around the range check), not the switch body itself.
// ORIGINAL: 0x004945D0 ?on_button_clicked@ProdPicker@@QAEXH@Z 0x004945D0-0x004946A1 BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["source:src/unrecovered/004945d0.cpp"], "reason": "Recover product-selection button routing against ProdPicker selection and action members, then release modality and hide when the cancel action closes a modal picker."}
// symbol    ?on_button_clicked@ProdPicker@@UAEXH@Z
// RECOVERY_ASSOCIATED: v1 switch_targets 0x004945D0 0x004946A4 0x004946CC 0x004945E5
void ProdPicker::on_button_clicked(int button_id) {
    switch (button_id) {
    case 0:
        if (selected_item_ == static_cast<uint32_t>(-1)) return;
        selected_action_ = 1;
        break;
    case 1:
        selected_action_ = 2;
        break;
    case 3:
        selected_action_ = 3;
        break;
    case 2:
        if (selected_item_ == static_cast<uint32_t>(-1)) return;
        // The same action as case 7, written out here and again in the
        // switch's last case, not a fall-through. VC6 merges the two
        // identical endings into the last case, lays that case and the code
        // after the switch right behind this block, and puts cases 4, 5, 6,
        // -1 and -2 after the epilogue, each jumping back, as the image has.
        selected_action_ = 7;
        break;
    case 4:
        selected_action_ = 4;
        break;
    case 5:
        if (selected_item_ == static_cast<uint32_t>(-1)) return;
        selected_action_ = 5;
        break;
    case 6:
        selected_action_ = 6;
        break;
    case -1:
        selected_action_ = 0;
        break;
    case -2:
        selected_action_ = 0;
        selected_item_ = static_cast<uint32_t>(-1);
        break;
    case 7:
        selected_action_ = 7;
        break;
    default:
        return;
    }
    release_modal();
    if (queue_slot_ != 0 && (button_id == -1 || button_id == -2)) {
        hide();
    }
}

// This helper's second parameter is the target picker. The receiver is not
// used by the original operation; the supplied picker owns both mutations.
// Superseded seed deleted; seed paths below are historical Git provenance.
// ORIGINAL: 0x004946D0 ?UNK2@ProdPicker@@QAAXHPAUProdPicker@@@Z 0x004946D0-0x004946F7 FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["src/recovered/004946d0.cpp", "Pinned original coordinator review: actual label-pointer dereference, camera word3F48F5C3, static cdecl callback ABI, row-end clamps and modal-parent/button suppression order."], "reason": "Recover ProdPicker owner behavior through existing window bases, owned StringLists/controls and typed Base/Caviar camera state; preserve historical seed identity and extents as restoration obligations, not current match claims."}
// symbol    ?UNK2@ProdPicker@@SAXHPAV1@@Z
void __cdecl ProdPicker::UNK2(int, ProdPicker *picker) {
    if (picker == 0) return;
    ++picker->blink_color_;
    picker->draw_item(picker->selected_item_, 1);
}

// RECOVERY_LITERAL: v2 merged 0x0066AA40 0x0066AA44 __real@4@c00c9c40000000000000 0x00494700
// ORIGINAL: 0x00494700 ?exec@ProdPicker@@QAEHPAUBase@@HPAUGraphicWin@@H@Z 0x00494700-0x0049515F;0x00658C1E-0x00658C3E FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["git:276d612614085e5d57743cf8cc92903d9468e346:src/unrecovered/00494700.cpp", "Pinned original coordinator review: actual label-pointer dereference, camera word3F48F5C3, static cdecl callback ABI, row-end clamps and modal-parent/button suppression order."], "reason": "Recover ProdPicker owner behavior through existing window bases, owned StringLists/controls and typed Base/Caviar camera state; preserve historical seed identity and extents as restoration obligations, not current match claims."}
// TRIED: faithful field/call transcription (two local Buffer RAII objects, real BaseButton/Scroll/Caviar calls) diverges at instr #14 (lea vs xor), early prologue-area register choice; not chased further given the 2687-byte SEH-frame scope.
// symbol    ?exec@ProdPicker@@QAEHPAUBase@@HPAVGraphicWin@@H@Z
int ProdPicker::exec(Base *base, int factionId, GraphicWin *owner, int modal) {
    // Both local Buffers are real function-lifetime objects in the image. The
    // second receives the mask sprite used while the Caviar preview is set up.
    Buffer localBuffer1;
    Buffer localBuffer2;
    (void)owner;

    int status = 0;
    if (is_visible()) {
        if (modal) {
            if (queue_slot_ == 0) status = 1;
        } else if (queue_slot_ != 0) {
            status = 1;
        }
    } else {
        status = 2;
    }
    queue_slot_ = modal;

    if (status != 0) {
        if (status == 2) {
            localBuffer2.init(10, 10, 0, 0);
            TutWinBaseWindow.sprite6_.draw(
                &localBuffer2, TutWinBaseWindow.sprite6_.transparent_index(),
                0, 0, 1, 1);

            BoxSpriteParams localTemplate = InterfaceBoxStyles[0];
            localTemplate.mask_ = &localBuffer2;
            blink_color_ = 0;
            picker_faction_ = static_cast<uint32_t>(factionId);
            picker_base_ = base;
            caviar_.init();
            view_angle_y_ = 0.0f;
            caviar_.set_field_A4(0);
            view_angle_z_ = 0.785f;
            view_angle_x_ = 0.0f;
            caviar_apply_rotation(&view_angle_x_, &picker_rotation_);

            picker_rotation_.values[2][0] = -picker_rotation_.values[2][0];
            picker_rotation_.values[2][1] = -picker_rotation_.values[2][1];
            picker_rotation_.values[2][2] = -picker_rotation_.values[2][2];
            VOX_Vect camera;
            camera.values[0] = picker_rotation_.values[2][0] * -10000.0f;
            camera.values[1] = picker_rotation_.values[2][1] * -10000.0f;
            camera.values[2] = picker_rotation_.values[2][2] * -10000.0f;
            caviar_.set_camera_direct(&camera, &picker_rotation_);
            caviar_.set_scaling(0.1f);

            camera.values[0] = 0.0f;
            camera.values[1] = 0.0f;
            camera.values[2] = 1.0f;
            caviar_.shadow_vector() = camera;
            caviar_.light_vector() = camera;

            calculate();

            if (TutWinBaseWindow.is_visible()) {
                init(0, 0, static_cast<int>(panel_width_),
                     static_cast<int>(panel_height_), 0x1004020,
                     &TutWinBaseWindow);
            } else {
                const RECT &baseRect = TutWinBaseWindow.outer_rect();
                Win *const consoleWindow = static_cast<Win *>(
                    static_cast<GraphicWin *>(&ConsoleGlobal));
                init(baseRect.left, baseRect.top, static_cast<int>(panel_width_),
                     static_cast<int>(panel_height_), 0x1000020, consoleWindow);
            }

            fill(9);
            RECT frame;
            set_rectangle_dimensions(&frame, 0x17, 0,
                                     static_cast<int>(panel_width_) - 0x4E,
                                     static_cast<int>(panel_height_));
            box_sprite(&frame, &localTemplate);

            button_width_ = 100;
            if (visible_capacity_ < production_count_) {
                scroll_.init(pixel_width() - 0x14,
                             0x15, 0x18, 0x13A, this, 0, 1);
                scroll_.set_range(0,
                    production_count_ / column_count_ - visible_rows_ + 2);
                scroll_.set_paging(visible_rows_ - 1);
                scroll_.set_field_A30(0);
                scroll_.redraw();
                scroll_.hide();
            }

            first_visible_ = 0;
            if (selected_item_ >= visible_capacity_) {
                do {
                    first_visible_ += column_count_;
                    scroll_.set_pos(first_visible_ / column_count_);
                } while (selected_item_ >= first_visible_ + visible_capacity_);
            }
        }

        if (queue_slot_ != 0) {
            button_count_ = 6;
        } else {
            button_count_ = 4;
            if (!((1 << factionId)
                    & GameDataStateStorage.fields_.lock_masks_.human_mask_)
                || (GameDataStateStorage.fields_.game_state_ & 0x40
                    && BaseCurrent->governor & 0x80000000U
                    && BaseCurrent->governor & 1U)) {
                // Mac: an increment of the 4 just stored (`lwz; addi 1; stw`).
                button_count_++;
            }
        }

        const int yFixed = row_height_ * visible_rows_ + 8;
        int y = static_cast<int>(button_width_);
        int x = ((pixel_width()
                  - (y + 3) * button_count_) - 0x20) / 2
            + (button_count_ - 1) * (y + 3);
        RECT footer;
        footer.bottom = yFixed + 0x14;
        footer.right = static_cast<int>(button_width_) + x;

        StringTemp[0] = 0;
        strcat(StringTemp, StringTable.get(Labels.strings_ptr[0x198 / 4]));
        if (Language != 2) CharUpperA(StringTemp);
        flatButtons_[0].init(StringTemp, -2, x, yFixed,
                             static_cast<int>(button_width_), 0x14, this, 0);
        x += -3 - static_cast<int>(button_width_);

        if (queue_slot_ != 0) {
            StringTemp[0] = 0;
            strcat(StringTemp, StringTable.get(Labels.strings_ptr[0x728 / 4]));
            CharUpperA(StringTemp);
            flatButtons_[3].init(StringTemp, 4, x, yFixed,
                                 static_cast<int>(button_width_), 0x14,
                                 this, 0);
            x += -3 - static_cast<int>(button_width_);
            StringTemp[0] = 0;
            strcat(StringTemp, StringTable.get(Labels.strings_ptr[0x72C / 4]));
            CharUpperA(StringTemp);
            flatButtons_[2].init(StringTemp, 5, x, yFixed,
                                 static_cast<int>(button_width_), 0x14,
                                 this, 0);
            x += -3 - static_cast<int>(button_width_);
            StringTemp[0] = 0;
            strcat(StringTemp, label_get(0xFE8 / 4));
            CharUpperA(StringTemp);
            flatButtons_[1].init(StringTemp, 7, x, yFixed,
                                 static_cast<int>(button_width_), 0x14,
                                 this, 0);
            x += -3 - static_cast<int>(button_width_);
            StringTemp[0] = 0;
            strcat(StringTemp, StringTable.get(Labels.strings_ptr[0x194 / 4]));
            CharUpperA(StringTemp);
            flatButtons_[4].init(StringTemp, -1, x, yFixed,
                                 static_cast<int>(button_width_), 0x14,
                                 this, 0);
            x += -3 - static_cast<int>(button_width_);
        } else {
            if (!(GameDataStateStorage.fields_.lock_masks_.human_mask_
                    & (1 << BaseCurrent->faction_id_current))
                || (BaseCurrent->governor & 1U
                    && BaseCurrent->governor & 0x80000000U
                    && GameDataStateStorage.fields_.game_state_ & 0x40)) {
                StringTemp[0] = 0;
                strcat(StringTemp, StringTable.get(Labels.strings_ptr[0x4F4 / 4]));
                CharUpperA(StringTemp);
                flatButtons_[6].init(StringTemp, 6, x, yFixed,
                                     static_cast<int>(button_width_), 0x14,
                                     this, 0);
                x += -3 - static_cast<int>(button_width_);
            }

            StringTemp[0] = 0;
            strcat(StringTemp, StringTable.get(Labels.strings_ptr[0x194 / 4]));
            CharUpperA(StringTemp);
            flatButtons_[2].init(StringTemp, -1, x, yFixed,
                                 static_cast<int>(button_width_), 0x14,
                                 this, 0);
            x += -3 - static_cast<int>(button_width_);
            StringTemp[0] = 0;
            strcat(StringTemp, StringTable.get(Labels.strings_ptr[0x9B4 / 4]));
            CharUpperA(StringTemp);
            flatButtons_[4].init(StringTemp, 1, x, yFixed,
                                 static_cast<int>(button_width_), 0x14,
                                 this, 0);
            x += -3 - static_cast<int>(button_width_);
        }

        footer.left = x;
        footer.top = yFixed;
        StringTemp[0] = 0;
        strcat(StringTemp, StringTable.get(Labels.strings_ptr[0x19C / 4]));
        CharUpperA(StringTemp);
        flatButtons_[5].init(StringTemp, 0, x, yFixed,
                             static_cast<int>(button_width_), 0x14, this, 0);

        for (int buttonIndex = 0; buttonIndex < 8; ++buttonIndex) {
            flatButtons_[buttonIndex].set_font(&font4_, 0, 0, 0);
            flatButtons_[buttonIndex].redraw();
            flatButtons_[buttonIndex].set_text_color(0x41, -1, 1, 1);
            flatButtons_[buttonIndex].redraw();
        }

        box_sprite(expand_rect(&footer, 3, 3), &InterfaceBoxStyles[3]);
    }

    if (queue_slot_ != 0) {
        for (int buttonToSuppress = 0; buttonToSuppress < 22; ++buttonToSuppress)
            TutWinBaseWindow.flatButtons_[buttonToSuppress].set_input_suppressed(1);
        set_modal(0, pop_expire, &MainInterfaceGlobal);
        for (int buttonToRestore = 0; buttonToRestore < 22; ++buttonToRestore)
            TutWinBaseWindow.flatButtons_[buttonToRestore].set_input_suppressed(0);
    } else {
        set_modal(0, pop_expire, 0);
    }

    if (modal == 0) hide();

    int index = selected_item_;
    if (index == -1) {
        if (selected_action_ != 0) return 0;
        return -9999;
    }
    prod_a_.seek_pos(selected_item_);

    const uint32_t flags = prod_a_.current_flags();
    int result;
    if (flags & 0x20) {
        result = prod_a_.current_id();
    } else {
        result = -prod_a_.current_id();
    }
    return result;
}

/*
Purpose: Unknown; the legacy implementation ignores its arguments and returns.
// ORIGINAL: 0x00495160 ?UNK3@ProdPicker@@QAEXH@Z 0x00495160-0x00495163 BYTE_EXACT
// size      3 bytes
// prototype void (__thiscall ?UNK3@ProdPicker@@QAEXH@Z)(ProdPicker* this, int)
// callers   0   call targets   0
// kind      game
// flags     sp_ready;purged_ok
// calls     (none)
Return Value: n/a
Status: Complete
*/
void ProdPicker::UNK3(int) {
}

// RECOVERY_GENERATED: v1 vtable 0x0066A250 0x0066A3B8 ??_7ProdPicker@@6BWin@@@ 0x00492420
// RECOVERY_GENERATED: v1 vtable 0x0066A248 0x0066A250 ??_7ProdPicker@@6BBuffer@@@ 0x00492420
