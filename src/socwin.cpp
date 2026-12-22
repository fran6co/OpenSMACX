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
// ORIGINAL: 0x004B3F50 ??_GSocialWin@@UAEPAXI@Z 0x004B3F50-0x004B3F71 FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["historical deleting-thunk source src/deleting_thunks.cpp; original full spans retained: 0x004B3F50-0x004B3F71", "Pinned class constructor ??0SocialWin@@QAE@XZ at 0x004AE9E0 stores original class/view table VA 0x66daa4 at 0x004AEBB5 (mov dword ptr [esi], 0x66daa4); the current genuine owner vftable ??_7SocialWin@@6BWin@@@ selects generated ??_GSocialWin@@UAEPAXI@Z in slot 0 (+0x0) through weak entry ??_ESocialWin@@UAEPAXI@Z (mode 2).", "Pinned ??_GSocialWin@@UAEPAXI@Z at 0x004B3F50 calls the source-mapped ??1SocialWin@@QAE@XZ at 0x004B3C80, then tests byte ptr [ebp + 8], 1; je 0x4b3f6a bypasses scalar delete when bit 0 is clear, while bit 0 set calls 0x0064557F; it save original this; call destructor; delete only when flags bit 0 is set; return saved this with ret 4.", "The real class lifetime is owned by src/socialwin.cpp; its compiler-emitted deleting symbol and vftable slot carry this original identity. Hand-written adapter bodies with live adjustor callers remain until those callers are independently qualified and transferred. The linked weak/COMDAT copy is not used to choose source ownership.", "the source writer preserves the historical mapping's exactness state (historical exactness obligation retained); current compiler extent is not asserted equal to the original span"], "reason": "Bind the original SocialWin scalar deleting-destructor identity to the actual compiler-emitted class deleting destructor in its genuine owner translation unit. The original constructor's pinned vptr store and the current owner's physical table slot identify this class/view; no callback/thunk body is hand-authored here."}
// symbol    ??_GSocialWin@@UAEPAXI@Z
// kind      game
// ORIGINAL: 0x004AE9B0 _$E21 0x004AE9B0-0x004AE9C6 FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot0x6825f0 selects initializer0x4ae9b0..0x4ae9c6, registering exit0x4ae9d0..0x4ae9da. Root independent complete decode confirms exclusive RET/JMP bounds; original/source-owned storage is0x8a6270 bound to?TutWinSocWindow@@3VSocialWin@@A.", "Original startup instruction evidence: [[\"0x4ae9b0\", \"mov\", \"ecx, 0x8a6270\"], [\"0x4ae9b5\", \"call\", \"0x4ae9e0\"], [\"0x4ae9ba\", \"push\", \"0x4ae9d0\"], [\"0x4ae9bf\", \"call\", \"0x645398\"], [\"0x4ae9c4\", \"pop\", \"ecx\"], [\"0x4ae9c5\", \"ret\", \"\"]]. Original exit instruction evidence: [[\"0x4ae9d0\", \"mov\", \"ecx, 0x8a6270\"], [\"0x4ae9d5\", \"jmp\", \"0x4b3c80\"]]. Preserve constructor arguments, array counts/strides, registration and reverse destruction without authored callback stand-ins.", "Fresh complete build-iveupb5l physical src/socialwin.cpp COFF selects _$E21 via .CRT$XCU, registering _$E19. Startup relocation targets: [\"?TutWinSocWindow@@3VSocialWin@@A\", \"??0SocialWin@@QAE@XZ\", \"_$E19\", \"_atexit\"]; exit targets: [\"?TutWinSocWindow@@3VSocialWin@@A\", \"??1SocialWin@@UAE@XZ\"]. Actual linked helper occurs once at CRT slot0x63f2d4; selected same-owner order agrees with the pinned order.", "BaseWin/DesignWin definitions now precede their Wave globals as pinned. Existing DesignWin Wave mappings retain original names/spans and current helper overrides after fresh emission proof. Scalar constructor effects and array construction/cleanup belong to genuine source globals, classes and compiler-generated lifetime machinery.", "Current local labels are emission interpretations, not original debug names or recovered historical TU boundaries. Start bindings grant no allocation extent. Selected same-owner linked order is not full CRT/global-order, retained-selection, reference-target, dependency-provider, runtime or full-game acceptance. Guarded callbacks excluded; no claim grant or bug fix."], "reason": "Bind original startup operation to the genuine compiler-emitted lifetime of source-owned ?TutWinSocWindow@@3VSocialWin@@A; preserve complete original identity and remaining restoration/structure obligations."}
// symbol    _$E16
// ORIGINAL: 0x004AE9D0 _$E19 0x004AE9D0-0x004AE9DA FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot0x6825f0 selects initializer0x4ae9b0..0x4ae9c6, registering exit0x4ae9d0..0x4ae9da. Root independent complete decode confirms exclusive RET/JMP bounds; original/source-owned storage is0x8a6270 bound to?TutWinSocWindow@@3VSocialWin@@A.", "Original startup instruction evidence: [[\"0x4ae9b0\", \"mov\", \"ecx, 0x8a6270\"], [\"0x4ae9b5\", \"call\", \"0x4ae9e0\"], [\"0x4ae9ba\", \"push\", \"0x4ae9d0\"], [\"0x4ae9bf\", \"call\", \"0x645398\"], [\"0x4ae9c4\", \"pop\", \"ecx\"], [\"0x4ae9c5\", \"ret\", \"\"]]. Original exit instruction evidence: [[\"0x4ae9d0\", \"mov\", \"ecx, 0x8a6270\"], [\"0x4ae9d5\", \"jmp\", \"0x4b3c80\"]]. Preserve constructor arguments, array counts/strides, registration and reverse destruction without authored callback stand-ins.", "Fresh complete build-iveupb5l physical src/socialwin.cpp COFF selects _$E21 via .CRT$XCU, registering _$E19. Startup relocation targets: [\"?TutWinSocWindow@@3VSocialWin@@A\", \"??0SocialWin@@QAE@XZ\", \"_$E19\", \"_atexit\"]; exit targets: [\"?TutWinSocWindow@@3VSocialWin@@A\", \"??1SocialWin@@UAE@XZ\"]. Actual linked helper occurs once at CRT slot0x63f2d4; selected same-owner order agrees with the pinned order.", "BaseWin/DesignWin definitions now precede their Wave globals as pinned. Existing DesignWin Wave mappings retain original names/spans and current helper overrides after fresh emission proof. Scalar constructor effects and array construction/cleanup belong to genuine source globals, classes and compiler-generated lifetime machinery.", "Current local labels are emission interpretations, not original debug names or recovered historical TU boundaries. Start bindings grant no allocation extent. Selected same-owner linked order is not full CRT/global-order, retained-selection, reference-target, dependency-provider, runtime or full-game acceptance. Guarded callbacks excluded; no claim grant or bug fix."], "reason": "Bind original exit operation to the genuine compiler-emitted lifetime of source-owned ?TutWinSocWindow@@3VSocialWin@@A; preserve complete original identity and remaining restoration/structure obligations."}
// symbol    _$E14
#include "stdafx.h"
#include "sprite.h"
#include "font_metrics.h"
#include "buffer.h"
#include "socialwin.h"
#include "win.h"
#include "subinterface.h"
#include "game.h"
#include "strings.h"
#include "text.h"
#include "faction.h"
#include "base.h"
#include "technology.h"
#include "lock.h"
#include "alpha.h"
#include "mapwin.h"   // MainInterfaceGlobal, at 0x007AE820
#include "maininterface.h"
#include "tutwin.h"
#include "console.h"
#include "interface_fonts.h"
#include "netdaemon.h"
#include "popup.h"
#include "rectangle_operations.h"
#include <vfw.h>

// C++ owns member/base teardown after these explicit close/reset operations.
// ORIGINAL: 0x004B3C80 ??1SocialWin@@QAE@XZ 0x004B3C80-0x004B3EB7;0x00659700-0x00659878 BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["historical seed:src/recovered/units/004b3c80.cpp", "task:socialwin-lifetime-owner", "Pinned4B3C80:35 virtual FlatButton closes; four ButtonGroup closes then standalone close; resets+A2C,+A30,+2C28,+2C24.", "Automatic reverse teardown: nine Fonts, standalone group, ButtonGroup[4], FlatButton[35], Buffer[6], Sprite[6/2/90/10], CheckButton[3], Spot, GraphicWin. Constructor4AE9E0 and destructor agree CheckButton starts+D6C, strideA2C; no complete layout or runtime acceptance claim."], "reason": "Recover complete SocialWin destruction through actual embedded members and bases, not an executable-address forwarder or explicit destructor cascade."}
// symbol    ??1SocialWin@@UAE@XZ
inline SocialWin::~SocialWin() {
    for (int i = 0; i < 35; ++i) {
        flatButtons_[i].close();
    }
    for (int j = 0; j < 4; ++j) {
        buttonGroups_[j].close();
    }
    buttonGroup_.close();
    hover_selection_ = -1;
    effect_hover_button_id_ = -1;
    resetting_ = 0;
    effectMaximize_ = -1;
}

// The process-wide social window, 0x008A6270 in the image - REAL STORAGE, not
// the `Win *const TutWinSocWindow` binding that named terranx.exe data (see
// tutwin.h). The image's dynamic initializer at 0x004AE9B0 runs the real
// SocialWin constructor against it and registers the deleting destructor
// with atexit; here the same recovered constructor runs through this
// build's own startup and the destructor closes it at exit.
// RECOVERY_OBJECT: v1 0x008A6270 ?TutWinSocWindow@@3VSocialWin@@A
SocialWin TutWinSocWindow;  // 0x008A6270

extern int BreakthroughTurnsGlobal;
extern int NetIncomeGlobal;
extern uint32_t Language;

// The shared punctuation (0x00682E90..0x00682EA2) is strings.h's helper
// literals, kept as COMDATs at the end of basewin.cpp's .data.

/*
Purpose: Install the SubInterface vftable, construct the Spot, nine runs of
         further sub-objects (a CheckButton[3], four Sprite runs, a
         Buffer[6], a FlatButton[35], a ButtonGroup[4] and one more
         ButtonGroup, nine Fonts), then install SocialWin's own vftables and
         set factionID_ to -1.
// TRIED (2026-08-25): declaring the five member ARRAYS the constructor was
// hand-constructing. The arithmetic proves what they are - the body called
// `VectorCtorIterator(self + 0x2C60, 0x2C, 0xA, ...)` and `sizeof(Sprite)`
// is 0x2C, so 0x2C * 0xA == 0x1B8 is exactly the `uint8_t[0x1B8]` that sat
// at 0x2C60; likewise 0x5A and 2 and 6 Sprites, and 6 Buffers at 0x588.
// The `const void *` ctor/dtor constants were Sprite's and Buffer's own
// constructors and destructors, which C++ cannot spell as function
// references at all - the same tell that made FontQueue's array obvious.
// SCORE WENT DOWN, 20 of 121 to 16 of 121, and the fix is KEPT anyway:
// agreement is not monotonic in correctness, the declarations are proved
// by arithmetic rather than guessed, and no claim was at stake (this body
// has never been BYTE_EXACT). VC6 emits its generated iterator calls in a
// different ORDER than the image, which is the next thing to chase here -
// most likely because the image's class declares members this one still
// does not.
// ORIGINAL: 0x004AE9E0 ??0SocialWin@@QAE@XZ 0x004AE9E0-0x004AEBE7;0x006598A0-0x00659A0A BYTE_EXACT
// TRIED: deriving from ConstructedGraphicWin (graphicwin.h) to move the
//   base construction ahead of the members. The ORDER IS RIGHT - this image
//   really does `call 0x5d4cf0` before its first `lea ecx, [esi + N]`, checked
//   2026-08-22 - but making the source agree took this body 16 -> 16
//   of 121. Same shape as Scroll (scroll.cpp), where the reorder alone was
//   worth 1 instruction and the payoff came from two levers underneath that it
//   made reachable; here those levers are not the vtable-immediate one, since
//   these constants already fold, and this body is structurally far off
//   (133 compiled against 121). Re-derive the ordering fix as part
//   of a dedicated pass on the whole body, not on its own.
// TRIED: register allocation - the SEH prologue agrees (7/7) then the
//            compiled body reserves an extra `sub esp, 0xc` and an extra
//            callee-save (ebx) the image does not. MISMATCH, 15/121
//            instructions agree.
// size      881 bytes
// prototype void (__thiscall ??0SocialWin@@QAE@XZ)(SocialWin* this)
// callers   1   call targets   6
// kind      game
// flags     frame;sp_ready;purged_ok
// calls     0x005D4CF0 0x005FA860 0x00618EA0 0x0062B7C0 0x006456E4 0x006457C2
*/
// Bases precede members in the native construction sequence. Their ordinary
// C++ construction must not be repeated with placement-new in this body.
// The CheckButton array boundary is supported by both lifecycle entries;
// remaining provisional field names do not establish complete layout recovery.
SocialWin::SocialWin() {
    // Declared object members construct automatically in declaration order.
    // POD social state is subsequently initialized by reset.
    factionID_ = 0xFFFFFFFFU;
}

// Callees owned outside this TU. slide_show now has its full C++ body in
// apopup.cpp. The remaining original-address helpers retain their seed
// findings until complete compiled owners replace them; these are only
// declarations, not additional function definitions.
void __cdecl slide_show(GraphicWin *window, int mode);   // 0x0045D440
void __cdecl slide_hide(GraphicWin *window, int mode);   // 0x0045D970

/*
 * Purpose: Recompute the social model for one category. Stores the chosen
 *          model in the category slot, redraws it, snapshots the working
 *          effect block as the undo copy, recalculates working and pending
 *          effects, recomputes energy, then refreshes the pending player row.
 *          The faction index selects the player rows; both calculation flags
 *          remain zero.
// ORIGINAL: 0x004AEBF0 ?UNK1@SocialWin@@QAEXHH@Z 0x004AEBF0-0x004AECD2 FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"reason":"Recompute the selected faction's pending social model through its existing PlayerData members. Keep each row lookup at the original call site and retain global rereads after energy_compute. The final social_calc call has five arguments, not an omitted stack-residue argument.","evidence":["source:PlayersData begins at 0x0096C9E0 with PlayerData stride 0x20CC; pending category/effect members +0x228/+0x24C resolve to original 0x0096CC08/0x0096CC2C","pinned:0x004AEC65 addresses the pending effect row;0x004AECB6/0x004AECBC address pending effect/category after energy_compute","pinned:third social_calc arguments are pushed at 0x004AEC86,0x004AECA2,0x004AECA9,0x004AECC2 and0x004AECC3; both trailing flags are zero;0x004AECC9 cleans the complete deferred 0x44-byte call-argument area"]}
// size      226 bytes
// prototype void (__thiscall ?UNK1@SocialWin@@QAEXHH@Z)(SocialWin* this, int, int)
// callers   2   call targets   3
// kind      game
// flags     frame;hidden;sp_ready;purged_ok
// calls     0x00445130 0x004AF310 0x005B4210
*/
void SocialWin::UNK1(int soc_category, int soc_model) {
    field_A1C_ = 0xFFFFFFFFU;
    socCategory_.models_[soc_category] = soc_model;
    draw_social(soc_category);

    // Snapshot the eleven-word working effect block as the undo copy.
    // Preserve the original scalar copy loop over all eleven effect words.
    for (int effect = 0; effect < 11; ++effect) {
        socEffectOrig_.values_[effect] = socEffect_.values_[effect];
    }

    social_calc(&socCategory_, &socEffect_, factionID_, 0, 0);
    social_calc(&socCategory_, &PlayersData[factionID_].soc_effect_pending,
                factionID_, 0, 0);

    energy_compute(factionID_, 1);

    breakthroughTurns_ = BreakthroughTurnsGlobal;
    netIncome_ = NetIncomeGlobal;

    social_calc(&PlayersData[factionID_].soc_category_pending,
                &PlayersData[factionID_].soc_effect_pending,
                factionID_, 0, 0);
}

// ORIGINAL: 0x004AECE0 ?reset@SocialWin@@QAEXXZ 0x004AECE0-0x004AEEF1 BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["image:0x004AECE0-0x004AEEF1 resets the selected category, button groups, effect snapshots, social allocation values, calculated energy and visible-window redraw", "source:src/faction.h: PlayersData owns the pending SocialCategory, SocialEffect and social allocation values", "source:src/socialwin.h: SocialWin owns the working/original values and category button groups"], "reason": "Restore the panel from its owning PlayerData record through typed social calculation and button-group operations while retaining the mapped reset identity."}
void SocialWin::reset() {
    field_A1C_ = 0xFFFFFFFFU;
    social_ai(factionID_, -1, -1, -1, -1, 0);

    resetting_ = 1;
    for (int category = 0; category < 4; ++category) {
        const int model = static_cast<int>(
            PlayersData[factionID_].soc_category_pending.models_[category]);
        socCategory_.models_[category] = static_cast<uint32_t>(model);
        buttonGroups_[category].set(model + category * 4, 1);
    }
    resetting_ = 0;

    for (int effect = 0; effect < MaxSocialEffectNum; ++effect) {
        const int value = PlayersData[factionID_].soc_effect_pending.values_[effect];
        socEffectOrig_.values_[effect] = value;
        socEffect_.values_[effect] = value;
    }

    const int allocations_changed =
        PlayersData[factionID_].se_alloc_psych != static_cast<int>(savedAlloc_[1]) ||
        PlayersData[factionID_].se_alloc_labs != static_cast<int>(savedAlloc_[2]);
    PlayersData[factionID_].se_alloc_psych = static_cast<int>(savedAlloc_[1]);
    PlayersData[factionID_].se_alloc_labs = static_cast<int>(savedAlloc_[2]);

    for (int allocation = 0; allocation < 3; ++allocation) {
        pendingAlloc_[allocation] = savedAlloc_[allocation];
    }

    if (allocations_changed) {
        social_set(factionID_);
        social_calc(&socCategory_, &socEffect_, factionID_, 0, 0);
        social_calc(&socCategory_, &PlayersData[factionID_].soc_effect_pending,
                    factionID_, 0, 0);
    }

    energy_compute(factionID_, 1);
    breakthroughTurns_ = BreakthroughTurnsGlobal;
    netIncome_ = NetIncomeGlobal;
    social_calc(&PlayersData[factionID_].soc_category_pending,
                &PlayersData[factionID_].soc_effect_pending, factionID_, 0, 0);

    if (is_visible()) {
        redraw();
    }
}

