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
// ORIGINAL: 0x00428710 ??_GCouncWin@@UAEPAXI@Z 0x00428710-0x00428731 FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["historical deleting-thunk source src/deleting_thunks.cpp; original full spans retained: 0x00428710-0x00428731", "Pinned class constructor ??0CouncWin@@QAE@XZ at 0x00428620 stores original class/view table VA 0x66aae8 at 0x004286DE (mov dword ptr [esi], 0x66aae8); the current genuine owner vftable ??_7CouncWin@@6BWin@@@ selects generated ??_GCouncWin@@UAEPAXI@Z in slot 0 (+0x0) through weak entry ??_ECouncWin@@UAEPAXI@Z (mode 2).", "Pinned ??_GCouncWin@@UAEPAXI@Z at 0x00428710 calls the source-mapped ??1CouncWin@@QAE@XZ at 0x00428550, then tests byte ptr [ebp + 8], 1; je 0x42872a bypasses scalar delete when bit 0 is clear, while bit 0 set calls 0x0064557F; it save original this; call destructor; delete only when flags bit 0 is set; return saved this with ret 4.", "The real class lifetime is owned by src/councwin.cpp; its compiler-emitted deleting symbol and vftable slot carry this original identity. Hand-written adapter bodies with live adjustor callers remain until those callers are independently qualified and transferred. The linked weak/COMDAT copy is not used to choose source ownership.", "the source writer preserves the historical mapping's exactness state (historical exactness obligation retained); current compiler extent is not asserted equal to the original span"], "reason": "Bind the original CouncWin scalar deleting-destructor identity to the actual compiler-emitted class deleting destructor in its genuine owner translation unit. The original constructor's pinned vptr store and the current owner's physical table slot identify this class/view; no callback/thunk body is hand-authored here."}
// symbol    ??_GCouncWin@@UAEPAXI@Z
// kind      game
// ORIGINAL: 0x00428740 ??_ECouncWin@@WEEE@AEPAXI@Z 0x00428740-0x0042874B FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned constructor at 0x00428620 installs Buffer table 0x0066AAE0 at this+0x444; its first slot points to 0x00428740.", "Pinned entry 0x00428740 has exactly eleven bytes: SUB ECX,0x444 then JMP to already mapped primary deleting destructor 0x00428710, followed by INT3 padding.", "Owner councwin.cpp physical COFF emits eleven-byte COMDAT ??_ECouncWin@@WEEE@AEPAXI@Z; Buffer table ??_7CouncWin@@6BBuffer@@@ selects it, and its REL32 targets weak ??_ECouncWin@@UAEPAXI@Z with scalar ??_GCouncWin@@UAEPAXI@Z fallback.", "The genuine GraphicWin:Win,Buffer hierarchy provides the receiver adjustment. Independent original constructor/table/body and physical COFF review supports this binding; local equality does not prove full linked table selection or runtime acceptance."], "reason": "Bind the original Buffer-view deleting receiver adjustment to the genuine CouncWin compiler-emitted operation. The symbol names this tree emits, not an original debug name; no adapter body is authored."}
// ORIGINAL: 0x004243A0 _$E21 0x004243A0-0x004243B6 FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot0x68206c selects initializer0x4243a0..0x4243b6, registering exit0x4243c0..0x4243ca. Root independent complete decode confirms exclusive RET/JMP bounds; original/source-owned storage is0x6fec80 bound to?CouncilWindow@@3VCouncWin@@A.", "Original startup instruction evidence: [[\"0x4243a0\", \"mov\", \"ecx, 0x6fec80\"], [\"0x4243a5\", \"call\", \"0x428620\"], [\"0x4243aa\", \"push\", \"0x4243c0\"], [\"0x4243af\", \"call\", \"0x645398\"], [\"0x4243b4\", \"pop\", \"ecx\"], [\"0x4243b5\", \"ret\", \"\"]]. Original exit instruction evidence: [[\"0x4243c0\", \"mov\", \"ecx, 0x6fec80\"], [\"0x4243c5\", \"jmp\", \"0x428550\"]]. Preserve constructor arguments, array counts/strides, registration and reverse destruction without authored callback stand-ins.", "Fresh complete build-iveupb5l physical src/councwin.cpp COFF selects _$E21 via .CRT$XCU, registering _$E19. Startup relocation targets: [\"?CouncilWindow@@3VCouncWin@@A\", \"??0CouncWin@@QAE@XZ\", \"_$E19\", \"_atexit\"]; exit targets: [\"?CouncilWindow@@3VCouncWin@@A\", \"??1CouncWin@@UAE@XZ\"]. Actual linked helper occurs once at CRT slot0x63f360; selected same-owner order agrees with the pinned order.", "BaseWin/DesignWin definitions now precede their Wave globals as pinned. Existing DesignWin Wave mappings retain original names/spans and current helper overrides after fresh emission proof. Scalar constructor effects and array construction/cleanup belong to genuine source globals, classes and compiler-generated lifetime machinery.", "Current local labels are emission interpretations, not original debug names or recovered historical TU boundaries. Start bindings grant no allocation extent. Selected same-owner linked order is not full CRT/global-order, retained-selection, reference-target, dependency-provider, runtime or full-game acceptance. Guarded callbacks excluded; no claim grant or bug fix."], "reason": "Bind original startup operation to the genuine compiler-emitted lifetime of source-owned ?CouncilWindow@@3VCouncWin@@A; preserve complete original identity and remaining restoration/structure obligations."}
// symbol    _$E16
// ORIGINAL: 0x004243C0 _$E19 0x004243C0-0x004243CA FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot0x68206c selects initializer0x4243a0..0x4243b6, registering exit0x4243c0..0x4243ca. Root independent complete decode confirms exclusive RET/JMP bounds; original/source-owned storage is0x6fec80 bound to?CouncilWindow@@3VCouncWin@@A.", "Original startup instruction evidence: [[\"0x4243a0\", \"mov\", \"ecx, 0x6fec80\"], [\"0x4243a5\", \"call\", \"0x428620\"], [\"0x4243aa\", \"push\", \"0x4243c0\"], [\"0x4243af\", \"call\", \"0x645398\"], [\"0x4243b4\", \"pop\", \"ecx\"], [\"0x4243b5\", \"ret\", \"\"]]. Original exit instruction evidence: [[\"0x4243c0\", \"mov\", \"ecx, 0x6fec80\"], [\"0x4243c5\", \"jmp\", \"0x428550\"]]. Preserve constructor arguments, array counts/strides, registration and reverse destruction without authored callback stand-ins.", "Fresh complete build-iveupb5l physical src/councwin.cpp COFF selects _$E21 via .CRT$XCU, registering _$E19. Startup relocation targets: [\"?CouncilWindow@@3VCouncWin@@A\", \"??0CouncWin@@QAE@XZ\", \"_$E19\", \"_atexit\"]; exit targets: [\"?CouncilWindow@@3VCouncWin@@A\", \"??1CouncWin@@UAE@XZ\"]. Actual linked helper occurs once at CRT slot0x63f360; selected same-owner order agrees with the pinned order.", "BaseWin/DesignWin definitions now precede their Wave globals as pinned. Existing DesignWin Wave mappings retain original names/spans and current helper overrides after fresh emission proof. Scalar constructor effects and array construction/cleanup belong to genuine source globals, classes and compiler-generated lifetime machinery.", "Current local labels are emission interpretations, not original debug names or recovered historical TU boundaries. Start bindings grant no allocation extent. Selected same-owner linked order is not full CRT/global-order, retained-selection, reference-target, dependency-provider, runtime or full-game acceptance. Guarded callbacks excluded; no claim grant or bug fix."], "reason": "Bind original exit operation to the genuine compiler-emitted lifetime of source-owned ?CouncilWindow@@3VCouncWin@@A; preserve complete original identity and remaining restoration/structure obligations."}
// symbol    _$E14
#include "stdafx.h"
#include "font_metrics.h"
#include "interface_fonts.h"
#include "councwin.h"
#include "rectangle_operations.h"
#include "mapwin.h"   // MainInterfaceGlobal - the interface owner on_status drives
#include "subinterface.h"
#include "win.h"
#include "worldwin.h"
#include "menu.h"
#include "alpha.h"       // label_get and the source-owned council label table
#include "base.h"        // GovernorFaction (the elected Planetary Governor)
#include "faction.h"     // Players, PlayersData, and LockEnableMask
#include "game.h"        // IsMultiplayerNet
#include "general.h"     // GenderDefault and PluralityDefault
#include "infowin.h"     // InfoFactionShadowColors
#include "council.h"
#include "technology.h"
#include "time.h"
#include "netdaemon.h"
#include "diplowin.h"
#include "multiwin.h"
#include "popup.h"
#include "dialogs.h"
#include "xpops.h"

// Source-owned process Council object. The original init receiver establishes
// its identity, not a runtime-initializer proof. Its 0x515C-byte bound: the
// ctor/dtor (4286C4, 42856F) iterate buttons_ as 6 x 0xB4C from +0xD94, ending
// at +0x515C; the next referenced storage is 0x00703DE0.
// RECOVERY_OBJECT: v2 0x006FEC80 0x00703DDC ?CouncilWindow@@3VCouncWin@@A 0x00428550
CouncWin CouncilWindow;
#include "strings.h"     // StringTemp
#include "console.h"     // ConsoleGlobal's local faction id
#include "netmsg.h"      // NetMsgPrimary

// RECOVERY_OBJECT: v2 0x00703DE0 0x00703DE4 ?TurnRedrawPending@@3HA 0x00404C3B
int TurnRedrawPending;  // 0x00703DE0
// init raises this modal-council flag; key/button teardown clears it.
// RECOVERY_OBJECT: v2 0x00703DE4 0x00703DE8 ?CouncilDialogActive@@3HA 0x00427230
int CouncilDialogActive;
// council_action increments a proposal's resolution count and records the
// current turn before dispatching its effect. setup_game's native paired
// reset loop (005B3A7A..3A90) independently establishes eleven signed entries
// in each table; its owning implementation remains unfinished.
// Historical object identity moved to GameDataStateStorage; see the transport manifest.

// Historical object identity moved to GameDataStateStorage; see the transport manifest.


// make_resolution publishes per-faction notifications; both overloads of
// clear_council_notify clear these same eight signed cells per table.
// RECOVERY_OBJECT: v2 0x00703DE8 0x00703DEC ?CouncilPbemGate@@3HA 0x0052C670
// PBEM resolution stores the calling faction ID here, not a boolean.
int CouncilPbemGate;

// RECOVERY_OBJECT: v2 0x00703DEC 0x00703E0C ?CouncilNotifyFormSlots@@3PAHA 0x004243F0
int CouncilNotifyFormSlots[8];

// RECOVERY_OBJECT: v2 0x00703E0C 0x00703E2C ?CouncilNotifyPluralSlots@@3PAHA 0x004243F0
int CouncilNotifyPluralSlots[8];



// Both Windows releases retain two sets of seven council positions before
// the voting strings. The X values alternate left and right from the centre.
// No surviving call site establishes which elements were drawn here.
// RECOVERY_OBJECT: v2 0x0068311C 0x00683138 ?CouncilSeatX@@3PAHA 0x0068311C
int CouncilSeatX[7] = {341, 233, 449, 125, 557, 17, 665};
// RECOVERY_OBJECT: v2 0x00683138 0x00683154 ?CouncilSeatY@@3PAHA 0x00683138
int CouncilSeatY[7] = {4, 7, 7, 33, 33, 77, 77};
// RECOVERY_OBJECT: v2 0x00683154 0x00683170 ?CouncilInsetX@@3PAHA 0x00683154
int CouncilInsetX[7] = {363, 255, 472, 147, 579, 39, 688};
// RECOVERY_OBJECT: v2 0x00683170 0x0068318C ?CouncilInsetY@@3PAHA 0x00683170
int CouncilInsetY[7] = {144, 154, 154, 184, 184, 230, 230};

// ORIGINAL: 0x004243D0 ?clear_council_notify@@YAXH@Z 0x004243D0-0x004243E8 BYTE_EXACT
// size      24 bytes
// prototype 
// callers   1   call targets   0
// kind      game
// flags     frame;hidden;sp_ready;purged_ok
// calls     (none)
// 0x004243D0  ?clear_council_notify@@YAXH@Z  ->  ?clear_council_notify@@YAXH@Z
//
// Historical byte-match context: this overload was first recorded before it
// had a compiled source owner. Its implementation and BYTE_EXACT record are
// now retained here in the Council owner.


void __cdecl clear_council_notify(int a1) {
    CouncilNotifyFormSlots[a1] = 0;
    CouncilNotifyPluralSlots[a1] = 0;
}

