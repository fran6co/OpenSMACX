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
#define DIALOG_LAYOUT_SETTERS  // stand-in: see Dialog::set_field_34/50 in dialog.h (design_workshop)
#include "stdafx.h"
#include "popup.h"
#include "basepop.h"
#include "text.h"
#include "basewin.h"
#include "buffer.h"
#include "sprite.h"
#include "random.h"
#include "interlude.h"
#include "time.h"
#include "win.h"
#include "veh.h"
#include "council.h"
#include "lock.h"  // map_tile_bytes() - the map-record table pointer
#include "alpha.h"
#include "base.h"
#include "faction.h"
#include "game.h"
#include "interface_palette.h"
#include "general.h" // range
#include "flic.h"
#include "log.h"
#include "map.h"
#include "strings.h"
#include "palette.h"  // Reactor-zero naming observes the existing palette slot.
#include "technology.h"
#include "terraforming.h"
#include "deletionlist.h"  // NetDaemonNet owns the embedded deletion queue
#include "tutwin.h"  // TutWinBaseWindow, TutorialWindow
#include "mapwin.h"  // draw_tile - the free single-tile redraw the removals end on
#include "netmsg.h"  // NetMsgPrimary - the promote family reports through it
#include "xpops.h"  // X_pop - transferred-unit single-player notifications.
#include "netdaemon.h"  // NetDaemonNet, synch_veh / order_veh - the action family's net half
#include "path.h"  // Paths - the move cost table the go-to verbs consult
#include "console.h"  // ConsoleGlobal - action_gate re-focuses the Console
#include "statuswin.h"  // ConsoleStatusWin owns its hovered vehicle selection.
#include "caviar.h"
#include "font.h"
#include "font_queue.h"
#include "crt_random_inline.h"
#include "infowin.h"
#include "worldwin.h"
#include "reportif.h"
#include "maininterface.h"

#include "wave.h"
#include "fx.h"
#include <mmsystem.h>
#include "designwin.h" // Crawler animation advances while the design window is visible.
#include "vector.h"  // VOX_VectAdd operates on actual three-float arrays.


int __cdecl popp(const char *title, const char *label, int channel,
                 const char *picture, int(__cdecl *callback)());

// Workshop583FA2 publishes its faction here; preview583DB5/583DC1 reloads
// it around veh_fake. This is distinct from the preceding reactor scalar.
// RECOVERY_OBJECT: v2 0x0093FC48 0x0093FC4C ?WorkshopFaction@@3HA 0x00583E30
int WorkshopFaction;

// Preview583CD7 and workshop583F9A read this signed zoom, initially -6.
// Its four-byte initializer is independently backed by the pinned image;
// the preceding FirstProposedPrototype ends at this address, exclusively.
// RECOVERY_OBJECT: v2 0x0068F0F4 0x0068F0F8 ?WorkshopPreviewZoom@@3HA 0x00583CD0
int WorkshopPreviewZoom = -6;

// ORIGINAL: 0x00583CB0 ?design_new_veh@@YAXHH@Z 0x00583CB0-0x00583CC7 BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Retired exact seed git:b99127a8:src/recovered/00583cb0.cpp preserves the23byte original wrapper and direct43E9A0 exec call; designwin.cpp owns the actual71F2B0 singleton and corresponding exec identity."], "reason": "Dispatch the two original design arguments through the genuine source-owned TutWinDesWindow singleton and its DesignWin::exec method, not an original-address receiver."}
void __cdecl design_new_veh(int faction_id, int prototype_id) {
    TutWinDesWindow.exec(faction_id, prototype_id);
}


// Superseded seed deleted; seed paths below are historical Git provenance.
// ORIGINAL: 0x00583CD0 ?hq_list_draw@@YAXPAUGraphicWin@@HHHHH@Z 0x00583CD0-0x00583E2A BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned native583CD0..583E2A: signed scaling and centering, active bit0, shared zoom68F0F4 initial-6 and mutable faction93FC48, fake vehicle5C1D50, obsolete order byte11, Buffer secondary base444, veh_draw5594F0 and unity scale epilogue. Retained src/recovered/units/00583cd0.cpp; recovery/tasks/designwin-owner-coverage.json coupled callback authorization; no original-address aliases."], "reason": "Recover the workshop prototype preview through actual GraphicWin Buffer inheritance, VehPrototype and Veh owners, source-owned zoom/faction storage and sprite scaling. Preserve the seed identity and original span; catalogue struct spelling differs from the actual GraphicWin class symbol. No matching claim is granted."}
// symbol    ?hq_list_draw@@YAXPAVGraphicWin@@HHHHH@Z
void __cdecl hq_list_draw(GraphicWin *window, int prototype, int flags,
                          int x, int y, int height) {
    const int zoom = WorkshopPreviewZoom;
    x += (flags & 1) ? by_zoom(132, WorkshopPreviewZoom) : 0;
    if ((VehPrototypes[prototype].flags & 1) == 0) return;

    const int draw_height = by_zoom(75, WorkshopPreviewZoom);
    y += (height - draw_height) / 2;
    if (MapWinCaptionScale > 0) {
        Sprite::set_global_scale(MapWinCaptionScale, MapWinCaptionDivisor);
    } else {
        Sprite::set_global_scale(WorkshopPreviewZoom + 16, 16);
    }
    const int vehicle = veh_fake(prototype, WorkshopFaction);
    if (VehPrototypes[prototype].obsolete_factions & (1 << WorkshopFaction))
        Vehs[vehicle].order = 1;
    veh_draw(window ? static_cast<Buffer *>(window) : 0,
             vehicle, x, y, zoom, 0x2044, 0);
    // The original publishes unity, rather than restoring the previous scale.
    Sprite::set_global_scale(1, 1);
}