/*
Purpose: Unknown; the legacy implementation is a bare return with no body.
// ORIGINAL: 0x004AEF00 ?UNK2@SocialWin@@QAEXXZ 0x004AEF00-0x004AEF01 BYTE_EXACT
// size      1 bytes
// prototype void (__thiscall ?UNK2@SocialWin@@QAEXXZ)(SocialWin* this)
// callers   0   call targets   0
// kind      game
// flags     hidden;sp_ready;purged_ok
// calls     (none)
Return Value: n/a
Status: Complete
*/
void SocialWin::UNK2() {
}

// ORIGINAL: 0x004AEF10 ?exit@SocialWin@@QAEXXZ 0x004AEF10-0x004AF10C BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["git:b2de7f29042d247ee9b448c814029bbbbc35f230:src/recovered/units/004aef10.cpp", "image:terranx_original.exe:0x004AEF10", "Original instructions establish owner, bounded body and callback/state order; SocialWin reloads faction after social_upheaval and every later stateful call. GraphicWin dispatches through the real Buffer base.", "recovery/tasks/interface-contract-report-closure.json; bounded UI-five scope preserves original baseline"], "reason": "Recover the original in its genuine UI owner using actual members, globals and base/virtual calls. Retain seed evidence and historical obligations; this binding does not grant a current matching or runtime claim. Superseded scaffold retired at user request; historical claims and seed findings are transferred, not freshly granted. Current matching/restoration and any documented unfinished stages remain obligations."}
// kind      game
void SocialWin::exit() {
    int upheaval = social_upheaval(factionID_, &socCategory_)
        - PlayersData[factionID_].soc_upheaval_cost_paid;

    if ((GameDataStateStorage.fields_.game_state_ & STATE_SCENARIO_EDITOR) == 0
        || (GameDataStateStorage.fields_.game_state_ & STATE_OMNISCIENT_VIEW) == 0) {
        if (upheaval > 0) {
            parse_num(0, upheaval);
            parse_num(1, PlayersData[factionID_].energy_reserves);
            if (upheaval > PlayersData[factionID_].energy_reserves) {
                popp(ScriptPopupFile, "UPHEAVALTOOMUCH", 0, "genwarning_sm.pcx",
                     pop_wait);
                return;
            }
            if ((Players[factionID_].rule_flags & RFLAG_ALIEN) != 0) {
                if (popp(ScriptPopupFile, "UPHEAVAL", 0, "Alopdir.pcx", pop_wait) == 0) {
                    return;
                }
            } else {
                if (popp(ScriptPopupFile, "UPHEAVAL", 0, "talent_sm.pcx", pop_wait) == 0) {
                    return;
                }
            }
        }
    } else {
        upheaval = 0;
    }

    if (upheaval >= PlayersData[factionID_].energy_reserves) {
        upheaval = PlayersData[factionID_].energy_reserves;
    }
    PlayersData[factionID_].soc_upheaval_cost_paid += upheaval;
    for (int i = 0; i < 4; ++i) {
        PlayersData[factionID_].soc_category_pending.models_[i] = socCategory_.models_[i];
    }
    synch_alloc(factionID_);
    synch_soc(factionID_);
    net_energy(factionID_, -upheaval, 0, 0, 0);
    social_calc(&PlayersData[factionID_].soc_category_pending,
                &PlayersData[factionID_].soc_effect_pending, factionID_, 0, 0);
    release_modal();
}

/*
 * Purpose: Maximize one effect column: arm effectMaximize_, then for every
 *          category walk the four model rows for the best available score on
 *          that effect, select it in the category's button group and apply it
 *          through UNK1. A trailing redraw leaves the panels in step, and the
 *          arm clears once the clicks that follow consume it.
// ORIGINAL: 0x004AF110 ?maximize_effect@SocialWin@@QAEXH@Z 0x004AF110-0x004AF1D7 FILE BYTE_EXACT
// size      199 bytes
// prototype void (__thiscall ?maximize_effect@SocialWin@@QAEXH@Z)(SocialWin* this, int effectID)
// callers   1   call targets   3
// kind      game
// flags     frame;hidden;sp_ready;purged_ok
// calls     0x004AEBF0 0x005B4730 0x0062B870
// indirect  0x004AF1BE
*/
void SocialWin::maximize_effect(int effect_id) {
    effectMaximize_ = effect_id;
    for (int category = 0; category < 4; ++category) {
        int best_score = 0;
        int best_model = 0;
        for (int row = 0; row < 4; ++row) {
            if (society_avail(category, row, factionID_)
                && SocialCategories[category].model_effect[row].values_[effect_id]
                    > best_score) {
                best_model = row;
                best_score =
                    SocialCategories[category].model_effect[row].values_[effect_id];
            }
        }
        buttonGroups_[category].set(best_model + category * 4, 1);
        UNK1(category, best_model);
    }
    redraw();
    effectMaximize_ = -1;
}

// The image's presets title is label slot 69 (0x114 / sizeof(LPSTR)) in the
// loaded label table. The former unit scaffold kept that lookup as a raw
// pointer walk; label_get owns the same lookup in the product source.
// ORIGINAL: 0x004AF1E0 ?draw_presets@SocialWin@@QAEXXZ 0x004AF1E0-0x004AF307 BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["git:seed:src/recovered/units/004af1e0.cpp; source:src/socialwin.h:tutRect1_,font1_; source:src/alpha.h:label_get; source:src/strings.h:StringTemp; source:src/game.cpp:InterfaceBoxStyles"], "reason": "Home the presets panel painter on SocialWin with its typed RECT, Buffer base, font and source-owned strings."}
void SocialWin::draw_presets() {
    RECT panel = tutRect1_;
    Buffer::set_clip(&panel);
    Buffer::box_sprite(&panel, &InterfaceBoxStyles[3]);

    expand_rect(&panel, -3, -3);

    RECT title = panel;
    title.bottom = title.top + 0x14;
    Buffer::box_sprite(&title, &InterfaceBoxStyles[6]);

    StringTemp[0] = '\0';
    strcat(StringTemp, label_get(69));
    CharUpperA(StringTemp);

    Buffer::set_font(&font1_, 0, 0, 0);
    Buffer::set_text_color(0x9f, -1, 1, 1);
    // The image null-checks the text before measuring it.
    char *const text = StringTemp;
    if (text != 0) {
        Buffer::write_cent_l(text, &title, strlen(text));
    }

    soft_update(&tutRect1_);
    do_sound();
}

/*
 * Fixed-slot bindings the homed bodies arrived carrying, named from evidence.
 * Each is an `int *const` at file scope, which folds to the bare immediate, so
 * a rename moves no byte; the cast to the real type stays at the point of use.
 *
 * Upper-case operations use the normal CharUpperA import. Original
 * 0x0066931C is its loader-owned IAT slot, not a private function table.
 * Panel styles now borrow shared mutable InterfaceBoxStyles elements 3/6;
 * their original starts 0x78D5A0/0x78D618 are no longer address aliases.
 * MainInterfaceGlobal is the actual owner of this shared canvas Buffer base;
 * its restore_clip() restores that Buffer's own rect2_ clip rectangle.
 * 0x00682820 " " and 0x00682EA0 "%" are strings.h's helper literals.
 * SocialEffectTable  0x0094B024 - SocialCategories[0].model_effect[0]; the
 *                    53-dword category stride and 11-dword model stride are
 *                    the declared RulesSocialCategory / SocialEffect layout.
 *                    A negative entry marks an unavailable effect.
 * SocialEffectRow    0x0094B2CC - SocialCategories[3].model_effect[1].values_.
 *                    Native draw_social walks eleven entries through
 *                    0x0094B2F8, skipping effect index 3.
 * SocBaseIdProbe / SocBaseIdCompare - 0x009A6568 / 0x009A6574. Both are an int
 *                    base id read the same way: `>= 0`, then
 *                    Bases[id].faction_id_current compared to
 *                    the faction, i.e. "does this base belong to us". immune()
 *                    uses network_backbone and cloning_vats project locations.
 * SocialAllocTable   0x0096CD04 - PlayersData[0].se_alloc_psych; the following
 *                    dword is se_alloc_labs, with the native 0x20CC PlayerData
 *                    stride (2099 dwords).
 */
// Historical SocBaseIdProbe/Compare at 0x009A6568/0x009A6574 are
// SecretProject.network_backbone/cloning_vats, not independent selectors.

// ORIGINAL: 0x004AF310 ?draw_social@SocialWin@@QAEXH@Z 0x004AF310-0x004AF8BC FILE BYTE_EXACT
// TRIED: transcribed directly from the disassembly (Ghidra's own decompilation agreed on the control flow and formulas once its confusing overlapping-stack-slot local numbering was resolved against the raw ebp-relative offsets) - the header/derived RECT pair, the per-row avail==0 header-only path, the count-then- draw two-pass loop over the fixed 11-entry table at 0x94b2cc (index 3 excluded), and the `this!=0 ? obj : 0` guard before each Sprite::draw. Draw receivers are the big/small Sprite sub-objects themselves (`bigIcon->draw(buffer, ...)`), not the Buffer - an early draft called the wrong receiver and was fixed before landing. Byte-exact once the zero test used the `x >= 0 ? x : -x` polarity (now alpha.h's ABS) and the icon index multiplied effect by 9 inside each arm (the image keeps a separate effect*9 induction variable).
// working copy - scaffold materialised by --work
// size      1452 bytes
// prototype void (__thiscall ?draw_social@SocialWin@@QAEXH@Z)(SocialWin* this, int socCategory)
// callers   2   call targets   12
// kind      game
// flags     frame;sp_ready;purged_ok
// calls     0x005B4730 0x005D5930 0x005D8000 0x005DAC70 0x005DACB0 0x005DD130 0x005E2DD3 0x005E4B4A 0x005FD2B0 0x006169A0 0x006453E0 0x00645470
// indirect  0x004AF409

void SocialWin::draw_social(int a1) {
    RECT *header = &categoryHeaders_[a1];
    RECT rect = *header;
    Buffer::set_clip(&rect);
    Buffer::box_sprite(&rect, &InterfaceBoxStyles[3]);
    expand_rect(&rect, -3, -3);
    RECT title = rect;
    title.bottom = title.top + 20;
    Buffer::box_sprite(&title, &InterfaceBoxStyles[6]);

    StringTemp[0] = 0;
    char *name = SocialCategories[a1].type;
    strcat(StringTemp, StringTable.get(name));
    Buffer::set_text_color(0x9f, -1, 1, 1);
    Buffer::set_font(&font1_, 0, 0, 0);
    CharUpperA(StringTemp);
    char *heading = StringTemp;
    if (heading != 0) {
        Buffer::write_cent_l(heading, &title, strlen(heading));
    }

    for (int row = 0; row < 4; ++row) {
        if (society_avail(a1, row, factionID_) == 0) {
            title = modelRects_[a1 * 4 + row];
            Buffer::box_sprite(&title, &InterfaceBoxStyles[6]);
            title.top += 0x16;
            title.bottom += 0x16;
            Buffer::box_sprite(&title, &InterfaceBoxStyles[6]);
            continue;
        }

        rect = modelRects_[a1 * 4 + row];
        rect.top += 0x16;
        rect.bottom += 0x16;
        Buffer::box_sprite(&rect, &InterfaceBoxStyles[6]);

        int icon_count = 0;
        int number_count = 0;
        int effect;
        for (effect = 0; effect < MaxSocialEffectNum; ++effect) {
            if (effect == 3) {
                continue;
            }
            // Cloning Vats and the Network Backbone remove the penalties of
            // the models they neutralise.
            if (has_project(SP_CLONING_VATS, factionID_)
                && ((a1 == 2 && row == 1) || (a1 == 3 && row == 3))
                && SocialCategories[a1].model_effect[row].values_[effect] < 0) {
                continue;
            }
            if (has_project(SP_NETWORK_BACKBONE, factionID_) && a1 == 3 && row == 1
                && SocialCategories[3].model_effect[1].values_[effect] < 0) {
                continue;
            }
            const int value = SocialCategories[a1].model_effect[row].values_[effect];
            icon_count += ABS(value) != 0;
            number_count += ABS(value) > 1;
        }
        if (icon_count < 1) {
            icon_count = 1;
        }

        int x = (rect.right - (effectIcons_[0].width() + 1) * icon_count
                 - socEngModifierNums_[0].source_width() * number_count - rect.left) / 2
                + rect.left;
        const int y = (rect.bottom - effectIcons_[0].width() - rect.top) / 2 + rect.top;

        // Larger bonuses first, then +1 effects, then penalties.
        for (int phase = 0; phase < 3; ++phase) {
            for (effect = 0; effect < MaxSocialEffectNum; ++effect) {
                if (effect == 3) {
                    continue;
                }
                if (has_project(SP_CLONING_VATS, factionID_)
                    && ((a1 == 2 && row == 1) || (a1 == 3 && row == 3))
                    && SocialCategories[a1].model_effect[row].values_[effect] < 0) {
                    continue;
                }
                if (has_project(SP_NETWORK_BACKBONE, factionID_) && a1 == 3 && row == 1
                    && SocialCategories[3].model_effect[1].values_[effect] < 0) {
                    continue;
                }
                const int value = SocialCategories[a1].model_effect[row].values_[effect];
                switch (phase) {
                case 0:
                    if (value < 2) {
                        continue;
                    }
                    break;
                case 1:
                    if (value != 1) {
                        continue;
                    }
                    break;
                case 2:
                    if (value >= 0) {
                        continue;
                    }
                    break;
                }
                if (ABS(value) == 0) {
                    continue;
                }
                if (ABS(value) > 1) {
                    Sprite *number = &socEngModifierNums_[(value <= 0) + ABS(value) * 2 - 4];
                    number->draw(this, x, rect.bottom - number->height(), 1, 1);
                    x += socEngModifierNums_[0].source_width() + 1;
                }
                effectIcons_[(effect < 3 ? effect * 9 : (effect - 1) * 9) + 6
                                               + (value >= 1 ? 2 : 1)].draw(
                                 this, x, y, 1, 1);
                x += effectIcons_[0].width() + 1;
            }
        }
    }

    soft_update(header);
    do_sound();
}

// Draws one effect icon; the image converts the destination before indexing.

// Paint the faction power strip from its owning Player name and base effects.
// ORIGINAL: 0x004AF8C0 ?draw_faction_basal@SocialWin@@QAEXXZ 0x004AF8C0-0x004AFB5D BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["git:seed:src/recovered/units/004af8c0.cpp; source:src/socialwin.h:tooltipFactionPower_,effectIcons_,font1_; source:src/faction.h:Player.noun_faction,noun_gender,is_noun_plural,PlayerData.soc_effect_base; image:0x004AF8C0-0x004AFB5D"], "reason": "Recover the faction-power panel on SocialWin typed rectangle, inherited Buffer, effect sprites, and Player records, including the noun-format defaults consumed by faction text rendering."}
void SocialWin::draw_faction_basal() {
    RECT panel = tooltipFactionPower_;
    Buffer::set_clip(&panel);
    Buffer::box_sprite(&panel, &InterfaceBoxStyles[3]);

    expand_rect(&panel, -3, -3);
    RECT title = panel;
    title.bottom = title.top + 0x14;
    Buffer::box_sprite(&title, &InterfaceBoxStyles[6]);

    StringTemp[0] = '\0';
    const int faction = factionID_;
    parse_set(Players[faction].noun_gender, Players[faction].is_noun_plural);
    strcat(StringTemp, Players[faction].noun_faction);
    CharUpperA(StringTemp);
    Buffer::set_font(&font1_, 0, 0, 0);
    Buffer::set_text_color(0x9f, -1, 1, 1);
    Buffer::write_cent_l(StringTemp, &title);

    title = panel;
    title.top = title.bottom - 0x14;
    Buffer::box_sprite(&title, &InterfaceBoxStyles[6]);
    panel = title;
    int total = 0;
    for (int effect = 0; effect < MaxSocialEffectNum; ++effect) {
        if (effect != 3) {
            const int value = PlayersData[factionID_].soc_effect_base.values_[effect];
            total += ABS(value);
        }
    }

    if (total != 0) {
        // BUG IN THE ORIGINAL: the total skips effect 3, the drawing loop
        // does not (it reuses row 2 for it).
        const int step = effectIcons_[0].width() + 2;
        int x = (title.right - step * total - title.left) / 2 + title.left;
        const int y = (title.bottom - effectIcons_[0].height() - title.top) / 2 + title.top;
        for (int effect = 0; effect < MaxSocialEffectNum; ++effect) {
            const int value = PlayersData[factionID_].soc_effect_base.values_[effect];
            for (int icon = 0; icon < ABS(value); ++icon) {
                effectIcons_[6 + (effect < 3 ? effect : effect - 1) * 9 + (value >= 1 ? 2 : 1)].draw(
                                 this, x, y, 1, 1);
                x += step;
            }
        }
    }

    soft_update(&tooltipFactionPower_);
    do_sound();
}