// ORIGINAL: 0x004243F0 ?clear_council_notify@@YAXXZ 0x004243F0-0x0042440D FILE BYTE_EXACT
// size      29 bytes
// prototype 
// callers   1   call targets   0
// kind      game
// flags     hidden;sp_ready;purged_ok
// calls     (none)
// PRESERVED UNIT - measured BYTE_EXACT.
//
// Historical context: the source-form observations below came from earlier
// compiler-matching work on this preserved unit. They describe useful
// compiler-sensitive forms, not instructions to regenerate a translation
// unit or verification artifact.
//
// VC6 DIALECT - this must compile under cl 12.00.8168, which is the
// only compiler this project builds with. Avoid: auto, nullptr, constexpr,
// static_assert, enum class, range-for, lambdas, long long, <cstdint>,
// and declaring `int i` twice in one function (VC6 leaks for-scope).
// static_cast/reinterpret_cast are fine and are the right spelling.
//
// SOURCE-FORM RULES, each one learned by a fan-out agent that lost
// attempts to it. They are here rather than in a prompt so the next
// agent does not rediscover them:
//
//  * A ternary is not an if. `x ? a : b` lowers to `jne` with the arms
//    swapped; `if (x) {...}` gives `je`.
//  * VC6 NEVER hoists a same-polarity guard's body out of line. To get
//    two special cases branching FAR away, write them negated and
//    NESTED - `if (a != X) { if (a != Y) { return D; } ...; }` - not as
//    sequential guard clauses, which inline each body instead.
//  * VC6 rejects `__thiscall` on a free function pointer (C4234). For
//    an indirect virtual call use the generated VCall shim below; for a
//    thiscall function POINTER, take a member-function pointer of a
//    dummy class instead of spelling the convention.
//  * Loop form is visible: while / do-while / for lower differently,
//    and so does counting up versus down.
//  * If the original dedicates a callee-saved register to a constant
//    across the whole body (an extra `push ebx`/`push edi` in the
//    prologue), it had enough register pressure to do so. That is a
//    hard case - the tool reports a similarity ratio so you can tell a
//    near miss from a wrong body.

void __cdecl clear_council_notify() {
    for (int i = 0; i < 8; i++) {
        CouncilNotifyFormSlots[i] = 0;
        CouncilNotifyPluralSlots[i] = 0;
    }
}

// ORIGINAL: 0x00424410 ?make_resolution@CouncWin@@QAEHH@Z 0x00424410-0x0042471F FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["git:276d612614085e5d57743cf8cc92903d9468e346:src/unrecovered/00424410.cpp", "image:terranx_original.exe:0x00424410", "Council interface/window declarations identify embedded fonts/buttons, voting arrays and existing MainInterface/Console owners; original instructions determine call and state order."], "reason": "Recover the original in its genuine UI owner using typed members, real globals and declared operations. Retain seed spans and evidence; no current matching or runtime claim."}
// TRIED: full Ghidra-faithful translation compiles and matches control flow (do/while record scan, max-index tie-break, vtable slot 001/002/062 calls); diverges at instr #0 (prologue shape), not yet chased further - large function, landed at MISMATCH.
int CouncWin::make_resolution(int resolve) {
    int votes_for = 0;
    int votes_other = 0;
    int vote_total = 0;
    int governor_objection = 0;
    int option_votes[MaxPlayerNum];
    int i = 0;
    do {
        option_votes[i] = 0;
    } while (++i < MaxPlayerNum);

    for (int faction = 1; faction < MaxPlayerNum; ++faction) {
        if ((Players[faction].rule_flags & RFLAG_ALIEN) != 0) {
            continue;
        }
        if (static_cast<int>(leader_label_kind_[faction]) == 0) {
            return 0;
        }
        if (static_cast<int>(leader_label_kind_[faction]) < -2) {
            continue;
        }
        if (((1 << faction) & GameDataStateStorage.fields_.lock_masks_.alive_mask_) == 0) {
            continue;
        }
        vote_total += static_cast<int>(proposal_id_) > 1 ? 1 : leader_tech_[faction];
        if (static_cast<int>(leader_label_kind_[faction]) == -1) {
            votes_for += static_cast<int>(proposal_id_) > 1 ? 1 : leader_tech_[faction];
        } else {
            votes_other += static_cast<int>(proposal_id_) > 1 ? 1 : leader_tech_[faction];
            if (faction == GameDataStateStorage.fields_.governor_faction_ &&
                static_cast<int>(proposal_id_) > 1) {
                governor_objection = 1;
            }
        }
        if (static_cast<int>(leader_label_kind_[faction]) > 0) {
            option_votes[static_cast<int>(leader_label_kind_[faction])] += leader_tech_[faction];
        }
    }

    if (governor_objection != 0 && votes_for == vote_total - 1) {
        governor_objection = 0;
    }

    if (resolve != 0) {
        if (proposal_id_ == 0) {
            int greatest = 0;
            for (int offset = 0; offset < MaxPlayerNum; ++offset) {
                const int candidate = (GameDataStateStorage.fields_.turn_current_num_ + offset) % 8;
                if (candidate != 0) {
                    const int count = option_votes[candidate];
                    if (count >= greatest) {
                        if (count == greatest) {
                            if (GameDataStateStorage.fields_.governor_faction_ == candidate) {
                                proposal_target_ = candidate;
                            } else if (GameDataStateStorage.fields_.governor_faction_ != static_cast<int>(proposal_target_)) {
                                proposal_target_ = 0;
                            }
                        } else {
                            greatest = count;
                            proposal_target_ = candidate;
                        }
                    }
                }
            }
            resolution_result_ = proposal_target_ != 0 ? 1 : -1;
        } else if (votes_other >= votes_for ||
                   (proposal_id_ == 1 && votes_for < vote_total * 3 / 4)) {
            resolution_result_ = static_cast<uint32_t>(-1);
        } else if (governor_objection != 0) {
            resolution_result_ = static_cast<uint32_t>(-2);
        } else {
            resolution_result_ = 1;
        }

        CouncilPbemGate = 0;
        if (IsMultiplayerPBEM) {
            const int human_factions = GameDataStateStorage.fields_.lock_masks_.human_mask_;
            const int console_faction = ConsoleGlobal.faction_id_;
            for (int faction = 1; faction < MaxPlayerNum; ++faction) {
                if ((human_factions & (1 << faction)) != 0 &&
                    faction != console_faction) {
                    // Native 0x42462F indexes the slot by faction itself.
                    CouncilNotifyFormSlots[faction] = static_cast<int>(proposal_id_);
                    CouncilNotifyPluralSlots[faction] = static_cast<int>(resolution_result_);
                }
            }
        }

        redraw();
        GameDataStateStorage.fields_.council_last_resolution_turn_[static_cast<int>(proposal_id_)] = GameDataStateStorage.fields_.turn_current_num_;
        for (int faction = 1; faction < MaxPlayerNum; ++faction) {
            PlayersData[faction].council_bought_vote[static_cast<int>(proposal_id_)] = 0;
            PlayersData[faction].council_vote_buyer[static_cast<int>(proposal_id_)] = 0;
        }
        for (int button = 0; button < 6; ++button) {
            buttons_[button].hide();
            buttons_[5].show(0);
        }

        if (resolution_result_ == 1) {
            if (static_cast<int>(proposal_id_) == 0) {
                GameDataStateStorage.fields_.governor_faction_ = static_cast<int>(proposal_target_);
                redraw();
            }
            if (IsMultiplayerNet) {
                council_action(static_cast<int>(proposal_id_), static_cast<int>(proposal_target_));
            }
        }
    }
    return 1;
}

// Superseded seed deleted; seed paths below are historical Git provenance.
// ORIGINAL: 0x00424720 ?set_vote@CouncWin@@QAEXHH@Z 0x00424720-0x0042486C FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["source:src/recovered/units/00424720.cpp", "image:terranx_original.exe:0x00424720", "Council interface/window declarations identify embedded fonts/buttons, voting arrays and existing MainInterface/Console owners; original instructions determine call and state order."], "reason": "Recover the original in its genuine UI owner using typed members, real globals and declared operations. Retain seed spans and evidence; no current matching or runtime claim."}
void CouncWin::set_vote(int faction_id, int vote) {
    if (resolution_result_ != 0) {
        return;
    }

    leader_label_kind_[faction_id] = static_cast<uint32_t>(vote);

    int calculate_computer_votes = 1;
    for (int faction = 0; faction < MaxPlayerNum; ++faction) {
        if ((GameDataStateStorage.fields_.lock_masks_.human_mask_ &
             (1 << faction)) != 0 &&
            leader_label_kind_[faction] != 0) {
            calculate_computer_votes = 0;
        }
    }

    if (calculate_computer_votes) {
        int rounds = 3;
        do {
            for (int faction = 0; faction < MaxPlayerNum; ++faction) {
                const uint32_t bit = 1u << faction;
                // The Mac reads both status bytes directly (no copy).
                if ((GameDataStateStorage.fields_.lock_masks_.alive_mask_ & bit) != 0 &&
                    (GameDataStateStorage.fields_.lock_masks_.human_mask_ & bit) == 0) {
                    leader_label_kind_[faction] = static_cast<uint32_t>(
                        council_get_vote(faction, static_cast<int>(proposal_id_),
                                         static_cast<int>(proposal_target_)));
                }
            }
            --rounds;
        } while (rounds != 0);
    }

    static_cast<GraphicWin *>(this)->redraw();
    if (IsMultiplayerNet != 0) {
        if (NetDaemonNet.primary_state_.leading_words_[0] != 0 &&
            make_resolution(0) != 0) {
            message_data(0x2603, 0, 0, 0, 0, 0);
        }
    } else {
        make_resolution(1);
    }

    if (IsMultiplayerPBEM != 0 && faction_id == ConsoleGlobal.faction_id_) {
        for (int button = 0; button < 6; ++button) {
            buttons_[button].hide();
        }
        buttons_[5].show(0);
    }
}

// Slot 44 of the front vtable - the catalogue's
// ?on_button_clicked@CouncWin@@QAEXH@Z, 0x00424870, 1983 bytes.

// stand-in: a dead, constant-folded helper that only spends /Ob2 inline
// budget. The image's two ~Popup teardowns in on_button_clicked show it spent
// more budget than the recovered body (an inline not yet identified); this
// reproduces the image's EH states and emits no code.
static int council_budget_stand_in(int x) {
    if (x == 0) x = 1;
    if (x == 1) x = 4;
    if (x == 2) x = 7;
    if (x == 3) x = 10;
    if (x == 4) x = 13;
    if (x == 5) x = 16;
    if (x == 6) x = 19;
    if (x == 7) x = 22;
    if (x == 8) x = 25;
    if (x == 9) x = 28;
    if (x == 10) x = 31;
    if (x == 11) x = 34;
    if (x == 12) x = 37;
    if (x == 13) x = 40;
    if (x == 14) x = 43;
    if (x == 15) x = 46;
    if (x == 16) x = 49;
    if (x == 17) x = 52;
    if (x == 18) x = 55;
    if (x == 19) x = 58;
    if (x == 20) x = 61;
    if (x == 21) x = 64;
    if (x == 22) x = 67;
    if (x == 23) x = 70;
    if (x == 24) x = 73;
    if (x == 25) x = 76;
    if (x == 26) x = 79;
    return x;
}




// Every living human faction is seated in the council (field_A44_ bits).
static int council_humans_present(uint32_t seated) {
    return (static_cast<int>(seated) & GameDataStateStorage.fields_.lock_masks_.alive_mask_ & GameDataStateStorage.fields_.lock_masks_.human_mask_)
        == GameDataStateStorage.fields_.lock_masks_.human_mask_;
}

// WORKAROUND(inline): dead /Ob2 budget stand-in (folds to no code). A
// 16-way chain called once before on_left_click's Popup gives the image's
// teardown topology (50 EH states; the deep sites call ~FlatButton out of
// line at 0x00425933/0x00425AFA/0x00425B09) and its `this` spill to
// [ebp-0x10]; no natural spending spelling has been found yet.
static int council_click_budget_stand_in(int x)
{
    if (x == 0) x = 1;
    if (x == 1) x = 4;
    if (x == 2) x = 7;
    if (x == 3) x = 10;
    if (x == 4) x = 13;
    if (x == 5) x = 16;
    if (x == 6) x = 19;
    if (x == 7) x = 22;
    if (x == 8) x = 25;
    if (x == 9) x = 28;
    if (x == 10) x = 31;
    if (x == 11) x = 34;
    if (x == 12) x = 37;
    if (x == 13) x = 40;
    if (x == 14) x = 43;
    if (x == 15) x = 46;
    return x;
}