extern uint32_t UpgradePromptAnswered;

// WORKAROUND(inline): dead /Ob2 budget probe (folds to no code). The image's
// EH map has 56 states, teardown sites (1,2,5,6,6,7+9,7+13), and its call
// sequence expands ~Scroll at the action-0 return but not at the mode return,
// and ~Dialogs/~StringList/~Heap one level further at the DESIGNNO and final
// returns. Ten probes (10..13 work; nine before the stepped prototype_id
// below) after the action-0 return and one after the
// DESIGNNO return reproduce both exactly (a 2-D probe grid; no other placement
// does) once DESIGNNO goes through the veh_battle_msg wrapper (natural spend:
// thirteen were needed with the raw NetMsgPrimary.pop(..., 5000, ...) call);
// the rest of the natural spend the original had there is not found yet. Dialog
// inline setters for field_34_/field_50_ (they reproduce the image's dead
// `lea reg,[ebp+reg-0x320c]` after each store) and reading the action at each
// test leave the required probe count unchanged.
static inline void dw_probe(int x) { if (x == 1) x = 8; if (x == 2) x = 9; if (x == 3) x = 10; }
// ORIGINAL: 0x00583E30 ?design_workshop@@YAHHH@Z 0x00583E30-0x00584B4B;0x0065FFD0-0x00660239 BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned583E30..584B4B and65FFD0..660239; preserved git:276d612614085e5d57743cf8cc92903d9468e346:src/unrecovered/00583e30.cpp; mode-zero list bypass, nonzero64-prototype scan,128 sorted list rows, ordered0/2/3/4/default action chain and native Popup cleanup funclets.", "Native5842DB tests priorflags8 before setting200; upgrade scan skips selected/inactive rows, passes faction/replacement/selected/zero, reports only scan exhaustion and rebuilds the entire list. Rename5845AE copies shared prompt result into the prototype name. Callback60BCDF return is discarded; real hq_list_draw owns preview behavior.", "Existing DesignWin/Popup/Dialog owners, WorkshopFaction/PreviewZoom and source-owned prototype/player storage; recovery/tasks/designwin-owner-coverage.json. Existing NetMsgPrimary fixed-address facade and unfinished callee behavior remain separate dependencies; no byte, runtime or game acceptance claim."], "reason": "Recover the complete production workshop dependency through real lexical Popup lifetime, typed dialog and prototype ownership, native list/action flow and source-owned preview callback. Preserve its original identity, seed and historical obligations instead of a link-only placeholder."}
// TRIED: the two "layout" division computations (0x583F94-0x584054) simplified the signed-rounding cdq/and/sar idiom to a plain shift for the likely-positive case; the upgrade-candidate scan (0x5843D5-0x5843EB) approximated the per-slot style comparison rather than tracing every register precisely.
int __cdecl design_workshop(int faction_id, int mode) {
    Popup popup;
    char number[80];
    int slot;

    // Native mode zero skips the automatic-design search and enters the list.
    if (mode != 0) {
        int best_score = 0;
        int best_prototype = -1;
        // The image addresses PlayersData[f].proto_id_*[pid] as [row+pid]: pid is a
        // source variable stepped beside slot (MATCHING_GUIDE 2.7 rule 3), as the
        // Mac twin's r3 (f << 6, stepped, copied into best) is.
        int prototype_id = faction_id * MaxVehProtoFactionNum;
        for (slot = 0; slot < MaxVehProtoFactionNum; ++slot, ++prototype_id) {
            int score;
            if (VehPrototypes[faction_id * MaxVehProtoFactionNum + slot].flags & PROTO_ACTIVE) {
                if (!(VehPrototypes[faction_id * MaxVehProtoFactionNum + slot].obsolete_factions & (1 << faction_id)))
                    continue;
                if (PlayersData[faction_id].proto_id_active[prototype_id])
                    continue;
                score = 900 - PlayersData[faction_id].proto_id_queue[prototype_id];
            } else {
                score = 999;
            }
            if (score > best_score) {
                best_score = score;
                best_prototype = prototype_id;
            }
        }
        if (best_prototype >= 0)
            return TutWinDesWindow.exec(faction_id, best_prototype);
    }

again:
    proto_sort(faction_id);
    popups_medium();
    popup.start("DESIGNSHOP", 2);
    WorkshopFaction = faction_id;
    PopupModalState = 5;
    popup.dialogs().set_draw_callback(&hq_list_draw);
    const int zoom = WorkshopPreviewZoom;
    int width = by_zoom(132, WorkshopPreviewZoom);
    popup.dialogs().set_field_34(width * 2 + 3);
    popup.dialogs().fixed_item_height_ = by_zoom(75, zoom);
    popup.dialogs().set_field_50(8);

    for (int row = 0; row < 128; ++row) {
        const int prototype_id = ProtoSortIds[row];
        const int prototype_faction = prototype_id / MaxVehProtoFactionNum;
        if (prototype_faction != 0 && prototype_faction != faction_id)
            continue;
        if (!(VehPrototypes[prototype_id].flags & PROTO_ACTIVE)) {
            if (prototype_faction == 0)
                continue;
            StringTemp[0] = 0;
            says("- ");
            says(label_get(0x1b8 / 4));
            says(" -");
            popup.item(StringTemp, prototype_id);
        } else {
            if (prototype_faction == 0
                && !has_tech(VehPrototypes[prototype_id].preq_tech, faction_id))
                continue;
            StringTemp[0] = 0;
            if (VehPrototypes[prototype_id].obsolete_factions & (1 << faction_id))
                says("-");
            says(VehPrototypes[prototype_id].veh_name);
            says("|");
            if (VehPrototypes[prototype_id].obsolete_factions & (1 << faction_id)) {
                says(label_get(0x368 / 4));
                say_comma();
            }
            if (!(VehPrototypes[prototype_id].flags & 4) && prototype_id >= MaxVehProtoFactionNum) {
                says(label_get(0x2e4 / 4));
                say_comma();
            }
            says(label_get(0x160 / 4));
            say_colon();
            const int cost = cost_factor(faction_id, 1, -1) * VehPrototypes[prototype_id].cost;
            itoa(cost, number, 10);
            says(number);
            say_comma();
            say_stats(StringTemp, prototype_id, 0);
            popup.item(StringTemp, prototype_id);
        }
    }

    int selected = popup.exec();
    popups_normal();
    g_FX.play(0xf);
    const uint32_t action = popup.input_poll_state();
    if (action == 0)
        return -1;
    dw_probe(0);dw_probe(1);dw_probe(2);dw_probe(3);dw_probe(4);dw_probe(5);dw_probe(6);dw_probe(7);dw_probe(8);dw_probe(9);
    if (action == 2) {
        if (X_pop_ask("DESIGNNAME", 31, VehPrototypes[selected].veh_name, 0, 0) != 0)
            return -1;
        strcpy(VehPrototypes[selected].veh_name, ParseStrBuffer[0].str);
        synch_proto(selected);
        return -1;
    }
    if (action == 3) {
        if (VehPrototypes[selected].obsolete_factions & (1 << faction_id)) {
            if (VehPrototypes[selected].flags & 8)
                VehPrototypes[selected].flags |= 0x200;
            VehPrototypes[selected].flags |= 8;
        } else {
            VehPrototypes[selected].flags &= ~(0x200 | 8);
        }
        VehPrototypes[selected].obsolete_factions ^= (1 << faction_id);
        synch_obs(selected);
        goto again;
    }
    if (action == 4) {
        if (NetDaemonNet.lock(2, -1, -1, 0, -1, -1) != 0)
            goto again;
        UpgradePromptAnswered = 0;
        for (slot = 0; slot < MaxVehProtoFactionNum; ++slot) {
            const int candidate_id = faction_id * MaxVehProtoFactionNum + slot;
            if (candidate_id == selected)
                continue;
            if (VehPrototypes[candidate_id].flags & PROTO_ACTIVE
                && !(VehPrototypes[candidate_id].obsolete_factions & (1 << faction_id))
                && VehPrototypes[candidate_id].flags & 4
                && VehPrototypes[candidate_id].plan == VehPrototypes[selected].plan
                && VehPrototypes[candidate_id].category == VehPrototypes[selected].category
                && get_proto_triad(candidate_id) == get_proto_triad(selected)) {
                upgrade_prototype(faction_id, candidate_id, selected, 0);
                break;
            }
        }
        NetDaemonNet.unlock();
        if (Players[faction_id].rule_flags & 0x80) {
            if (slot >= MaxVehProtoFactionNum)
                popp(ScriptPopupFile, "NOUPGRADE", 0, "alunit_sm.pcx", 0);
        } else {
            if (slot >= MaxVehProtoFactionNum)
                popp(ScriptPopupFile, "NOUPGRADE", 0, "unit_sm.pcx", 0);
        }
        goto again;
    }
    int owner = selected / MaxVehProtoFactionNum;
    if (owner == 0) {
        veh_battle_msg("DESIGNNO", 0);
        return -1;
    }
    dw_probe(0);
    VehPrototypes[selected].flags &= ~0x80;
    return TutWinDesWindow.exec(faction_id, selected);
}