// Descriptive name. The Mac build tests the sign and negates
// (cmpwi; blt; neg) inside the upheaval arm; written as an in-place
// negation in an inline, it gives the image's `neg esi; mov eax, esi`
// at 0x004B0289, which a bare `-upheaval` or a ternary does not.
static inline int upheaval_magnitude(int value) {
    if (value < 0) {
        value = -value;
    }
    return value;
}

/*
 * Purpose: Repaint the info header above the social panel: the category
 *          title, the energy line (net income and the per-turn breakthrough
 *          figure), the environment line showing how far the pending
 *          allocation sits from balanced (each unit of imbalance is a
 *          percentage, signed and recoloured), and the upheaval line showing
 *          what the pending model change costs. Clipped to the panel
 *          rectangle, which is restored as the buffer's own clip on the way
 *          out.
// ORIGINAL: 0x004AFB60 ?draw_info@SocialWin@@QAEXXZ 0x004AFB60-0x004B0405 FILE BYTE_EXACT
// TRIED: checked the return-type flag directly - the disassembly has exactly
//        ONE `ret` (0x004B0404), reached only via fallthrough after `call
//        set_clip`, with no `mov eax,N` immediately before it and no
//        early-exit paths. The 4/0x28/0x50 values the audit saw are
//        percentage-bar clamp bounds, not return-value setup; `void` stands.
//        Reaches MISMATCH #4 'mov' vs 'push' (register/stack allocation), not
//        chased further given size (2213 bytes).
// size      2213 bytes
// prototype void (__thiscall ?draw_info@SocialWin@@QAEXXZ)(SocialWin* this)
// callers   1   call targets   13
// kind      game
// flags     frame;sp_ready;purged_ok
// calls     0x005B4550 0x005D5930 0x005D8000 0x005DAC70 0x005DACB0 0x005DCEA0 0x005DD130 0x005E2DD3 0x005FD2B0 0x006169A0 0x006453E0 0x00645470 0x0064FC88
*/
void SocialWin::draw_info() {
    RECT rect = tutRect14_;
    Buffer::set_clip(&tutRect14_);
    RECT title = rect;
    title.bottom = rect.top + 20;
    MainInterfaceGlobal.Buffer::box_sprite(&title, &InterfaceBoxStyles[6]);

    StringTemp[0] = 0;
    strcat(StringTemp, label_get(0x2BB));
    CharUpperA(StringTemp);
    MainInterfaceGlobal.Buffer::set_font(&font1_, 0, 0, 0);
    MainInterfaceGlobal.Buffer::set_text_color(0x9c, -1, 1, 1);
    MainInterfaceGlobal.Buffer::write_cent_l(StringTemp, &title);

    rect.top = title.bottom + 2;
    MainInterfaceGlobal.Buffer::box_sprite(&rect, &InterfaceBoxStyles[0]);
    expand_rect(&rect, -3, -3);
    MainInterfaceGlobal.Buffer::set_font(&font5_, 0, 0, 0);

    // Original 0x96CC28 is PlayersData::soc_upheaval_cost_paid at +0x248.
    const int upheaval = static_cast<int>(social_upheaval(factionID_, &socCategory_))
        - PlayersData[factionID_].soc_upheaval_cost_paid;

    int x = rect.left;
    int y;
    if (WinScreenWidth == 800) {
        y = font_line_advance(font5_) + rect.top;
    } else {
        y = ((rect.bottom - font_line_advance(font5_) * 2) - rect.top) / 2 + rect.top;
    }

    StringTemp[0] = 0;
    strcat(StringTemp, label_get(0x3BF));
    say_colon();
    char number[80];
    itoa(NetIncomeGlobal, number, 10);
    strcat(StringTemp, number);
    MainInterfaceGlobal.Buffer::set_text_color(0xa0, -1, 1, 1);
    MainInterfaceGlobal.Buffer::write_l(StringTemp, x, y);

    y += font_line_advance(font5_);
    StringTemp[0] = 0;
    strcat(StringTemp, label_get(150));
    say_colon();
    itoa(BreakthroughTurnsGlobal, number, 10);
    strcat(StringTemp, number);
    space();
    strcat(StringTemp, label_get(49));
    MainInterfaceGlobal.Buffer::write_l(StringTemp, x, y);

    if (WinScreenWidth == 800) {
        y += font_line_advance(font5_);
    } else {
        x += (rect.right - rect.left) / 2;
        y -= font_line_advance(font5_);
    }

    int imbalance = PlayersData[factionID_].se_alloc_labs * 2
        + PlayersData[factionID_].se_alloc_psych - 10;
    if (imbalance < 0) {
        imbalance = (5 - PlayersData[factionID_].se_alloc_labs) * 2
            - PlayersData[factionID_].se_alloc_psych;
    }
    imbalance /= 2;
    const int shift = ABS(range(socEffect_.values_[1], -4, 4) - 4) * 2;

    if (imbalance != 0 && shift != 0) {
        StringTemp[0] = 0;
        if (PlayersData[factionID_].se_alloc_labs
            > 10 - PlayersData[factionID_].se_alloc_psych - PlayersData[factionID_].se_alloc_labs) {
            itoa(-range(shift * imbalance, 0, 0x28), number, 10);
            strcat(StringTemp, number);
// RECOVERY_LITERAL: v1 0x00687480 0x00687483 $SG61320 0x004AFB60
            strcat(StringTemp, "% ");
            strcat(StringTemp, label_get(60));
            if (10 - PlayersData[factionID_].se_alloc_psych - PlayersData[factionID_].se_alloc_labs != 0) {
                say_comma();
                itoa(-range(shift * imbalance * 2, 0, 0x50), number, 10);
                strcat(StringTemp, number);
// RECOVERY_LITERAL: v1 0x00687484 0x00687487 $SG61322 0x004AFB60
                strcat(StringTemp, "% ");
                strcat(StringTemp, label_get(169));
            }
        } else {
            if (PlayersData[factionID_].se_alloc_labs != 0) {
                itoa(-range(shift * imbalance * 2, 0, 0x50), number, 10);
                strcat(StringTemp, number);
// RECOVERY_LITERAL: v1 0x00687488 0x0068748B $SG61325 0x004AFB60
                strcat(StringTemp, "% ");
                strcat(StringTemp, label_get(60));
                say_comma();
            }
            itoa(-range(shift * imbalance, 0, 0x28), number, 10);
            strcat(StringTemp, number);
// RECOVERY_LITERAL: v1 0x0068748C 0x0068748F $SG61326 0x004AFB60
            strcat(StringTemp, "% ");
            strcat(StringTemp, label_get(169));
        }
        MainInterfaceGlobal.Buffer::set_text_color(0xf9, -1, 1, 1);
        MainInterfaceGlobal.Buffer::write_l(StringTemp, x, y);
        y += font_line_advance(font5_);
    }

    if (upheaval < 0) {
        StringTemp[0] = 0;
        strcat(StringTemp, label_get(350));
        say_colon();
// RECOVERY_LITERAL: v1 0x00687490 0x00687492 $SG61328 0x004AFB60
        strcat(StringTemp, "+");
        itoa(upheaval_magnitude(upheaval), number, 10);
        strcat(StringTemp, number);
        space();
        strcat(StringTemp, label_get(351));
        MainInterfaceGlobal.Buffer::set_text_color(0xa0, -1, 1, 1);
        MainInterfaceGlobal.Buffer::write_l(StringTemp, x, y);
    } else if (upheaval > 0) {
        MainInterfaceGlobal.Buffer::set_text_color(0xf9, -1, 1, 1);
        StringTemp[0] = 0;
        strcat(StringTemp, label_get(349));
        say_colon();
        itoa(upheaval, number, 10);
        strcat(StringTemp, number);
        space();
        strcat(StringTemp, label_get(351));
        MainInterfaceGlobal.Buffer::write_l(StringTemp, x, y);
    }

    MainInterfaceGlobal.soft_update(&tutRect14_);
    do_sound();
    Buffer::restore_clip();
}

// ORIGINAL: 0x004B0410 ?draw_overview@SocialWin@@QAEXXZ 0x004B0410-0x004B089A BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["image:0x004B0410-0x004B089A draws the effects overview, skips the reserved fourth row, loads each SocialEffects section and repaints the selected/comparison rows", "source:src/socialwin.h: tooltipEffects_, effectMaximize_, socEffect_, font1_ and font7_ are the corresponding declared members", "source:src/faction.h: SocialEffect and RulesSocialEffect define the eleven live rows and their section names"], "reason": "Home the overview painter on the SocialWin-owned rectangles, effects, fonts and rules records; preserve its original identity while replacing the seed's opaque object accesses with the product model."}
void SocialWin::draw_overview() {
    int selected_effect;
    if (effect_hover_button_id_ < 0) {
        selected_effect = -1;
    } else {
        selected_effect = effect_hover_button_id_ - 0x11;
        if (selected_effect >= 3) {
            ++selected_effect;
        }
    }

    MainInterfaceGlobal.Buffer::restore_clip();
    MainInterfaceGlobal.Buffer::set_wrap_width(5);

    RECT panel = tooltipEffects_;
    MainInterfaceGlobal.Buffer::box_sprite(&panel, &InterfaceBoxStyles[3]);
    expand_rect(&panel, -3, -3);
    RECT title_rect = panel;
    title_rect.bottom = title_rect.top + 20;
    MainInterfaceGlobal.Buffer::box_sprite(&title_rect, &InterfaceBoxStyles[6]);

    MainInterfaceGlobal.Buffer::set_font(&font1_, 0, 0, 0);
    MainInterfaceGlobal.Buffer::set_text_color(0x9f, -1, 1, 1);

    char *title = StringTable.get(Labels.strings_ptr[0x2e4]);
    if (title != 0) {
        MainInterfaceGlobal.Buffer::write_cent_l(title, &title_rect, strlen(title));
    }

    panel.top = title_rect.bottom + 2;
    MainInterfaceGlobal.Buffer::box_sprite(&panel, &InterfaceBoxStyles[0]);
    MainInterfaceGlobal.Buffer::set_font(&font7_, 0, 0, 0);

    panel.left += 20;
    const int number_x = panel.left - 5;
    panel.right -= 3;
    int row_pitch_cursor = panel.top;
    char descriptions[MaxSocialEffectNum][256];
    int content_height = 0;
    int last_description_length;

    text_open(AlphaxFileID, "SOCIO");

    // Each rules entry names one SOCIAL section; index 3 is the reserved
    // slot with no section.
    int effect;
    for (effect = 0; effect < MaxSocialEffectNum; ++effect) {
        if (effect == 3) {
            continue;
        }

        StringTemp[0] = 0;
// RECOVERY_LITERAL: v1 0x0068749C 0x006874A0 $SG61353 0x004B0410
        strcat(StringTemp, "SOC");
        strcat(StringTemp, SocialEffects[effect].set1);
        if (text_open(0, StringTemp) != 0) {
            text_close();
            return;
        }

        descriptions[effect][0] = 0;
        text_get();
        int row = text_item_number();
        strcpy(descriptions[effect], text_item());
        while (row < socEffect_.values_[effect]) {
            text_get();
            if (strlen(TextBufferGetPtr) == 0) {
                break;
            }
            row = text_item_number();
            strcpy(descriptions[effect], text_item());
        }
        last_description_length = strlen(descriptions[effect]);
        content_height += MainInterfaceGlobal.Buffer::wrap_height(
            descriptions[effect], panel.right - panel.left);
    }
    text_close();

    panel.top += ((panel.bottom - content_height) - panel.top) / 2;
    for (effect = 0; effect < MaxSocialEffectNum; ++effect) {
        if (effect == 3) {
            continue;
        }
        if (selected_effect == effect) {
            MainInterfaceGlobal.Buffer::set_text_color(0xff, -1, 1, 1);
        } else if (effectMaximize_ == effect) {
            MainInterfaceGlobal.Buffer::set_text_color(0x9c, -1, 1, 1);
        } else if (socEffect_.values_[effect]
                   == PlayersData[factionID_].soc_effect_pending.values_[effect]) {
            MainInterfaceGlobal.Buffer::set_text_color(0xa0, -1, 1, 1);
        } else if (socEffect_.values_[effect]
                   > PlayersData[factionID_].soc_effect_pending.values_[effect]) {
            MainInterfaceGlobal.Buffer::set_text_color(0xfa, -1, 1, 1);
        } else {
            MainInterfaceGlobal.Buffer::set_text_color(0xf9, -1, 1, 1);
        }

        StringTemp[0] = 0;
        if (socEffect_.values_[effect] > 0) {
// RECOVERY_LITERAL: v1 0x006874A0 0x006874A2 $SG61373 0x004B0410
            strcat(StringTemp, "+");
        }
        char number[80];
        itoa(socEffect_.values_[effect], number, 10);
        strcat(StringTemp, number);
        MainInterfaceGlobal.Buffer::set_font(&font7_, 0, 0, 0);
        MainInterfaceGlobal.Buffer::write_right_l(StringTemp, number_x, panel.top);
        socEffectOrig_.values_[effect] =
            PlayersData[factionID_].soc_effect_pending.values_[effect];

        // The original reuses the final parsed description's length for
        // every row, skipping all wraps when that last description is empty.
        if (last_description_length != 0) {
            MainInterfaceGlobal.Buffer::set_font(&font7_, 0, 0, 0);
            panel.top = MainInterfaceGlobal.Buffer::wrap(descriptions[effect], &panel);
        }
        // A separate cursor that never feeds the wrapping RECT's top.
        row_pitch_cursor += font_line_advance(font7_);
    }

    MainInterfaceGlobal.Buffer::set_wrap_width(5);
    MainInterfaceGlobal.soft_update(&tooltipEffects_);
    do_sound();
}

// Draw the unassigned energy share with the two slider buffers owned by the
// SocialWin. PlayerData is the source owner for the psych and lab shares.
// ORIGINAL: 0x004B08A0 ?draw_economy_alloc@SocialWin@@QAEXXZ 0x004B08A0-0x004B0AF2 BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["git:seed:src/recovered/units/004b08a0.cpp; source:src/socialwin.h:tooltipEconomy_,energyAllocSlider_,energyAllocLock_; source:src/faction.h:PlayerData.se_alloc_psych,se_alloc_labs; image:0x004B08A0-0x004B0AF2"], "reason": "Home the economy allocation panel on SocialWin’s typed rectangles, slider buffers, font, and PlayerData allocation values."}
void SocialWin::draw_economy_alloc() {
    RECT panel = tooltipEconomy_;
    MainInterfaceGlobal.Buffer::restore_clip();
    MainInterfaceGlobal.Buffer::box_sprite(&panel, &InterfaceBoxStyles[6]);
    expand_rect(&panel, -3, -3);

    RECT title = panel;
    expand_rect(&title, -0x17, 0);
    title.bottom = title.top + 0x14;
    MainInterfaceGlobal.Buffer::box(&title, 0xbc, 0xbc);

    const int remaining = 10 - PlayersData[factionID_].se_alloc_psych - PlayersData[factionID_].se_alloc_labs;
    StringTemp[0] = '\0';
    strcat(StringTemp, label_get(366));
    space();
    char number[80];
    itoa(remaining * 10, number, 10);
    strcat(StringTemp, number);
    say_percent();
    CharUpperA(StringTemp);

    MainInterfaceGlobal.Buffer::set_font(&font1_, 0, 0, 0);
    MainInterfaceGlobal.Buffer::set_text_color(0x9f, -1, 1, 1);
    char *const text = StringTemp;
    if (text != 0) {
        MainInterfaceGlobal.Buffer::write_cent_l(text, &title, strlen(text));
    }

    panel.top = panel.bottom - energyAllocLock_[0].height();
    panel.left += energyAllocLock_[0].width();
    title = panel;
    panel.left += (panel.right - panel.left) * remaining / 10;
    if (panel.left < panel.right) {
        title.right = panel.left + (remaining != 0);
        MainInterfaceGlobal.Buffer::tile(&energyAllocSlider_[0], panel.left, panel.top,
                     panel.left, panel.top, panel.right - panel.left,
                     panel.bottom - panel.top);
    }
    if (title.left < title.right) {
        MainInterfaceGlobal.Buffer::tile(&energyAllocSlider_[1], title.left, title.top,
                     title.left, title.top, title.right - title.left,
                     title.bottom - title.top);
    }

    MainInterfaceGlobal.soft_update(&tooltipEconomy_);
    do_sound();
}

// Draw the labs share with the panel's own buffers and typed faction data.
// ORIGINAL: 0x004B0B00 ?draw_labs_alloc@SocialWin@@QAEXXZ 0x004B0B00-0x004B0D42 BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["git:seed:src/recovered/units/004b0b00.cpp; source:src/socialwin.h:tooltipLabs_,energyAllocSlider_,energyAllocLock_; source:src/faction.h:PlayerData.se_alloc_labs; image:0x004B0B00-0x004B0D42"], "reason": "Home the labs allocation panel on SocialWin’s typed rectangles, slider buffers, font, and PlayerData lab allocation."}
void SocialWin::draw_labs_alloc() {
    RECT panel = tooltipLabs_;
    MainInterfaceGlobal.Buffer::restore_clip();
    MainInterfaceGlobal.Buffer::box_sprite(&panel, &InterfaceBoxStyles[6]);
    expand_rect(&panel, -3, -3);

    RECT title = panel;
    expand_rect(&title, -0x17, 0);
    title.bottom = title.top + 0x14;
    MainInterfaceGlobal.Buffer::box(&title, 0xbc, 0xbc);

    const int allocation = PlayersData[factionID_].se_alloc_labs;
    StringTemp[0] = '\0';
    strcat(StringTemp, label_get(60));
    space();
    char number[80];
    itoa(allocation * 10, number, 10);
    strcat(StringTemp, number);
    say_percent();
    CharUpperA(StringTemp);

    MainInterfaceGlobal.Buffer::set_font(&font1_, 0, 0, 0);
    MainInterfaceGlobal.Buffer::set_text_color(0x9f, -1, 1, 1);
    char *const text = StringTemp;
    if (text != 0) {
        MainInterfaceGlobal.Buffer::write_cent_l(text, &title, strlen(text));
    }

    // The title rectangle is reused for the allocated share and the panel
    // rectangle for the remainder.
    panel.top = panel.bottom - energyAllocLock_[0].height();
    panel.left += energyAllocLock_[0].width();
    title = panel;
    panel.left += (panel.right - panel.left) * allocation / 10;
    if (panel.left < panel.right) {
        title.right = panel.left + (allocation != 0);
        MainInterfaceGlobal.Buffer::tile(&energyAllocSlider_[2], panel.left, panel.top,
                     panel.left, panel.top, panel.right - panel.left,
                     panel.bottom - panel.top);
    }
    if (title.left < title.right) {
        MainInterfaceGlobal.Buffer::tile(&energyAllocSlider_[3], title.left, title.top,
                     title.left, title.top, title.right - title.left,
                     title.bottom - title.top);
    }

    MainInterfaceGlobal.soft_update(&tooltipLabs_);
    do_sound();
}