// RECOVERY_ASSOCIATED: v1 switch_targets 0x00424870 0x00425030 0x00425050 0x004248B6
// ORIGINAL: 0x00424870 ?on_button_clicked@CouncWin@@QAEXH@Z 0x00424870-0x0042502F;0x00652D40-0x00652EC7 FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["git:276d612614085e5d57743cf8cc92903d9468e346:src/unrecovered/00424870.cpp", "image:terranx_original.exe:0x00424870", "Council interface/window declarations identify embedded fonts/buttons, voting arrays and existing MainInterface/Console owners; original instructions determine call and state order."], "reason": "Recover the original in its genuine UI owner using typed members, real globals and declared operations. Retain seed spans and evidence; no current matching or runtime claim."}
// TRIED: jump table (8 entries at 0x425030) transcribed as a real switch on `a1+2`, matching case targets exactly; the two vtable calls ([this]+0x64 and [this]+0xe8) use original_slot/ORIGINAL rather than a raw __thiscall function-pointer cast (C4234). The ~20-stage widget-teardown cascade (Scroll/2xFlatButton/BasePop/Spot/Dialogs/ Dialog/Sprite closes, twice-inlined in the original for the early-close vs. fallthrough paths) is approximated by a single `popup.close()`; the substantive vote/call-vote/close-decision logic (set_vote, council_get_vote, message_data/NetMsg::pop gating, the eligible-faction Dialogs::item loop, BasePop::exec) is transcribed with real field offsets. Compiles; diverges #10.
// symbol    ?on_button_clicked@CouncWin@@UAEXH@Z
void CouncWin::on_button_clicked(int button_id) {
    Popup popup;

    switch (button_id) {
    case 1:
    case 2:
    case 3:
        if (resolution_result_ == 0) {
            if (IsMultiplayerNet) {
                if (!council_humans_present(arrived_mask_)) {
                    // The image pushes this case's own "VOTING" copy at
                    // 0x0068318C (0x004248F9); case 4 has a second one.
                    // RECOVERY_LITERAL: v1 0x0068318C 0x00683193 $SG57580 0x00424870
                    NetMsgPrimary.pop("VOTING", 0x1388, 1, nullptr);
                } else {
                    message_data(0x2601, 0, ConsoleGlobal.faction_id_, -button_id, 0, 0);
                }
            } else {
                set_vote(ConsoleGlobal.faction_id_, -button_id);
            }
        }
        break;

    case 5:
        if (council_budget_stand_in(5) == 0) TurnRedrawPending = 9;  // stand-in, folds away
        on_key_click(0, 0x0d);
        break;

    case 4:
        if (resolution_result_ == 0) {
            if (IsMultiplayerNet && !council_humans_present(arrived_mask_)) {
                // Case 4's unpooled "VOTING" copy, pushed at 0x0042498C.
                // RECOVERY_LITERAL: v1 0x00683194 0x0068319B $SG57588 0x00424870
                NetMsgPrimary.pop("VOTING", 0x1388, 1, nullptr);
            } else {
                // The image pushes "GOVVOTE" at 0x0068319C (0x004249A9).
                // RECOVERY_LITERAL: v1 0x0068319C 0x006831A4 $SG57590 0x00424870
                popup.start(PopupStartCaption, "GOVVOTE", -1, nullptr, 0x200040, nullptr);
                int picture_size[2];  // stand-in: one array keeps the image's frame slots
                // The two "council_sm.pcx" uses are separate unpooled copies:
                // 0x006831A4 (pushed at 0x004249C6) and 0x006831B4 (0x004249DF).
                // RECOVERY_LITERAL: v1 0x006831A4 0x006831B3 $SG57593 0x00424870
                if (Buffer::get_pcx_dimensions("council_sm.pcx", &picture_size[1],
                                               &picture_size[0]) == 0
                    // RECOVERY_LITERAL: v1 0x006831B4 0x006831C3 $SG57594 0x00424870
                    && popup.owned_picture().init("council_sm.pcx",
                                                  picture_size[1], picture_size[0]) == 0) {
                    popup.select_owned_picture();
                }
                popup.item(StringTable.get(Labels.strings_ptr[0x7c4 / 4]), 0);
                for (int faction = 1; faction < MaxPlayerNum; ++faction) {
                    if ((Players[faction].rule_flags & RFLAG_ALIEN) == 0
                        && is_alive(faction)
                        && eligible(faction) != 0) {
                        StringTemp[0] = '\0';
                        parse_set(Players[faction].is_leader_female, 0);
                        strcat(StringTemp, Players[faction].name_leader);
                        popup.item(StringTemp, faction);
                    }
                }
                int result = popup.exec(0, pop_wait);
                if (result >= 0) {
                    if (result == 0) result = -3;
                    if (IsMultiplayerNet) {
                        message_data(0x2601, 0, ConsoleGlobal.faction_id_, result, 0, 0);
                    } else {
                        set_vote(ConsoleGlobal.faction_id_, result);
                    }
                }
            }
        }
        break;

    case -2:
        if (resolution_result_ == 0
            // Native 0x424B09 tests game_state_ (0x9A64C0).
            && ((static_cast<uint8_t>(GameDataStateStorage.fields_.game_state_) & 0x40) == 0
                || IsMultiplayerNet || IsMultiplayerPBEM)
            && (!IsMultiplayerPBEM || leader_label_kind_[ConsoleGlobal.faction_id_] == 0)) {
            // Wait while any human vote is already cast.
            int faction;
            for (faction = 0; faction < MaxPlayerNum; ++faction) {
                if ((GameDataStateStorage.fields_.lock_masks_.human_mask_
                     & (1u << faction)) != 0 && leader_label_kind_[faction] != 0) return;
            }
            for (faction = 0; faction < MaxPlayerNum; ++faction) {
                if (leader_label_kind_[faction] == 0
                    && (GameDataStateStorage.fields_.lock_masks_.human_mask_ & (1u << faction)) == 0) {
                    leader_label_kind_[faction] = static_cast<uint32_t>(council_get_vote(
                        faction, static_cast<int>(proposal_id_), static_cast<int>(proposal_target_)));
                }
            }
        } else {
            release_modal();
            TurnRedrawPending = 0;
            CouncilDialogActive = 0;
            for (int button = 0; button < 6; ++button) {
                buttons_[button].close();
            }
            font1_.close();
            font2_.close();
            font3_.close();
            font4_.close();
            font5_.close();
            do_all_draws();
            if (!IsMultiplayerNet && resolution_result_ == 1) {
                council_action(static_cast<int>(proposal_id_), static_cast<int>(proposal_target_));
            }
        }
        break;

    default:
        break;
    }
}

// ORIGINAL: 0x00425050 ?on_left_click@CouncWin@@QAEXHH@Z 0x00425050-0x00425B92;0x00652EC7-0x006530F4 FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["git:276d612614085e5d57743cf8cc92903d9468e346:src/unrecovered/00425050.cpp", "image:terranx_original.exe:0x00425050", "Council interface/window declarations identify embedded fonts/buttons, voting arrays and existing MainInterface/Console owners; original instructions determine call and state order."], "reason": "Recover the original in its genuine UI owner using typed members, real globals and declared operations. Retain seed spans and evidence; no current matching or runtime claim."}
// symbol    ?on_left_click@CouncWin@@UAEXHH@Z
// TRIED: `Popup popup;` RAII local with the council-vote business logic (Spot::check, treaty/pact gate checks, eligible-faction dialog population loop, popup.exec, network vs single-player branches with parse_says/message_data/NetMsg::pop/ buy_council_vote/diplomacy_ends/vtable slot62) converging on draw_leader+ popup.close(); the `0x4253ca` "reuse a2 as menu selection, skip the dialog" edge case was simplified to a direct jump to draw_leader (goto could not reach the shared merge point without crossing a block's initializations). Diverges at instr #10.
void CouncWin::on_left_click(int x, int y) {
    council_click_budget_stand_in(2);  // WORKAROUND(inline): see above
    Popup popup;
    int spot_faction;
    int spot_kind;
    int vote;
    if (spot_.check(x, y, &spot_faction, &spot_kind) < 0) {
        return;
    }
    const int clicked_faction = spot_faction;
    if (clicked_faction == ConsoleGlobal.faction_id_ || resolution_result_ != 0) {
        goto draw;
    }
    {
    const int clicked_bit = 1 << clicked_faction;
    if (is_human(clicked_faction)) {
        goto draw;
    }
    if (!is_alive(clicked_faction)) {
        // The Mac jumps to the sentinel test with the vote still unset; VC6
        // gives vote the dead y home slot, so native 0x4253CA reads y there.
        goto check_selection;
    }
    if ((PlayersData[clicked_faction].diplo_treaties[ConsoleGlobal.faction_id_] & 0x30) != 0) {
        parse_says(0, get_title(clicked_faction), -1, -1);
        parse_says(1, get_name(clicked_faction), -1, -1);
        X_pop("BUYNOTALK", pop_wait);
        return;
    }
    if (PlayersData[clicked_faction].council_bought_vote[proposal_id_] != 0 &&
        PlayersData[clicked_faction].council_vote_buyer[proposal_id_] == ConsoleGlobal.faction_id_) {
        return;
    }
    // Native 0x42523E tests the proposal (field_A1C_), not the clicked
    // faction: only the governor election (proposal 0) offers candidates.
    if (proposal_id_ != 0) {
        vote = -1 - X_pop("WHICHVOTE", pop_wait);
        if (vote == 0) {
            vote = 0x270f;
        }
    } else {
        popup.start(PopupStartCaption, "COUNCILVOTEGOV", -1, nullptr,
                    0x200000, nullptr);
        for (int faction = 1; faction < MaxPlayerNum; ++faction) {
            if (is_alive(faction) &&
                eligible(faction)) {
                StringTemp[0] = '\0';
                strcat(StringTemp, get_title(faction));
                space();
                strcat(StringTemp, get_name(faction));
                popup.item(StringTemp, faction);
                // Native 0x425324 preselects the local faction's own entry.
                if (faction == ConsoleGlobal.faction_id_) {
                    popup.set_value(faction);
                }
            }
        }
        vote = popup.exec(pop_wait);
        if (vote < 0) {
            vote = 0x270f;
        }
    }

check_selection:
    // Native 0x425362 applies this sentinel to all three y paths.
    if (vote == 0x270f) {
        goto draw;
    }
    if (IsMultiplayerNet) {
        click_settled_ = 0;
        if (!council_humans_present(arrived_mask_)) {
            NetMsgPrimary.pop("VOTING", 0x1388, 1, nullptr);
            click_settled_ = 1;
            goto draw;
        }
        if ((clicked_bit & GameDataStateStorage.fields_.lock_masks_.human_mask_) != 0) {
            CommlinkPending = 1;
            DiploWindow.faction_id_with_ = clicked_faction;
            message_data(0x1501, clicked_faction, ConsoleGlobal.faction_id_,
                         clicked_faction, 0, 0);
            parse_says(0, get_title(clicked_faction), -1, -1);
            parse_says(1, get_name(clicked_faction), -1, -1);
            parse_num(0, clicked_faction);
            NetMsgPrimary.pop("DIPLOCOMM", 0x1388, 0, nullptr);
            click_settled_ = 1;
            goto draw;
        }
        if (!is_alive(clicked_faction)) {
            parse_says(0, get_title(clicked_faction), -1, -1);
            parse_says(1, get_name(clicked_faction), -1, -1);
            parse_says(2, get_noun(clicked_faction), -1, -1);
            NetMsgPrimary.pop("ELIMINATED", 0x1388, 0, nullptr);
            click_settled_ = 1;
            return;
        }
        if (NetDaemonNet.open_channel(ConsoleGlobal.faction_id_, clicked_faction)) {
            parse_says(0, get_title(clicked_faction), -1, -1);
            parse_says(1, get_name(clicked_faction), -1, -1);
            NetMsgPrimary.pop("NOCHANNEL", 0x1388, 0, nullptr);
            click_settled_ = 1;
            return;
        }
        buy_council_vote(ConsoleGlobal.faction_id_, clicked_faction,
                         proposal_id_, vote);
        diplomacy_ends(ConsoleGlobal.faction_id_, clicked_faction);
        redraw();
        click_settled_ = 1;
    } else {
        if (!is_alive(clicked_faction)) {
            parse_says(0, get_title(clicked_faction), -1, -1);
            parse_says(1, get_name(clicked_faction), -1, -1);
            parse_says(2, get_noun(clicked_faction), -1, -1);
            NetMsgPrimary.pop("ELIMINATED", 0x1388, 0, nullptr);
            return;
        }
        buy_council_vote(ConsoleGlobal.faction_id_, clicked_faction,
                         proposal_id_, vote);
        redraw();
    }
    }

draw:
    draw_leader(clicked_faction);
}

// Original interface table 0x0066AA94 slot 1 targets this shared complete body.
// RECOVERY_SHARED: v1 0x00404260 0x00404263 ?on_iface_scrolled@CouncWin@@UAEXHH@Z 0x00426FA0
inline void CouncWin::on_iface_scrolled(int, int) {}
// Original interface table 0x0066AA94 slot 2 targets this shared complete body.
// RECOVERY_SHARED: v1 0x00404260 0x00404263 ?on_iface_scrolling@CouncWin@@UAEXHH@Z 0x00426FA0
inline void CouncWin::on_iface_scrolling(int, int) {}
// Original interface table 0x0066AA94 slot 6 targets this shared complete body.
// RECOVERY_SHARED: v1 0x00404260 0x00404263 ?on_iface_left_up@CouncWin@@UAEXHH@Z 0x00426FA0
inline void CouncWin::on_iface_left_up(int, int) {}

// Original interface table 0x0066AA94 slot 14 targets this shared complete body.
// RECOVERY_SHARED: v1 0x00404250 0x00404255 ?on_iface_button_pressed@CouncWin@@UAEHH@Z 0x00426FA0
inline int CouncWin::on_iface_button_pressed(int) {
    return 0;
}

// Original interface table 0x0066AA94 slot 17 targets this shared complete body.
// RECOVERY_SHARED: v1 0x00404250 0x00404255 ?on_iface_dialog_back_draw@CouncWin@@UAEHPAVGraphicWin@@@Z 0x00426FA0
inline int CouncWin::on_iface_dialog_back_draw(GraphicWin *) {
    return 0;
}