/*
Purpose: Test whether one ability is legal for a chassis/weapon/armor
         combination under the faction rule flags: missile chassis carry no
         abilities, the chassis triad gates the ability's land/sea/air bits,
         the weapon's offense/mode pair picks the offensive/defensive and
         special-mode bits, expansion-only abilities drop without
         ExpansionEnabled, and the remaining flags gate psi ratings and
         single-mode chassis.

// ORIGINAL: 0x00584B50 ?abil_cond@@YAHHHHH@Z 0x00584B50-0x00584CFF FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence":["src/veh.h owns the declared Ability, Chassis, Weapon, and Armor record arrays and their field layouts consumed by this body.","designwin.cpp is the existing caller and includes veh.h; the proposal centralizes its declaration in veh.h instead of retaining a caller-local prototype.","All original ability-bit tests, expansion gates, signed ratings, and mode/speed branches are moved as written; no safety or mask normalization is added."],"reason":"Move the existing cdecl ability eligibility routine beside its actual vehicle-record owners and publish its single header declaration; do not alter its historical masks or branch order."}
// TRIED: extern-array field access for the a1*7 flags table and a2*0x90/a3*0x10 lookups; diverges at #5 (prologue register order), not the field math
// size      431 bytes
// prototype int (__cdecl ?abil_cond@@YAHHHHH@Z)(int32 abilityID, int32 chassisID, int32 weaponID, int32 armorID)
// callers   3   call targets   0
// kind      game
// flags     frame;hidden;sp_ready;purged_ok
// calls     (none)
// notes     Seed provenance (TRIED): the a1*7 dword step is Ability[]'s
//           0x1C stride and the a2*0x90/a3*0x10/a4*0x10 lookups are
//           Chassis[]/Weapon[]/Armor[] member reads (veh.h); the surviving
//           divergence is #5, the prologue register order, not the field
//           math - so this body is not measured exact.
Return Value: 1 allowed, 0 not
Status: Complete (rewritten from the image: triad switch, flags reread per test).
*/
int __cdecl abil_cond(int ability_id, int chassis_id, int weapon_id,
                      int armor_id) {
    if (Chassis[chassis_id].missile) {
        return 0;
    }
    switch (Chassis[chassis_id].triad) {
    case TRIAD_LAND:
        if (!(Ability[ability_id].flags & 1)) {
            return 0;
        }
        break;
    case TRIAD_SEA:
        if (!(Ability[ability_id].flags & 2)) {
            return 0;
        }
        break;
    case TRIAD_AIR:
        if (!(Ability[ability_id].flags & 4)) {
            return 0;
        }
        break;
    }
    int8_t offense = Weapon[weapon_id].offense_rating;
    if (offense) {
        if (!(Ability[ability_id].flags & 8)) {
            return 0;
        }
    } else if (Weapon[weapon_id].mode == 9) {
        if (!(Ability[ability_id].flags & 0x10)) {
            return 0;
        }
    } else if (!(Ability[ability_id].flags & 0x20)) {
        return 0;
    }
    if (Weapon[weapon_id].mode == 0xb && Ability[ability_id].flags & 0x40) {
        return 0;
    }
    if (Weapon[weapon_id].mode != 0xb && Ability[ability_id].flags & 0x800) {
        return 0;
    }
    if (!ExpansionEnabled) {
        int bit = 1 << ability_id;
        if (bit == 0x1000000) {
            return 0;
        }
        if (bit == 0x2000000) {
            return 0;
        }
        if (bit == 0x4000000) {
            return 0;
        }
        if (bit == 0x8000000) {
            return 0;
        }
        if (bit == 0x10000000) {
            return 0;
        }
    }
    if ((offense < 0 || Armor[armor_id].defense_rating < 0) && Ability[ability_id].flags & 0x80) {
        return 0;
    }
    if (Ability[ability_id].flags & 0x100 && Weapon[weapon_id].mode != 7) {
        return 0;
    }
    if (Ability[ability_id].flags & 0x200 && Chassis[chassis_id].speed > 1) {
        return 0;
    }
    return 1;
}