// ORIGINAL: 0x004B0D50 ?draw_psych_alloc@SocialWin@@QAEXXZ 0x004B0D50-0x004B0F92 FILE BYTE_EXACT
// size      578 bytes
// prototype void (__thiscall ?draw_psych_alloc@SocialWin@@QAEXXZ)(SocialWin* this)
// callers   1   call targets   13
// kind      game
// flags     frame;hidden;sp_ready;purged_ok
// calls     0x005D5930 0x005D8000 0x005DA860 0x005DAC70 0x005DACB0 0x005DD130 0x005E2DD3 0x005E3203 0x005FD2B0 0x006169A0 0x006453E0 0x00645470 0x0064FC88
// indirect  0x004B0E7F
// PRESERVED UNIT - measured NO_COMPILE.
//
// Kept for COVERAGE. This directory IS on the ratchet: every file here
// carries an ORIGINAL marker, `decomp_status.py` compiles and measures
// it, and 336 of the 1,108 now carry a BYTE_EXACT claim - better than a
// quarter of the project's total. It is still in no build; the earlier
// header said "on no ratchet", which stopped being true when the map
// moved into src/ and was still being written into new files.
//
// address        0x004B0D50
// measured tier  NO_COMPILE
// refusal        u004b0d50.cpp(212) : error C2079: 'buffer_' uses undefined class 'Buffer' u004b0d50.cpp(343) : error C2079: 'buffer_' uses undefined class 'Buffer'
//
// The WHOLE unit as measured, scaffolding included: for the units
// that are byte-exact yet refuse extraction, the agent tuned the
// emitted scaffolding and the body alone will not reproduce the
// verdict. To resume, copy everything below back over
//   build/byte-match/004b0d50/unit.cpp
// and score it with tools/agent_brief.py.
// GENERATED SKELETON - tools/emit_translation_unit.py
// subject: ?draw_psych_alloc@SocialWin@@QAEXXZ  at 0x004B0D50  (578 bytes)
//
// A VERIFICATION ARTIFACT, not product source: classes are opaque and
// globals are bound to fixed addresses, because both are byte-visible
// and both differ from the style src/ is written in.
//
// The VC6 dialect limits and the source-form rules used to live here.
// They are knowledge, not scaffolding, so they now live in the agent
// system prompt (mizuchi.yaml, plugins.claude-runner.systemPrompt),
// where they can be edited without regenerating anything and are in
// context from the first token rather than behind a file read. This
// emitter computes declarations; it does not carry lessons.
// GENERATED SKELETON - tools/emit_translation_unit.py
// subject: ?draw_psych_alloc@SocialWin@@QAEXXZ  at 0x004B0D50  (578 bytes)
//
// A VERIFICATION ARTIFACT, not product source: classes are opaque and
// globals are bound to fixed addresses, because both are byte-visible
// and both differ from the style src/ is written in.
//
// The VC6 dialect limits and the source-form rules used to live here.
// They are knowledge, not scaffolding, so they now live in the agent
// system prompt (mizuchi.yaml, plugins.claude-runner.systemPrompt),
// where they can be edited without regenerating anything and are in
// context from the first token rather than behind a file read. This
// emitter computes declarations; it does not carry lessons.

void SocialWin::draw_psych_alloc() {
    RECT local_rect = tooltipPsych_;
    MainInterfaceGlobal.Buffer::restore_clip();
    MainInterfaceGlobal.Buffer::box_sprite(&local_rect, &InterfaceBoxStyles[6]);

    expand_rect(&local_rect, -3, -3);

    RECT box_rect = local_rect;
    expand_rect(&box_rect, -0x17, 0);
    box_rect.bottom = box_rect.top + 0x14;
    MainInterfaceGlobal.Buffer::box(&box_rect, 0xbc, 0xbc);

    const int allocation = PlayersData[factionID_].se_alloc_psych;
    StringTemp[0] = '\0';
    strcat(StringTemp, label_get(318));
    space();
    char number[80];
    itoa(allocation * 10, number, 10);
    strcat(StringTemp, number);
    say_percent();
    CharUpperA(StringTemp);

    MainInterfaceGlobal.Buffer::set_font(&font1_, 0, 0, 0);
    MainInterfaceGlobal.Buffer::set_text_color(0x9f, -1, 1, 1);
    char *const text = StringTemp;
    if (text != 0) {
        MainInterfaceGlobal.Buffer::write_cent_l(text, &box_rect, strlen(text));
    }

    local_rect.top = local_rect.bottom - energyAllocLock_[0].height();
    local_rect.left += energyAllocLock_[0].width();
    box_rect = local_rect;
    local_rect.left += (local_rect.right - local_rect.left) * allocation / 10;
    if (local_rect.left < local_rect.right) {
        box_rect.right = local_rect.left + (allocation != 0);
        MainInterfaceGlobal.Buffer::tile(&energyAllocSlider_[4], local_rect.left, local_rect.top,
                     local_rect.left, local_rect.top, local_rect.right - local_rect.left,
                     local_rect.bottom - local_rect.top);
    }
    if (box_rect.left < box_rect.right) {
        MainInterfaceGlobal.Buffer::tile(&energyAllocSlider_[5], box_rect.left, box_rect.top,
                     box_rect.left, box_rect.top, box_rect.right - box_rect.left,
                     box_rect.bottom - box_rect.top);
    }

    MainInterfaceGlobal.soft_update(&tooltipPsych_);
    do_sound();
}

/*
 * Purpose: True when the faction may take one social effect. A negative
 *          entry in the player's own effect table marks a blocked pick, and
 *          both halves gate on a base id whose owner is this faction: the
 *          compare id for the category/model pairs, the probe id for the
 *          frenzy row. The comparison has to survive as a VALUE across the
 *          join below, or VC6 folds it into a `cmp`/`jne` pair and keeps
 *          `this` in ecx.
// ORIGINAL: 0x004B0FA0 ?immune@SocialWin@@QAEHHHH@Z 0x004B0FA0-0x004B1074 FILE BYTE_EXACT
// LEVER: push/mov the faction test lives in an `int` set on BOTH paths of the
//        `baseID >= 0` branch and tested after the join, not inside it. The
//        join forces VC6 to MATERIALISE the comparison (`xor eax,eax; sete al;
//        test eax,eax`) instead of folding it into `cmp/jne`, and that one
//        extra live value is what pushes `this` out of ecx into the
//        callee-saved edi (`mov edi, ecx`) - the whole prologue interleave
//        follows from it.
// size      212 bytes
// prototype int (__thiscall ?immune@SocialWin@@QAEHHHH@Z)(SocialWin* this, int, int, int)
// callers   0   call targets   0
// kind      game
// flags     frame;sp_ready;purged_ok
// calls     (none)
*/
int SocialWin::immune(int soc_category, int soc_model, int effect_id) {
    int faction_owns_base = 0;
    int base_id = GameDataStateStorage.fields_.secret_project_.cloning_vats();
    if (base_id >= 0) {
        unsigned char base_faction_id = Bases[base_id].faction_id_current;
        faction_owns_base = (static_cast<int>(base_faction_id) == factionID_);
    }
    if (faction_owns_base) {
        if ((soc_category == 2 && soc_model == 1)
            || (soc_category == 3 && soc_model == soc_category)) {
            if (SocialCategories[soc_category].model_effect[soc_model]
                    .values_[effect_id] < 0) {
                return 1;
            }
        }
    }

    faction_owns_base = 0;
    base_id = GameDataStateStorage.fields_.secret_project_.network_backbone();
    if (base_id >= 0) {
        unsigned char base_faction_id = Bases[base_id].faction_id_current;
        faction_owns_base = (static_cast<int>(base_faction_id) == factionID_);
    }
    if (faction_owns_base) {
        if (soc_category == 3 && soc_model == 1) {
            if (SocialCategories[3].model_effect[1].values_[effect_id] < 0) {
                return 1;
            }
        }
    }
    return 0;
}

/*
 * Purpose: Repaint the mouseover panel. The header shows the hovered effect's
 *          name centred; the body then walks the eleven effects of the current
 *          category (skipping the Null row 3), counting the live ones and
 *          drawing each as sign, magnitude, name and icon - skipping entries
 *          the faction's own base probes mark unavailable. The -2 hover (the
 *          faction-power rectangle) shows the faction's power column instead,
 *          and -1 draws the empty frame only.
// ORIGINAL: 0x004B1080 ?draw_mouseover@SocialWin@@QAEXXZ 0x004B1080-0x004B178F FILE BYTE_EXACT
// TRIED: MISMATCH #9 'call' vs 'mov' (framed build, sim 0.57). Diplomacy mood
//        tooltip: two nested 11-slot table walks (skipping index 3, the "self"
//        faction) with two neg/border-guard special cases.
// size      1807 bytes
// prototype void (__thiscall ?draw_mouseover@SocialWin@@QAEXXZ)(SocialWin* this)
// callers   4   call targets   13
// kind      game
// flags     frame;sp_ready;purged_ok
// calls     0x005D5930 0x005D8000 0x005DAC70 0x005DACB0 0x005DCF40 0x005DD130 0x005E2DD3 0x005E4B4A 0x005FD2B0 0x006169A0 0x006453E0 0x00645470 0x0064FC88
// indirect  0x004B1162 0x004B12CA
*/
void SocialWin::draw_mouseover() {
    MainInterfaceGlobal.Buffer::restore_clip();

    RECT rect = tutRect9_;
    MainInterfaceGlobal.Buffer::box_sprite(&rect, &InterfaceBoxStyles[3]);
    expand_rect(&rect, -3, -3);
    RECT title = rect;
    title.bottom = title.top + 20;
    MainInterfaceGlobal.Buffer::box_sprite(&title, &InterfaceBoxStyles[6]);

    // The image leaves these unset on the -2 path and still reads them in
    // the drawing pass's project tests.
    int category;
    int model;
    if (hover_selection_ != -1) {
        if (hover_selection_ == -2) {
            StringTemp[0] = 0;
            strcat(StringTemp, label_get(0xB94 / 4));
            CharUpperA(StringTemp);
            MainInterfaceGlobal.Buffer::set_font(&font1_, 0, 0, 0);
            MainInterfaceGlobal.Buffer::set_text_color(0x9f, -1, 1, 1);
            MainInterfaceGlobal.Buffer::write_cent_l(StringTemp, &title);
        } else {
            category = hover_selection_ / 4;
            model = hover_selection_ % 4;
            StringTemp[0] = 0;
            char *name = SocialCategories[category].name[model];
            strcat(StringTemp, StringTable.get(name));
            CharUpperA(StringTemp);
            MainInterfaceGlobal.Buffer::set_font(&font1_, 0, 0, 0);
            MainInterfaceGlobal.Buffer::set_text_color(0x9f, -1, 1, 1);
            MainInterfaceGlobal.Buffer::write_cent_l(StringTemp, &title);
        }
    }

    rect.top = title.bottom + 2;
    MainInterfaceGlobal.Buffer::box_sprite(&rect, &InterfaceBoxStyles[0]);

    if (hover_selection_ != -1) {
        expand_rect(&rect, -3, -3);

        int count = 0;
        int effect;
        for (effect = 0; effect < MaxSocialEffectNum; ++effect) {
            if (effect == 3) {
                continue;
            }
            int value;
            if (hover_selection_ == -2) {
                value = ABS(PlayersData[factionID_].soc_effect_base.values_[effect]);
                count += value != 0;
            } else {
                if (has_project(SP_CLONING_VATS, factionID_)
                    && ((category == 2 && model == 1) || (category == 3 && model == 3))
                    && SocialCategories[category].model_effect[model].values_[effect] < 0) {
                    continue;
                }
                if (has_project(SP_NETWORK_BACKBONE, factionID_) && category == 3 && model == 1
                    && SocialCategories[3].model_effect[1].values_[effect] < 0) {
                    continue;
                }
                value = ABS(SocialCategories[category].model_effect[model].values_[effect]);
                count += value != 0;
            }
        }

        const int line_height = effectIcons_[0].height();
        MainInterfaceGlobal.Buffer::set_font(&font3_, 0, 0, 0);
        rect.top += ((rect.bottom - line_height * count) - rect.top) / 2;
        rect.left += 3;
        rect.bottom = line_height + rect.top;

        // Bonuses first, then penalties.
        for (int pass = 0; pass < 2; ++pass) {
            for (effect = 0; effect < MaxSocialEffectNum; ++effect) {
                if (effect == 3) {
                    continue;
                }
                if (has_project(SP_CLONING_VATS, factionID_)
                    && ((category == 2 && model == 1) || (category == 3 && model == 3))
                    && SocialCategories[category].model_effect[model].values_[effect] < 0) {
                    continue;
                }
                if (has_project(SP_NETWORK_BACKBONE, factionID_) && category == 3 && model == 1
                    && SocialCategories[3].model_effect[1].values_[effect] < 0) {
                    continue;
                }
                int value;
                if (hover_selection_ == -2) {
                    value = PlayersData[factionID_].soc_effect_base.values_[effect];
                } else {
                    value = SocialCategories[category].model_effect[model].values_[effect];
                }
                if (value == 0) {
                    continue;
                }
                if (pass == 0) {
                    if (value < 0) {
                        continue;
                    }
                } else if (value > 0) {
                    continue;
                }

                StringTemp[0] = 0;
                if (value < 0) {
// RECOVERY_LITERAL: v1 0x006874A4 0x006874A6 $SG61478 0x004B1080
                    strcat(StringTemp, "-");
                    MainInterfaceGlobal.Buffer::set_text_color(0x67, -1, 1, 1);
                } else {
// RECOVERY_LITERAL: v1 0x006874A8 0x006874AA $SG61480 0x004B1080
                    strcat(StringTemp, "+");
                    MainInterfaceGlobal.Buffer::set_text_color(0x98, -1, 1, 1);
                }
                char number[80];
                itoa(ABS(value), number, 10);
                strcat(StringTemp, number);
                MainInterfaceGlobal.Buffer::write_l(StringTemp, &rect);

                effectIcons_[(effect < 3 ? effect * 9 : (effect - 1) * 9) + 6
                                               + (value >= 0 ? 2 : 1)].draw(
                                 &MainInterfaceGlobal, rect.left + 0x10, rect.top, 1, 1);

                rect.left = rect.left + 0x10 + effectIcons_[0].width();
                StringTemp[0] = 0;
                strcat(StringTemp, SocialEffects[effect].set2);
                MainInterfaceGlobal.Buffer::write_l(StringTemp, &rect);
                rect.left = rect.left - 0x10 - effectIcons_[0].width();
                rect.top += line_height;
                rect.bottom += line_height;
            }
        }
    }

    MainInterfaceGlobal.soft_update(&tutRect9_);
    do_sound();
}

/*
Purpose: Unknown; the legacy implementation is a bare return with no body.
// ORIGINAL: 0x004B1790 ?UNK3@SocialWin@@QAEXXZ 0x004B1790-0x004B1791 BYTE_EXACT
// size      1 bytes
// prototype void (__thiscall ?UNK3@SocialWin@@QAEXXZ)(SocialWin* this)
// callers   0   call targets   0
// kind      game
// flags     hidden;sp_ready;purged_ok
// calls     (none)
Return Value: n/a
Status: Complete
*/
void SocialWin::UNK3() {
}