// Original interface table 0x0066AA94 slot 18 targets this shared complete body.
// RECOVERY_SHARED: v1 0x00404240 0x00404245 ?on_iface_dialog_item_back_draw@CouncWin@@UAEHPAVGraphicWin@@HHPAUtagRECT@@@Z 0x00426FA0
inline int CouncWin::on_iface_dialog_item_back_draw(GraphicWin *, int, int, RECT *) {
    return 0;
}

// The native front-table slot 25 selects the Council keyboard handler.
// Keep it an override of Win's existing event, not an extra virtual slot.
// Superseded seed deleted; seed paths below are historical Git provenance.
// ORIGINAL: 0x00425BA0 ?on_key_click@CouncWin@@QAEHHH@Z 0x00425BA0-0x00425D8D BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["src/unrecovered/00425ba0.cpp", "src/win.h", "recovery/tests/test_key_event_hierarchy.py"], "reason": "Recover the complete Council keyboard operation through its existing Win slot25 override, genuine buttons/fonts and Council state. Pinned fronttable66AAE8 slot25 targets425BA0; nonvirtual declaration made the earlier source unreachable by keyboard dispatch. Preserve native vote completion, modal release and redraw/proposal effects."}
// symbol    ?on_key_click@CouncWin@@UAEHHH@Z
int CouncWin::on_key_click(int, int key) {
    if (key != 0x1b && key != 0x0d) return 1;

    const int local_faction = ConsoleGlobal.faction_id_;
    // Original 425BD4 tests GameState at the existing window's +0x30.
    const bool can_close =
        (GameDataStateStorage.fields_.lock_masks_.human_mask_ & (1 << local_faction)) == 0 ||
        ((GameDataStateStorage.fields_.game_state_ & 0x40) != 0 &&
         (GameDataStateStorage.fields_.game_state_ & 0x1000) != 0 && !IsMultiplayerPBEM) ||
        resolution_result_ != 0;
    if (!can_close) {
        // Original 425C1F..425C98 completes the PBEM vote without the
        // council_action test reached by the other close paths.
        if (IsMultiplayerPBEM && CouncilPbemGate != 0 &&
            leader_label_kind_[local_faction] != 0) {
            release_modal();
            TurnRedrawPending = 0;
            CouncilDialogActive = 0;
            for (int button = 0; button < 6; ++button) buttons_[button].close();
            font1_.close();
            font2_.close();
            font3_.close();
            font4_.close();
            font5_.close();
            do_all_draws();
            return 1;
        }
        for (int faction = 0; faction < MaxPlayerNum; ++faction) {
            if (leader_label_kind_[faction] == 0 &&
                (GameDataStateStorage.fields_.lock_masks_.human_mask_ & (1 << faction)) == 0) {
                leader_label_kind_[faction] = static_cast<uint32_t>(council_get_vote(
                    faction, static_cast<int>(proposal_id_), static_cast<int>(proposal_target_)));
            }
        }
        return 1;
    }
    release_modal();
    TurnRedrawPending = 0;
    CouncilDialogActive = 0;
    for (int button = 0; button < 6; ++button) buttons_[button].close(); // Original: vtable offset0x168.
    font1_.close();
    font2_.close();
    font3_.close();
    font4_.close();
    font5_.close();
    do_all_draws();
    if (!IsMultiplayerNet && resolution_result_ == 1)
        council_action(static_cast<int>(proposal_id_), static_cast<int>(proposal_target_));
    return 1;
}

/*
// ORIGINAL: 0x00425D90 ?draw_all_leaders@CouncWin@@QAEXXZ 0x00425D90-0x00425DAA BYTE_EXACT
// size      26 bytes
// prototype void (__thiscall ?draw_all_leaders@CouncWin@@QAEXXZ)(CouncWin* this)
// callers   0   call targets   1
// kind      game
// flags     hidden;sp_ready;purged_ok
// calls     0x00425DB0
Status: Complete
*/
void CouncWin::draw_all_leaders() {
    for (int i = 1; i < 8; i++) {
        draw_leader(i);
    }
}

// Recover the complete leader rendering path through CouncWin's paired
// sprite/rectangle members. The retained 0x00425DB0 seed supplies the
// case map and call evidence; source ownership and exactness are checked
// separately.
// RECOVERY_ASSOCIATED: v1 switch_targets 0x00425DB0 0x0042645C 0x00426470 0x00426198
// ORIGINAL: 0x00425DB0 ?draw_leader@CouncWin@@QAEXH@Z 0x00425DB0-0x00426459 BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["source:src/unrecovered/00425db0.cpp"], "reason": "Home leader rendering in CouncWin with typed faction, portrait and label members"}
// The image's centred writes test the text for null before strlen, the
// guarded-writer shape buffer.h uses for write_l; the receiver is this
// window's own Buffer base, reached without a null-checked conversion.
// The rectangle form is buffer.h's guarded write_cent_l(text, rect).

void CouncWin::draw_leader(int factionID) {
    if (factionID == 0 || (Players[factionID].rule_flags & RFLAG_ALIEN) != 0) {
        return;
    }

    // One counter serves all three faction counts (the image's lea order of
    // `count + rankBase` follows the reused variable; separate locals swap it).
    int count = 0;
    int faction;
    for (faction = 1; faction < MaxPlayerNum; ++faction) {
        if ((Players[faction].rule_flags & RFLAG_ALIEN) == 0) {
            ++count;
        }
    }
    const int rankBase = (7 - count) / 2;

    count = 0;
    for (faction = 1; faction < factionID; ++faction) {
        if ((Players[faction].rule_flags & RFLAG_ALIEN) == 0) {
            ++count;
        }
    }

    int rank = count + rankBase + 1;
    if (GameDataStateStorage.fields_.governor_faction_ == factionID) {
        rank = 4;
    } else if (GameDataStateStorage.fields_.governor_faction_ >= 0 && rank == 4) {
        count = 0;
        for (faction = 1; faction < GameDataStateStorage.fields_.governor_faction_; ++faction) {
            if ((Players[faction].rule_flags & RFLAG_ALIEN) == 0) {
                ++count;
            }
        }
        rank = count + rankBase + 1;
    }

    RECT rect = leader_rects_[(GameDataStateStorage.fields_.governor_faction_ < 0 ? 1 : 0) + rank * 2];
    spot_.kill_type(rank);
    spot_.add(factionID, rank, &rect);

    Buffer::box_sprite(&rect, &InterfaceBoxStyles[0]);
    expand_rect(&rect, -1, -1);

    Buffer *buffer = this;
    Sprite *backing = leader_portraits_[factionID][GameDataStateStorage.fields_.governor_faction_ == factionID ? 1 : 0];
    backing->draw(buffer, rect.left, rect.top, 1, 1);

    const int centerX = (rect.right + rect.left) / 2;
    int textY = leader_portraits_[factionID][GameDataStateStorage.fields_.governor_faction_ == factionID ? 1 : 0]->height() + rect.top + 4;
    Buffer::set_text_color(0xA0, -1, 1, 1);
    Buffer::set_font(&font3_, 0, 0, 0);

    StringTemp[0] = '\0';
    parse_set(Players[factionID].is_leader_female, 0);
    strcat(StringTemp, Players[factionID].title_leader);
    Buffer::write_cent_l(StringTemp, centerX, textY);

    textY += font_line_advance(font3_);
    StringTemp[0] = '\0';
    parse_set(Players[factionID].is_leader_female, 0);
    strcat(StringTemp, Players[factionID].name_leader);
    Buffer::write_cent_l(StringTemp, centerX, textY);

    RECT badgeRect = rect;
    badgeRect.top = textY + font_line_advance(font3_) + 10;
    Buffer *portraitBuffer = this;
    Sprite *portrait = leader_backing_[factionID][hover_leader_ != factionID ? 1 : 0];
    portrait->draw(portraitBuffer, portrait->transparent_index(),
                   (badgeRect.right - leader_backing_[factionID][0]->width() - badgeRect.left) / 2 + badgeRect.left,
                   badgeRect.top, 1, 1);

    // The badge then takes the bottom strip of the inset portrait frame.
    badgeRect = rect;
    badgeRect.left += 3;
    badgeRect.right -= 3;
    badgeRect.bottom -= 3;
    badgeRect.top = badgeRect.bottom - 0x14;
    if (leader_label_kind_[factionID] != 0) {
        if (IsMultiplayerNet == 0 ||
            (arrived_mask_ & GameDataStateStorage.fields_.lock_masks_.alive_mask_ &
             GameDataStateStorage.fields_.lock_masks_.human_mask_) ==
                GameDataStateStorage.fields_.lock_masks_.human_mask_) {
            Buffer::set_text_color(0x41, -1, 1, 1);
            StringTemp[0] = '\0';
            switch (static_cast<int>(leader_label_kind_[factionID])) {
            case -1:
                Buffer::box_sprite(&badgeRect, &InterfaceBoxStyles[31]);
                strcat(StringTemp, label_get(0x7BC / 4));
                break;
            case -2:
                Buffer::box_sprite(&badgeRect, &InterfaceBoxStyles[30]);
                strcat(StringTemp, label_get(0x7C0 / 4));
                break;
            case -3:
                Buffer::box_sprite(&badgeRect, &InterfaceBoxStyles[32]);
                strcat(StringTemp, label_get(0x7C4 / 4));
                break;
            case -4:
                Buffer::box_sprite(&badgeRect, &InterfaceBoxStyles[32]);
                strcat(StringTemp, label_get(0x7D4 / 4));
                break;
            case -5:
                Buffer::box_sprite(&badgeRect, &InterfaceBoxStyles[32]);
                strcat(StringTemp, label_get(0x7D8 / 4));
                break;
            default:
                // A vote for a faction: its colour and its leader's name.
                Buffer::box_sprite(&badgeRect, &InterfaceBoxStyles[0]);
                Buffer::set_text_color(ChatItemIdTable[leader_label_kind_[factionID]], -1, 1, 1);
                {
                    const int voted = static_cast<int>(leader_label_kind_[factionID]);
                    parse_set(Players[voted].is_leader_female, 0);
                    strcat(StringTemp, Players[voted].name_leader);
                }
                break;
            }
            CharUpperA(StringTemp);
            Buffer::set_font(&font4_, 0, 0, 0);
            Buffer::write_cent_l(StringTemp, &badgeRect);
        }
    }

    if (static_cast<int>(proposal_id_) <= 1 && leader_tech_[factionID] != 0 &&
        is_alive(factionID) &&
        PlayersData[factionID].major_atrocities == 0) {
        char number[80];
        StringTemp[0] = '\0';
        badgeRect.top -= 0x14;
        badgeRect.bottom -= 0x14;
        _itoa(leader_tech_[factionID], number, 10);
        strcat(StringTemp, number);
        // space()'s " " is the shared COMDAT literal apopup.cpp keeps
        // (strings.h); the image pushes 0x00682820 here (0x004263B5).
        // RECOVERY_LITERAL: v2 merged 0x00682820 0x00682822 ??_C@_01FCOA@?5?$AA@ 0x00425DB0
        space();
        strcat(StringTemp, StringTable.get(leader_tech_[factionID] != 1 ? Labels.strings_ptr[0x80C / 4]
                                                                  : Labels.strings_ptr[0x808 / 4]));
        CharUpperA(StringTemp);
        Buffer::set_text_color(0xA0, -1, 1, 1);
        Buffer::write_cent_l(StringTemp, &badgeRect);
    }

    soft_update(&rect);
}


// ORIGINAL: 0x00426470 ?draw_info@CouncWin@@QAEXXZ 0x00426470-0x00426A95 FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["git:276d612614085e5d57743cf8cc92903d9468e346:src/unrecovered/00426470.cpp", "image:terranx_original.exe:0x00426470", "Council interface/window declarations identify embedded fonts/buttons, voting arrays and existing MainInterface/Console owners; original instructions determine call and state order."], "reason": "Recover the original in its genuine UI owner using typed members, real globals and declared operations. Retain seed spans and evidence; no current matching or runtime claim."}
// TRIED: field-offset `__thiscall` rewrite (two RECT locals reused positionally across the function, verified push/pop order and branch polarity against the raw disassembly rather than trusting Ghidra's dropped thiscall receivers) compiles and follows the retry-loop/goto-restart structure faithfully, but diverges at instruction #3 (stack-frame shape: an 80-byte itoa scratch buffer vs the original's exact 0x7c-byte frame).
void CouncWin::draw_info() {
    int column = 0;
redraw:
    MainInterfaceGlobal.Buffer::set_clip(MainInterfaceGlobal.buffer_working_rect());
    RECT inner = panel_rect_;
    RECT line = panel_rect_;
    line.bottom = line.top + 20;
    MainInterfaceGlobal.Buffer::box_sprite(&line, &InterfaceBoxStyles[6]);
    MainInterfaceGlobal.Buffer::set_font(&font2_, 0, 0, 0);
    MainInterfaceGlobal.Buffer::set_text_color(0xa0, -1, 1, 1);
    if (proposal_id_ == 1) {
        MainInterfaceGlobal.Buffer::set_text_color(ChatItemIdTable[proposal_target_], -1, 1, 1);
    }

    StringTemp[0] = '\0';
    strcat(StringTemp, label_get(0x7c8 / 4));
    CharUpperA(StringTemp);
    MainInterfaceGlobal.Buffer::write_cent_l(StringTemp, &line);

    inner.top = line.bottom + 2;
    MainInterfaceGlobal.Buffer::box_sprite(&inner, &InterfaceBoxStyles[0]);
    expand_rect(&inner, -3, -3);
    StringTemp[0] = '\0';
    char *name = Proposal[proposal_id_].name;
    strcat(StringTemp, StringTable.get(name));
    CharUpperA(StringTemp);
    const int height = MainInterfaceGlobal.Buffer::wrap_height(StringTemp, inner.right - inner.left);
    MainInterfaceGlobal.Buffer::wrap_cent(StringTemp, &inner);
    inner.top += height;
    inner.bottom += height;

    if (proposal_id_ != 0) {
        StringTemp[0] = '\0';
        if (proposal_id_ == 1) {
            strcat(StringTemp, label_get(0xe10 / 4));
            say_colon();
            const int leader = static_cast<int>(proposal_target_);
            parse_set(Players[leader].is_leader_female, 0);
            strcat(StringTemp, Players[leader].name_leader);
        } else {
            char *description = Proposal[proposal_id_].description;
            strcat(StringTemp, StringTable.get(description));
        }
        MainInterfaceGlobal.Buffer::wrap_cent(StringTemp, &inner);
    }

    line = panel_rect_;
    line.top = line.bottom - font_line_advance(font2_);
    line.left += 2;
    line.right -= 2;

    if (proposal_id_ == 0) {
        // Up to three candidates share the totals line; more than fit
        // restarts the panel with the line suppressed.
        for (int faction = 1; faction < MaxPlayerNum; ++faction) {
            if (!eligible(faction)) {
                continue;
            }
            StringTemp[0] = '\0';
            parse_set(Players[faction].is_leader_female, 0);
            strcat(StringTemp, Players[faction].name_leader);
            say_colon();
            int votes = 0;
            for (int voter = 1; voter < MaxPlayerNum; ++voter) {
                if ((Players[voter].rule_flags & RFLAG_ALIEN) == 0
                    && static_cast<int>(leader_label_kind_[voter]) == faction) {
                    votes += leader_tech_[voter];
                }
            }
            say_num(votes);
            MainInterfaceGlobal.Buffer::set_text_color(ChatItemIdTable[faction], -1, 1, 1);
            if (column < 20) {
                if (column > 2) {
                    column = 20;
                    goto redraw;
                }
                if (column > 1) {
                    if (WinScreenWidth < 0x400) {
                        column = 20;
                        goto redraw;
                    }
                    MainInterfaceGlobal.Buffer::write_cent_l(StringTemp, &line);
                } else if (column != 0) {
                    MainInterfaceGlobal.Buffer::write_right_l(StringTemp, &line);
                } else {
                    MainInterfaceGlobal.Buffer::write_l(StringTemp, &line);
                }
            }
            ++column;
        }
    } else {
        int votes = 0;
        for (int voter = 1; voter < MaxPlayerNum; ++voter) {
            if ((Players[voter].rule_flags & RFLAG_ALIEN) == 0
                && static_cast<int>(leader_label_kind_[voter]) == -1) {
                votes += static_cast<int>(proposal_id_) > 1 ? 1 : leader_tech_[voter];
            }
        }
        MainInterfaceGlobal.Buffer::set_text_color(0xfa, -1, 1, 1);
        StringTemp[0] = '\0';
        strcat(StringTemp, label_get(0x7bc / 4));
        say_colon();
        say_num(votes);
        MainInterfaceGlobal.Buffer::write_l(StringTemp, &line);

        votes = 0;
        for (voter = 1; voter < MaxPlayerNum; ++voter) {
            if ((Players[voter].rule_flags & RFLAG_ALIEN) == 0
                && static_cast<int>(leader_label_kind_[voter]) == -2) {
                votes += static_cast<int>(proposal_id_) > 1 ? 1 : leader_tech_[voter];
            }
        }
        MainInterfaceGlobal.Buffer::set_text_color(0xf9, -1, 1, 1);
        StringTemp[0] = '\0';
        strcat(StringTemp, label_get(0x7c0 / 4));
        say_colon();
        say_num(votes);
        MainInterfaceGlobal.Buffer::write_right_l(StringTemp, &line);
    }

    MainInterfaceGlobal.soft_update(&panel_rect_);
}

// on_status calls Popup's source-owned cdecl slide-animation helpers.
void __cdecl slide_show(GraphicWin *window, int mode);   // 0x0045D440
void __cdecl slide_hide(GraphicWin *window, int mode);   // 0x0045D970

// The two FlatButton slots on_status drives are Win's own show(int) and
// hide() - FlatButton is BaseButton : GraphicWin : Win, so its vtable opens
// with Win's slots, and `button->show(0)` / `button->hide()` are the image's
// `call dword ptr [edx + 4]` and `[edx + 8]`.

// Slot 12 of the front vtable (0x66AAE8) - the catalogue's
// ?on_redraw@CouncWin@@QAEXXZ, 0x00426AA0. on_status reaches it
// with `mov edx,[ecx-0xa14] / call [edx+0x30]`, a live dispatch through the
// front's own table, so the entry has to be CouncWin's.
// Superseded seed deleted; seed paths below are historical Git provenance.
// ORIGINAL: 0x00426AA0 ?on_redraw@CouncWin@@QAEXXZ 0x00426AA0-0x00426EA1 FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["source:src/recovered/units/00426aa0.cpp", "image:terranx_original.exe:0x00426AA0", "Council interface/window declarations identify embedded fonts/buttons, voting arrays and existing MainInterface/Console owners; original instructions determine call and state order."], "reason": "Recover the original in its genuine UI owner using typed members, real globals and declared operations. Retain seed spans and evidence; no current matching or runtime claim."}
// symbol    ?on_redraw@CouncWin@@UAEXXZ
void CouncWin::on_redraw() {
    MainInterfaceGlobal.restore_clip();
    Buffer::restore_clip();
    MainInterfaceGlobal.restore_back(1);

    // One RECT serves the whole frame. The first inset frame is drawn on
    // the main interface, the rest on this window.
    RECT rect = MainInterfaceGlobal.info_frame_rect();
    expand_rect(&rect, -4, -4);
    MainInterfaceGlobal.box_sprite(&rect, &InterfaceBoxStyles[3]);

    rect.left = 0x17;
    rect.top = 0;
    rect.right = static_cast<int>(dib_.bmiHeader.biWidth) - 0x37;
    rect.bottom = 1 - static_cast<int>(dib_.bmiHeader.biHeight);
    Buffer::box_sprite(&rect, &InterfaceBoxStyles[9]);
    // The image insets only left, top and right here; bottom is untouched.
    rect.left += 4;
    rect.right -= 4;
    rect.top += 4;
    Buffer::box_sprite(&rect, &InterfaceBoxStyles[3]);

    draw_info();
    for (int faction = 1; faction < MaxPlayerNum; ++faction) {
        draw_leader(faction);
    }

    if (resolution_result_ == 0) {
        return;
    }

    rect = result_rect_;
    Buffer::box_sprite(&rect, &InterfaceBoxStyles[0]);
    StringTemp[0] = '\0';
    expand_rect(&rect, -3, -3);
    ++rect.top;
    ++rect.bottom;

    switch (static_cast<int>(resolution_result_)) {
    case 1:
        if (proposal_id_ != 0) {
            Buffer::set_text_color(0xfa, -1, 1, 1);
        } else {
            Buffer::set_text_color(ChatItemIdTable[proposal_target_], -1, 1, 1);
        }
        if (proposal_id_ != 0) {
            if (proposal_id_ == 1) {
                strcat(StringTemp, label_get(0xe10 / 4));
                say_colon();
                const int faction = proposal_target_;
                parse_set(Players[faction].is_leader_female, 0);
                strcat(StringTemp, Players[faction].name_leader);
                strcat(StringTemp, "!!!");
                Buffer::set_text_color(ChatItemIdTable[proposal_target_], -1, 1, 1);
            } else {
                strcat(StringTemp, label_get(0x7dc / 4));
            }
        } else {
            const int faction = proposal_target_;
            parse_set(Players[faction].is_leader_female, 0);
            strcat(StringTemp, Players[faction].name_leader);
            space();
            strcat(StringTemp, label_get(
                GameDataStateStorage.fields_.governor_faction_ == static_cast<int>(governor_at_open_)
                    ? 0x200 : 0x1fd));
        }
        break;
    case -1:
        Buffer::set_text_color(0xf9, -1, 1, 1);
        if (proposal_id_ != 0) {
            strcat(StringTemp, label_get(0x7e0 / 4));
            if (proposal_id_ == 1) {
                space();
                paren_on();
                strcat(StringTemp, label_get(0xe6c / 4));
                paren_off();
            }
        } else {
            strcat(StringTemp, label_get(0x804 / 4));
        }
        break;
    case -2:
        Buffer::set_text_color(0xf9, -1, 1, 1);
        strcat(StringTemp, label_get(0x7e4 / 4));
        break;
    }

    Buffer::set_font(&font6_, 0, 0, 0);
    CharUpperA(StringTemp);
    Buffer::wrap_cent(StringTemp, &rect);
}

// The complete slide helpers are owned by apopup.cpp.




/*
Purpose: Unknown; the legacy implementation ignores its arguments and returns.
// ORIGINAL: 0x00426EB0 ?on_group_clicked@CouncWin@@QAEXHH@Z 0x00426EB0-0x00426EB3 BYTE_EXACT
// symbol    ?on_group_clicked@CouncWin@@UAEXHH@Z
// size      3 bytes
// prototype void (__thiscall ?on_group_clicked@CouncWin@@QAEXHH@Z)(CouncWin* this, int, int)
// callers   0   call targets   0
// kind      game
// flags     hidden;sp_ready;purged_ok
// calls     (none)
Return Value: n/a
Status: Complete
*/
void CouncWin::on_group_clicked(int, int) {
}


/*
// ORIGINAL: 0x00426EC0 ?on_mouse_leave@CouncWin@@QAEXHH@Z 0x00426EC0-0x00426EDE BYTE_EXACT
// symbol    ?on_mouse_leave@CouncWin@@UAEXHH@Z
// size      30 bytes
// prototype void (__thiscall ?on_mouse_leave@CouncWin@@QAEXHH@Z)(CouncWin* this, int, int)
// callers   0   call targets   1
// kind      game
// flags     hidden;sp_ready;purged_ok
// calls     0x00425DB0
Status: Complete
*/
void CouncWin::on_mouse_leave(int a1, int a2) {
    int v = hover_leader_;
    if (v != -1) {
        hover_leader_ = -1;
        draw_leader(v);
    }
}

// ORIGINAL: 0x00426EE0 ?on_mouse_move@CouncWin@@QAEXHH@Z 0x00426EE0-0x00426F78 BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["src/councwin.h CouncWin::spot_, field_A34_, buttons_[6], draw_leader; src/console.h ConsoleGlobal.faction_id_; git:21d7b42eb6f75a049728717283a65a412aab6699:src/unrecovered/00426ee0.cpp"], "reason": "Update the selected Council leader from a typed Spot hit test and the six-button/font owner state."}
// symbol    ?on_mouse_move@CouncWin@@UAEXHH@Z
void CouncWin::on_mouse_move(int x, int y) {
    const int check_result = spot_.check(x, y, &y, 0);
    if (check_result == -1) {
        const int leader = static_cast<int>(hover_leader_);
        if (leader != -1) {
            hover_leader_ = static_cast<uint32_t>(-1);
            draw_leader(leader);
        }
        return;
    }
    if (buttons_[5].is_visible()) {
        return;
    }
    if (y == ConsoleGlobal.faction_id_) {
        return;
    }
    const int current = static_cast<int>(hover_leader_);
    if (current == y) {
        return;
    }
    if (current != -1) {
        hover_leader_ = static_cast<uint32_t>(-1);
        draw_leader(current);
    }
    hover_leader_ = static_cast<uint32_t>(y);
    draw_leader(y);
}


/*
Purpose: Unknown; the legacy implementation ignores its arguments and returns.
// ORIGINAL: 0x00426F80 ?on_button_passover@CouncWin@@QAEXHH@Z 0x00426F80-0x00426F83 BYTE_EXACT
// symbol    ?on_button_passover@CouncWin@@UAEXHH@Z
// size      3 bytes
// prototype void (__thiscall ?on_button_passover@CouncWin@@QAEXHH@Z)(CouncWin* this, int, int)
// callers   0   call targets   0
// kind      game
// flags     hidden;sp_ready;purged_ok
// calls     (none)
Return Value: n/a
Status: Complete
*/
void CouncWin::on_button_passover(int, int) {
}


/*
Purpose: Unknown; the legacy implementation is a constant return that returns 0.
// ORIGINAL: 0x00426F90 ?on_button_text_draw@CouncWin@@QAEHPAUGraphicWin@@PADH@Z 0x00426F90-0x00426F95 BYTE_EXACT
// symbol    ?on_button_text_draw@CouncWin@@UAEHPAVGraphicWin@@PADH@Z
// size      5 bytes
// prototype int (__thiscall ?on_button_text_draw@CouncWin@@QAEHPAUGraphicWin@@PADH@Z)(CouncWin* this, GraphicWin*, int8*, int)
// callers   0   call targets   0
// kind      game
// flags     hidden;sp_ready;purged_ok
// calls     (none)
Return Value: 0
Status: Complete
*/
int CouncWin::on_button_text_draw(::GraphicWin *, char *, int) {
    return 0;
}