/*
 * Purpose: Draw one social button's text band: the effect icon at the left
 *          (its colour picked from the button's status), the effect name, and
 *          the count on the right - signed "+" and recoloured when it differs
 *          from the faction's stored value. Invoked for the effect column's
 *          buttons only (0x11..0x1a), with the separator slot skipped.
// ORIGINAL: 0x004B17A0 ?on_button_text_draw@SocialWin@@QAEHPAUGraphicWin@@PADH@Z 0x004B17A0-0x004B1991 FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"reason":"Compare the displayed effect against the selected faction's pending SocialEffect member rather than an original-address word view. Keep the existing selector and unchecked index behavior.","evidence":["pinned:0x004B18DA reads [edx*4+0x0096CC2C] with the selected faction's 2099-dword PlayerData stride and effect index","source:PlayersData base 0x0096C9E0,PlayerData stride 0x20CC,soc_effect_pending+0x24C,SocialEffect::values_+0x0"]}
// symbol    ?on_button_text_draw@SocialWin@@UAEHPAVGraphicWin@@PADH@Z
// TRIED: strlen/strcat named plainly get inlined by /O2 (fixed via the nullary
//        _strlen/_strcat function-pointer lever, sim 0.71->0.90); remaining
//        divergence at #17 is this/a1 register-allocation (esi vs edi) not
//        chased further; not byte-exact.
// size      497 bytes
// prototype int (__thiscall ?on_button_text_draw@SocialWin@@QAEHPAUGraphicWin@@PADH@Z)(SocialWin* this, GraphicWin*, int8*, int)
// callers   0   call targets   7
// kind      game
// flags     frame;hidden;sp_ready;purged_ok
// calls     0x005DACB0 0x005DCF40 0x005DD450 0x005E4B4A 0x006453E0 0x00645470 0x0064FC88
*/
int SocialWin::on_button_text_draw(GraphicWin *window, char *text, int button_id) {
    if (button_id < 0x11 || button_id >= 0x1b) {
        return 0;
    }
    int effect = button_id - 0x11;
    if (effect >= 3) {
        ++effect;
    }

    // The buffer's own working rectangle (Buffer::rect2_, 0x474).
    RECT rect = window->clip_rect();
    int y_center = (rect.bottom - effectIcons_[0].height() - rect.top) / 2;

    int flag;
    switch (flatButtons_[button_id].field_AB8()) {
    case 0:
        flag = 1;
        break;
    case 1:
        flag = 0;
        break;
    case 2:
        flag = 0;
        break;
    default:
        if (flatButtons_[button_id].selected_state() != 0) {
            flag = 0;
        } else {
            flag = (flatButtons_[button_id].field_A74() == 0) ? 1 : 0;
        }
        break;
    }

    // Original stride 0x84 is three 0x2C-byte Sprites, not one Sprite.
    effectIcons_[(button_id - 0x11) * 9 + flag * 3].draw(window, 5, y_center, 1, 1);

    window->set_text_color(0, -1, 1, 1);
    rect.left += 0x25;
    if (text != 0) {
        window->write_l(text, &rect, strlen(text));
    }

    if (socEffect_.values_[effect]
        > PlayersData[factionID_].soc_effect_pending.values_[effect]) {
        window->set_text_color(0xfa, -1, 1, 1);
    } else if (socEffect_.values_[effect]
               < PlayersData[factionID_].soc_effect_pending.values_[effect]) {
        window->set_text_color(0xf9, -1, 1, 1);
    }

    StringTemp[0] = 0;
    if (socEffect_.values_[effect] > 0) {
// RECOVERY_LITERAL: v1 0x006874AC 0x006874AE $SG61513 0x004B17A0
        strcat(StringTemp, "+");
    }
    char number[80];
    itoa(socEffect_.values_[effect], number, 10);
    strcat(StringTemp, number);

    rect.right -= 3;
    if (StringTemp != 0) {
        window->write_right_l(StringTemp, &rect, strlen(StringTemp));
    }
    return 1;
}

typedef void (__cdecl *SoundHookFn)(char *);

// ORIGINAL: 0x004B19A0 ?on_redraw@SocialWin@@QAEXXZ 0x004B19A0-0x004B1B19 BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["git:seed:src/recovered/units/004b19a0.cpp; source:src/socialwin.h:tooltipEconomy_,tooltipLabs_,tooltipPsych_,tutRect11_,tutRect12_,tutRect13_,flatButtons_; source:src/graphicwin.h:GraphicWin Buffer base; image:0x004B19A0-0x004B1B19"], "reason": "Recover SocialWin repaint orchestration through its real category/allocation rectangles, inherited GraphicWin Buffer and typed FlatButton child controls; retain the established panel ordering and child redraw sequence."}
// symbol    ?on_redraw@SocialWin@@UAEXXZ
void SocialWin::on_redraw() {
    MainInterfaceGlobal.Buffer::restore_clip();

    Buffer::restore_clip();
    MainInterfaceGlobal.restore_back(1);

    RECT panel;
    UnionRect(&panel, &tooltipLabs_, &tooltipPsych_);
    UnionRect(&panel, &panel, &tooltipEconomy_);
    expand_rect(&panel, 3, 3);
    MainInterfaceGlobal.Buffer::box_sprite(&panel, &InterfaceBoxStyles[3]);

    UnionRect(&panel, &tutRect11_, &tutRect13_);
    UnionRect(&panel, &panel, &tutRect12_);
    expand_rect(&panel, 3, 3);
    Buffer::box_sprite(&panel, &InterfaceBoxStyles[3]);

    draw_presets();
    for (int category = 0; category < MaxSocialCatNum; ++category) {
        draw_social(category);
    }
    draw_faction_basal();
    draw_info();
    draw_overview();
    draw_economy_alloc();
    draw_labs_alloc();
    draw_psych_alloc();
    draw_mouseover();

    for (int slot = 0; slot < 11; ++slot) {
        if (slot != 3) {
            int button = slot;
            if (slot >= 3) --button;
            flatButtons_[17 + button].redraw();
        }
    }
}

// ORIGINAL: 0x004B1B20 ?on_left_click@SocialWin@@QAEHHH@Z 0x004B1B20-0x004B1B2D BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["The 0x004B1B20 body ignores its coordinates and returns TutWin::reset at 0x004BDDE0 on the process-lifetime object at 0x008C6E68.", "src/tutwin.cpp owns that object as TutorialWindow and its reset service returns int."], "reason": "Home the SocialWin click dismissal through the typed tutorial singleton."}
// symbol    ?on_left_click@SocialWin@@UAEXHH@Z
void SocialWin::on_left_click(int, int) {
    TutorialWindow.reset();
}

// ORIGINAL: 0x004B1B30 ?bubble_me_elmo2@SocialWin@@QAEXPADHH@Z 0x004B1B30-0x004B1B70 BYTE_EXACT
// size      64 bytes
// prototype void (__thiscall ?bubble_me_elmo2@SocialWin@@QAEXPADHH@Z)(SocialWin* this, LPCSTR, int, int)
// callers   0   call targets   2
// kind      game
// flags     frame;hidden;sp_ready;purged_ok
// calls     0x005ED240 0x005F83D0
// 0x004B1B30  ?bubble_me_elmo2@SocialWin@@QAEXPADHH@Z  ->  ?bubble_me_elmo2@SocialWin@@QAEXPADHH@Z
// LEVER: homed from 004b1b30.cpp. Idiomatic base calls (client_to_screen and
// set_bubble_text are Win's, at SocialWin's own front) and the four RECT
// stores spelled as one initialiser replaced two casts of `this`.
//
// A byte-exact Mizuchi match that no file in the tree owns yet. NOT in
// OPENSMACX_SOURCES and not compiled: it is the emitter's verification style,
// and rewriting it in the tree's own style is a later phase. See README.md
// beside this file. Re-verified in bulk by byte_match_fanout.py --collect.

void SocialWin::bubble_me_elmo2(char *text, int x, int y) {
    client_to_screen(&x, &y);
    RECT rect = { x, y, x, y };
    set_bubble_text(text, &rect);
}

// ORIGINAL: 0x004B1B70 ?bubble_me_elmo2@SocialWin@@QAGXPADHH@Z 0x004B1B70-0x004B1BB2 BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["task:datalink-interface-callback-owner", "Pinned4B1B70..4B1BB2 is a three-argument stdcall callback using explicit MainInterfaceGlobal7AE820 and its primary Win base. Historical SocialWin label remains canonical identity but does not imply a receiver. Converts coordinates before passing a point RECT to Win5F83D0.", "historical seed:src/recovered/004b1b70.cpp"], "reason": "Recover typed UI helper in its genuine source owner, retaining original identity, spans and historical obligations; remove superseded fixed-address seed."}
// symbol    ?main_interface_bubble_callback@@YGXPADHH@Z
void __stdcall main_interface_bubble_callback(char *text, int x, int y) {
    MainInterfaceGlobal.client_to_screen(&x, &y);
    RECT rectangle;
    rectangle.left = x;
    rectangle.top = y;
    rectangle.right = x;
    rectangle.bottom = y;
    MainInterfaceGlobal.Win::set_bubble_text(text, &rectangle);
}

// ORIGINAL: 0x004B1BC0 ?on_right_click@SocialWin@@QAEXHH@Z 0x004B1BC0-0x004B1CD1 FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["The 0x004B1BC0 body resets TutorialWindow, probes four contiguous category rectangles beginning at +0x1F110 then the faction-power rectangle at +0x1F2A0, and retrieves label slots 828 or 840.", "The existing SocialWin layout has those rectangles and the on_iface_right_click body establishes label_get, client_to_screen and set_bubble_text as the typed tooltip path."], "reason": "Recover the SocialWin right-click tooltip through real rectangle members and source-owned labels."}
// symbol    ?on_right_click@SocialWin@@UAEXHH@Z
void SocialWin::on_right_click(int x, int y) {
    TutorialWindow.reset();
    RECT *category = categoryHeaders_;
    for (int i = 0; i < 4; ++i, ++category) {
        if (in_box(x, y, category)) {
            bubble_me_elmo2(StringTable.get(Labels.strings_ptr[828]), x, y);
            return;
        }
    }
    if (in_box(x, y, &tooltipFactionPower_)) {
        bubble_me_elmo2(StringTable.get(Labels.strings_ptr[840]), x, y);
    }
}

/*
 * Purpose: Dispatch a click on the social panel's button grid. The right
 *          column (0x11..0x1a) is the maximize column: the row picks which
 *          effect to maximize, skipping the separator slot after the third
 *          row. The left grid (0..0xf) applies one model per category: the
 *          row is the category, the column the model, and when no maximize is
 *          armed and nothing is pending the group deselects and the panels
 *          redraw.
// ORIGINAL: 0x004B1CE0 ?on_group_clicked@SocialWin@@QAEXHH@Z 0x004B1CE0-0x004B1D64 FILE BYTE_EXACT
// symbol    ?on_group_clicked@SocialWin@@UAEXHH@Z
// size      132 bytes
// prototype void (__thiscall ?on_group_clicked@SocialWin@@QAEXHH@Z)(SocialWin* this, int, int)
// callers   0   call targets   3
// kind      game
// flags     frame;sp_ready;purged_ok
// calls     0x004AEBF0 0x004AF110 0x0062B870
// indirect  0x004B1D59
*/
void SocialWin::on_group_clicked(int a1, int a2) {
    if (a2 >= 0x11 && a2 < 0x1b) {
        a2 -= 0x11;
        if (a2 >= 3) {
            ++a2;
        }
        maximize_effect(a2);
        return;
    }
    if (a2 >= 0 && a2 < 0x10) {
        int model = a2 % 4;
        int category = a2 / 4;
        UNK1(category, model);
        if (effectMaximize_ == -1 && resetting_ == 0) {
            buttonGroup_.set(-1, 1);
            redraw();
        }
    }
}

/*
 * Purpose: Track the pointer across the social panel's two hover regions.
 *          Rows 0..0xf are the category/model buttons: entering a new one
 *          repaints just the mouseover panel. Rows 0x11..0x1b are the effect
 *          column: entering clears to -1 and repaints the overview (leaving
 *          the hover cleared), otherwise the new effect id repaints it too.
 *          Every path ends in the shared do_all_draws pass.
// ORIGINAL: 0x004B1D70 ?on_button_passover@SocialWin@@QAEXHH@Z 0x004B1D70-0x004B1DF3 FILE BYTE_EXACT
// symbol    ?on_button_passover@SocialWin@@UAEXHH@Z
// size      131 bytes
// prototype void (__thiscall ?on_button_passover@SocialWin@@QAEXHH@Z)(SocialWin* this, int, int)
// callers   0   call targets   3
// kind      game
// flags     frame;sp_ready;purged_ok
// calls     0x004B0410 0x004B1080 0x005FCBB0
*/
void SocialWin::on_button_passover(int a1, int a2) {
    if (a1 >= 0 && a1 < 0x10 && a2 != 0 && hover_selection_ != a1) {
        hover_selection_ = a1;
        draw_mouseover();
    }
    if (a1 >= 0x11 && a1 <= 0x1b) {
        if (a2 == 0) {
            if (effect_hover_button_id_ != -1) {
                effect_hover_button_id_ = -1;
                draw_overview();
                do_all_draws();
                return;
            }
        } else if (effect_hover_button_id_ != a1) {
            effect_hover_button_id_ = a1;
            draw_overview();
        }
    }
    do_all_draws();
}

// Superseded seed deleted; seed paths below are historical Git provenance.
// RECOVERY_ASSOCIATED: v1 switch_targets 0x004B1E00 0x004B1E4C 0x004B1E5C 0x004B1E23
// RECOVERY_ASSOCIATED: v1 switch_selector 0x004B1E00 0x004B1E5C 0x004B1E7B 0x004B1E1D
// ORIGINAL: 0x004B1E00 ?on_button_clicked@SocialWin@@QAEXH@Z 0x004B1E00-0x004B1E49 BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["source:src/recovered/units/004b1e00.cpp", "image:terranx_original.exe:0x004B1E00", "Original instructions establish owner, bounded body and callback/state order; SocialWin reloads faction after social_upheaval and every later stateful call. GraphicWin dispatches through the real Buffer base.", "recovery/tasks/interface-contract-report-closure.json; bounded UI-five scope preserves original baseline"], "reason": "Recover the original in its genuine UI owner using actual members, globals and base/virtual calls. Retain seed evidence and historical obligations; this binding does not grant a current matching or runtime claim."}
// symbol    ?on_button_clicked@SocialWin@@UAEXH@Z
void SocialWin::on_button_clicked(int button_id) {
    TutorialWindow.reset();
    switch (button_id) {
        case -2:
        case 16:
            reset();
            // Written out, not a fall-through: VC6 merges this exit() into
            // the switch's last case and lays that case and the epilogue
            // right behind this block, so `default` targets the first
            // epilogue copy and case 27 follows it, as in the image.
            exit();
            break;
        case 27:
            reset();
            break;
        case -1:
        case 28:
            exit();
            break;
    }
}

// Superseded seed deleted; seed paths below are historical Git provenance.
// ORIGINAL: 0x004B1E80 ?on_key_click@SocialWin@@QAEHHH@Z 0x004B1E80-0x004B1EB5 BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["source:src/recovered/004b1e80.cpp", "image:terranx_original.exe:0x004B1E80", "Original instructions establish owner, bounded body and callback/state order; SocialWin reloads faction after social_upheaval and every later stateful call. GraphicWin dispatches through the real Buffer base.", "recovery/tasks/interface-contract-report-closure.json; bounded UI-five scope preserves original baseline"], "reason": "Recover the original in its genuine UI owner using actual members, globals and base/virtual calls. Retain seed evidence and historical obligations; this binding does not grant a current matching or runtime claim."}
// symbol    ?on_key_click@SocialWin@@UAEHHH@Z
int SocialWin::on_key_click(int, int key) {
    TutorialWindow.reset();
    switch (key) {
        case 27:
            reset();
            // Native Escape handling resets, then shares the Enter exit path.
        case 13:
            exit();
            break;
    }
    return 1;
}

/*
 * Purpose: Track the pointer over the social panel: the bubble is cleared
 *          (twice, exactly as the original does), then the four category
 *          tooltip rectangles are scanned row by row - each available row
 *          tests its grid rectangle against the cursor, and the inner row
 *          scan stops at a hit while the outer category scan keeps running,
 *          so a later category's hit wins. The faction-power rectangle maps
 *          the hover to -2, anything else to the grid index or -1, and a
 *          changed hover repaints the mouseover panel.
// ORIGINAL: 0x004B1EC0 ?on_mouse_move@SocialWin@@QAEXHH@Z 0x004B1EC0-0x004B1FB2 FILE BYTE_EXACT
// symbol    ?on_mouse_move@SocialWin@@UAEXHH@Z
// size      242 bytes
// prototype void (__thiscall ?on_mouse_move@SocialWin@@QAEXHH@Z)(SocialWin* this, int, int)
// callers   0   call targets   4
// kind      game
// flags     frame;hidden;sp_ready;purged_ok
// calls     0x004B1080 0x005B4730 0x005F8500 0x005FA7E0
*/
void SocialWin::on_mouse_move(int a1, int a2) {
    ::Win::clear_bubble_text();
    ::Win::clear_bubble_text();

    int hover = -1;
    for (int category = 0; category < 4; ++category) {
        for (int row = 0; row < 4; ++row) {
            if (society_avail(category, row, factionID_) == 0) {
                continue;
            }
            RECT rect = categoryHeaders_[category];
            rect.left = modelRects_[row + category * 4].left;
            rect.right = modelRects_[row + category * 4].right;
            if (in_box(a1, a2, &rect) != 0) {
                hover = row + category * 4;
                break;
            }
        }
    }

    if (in_box(a1, a2, &tooltipFactionPower_) != 0) {
        hover = -2;
    }
    if (hover != hover_selection_) {
        hover_selection_ = hover;
        draw_mouseover();
    }
}

// ORIGINAL: 0x004B1FC0 ?on_mouse_leave@SocialWin@@QAEXHH@Z 0x004B1FC0-0x004B1FEC FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["The 0x004B1FC0 body calls Win::clear_bubble_text twice, then checks the signed hover value at +0xA2C and redraws mouseover only while it is nonnegative.", "The sibling on_iface_mouse_leave already proves the double clear is intentional, and draw_mouseover uses hover_selection_ as its hover selection."], "reason": "Home the mouse-leave path through the existing hover member and typed Win service."}
// symbol    ?on_mouse_leave@SocialWin@@UAEXHH@Z
void SocialWin::on_mouse_leave(int, int) {
    ::Win::clear_bubble_text();
    ::Win::clear_bubble_text();
    if (hover_selection_ >= 0) {
        hover_selection_ = -1;
        draw_mouseover();
    }
}