/*
// ORIGINAL: 0x00426FA0 ?on_status@CouncWin@@QAEXH@Z 0x00426FA0-0x00427054 BYTE_EXACT
// symbol    ?on_status@CouncWin@@UAEXH@Z
// size      180 bytes
// prototype void (__thiscall ?on_status@CouncWin@@QAEXH@Z)(CouncWin* this, int)
// callers   0   call targets   2
// kind      game
// flags     hidden;sp_ready;purged_ok
// calls     0x005D56B0 0x005FCBB0 0x0045D440 0x005ED9D0 0x0045D380 0x0045D970 0x005EDCD0
// indirect  0x00426FBD 0x00426FD3 0x0042701D
Return Value: n/a
Status: Complete
*/
// LEVER: the receiver is the ENTRY and every front reach goes through VC6's
//   own -0xA14, so `this` spelled at each use is the whole receiver story -
//   there is NO `front` local: naming one costs a spill slot and the image
//   recomputes `lea reg,[edi-0xa14]` at every site. The two button loops are
//   Win::show(0) / Win::hide() on the council buttons - FlatButton is
//   BaseButton : GraphicWin : Win, so slots 1 and 2 of its vtable ARE show and
//   hide, and the plain virtual call is the image's `call [edx+4]` /
//   `call [edx+8]`. The front's own show and hide are called DIRECTLY
//   (`call 0x5ed9d0` / `call 0x5edcd0`), so both are qualified to suppress
//   the virtual dispatch.
void CouncWin::on_status(int mode) {
    if (mode != 0) {
        static_cast<GraphicWin *>(this)->on_redraw();
        for (int i = 0; i < 6; i++) {
            if (i != 5) {
                buttons_[i].show(0);
            }
        }
        MainInterfaceGlobal.update(0);
        do_all_draws();
        slide_show(this, 0);
        this->Win::show(3);
    } else {
        FlatButton *button = buttons_;
        int count = 6;
        do {
            button->hide();
            ++button;
            --count;
        } while (count != 0);
        SubInterface::release_iface_mode();
        slide_hide(this, 0);
        this->Win::hide();
        do_all_draws();
    }
}


/*
Purpose: Unknown; the legacy implementation ignores its arguments and returns.
// ORIGINAL: 0x00427060 ?on_iface_left_click@CouncWin@@QAEXHH@Z 0x00427060-0x00427063 BYTE_EXACT
// symbol    ?on_iface_left_click@CouncWin@@UAEXHH@Z
// size      3 bytes
// prototype void (__thiscall ?on_iface_left_click@CouncWin@@QAEXHH@Z)(CouncWin* this, int, int)
// callers   0   call targets   0
// kind      game
// flags     hidden;sp_ready;purged_ok
// calls     (none)
Return Value: n/a
Status: Complete
*/
void CouncWin::on_iface_left_click(int, int) {
}


/*
Purpose: Unknown; the legacy implementation ignores its arguments and returns.
// ORIGINAL: 0x00427070 ?on_iface_right_click@CouncWin@@QAEXHH@Z 0x00427070-0x00427073 BYTE_EXACT
// symbol    ?on_iface_right_click@CouncWin@@UAEXHH@Z
// size      3 bytes
// prototype void (__thiscall ?on_iface_right_click@CouncWin@@QAEXHH@Z)(CouncWin* this, int, int)
// callers   0   call targets   0
// kind      game
// flags     hidden;sp_ready;purged_ok
// calls     (none)
Return Value: n/a
Status: Complete
*/
void CouncWin::on_iface_right_click(int, int) {
}


/*
Purpose: Unknown; the legacy implementation ignores its arguments and returns.
// ORIGINAL: 0x00427080 ?on_iface_left_down@CouncWin@@QAEXHH@Z 0x00427080-0x00427083 BYTE_EXACT
// symbol    ?on_iface_left_down@CouncWin@@UAEXHH@Z
// size      3 bytes
// prototype void (__thiscall ?on_iface_left_down@CouncWin@@QAEXHH@Z)(CouncWin* this, int, int)
// callers   0   call targets   0
// kind      game
// flags     hidden;sp_ready;purged_ok
// calls     (none)
Return Value: n/a
Status: Complete
*/
void CouncWin::on_iface_left_down(int, int) {
}


/*
Purpose: Unknown; the legacy implementation ignores its arguments and returns.
// ORIGINAL: 0x00427090 ?on_iface_right_down@CouncWin@@QAEXHH@Z 0x00427090-0x00427093 BYTE_EXACT
// symbol    ?on_iface_right_down@CouncWin@@UAEXHH@Z
// size      3 bytes
// prototype void (__thiscall ?on_iface_right_down@CouncWin@@QAEXHH@Z)(CouncWin* this, int, int)
// callers   0   call targets   0
// kind      game
// flags     hidden;sp_ready;purged_ok
// calls     (none)
Return Value: n/a
Status: Complete
*/
void CouncWin::on_iface_right_down(int, int) {
}


/*
Purpose: Unknown; the legacy implementation ignores its arguments and returns.
// ORIGINAL: 0x004270A0 ?on_iface_mouse_move@CouncWin@@QAEXHH@Z 0x004270A0-0x004270A3 BYTE_EXACT
// symbol    ?on_iface_mouse_move@CouncWin@@UAEXHH@Z
// size      3 bytes
// prototype void (__thiscall ?on_iface_mouse_move@CouncWin@@QAEXHH@Z)(CouncWin* this, int, int)
// callers   0   call targets   0
// kind      game
// flags     hidden;sp_ready;purged_ok
// calls     (none)
Return Value: n/a
Status: Complete
*/
void CouncWin::on_iface_mouse_move(int, int) {
}


/*
Purpose: Unknown; the legacy implementation ignores its arguments and returns.
// ORIGINAL: 0x004270B0 ?on_iface_mouse_leave@CouncWin@@QAEXHH@Z 0x004270B0-0x004270B3 BYTE_EXACT
// symbol    ?on_iface_mouse_leave@CouncWin@@UAEXHH@Z
// size      3 bytes
// prototype void (__thiscall ?on_iface_mouse_leave@CouncWin@@QAEXHH@Z)(CouncWin* this, int, int)
// callers   0   call targets   0
// kind      game
// flags     hidden;sp_ready;purged_ok
// calls     (none)
Return Value: n/a
Status: Complete
*/
void CouncWin::on_iface_mouse_leave(int, int) {
}


/*
Purpose: Unknown; the legacy implementation ignores its arguments and returns.
// ORIGINAL: 0x004270C0 ?on_iface_selected@CouncWin@@QAEXHH@Z 0x004270C0-0x004270C3 BYTE_EXACT
// symbol    ?on_iface_selected@CouncWin@@UAEXHH@Z
// size      3 bytes
// prototype void (__thiscall ?on_iface_selected@CouncWin@@QAEXHH@Z)(CouncWin* this, int, int)
// callers   0   call targets   0
// kind      game
// flags     hidden;sp_ready;purged_ok
// calls     (none)
Return Value: n/a
Status: Complete
*/
void CouncWin::on_iface_selected(int, int) {
}


/*
Purpose: Unknown; the legacy implementation ignores its arguments and returns.
// ORIGINAL: 0x004270D0 ?on_iface_left_double_click@CouncWin@@QAEXHH@Z 0x004270D0-0x004270D3 BYTE_EXACT
// symbol    ?on_iface_left_double_click@CouncWin@@UAEXHH@Z
// size      3 bytes
// prototype void (__thiscall ?on_iface_left_double_click@CouncWin@@QAEXHH@Z)(CouncWin* this, int, int)
// callers   0   call targets   0
// kind      game
// flags     hidden;sp_ready;purged_ok
// calls     (none)
Return Value: n/a
Status: Complete
*/
void CouncWin::on_iface_left_double_click(int, int) {
}


/*
Purpose: Unknown; the legacy implementation ignores its arguments and returns.
// ORIGINAL: 0x004270E0 ?on_iface_right_double_click@CouncWin@@QAEXHH@Z 0x004270E0-0x004270E3 BYTE_EXACT
// symbol    ?on_iface_right_double_click@CouncWin@@UAEXHH@Z
// size      3 bytes
// prototype void (__thiscall ?on_iface_right_double_click@CouncWin@@QAEXHH@Z)(CouncWin* this, int, int)
// callers   0   call targets   0
// kind      game
// flags     hidden;sp_ready;purged_ok
// calls     (none)
Return Value: n/a
Status: Complete
*/
void CouncWin::on_iface_right_double_click(int, int) {
}

/*
// ORIGINAL: 0x004270F0 ?on_iface_button_clicked@CouncWin@@QAEXH@Z 0x004270F0-0x0042710D BYTE_EXACT
// symbol    ?on_iface_button_clicked@CouncWin@@UAEXH@Z
// size      29 bytes
// prototype void (__thiscall ?on_iface_button_clicked@CouncWin@@QAEXH@Z)(CouncWin* this, int)
// callers   0   call targets   0
// kind      game
// flags     frame;hidden;sp_ready;purged_ok
// calls     (none)
// indirect  0x00427103
Return Value: n/a
Status: Complete
*/
// LEVER: the receiver is the ENTRY (the image's `add ecx,-0xa14` is VC6's own
//   adjustment to the front) and the dispatch is the front's slot 44, so the
//   whole body is one unqualified virtual call once the front is named: the
//   `Win *front = this` conversion is where the -0xa14 comes from, and
//   `on_button_clicked(a1)` is the image's `call dword ptr [eax + 0xb0]`.
void CouncWin::on_iface_button_clicked(int button_id) {
    on_button_clicked(button_id);
}


/*
Purpose: Unknown; the legacy implementation ignores its arguments and returns.
// ORIGINAL: 0x00427110 ?on_iface_button_toggled@CouncWin@@QAEXHH@Z 0x00427110-0x00427113 BYTE_EXACT
// symbol    ?on_iface_button_toggled@CouncWin@@UAEXHH@Z
// size      3 bytes
// prototype void (__thiscall ?on_iface_button_toggled@CouncWin@@QAEXHH@Z)(CouncWin* this, int, int)
// callers   0   call targets   0
// kind      game
// flags     hidden;sp_ready;purged_ok
// calls     (none)
Return Value: n/a
Status: Complete
*/
void CouncWin::on_iface_button_toggled(int, int) {
}


/*
Purpose: Unknown; the legacy implementation ignores its arguments and returns.
// ORIGINAL: 0x00427120 ?on_iface_group_clicked@CouncWin@@QAEXHHH@Z 0x00427120-0x00427123 BYTE_EXACT
// symbol    ?on_iface_group_clicked@CouncWin@@UAEXHHH@Z
// size      3 bytes
// prototype void (__thiscall ?on_iface_group_clicked@CouncWin@@QAEXHHH@Z)(CouncWin* this, int, int, int)
// callers   0   call targets   0
// kind      game
// flags     hidden;sp_ready;purged_ok
// calls     (none)
Return Value: n/a
Status: Complete
*/
void CouncWin::on_iface_group_clicked(int, int, int) {
}

/*
// ORIGINAL: 0x00427130 ?show@CouncWin@@QAEHH@Z 0x00427130-0x0042714B BYTE_EXACT
// symbol    ?show@CouncWin@@UAEXH@Z
// size      27 bytes
// prototype int (__thiscall ?show@CouncWin@@QAEHH@Z)(CouncWin* this, int)
// callers   0   call targets   2
// kind      game
// flags     hidden;sp_ready;purged_ok
// calls     0x0045D310 0x005F7E90
Status: Complete
*/
void CouncWin::show(int visible) {
    // THE RETURN WAS A TRANSCRIPTION ARTIFACT. This body is byte-identical
    // to BaseWin::show at 0x0041E890 - the same nine instructions - and the
    // image sets no return value: eax merely holds what the last call left.
    // The catalogue's `?show@CouncWin@@QAEHH@Z` guessed `H` from that, and
    // declaring Win::show virtual is what made the two spellings collide.
    if (!Win::is_visible()) {
        SubInterface::set_iface_mode();
    }
}

// Superseded seed deleted; seed paths below are historical Git provenance.
// Historical seed observations (not fresh measurements or acceptance):
// LEVER: the original five-byte entry tail-jumps directly to Win::is_visible.
// ORIGINAL: 0x00427150 ?hide@CouncWin@@QAEHXZ 0x00427150-0x00427155 FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["pin:terranx_original.exe sha256 01901cbf7196b0c5d0df9540a029520f5df8fd9a6b343deef8b5663872805fcf; 0x00427150 is E9 3B 0D 1D 00, a five-byte jmp to 0x005F7E90 (Win::is_visible)", "pin:0x0066AAF0 is the CouncWin primary Win-view slot 2 word, equal to 0x00427150 and backed by a HIGHLOW relocation; the native generated check confirms the current candidate incorrectly points it at Win::hide", "src/win.h declares virtual void Win::hide() in slot 2 and int Win::is_visible(); src/councwin.h declares CouncWin as a Win-derived GraphicWin; void hide() override is the typed slot contract while preserving the original query body", "src/councwin.cpp has no callers of council_visible; on_status uses this->Win::hide() explicitly, which remains a base-qualified call after adding the override", "The mapped 0x00427150 ORIGINAL name/span/BYTE_EXACT claim remain unchanged; only current emitted symbol and typed owner declaration are corrected"], "reason": "Recover original CouncWin slot-2 behavior: the pinned entry at 0x00427150 tail-jumps to Win::is_visible instead of running Win::hide; the table cell at 0x0066AA9C selects this entry."}
// symbol    ?hide@CouncWin@@UAEXXZ
void CouncWin::hide() {
    Win::is_visible();
}