// ORIGINAL: 0x004B1FF0 ?allocate_energy@SocialWin@@QAEXHH@Z 0x004B1FF0-0x004B211C FILE BYTE_EXACT
// size      300 bytes
// prototype void (__thiscall ?allocate_energy@SocialWin@@QAEXHH@Z)(SocialWin* this, int energyAllocID, int energyAllocSet)
// callers   1   call targets   1
// kind      game
// flags     frame;hidden;sp_ready;purged_ok
// calls     0x00445440
// PRESERVED UNIT - measured MISMATCH.
//
// Kept for COVERAGE. This directory IS on the ratchet: every file here
// carries an ORIGINAL marker, `decomp_status.py` compiles and measures
// it, and 336 of the 1,108 now carry a BYTE_EXACT claim - better than a
// quarter of the project's total. It is still in no build; the earlier
// header said "on no ratchet", which stopped being true when the map
// moved into src/ and was still being written into new files.
//
// address        0x004B1FF0
// measured tier  MISMATCH
// divergence     1
//
// The WHOLE unit as measured, scaffolding included: for the units
// that are byte-exact yet refuse extraction, the agent tuned the
// emitted scaffolding and the body alone will not reproduce the
// verdict. To resume, copy everything below back over
//   build/byte-match/004b1ff0/unit.cpp
// and score it with tools/agent_brief.py.
// GENERATED SKELETON - tools/emit_translation_unit.py
// subject: ?allocate_energy@SocialWin@@QAEXHH@Z  at 0x004B1FF0  (300 bytes)
//
// A VERIFICATION ARTIFACT, not product source: classes are opaque and
// globals are bound to fixed addresses, because both are byte-visible
// and both differ from the style src/ is written in.
//
// The VC6 dialect limits and the source-form rules used to live here.
// They are knowledge, not scaffolding, so they now live in the agent
// system prompt (mizuchi.yaml, plugins.claude-runner.systemPrompt),
// where they can be edited without regenerating anything and are in
// context from the first token rather than behind a file read. This
// emitter computes declarations; it does not carry lessons.

void SocialWin::allocate_energy(int a1, int a2) {
    int limit = energy_limit(factionID_);
    pendingAlloc_[a1] = a2;

    while (pendingAlloc_[2] + pendingAlloc_[0] + pendingAlloc_[1] < 10) {
        for (int attempts = 0; attempts < 3; ++attempts) {
            int candidate = (a1 + attempts + 1) % 3;
            if (a1 == candidate ||
                (energyLockButtons_[candidate].checked_ == 0 &&
                 pendingAlloc_[candidate] < limit)) {
                ++pendingAlloc_[candidate];
                break;
            }
        }
    }

    while (pendingAlloc_[2] + pendingAlloc_[0] + pendingAlloc_[1] > 10) {
        for (int attempts = 0; attempts < 3; ++attempts) {
            int candidate = (a1 + attempts + 1) % 3;
            if (a1 == candidate ||
                (energyLockButtons_[candidate].checked_ == 0 &&
                 pendingAlloc_[candidate] != 0)) {
                --pendingAlloc_[candidate];
                break;
            }
        }
    }
}

/*
 * Purpose: The SubInterface status slot. Opening repaints the front, shows
 *          every flat button and energy lock, refreshes the main view, slides
 *          the window in and shows it; closing slides it back out, hides it,
 *          and hides the same buttons again.
// ORIGINAL: 0x004B2120 ?on_status@SocialWin@@QAEXH@Z 0x004B2120-0x004B2204 FILE BYTE_EXACT
// symbol    ?on_status@SocialWin@@UAEXH@Z
// size      228 bytes
// prototype void (__thiscall ?on_status@SocialWin@@QAEXH@Z)(SocialWin* this, int)
// callers   0   call targets   6
// kind      game
// flags     frame;sp_ready;purged_ok
// calls     0x0045D440 0x0045D970 0x005D56B0 0x005ED9D0 0x005EDCD0 0x005FCBB0
// indirect  0x004B213E 0x004B2152 0x004B216F 0x004B21D6 0x004B21F1
*/
void SocialWin::on_status(int mode) {
    if (mode != 0) {
        static_cast<GraphicWin *>(this)->on_redraw();
        FlatButton *button = flatButtons_;
        int count = 0x23;
        do {
            button->show(0);
            ++button;
            --count;
        } while (count != 0);
        CheckButton *lock = energyLockButtons_;
        count = 3;
        do {
            lock->show(0);
            ++lock;
            --count;
        } while (count != 0);
        MainInterfaceGlobal.update(0);
        do_all_draws();
        slide_show(this, 0);
        this->Win::show(3);
    } else {
        slide_hide(this, 0);
        this->Win::hide();
        do_all_draws();
        FlatButton *button = flatButtons_;
        int count = 0x23;
        do {
            button->hide();
            ++button;
            --count;
        } while (count != 0);
        CheckButton *lock = energyLockButtons_;
        count = 3;
        do {
            lock->hide();
            ++lock;
            --count;
        } while (count != 0);
    }
}

// Original interface slot 3 ignores its coordinates and dismisses the
// tutorial. Its seed's int result is incidental EAX from reset; interface
// callers consume no result. Installing the full interface contract remains
// part of the shared SubInterface hierarchy recovery.
// ORIGINAL: 0x004B2210 ?on_iface_left_click@SocialWin@@QAEHHH@Z 0x004B2210-0x004B221D BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Original4B2210 loads8C6E68 and calls4BDDE0, then returns with8bytes callee cleanup. Neither coordinate is read. Table66DA50 slot3 identifies the secondary-interface callback; the current incomplete SubInterface contract still needs coordinated repair.", "The catalogued int return forwards incidental EAX from reset; interface slot3 callers do not consume it and the family contract is void(int,int). Preserve the seed identity and original exact obligation while publishing the compiler-observed source symbol."], "reason": "Home the tutorial-dismissal interface handler on SocialWin using the real process-lifetime TutorialWindow and recovered reset service."}
// symbol    ?on_iface_left_click@SocialWin@@UAEXHH@Z
void SocialWin::on_iface_left_click(int, int) {
    TutorialWindow.reset();
}

// Superseded seed deleted; seed paths below are historical Git provenance.
// ORIGINAL: 0x004B2220 ?on_iface_right_click@SocialWin@@QAEXHH@Z 0x004B2220-0x004B23FA BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Original4B2220..4B23FA first resets TutorialWindow then tests interface-relative1E84C/1E85C/1E86C/1E83C, which are complete-object rectangles1F260/1F270/1F280/1F250. Labels.strings_ptr offsetsD24/D28/D2C/D1C select labels841/842/843/839; first match wins.", "Original4B2256/59 swaps argument stack contents before passing their reversed slot addresses to MainInterfaceGlobal.client_to_screen; this preserves logical x/y rather than the swapped coordinates in the seed. Every matching path constructs a degenerate screen rectangle and calls set_bubble_text on7AE820; no match only dismisses the tutorial."], "reason": "Recover social-panel tooltip selection with genuine rectangle members, label storage and the main-interface window receiver."}
// symbol    ?on_iface_right_click@SocialWin@@UAEXHH@Z
void SocialWin::on_iface_right_click(int x, int y) {
    TutorialWindow.reset();
    if (in_box(x, y, &tooltipEconomy_)) {
        main_interface_bubble_callback(StringTable.get(Labels.strings_ptr[841]), x, y);
        return;
    }
    if (in_box(x, y, &tooltipLabs_)) {
        main_interface_bubble_callback(StringTable.get(Labels.strings_ptr[842]), x, y);
        return;
    }
    if (in_box(x, y, &tooltipPsych_)) {
        main_interface_bubble_callback(StringTable.get(Labels.strings_ptr[843]), x, y);
        return;
    }
    if (in_box(x, y, &tooltipEffects_)) {
        main_interface_bubble_callback(StringTable.get(Labels.strings_ptr[839]), x, y);
    }
}

/*
Purpose: Unknown; the legacy implementation ignores its arguments and returns.
// ORIGINAL: 0x004B2400 ?on_iface_left_down@SocialWin@@QAEXHH@Z 0x004B2400-0x004B2403 BYTE_EXACT
// symbol    ?on_iface_left_down@SocialWin@@UAEXHH@Z
// size      3 bytes
// prototype void (__thiscall ?on_iface_left_down@SocialWin@@QAEXHH@Z)(SocialWin* this, int, int)
// callers   0   call targets   0
// kind      game
// flags     hidden;sp_ready;purged_ok
// calls     (none)
Return Value: n/a
Status: Complete
*/
void SocialWin::on_iface_left_down(int, int) {
}

/*
Purpose: Unknown; the legacy implementation ignores its arguments and returns.
// ORIGINAL: 0x004B2410 ?on_iface_right_down@SocialWin@@QAEXHH@Z 0x004B2410-0x004B2413 BYTE_EXACT
// symbol    ?on_iface_right_down@SocialWin@@UAEXHH@Z
// size      3 bytes
// prototype void (__thiscall ?on_iface_right_down@SocialWin@@QAEXHH@Z)(SocialWin* this, int, int)
// callers   0   call targets   0
// kind      game
// flags     hidden;sp_ready;purged_ok
// calls     (none)
Return Value: n/a
Status: Complete
*/
void SocialWin::on_iface_right_down(int, int) {
}

/*
Purpose: Dismiss the bubble text when the pointer leaves. The whole body is two
         consecutive calls to the static Win::clear_bubble_text and nothing
         else; the arguments are ignored.

         The SECOND call is not a transcription error. The original issues it,
         and the two are observationally identical unless something re-arms the
         bubble between them - which is why the fixture re-arms it rather than
         asserting a single refresh and calling that agreement.
// ORIGINAL: 0x004B2420 ?on_iface_mouse_move@SocialWin@@QAEXHH@Z 0x004B2420-0x004B242D BYTE_EXACT
// symbol    ?on_iface_mouse_move@SocialWin@@UAEXHH@Z
// size      13 bytes
// prototype void (__thiscall ?on_iface_mouse_move@SocialWin@@QAEXHH@Z)(SocialWin* this, int, int)
// callers   0   call targets   1
// kind      game
// flags     hidden;sp_ready;purged_ok
// calls     0x005F8500
Return Value: n/a
Status: Complete
*/
void SocialWin::on_iface_mouse_move(int, int) {
    ::Win::clear_bubble_text();
    ::Win::clear_bubble_text();
}

/*
Purpose: Dismiss the bubble text when the pointer leaves. The whole body is two
         consecutive calls to the static Win::clear_bubble_text and nothing
         else; the arguments are ignored.

         The SECOND call is not a transcription error. The original issues it,
         and the two are observationally identical unless something re-arms the
         bubble between them - which is why the fixture re-arms it rather than
         asserting a single refresh and calling that agreement.
// ORIGINAL: 0x004B2430 ?on_iface_mouse_leave@SocialWin@@QAEXHH@Z 0x004B2430-0x004B243D BYTE_EXACT
// symbol    ?on_iface_mouse_leave@SocialWin@@UAEXHH@Z
// size      13 bytes
// prototype void (__thiscall ?on_iface_mouse_leave@SocialWin@@QAEXHH@Z)(SocialWin* this, int, int)
// callers   0   call targets   1
// kind      game
// flags     hidden;sp_ready;purged_ok
// calls     0x005F8500
Return Value: n/a
Status: Complete
*/
void SocialWin::on_iface_mouse_leave(int, int) {
    ::Win::clear_bubble_text();
    ::Win::clear_bubble_text();
}

/*
Purpose: Unknown; the legacy implementation ignores its arguments and returns.
// ORIGINAL: 0x004B2440 ?on_iface_selected@SocialWin@@QAEXHH@Z 0x004B2440-0x004B2443 BYTE_EXACT
// symbol    ?on_iface_selected@SocialWin@@UAEXHH@Z
// size      3 bytes
// prototype void (__thiscall ?on_iface_selected@SocialWin@@QAEXHH@Z)(SocialWin* this, int, int)
// callers   0   call targets   0
// kind      game
// flags     hidden;sp_ready;purged_ok
// calls     (none)
Return Value: n/a
Status: Complete
*/
void SocialWin::on_iface_selected(int, int) {
}

/*
Purpose: Unknown; the legacy implementation ignores its arguments and returns.
// ORIGINAL: 0x004B2450 ?on_iface_left_double_click@SocialWin@@QAEXHH@Z 0x004B2450-0x004B2453 BYTE_EXACT
// symbol    ?on_iface_left_double_click@SocialWin@@UAEXHH@Z
// size      3 bytes
// prototype void (__thiscall ?on_iface_left_double_click@SocialWin@@QAEXHH@Z)(SocialWin* this, int, int)
// callers   0   call targets   0
// kind      game
// flags     hidden;sp_ready;purged_ok
// calls     (none)
Return Value: n/a
Status: Complete
*/
void SocialWin::on_iface_left_double_click(int, int) {
}

/*
Purpose: Unknown; the legacy implementation ignores its arguments and returns.
// ORIGINAL: 0x004B2460 ?on_iface_right_double_click@SocialWin@@QAEXHH@Z 0x004B2460-0x004B2463 BYTE_EXACT
// symbol    ?on_iface_right_double_click@SocialWin@@UAEXHH@Z
// size      3 bytes
// prototype void (__thiscall ?on_iface_right_double_click@SocialWin@@QAEXHH@Z)(SocialWin* this, int, int)
// callers   0   call targets   0
// kind      game
// flags     hidden;sp_ready;purged_ok
// calls     (none)
Return Value: n/a
Status: Complete
*/
void SocialWin::on_iface_right_double_click(int, int) {
}

// Superseded seed deleted; seed paths below are historical Git provenance.
// ORIGINAL: 0x004B2470 ?on_iface_button_clicked@SocialWin@@QAEXH@Z 0x004B2470-0x004B264E FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["src/recovered/units/004b2470.cpp retained original identity and spans", "recovery/tasks/interface-contract-report-closure.json authorized ownership recovery", "original:0x004B2470 complete control/member accesses and concrete interface table"], "reason": "Recover the concrete SubInterface owner operation through genuine window members and source-owned globals. Original table/call evidence identifies the callback receiver; the retained compatible seed supplies its complete original intervals, not an executable-address forwarding implementation."}
// symbol    ?on_iface_button_clicked@SocialWin@@UAEXH@Z
// RECOVERY_ASSOCIATED: v1 switch_targets 0x004B2470 0x004B2650 0x004B2668 0x004B2490
void SocialWin::on_iface_button_clicked(int button_id) {
    TutorialWindow.reset();

    int index;
    int delta;
    switch (button_id) {
    case 0x1D: index = 0; delta = -1; break;
    case 0x1E: index = 0; delta = 1; break;
    case 0x1F: index = 2; delta = -1; break;
    case 0x20: index = 2; delta = 1; break;
    case 0x21: index = 1; delta = -1; break;
    case 0x22: index = 1; delta = 1; break;
    default: return;
    }

    currentAlloc_[index] += delta;
    if (currentAlloc_[index] < 0) currentAlloc_[index] = 0;
    const int limit = energy_limit(factionID_);
    if (currentAlloc_[index] > limit) {
        field_2C5C_ = 1;
        currentAlloc_[index] = energy_limit(factionID_);
    }

    allocate_energy(index, currentAlloc_[index]);

    for (int allocation = 0; allocation < 3; ++allocation) {
        currentAlloc_[allocation] = pendingAlloc_[allocation];
    }

    PlayersData[factionID_].se_alloc_psych = pendingAlloc_[1];
    PlayersData[factionID_].se_alloc_labs = pendingAlloc_[2];
    social_set(factionID_);

    social_calc(&socCategory_, &socEffect_, factionID_, 0, 0);
    social_calc(&socCategory_, &PlayersData[factionID_].soc_effect_pending,
                factionID_, 0, 0);
    energy_compute(factionID_, 1);

    breakthroughTurns_ = BreakthroughTurnsGlobal;
    netIncome_ = NetIncomeGlobal;
    social_calc(&PlayersData[factionID_].soc_category_pending,
                &PlayersData[factionID_].soc_effect_pending, factionID_, 0, 0);
    redraw();
}

/*
Purpose: Unknown; the legacy implementation ignores its arguments and returns.
// ORIGINAL: 0x004B2670 ?on_iface_button_toggled@SocialWin@@QAEXHH@Z 0x004B2670-0x004B2673 BYTE_EXACT
// symbol    ?on_iface_button_toggled@SocialWin@@UAEXHH@Z
// size      3 bytes
// prototype void (__thiscall ?on_iface_button_toggled@SocialWin@@QAEXHH@Z)(SocialWin* this, int, int)
// callers   0   call targets   0
// kind      game
// flags     hidden;sp_ready;purged_ok
// calls     (none)
Return Value: n/a
Status: Complete
*/
void SocialWin::on_iface_button_toggled(int, int) {
}

/*
Purpose: Unknown; the legacy implementation ignores its arguments and returns.
// ORIGINAL: 0x004B2680 ?on_iface_group_clicked@SocialWin@@QAEXHHH@Z 0x004B2680-0x004B2683 BYTE_EXACT
// symbol    ?on_iface_group_clicked@SocialWin@@UAEXHHH@Z
// size      3 bytes
// prototype void (__thiscall ?on_iface_group_clicked@SocialWin@@QAEXHHH@Z)(SocialWin* this, int, int, int)
// callers   0   call targets   0
// kind      game
// flags     hidden;sp_ready;purged_ok
// calls     (none)
Return Value: n/a
Status: Complete
*/
void SocialWin::on_iface_group_clicked(int, int, int) {
}

/*
// ORIGINAL: 0x004B2690 ?show@SocialWin@@QAEXH@Z 0x004B2690-0x004B26AB BYTE_EXACT
// symbol    ?show@SocialWin@@UAEXH@Z
// size      27 bytes
// prototype void (__thiscall ?show@SocialWin@@QAEXH@Z)(SocialWin* this, int)
// callers   1   call targets   2
// kind      game
// flags     hidden;sp_ready;purged_ok
// calls     0x0045D310 0x005F7E90
Status: Complete
*/
void SocialWin::show(int visible) {
    if (!is_visible()) {
        SubInterface::set_iface_mode();
    }
}

/*
// ORIGINAL: 0x004B26B0 ?hide@SocialWin@@QAEXXZ 0x004B26B0-0x004B26C9 BYTE_EXACT
// symbol    ?hide@SocialWin@@UAEXXZ
// size      25 bytes
// prototype void (__thiscall ?hide@SocialWin@@QAEXXZ)(SocialWin* this)
// callers   1   call targets   2
// kind      game
// flags     hidden;sp_ready;purged_ok
// calls     0x0045D380 0x005F7E90
Status: Complete
*/
void SocialWin::hide() {
    if (is_visible()) {
        SubInterface::release_iface_mode();
    }
}

// ORIGINAL: 0x004B26D0 ?close@SocialWin@@QAEXXZ 0x004B26D0-0x004B273C FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["The 0x004B26D0 body closes 35 FlatButton objects from +0x6020 at sizeof(FlatButton) stride, then four ButtonGroup objects from +0x1EB84 and a final group at +0x1EDD4.", "The existing SocialWin layout declares those exact arrays and the image finishes by clearing +0x2C28 and setting hover/effect selectors +0xA2C,+0xA30,+0x2C24 to minus one."], "reason": "Recover SocialWin cleanup through its real button arrays and named state members."}
void SocialWin::close() {
    for (int i = 0; i < 35; ++i) {
        flatButtons_[i].close();
    }
    for (int j = 0; j < 4; ++j) {
        buttonGroups_[j].close();
    }
    buttonGroup_.close();
    resetting_ = 0;
    hover_selection_ = -1;
    effect_hover_button_id_ = -1;
    effectMaximize_ = -1;
}

// Existing source owners behind the original storage used by init:
// InterfaceRegistry[2] is the SubInterface pointer slot at 0x007AE7F8;
// MainInterfaceGlobal.rect4_ is the RECT at 0x007AF5A0, and its
// right_frame_rect_/lower_frame_rect_ are the RECTs at 0x007AF5B0/0x007AF5D0.
// The info panel RECT at 0x007AF5C0 is copied through info_panel_frame().
// TutorialWindow owns stage dword 0x008CC228 at tour_stage_. The tutorial
// social RECT 0x008C5380 is TutWinSocWindow.categoryHeaders_[0], not this init
// receiver's rectangle; preserve that singleton relationship.
// DefaultFontFace and DefaultLargeFontFace are the genuine source-owned
// globals already bound to the original face-name slots at 0x00691B2C/30.
// The "socwin.pcx" literal is original 0x006874B0.
// TutorialStage 0x008CC228 - the int the tutorial entry stores 5 into.
// TutorialSocRect 0x008C5380 - the RECT TutWin::soc_rect fills.
// The "SOCWIN" literal is original 0x006874BC.
// ConsoleGlobal is the modal parent passed to the original window init.