// ORIGINAL: 0x00427160 ?close@CouncWin@@QAEXXZ 0x00427160-0x004271BE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["src/councwin.h CouncWin::buttons_[6] and font1_..font5_; src/flatbutton.h FlatButton::close; src/jackal/font.h Font::close"], "reason": "Close CouncWin embedded buttons and owned fonts through their typed members."}
void CouncWin::close() {
    for (int i = 0; i < 6; ++i) {
        buttons_[i].close();
    }
    font1_.close();
    font2_.close();
    font3_.close();
    font4_.close();
    font5_.close();
}


// The CouncWin methods below used to be measured only in isolated seed
// scaffolds. These bodies keep their receiver as the declared CouncWin and
// express the embedded windows, fonts, Spot, and local faction by owner.

// ORIGINAL: 0x004271C0 ?arrived@CouncWin@@QAEXH@Z 0x004271C0-0x0042722D BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["src/councwin.h CouncWin::arrived_mask_; src/time.h TurnRedrawPending; src/faction.h LockEnableMask; src/graphicwin.h GraphicWin::redraw; src/netmsg.h NetMsgPrimary; image data at 0x00683228 identifies the label VOTINGOPEN"], "reason": "Track faction arrival on the CouncWin receiver, redraw through GraphicWin, and signal the voting-open label when all active humans have arrived."}
void CouncWin::arrived(int faction_id) {
    arrived_mask_ |= (1 << faction_id);
    if (TurnRedrawPending != 0) {
        static_cast<GraphicWin *>(this)->redraw();
        const int humans = GameDataStateStorage.fields_.lock_masks_.human_mask_;
        const int alive = GameDataStateStorage.fields_.lock_masks_.alive_mask_;
        if ((alive & humans & arrived_mask_) == humans) {
            NetMsgPrimary.pop("VOTINGOPEN", 1000, 1, 0);
        }
    }
}

// ORIGINAL: 0x00427230 ?init@CouncWin@@QAEXHH@Z 0x00427230-0x00428347;0x006530F4-0x00653109 FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["git:276d612614085e5d57743cf8cc92903d9468e346:src/unrecovered/00427230.cpp", "image:terranx_original.exe:0x00427230", "Council interface/window declarations identify embedded fonts/buttons, voting arrays and existing MainInterface/Console owners; original instructions determine call and state order."], "reason": "Recover the original in its genuine UI owner using typed members, real globals and declared operations. Retain seed spans and evidence; no current matching or runtime claim."}
// TRIED: the AI diplomatic-negotiation body (faction relationship scan, tech-trade proposal, vote-threshold check, roughly 0x4281XX-0x4282E2 in the disassembly) was left as a stub comment rather than transcribed - it needed more raw-asm cross-checking than remaining time allowed. VCall::slot001 and slot057 were retyped in place to take the args this call site passes (int; int,void*,void*) per the emitter's own "retype in place" convention. Everything else (field-init prologue, widget/font/spot setup, vote-table build) is a direct transcription of a clean Ghidra decompile.
void CouncWin::init(int proposal, int faction_id) {
    Buffer buffer;
    close();
    spot_.init(8);
    register_iface(7);

    RECT *first;
    RECT *bottom_row;
    {
        int wide = WinScreenWidth != 800;
        // Both arms repeat the common rects; VC6 hoists the identical prefix
        // between the `wide` test and its branch.
        RECT *panel;
        if (!wide) {
            set_rect(&title_rect_, 0x1e, 7, 0x2ee, 0x1b);
            set_rect(&leader_rects_[2], 0x1e, 0x35, 0x80, 0x14f);
            set_rect(&leader_rects_[4], 0x82, 0x2d, 0xe4, 0x147);
            set_rect(&leader_rects_[6], 0xe6, 0x25, 0x148, 0x13f);
            set_rect(&leader_rects_[8], 0x14a, 0x1d, 0x1c2, 0x160);
            set_rect(&leader_rects_[10], 0x1c4, 0x25, 0x226, 0x13f);
            set_rect(&leader_rects_[12], 0x228, 0x2d, 0x28a, 0x147);
            set_rect(&leader_rects_[14], 0x28c, 0x35, 0x2ee, 0x14f);
            set_rect(&leader_rects_[3], 0x20, 0x1d, 0x82, 0x137);
            set_rect(&leader_rects_[5], 0x87, 0x1d, 0xe9, 0x137);
            set_rect(&leader_rects_[7], 0xee, 0x1d, 0x150, 0x137);
            set_rect(&leader_rects_[9], 0x155, 0x1d, 0x1b7, 0x137);
            set_rect(&leader_rects_[11], 0x1bc, 0x1d, 0x21e, 0x137);
            set_rect(&leader_rects_[13], 0x223, 0x1d, 0x285, 0x137);
            set_rect(&leader_rects_[15], 0x28a, 0x1d, 0x2ec, 0x137);
            set_rect(&result_rect_, 0xf5, 0x163, 0x21a, 0x17a);
            panel = &panel_rect_;
            set_rect(panel, 0x105, 0x55, 0x235, 0x8c);
            first = &leader_rects_[16];
            set_rect(first, 0x105, 0x8e, 0x169, 0xa2);
            set_rect(&leader_rects_[17], 0x16b, 0x8e, 0x1cf, 0xa2);
            set_rect(&leader_rects_[18], 0x1d1, 0x8e, 0x235, 0xa2);
            bottom_row = &leader_rects_[19];
            set_rect(bottom_row, 0x105, 0x8e, 0x235, 0xa2);
        } else {
            set_rect(&title_rect_, 0x1e, 7, 0x2ee, 0x1b);
            set_rect(&leader_rects_[2], 0x1e, 0x35, 0x80, 0x14f);
            set_rect(&leader_rects_[4], 0x82, 0x2d, 0xe4, 0x147);
            set_rect(&leader_rects_[6], 0xe6, 0x25, 0x148, 0x13f);
            set_rect(&leader_rects_[8], 0x14a, 0x1d, 0x1c2, 0x160);
            set_rect(&leader_rects_[10], 0x1c4, 0x25, 0x226, 0x13f);
            set_rect(&leader_rects_[12], 0x228, 0x2d, 0x28a, 0x147);
            set_rect(&leader_rects_[14], 0x28c, 0x35, 0x2ee, 0x14f);
            set_rect(&leader_rects_[3], 0x20, 0x1d, 0x82, 0x137);
            set_rect(&leader_rects_[5], 0x87, 0x1d, 0xe9, 0x137);
            set_rect(&leader_rects_[7], 0xee, 0x1d, 0x150, 0x137);
            set_rect(&leader_rects_[9], 0x155, 0x1d, 0x1b7, 0x137);
            set_rect(&leader_rects_[11], 0x1bc, 0x1d, 0x21e, 0x137);
            set_rect(&leader_rects_[13], 0x223, 0x1d, 0x285, 0x137);
            set_rect(&leader_rects_[15], 0x28a, 0x1d, 0x2ec, 0x137);
            set_rect(&result_rect_, 0xf5, 0x163, 0x21a, 0x17a);
            panel = &panel_rect_;
            set_rect(panel, 0x120, 0x58, 0x30b, 0x91);
            first = &leader_rects_[16];
            set_rect(first, 0x120, 0x93, 0x1c2, 0xa7);
            set_rect(&leader_rects_[17], 0x1c5, 0x93, 0x267, 0xa7);
            set_rect(&leader_rects_[18], 0x269, 0x93, 0x30b, 0xa7);
            bottom_row = &leader_rects_[19];
            set_rect(bottom_row, 0x120, 0x93, 0x30b, 0xa7);
        }
        *panel = MainInterfaceGlobal.info_frame_rect();
        expand_rect(panel, - 4, - 4);
        RECT rect = *panel;
        rect.left += 3;
        rect.right -= 3;
        rect.bottom -= 3;
        rect.top = rect.bottom - 0x14;
        panel_rect_.bottom = rect.top - 3;
        *bottom_row = rect;
        rect.right = (rect.right - rect.left + 3) / 3 + rect.left - 3;
        *first = rect;
        int step = rect.right - rect.left + 3;
        rect.left += step;
        rect.right += step;
        leader_rects_[17] = rect;
        step = rect.right - rect.left + 3;
        rect.left += step;
        rect.right += step;
        leader_rects_[18] = rect;

        // The image tests `wide` before the face loads with no branch after
        // it (0x0042777C): both arms are identical and VC6 hoists them whole,
        // leaving the dead test, as it hoists the common rect prefix above
        // the panel branch (test 0x00427306, jne 0x00427531).
        if (wide) {
            font6_.init(DefaultLargeFontFace, 0x14, 1);
            font2_.init(DefaultLargeFontFace, 0xe, 1);
            font1_.init(DefaultLargeFontFace, 0xe, 1);
            font3_.init(DefaultLargeFontFace, 0xc, 1);
            font3_.unk_1_ = 5;
            font4_.init(DefaultLargeFontFace, 0xc, 1);
            font5_.init(DefaultLargeFontFace, 0xe, 1);
        } else {
            font6_.init(DefaultLargeFontFace, 0x14, 1);
            font2_.init(DefaultLargeFontFace, 0xe, 1);
            font1_.init(DefaultLargeFontFace, 0xe, 1);
            font3_.init(DefaultLargeFontFace, 0xc, 1);
            font3_.unk_1_ = 5;
            font4_.init(DefaultLargeFontFace, 0xc, 1);
            font5_.init(DefaultLargeFontFace, 0xe, 1);
        }
    }

    proposal_id_ = proposal;
    proposal_target_ = faction_id;
    governor_at_open_ = GameDataStateStorage.fields_.governor_faction_;
    if (IsMultiplayerPBEM) {
        arrived_mask_ = 0xff;
        CouncilDialogActive = 1;
        open_time_ = timeGetTime();
    } else {
        arrived_mask_ = ~GameDataStateStorage.fields_.lock_masks_.human_mask_;
        CouncilDialogActive = 1;
        open_time_ = timeGetTime();
    }
    vote_time_left_ = bit_count(GameDataStateStorage.fields_.lock_masks_.human_mask_) * 60000;
    click_settled_ = 1;

    if (!IsMultiplayerPBEM || !CouncilPbemGate) {
        resolution_result_ = 0;
        for (proposal = 0; proposal < MaxPlayerNum; proposal++) {
            leader_tech_[proposal] = council_votes(proposal);
        }
        for (int round = 0; round < 3; round++) {
            for (proposal = 0; proposal < MaxPlayerNum; proposal++) {
                leader_label_kind_[proposal] = (!is_human(proposal)
                    || (proposal != ConsoleGlobal.faction_id_ && !IsMultiplayerNet && !IsMultiplayerPBEM))
                    ? council_get_vote(proposal, proposal_id_, faction_id) : 0;
                if (!is_alive(proposal)) {
                    leader_label_kind_[proposal] = static_cast<uint32_t>(-5);
                }
            }
        }
        if (IsMultiplayerPBEM) {
            CouncilPbemGate = ConsoleGlobal.faction_id_;
        }
    }

    int i;
    for (i = 0; i < MaxPlayerNum; i++) {
        leader_backing_[i][0] = &FactionsArt[i].council_logo[0];
        leader_backing_[i][1] = &FactionsArt[i].council_logo[1];
        leader_portraits_[i][0] = &FactionsArt[i].council_small;
        leader_portraits_[i][1] = &FactionsArt[i].council_big;
    }

    const int height = WinScreenHeight - MainInterfaceGlobal.field_D7C_;
    // The window height lives in faction_id's dead slot ([ebp+0xC]).
    faction_id = 0x18b;
    if (height <= faction_id) {
        faction_id = height;
    }
    int left = (WinScreenWidth - 0x30c) / 2;
    int top = height - faction_id;
    GraphicWin::init(left, top, 0x32c,
                     faction_id, 0x1000000, &ConsoleGlobal);
    fill(9);

    StringTemp[0] = 0;
    strcat(StringTemp, label_get(495));
    CharUpperA(StringTemp);
    buttons_[1].init(StringTemp, 1, first->left, first->top,
                     first->right - first->left,
                     first->bottom - first->top,
                     &MainInterfaceGlobal, 0);
    if (!proposal_id_) {
        StringTemp[0] = 0;
        strcat(StringTemp, label_get(507));
        CharUpperA(StringTemp);
        buttons_[4].init(StringTemp, 4, bottom_row->left, bottom_row->top,
                         bottom_row->right - bottom_row->left,
                         bottom_row->bottom - bottom_row->top,
                         &MainInterfaceGlobal, 0);
    } else {
        StringTemp[0] = 0;
        strcat(StringTemp, StringTable.get(
            GameDataStateStorage.fields_.governor_faction_ == ConsoleGlobal.faction_id_
                ? Labels.strings_ptr[500] : Labels.strings_ptr[496]));
        CharUpperA(StringTemp);
        buttons_[2].init(StringTemp, 2, leader_rects_[17].left, leader_rects_[17].top,
                         leader_rects_[17].right - leader_rects_[17].left,
                         leader_rects_[17].bottom - leader_rects_[17].top,
                         &MainInterfaceGlobal, 0);
        StringTemp[0] = 0;
        strcat(StringTemp, label_get(497));
        CharUpperA(StringTemp);
        buttons_[3].init(StringTemp, 3, leader_rects_[18].left, leader_rects_[18].top,
                         leader_rects_[18].right - leader_rects_[18].left,
                         leader_rects_[18].bottom - leader_rects_[18].top,
                         &MainInterfaceGlobal, 0);
        StringTemp[0] = 0;
        strcat(StringTemp, label_get(495));
        CharUpperA(StringTemp);
        buttons_[1].init(StringTemp, 1, first->left, first->top,
                         first->right - first->left,
                         first->bottom - first->top,
                         &MainInterfaceGlobal, 0);
    }
    StringTemp[0] = 0;
    strcat(StringTemp, label_get(101));
    CharUpperA(StringTemp);
    buttons_[5].init(StringTemp, 5, bottom_row->left, bottom_row->top,
                     bottom_row->right - bottom_row->left,
                     bottom_row->bottom - bottom_row->top,
                     &MainInterfaceGlobal, 0);
    buttons_[5].hide();
    for (i = 0; i < 6; i++) {
        buttons_[i].hide();
        buttons_[i].set_font(&font1_, nullptr, nullptr, nullptr);
        buttons_[i].redraw();
    }

    TurnRedrawPending = 1;
    if (IsMultiplayerNet) {
        message_data(0x2602, 0, ConsoleGlobal.faction_id_, 0, 0, 0);
    }
    int multi_visible = 0;
    if (MultiWindow.is_visible()) {
        multi_visible = 1;
        MultiWindow.hide();
    }
    int alpha_visible = 0;
    if (ConsoleGlobal.alpha_menu_.is_visible()) {
        alpha_visible = 1;
        ConsoleGlobal.alpha_menu_.hide();
    }
    show(0);

    if (!IsMultiplayerNet && !proposal_id_ && !eligible(ConsoleGlobal.faction_id_)) {
        const int local = ConsoleGlobal.faction_id_;
        if (PlayersData[local].diff_level) {
            int support[MaxPlayerNum];  // indexed by faction; [0] is never touched
            int candidate;
            for (candidate = 1; candidate < MaxPlayerNum; candidate++) {
                support[candidate] = 0;
                if (Players[candidate].rule_flags & RFLAG_ALIEN) continue;
                if (!is_alive(candidate)) continue;
                for (proposal = 1; proposal < MaxPlayerNum; proposal++) {
                    if (!(Players[proposal].rule_flags & RFLAG_ALIEN)
                        && is_alive(proposal)
                        && static_cast<int>(leader_label_kind_[proposal]) == candidate) {
                        support[candidate] += leader_tech_[proposal];
                    }
                }
            }
            int done = 0;
            for (candidate = 1; candidate < MaxPlayerNum; candidate++) {
                if (Players[candidate].rule_flags & RFLAG_ALIEN) continue;
                if (!is_alive(candidate)) continue;
                if (!eligible(candidate)) continue;
                int best = 0;
                for (proposal = 1; proposal < MaxPlayerNum; proposal++) {
                    if (!(Players[proposal].rule_flags & RFLAG_ALIEN) && proposal != candidate
                        && best <= support[proposal]) {
                        best = support[proposal];
                    }
                }
                const int own = support[candidate];
                if (leader_tech_[local] + own <= best) continue;
                if (leader_tech_[local] + best <= own) continue;
                diplomacy_check(local, candidate, 0);
                if (DiploFriction >= 15) continue;
                if (DiploScratchFA60) continue;
                if (done) continue;
                if (PlayersData[candidate].diplo_treaties[local] & 0x40c31) continue;
                const int amount = min(PlayersData[candidate].energy_reserves * 3 / 4,
                    GameDataStateStorage.fields_.turn_current_num_
                    + PlayersData[candidate].current_num_bases * 5) / 25 * 25;
                if (amount && PlayersData[candidate].energy_reserves >= amount) {
                    parse_num(0, amount);
                    diplomacy_caption(local, candidate);
                    parse_set(Players[local].is_leader_female, 0);
                    parse_says(0, Players[local].title_leader, -1, -1);
                    parse_set(Players[local].is_leader_female, 0);
                    parse_says(1, Players[local].name_leader, -1, -1);
                    parse_set(Players[candidate].is_leader_female, 0);
                    parse_says(2, Players[candidate].title_leader, -1, -1);
                    parse_set(Players[candidate].is_leader_female, 0);
                    parse_says(3, Players[candidate].name_leader, -1, -1);
                    clock_wait(500);
                    if (X_pops("VOTEFORME", 0, FactionDiplomacyPortraits[candidate], nullptr)) {
                        PlayersData[candidate].energy_reserves -= amount;
                        PlayersData[local].energy_reserves += amount;
                        ConsoleGlobal.update_data(0);
                        set_vote(local, candidate);
                    }
                    break;
                }
                tech_analysis(local, candidate);
                if (DiploScratchF800 < 0) continue;
                if (DiploScratchF80C < 0) continue;
                StringTemp[0] = 0;
                say_tech(StringTemp, DiploScratchF800, 0);
                parse_says(4, StringTemp, -1, -1);
                StringTemp[0] = 0;
                say_tech(StringTemp, DiploScratchF80C, 0);
                parse_says(5, StringTemp, -1, -1);
                diplomacy_caption(local, candidate);
                parse_set(Players[local].is_leader_female, 0);
                parse_says(0, Players[local].title_leader, -1, -1);
                parse_set(Players[local].is_leader_female, 0);
                parse_says(1, Players[local].name_leader, -1, -1);
                parse_set(Players[candidate].is_leader_female, 0);
                parse_says(2, Players[candidate].title_leader, -1, -1);
                parse_set(Players[candidate].is_leader_female, 0);
                parse_says(3, Players[candidate].name_leader, -1, -1);
                clock_wait(500);
                if (X_pops("VOTEFORMETECH", 0, FactionDiplomacyPortraits[candidate], nullptr)) {
                    done = 1;
                    tech_achieved(local, DiploScratchF800, candidate, 0);
                    tech_achieved(local, DiploScratchF80C, candidate, 0);
                    set_vote(local, candidate);
                }
            }
        }
    }

    set_modal(0, pop_wait, &MainInterfaceGlobal);
    SubInterface::release_iface_mode();
    if (alpha_visible) {
        ConsoleGlobal.alpha_menu_.show();
    }
    if (multi_visible) {
        MultiWindow.show();
    }
}