/*
 * Purpose: Build the social panel for one faction: close every button and
 *          group, reset the hover state, lay out the panel's rectangles and
 *          fonts from MainInterface's screen metrics, extract the sprite
 *          sheets into the icon runs, size the window over the main view,
 *          seed the allocation sliders from SocialAllocTable, then create the
 *          category grid, the effect column, the energy locks and the six
 *          header toggles - each with its label and bubble text. A negative
 *          faction id builds without the tutorial hand-off.
// ORIGINAL: 0x004B2740 ?init@SocialWin@@QAEXH@Z 0x004B2740-0x004B3C7D;0x00659A0A-0x00659A1F FILE BYTE_EXACT
// TRIED: full-function transcription (~1448 instructions, sim 0.57 vs
//        original at /O2 /Oy-); diverges at instr #9. Receivers for member
//        calls were traced by hand from `mov ecx,...` immediately preceding
//        each call site.
// size      5458 bytes
// prototype void (__thiscall ?init@SocialWin@@QAEXH@Z)(SocialWin* this, int factionID)
// callers   2   call targets   26
// kind      game
// flags     frame;sp_ready;purged_ok
// calls     0x0045D380 0x004AECE0 0x004BA650 0x004BC640 0x004BDFE0 0x005B4730 0x005D4EF0 0x005D5250 0x005D7210 0x005D7410 0x005D7670 0x005D7DE0 0x005DAC70 0x005DFF00 0x005E2DD3 0x005E39A0 0x00607210 0x00607550 0x006169A0 0x00618F40 0x0062B7F0 0x0062B810 0x0062B850 0x0062B870 0x006337E0 0x00645470
*/
void SocialWin::init(int faction_id) {
    Buffer sheet;
    // One RECT scratch local ([ebp-0x1C]) serves the panel split, every
    // corner box and the window frame below.
    RECT rect;
    // 0x4B3BE4: soc_rect's two outputs own [ebp-0x40]/[ebp-0x3C]; they are
    // never overlaid on the dead faction_id/positive slots, so they live at
    // function scope. Both stay uninitialised, as in the image.
    int out_a;
    int out_b;
    // One counter runs the modifier-digit loop and the inner model loop of
    // the category rows. Its symbol number is taken at the digit loop: below
    // the 0x4B33D1 index temporary's operand key, so that temporary is the
    // base and the sum is formed in place (add eax,edi); its web is still
    // made after a1's, which gives the 0x4B349C join reload order (counter,
    // then faction_id). A counter first used at the model loop numbers above
    // the temporary (lea ecx,[edi+eax]); a1 reused gives the other join order.
    int j;

    for (int i = 0; i < 0x23; ++i) {
        flatButtons_[i].close();
    }
    for (int group_index = 0; group_index < 4; ++group_index) {
        buttonGroups_[group_index].close();
    }
    buttonGroup_.close();

    hover_selection_ = -1;
    effect_hover_button_id_ = -1;
    resetting_ = 0;
    effectMaximize_ = -1;
    // The interface-mode registry's own state: the SubInterface base pointer
    // and its mode field.
    register_iface(2);
    int a1 = faction_id;
    int positive = (a1 < 0) ? 1 : 0;
    a1 = ABS(a1);
    factionID_ = a1;
    int wide_screen = WinScreenWidth != 800;

    // 0x4B2848: two constants (4 and -4) = the expand helper with -4, -4.
    tutRect14_ = MainInterfaceGlobal.info_panel_frame();
    expand_rect(&tutRect14_, -4, -4);

    set_rect(&tutRect1_, 0x271, 4, 0x306, 0xfa);

    {
        // Four-edge setter: the image forms the bottom (lea) before the
        // stores and bases the row pointer at .right (0x4B2896).
        int v = 0x1d;
        for (int i = 0; i < 10; ++i) {
            set_rect(&tutRects2_[i], 0x274, v, 0x303, v + 0x14);
            v += 0x16;
        }
    }

    // 0x4B28C0: the Mac's sequence (0x1C8CA0..): a 0x1EC-wide rect centred
    // in 0x321, cut to 0xA2 wide, copied, then shifted by its width plus 3
    // for each next panel. VC6 folds it to the image's register-held edges.
    set_rect(&rect, 0, 0x13a, 0x1ec, 0x14e);
    offset_rect(&rect, (0x321 - rect_width(&rect)) / 2, 0);
    rect.right = rect.left + 0xa2;
    tutRect13_ = rect;
    offset_rect(&rect, rect.right - rect.left + 3, 0);
    tutRect12_ = rect;
    offset_rect(&rect, rect.right - rect.left + 3, 0);
    tutRect11_ = rect;
    set_rect(&categoryHeaders_[0], 0x1a, 4, 0x26e, 0x4a);
    set_rect(&categoryHeaders_[1], 0x1a, 0x4d, 0x26e, 0x93);
    set_rect(&categoryHeaders_[2], 0x1a, 0x96, 0x26e, 0xdc);
    set_rect(&categoryHeaders_[3], 0x1a, 0xdf, 0x26e, 0x125);
    // PARKED (w2b r30-r31): the image serves 0x143 in edi over rows 3-4 (0x4B2AAF), ours 0x145. It is a
    // key-0 id-order tie (BACKEND 85): ours has two single frees (const 3 and const 4 pieces) on top of the
    // deletion run that feeds this re-split; the image's order needs one. The -4 web of the
    // tooltipEffects_ inset below is the lever. Code-preserving spellings do not move it.
    set_rect(&modelRects_[0], 0x1d, 0x1d, 0xaf, 0x31);
    set_rect(&modelRects_[1], 0xb1, 0x1d, 0x143, 0x31);
    set_rect(&modelRects_[2], 0x145, 0x1d, 0x1d7, 0x31);
    set_rect(&modelRects_[3], 0x1d9, 0x1d, 0x26b, 0x31);
    set_rect(&modelRects_[4], 0x1d, 0x66, 0xaf, 0x7a);
    set_rect(&modelRects_[5], 0xb1, 0x66, 0x143, 0x7a);
    set_rect(&modelRects_[6], 0x145, 0x66, 0x1d7, 0x7a);
    set_rect(&modelRects_[7], 0x1d9, 0x66, 0x26b, 0x7a);
    set_rect(&modelRects_[8], 0x1d, 0xaf, 0xaf, 0xc3);
    set_rect(&modelRects_[9], 0xb1, 0xaf, 0x143, 0xc3);
    set_rect(&modelRects_[10], 0x145, 0xaf, 0x1d7, 0xc3);
    set_rect(&modelRects_[11], 0x1d9, 0xaf, 0x26b, 0xc3);
    set_rect(&modelRects_[12], 0x1d, 0xf8, 0xaf, 0x10c);
    set_rect(&modelRects_[13], 0xb1, 0xf8, 0x143, 0x10c);
    set_rect(&modelRects_[14], 0x145, 0xf8, 0x1d7, 0x10c);
    set_rect(&modelRects_[15], 0x1d9, 0xf8, 0x26b, 0x10c);
    set_rect(&tooltipFactionPower_, 0x271, 0xfd, 0x306, 0x12d);

    // The three lower panels: the lower frame, widened to the main frame's
    // left edge, inset by 4 then by 3 (0x4B2BDF: two unfolded adds), split
    // into thirds; each next panel is the previous one shifted by its width
    // plus the 3-pixel gap. 0x4B2BD7 keeps the copy's dead left store.
    rect = MainInterfaceGlobal.lower_frame_rect_;
    rect.left = MainInterfaceGlobal.rect4_.left;
    expand_rect(&rect, -4, -4);
    expand_rect(&rect, -3, -3);
    rect.right = rect.left + (rect.right - rect.left + 3) / 3 - 3;
    tooltipEconomy_ = rect;
    offset_rect(&rect, rect.right - rect.left + 3, 0);
    tooltipPsych_ = rect;
    offset_rect(&rect, rect.right - rect.left + 3, 0);
    // 0x4B2C5F re-reads the lower frame's right edge (add eax,-7).
    rect.right = MainInterfaceGlobal.lower_frame_rect_.right - 7;
    tooltipLabs_ = rect;

    rect = MainInterfaceGlobal.rect4_;
    expand_rect(&rect, -4, -4);
    rect.bottom = tooltipLabs_.top - 6;
    tutRect9_ = rect;

    tooltipEffects_ = MainInterfaceGlobal.right_frame_rect_;
    expand_rect(&tooltipEffects_, -4, -4);

    // Header toggle boxes, two per panel: economy -> [3],[4], psych ->
    // [7],[8], labs -> [5],[6] (image order 0x4B2D1F..0x4B2EE9); the Mac's
    // inset-by-3 helper, then the 0x14 edges.
    rect = tooltipEconomy_;
    expand_rect(&rect, -3, -3);
    rect.right = rect.left + 0x14;
    rect.bottom = rect.top + 0x14;
    tutRects1_[3] = rect;
    rect = tooltipEconomy_;
    expand_rect(&rect, -3, -3);
    rect.left = rect.right - 0x14;
    rect.bottom = rect.top + 0x14;
    tutRects1_[4] = rect;
    rect = tooltipPsych_;
    expand_rect(&rect, -3, -3);
    rect.right = rect.left + 0x14;
    rect.bottom = rect.top + 0x14;
    tutRects1_[7] = rect;
    rect = tooltipPsych_;
    expand_rect(&rect, -3, -3);
    rect.left = rect.right - 0x14;
    rect.bottom = rect.top + 0x14;
    tutRects1_[8] = rect;
    rect = tooltipLabs_;
    expand_rect(&rect, -3, -3);
    rect.right = rect.left + 0x14;
    rect.bottom = rect.top + 0x14;
    tutRects1_[5] = rect;
    rect = tooltipLabs_;
    expand_rect(&rect, -3, -3);
    rect.left = rect.right - 0x14;
    rect.bottom = rect.top + 0x14;
    tutRects1_[6] = rect;

    // Lock boxes in each panel's lower-left corner.
    // PARKED (w2b r30): the image loads the labs box's left edge ([eax], +3) before the psych box's last
    // store (0x4B2F27); ours loads it after. It is a scheduler order difference with the same dependences.
    // Swapped right/top, written-out insets and direct targets do not move it.
    rect = tooltipEconomy_;
    expand_rect(&rect, -3, -3);
    rect.right = rect.left + 0x18;
    rect.top = rect.bottom - 0xe;
    tutRects1_[0] = rect;
    rect = tooltipPsych_;
    expand_rect(&rect, -3, -3);
    rect.right = rect.left + 0x18;
    rect.top = rect.bottom - 0xe;
    tutRects1_[1] = rect;
    rect = tooltipLabs_;
    expand_rect(&rect, -3, -3);
    rect.right = rect.left + 0x18;
    rect.top = rect.bottom - 0xe;
    tutRects1_[2] = rect;

    // 0x4B2FB0: the Mac twin (0x1C9660) tests the screen width and runs two
    // identical nine-font arms; VC6 cross-jumps them into one copy and leaves
    // the dead `test` before the first Font::init. Keeping wide_screen live
    // until here also gives the image's 0x143/0x145 register choice.
    if (!wide_screen) {
        font1_.init(DefaultFontFace, 0xe, 1);
        font2_.init(DefaultFontFace, 0xe, 1);
        font3_.init(DefaultLargeFontFace, 0xe, 1);
        font4_.init(DefaultLargeFontFace, 0xe, 1);
        font5_.init(DefaultFontFace, 0xc, 0);
        font6_.init(DefaultFontFace, 0xb, 1);
        font6_.unk_1_ = 3;
        font7_.init(DefaultFontFace, 0xb, 0);
        font7_.unk_1_ = 3;
        font8_.init(DefaultLargeFontFace, 0xe, 1);
        font9_.init(DefaultLargeFontFace, 0xe, 1);
    } else {
        font1_.init(DefaultFontFace, 0xe, 1);
        font2_.init(DefaultFontFace, 0xe, 1);
        font3_.init(DefaultLargeFontFace, 0xe, 1);
        font4_.init(DefaultLargeFontFace, 0xe, 1);
        font5_.init(DefaultFontFace, 0xc, 0);
        font6_.init(DefaultFontFace, 0xb, 1);
        font6_.unk_1_ = 3;
        font7_.init(DefaultFontFace, 0xb, 0);
        font7_.unk_1_ = 3;
        font8_.init(DefaultLargeFontFace, 0xe, 1);
        font9_.init(DefaultLargeFontFace, 0xe, 1);
    }

    if (!effectIcons_[0].has_pixel_pointer()) {
// RECOVERY_LITERAL: v1 0x006874B0 0x006874BB $SG61815 0x004B2740
        sheet.load_pcx("socwin.pcx", 0, 10, 0xec);
        // Ten rows of three triplets; x restarts in the row clause. The Mac twin
        // (0x1C9864) indexes the sprite by the three counters (0x18C / 0x84 / 0x2C);
        // the index, not a running pointer, gives the image's x in ebx, sprite in edi.
        int x = 1;
        int y = 1;
        for (int r = 0; r < 10; y += 0x1b, ++r, x = 1) {
            for (int g = 0; g < 3; ++g) {
                for (int k = 0; k < 3; ++k) {
                    effectIcons_[r * 9 + g * 3 + k].extract(&sheet, WinFillColour, x, y,
                                                            0x1a, 0x1a, 0);
                    x += 0x1b;
                }
            }
        }
        energyAllocLock_[0].extract(&sheet, WinFillColour, 0xf5, 1, 0x18, 0xe, 0);
        energyAllocLock_[1].extract(&sheet, WinFillColour, 0xf5, 0x10, 0x18, 0xe, 0);
        // The Mac forms each arrow's y as i * 0x15 + 1 (0x1C9930); VC6
        // strength-reduces it to the image's y induction (0x4B31AE).
        for (int i = 0; i < 3; ++i) {
            energyAllocArrow_[i].extract(&sheet, WinFillColour, 0x13b, i * 0x15 + 1, 0x14, 0x14, 0);
            energyAllocArrow_[i + 3].extract(&sheet, WinFillColour, 0x150, i * 0x15 + 1, 0x14, 0x14, 0);
        }
        {
            int y = 0x10e;
            // The Mac indexes the slider per row and column (strides 0xB10
            // and 0x588, 0x1C9990).
            x = 1;
            // x = 1 ahead of y in the step: the image sets ebx before storing y
            // (equal-height latch instructions issue in tuple order; vc6sched).
            for (int r = 0; r < 3; x = 1, y += 0xf, ++r) {
                for (int c = 0; c < 2; ++c) {
                    energyAllocSlider_[r * 2 + c].init(0xe, 0xe, 0, 0);
                    // The original's call pushes seven arguments; the two
                    // trailing parameters read stack residue.
                    sheet.copy(&energyAllocSlider_[r * 2 + c], y, x, 0, 0, 0xe, 0xe);
                    x += 0xf;
                }
            }
        }
    }
    {
        int x = 0x115;
        for (j = 0; j < 5; ++j) {
            socEngModifierNums_[2 * j].extract(&sheet, WinFillColour, x, 0x6f, 0xd, 0xd, 0);
            socEngModifierNums_[2 * j + 1].extract(&sheet, WinFillColour, x, 0x7d, 0xd, 0xd, 0);
            x += 0xe;
        }
    }

    {
        int cx = (WinScreenWidth - 0x321) / 2;
        // Original 0x007AF59C is MainInterface::field_D7C_ at +0xD7C.
        int cy = (WinScreenHeight - MainInterfaceGlobal.field_D7C_) - 0x162;
        GraphicWin::init(cx, cy, 0x341, 0x162, 0x1000000,
            static_cast<Win *>(&ConsoleGlobal));
    }
    GraphicWin::fill(9);
    rect.left = 0x17;
    rect.top = 0;
    rect.right = 0x30a;
    rect.bottom = 0x162;
    // 0x4B32F1: lea ecx,[esi+0x444] with no null test = a member call.
    Buffer::box_sprite(&rect, &InterfaceBoxStyles[9]);
    {
        // 0x4B331A..0x4B3384: factionID_ is read once; the two fields are
        // re-read through the same scaled index after the member stores. The
        // image shares `faction * sizeof(PlayerData)` (shl ecx, 2) and reads
        // [ecx + field] four times: PlayersData[faction].field written out,
        // not a PlayerData pointer (VC6 keeps a named pointer and reads
        // [ecx + 0x324]).
        int faction = factionID_;
        int net_min = 10 - PlayersData[faction].se_alloc_psych - PlayersData[faction].se_alloc_labs;
        savedAlloc_[0] = net_min;
        pendingAlloc_[0] = net_min;
        currentAlloc_[0] = net_min;
        int lo = PlayersData[faction].se_alloc_psych;
        savedAlloc_[1] = lo;
        pendingAlloc_[1] = lo;
        currentAlloc_[1] = lo;
        int hi = PlayersData[faction].se_alloc_labs;
        savedAlloc_[2] = hi;
        pendingAlloc_[2] = hi;
        currentAlloc_[2] = hi;
    }
    reset();

    for (faction_id = 0; faction_id < 4; ++faction_id) {
        buttonGroups_[faction_id].init(faction_id, 0);
        for (j = 0; j < 4; ++j) {
            if (society_avail(faction_id, j, factionID_) == 0) {
                continue;
            }
            StringTemp[0] = 0;
            LPSTR name = SocialCategories[faction_id].name[j];
            strcat(StringTemp, StringTable.get(name));
            CharUpperA(StringTemp);
            // The rectangle's index is written out (lea eax, [edi + ebx*4 +
            // 0x1f15]); the button index is a named local, so it is formed
            // right after it (lea ecx, [edi + ebx*4] at 0x4B3407) and holds
            // ecx while the cell's left edge goes to edi. Written out at its
            // uses the index is formed after the edge loads (left in ecx).
            // Naming it for the rectangle too walks models_ by a pointer kept
            // in an extra frame slot (0x4B34AF indexes models_[faction_id]).
            // The init receiver is the array element itself: the image forms
            // the button address after the cell loads (0x4B341D), as the Mac
            // does (r29 at 0x1C9C3C, after the four edge loads), and the
            // later calls reuse it.
            RECT *cell = &modelRects_[j + faction_id * 4];
            int id = j + faction_id * 4;
            static_cast<BaseButton *>(&flatButtons_[id])->init(StringTemp,
                id, cell->left, cell->top, cell->right - cell->left,
                cell->bottom - cell->top, this, 0);
            FlatButton *button = &flatButtons_[id];
            button->hide();
            button->set_font(&font2_, 0, 0, 0);
            button->redraw();
            // label_text: the image loads the label (0x4B347A) into edx, the
            // round-robin register of an anonymous temporary, not label_get's
            // named local (eax).
            static_cast<BaseButton *>(button)->set_bubble_text(
                label_text(0xCF0 / 4));
            buttonGroups_[faction_id].add(static_cast<BaseButton *>(button));
        }
        // 0x4B34AF: the selected button id is the model plus row * 4. A named
        // local, so the sum is a candidate: the image computes it in eax, not
        // the next round-robin register.
        const int selected = static_cast<int>(socCategory_.models_[faction_id]) + faction_id * 4;
        buttonGroups_[faction_id].set(selected, 1);
    }

    // Effect column: eleven SocialEffects rows, row 3 skipped, so rows past
    // it use the previous slot (0x4B3513..0x4B353F).
    buttonGroup_.init(2, 0);
    for (faction_id = 0; faction_id < 11; ++faction_id) {
        if (faction_id == 3) {
            continue;
        }
        int index;
        if (faction_id < 3) {
            index = faction_id;
            StringTemp[0] = 0;
            strcat(StringTemp, SocialEffects[faction_id].set2);
        } else {
            index = faction_id - 1;
            StringTemp[0] = 0;
            strcat(StringTemp, SocialEffects[faction_id].set2);
        }
        CharUpperA(StringTemp);
        RECT *cell = &tutRects2_[index];
        FlatButton *button = &flatButtons_[17 + index];
        static_cast<BaseButton *>(button)->init(StringTemp, index + 0x11,
            cell->left, cell->top, cell->right - cell->left,
            cell->bottom - cell->top, this, 0);
        button->hide();
        button->set_font(&font2_, 0, 0, 0);
        button->redraw();
        // label_text: the label is an anonymous temporary (a round-robin
        // pick), as at 0xCF0 above; with label_get's named local the pointer
        // is one pick behind and 0x4B362F loads Labels into eax, not ecx.
        static_cast<BaseButton *>(button)->set_bubble_text(
            label_text(0xCF4 / 4 + index));
        buttonGroup_.add(static_cast<BaseButton *>(button));
    }

    {
        StringTemp[0] = 0;
        strcat(StringTemp, label_get(0x198 / 4));
        if (Language != 2) {
            CharUpperA(StringTemp);
        }
        FlatButton *button = &flatButtons_[16];
        // WORKAROUND(decl): the panel buttons below (27, 28 and the six header
        // toggles) are placed through BaseButton's RECT overload, whose reads
        // go through its parameter and so leave the `this` alias group. The
        // group's count is measured (vc6trace alias groups, BACKEND 102.7):
        // with 0 of the nine sites converted the tutRects1_[0] copy and the
        // tooltipPsych_ reload share bit 31 and 0x4B2F27 loses its order; with
        // all nine the tutRect9_ copy and the 0x1F274 load get separate bits
        // and 0x4B2C83 moves. Seven or eight sites fit; which one the original
        // wrote out is not evidenced (every single site measures the same).
        // Two toggles now use the five-argument form (BACKEND 175) and the
        // lock reads go through a local pointer to keep the count in range.
        static_cast<BaseButton *>(button)->init(StringTemp, 0x10,
            tutRect11_.left, tutRect11_.top, tutRect11_.right - tutRect11_.left,
            tutRect11_.bottom - tutRect11_.top, this, 0);
        button->hide();
        button->set_font(&font2_, 0, 0, 0);
        button->redraw();
    }

    // Initialize SocialWin flat buttons 27 and 28 from their separate labels.
    {
        StringTemp[0] = 0;
        strcat(StringTemp, label_get(0x4F4 / 4));
        CharUpperA(StringTemp);
        FlatButton *button = &flatButtons_[27];
        BaseButton *base_button = static_cast<BaseButton *>(button);
        base_button->init(StringTemp, 0x1B,
            &tutRect12_, this, 0);
        base_button->hide();
        button->set_font(&font2_, 0, 0, 0);
        base_button->redraw();
        base_button->set_bubble_text(
            StringTable.get(Labels.strings_ptr[0xD34 / 4]));
    }

    {
        StringTemp[0] = 0;
        strcat(StringTemp, StringTable.get(Labels.strings_ptr[0x194 / 4]));
        CharUpperA(StringTemp);
        FlatButton *button = &flatButtons_[28];
        BaseButton *base_button = static_cast<BaseButton *>(button);
        base_button->init(StringTemp, 0x1C,
            &tutRect13_, this, 0);
        base_button->hide();
        button->set_font(&font2_, 0, 0, 0);
        base_button->redraw();
    }

    // Each lock links its own sprite pointers to the two lock sprites.
    // WORKAROUND(decl): the lock boxes are read through a local pointer, so
    // their six field reads leave the `this` alias group (BACKEND 102.7).
    // That offsets the eight direct reads the two toggles below add; without
    // it the tutRects1_[0] copy and the tooltipPsych_ reload share bit 31 and
    // 0x4B2F27 loses its order. The bytes are the same; any one, two or all
    // three locks measure the same.
    // 0x4B380F/0x4B3849/0x4B387B: each lock's address is formed first and
    // the sprite stores go through it ([reg+0xA24], [reg+0xA28]).
    {
        CheckButton *lock = &energyLockButtons_[0];
        lock->unchecked_sprite_ = &energyAllocLock_[0];
        lock->checked_sprite_ = &energyAllocLock_[1];
        const RECT *box = &tutRects1_[0];
        lock->init(box->left, box->top,
            &MainInterfaceGlobal, 0);
    }
    {
        CheckButton *lock = &energyLockButtons_[1];
        lock->unchecked_sprite_ = &energyAllocLock_[0];
        lock->checked_sprite_ = &energyAllocLock_[1];
        const RECT *box = &tutRects1_[1];
        lock->init(box->left, box->top,
            &MainInterfaceGlobal, 0);
    }
    {
        CheckButton *lock = &energyLockButtons_[2];
        lock->unchecked_sprite_ = &energyAllocLock_[0];
        lock->checked_sprite_ = &energyAllocLock_[1];
        const RECT *box = &tutRects1_[2];
        lock->init(box->left, box->top,
            &MainInterfaceGlobal, 0);
    }
    // 0x4B38AD: a counted loop over the three locks.
    for (int lock = 0; lock < 3; ++lock) {
        energyLockButtons_[lock].hide();
    }

    // Header toggles, flat buttons 29..34, written out one by one in the
    // image (no loop). Even toggles borrow arrows 0..2, odd ones 3..5.
    {
        FlatButton *toggle = &flatButtons_[29];
        static_cast<BaseButton *>(toggle)->init(0, 0x1d, &tutRects1_[3], &MainInterfaceGlobal, 0);
        toggle->hide();
        toggle->set_report_icons(&energyAllocArrow_[0], &energyAllocArrow_[1],
            &energyAllocArrow_[2]);
        static_cast<BaseButton *>(toggle)->set_bubble_text(
            StringTable.get(Labels.strings_ptr[0xD24 / 4]));
    }
    {
        FlatButton *toggle = &flatButtons_[30];
        // WORKAROUND(decl): five-argument form for two of the six toggles
        // (BACKEND 175). The RECT overload shares the tutRects1_[4] address
        // with the panel copy above, which leaves a toggle-block piece that is
        // deferred and frees its id just before the effect loop's re-split;
        // the image needs exactly two of those ids gone (latch 0x4B35FE:
        // button, effect, cell, f). Any two of [4]..[8] measure the same.
        static_cast<BaseButton *>(toggle)->init(0, 0x1e, tutRects1_[4].left, tutRects1_[4].top,
            tutRects1_[4].right - tutRects1_[4].left, tutRects1_[4].bottom - tutRects1_[4].top,
            &MainInterfaceGlobal, 0);
        toggle->hide();
        toggle->set_report_icons(&energyAllocArrow_[3], &energyAllocArrow_[4],
            &energyAllocArrow_[5]);
        static_cast<BaseButton *>(toggle)->set_bubble_text(
            StringTable.get(Labels.strings_ptr[0xD24 / 4]));
    }
    {
        FlatButton *toggle = &flatButtons_[31];
        // WORKAROUND(decl): five-argument form for two of the six toggles
        // (BACKEND 175). The RECT overload shares the tutRects1_[5] address
        // with the panel copy above, which leaves a toggle-block piece that is
        // deferred and frees its id just before the effect loop's re-split;
        // the image needs exactly two of those ids gone (latch 0x4B35FE:
        // button, effect, cell, f). Any two of [4]..[8] measure the same.
        static_cast<BaseButton *>(toggle)->init(0, 0x1f, tutRects1_[5].left, tutRects1_[5].top,
            tutRects1_[5].right - tutRects1_[5].left, tutRects1_[5].bottom - tutRects1_[5].top,
            &MainInterfaceGlobal, 0);
        toggle->hide();
        toggle->set_report_icons(&energyAllocArrow_[0], &energyAllocArrow_[1],
            &energyAllocArrow_[2]);
        static_cast<BaseButton *>(toggle)->set_bubble_text(
            StringTable.get(Labels.strings_ptr[0xD28 / 4]));
    }
    {
        FlatButton *toggle = &flatButtons_[32];
        static_cast<BaseButton *>(toggle)->init(0, 0x20, &tutRects1_[6], &MainInterfaceGlobal, 0);
        toggle->hide();
        toggle->set_report_icons(&energyAllocArrow_[3], &energyAllocArrow_[4],
            &energyAllocArrow_[5]);
        static_cast<BaseButton *>(toggle)->set_bubble_text(
            StringTable.get(Labels.strings_ptr[0xD28 / 4]));
    }
    {
        FlatButton *toggle = &flatButtons_[33];
        static_cast<BaseButton *>(toggle)->init(0, 0x21, &tutRects1_[7], &MainInterfaceGlobal, 0);
        toggle->hide();
        toggle->set_report_icons(&energyAllocArrow_[0], &energyAllocArrow_[1],
            &energyAllocArrow_[2]);
        static_cast<BaseButton *>(toggle)->set_bubble_text(
            StringTable.get(Labels.strings_ptr[0xD2C / 4]));
    }
    {
        FlatButton *toggle = &flatButtons_[34];
        static_cast<BaseButton *>(toggle)->init(0, 0x22, &tutRects1_[8], &MainInterfaceGlobal, 0);
        toggle->hide();
        toggle->set_report_icons(&energyAllocArrow_[3], &energyAllocArrow_[4],
            &energyAllocArrow_[5]);
        static_cast<BaseButton *>(toggle)->set_bubble_text(
            StringTable.get(Labels.strings_ptr[0xD2C / 4]));
    }

    if (positive == 0) {
        if (tut_check2(8) != 0) {
            show(0);
            TutorialWindow.set_tour_stage(5);
            TutorialWindow.soc_rect(&TutWinSocWindow.categoryHeaders_[0], &out_a, &out_b);
            MapWin *window = MapWinTable[0];
            // 0x4B3C0B: test; jne to the vbase adjustment, null arm first.
            GraphicWin *graphics = MapWinTable[0] == 0
                ? 0 : static_cast<GraphicWin *>(window);
// RECOVERY_LITERAL: v1 0x006874BC 0x006874C3 $SG61924 0x004B2740
            TutorialWindow.tut_win(graphics, "SOCWIN", out_a, out_b,
                0, 1, -1, -1);
        }
        set_modal(0, pop_wait, &MainInterfaceGlobal);
        release_iface_mode();
    }
}

// Original interface table 0x0066DA50 slot 1 targets this shared complete body.
// RECOVERY_SHARED: v1 0x00404260 0x00404263 ?on_iface_scrolled@SocialWin@@UAEXHH@Z 0x004B2120
inline void SocialWin::on_iface_scrolled(int, int) {}
// Original interface table 0x0066DA50 slot 2 targets this shared complete body.
// RECOVERY_SHARED: v1 0x00404260 0x00404263 ?on_iface_scrolling@SocialWin@@UAEXHH@Z 0x004B2120
inline void SocialWin::on_iface_scrolling(int, int) {}
// Original interface table 0x0066DA50 slot 6 targets this shared complete body.
// RECOVERY_SHARED: v1 0x00404260 0x00404263 ?on_iface_left_up@SocialWin@@UAEXHH@Z 0x004B2120
inline void SocialWin::on_iface_left_up(int, int) {}

// Original interface table 0x0066DA50 slot 14 targets this shared complete body.
// RECOVERY_SHARED: v1 0x00404250 0x00404255 ?on_iface_button_pressed@SocialWin@@UAEHH@Z 0x004B2120
inline int SocialWin::on_iface_button_pressed(int) {
    return 0;
}

// Original interface table 0x0066DA50 slot 17 targets this shared complete body.
// RECOVERY_SHARED: v1 0x00404250 0x00404255 ?on_iface_dialog_back_draw@SocialWin@@UAEHPAVGraphicWin@@@Z 0x004B2120
inline int SocialWin::on_iface_dialog_back_draw(GraphicWin *) {
    return 0;
}

// Original interface table 0x0066DA50 slot 18 targets this shared complete body.
// RECOVERY_SHARED: v1 0x00404240 0x00404245 ?on_iface_dialog_item_back_draw@SocialWin@@UAEHPAVGraphicWin@@HHPAUtagRECT@@@Z 0x004B2120
inline int SocialWin::on_iface_dialog_item_back_draw(GraphicWin *, int, int, RECT *) {
    return 0;
}

/*
Purpose: Step the receiver back to the subobject ??_GSocialWin@@UAEPAXI@Z
         expects, then forward unchanged.
// ORIGINAL: 0x004B3F90 ??_GSocialWin@@WEEE@AEPAXI@Z 0x004B3F90-0x004B3F9B BYTE_EXACT
// symbol    ??_ESocialWin@@WEEE@AEPAXI@Z
// CORRECTED from ??3SocialWin@@SAXPAXI@Z
//   11 bytes, `sub ecx, 0x444; jmp 0x004B3F50` into
//   ??_GSocialWin@@UAEPAXI@Z, which executes `ret 4`; no stack access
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