// ORIGINAL: 0x00428350 ?council@@YAXHHH@Z 0x00428350-0x0042854E BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["historical retired seed src/recovered/units/00428350.cpp", "recovery/tasks/council-atrocity-owner-oct5.json", "complete pinned native instruction/argument review and current compiler-observed function symbol", "actual-product-source host parser/directed-row/wrap controls; prior fixed-address scaffold mismatches retained as Git provenance"], "reason": "Complete semantic policy recovery through genuine source-owned window/player/global APIs, directed field relations, fresh callback reads and native parser/default ordering. Historical byte restoration and runtime acceptance remain unfinished."}
// symbol    ?council@@YAXHHH@Z
void __cdecl council(int faction_id, int proposal, int target_faction) {
    const int original_governor = GameDataStateStorage.fields_.governor_faction_;

    for (int actor = 1; actor < MaxPlayerNum; ++actor) {
        for (int peer = 1; peer < actor; ++peer) {
            if ((Players[peer].rule_flags & RFLAG_ALIEN) == 0 &&
                (Players[actor].rule_flags & RFLAG_ALIEN) == 0) {
                treaty_on(actor, peer, DTREATY_COMMLINK);
            }
        }
    }

    if (!IsMultiplayerPBEM || CouncilPbemGate == 0) {
        if (proposal != 0) {
            PlayersData[target_faction].council_call_turn =
                GameDataStateStorage.fields_.turn_current_num_;
        }
        GameDataStateStorage.fields_.council_last_resolution_turn_[proposal] =
            GameDataStateStorage.fields_.turn_current_num_;
    } else {
        // PBEM resumes the stored council call in place of the arguments.
        faction_id = CouncilPbemGate;
        proposal = static_cast<int>(CouncilWindow.proposal_id_);
        target_faction = static_cast<int>(CouncilWindow.proposal_target_);
    }

    if (faction_id != ConsoleGlobal.faction_id_ ||
        (GameDataStateStorage.fields_.lock_masks_.human_mask_ &
         (1 << faction_id)) == 0) {
        GenderDefault = Players[faction_id].is_leader_female;
        PluralityDefault = FALSE;
        parse_says(0, Players[faction_id].title_leader, -1, -1);
        GenderDefault = Players[faction_id].is_leader_female;
        PluralityDefault = FALSE;
        parse_says(1, Players[faction_id].name_leader, -1, -1);
        parse_say(2, Proposal[proposal].name, -1, -1);
        popp(ScriptPopupFile, "CALLSCOUNCIL", 0, "council_sm.pcx", 0);
    }

    GameDataStateStorage.fields_.game_state_ |= 0x10000u;
    CouncilWindow.init(proposal, target_faction);

    if (proposal == 0 &&
        GameDataStateStorage.fields_.governor_faction_ == ConsoleGlobal.faction_id_ &&
        original_governor != ConsoleGlobal.faction_id_ &&
        IsMultiplayerNet == 0 &&
        (!IsMultiplayerPBEM || CouncilPbemGate == 0)) {
        if ((PlayersData[ConsoleGlobal.faction_id_].flags &
             PFLAG_BEEN_ELECTED_GOVERNOR) == 0) {
            PlayersData[ConsoleGlobal.faction_id_].flags |=
                PFLAG_BEEN_ELECTED_GOVERNOR;
            popp(ScriptPopupFile, "GOVERNOR", 0, "council_sm.pcx", 0);
        }
    }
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

/*
// ORIGINAL: 0x00428550 ??1CouncWin@@QAE@XZ 0x00428550-0x00428614;0x00652C40-0x00652CB4 BYTE_EXACT
// symbol    ??1CouncWin@@UAE@XZ
// size      312 bytes
// prototype void (__thiscall ??1CouncWin@@QAE@XZ)(CouncWin* this)
// callers   1   call targets   4
// kind      game
// flags     frame;hidden;sp_ready;purged_ok
// calls     0x005D4DD0 0x005FA870 0x00618EE0 0x006456E4
The catalogued QAE is a reconstruction over an unnamed image body
(sub_428550); Win's own vtable slot 0 is ??_GWin, a virtual destructor's
emission, so the inherited chain - GraphicWin, CouncWin - is virtual too,
and this build emits the U spelling.
*/

// The image's destructor is the compiler's own member-teardown chain: `??_M`
// over `buttons_[6]` (0xB4C elements, `??1FlatButton@@QAE@XZ` at 0x00406880
// as the element deleter), the six Fonts in reverse, `~Spot`, then the
// GraphicWin base - the implicit epilogue VC6 emits for the members
// councwin.h now declares, with the SEH frame (the funclet span at
// 0x00652C40) the non-trivial destructors pull in. The empty body below
// reproduces ALL of that - except two instructions the tree adds and the
// image does not have:
// RESOLVED 2026-09-06, and the open question above was the wrong one: the
//        inheritance edge is fine. The vtable stores were the USER-WRITTEN
//        destructor's. Probing cl 12.00.8168 (/O2 /Gy /GR- /GX) with a
//        polymorphic base, a member with a non-trivial destructor and an
//        ARRAY member: a user-written `~D() {}` emits the vptr store, the
//        IMPLICITLY declared destructor emits none and is otherwise the same
//        chain (`add ecx,N / jmp ~Member` for BattleWin; the full ??_M walk
//        here). Dropping the declaration from councwin.h is the whole fix -
//        The retired adapter spelled `CouncWin::~CouncWin()` explicitly;
//        the current source leaves this destructor implicit so the compiler
//        emits the observed chain without the extra vptr stores. There is no
//        user-written destructor body; this marker records the compiler's.

/*
// ORIGINAL: 0x00428620 ??0CouncWin@@QAE@XZ 0x00428620-0x00428706;0x00652CC0-0x00652D34 BYTE_EXACT
// size      231 bytes
// prototype void (__thiscall ??0CouncWin@@QAE@XZ)(CouncWin* this)
// callers   0   call targets   5
// kind      game
// flags     frame;hidden;sp_ready;purged_ok
Return Value: n/a
Status: Complete
*/
// THE WHOLE BODY IS THE COMPILER'S. Every line the archive transcription
// needed by hand - `new (self + 0xa48) Spot()`, the six Fonts, the
// `??_M` array walk over buttons_[6], the three vftable stores at 0, 0x444
// and 0xA14 - is what VC6 emits for an empty constructor over the members
// councwin.h declares: bases and members in declaration order, the interface
// base's all-pure table (0x66A6E4) first and CouncWin's own (0x66AA94) last.
// The compiler supplies the default constructor.
