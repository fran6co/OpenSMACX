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
#include "popup.h"
#include "base.h"
#include "planwin.h"
#include "council.h"
#include "alpha.h"
#include "faction.h"
#include "game.h"
#include "log.h"
#include "map.h"
#include "text.h"
#include "technology.h"
#include "veh.h"
#include "console.h"
#include "datalink.h"
#include "netdaemon.h"
#include "xpops.h"
#include "buffer.h"
#include "font.h"
#include "font_queue.h"
#include "infowin.h"
#include "maininterface.h"
#include "mapwin.h"
#include "general.h"
#include "netmsg.h"
#include "replaywin.h"
#include "messagewin.h"
#include "tutwin.h"
#include "path.h"
#include "terraforming.h"
#include "interlude.h"
#include "worldwin.h"
#include "crt_random_inline.h"

// base_claimed and base_build were one original unit after base.cpp:
// base_build calls base_compute, is_coast, worm_mod, cost_factor and
// base_lose_minerals out of line where base.cpp expands them, the
// header-inline copies only it calls follow it (0x500120..0x5002F0), and
// has_project's copy closes base.cpp's run at 0x4F80D0. The file name
// is inferred from its content, not a historical filename.

/*
 * THE FOUR BASE-SITE CLAIM POINTS the AI records for a base it is founding.
 * BaseSiteClaimX[k] / BaseSiteClaimY[k] hold the x,y of the kth site
 * base_build() picked for the base - Y starts at 999999, meaning "none yet".
 * base_reset (0x004E5FE0) fills them with the base's state bits
 * BSTATE_UNK_1000000 / _2000000 / _4000000 / _8000000 set one at a time, and
 * base_claimed (0x004F8110) tests a tile against them.
 */
// RECOVERY_OBJECT: v1 0x0090EA44 ?BaseSiteClaimX@@3PAHA
int BaseSiteClaimX[4];  // 0x0090EA44
// RECOVERY_OBJECT: v1 0x0090EA54 ?BaseSiteClaimY@@3PAHA
int BaseSiteClaimY[4];  // 0x0090EA54

// ORIGINAL: 0x004F8110 ?base_claimed@@YAHHHHHHH@Z 0x004F8110-0x004F8195 FILE BYTE_EXACT
// LEVER: the scaffold's eight carried bindings are two four-int runs - the
//        base-site claim points base_reset writes and this function tests - so
//        they became the arrays BaseSiteClaimX[4] / BaseSiteClaimY[4] rather
//        than eight address-named scalars.
// LEVER: the six `aN` parameters are the tile and its four site-freedom flags;
//        naming them cleared the last scaffold names this body carried.
// size      133 bytes
// prototype int (__cdecl ?base_claimed@@YAHHHHHHH@Z)(int x, int y, int site1_free, int site2_free, int site3_free, int site4_free)
// callers   1   call targets   0
// kind      game
// flags     frame;hidden;sp_ready;purged_ok
// calls     (none)
// Purpose: Is this tile one of the four sites the AI has claimed for a base?
//          A site counts only while its flag is still clear and only at or
//          below the recorded y - the AI claims southward from the site.
// Status:  transcription homed from src/unrecovered/004f8110.cpp

int __cdecl base_claimed(int x, int y, int site1_free, int site2_free,
                         int site3_free, int site4_free) {
    if (site1_free == 0 && x == BaseSiteClaimX[0] && y >= BaseSiteClaimY[0]) {
        return 1;
    }
    if (site2_free == 0 && x == BaseSiteClaimX[1] && y >= BaseSiteClaimY[1]) {
        return 1;
    }
    if (site3_free == 0 && x == BaseSiteClaimX[2] && y >= BaseSiteClaimY[2]) {
        return 1;
    }
    if (site4_free == 0 && x == BaseSiteClaimX[3] && y >= BaseSiteClaimY[3]) {
        return 1;
    }
    return 0;
}


// Complete base_build was moved here from its retired seed:
// src/unrecovered/004f81a0.cpp. Its original findings remain below.
// The independent base_change seed remains retained at
// src/recovered/units/004e5a60.cpp.
// ORIGINAL: 0x004F81A0 ?base_build@@YAHHPAH00@Z 0x004F81A0-0x004FFFB8
// RECOVERY_BINDING: v1 {"evidence": ["source:src/unrecovered/004f81a0.cpp", "source:src/base.cpp:base_reset", "source:src/unrecovered/004f81a0.cpp: complete original identity/span and historical seed findings preserved", "Pinned image 01901cbf7196b0c5d0df9540a029520f5df8fd9a6b343deef8b5663872805fcf; original32280-byte span and68-selector/36-target facility dispatcher", "build/recovery/base-build-owner-resume-oct6/review-receipt-oct6.md: bounded independent review, not exhaustive or native acceptance", "recovery/tests/test_base_build_owner.py: actual-source bounded host/damage controls", "BaseSecretProject true64-word storage; historical scalar-member bindings remain unresolved primitive-array accessor interpretations"], "reason": "Recover complete build selection through real Base, faction, map, prototype, facility and project owners, preserving original unchecked indexes, arithmetic, lifecycle and output contracts. Prior source decision retained as history: Explicitly unfinished Base-owned dependency required to link the recovered base_reset caller; full 72-arm build-selection behavior remains in its seed"}
// TRIED: mismatch #3 (call vs test) - this is the largest function in the batch (32280 bytes, a 72-entry switch reached via the jump table at 0x4FA56E documented in the brief, one arm per buildable unit/facility/project id) preceded by ~0x360 bytes of reactor/rules-bit eligibility computation and several 0x200/0x36-int array-zeroing blocks. Only the entry parameter normalization (a1<0 fold) plus set_base()/base_compute(1) are transcribed; the switch and its scoring tables are not modelled - the body returns the same -1/"no candidate" sentinel the original's accumulator starts in, rather than fabricate any of the 72 per-item eligibility rules.
int __cdecl base_build(int base_id, int *out_secondary, int *out_tertiary, int *out_score) {
    // Short-lived roles with their own (light) variables; one l_XX name per role
    // packs the slots differently (frame packing, MATCHING_GUIDE 3.3).
    // The prototype scan shares [ebp-0xb4] with the earlier census in the image.
    // The planet buster flag and the count of
    // bases building the same item are variables of their own that share l_44's
    // [ebp-0x44] home in the original.
    int unit_triad, facility_id;  // Both use [ebp-0x20] in the image.
    int tally, skip_governor_check;
    // One image home (rolesplit 2026-11-26): the facilities' governor priority
    // mask (was l_24) and the project rival-faction loop.
    // PARKED (w4 r73-74): the slot replay wants need +4 counts. The image emits
    // 12 immediate stores and one read (0x4FF0BC); the Mac twin's r20 shows the
    // same, and `need |= bit` folds before VC6 counts. Source not found.
    int need;
    Map *map_square;
    int surplus_count;  // the command-center count (was an l_9c web); the mineral surplus is its own local (mineral_surplus) in base_id's parameter home
    int a_1f6c[512];
    int a_176c[512];
    int a_f6c[512];
    int a_76c[54];
    int a_694[64];
    int a_594[54];
    int a_4bc[54];
    int a_3e4[8];
    int a_3c4[54];
    int a_2ec[54];
    int a_1ec[3];
    int a_1dc[3];
    int a_130[3];
    int a_114[3];
    int l_164;
    int l_15c;
    int l_158;
    int l_154;
    int l_150;      // own variable, not l_b4: the l_14 loop's l_b4 scan reaches its L1246 read through the back edge
    int l_14c;
    int l_148;
    int l_144;
    int l_140;
    int l_13c;
    int l_138;
    int l_134;
    int l_124;
    int l_120;
    int l_11c;
    int l_118;
    int skip_projects;
    int l_104;
    int l_100;
    int l_fc;
    int l_f8;
    int l_f4;
    int l_f0;
    int l_ec;
    int l_e8;
    int l_e4;
    int l_e0;
    int l_dc;
    int l_d4;
    int l_d0;
    int l_cc;
    int defense_limit;
    int l_c4;
    int score;  // one image home (rolesplit 2026-11-26; slot membership, r109d): the production score (was l_18) and the recycling-tanks group's need before range(.., 1, 4) (was need)
    int l_c0;
    int l_bc;
    int mineral_cost;
    int preserve_count;  // Centauri Preserve count (never read; the Mac drops the increment at 0x1F79FC); shares l_bc's [ebp-0xbc] home
    int air_strength;
    uint16_t rflags;
    int l_b4;
    int l_b0;
    int aerospace_count;
    int l_a8;
    int l_a4;
    int l_a0;
    // Own variables, not l_a0 webs: the image's operand order at 0x4FC551
    // (`stolen_data_total + mind_control_total`, the mind-control sum is the
    // destination) and 0x4FC881 (best_weapon is the destination) needs symbols
    // numbered at their own first mentions (L1793, L1970), after stolen_data_total.
    int mind_control_total;
    int best_weapon;
    // best_weapon also holds the facility value from L2491 (999, then each arm's value, read at
    // L3167): a shared early local. The image multiplies value first at 0x4FEFC3 (`mov eax,esi`;
    // `imul eax,w`), so the value is numbered before w; a value first mentioned at L2491 is
    // numbered after w and sorts second.
    // Own variable, not an l_68 web: the image's L2344 test reads it from
    // [ebp-0x68] (0x4FD5D9), the home this symbol gets, not the merged l_68's.
    int faction_veh_count;
    // Four locals the packer puts in one home, [ebp-0x9c] (slotmodel: the slot is opened by unit_weight,
    // count 3, last reference at the unit loop; merged as one variable it opens at count 10 and the
    // vendetta-flag temp packs elsewhere).
    int l_9c_L870;      // human flag
    int base_x;         // optional base x for the radius scan
    int unit_weight;    // best unit weight
    int project_weight; // best project weight; never initialized (see BUG at the radius scan)
    int l_98;
    int nearby_enemy_units;
    int l_90;
    int l_8c;
    int l_88;
    int l_84;
    int project_in_production;
    int l_80;
    int l_7c;
    int l_74;
    int l_70;
    int l_6c;
    int specialist_count;  // the base's non-automatic specialists (L2490): its own local (Mac r19 at 0x1FD7C8; the l_6c flag has the Mac home 0x22DC)
    int l_68;
    int l_64;
    int l_60;
    int l_5c;
    int rival_faction;
    int l_58;
    int l_54;
    int stand_down_threshold;
    int l_54c;  // highest orbital defense of the others (L1418..L1434). Its own variable: the Mac's base x (0x23b4) has one store, so x and this max are two roles; VC6 packs both into [ebp-0x54]
    int l_50;
    int l_4c;
    int l_48;  // air unit counts
    int proto_abilities;  // the other active prototypes' ability flags (L1965..L1986, never read); shares l_48's [ebp-0x48] home
    int l_44;
    int same_item_count;  // bases building the current item (never read; the Mac drops it)
    int buster_halved;    // the planet buster arm: a target faction halved the weight already
    int formers_in_region, stolen_data_total;
    int l_40;
    int l_3c;
    int l_38;
    int l_30;
    int l_2c;
    int l_28;
    int l_1c;
    int l_14;
    int l_10;
    int l_c;
    int l_8;
    int i, j; int scan;  // region/faction scan index (was an i web)
    int plan;
    uint32_t gov;
    int scan_x, scan_y;
    int pact_partner;
    int social_morale;
    int w, expanding, weight, bonus;  // w: the unit weight, then the facility weight scale (was l_34)
    // The region-quiet flag, then the remaining convoy allowance: its own variable (the flag loads at
    // 0x4F9E8F/0x4F9FD3 and the [ebp-0x4C]/[ebp-0x50] order need it out of w); VC6 packs it into w's [ebp-0x34].
    int quiet_or_convoys;
    // Separate lifetimes. VC6 can share their stack slot with the air counts [ebp-0x48].
    uint32_t base_state;
    int project_count;
    // ---- chunk 0: 0x4F81A0-0x4F9C43 ----
    // Negative base ids select the base without the governor's priorities.
    if (base_id < 0) {
        skip_projects = 1;
        base_id = (base_id + 1 >= 0) ? base_id + 1 : -1 - base_id;
    } else {
        skip_projects = 0;
    }
    set_base(base_id);
    base_compute(1);
    l_54 = Bases[base_id].x;
    l_8c = Bases[base_id].y;
    l_8 = Bases[base_id].faction_id_current;
    map_square = &MapTiles[(l_54 >> 1) + l_8c * MapLongitude];
    l_38 = (map_square->climate & ~0x1F) < ALT_BIT_SHORE_LINE;
    l_10 = map_square->region;
    l_c = PlayersData[l_8].region_base_plan[l_10];
    l_100 = best_reactor(l_8);
    l_1c = 1 << l_8;

    // AI priorities, or the governor's priorities for a human base under governor control.
    if ((GameDataStateStorage.fields_.lock_masks_.human_mask_ & l_1c)
        && ((gov = BaseCurrent->governor) & 0x80000000)) {
        if (!(gov & 0xF200000) && BaseIDCurrentSelected >= 8) {
            if (PlayersData[l_8].region_base_plan[l_10] <= 2) {
                gov |= 0x8000000;
            }
            if (PlayersData[l_8].region_base_plan[l_10] == 8) {
                gov |= 0x1000000;
            }
            if (PlayersData[l_8].region_base_plan[l_10] == 7) {
                gov |= 0x2000000;
            }
            gov |= 0x1000000 << (BaseIDCurrentSelected & 3);
        }
        l_a4 = (gov & 0x1000000) ? 1 : 0;
        l_58 = (gov & 0x2000000) ? 1 : 0;
        l_98 = (gov & 0x4000000) ? 1 : 0;
        l_60 = (gov & 0x8000000) ? 1 : 0;
        if (l_60) {
            l_7c = 1;
        } else if (l_a4) {
            l_7c = 0;
        } else if (!l_58 && !l_98) {
            l_7c = PlayersData[l_8].ai_fight;
        } else {
            l_7c = -1;
        }
        l_64 = l_a4;
        l_3c = l_58;
        l_40 = l_98;
        l_30 = l_60;
        if (l_a4 && l_58 && l_98 && l_60) {
            l_64 = l_3c = l_40 = l_30 = 0;
        }
    } else {
        l_a4 = PlayersData[l_8].ai_growth;
        l_58 = PlayersData[l_8].ai_tech;
        l_98 = PlayersData[l_8].ai_wealth;
        l_60 = PlayersData[l_8].ai_power;
        l_7c = PlayersData[l_8].ai_fight;
        l_64 = l_3c = l_40 = l_30 = 0;
    }
    l_fc = 0;
    for (scan = 0; scan < 128; scan++) {
        if (PlayersData[l_8].region_total_bases[scan]) {
            l_fc++;
        }
    }
    for (int z_a_f6c = 0; z_a_f6c < 512; z_a_f6c++) {
        a_f6c[z_a_f6c] = 0;
    }
    for (int z_a_1f6c = 0; z_a_1f6c < 512; z_a_1f6c++) {
        a_1f6c[z_a_1f6c] = 0;
    }
    for (int z_a_176c = 0; z_a_176c < 512; z_a_176c++) {
        a_176c[z_a_176c] = 0;
    }
    for (int triad_index = 0; triad_index < 3; triad_index++) {
        a_1dc[triad_index] = 0;
    }
    for (int plan_triad = 0; plan_triad < 54; plan_triad++) {
        a_594[plan_triad] = 0;
        a_2ec[plan_triad] = 0;
        a_4bc[plan_triad] = 0;
    }
    for (int z_a_3c4 = 0; z_a_3c4 < 54; z_a_3c4++) {
        a_3c4[z_a_3c4] = 0;
    }
    for (int z_a_76c = 0; z_a_76c < 54; z_a_76c++) {
        a_76c[z_a_76c] = 0;
    }
    l_14c = 0;
    l_134 = 0;
    l_11c = 0;
    int temple_count = 0;  // Shares the later vehicle tally slot at [ebp-0xe4].
    preserve_count = 0;
    l_118 = 0;
    aerospace_count = 0;
    l_ec = 0;
    l_104 = 0;
    l_124 = has_fac_built(FAC_SKUNKWORKS);
    l_a0 = 0;
    l_120 = 0;
    same_item_count = 0;
    l_dc = 0;
    l_d4 = 0;
    l_158 = 0;
    l_144 = 0;
    l_b4 = 0;
    l_68 = 0;
    l_154 = 0;
    l_a8 = 0;
    l_cc = 0;
    l_140 = 0;
    // One boolean store (Mac 0x1F696C `li r0,1; cmpwi r21,0; beq; cmpwi r21,2; beq; li r0,0`);
    // VC6 emits it as `mov [l_70],0` / `mov [l_70],1` with one shared 1-store (0x4F8537/0x4F8543).
    l_70 = !l_c || l_c == 2;

    // Pact partner (a human one preferred).
    pact_partner = -1;
    for (scan = 1; scan < 8; scan++) {
        if (l_8 != scan && (PlayersData[l_8].diplo_treaties[scan] & 1)
            && ((GameDataStateStorage.fields_.lock_masks_.human_mask_ & (1 << scan)) || pact_partner < 0)) {
            pact_partner = scan;
        }
    }

    // Vendettas: threat, enemies in this region / elsewhere, bases seen by enemies.
    l_13c = -1;
    l_f8 = -1;
    l_f4 = 0;
    for (scan = 1; scan < 8; scan++) {
        if (l_8 == scan) {
            continue;
        }
        base_id = PlayersData[l_8].diplo_treaties[scan];  // param slot reused: treaty flags
        if ((base_id & DTREATY_VENDETTA) || ((GameDataStateStorage.fields_.lock_masks_.human_mask_ & (1 << scan)) && (base_id & 8) && !(base_id & 1))) {
            for (j = 0; j < GameDataStateStorage.fields_.base_current_count_; j++) {
                if (Bases[j].faction_id_current == l_8
                    && (Bases[j].faction_id_current == scan || (Bases[j].visibility & (1 << scan)))) {
                    l_f4 = 1;
                    break;
                }
            }
        }
        // The visibility paths rejoin at 0x4F8669. The original reloads the full flag here.
        if (!(base_id & DTREATY_VENDETTA)) {
            continue;
        }
        if (l_c == 7) {
            l_cc = 1;
        }
        if ((pact_partner >= 0 && (PlayersData[pact_partner].diplo_treaties[scan] & 0x10))
            || ((GameDataStateStorage.fields_.lock_masks_.human_mask_ & (1 << scan)) && (GameDataStateStorage.fields_.game_rules_ & 0x40))
            || ((base_id & 0x20) && PlayersData[scan].diff_level >= 3)
            || (base_id & 0x40)
            || (PlayersData[scan].ranking > PlayersData[l_8].ranking && l_7c >= 0)) {
            if (l_c == 7) {
                l_70 = 1;
            }
            if (!PlayersData[scan].region_total_bases[l_10]) {
                if (l_c == 7) {
                    l_f8 = scan;
                }
            } else {
                l_13c = scan;
            }
        }
    }
    if (l_c == 7 && l_cc && (GameDataStateStorage.fields_.game_state_ & 0x200)) {
        l_70 = 2;
    }

    // Attack target in this region (2: this base's own square).
    l_138 = 0;
    if (PlayersData[l_8].x_target >= 0) {
        if (region_at(PlayersData[l_8].x_target, PlayersData[l_8].y_target) == l_10) {
            l_138 = 1;
        }
        if (l_54 == PlayersData[l_8].x_target && l_8c == PlayersData[l_8].y_target) {
            l_138 = 2;
        }
    }

    // Colony sites in this region not claimed by another faction.
    l_150 = 0;
    for (scan = 0; scan < 25; scan++) {
        if (PlayersData[l_8].sites[scan].type == 3 && PlayersData[l_8].sites[scan].priority > 0
            && region_at(PlayersData[l_8].sites[scan].x, PlayersData[l_8].sites[scan].y) == l_10) {
            int owner = whose_territory(l_8, PlayersData[l_8].sites[scan].x,
                                        PlayersData[l_8].sites[scan].y, NULL, 0);
            if (owner < 0 || owner == l_8) {
                l_150++;
            }
        }
    }

    // Need for psych facilities.
    l_74 = 0;
    if (BaseCurrent->drone_total) {
        if (BaseCurrent->drone_total >= BaseCurrent->talent_total) {
            l_74 = 1;
        }
        if (!(GameDataStateStorage.fields_.lock_masks_.human_mask_ & l_1c)
            || BaseCurrent->minerals_accumulated <= Rules.retool_exemption) {
            if ((BaseCurrent->state & 2)
                || (l_74 && BaseCurrent->specialist_total - BaseCurrent->specialist_auto_count > 1)) {
                l_74++;
            }
        }
    }
    // A short-lived local: the image keeps it in base_id's dead parameter home
    // ([ebp+8], stored 0x4F88C0, reloaded 0x4F899F for the specialist test).
    base_id = BaseCurrent->surplus[RSC_MINERALS];
    l_e0 = BaseCurrent->intake_2[RSC_MINERALS] + base_id * 2;
    l_b0 = out_score
        ? (BaseCurrent->production_id_last <= -70
           && BaseCurrent->minerals_accumulated > Rules.retool_exemption)
        : (BaseCurrent->queue_production_id[0] <= -70);

    // Secret projects: those of this base, and of the faction per group of eight.
    l_148 = 0;
    for (int z_a_3e4 = 0; z_a_3e4 < 8; z_a_3e4++) {
        a_3e4[z_a_3e4] = 0;
    }
    // a_694 is cleared inside the census loop: VC6 distributes the store into
    // the rep stosd at 0x004F891D, and the second i-indexed array keeps the
    // census on `[esi*4+project_base]` with i in esi and BaseIDCurrentSelected
    // hoisted into edi (a separate clearing loop lets VC6 strength-reduce
    // project_base[i] into a pointer that takes edi's place; MATCHING_GUIDE 2.7).
    for (int project_id = 0; project_id < 64; project_id++) {
        a_694[project_id] = 0;
        if (GameDataStateStorage.fields_.secret_project_[project_id] == BaseIDCurrentSelected) {
            l_148++;
        }
        if (has_project(project_id, l_8)) {
            a_3e4[project_id / 8]++;
        }
    }
    if (l_b0 && BaseCurrent->surplus[RSC_NUTRIENTS] > 0 && base_id > 0
        && BaseCurrent->specialist_total - BaseCurrent->specialist_auto_count
               <= BaseCurrent->population_size / 4 + 1) {
        l_74 = 1;
    }

    // All bases: targets, production, facilities, distances and garrisons.
    l_15c = 24;
    l_6c = 0;
    l_164 = 24;
    l_d0 = 0;
    surplus_count = 0;
    // The support count spans the base census (0x4F89F9, 0x4F945F, 0x4F9473).
    // Only the per-base assigned_defenders count resets at each base.
    int support_count = 0;
    int max_population = 0;
    for (base_id = 0; base_id < GameDataStateStorage.fields_.base_current_count_; base_id++) {
        // param slot reused: base loop index
        int owner = Bases[base_id].faction_id_current;
        if (l_8 != owner) {
            if (PlayersData[l_8].base_id_atk_target == base_id
                && (PlayersData[l_8].diplo_treaties[owner] & 0x10)) {
                if (region_at(Bases[base_id].x, Bases[base_id].y) == l_10) {
                    l_104 |= 2;
                } else if (l_c == 7) {
                    l_104 |= 1;
                }
            }
            if (Bases[base_id].queue_production_id[0] == -FAC_ASCENT_TO_TRANSCENDENCE) {
                l_68++;
                if (GameDataStateStorage.fields_.lock_masks_.human_mask_ & (1 << owner)) {
                    l_154++;
                }
            }
            if (Bases[base_id].queue_production_id[0] == BaseCurrent->queue_production_id[0]) {
                same_item_count++;
            }
            if (Bases[base_id].queue_production_id[0] <= -70) {
                a_694[-Bases[base_id].queue_production_id[0] - 70] |= 1 << owner;
            }
            if ((GameDataStateStorage.fields_.lock_masks_.human_mask_ & (1 << owner)) && Bases[base_id].faction_id_former == l_8
                && region_at(Bases[base_id].x, Bases[base_id].y) == l_10
                && !(PlayersData[l_8].diplo_treaties[owner] & 1)) {
                l_a0++;
                if (l_a0 > 1 - l_7c) {
                    l_70 = 1;
                }
            }
            continue;
        }
        if (Bases[base_id].population_size > max_population) {
            max_population = Bases[base_id].population_size;
        }
        if (is_ocean(Bases[base_id].x, Bases[base_id].y)) {
            l_a8++;
        }
        int dist = vector_dist(l_54, l_8c, Bases[base_id].x, Bases[base_id].y);
        // has_fac(.., 0): the image keeps each inline's materialized is_built store.
        if (has_fac(FAC_NAVAL_YARD, base_id, 0) && dist < l_15c) {
            l_15c = dist;
        }
        if ((has_fac(FAC_AEROSPACE_COMPLEX, base_id, 0)
             || has_project(SP_CLOUDBASE_ACADEMY, Bases[base_id].faction_id_current))
            && dist < l_164) {
            l_164 = dist;
        }
        if (has_fac(FAC_PSI_GATE, base_id, 0)) {
            l_b4++;
        }
        if (has_fac(FAC_PUNISHMENT_SPHERE, base_id, 0)) {
            l_140++;
        }
        if (has_fac(FAC_HEADQUARTERS, base_id, 0)
            || Bases[base_id].queue_production_id[0] == -FAC_HEADQUARTERS) {
            l_14c++;
        }
        if (base_id == BaseIDCurrentSelected) {
            continue;
        }
        if (Bases[base_id].state & 0x100000) {
            l_d0++;
        }
        if (Bases[base_id].population_size > l_144) {
            l_144 = Bases[base_id].population_size;
        }
        if (Bases[base_id].queue_production_id[0] == BaseCurrent->queue_production_id[0]) {
            l_120++;
            if (BaseCurrent->queue_production_id[0] <= -70) {
                if (BaseCurrent->mineral_surplus_final <= 0) {
                    if (Bases[base_id].mineral_surplus_final > 0) {
                        l_dc++;
                    }
                } else if (Bases[base_id].mineral_surplus_final > 0) {
                    // The image indexes Facility before the cost_factor call and
                    // divides for this base first. The negated queue id is a local:
                    // `neg eax; mov edi,eax` before the call (0x4F8E65), so the L610
                    // load stays in eax and BaseCurrent in ecx (r105 nm).
                    int facility = -BaseCurrent->queue_production_id[0];
                    int cost = Facility[facility].cost
                        * cost_factor(BaseCurrent->faction_id_current, 1, -1);
                    Base *current = BaseCurrent;
                    if ((cost - Bases[base_id].minerals_accumulated)
                            / Bases[base_id].mineral_surplus_final
                        < (cost - current->minerals_accumulated)
                              / current->mineral_surplus_final) {
                        l_dc++;
                    }
                }
            }
        }
        // The queue snapshot and later prototype loop share the scaled index at [ebp-0x24]. Keep the snapshot across queue rereads.
        l_14 = Bases[base_id].queue_production_id[0];
        if (l_14 <= -70) {
            a_694[-l_14 - 70] |= l_1c;
        }
        // BUG(original): for facility items (l_14 < 0) plan/triad are read from
        // VehPrototypes[l_14] (before the table) and has_abil(l_14, 0x8000) may be called.
        plan = VehPrototypes[l_14].plan;
        unit_triad = Chassis[VehPrototypes[l_14].chassis_id].triad;
        if (plan == 7
            && (VehPrototypes[l_14].carry_capacity < 2
                || VehPrototypes[l_14].carry_capacity < PlayersData[l_8].naval_census_packed / 0x400000)) {
            plan = 15;
        }
        if (!unit_triad && has_abil(l_14, 0x8000)) {
            plan = 16;
        }
        if (l_14 >= 0) {
            a_3c4[unit_triad + plan * 3] += (VehPrototypes[l_14].reactor_id >= l_100) + 1;
            a_1f6c[l_14]++;
        }
        if (l_10 != region_at(Bases[base_id].x, Bases[base_id].y)) {
            continue;
        }
        if (Bases[base_id].state & 1) {
            l_6c = 1;
        }
        if (Bases[base_id].queue_production_id[0] <= -70) {
            l_d4++;
        }
        if (has_fac(FAC_COMMAND_CENTER, base_id, 0)
            || Bases[base_id].queue_production_id[0] == -FAC_COMMAND_CENTER) {
            l_11c++;
        }
        if (has_fac(FAC_BIOENHANCEMENT_CENTER, base_id, 0)
            || Bases[base_id].queue_production_id[0] == -FAC_BIOENHANCEMENT_CENTER) {
            l_134++;
        }
        if (has_fac(FAC_NAVAL_YARD, base_id, 0)
            || Bases[base_id].queue_production_id[0] == -FAC_NAVAL_YARD) {
            l_118++;
        }
        if (has_fac(FAC_AEROSPACE_COMPLEX, base_id, 0)
            || Bases[base_id].queue_production_id[0] == -FAC_AEROSPACE_COMPLEX) {
            aerospace_count++;
        }
        if (has_fac(FAC_SKUNKWORKS, base_id, 0)
            || Bases[base_id].queue_production_id[0] == -FAC_SKUNKWORKS) {
            l_ec++;
        }
        if (has_fac(FAC_CENTAURI_PRESERVE, base_id, 0)) {
            preserve_count++;
        }
        if (has_fac(FAC_TEMPLE_OF_PLANET, base_id, 0)) {
            temple_count++;  // The original counts temples but never reads this total.
        }
        if (Bases[base_id].queue_production_id[0] >= 0) {
            a_f6c[Bases[base_id].queue_production_id[0]]++;
            a_594[unit_triad + plan * 3] += (VehPrototypes[l_14].reactor_id >= l_100) + 1;
            a_1dc[unit_triad]++;
            if (Bases[base_id].queue_production_id[0] >= 64
                && !(VehPrototypes[Bases[base_id].queue_production_id[0]].flags & 4)) {
                l_158++;
            }
        }
        // Garrison of the region's other bases (when this base has a command center
        // and the other one does not).
        if (!has_fac(FAC_COMMAND_CENTER, BaseIDCurrentSelected, 0)) {
            continue;
        }
        if (has_fac(FAC_COMMAND_CENTER, base_id, 0)) {
            continue;
        }
        int veh = stack_fix(veh_at(Bases[base_id].x, Bases[base_id].y));
        // The per-base garrison need shares l_f0's home ([ebp-0xf0]) with the
        // selected base's garrison need below (roles.py).
        l_f0 = garrison_check(base_id);
        defense_limit = defensive_check(base_id);
        l_5c = stack_check(veh, 11, 0x10000000, 0x10000000, l_8);
        int def;
        int t = stack_check(veh, 2, 2, l_8, -1);
        def = (t < 0 || defense_limit < 0) ? 0 : (t > defense_limit ? defense_limit : t);
        if (def && l_5c) {
            def++;
        }
        if (PlayersData[l_8].region_base_plan[l_10] == 2
            || PlayersData[l_8].region_base_plan[l_10] == 8) {
            def += stack_check(veh, 2, 1, l_8, -1);
        }
        if (PlayersData[l_8].best_armor_value < 2) {
            def += stack_check(veh, 2, 3, -1, -1);
        } else if (!def) {
            def = stack_check(veh, 2, 3, -1, -1) != 0;
        }
        int assigned_defenders = 0;
        for (j = 0; j < GameDataStateStorage.fields_.vehicle_current_count_; j++) {
            if (Vehs[j].faction_id == l_8
                && (VehPrototypes[Vehs[j].proto_id].plan == 2 || (Vehs[j].state & 0x10000000))
                && region_at(Vehs[j].x, Vehs[j].y) == l_10
                && base_who(Vehs[j].x, Vehs[j].y) < 0
                && (Vehs[j].home_base_id == base_id
                    || Vehs[j].home_base_id == BaseIDCurrentSelected)) {
                if (Vehs[j].home_base_id == BaseIDCurrentSelected) {
                    assigned_defenders++;
                    if (assigned_defenders > support_count) {
                        continue;
                    }
                    support_count++;
                }
                def++;
            }
        }
        if (def < l_f0) {
            // The image loads the production item once, before the l_5c test.
            int prod = Bases[base_id].queue_production_id[0];
            if (l_5c || l_f0 == defense_limit) {
                if (prod >= 0 && VehPrototypes[prod].plan == 2 && ++def >= l_f0) {
                    continue;
                }
            } else {
                if (prod >= 0 && VehPrototypes[prod].plan <= 1 && ++def >= l_f0) {
                    continue;
                }
            }
            surplus_count++;
        }
    }
    if (BaseCurrent->state & 1) {
        l_6c = 2;
    }

    // The faction's vehicles per plan/triad: everywhere, homed here, in this region.
    faction_veh_count = 0;
    l_e4 = 0;
    l_e8 = 0;
    for (l_4c = 0; l_4c < GameDataStateStorage.fields_.vehicle_current_count_; l_4c++) {
        if (Vehs[l_4c].faction_id != l_8) {
            continue;
        }
        faction_veh_count++;
        // The plan first, then the triad (Mac 0x1F7EC8 `lbz r22,0x2a` before the
        // chassis triad; image 0x4F9553 loads the plan into ebx first).
        plan = VehPrototypes[Vehs[l_4c].proto_id].plan;
        // The vehicle and prototype triads share [ebp-0x20]
        // (0x4F9570, 0x4F95AF).
        unit_triad = Chassis[VehPrototypes[Vehs[l_4c].proto_id].chassis_id].triad;
        if (plan == 7 && veh_cargo(l_4c) < 2) {
            plan = 15;
        }
        if (plan == 7 && veh_cargo(l_4c) < PlayersData[l_8].naval_census_packed / 0x400000) {
            plan = 15;
        }
        if (!unit_triad && has_abil(Vehs[l_4c].proto_id, 0x8000)) {
            plan = 16;
        }
        if (VehPrototypes[Vehs[l_4c].proto_id].category == 0x15) {
            plan = 17;
        }
        if (Vehs[l_4c].state & 0x10000000) {
            plan = 2;
        }
        a_2ec[unit_triad + plan * 3] += (VehPrototypes[Vehs[l_4c].proto_id].reactor_id >= l_100) + 1;
        if (Vehs[l_4c].home_base_id == BaseIDCurrentSelected) {
            a_76c[unit_triad + plan * 3]++;
            if (VehPrototypes[Vehs[l_4c].proto_id].plan == 3
                && has_abil(Vehs[l_4c].proto_id, 0x40000)
                && l_10 == region_at(Vehs[l_4c].x, Vehs[l_4c].y)) {
                l_e4++;
            }
        }
        if (l_10 == region_at(Vehs[l_4c].x, Vehs[l_4c].y)) {
            a_176c[Vehs[l_4c].proto_id]++;
            a_4bc[unit_triad + plan * 3] += (VehPrototypes[Vehs[l_4c].proto_id].reactor_id >= l_100) + 1;
            if (base_who(Vehs[l_4c].x, Vehs[l_4c].y) < 0 && plan <= 3) {
                l_e8++;
            }
        }
    }
    // Halve the statistics of plans 0-16 (plan 17 is left alone).
    for (int plan_index = 0; plan_index < 17; plan_index++) {
        for (j = 0; j < 3; j++) {
            a_3c4[j + plan_index * 3] /= 2;
            a_594[j + plan_index * 3] /= 2;
            a_2ec[j + plan_index * 3] /= 2;
            a_4bc[j + plan_index * 3] /= 2;
        }
    }

    // Naval goal.
    l_c4 = 0;
    for (j = 0; j < 64; j++) {
        if (PlayersData[l_8].region_total_bases[j] >= 3) {
            l_c4++;
        }
    }
    if (PlayersData[l_8].current_num_bases >= 10) {
        l_c4++;
    }
    if (PlayersData[l_8].current_num_bases >= 20) {
        l_c4++;
    }
    l_c4 += (l_a8 + 2) / 3;
    if (has_project(SP_MARITIME_CONTROL_CENTER, l_8)) {
        l_c4 = l_c4 * 2 + 1;
    }
    // The image loads the police rating before the brood pit bit: it is the right operand.
    if (has_fac_built(FAC_BROOD_PIT) * 2
            + PlayersData[l_8].soc_effect_pending.values_[SocialEffect::POLICE] <= -3) {
        l_c4 = (l_c4 + 1) / 2;
    }
    if (has_fac_built(FAC_BROOD_PIT) * 2
            + PlayersData[l_8].soc_effect_pending.values_[SocialEffect::POLICE] <= -5) {
        l_c4 = l_c4 / 2;
    }

    // Base radius: enemy units nearby and farmable special tiles.
    nearby_enemy_units = 0;
    l_84 = 0;
    for (i = 0; i < 21; i++) {
        int tile_x = wrap_map_x(l_54 + RadiusOffsetX[i]);
        int tile_y = RadiusOffsetY[i] + l_8c;
        if (on_map(tile_x, tile_y)) {
            Map *tile = map_loc(tile_x, tile_y);
            if (tile->bit & 0x200000) {
                l_84 += ((1 << i) & BaseCurrent->resource_sqr_radius) ? 2 : 1;
            }
            int v = veh_at(tile_x, tile_y);
            if (v >= 0 && Vehs[v].faction_id != l_8
                && (PlayersData[l_8].diplo_treaties[Vehs[v].faction_id] & 0x30)) {
                nearby_enemy_units += stack_check(v, 1, -1, -1, -1);
            }
        }
    }

    // Defenders of this base.
    l_4c = stack_fix(veh_at(BaseCurrent->x, BaseCurrent->y));
    l_f0 = garrison_check(BaseIDCurrentSelected);
    defense_limit = defensive_check(BaseIDCurrentSelected);
    l_5c = stack_check(l_4c, 11, 0x10000000, 0x10000000, l_8);
    {
        int t = stack_check(l_4c, 2, 2, l_8, -1);
        if (t >= 0 && defense_limit >= 0) {
            l_88 = (t > defense_limit) ? defense_limit : t;  // one store: the image computes it in a register
        } else {
            l_88 = 0;
        }
    }
    if (l_88 && l_5c) {
        l_88++;
    }
    if ((BaseCurrent->state & 0x4000000) && PlayersData[l_8].region_base_plan[l_10] > 2) {
        l_88++;
    }
    if (PlayersData[l_8].region_base_plan[l_10] == 2
        || PlayersData[l_8].region_base_plan[l_10] == 8) {
        l_88 += stack_check(l_4c, 2, 1, l_8, -1);
    }
    if (PlayersData[l_8].best_armor_value < 2) {
        l_88 += stack_check(l_4c, 2, 3, -1, -1);
    } else if (!l_88) {
        l_88 += stack_check(l_4c, 2, 3, -1, -1) != 0;
    }
    stack_check(l_4c, 2, 7, l_8, -1);
    stack_check(l_4c, 2, 6, l_8, -1);
    if (l_1c & VehPrototypes[2].obsolete_factions) {
        l_88 -= range(stack_check(l_4c, 0, 2, l_8, -1), 0, 1);
    }
    if (PlayersData[l_8].region_base_plan[l_10] > 2 && (BaseCurrent->state & 0x8000000)) {
        l_88++;
    }

    // Need for defense (0-3).
    // One store after the chain; the image keeps the value in a register for the
    // governor test below.
    if (l_88 < 1) {
        l_28 = 3;
    } else if (l_88 < l_f0 - 1) {
        l_28 = 2;
    } else if (l_88 < l_f0) {
        l_28 = 1;
    } else {
        l_28 = 0;
    }
    l_9c_L870 = GameDataStateStorage.fields_.lock_masks_.human_mask_ & l_1c;
    if (l_9c_L870 && BaseCurrent->minerals_accumulated > Rules.retool_exemption
        && !(BaseCurrent->state & 8)) {
        if (l_64 || l_3c || l_40 || l_30) {
            if (l_30 || l_64) {
                if (l_28 > 1) {
                    l_28 = 1;
                }
            } else {
                l_28 = 0;
            }
            goto L_4f9e89;
        }
    }
    // falls through to chunk 1 at 0x4F9C43
    // ---- chunk 1: 0x4f9c43-0x4fb622 ----
    // Normal need: lower it when the region looks safe.
    if (l_c == 8
        || (l_c == 7 && (PlayersData[l_8].current_num_bases < 4 || !l_f4))
        || (l_9c_L870 && !l_30)) {
        quiet_or_convoys = 1;  // no (possibly) hostile units or bases in the region
        for (i = 1; i < 8; i++) {
            if (l_8 != i
                && (PlayersData[i].region_total_combat_vehs[l_10]
                    || PlayersData[i].region_total_bases[l_10])) {
                if ((PlayersData[l_8].diplo_treaties[i] & 0x30)
                    || ((GameDataStateStorage.fields_.lock_masks_.human_mask_ & (1 << i))
                        && (PlayersData[i].diplo_treaties[l_8] & 8)
                        && (!(PlayersData[l_8].diplo_treaties[i] & 2)
                            || PlayersData[i].integrity_blemishes))) {
                    quiet_or_convoys = 0;
                }
            }
        }
        if (l_28 && quiet_or_convoys
            && ((l_9c_L870 && !l_30)
                || (BaseCurrent->population_size < 3
                    && (l_a4 || PlayersData[l_8].current_num_bases < 3)
                    && !(BaseCurrent->state & 0x1000000)))) {
            l_28--;
            // The base y is read directly (Mac 0x1F8C14); its CSE temp spills to the shared [ebp-0x48] home (0x4F9DA5, 0x4F9DD9).
            // BUG(original): project_weight is never initialized. It shares [ebp-0x9c] with the
            // human flag, base_x (0x4F9DA8) and unit_weight, so the project comparison at 0x4FFD66
            // reads whichever was stored last: unit_weight, or at the vehicle cap (0x4FA02A skips
            // unit_weight's initialization) this coordinate or the human flag.
            base_x = BaseCurrent->x;
            for (i = 0; i < 121; i++) {
                scan_x = wrap_map_x(RadiusOffsetX[i] + base_x);
                scan_y = RadiusOffsetY[i] + BaseCurrent->y;
                if (on_map(scan_x, scan_y)) {
                    map_square = map_loc(scan_x, scan_y);
                    if (map_square->region == l_10
                        && ((PlayersData[l_8].flags & 0x200) || (map_square->visibility & l_1c))
                        && (map_square->bit & 3)) {
                        int owner = map_square->val2 & 0xf;
                        if (owner < 8 && owner >= 0 && owner != l_8
                            && (!owner || (PlayersData[l_8].diplo_treaties[owner] & 0x30))) {
                            l_28++;
                            break;
                        }
                    }
                }
            }
        }
    }
L_4f9e89:
    // Frontier: unexplored or foreign (unfriendly) tiles in the base radius.
    l_c0 = 0;
    l_44 = 0;
    do {
        scan_x = xrange(RadiusOffsetX[l_44] + BaseCurrent->x);
        scan_y = RadiusOffsetY[l_44] + BaseCurrent->y;
        if (on_map(scan_x, scan_y)) {
            Map *sq = map_loc(scan_x, scan_y);
            if (map_loc(scan_x, scan_y)->region == l_10) {
                if (!(PlayersData[l_8].flags & 0x200) && !(sq->visibility & l_1c)) {
                    l_c0 = 1;
                    break;
                }
                if (sq->bit & 3) {
                    int owner = sq->val2 & 0xf;
                    if (owner < 8 && owner > 0 && owner != l_8) {
                        l_c0 = 1;
                        break;
                    }
                }
                int territory = whose_territory(l_8, scan_x, scan_y, NULL, 0);
                if (territory > 0 && territory != l_8) {
                    if (GameDataStateStorage.fields_.lock_masks_.human_mask_ & (1 << territory)) {
                        if (!(PlayersData[l_8].diplo_treaties[territory] & 1)) {
                            l_c0 = 1;
                            break;
                        }
                    } else if (!(PlayersData[l_8].diplo_treaties[territory] & 2)) {
                        l_c0 = 1;
                        break;
                    }
                }
            }
        }
    } while (++l_44 < 49);
    // Best choices: a_114 scores, a_130 ids.
    // One loop for both arrays, as the Mac twin (0x1F8F6C-0x1F8FD8: stwu 999999 and the
    // -69/99999 store per iteration). VC6 then stores a_114 ahead of the loop (0x4F9FEF..)
    // and indexes a_130[i] (0x4FA010); a separate a_130 loop is strength-reduced to a pointer.
    for (i = 0; i < 3; i++) {
        a_114[i] = 999999;
        a_130[i] = i ? 99999 : -69;
    }
    // Mac witness: the unit loop is a `for` guarded by the vehicle cap
    // (its body keeps its old indentation).
    if (PlayersData[l_8].total_mil_veh < 512) {
    unit_weight = 999999;
    for (l_14 = 0; l_14 < 512; l_14++) {
    // Unit loop body (l_14 = prototype id); the increment/test is at 0x4fd8f6 (chunk 3).
    if (!veh_avail(l_14, l_8, BaseIDCurrentSelected)) goto L_4fd8f6;
    unit_triad = Chassis[VehPrototypes[l_14].chassis_id].triad;
    l_2c = VehPrototypes[l_14].plan;
    if (!unit_triad && has_abil(l_14, 0x8000)) {
        l_2c = 16;
    }
    skip_governor_check = 0;
    l_90 = VehPrototypes[l_14].plan < 8;
    w = (VehPrototypes[l_14].cost + 2) << 8;
    // Triad switch. Case source order is land, sea, air, as in the Mac twin (its
    // command-center bitmask 0x1F9430 precedes the sea arm's is_coast 0x1F95CC).
    // VC6 lays air first (the dispatch fall-through), sea follows it and falls into
    // the join at 0x4fa54b, land is deferred past the plan dispatch (0x4fa5a9); the
    // case order does not change the code.
    switch (unit_triad) {
    case 0:
        if (Weapon[VehPrototypes[l_14].weapon_id].mode <= 2) {
            int lim = 99;
            if (VehPrototypes[l_14].plan <= 1) {
                // Mac 0x1F931C-0x1F9368: lim = 1, else lim = 2, each an `||` test. VC6
                // threads the known l_c == 2 into a second lim = 2 store (0x4FA603).
                if (PlayersData[l_8].target_assault_units
                    || (l_c == 2 && (PlayersData[l_8].region_flags[l_10] & 0x400))) {
                    lim = 1;
                } else if (l_c == 2 || (PlayersData[l_8].region_flags[l_10] & 0x600)) {
                    lim = 2;
                }
            }
            score = (a_f6c[l_14]
                    + range(a_176c[l_14] + a_3c4[l_2c * 3] + a_4bc[l_2c * 3], 0, lim)
                    // Mac 0x1F93B8-0x1F93F4: the extra term is a conditional inside
                    // the sum; a separate `extra` if/else lets VC6 thread lim's
                    // l_c == 2 path into its else arm, which the image does not.
                    + ((l_c != 2 && !(PlayersData[l_8].region_flags[l_10] & 0x400))
                           ? a_594[l_2c * 3] : 0)
                    + 1) / 2;
            if (has_fac(FAC_COMMAND_CENTER, BaseIDCurrentSelected, 0)) {
                w = (l_11c + 2) * w / (l_11c + 3);
            }
            if (!(GameDataStateStorage.fields_.lock_masks_.human_mask_ & l_1c)
                && (PlayersData[l_8].flags & 0x4000000)) {
                w /= 2;  // cross-jumped into the air arm's l_38 tail (0x4fa2fe)
            }
        } else if (l_2c == 8 && l_c == 8 && !(BaseCurrent->state & 0x2000000)
                   && GameDataStateStorage.fields_.diff_level_current_ >= 3) {
            score = 0;
        } else {
            score = a_4bc[l_2c * 3];
            if (!(l_2c == 8 && l_c == 8 && !(BaseCurrent->state & 0x1000000)
                  && GameDataStateStorage.fields_.diff_level_current_ >= 3)) {
                score += a_594[l_2c * 3];
                score += a_f6c[l_14];
                if (l_2c == 8) {
                    score += a_3c4[24];
                }
            }
        }
        break;
    case 1: {
        if (l_c != 7 && !l_38
            && PlayersData[l_8].region_total_combat_vehs[l_10]
                   < PlayersData[l_8].region_total_bases[l_10] * 2 + 2) {
            goto L_4fd8f6;
        }
        if (!is_port(BaseIDCurrentSelected, 0)) {
            goto L_4fd8f6;
        }
        int coast = base_coast(BaseIDCurrentSelected);
        if (bad_reg(coast)) goto L_4fd8f6;
        if (sea_coasts(coast) < 2 && !l_38
            && (l_2c == 7 || Continents[coast].tile_count < 48)) {
            goto L_4fd8f6;
        }
        score = a_2ec[unit_triad + l_2c * 3] + a_3c4[unit_triad + l_2c * 3] * 2;
        if (l_c != 7 && !l_38) {
            if (l_c == 2) score++;
            if (PlayersData[l_8].region_flags[l_10] & 0x400) score++;
            score += a_1dc[1];
        }
        if (!(GameDataStateStorage.fields_.lock_masks_.human_mask_ & l_1c)
            && (PlayersData[l_8].flags & 0x8000000)) {
            w /= 2;
        }
        if (!(GameDataStateStorage.fields_.lock_masks_.human_mask_ & l_1c)
            && (Players[l_8].rule_flags & 0x100)) {
            w /= 2;
            l_fc++;  // BUG(original): persists for the following units
        }
        int fleet_scale = range(8 - l_fc, 4, 8);
        w = fleet_scale * w / 8;
        int minerals = range(BaseCurrent->surplus[RSC_MINERALS], 1, 999);
        // Mac 0x1F9748: the scaled weight is its own value (r22), and so are the bounds.
        int lo = w;
        w = range(veh_cost(l_14, BaseIDCurrentSelected, NULL) * cost_factor(l_8, 1, -1) * lo
                         / (minerals * 15),
                     lo, lo * 10);
        break;
    }
    case 2: {
        if (l_c != 7 && !l_38
            && PlayersData[l_8].region_total_combat_vehs[l_10]
                   < PlayersData[l_8].region_total_bases[l_10] * 2 + 2) {
            goto L_4fd8f6;
        }
        // The triad is the case value: VC6 propagates it after the row CSE, so
        // the image scales l_2c*3 in each operand ([ebp+eax*4-0x3BC],
        // 0x4FA13E); a literal 2 would share a byte offset (shl eax,2).
        l_48 = a_3c4[unit_triad + l_2c * 3];
        air_strength = a_2ec[unit_triad + l_2c * 3];
        int air_weight = (l_48 + air_strength != 0) + 1;
        if (l_c != 7 && l_2c != 5 && !l_38) {
            if (PlayersData[l_8].x_target >= 0) air_weight++;
            if (l_c == 2) air_weight++;
            if (PlayersData[l_8].region_flags[l_10] & 0x400) air_weight++;
            air_weight += a_1dc[2];
        }
        w = air_weight * w;
        if (has_fac(FAC_AEROSPACE_COMPLEX, BaseIDCurrentSelected, 0)) {
            w = (aerospace_count + 2) * w / (aerospace_count + 3);
        }
        if (!(GameDataStateStorage.fields_.lock_masks_.human_mask_ & l_1c)
            && (PlayersData[l_8].flags & 0x10000000)) {
            w /= 2;
        }
        // Mac 0x1F9978: the store, then a reload for `score += air_strength`.
        int air_bonus = range(air_weight - 2, 0, 99);
        score = ((l_2c != 4) + 1) * l_48 + air_bonus;
        score += air_strength;
        int s = range(8 - l_fc, 4, 8) * w / 8;
        w = range(veh_cost(l_14, BaseIDCurrentSelected, NULL) * cost_factor(l_8, 1, -1) * s
                           / (range(BaseCurrent->surplus[RSC_MINERALS], 1, 999) * 15),
                       s, s * 10);
        if (l_38) {
            w /= 2;  // tail shared with the triad 0 test at 0x4fa2fe
        }
        break;
    }
    }
    score++;
    // Plan switch (jump table 0x4fffb8). Its bodies for plans 9-11 lie in chunk 2 and
    // its end is 0x4fc68f (chunk 2), so `break` is spelled `goto L_4fc68f` here.
    // Reads the plan field, as the Mac does (lbz 0x2a(r13) at 0x1f9a54, kept in r0 for the
    // convoy loop at 0x1fbd94); the image byte at [ebp-0x50] is VC6's CSE temp for that load, so the
    // switch copies dl (0x4FA55B `mov eax, edx`) and the loop compares dl (0x4FC609).
    switch (VehPrototypes[l_14].plan) {
    case 0:  // offense
        w *= (l_c <= 2 || ((l_c == 7 || l_38) && l_cc)) ? 32 : 64;
        if (l_88 && !l_5c
            && PlayersData[l_8].region_total_offensive_vehs[l_10] < guard_check(l_8, l_10)) {
            w /= 2;
        }
        if (l_104 & 2) {
            w /= 2;
        } else if (l_104 & 1) {
            w = w * 3 / 4;
        }
        if (l_38 && !unit_triad) {
            w *= 2;
        }
        if (l_30 && (unit_triad == 2 || !l_38)) {
            w /= 2;
            if (GameDataStateStorage.fields_.turn_current_num_ < 50) {
                w /= 2;
            }
        }
        if (unit_triad == 2 && l_c != 2) {
            if ((PlayersData[l_8].enemy_air_attackers > PlayersData[l_8].enemy_air_threat
                     ? PlayersData[l_8].enemy_air_attackers : PlayersData[l_8].enemy_air_threat)
                > a_3c4[unit_triad + l_2c * 3] + a_2ec[unit_triad + l_2c * 3]) {
                w /= 2;
            }
            if ((PlayersData[l_8].enemy_air_attackers > PlayersData[l_8].enemy_air_threat
                     ? PlayersData[l_8].enemy_air_attackers : PlayersData[l_8].enemy_air_threat) * 2
                > a_3c4[unit_triad + l_2c * 3] + a_2ec[unit_triad + l_2c * 3]) {
                w /= 2;
            }
        }
        if (!(GameDataStateStorage.fields_.lock_masks_.human_mask_ & l_1c)
            && Chassis[VehPrototypes[l_14].chassis_id].missile
            && (PlayersData[l_8].extension_words_[PD_FLAGS_EXT] & 0x10)) {
            w /= 3;
        }
        goto L_4fc68f;
    case 1:  // combat
        i = (l_c <= 2 || ((l_c == 7 || l_38) && l_cc)) ? 24 : 32;
        w *= i;
        if (l_88 && !l_5c
            && PlayersData[l_8].region_total_offensive_vehs[l_10] < guard_check(l_8, l_10)) {
            w /= 2;
        }
        if (l_38 && !unit_triad) {
            w *= 2;
        }
        if (l_30 && !l_38) {
            w /= 2;
            if (GameDataStateStorage.fields_.turn_current_num_ > 50) {
                w /= 2;
            }
        }
        goto L_4fc68f;
    case 2:  // defense
        w *= 16;
        if (surplus_count && !l_28 && has_fac_built(FAC_COMMAND_CENTER)) {
            w /= 2;
        }
        if (l_88 > 1 && !l_5c
            && PlayersData[l_8].region_total_offensive_vehs[l_10] < guard_check(l_8, l_10)) {
            w *= 2;
        }
        if (has_abil(l_14, 0x40000) && !stack_check(l_4c, 6, 0x40000, -1, -1)
            && PlayersData[l_8].planet_ecology >= 4) {
            w = w * 2 / 3;
            social_morale = PlayersData[l_8].soc_effect_pending.values_[SocialEffect::MORALE];
            if (social_morale <= 0) {
                w = w * 2 / 3;
            }
        }
        if (has_abil(l_14, 0x100)) {
            if (BaseCurrent->state & 0x100000) {
                w /= 2;
            } else {
                if (stack_check(veh_at(BaseCurrent->x, BaseCurrent->y), 6, 0x100, -1, -1)) {
                    w *= 3;
                }
                if (l_d0) {
                    w /= 2;
                } else if (!PlayersData[l_8].enemy_air_attackers && !PlayersData[l_8].enemy_missiles) {
                    w *= 4;
                }
            }
        }
        if (l_30 || l_3c || l_64) {
            if (GameDataStateStorage.fields_.turn_current_num_ > 25) {
                w *= 2;
            }
            if (GameDataStateStorage.fields_.turn_current_num_ > 75) {
                w *= 2;
            }
        }
        goto L_4fc68f;
    case 3: {  // reconnaissance
        const int has_trance = has_abil(l_14, ABL_TRANCE);
        if (!l_28 && (l_e4 || !has_trance)) {
            if ((!l_64 && !l_c && (a_176c[l_14] || a_f6c[l_14])) || l_c == 2) {
                skip_governor_check = 1;
            }
            if (a_176c[l_14] + a_f6c[l_14] * 2
                    > (l_c == 7 ? 1 : (Continents[l_10].tile_count + 199) / 200)
                && l_c != 8) {
                skip_governor_check = 1;
            }
            if (a_176c[l_14] > PlayersData[l_8].current_num_bases
                    - range(GameDataStateStorage.fields_.turn_current_num_ / 50, 0,
                                 PlayersData[l_8].current_num_bases - 1)) {
                skip_governor_check = 1;
            }
        }
        if ((l_c == 8 || !l_e8) && l_e8 < l_150 + l_64 * 2
            && (l_64 || (!l_30 && !l_40 && !l_3c))
            && l_e8 < (PlayersData[l_8].current_num_bases + 1) / ((l_64 == 0) + 1)) {
            w *= 16;
        } else if (has_trance && !l_e4) {
            w *= 32;
            if (BaseCurrent->eco_damage && l_c != 2) {
                w /= 2;
            }
            if (l_c > 2) {
                w /= 2;
            }
        } else {
            int armor_scale = (!l_28 && !l_64 && PlayersData[l_8].best_armor_value >= 2) ? 0x80 : 0x20;
            w = armor_scale * w;
        }
        if (l_30 && PlayersData[l_8].best_armor_value < 2 && !l_38) {
            w /= 2;
        }
        goto L_4fc68f;
    }
    case 6: {  // naval superiority (laid between reconnaissance and air superiority, 0x4fad54)
        if (!naval_base(BaseIDCurrentSelected)) goto L_4fd8f6;
        w = (l_70 != 1 ? 128 : 256) * w * 56 / MapAreaSqRoot;
        if (l_c == 7) {
            w = w * 2 / 3;
        }
        if (has_fac_built(FAC_NAVAL_YARD)) {
            w = (l_118 + 2) * w / (l_118 + 3);
        }
        if (VehPrototypes[l_14].category == 21) {
            if (l_38) {
                w /= 2;
            }
            if (a_2ec[l_2c * 3 + 1] + a_3c4[l_2c * 3 + 1] >= a_2ec[22]) {
                w *= 2;
            }
            if (a_2ec[22] > (a_3c4[l_2c * 3 + 1] + a_2ec[l_2c * 3 + 1]) * 3 / 2) {
                w /= 2;
            }
            goto L_4fc68f;
        }
        if (at_goal(l_8, 6, BaseCurrent->x, BaseCurrent->y)) {
            w /= 2;
        }
        w = (range((a_2ec[unit_triad + 18] - (PlayersData[l_8].enemy_transports_packed & 0x7ff)) * 2 + 8
                            - PlayersData[l_8].enemy_naval_reactor_total / 2, 0, 8) + 8) * w / 16;
        if (a_2ec[19] + a_3c4[19] * 2 < l_c4) {
            w /= 2;
            if (l_c == 7) {
                w /= 2;
            }
        }
        if (a_3c4[19] + a_2ec[19] < a_3c4[22] + a_2ec[22]) {
            w /= 2;
            if (l_c == 7) {
                w /= 2;
            }
        }
        if (l_64) {
            w = w * 3 / 4;
        }
        if (PlayersData[l_8].flags & 0x80000) {
            w /= 2;
        }
        if (Players[l_8].rule_flags & 0x100) {
            w /= 2;
        }
        if (l_38) {
            w /= 2;
        }
        if (l_30 && l_38) {
            w /= 2;
        }
        goto L_4fc68f;
    }
    case 4:  // air superiority
        w *= 64;
        if (PlayersData[l_8].extension_words_[PD_AIR_SUPERIORITY_UNITS] * 2 >= PlayersData[l_8].extension_words_[PD_AIR_OFFENSIVE_UNITS]) {
            l_48 = a_3c4[unit_triad + l_2c * 3] + a_2ec[unit_triad + l_2c * 3];
            if (l_48 > PlayersData[l_8].enemy_air_attackers * 4 / 3) {
                w *= 2;
            }
        } else if (PlayersData[l_8].extension_words_[PD_AIR_SUPERIORITY_UNITS] < PlayersData[l_8].extension_words_[PD_AIR_OFFENSIVE_UNITS] / 2) {
            w /= 2;
            if (PlayersData[l_8].extension_words_[PD_AIR_SUPERIORITY_UNITS] < PlayersData[l_8].extension_words_[PD_AIR_OFFENSIVE_UNITS] / 4) {
                w /= 2;
            }
        }
        // The air count again in l_48: the image adds a_2ec into a_3c4's register and keeps
        // a_2ec for the two tests (0x4FB01E-0x4FB032; r105 nm).
        l_48 = a_3c4[unit_triad + l_2c * 3] + a_2ec[unit_triad + l_2c * 3];
        if (PlayersData[l_8].enemy_air_attackers > l_48) {
            if (!a_2ec[unit_triad + l_2c * 3]) {
                w /= 2;
            }
            w /= 2;
            if (l_c != 2) {
                if (!a_2ec[unit_triad + l_2c * 3]) {
                    w /= 2;
                }
                if (PlayersData[l_8].enemy_air_attackers >= l_48 * 2) {
                    w /= 2;
                }
                w /= 2;
            }
        }
        if (!(BaseCurrent->state & 0x100000) && l_d0) {
            w /= 2;
        }
        goto L_4fc68f;
    case 5:  // planet buster
        w *= 64;
        if (l_30) {
            w /= 2;
            if (l_40) {
                w /= 2;
            }
        }
        if (a_594[unit_triad + l_2c * 3] >= 2) goto L_4fd8f6;
        if (!a_3c4[unit_triad + l_2c * 3] && a_2ec[unit_triad + l_2c * 3] < 2) {
            w /= 2;
        }
        l_54c = 4;  // highest orbital defense of the others
        buster_halved = 0;  // a target faction halved the weight already
        for (l_50 = 1; l_50 < 8; l_50++) {
            if (l_50 != l_8
                && (!has_treaty(l_8, l_50, 1)
                    || (GameDataStateStorage.fields_.lock_masks_.human_mask_ & (1 << l_50)))) {
                if (l_54c <= PlayersData[l_50].satellites_[3]) {
                    l_54c = PlayersData[l_50].satellites_[3];
                }
                if (!buster_halved && (has_treaty(l_8, l_50, 0x30) || PlayersData[l_50].major_atrocities)
                    && PlayersData[l_8].planet_busters < PlayersData[l_50].satellites_[3] + 1) {
                    buster_halved = 1;
                    w /= 2;
                }
            }
        }
        if (PlayersData[l_8].planet_busters > l_54c) goto L_4fd8f6;
        if (!(GameDataStateStorage.fields_.lock_masks_.human_mask_ & l_1c)) {
            if (PlayersData[l_8].extension_words_[PD_FLAGS_EXT] & 0x10) {
                w /= 2;
            }
            if (PlayersData[l_8].flags & 0x1000000) {
                w /= 2;
            }
        }
        goto L_4fc68f;
    case 13:  // tectonic payload
        w *= 64;
        if (a_594[unit_triad + l_2c * 3] >= 2) goto L_4fd8f6;
        if (GameDataStateStorage.fields_.lock_masks_.human_mask_ & l_1c) goto L_4fc68f;
        if (l_58 && !l_60) {
            w /= 2;
        }
        if (PlayersData[l_8].extension_words_[PD_FLAGS_EXT] & 0x10) {
            w /= 2;
        }
        goto L_4fc68f;
    case 14:  // fungal payload
        w *= 64;
        if (PlayersData[l_8].soc_effect_pending.values_[SocialEffect::PLANET] > 0) {
            w /= 2;
        }
        if (a_594[unit_triad + l_2c * 3] >= 2) goto L_4fd8f6;
        if (GameDataStateStorage.fields_.lock_masks_.human_mask_ & l_1c) goto L_4fc68f;
        if (l_a4 && !l_60) {
            w /= 2;
        }
        if (PlayersData[l_8].extension_words_[PD_FLAGS_EXT] & 0x10) {
            w /= 2;
        }
        goto L_4fc68f;
    case 7: {  // transport
        if (unit_triad == 1 && !transport_base(BaseIDCurrentSelected)) goto L_4fd8f6;
        w = (l_c == 7 ? 16 : (l_c != 8 ? 128 : 64)) * w;
        if (l_64 || (l_30 && l_c == 7)) {
            w /= 2;
            if (!a_3c4[unit_triad + 21] && !PlayersData[l_8].proto_id_active[l_14] && l_2c == 7) {
                w /= 4;
            }
        }
        if (l_38 && l_28 < 3) {
            w /= 4;
            if (!a_2ec[unit_triad + 21]) {
                w /= 4;
            }
        }
        if (has_abil(l_14, 0x80000)) {
            w = w * 3 / 4;
        }
        int lim = PlayersData[l_8].current_num_bases / 2;
        if (lim < 2) {
            lim = 2;
        }
        if (a_2ec[unit_triad + 21] >= lim) {
            w *= 2;
        }
        if (l_2c == 7) {
            if (a_3c4[unit_triad + 18] + a_2ec[unit_triad + 18] + a_2ec[unit_triad + 21] + a_3c4[unit_triad + 21] < 2
                && GameDataStateStorage.fields_.turn_current_num_ < 100) {
                w /= 2;
            }
            if (!a_2ec[unit_triad + 21] && !a_3c4[unit_triad + 21]
                && (a_2ec[unit_triad + 24] || a_3c4[unit_triad + 24]) && l_c > 2) {
                w /= 2;
            }
        }
        if (BaseCurrent->assembly_turns) {
            w *= 2;
        }
        if (l_c == 7) {
            if (l_28 >= 2 || l_2c != 7) goto L_4fc68f;
            int regions = 0;
            const PlayerData &player = PlayersData[l_8];
            for (int j = 1; j < 128; j++) {
                if (player.region_total_bases[j]) {
                    regions++;
                }
            }
            int want = (player.region_total_bases[l_10] + 3) / 4;
            if (regions > want) {
                want = regions;
            }
            if (a_2ec[unit_triad + l_2c * 3] - (PlayersData[l_8].proto_id_active[13] != 0) >= want) goto L_4fc68f;
            if (a_3c4[unit_triad + l_2c * 3]) goto L_4fc68f;
            w /= 4;
        } else {
            if (l_70 == 1) {
                w *= 2;
            }
            if (GameDataStateStorage.fields_.lock_masks_.human_mask_ & l_1c) goto L_4fc68f;
            if (a_176c[l_14] > 1 || l_c == 2 || (PlayersData[l_8].region_flags[l_10] & 0x400)) {
                skip_governor_check = 1;
            }
        }
        goto L_4fc68f;
    }
    default:
        goto L_4fc68f;  // also plan 12 and plans > 14 (position in the switch is immaterial)
    case 8:  // colony
        // The whole block below is skipped (to 0x4fb650) for a governed human base
        // whose governor only has the 0x20000 permission among 0xDFBE00.
        if ((GameDataStateStorage.fields_.lock_masks_.human_mask_ & l_1c)
            && (BaseCurrent->governor & 0xdfbe00) == 0x20000) {
            goto L_4fb650;
        }
        if (!((GameDataStateStorage.fields_.lock_masks_.human_mask_ & l_1c)
              && (BaseCurrent->governor & 0x80000000))) {
            if (((GameDataStateStorage.fields_.lock_masks_.human_mask_ & l_1c) || l_28 >= 3)
                && BaseCurrent->population_size < 2) {
                goto L_4fd8f6;
            }
            if (a_4bc[unit_triad + 24] + a_594[unit_triad + 24] > 1 && l_c != 8) goto L_4fd8f6;
        }
        if (BaseCurrent->surplus[RSC_NUTRIENTS] < 1 && (a_2ec[unit_triad + 24] || a_594[unit_triad + 24])) {
            goto L_4fd8f6;
        }
        if (unit_triad) {
            // sea colony pods: the skip is the fall-through `jmp` at 0x4fb61d, the
            // keep path jumps over the land block to 0x4fb650.
            if (l_38
                || (!(GameDataStateStorage.fields_.lock_masks_.human_mask_ & l_1c)
                    && (PlayersData[l_8].extension_words_[PD_FLAGS_EXT] & 4))
                || (!PlayersData[l_8].proto_id_active[l_14] && !a_1f6c[l_14])) {
                goto L_4fb650;
            }
            goto L_4fd8f6;
        }
        goto L_4fb622;  // land colony pods: laid next, at 0x4fb622 (chunk 2)
    // (chunk 2 continues at 0x4fb622)
    // ---- chunk 2: 0x4FB622-0x4FCE6A ----
    // (inside the plan switch of the unit loop: tail of case PLAN_COLONIZATION)
L_4fb622:
        // land colony pod
        if (l_38 && (l_a8 < PlayersData[l_8].current_num_bases || l_a8 < 3)) {
            goto L_4fd8f6;
        }
        if (l_c == 2) {
            goto L_4fd8f6;
        }
L_4fb650:
        // The image keeps `state & 0x1000000` and the dword human test (chunk 1's esi)
        // in registers across this block: common subexpressions, not variables.
        if (BaseCurrent->state & 0x1000000) {
            // Mac 0x1FAC44-0x1FAC8C computes the expression twice: written out, not a variable.
            score += (PlayersData[l_8].current_num_bases
                - GameDataStateStorage.fields_.turn_current_num_
                    / ((GameDataStateStorage.fields_.lock_masks_.human_mask_ & l_1c) ? 40 : 20)
                - l_60 - l_a4 - 1 < 0) ? 0 : PlayersData[l_8].current_num_bases
                - GameDataStateStorage.fields_.turn_current_num_
                    / ((GameDataStateStorage.fields_.lock_masks_.human_mask_ & l_1c) ? 40 : 20)
                - l_60 - l_a4 - 1;
        }
        w *= 5;
        if (BaseCurrent->population_size < 2
            && (BaseCurrent->surplus[RSC_NUTRIENTS] < BaseCurrent->surplus[RSC_MINERALS]
                || BaseCurrent->surplus[RSC_NUTRIENTS] < 1)) {
            w *= 2;
        } else if (l_c > 2 && !(BaseCurrent->state & 0x1000000)) {
            if (!(GameDataStateStorage.fields_.lock_masks_.human_mask_ & l_1c) || l_c != 7
                || PlayersData[l_8].current_num_bases < GameDataStateStorage.fields_.base_current_count_ / 5
                || PlayersData[l_8].current_num_bases < 10) {
                if ((GameDataStateStorage.fields_.lock_masks_.human_mask_ & l_1c)
                    && (BaseCurrent->governor & 0x80000000)) {
                    if (l_64) {
                        w /= range(GameDataStateStorage.fields_.diff_level_current_ + 1, 2, 99);
                    } else if (l_40 || l_30) {
                        w /= 2;
                    }
                } else {
                    w /= GameDataStateStorage.fields_.diff_level_current_ + 1;
                }
            }
        }
        if (PlayersData[l_8].extension_words_[PD_FLAGS_EXT] & 1) {
            w /= 2;
        }
        if (PlayersData[l_8].region_flags[l_10] & 0x400) {
            w *= 2;
            skip_governor_check = 1;
        }
        if (GameDataStateStorage.fields_.game_rules_ & 0x20000000) {
            w /= 2;
            if (l_c == 8) {
                w /= 2;
            }
        }
        if (!unit_triad) {
            if ((GameDataStateStorage.fields_.lock_masks_.human_mask_ & l_1c)
                && GameDataStateStorage.fields_.turn_current_num_ > 100) {
                goto L_4fd8f6;
            }
            // a_4bc/a_594 [9] = land reconnaissance, [27] = land terraforming
            if (l_c == 8
                && (a_4bc[9] || a_594[9] || !PlayersData[l_8].region_territory_pods[l_10])
                && (a_4bc[27] || a_594[27] || !has_tech(VehPrototypes[1].preq_tech, l_8))
                && !(PlayersData[l_8].region_flags[l_10] & 0x20)) {
                w /= 2;
            }
            if (!a_2ec[l_2c * 3] && !a_3c4[l_2c * 3] && BaseCurrent->surplus[RSC_NUTRIENTS] >= 0
                && l_c != 2
                && (!(PlayersData[l_8].region_flags[l_10] & 0x401) || l_c == 7)) {
                w /= 2;
            }
            if (l_28 < 3 && !a_4bc[l_2c * 3] && !a_594[l_2c * 3]) {
                if (l_c != 8) {
                    if (l_c != 7) {
                        goto L_4fba4f;
                    }
                    if ((BaseCurrent->state & 0x1000000) || MapOceanCoverage >= 1) {
                        goto L_4fba68;
                    }
                }
                w /= 2;
                if (PlayersData[l_8].current_num_bases == 1) {
                    w /= 4;
                }
            }
        } else {
            if (l_38) {
                w /= 2;
                if (PlayersData[l_8].current_num_bases < 4) {
                    w /= 2;
                }
                if (PlayersData[l_8].current_num_bases < 8) {
                    w /= 2;
                }
                if (Players[l_8].rule_flags & 0x100) {
                    w /= 2;
                }
            }
            if (MapOceanCoverage > 1) {
                w /= 2;
                if (l_28 < 3 && !a_594[unit_triad + l_2c * 3] && !a_4bc[unit_triad + l_2c * 3]
                    && !(BaseCurrent->state & 0x1000000)) {
                    w /= 2;
                }
            }
            if (BaseCurrent->surplus[RSC_NUTRIENTS] >= Rules.nutrient_req_citizen && (l_c == 7 || l_38)) {
                w /= 2;
            }
            if (!l_38 && l_c != 7
                && ((GameDataStateStorage.fields_.lock_masks_.human_mask_ & l_1c)
                    || !(PlayersData[l_8].extension_words_[PD_FLAGS_EXT] & 4))) {
                w *= 2;
            }
            if (!(GameDataStateStorage.fields_.lock_masks_.human_mask_ & l_1c)
                && (PlayersData[l_8].extension_words_[PD_FLAGS_EXT] & 4)) {
                w /= 2;
            }
        }
L_4fba4f:
        if (l_c != 8 || PlayersData[l_8].region_total_bases[l_10] > 1) {
L_4fba68:
            if (PlayersData[l_8].current_num_bases >= 3 && l_e0 == PlayersData[l_8].best_mineral_output) {
                w *= 2;
            }
            if (PlayersData[l_8].current_num_bases >= 4 && BaseCurrent->population_size > l_144) {
                w *= 2;
            }
            if ((GameDataStateStorage.fields_.lock_masks_.human_mask_ & l_1c)
                && PlayersData[l_8].current_num_bases
                    >= (PlayersData[l_8].diff_level + 1) * GameDataStateStorage.fields_.turn_current_num_ / 40) {
                w *= 3;
            }
        }
        if (!strcmp(Players[l_8].filename, "BELIEVE")
            && !(GameDataStateStorage.fields_.lock_masks_.human_mask_ & l_1c)
            && !(PlayersData[l_8].region_flags[l_10] & 1)) {
            w /= 2;
        }
        if (l_64) {
            w /= 2;
        }
        break;

    case PLAN_TERRAFORMING:
        w *= l_70 ? 6 : 4;
        if (l_40) {
            w /= 2;
        } else if (l_30) {
            w *= 2;
        }
        if (PlayersData[l_8].extension_words_[PD_FLAGS_EXT] & 2) {
            w /= 2;
        }
        if (unit_triad == 1) {
            // sea formers; a_2ec/a_4bc [28] = sea terraforming
            if ((a_f6c[l_14] || a_2ec[28] > l_a8 / 2) && !l_38) {
                goto L_4fd8f6;
            }
            if (BaseCurrent->state & 0x80000) {
                goto L_4fd8f6;
            }
            if (!l_38 && (l_c <= 2 || (l_c != 7 && a_2ec[28]))) {
                goto L_4fd8f6;
            }
            if (l_cc && !l_38 && a_2ec[28]) {
                goto L_4fd8f6;
            }
            if (!l_28) {
                if (l_38 && a_176c[l_14] < l_a8) {
                    w /= 2;
                }
                if (a_176c[l_14] < l_a8 / 2) {
                    w /= 2;
                }
                if (!a_2ec[28] && !l_cc) {
                    w /= 2;
                }
            }
            if (a_4bc[28] >= l_a8) {
                goto L_4fd8f6;
            }
            if (l_38) {
                w /= 2;
            }
            break;
        }
        if (l_38) {
            goto L_4fd8f6;
        }
        formers_in_region = a_4bc[unit_triad + 27];  // formers of this triad in the region
        if (!formers_in_region && !a_f6c[l_14] && GameDataStateStorage.fields_.turn_current_num_ < 25
            && !l_30 && !l_64) {
            l_28 = 0;  // BUG(original): the need persists for the following units
        } else if (l_28 >= 3) {
            goto L_4fbd33;
        }
        // The image's `l_28 = 0` path jumps to this test (0x4FBCE3 -> 0x4FBCEB) instead of past it: the
        // test reads the array, not formers_in_region, so jump threading cannot prove it.
        if (!a_4bc[unit_triad + 27] && !a_f6c[l_14]) {
            if (!(GameDataStateStorage.fields_.lock_masks_.human_mask_ & l_1c)
                && (l_c == 8 || GameDataStateStorage.fields_.turn_current_num_ < 40)) {
                w /= 16;
            }
            if (l_c == 7) {
                w /= 2;
                goto L_4fbd3d;
            }
        }
L_4fbd33:
        if (l_c == 2) {
            goto L_4fd8f6;
        }
L_4fbd3d:
        rflags = PlayersData[l_8].region_flags[l_10];
        if (rflags & 0x400) {
            w <<= 2;
        }
        if (!l_28 && !l_30) {
            base_state = BaseCurrent->state;
            if (!(base_state & 0x20)
                && a_4bc[unit_triad + l_2c * 3] < PlayersData[l_8].region_total_bases[l_10]) {
                if (l_c != 2 && (l_98 || l_58 || (!l_c0 && l_c > 2))) {
                    w /= 2;
                }
                if (l_c == 7 || (base_state & 0x2000000)) {
                    if (!l_98 && !l_58 && l_c0) {
                        w /= 2;
                    } else {
                        w /= 4;
                    }
                }
            }
            if (l_c > 2) {
                if (a_4bc[unit_triad + l_2c * 3] <= PlayersData[l_8].region_total_bases[l_10]) {
                    w /= 2;
                }
                if (a_4bc[unit_triad + l_2c * 3] <= (PlayersData[l_8].region_total_bases[l_10] + 1) / 2
                    && (!(rflags & 0x20) || !l_c0)
                    && (l_98 || l_58 || !l_c0)) {
                    w /= 2;
                }
            }
        }
        if (BaseCurrent->state & 0x20) {
            w *= 3;
        }
        if (formers_in_region >= PlayersData[l_8].region_total_bases[l_10]) {
            goto L_4fd8f6;
        }
        if (formers_in_region >= PlayersData[l_8].region_total_bases[l_10] * 2 / 3 && (!l_c || l_c == 2)) {
            w = w * 3 / 2;
        }
        if (!MapCloudCover) {
            w /= 2;
        }
        break;

    case PLAN_INFO_WARFARE: {
        int candidate;
        if (a_4bc[unit_triad + l_2c * 3] >= PlayersData[l_8].region_total_bases[l_10]) {
            goto L_4fd8f6;
        }
        if ((GameDataStateStorage.fields_.lock_masks_.human_mask_ & l_1c)
            && a_3c4[unit_triad + l_2c * 3] + a_2ec[unit_triad + l_2c * 3] > 1) {
            goto L_4fd8f6;
        }
        stand_down_threshold = 0;
        if (l_28 < 2 && GameDataStateStorage.fields_.diff_level_current_ > 2 && l_74 < 2) {
            if (!strcmp(Players[l_8].filename, "PEACE")) {
                stand_down_threshold = 1;
            }
            if (at_climax(l_8)) {
                stand_down_threshold++;
            }
        }
        if (PlayersData[l_8].extension_words_[PD_FLAGS_EXT] & 8) {
            stand_down_threshold += 2;
        }
        if (a_594[unit_triad + l_2c * 3] > stand_down_threshold) {
            goto L_4fd8f6;
        }
        candidate = -1;
        // The stolen-data sum shares l_44's slot in the image (slot membership).
        stolen_data_total = 0;
        mind_control_total = 0;
        int rival_count = 0;
        for (i = 1; i < 8; i++) {
            if (i == l_8) {
                continue;
            }
            mind_control_total += PlayersData[l_8].diplo_mind_control[i];
            stolen_data_total += PlayersData[l_8].stolen_data_count[i];
            if (!PlayersData[i].region_total_bases[l_10]) {
                continue;
            }
            if (has_project(SP_HUNTER_SEEKER_ALGO, i)) {
                continue;
            }
            if (!has_treaty(l_8, i, 8)) {
                continue;
            }
            rival_count++;
            if (has_treaty(l_8, i, 7)) {
                if (!(GameDataStateStorage.fields_.lock_masks_.human_mask_ & (1 << i)) && !(GameDataStateStorage.fields_.lock_masks_.human_mask_ & l_1c)) {
                    continue;
                }
                if (!stand_down_threshold) {
                    if (has_treaty(l_8, i, 0x1000000)) {
                        if (PlayersData[i].ranking < PlayersData[l_8].ranking) {
                            continue;
                        }
                        if ((PlayersData[i].tech_ranking - PlayersData[l_8].tech_ranking) / 2
                            < ((PlayersData[i].ranking != 7) ? 3 : 6)) {
                            continue;
                        }
                    } else if (PlayersData[i].ranking < PlayersData[l_8].ranking
                               && PlayersData[i].tech_ranking < PlayersData[l_8].tech_ranking) {
                        continue;
                    }
                }
            }
            candidate = i;
            if ((GameDataStateStorage.fields_.lock_masks_.human_mask_ & (1 << i)) && !IsMultiplayerNet) {
                break;
            }
        }
        if (candidate < 0) {
            if (((l_c == 7 && GameDataStateStorage.fields_.diff_level_current_ > 1) || l_3c)
                && !a_4bc[unit_triad + l_2c * 3]) {
                candidate = GameDataStateStorage.fields_.faction_rankings_[7];
            }
            if (candidate < 0) {
                goto L_4fd8f6;
            }
        }
        if (candidate == l_8) {
            goto L_4fd8f6;
        }
        int target = candidate;
        // Its own local (Mac stack home 0x2514; air_strength and triad_speed live in registers there): numbered here, it sorts
        // between stand_down_threshold and military_ratio, so the chain subtracts in source order as the image does.
        const PlayerData *actor = &PlayersData[l_8];
        int energy_ratio;
        if (GameDataStateStorage.fields_.lock_masks_.human_mask_ & l_1c) {
            energy_ratio = 0;
        } else {
            energy_ratio = actor->energy_reserves / range(PlayersData[target].energy_reserves, 100, 999999);
        }
        int military_ratio;
        if (GameDataStateStorage.fields_.lock_masks_.human_mask_ & l_1c) {
            military_ratio = 0;
        } else {
            military_ratio = PlayersData[target].mil_strength_1
                / range(actor->mil_strength_1, actor->current_num_bases + 1, 999999);
        }
        // The target's difficulty is l_bc (image [ebp-0xbc], 5 at 0x4FC290). The Centauri Preserve
        // count (0x4F8484/0x4F918A) shares that home but is its own variable, preserve_count: as
        // one l_bc the summed count walks it into the wrong home (slotpack need 21 -> 18 moves).
        if (GameDataStateStorage.fields_.game_rules_ & 0x40) {
            l_bc = 5;
        } else {
            l_bc = PlayersData[target].diff_level;
        }
        w = range(actor->tech_ranking
                      / ((GameDataStateStorage.fields_.lock_masks_.human_mask_ & l_1c) ? 4 : 2)
                      - PlayersData[target].tech_ranking
                      / ((GameDataStateStorage.fields_.lock_masks_.human_mask_ & l_1c) ? 4 : 2)
                      + PlayersData[target].soc_effect_pending.values_[SocialEffect::PROBE]
                      - l_bc - military_ratio - energy_ratio - stand_down_threshold
                      + a_4bc[unit_triad + l_2c * 3] + bit_count(has_treaty(l_8, target, 7)) + 13,
                  1, 16)
            * w * 3 / (l_58 - l_60 + 3);
        if (!(GameDataStateStorage.fields_.lock_masks_.human_mask_ & l_1c)) {
            if (has_tech(Chassis[5].preq_tech, target) && !has_tech(Chassis[5].preq_tech, l_8)) {
                w /= 2;
            }
            if (has_tech(Chassis[8].preq_tech, target) && !has_tech(Chassis[8].preq_tech, l_8)) {
                w /= 2;
            }
            if (has_tech(Weapon[16].preq_tech, target) && !has_tech(Weapon[16].preq_tech, l_8)) {
                w /= 2;
            }
            if (has_tech(Facility[102].preq_tech, target) && !has_tech(Facility[102].preq_tech, l_8)) {
                w /= 2;
            }
            for (int reactor = 1; reactor <= 3; reactor++) {
                if (has_tech(Reactor[reactor].preq_tech, target) && !has_tech(Reactor[reactor].preq_tech, l_8)) {
                    w /= 2;
                }
            }
            if (PlayersData[target].best_weapon_value > PlayersData[l_8].best_weapon_value
                || PlayersData[target].best_armor_value > PlayersData[l_8].best_armor_value) {
                w /= 2;
            }
        }
        if (l_c != 7 && (PlayersData[l_8].region_flags[l_10] & 0x20) && rival_count) {
            if (l_3c && !a_2ec[unit_triad + l_2c * 3] && !a_3c4[unit_triad + l_2c * 3]) {
                w /= 2;
            }
        } else {
            if (!has_tech(Chassis[3].preq_tech, l_8)) {
                goto L_4fd8f6;
            }
            if (a_4bc[unit_triad + l_2c * 3] && stolen_data_total + mind_control_total < 3) {
                goto L_4fd8f6;
            }
            if (GameDataStateStorage.fields_.lock_masks_.human_mask_ & l_1c) {
                w *= 2;
            }
            if (a_3c4[unit_triad + l_2c * 3] + a_2ec[unit_triad + l_2c * 3]) {
                w *= 2;
            }
        }
        if (!(GameDataStateStorage.fields_.lock_masks_.human_mask_ & l_1c)
            && (PlayersData[l_8].extension_words_[PD_FLAGS_EXT] & 8)) {
            w /= 4;
        }
        if (l_70 == 1 && l_7c > 0) {
            score *= 2;
        }
        break;
    }

    case PLAN_SUPPLY_CONVOY: {
        if (GameDataStateStorage.fields_.lock_masks_.human_mask_ & l_1c) {
            goto L_4fd8f6;
        }
        if (l_c <= 2) {
            goto L_4fd8f6;
        }
        int convoy_weight = w;
        quiet_or_convoys = 3;  // Remaining convoy allowance, in the weight slot at 0x4FC5EB.
        for (i = 0; i < GameDataStateStorage.fields_.vehicle_current_count_; i++) {
            if (Vehs[i].faction_id == l_8
                && VehPrototypes[Vehs[i].proto_id].plan == VehPrototypes[l_14].plan) {
                if (Vehs[i].home_base_id == BaseIDCurrentSelected) {
                    convoy_weight *= 2;
                }
                if (Vehs[i].order != ORDER_CONVOY) {
                    goto L_4fd8f6;
                }
                if (quiet_or_convoys) {
                    quiet_or_convoys--;
                }
                convoy_weight = convoy_weight * 3 / 2;
            }
        }
        if (!quiet_or_convoys) {
            goto L_4fd8f6;
        }
        if (!l_b0 && l_c == 7 && PlayersData[l_8].ai_tech) {
            convoy_weight /= 2;
        }
        w = convoy_weight * 768 / BaseCurrent->population_size;
        break;
    }
    }
// L_4fc68f is required: replacing its 18 `goto L_4fc68f;` with `break;` costs fe 2680 -> 2902
// rows (w3 r38; the switch-end label set also decides the tail hosts, BACKEND 9.3c).
L_4fc68f:
    // Prototypes: compare with the faction's best active designs.
    if (l_14 >= 64 && !(VehPrototypes[l_14].flags & 4)) {
        l_80 = 0;
        a_1ec[2] = 0;
        a_1ec[1] = 0;
        a_1ec[0] = 0;
        proto_abilities = 0;
        l_44 = 0;
        best_weapon = 0;
        for (int prototype_scan = 0; prototype_scan < 128; prototype_scan++) {
            int id = (prototype_scan < 64) ? prototype_scan : l_8 * 64 + prototype_scan - 64;
            if (id == l_14) {
                continue;
            }
            if (!(VehPrototypes[id].flags & 1)) {
                continue;
            }
            if (id >= 64 && !(VehPrototypes[id].flags & 4)) {
                continue;
            }
            if (best_weapon <= weap_val(id, l_8)) {
                best_weapon = weap_val(id, l_8);
            }
            // BUG(original): arm_val takes an armor id but is passed the prototype id.
            if (l_44 <= arm_val(id, l_8)) {
                l_44 = arm_val(id, l_8);
            }
            proto_abilities |= VehPrototypes[id].ability_flags;
            int triad_speed = a_1ec[Chassis[VehPrototypes[id].chassis_id].triad];
            a_1ec[Chassis[VehPrototypes[id].chassis_id].triad]
                = (triad_speed > speed_proto(id)) ? triad_speed : speed_proto(id);
        }
        int wv = weap_val(l_14, l_8);
        int av = arm_val(l_14, l_8);  // BUG(original): prototype id as armor id
        int sp = speed_proto(l_14);
        if (l_2c == 2) {
            if (Armor[VehPrototypes[l_14].armor_id].defense_rating != 1 && av > l_44
                && (av > l_44 + 1 || l_c == 7)) {
                w = w * 2 / 3;
                l_80 = 1;
            }
        } else if (l_2c <= 1 && wv > best_weapon + ((l_c == 7 && l_f4) ? 0 : 1)) {
                l_80 = 1;
            }
        if (sp > a_1ec[Chassis[VehPrototypes[l_14].chassis_id].triad]) {
            l_80 = 1;
        }
        if (!l_124) {
            if (l_2c != 5 || PlayersData[l_8].planet_busters) {
                if (!l_80) {
                    score += range((l_c > 2) - (l_30 || l_3c) + l_a4, 0, 2);
                }
                if (l_c == 8 || (l_c == 7 && !(BaseCurrent->state & 0x1000000))) {
                    if (l_2c != 8) {
                        if (!l_30) {
                            score++;
                            if (!l_f4 && !(GameDataStateStorage.fields_.lock_masks_.human_mask_ & l_1c)) {
                                w *= 2;
                            }
                        }
                        if (!l_80) {
                            if (GameDataStateStorage.fields_.turn_current_num_ < 50) {
                                w *= 2;
                            }
                            if (GameDataStateStorage.fields_.turn_current_num_ < 100
                                && !(GameDataStateStorage.fields_.lock_masks_.human_mask_ & l_1c)) {
                                w *= 2;
                            }
                        }
                        if (!(BaseCurrent->state & 0x1000000)) {
                            w *= 2;
                        }
                    } else {
                        w /= 2;
                    }
                }
            }
            if (l_28 >= 3) {
                w <<= 3;
            }
        }
        if (!a_1f6c[l_14]) {
            int lim = PlayersData[l_8].best_mineral_output * 3 / 4;
            if (PlayersData[l_8].best_mineral_output - 1 < lim) {
                lim = PlayersData[l_8].best_mineral_output - 1;
            }
            if (l_e0 >= lim && BaseCurrent->queue_production_id[0] > -70 && !l_124) {
                if (l_ec < 2) {
                    w /= 2;
                }
                if (VehPrototypes[l_14].plan == PlayersData[l_8].region_base_plan[l_10]) {
                    w /= 2;
                }
                if (VehPrototypes[l_14].plan == 1 && PlayersData[l_8].region_base_plan[l_10] <= 2) {
                    w /= 2;
                }
                if (l_80 && PlayersData[l_8].region_base_plan[l_10] == 7 && l_f4) {
                    w /= 2;
                }
                if (VehPrototypes[l_14].plan == 1 && (l_58 || l_98)) {
                    w /= 2;
                }
                if (VehPrototypes[l_14].plan == 0 && (l_60 || l_a4)) {
                    w /= 2;
                }
            }
            if (l_124) {
                w = w * 2 / 3;
            } else if (l_ec) {
                w = (l_ec + 5) * w / 5;
            }
            if (l_124 || l_ec < PlayersData[l_8].current_num_bases / 4) {
                switch (PlayersData[l_8].region_base_plan[l_10]) {
                case 0:
                case 2:
                    if (VehPrototypes[l_14].plan == PlayersData[l_8].region_base_plan[l_10]) {
                        w /= 2;
                    }
                    if (VehPrototypes[l_14].plan != 1) {
                        break;
                    }
                    // fall through
                case 8:
                    w = w * 3 / 4;
                    break;
                case 7:
                    if (VehPrototypes[l_14].plan == 7) {
                        w /= 2;
                    }
                    if (VehPrototypes[l_14].plan == 6) {
                        w = w * 3 / 4;
                    }
                    break;
                }
            }
        } else if (!l_124) {
            goto L_4fd8f6;
        }
        if (Weapon[VehPrototypes[l_14].weapon_id].mode > 2 && !l_124) {
            w *= 2;
        }
        if (l_e0 >= PlayersData[l_8].best_mineral_output * 2 / 3 && l_c != 8) {
            w = w * 2 / 3;
        }
        if (l_e0 < PlayersData[l_8].best_mineral_output / 2) {
            if (!l_124 && !(l_80 && l_2c == 2)) {
                w *= 2;
            }
        } else {
            if (!l_158 && l_c != 8) {
                w = w * 3 / 4;
            }
            if (l_3c && !l_124) {
                w /= 2;
            }
        }
    }

    // Defense needs (prio capped by the need), or the cost of supporting one more unit.
    // if (l_28) { ... } else { L_4fce99 (chunk 3) } ; join at L_4fcf6d (chunk 3)
    if (l_28) {
    // Mac witness: one test chain; plan 0 needs the ability and the base flag,
    // plan 1 the guard condition, then the plan-3 armor test is a separate if.
    if (l_2c != 2 && l_2c != 3
        && (l_2c != 0 || (has_abil(l_14, 0x8000) && (BaseCurrent->state & 0x200000)))
        && (l_2c != 1 || l_28 == 3
            || (l_5c + defense_limit >= l_f0
                && PlayersData[l_8].region_total_offensive_vehs[l_10] >= guard_check(l_8, l_10)))
        && (l_2c != 1 || ((!l_c || l_c == 7) && l_5c + defense_limit >= l_f0))) {
        if (l_28 == 3
            && (!(GameDataStateStorage.fields_.lock_masks_.human_mask_ & l_1c)
                || (BaseCurrent->governor & 0x1000))) {
            skip_governor_check = 1;
        }
        goto L_4fcf6d;
    }
    if (l_2c == 3 && PlayersData[l_8].best_armor_value > 1 && l_28 < 3) {
        w *= 2;
    }
    if (!l_5c && defense_limit < l_f0 && VehPrototypes[l_14].plan > 1) {
        w *= 2;
    }
    if (has_abil(l_14, 0x40000) && stack_check(l_4c, 6, 0x40000, -1, -1) < defense_limit / 2 - 1) {
        w /= 2;
    }
    if (has_abil(l_14, 0x200) && stack_check(l_4c, 6, 0x200, -1, -1) < defense_limit / 2 - 1) {
        w /= 2;
    }
    if (l_28 == 3) {
        mineral_cost = VehPrototypes[l_14].cost;
        w *= (mineral_cost + 1) / 2;
        if ((l_2c == 2 || PlayersData[l_8].best_armor_value == 1)
            && (l_14 < 64 || (VehPrototypes[l_14].flags & 4))) {
            score = 0;
            goto L_4fcf70;
        }
    }
    // falls into the rank cap at L_4fce6a/L_4fce6d (chunk 3)
    // ---- chunk 3: 0x4FCE6A-0x4FE99D ----
    // Unit loop, tail of the plan weighting (need == 3 handled by chunk 2): cap the rank.
    // Mac 0x1FC7D8-0x1FC7F8: an unconditional store of the smaller value (score reloaded on
    // the `<` arm) inside the l_74 test.
    if (l_74 < 2) {
        score = (score < 1 << (3 - l_28)) ? score : 1 << (3 - l_28);
    }
    goto L_4fcf70;
    } else {
    // Else-branch of chunk 2's `if (l_28)` (0x4fcc7b): no defense need.
    if (VehPrototypes[l_14].plan <= 9 && BaseCurrent->intake_2[RSC_MINERALS]
        && (VehPrototypes[l_14].plan != 7 || l_c != 7)) {
        // SUPPORT is read in each test (one CSE load, 0x4FCECC..0x4FCED5 builds
        // it in eax from [ebp-4]); a `support` local takes edx for the base (ap r90).
        int cons = BaseCurrent->consumption[RSC_MINERALS];
        int free_units, extra;
        if (PlayersData[l_8].soc_effect_pending.values_[SocialEffect::SUPPORT] >= 3) {
            free_units = BaseCurrent->population_size;
            extra = 1;
        } else if (PlayersData[l_8].soc_effect_pending.values_[SocialEffect::SUPPORT] <= -4) {
            free_units = 0;
            extra = 2;
        } else if (PlayersData[l_8].soc_effect_pending.values_[SocialEffect::SUPPORT] <= -3) {
            free_units = 0;
            extra = 1;
        } else if (PlayersData[l_8].soc_effect_pending.values_[SocialEffect::SUPPORT] == -2) {
            free_units = 1;
            extra = 1;
        } else {
            free_units = PlayersData[l_8].soc_effect_pending.values_[SocialEffect::SUPPORT] + 2;
            extra = 1;
        }
        if (BaseCurrentForcesSupported >= free_units) {
            cons += extra;
        }
        int t = (l_98 - (l_70 || l_cc) - l_60 + 3) * cons;
        w = (t * t / 9 + BaseCurrent->intake_2[RSC_MINERALS]) * w
               / BaseCurrent->intake_2[RSC_MINERALS];
    }
    }
L_4fcf6d:
L_4fcf70:
    if (PlayersData[l_8].region_flags[l_10] & 0x4200) {
        if (VehPrototypes[l_14].plan == 0 || VehPrototypes[l_14].plan == 1
            || VehPrototypes[l_14].plan == 4 || VehPrototypes[l_14].plan == 11
            || VehPrototypes[l_14].plan == 5) {
            w /= 2;
            if (l_c == 2 && (PlayersData[l_8].region_flags[l_10] & 0x4000)) {
                w /= 2;
            }
        }
    }
    if (l_138 && (!l_c || l_f8 > 0)) {
        if (unit_triad) {
            if (l_138 > 1) {
                w *= 2;
            }
        } else if (VehPrototypes[l_14].plan < 2) {
            w = (4 - l_138) * w / 4;
        }
    }
    if (Weapon[VehPrototypes[l_14].weapon_id].mode <= 2
        && has_fac_built(FAC_BIOENHANCEMENT_CENTER)) {
        w = (l_134 + 2) * w / (l_134 + 3);
    }
    if (PlayersData[l_8].enemy_air_attackers && PlayersData[l_8].enemy_air_attackers > PlayersData[l_8].extension_words_[PD_AIR_SUPERIORITY_UNITS]
        && PlayersData[l_8].enemy_air_attackers > PlayersData[l_8].extension_words_[PD_AIR_OFFENSIVE_UNITS]) {
        if (has_abil(l_14, 0x120)) {
            w /= 2;
        } else if (has_abil(l_14, 0x8000)) {
            w *= 2;
        } else if (!unit_triad && !l_2c) {
            w = w * 2 / 3;
        }
    }
    if (has_abil(l_14, 0x8000)) {
        if (!(PlayersData[l_8].extension_words_[PD_FLAGS_EXT] & 0x40)
            && !at_goal(l_8, 0x10, BaseCurrent->x, BaseCurrent->y)
            && !(BaseCurrent->state & 0x200000)) {
            // Mac 0x1FCB30: two updates, a_594 first.
            score += a_594[unit_triad + l_2c * 3];
            score += a_4bc[unit_triad + l_2c * 3];
        }
        if (!stack_check(l_4c, 15, -1, -1, -1)) {
            if (at_goal(l_8, 0x10, BaseCurrent->x, BaseCurrent->y)
                || (BaseCurrent->state & 0x200000)) {
                w /= 3;
            } else if (BaseCurrent->event & 0x100) {
                w = w * 2 / 3;
            }
            if (l_c <= 2) {
                w = w * 2 / 3;
            }
        }
        if ((l_13c >= 0 || l_f8 >= 0) && (!stack_check(l_4c, 15, -1, -1, -1) || !l_28)) {
            w = w * 2 / 3;  // tail shared with the else branch (0x4fd242)
        }
    } else if (l_f8 >= 0 && !l_28) {
        if (!l_2c) {
            w /= 2;
        } else if (l_2c == 1) {
            w = w * 2 / 3;
        }
    } else if (l_13c >= 0 && !l_28) {
        if (!l_2c) {
            w = w * 2 / 3;
        } else if (l_2c == 1) {
            w = w * 4 / 5;
        }
    }
    if (has_abil(l_14, 8) && (l_38 || l_c == 7)) {
        w = w * 2 / 3;
    }
    if (has_abil(l_14, 0x10)) {
        if (l_c != 7 && l_c) {
            w = w * 2 / 3;
        } else {
            w /= 2;
            if (!PlayersData[l_8].proto_id_active[l_14] && !PlayersData[l_8].proto_id_queue[l_14]) {
                w /= 2;
            }
        }
    }
    if (Weapon[VehPrototypes[l_14].weapon_id].offense_rating) {
        int worm = worm_mod(BaseIDCurrentSelected, l_8);
        int morale = morale_mod(BaseIDCurrentSelected, l_8,
                                Chassis[VehPrototypes[l_14].chassis_id].triad)
                     + PlayersData[l_8].soc_effect_pending.values_[SocialEffect::MORALE];
        if (l_2c == 2 && has_fac_built(FAC_CHILDREN_CRECHE)) {
            morale = max(morale, morale - PlayersData[l_8].soc_effect_pending.values_[SocialEffect::MORALE] + 1);
        }
        if (Weapon[VehPrototypes[l_14].weapon_id].offense_rating < 0 && l_14 < 64) {
            score += 2 - range(worm_mod(BaseIDCurrentSelected, l_8), 0, 2);
            if (morale > worm) {
                score += morale - worm;
            }
            w = w * 8 / range(worm - morale + 6, 1, 16);
            if (Players[l_8].rule_psi) {
                w = w * 100 / range(Players[l_8].rule_psi + 100, 50, 200);
            }
            if ((GameDataStateStorage.fields_.lock_masks_.human_mask_ & l_1c)
                && morale >= 0 && worm < 3) {
                score++;
                w *= 2;
            }
        } else {
            if (unit_triad != 2 && worm > morale + 1) {
                score++;
            }
            w = w * 8 / range(worm - morale + 8, 1, 16);
        }
    }
    {
        int armor = arm_strat(VehPrototypes[l_14].armor_id, l_8);
        // Own variable, not a scan web: the image adds the weapon strategy (esi) before
        // armor (edi) at 0x4FD520-0x4FD525; with scan, VC6 orders armor first.
        int weap;
        if (planet_buster2(l_14)) {
            weap = 50;
        } else {
            weap = weap_strat(VehPrototypes[l_14].weapon_id, l_8);
        }
        if (l_28 && (l_2c == 2 || l_2c == 3 || (l_2c == 1 && (l_c == 2 || l_c == 8)))) {
            armor *= 2;
        }
        // BUG(original): l_4c may be -1 (no defenders), Vehs[-1] is read then.
        w = w
               / (range(bit_count(VehPrototypes[l_14].ability_flags) + weap + armor, 1, 999)
                  * (Chassis[VehPrototypes[Vehs[l_4c].proto_id].chassis_id].speed
                         / Rules.move_rate_roads
                     + 1));
    }
    if (l_cc && l_c == 7 && VehPrototypes[l_14].plan <= 1 && !l_28) {
        switch (l_7c) {
        case 1:
            w /= 2;
            break;
        case 0:
            w = w * 2 / 3;
            break;
        }
        if (!a_594[unit_triad + l_2c * 3]) {
            w /= 2;
        }
    }
    if (faction_veh_count >= 0x100) {
        w *= 2;
    }
    if (l_30 && Weapon[VehPrototypes[l_14].weapon_id].offense_rating && l_2c != 2) {
        w /= 2;
    }
    if (l_3c) {
        w *= 2;
    }
    if (l_40 && VehPrototypes[l_14].plan != 9) {
        w *= (l_2c != 2) ? 8 : 2;
    }
    if (l_64) {
        if (VehPrototypes[l_14].plan <= 1) {
            w *= 2;
        }
        if (VehPrototypes[l_14].plan >= 3) {
            w /= 2;
        }
    }
    {
        int lost = base_lose_minerals(BaseIDCurrentSelected, l_14);
        if (lost > 0
            && (!(GameDataStateStorage.fields_.lock_masks_.human_mask_ & l_1c)
                || (!out_score && (BaseCurrent->governor & 0x80000000)))
            && l_c != 2) {
            mineral_cost = veh_cost(l_14, BaseIDCurrentSelected, NULL) * cost_factor(l_8, 1, -1);
            w = (lost + mineral_cost) * w / mineral_cost;
        }
    }
    if (l_6c == 1 && l_c != 7) {
        l_6c = 0;  // BUG(original): persists for the following units
    } else if (l_6c) {
        if (l_c > 2 && (VehPrototypes[l_14].plan != 2 || l_28)
            && (VehPrototypes[l_14].plan <= 3 || VehPrototypes[l_14].plan == 8
                || VehPrototypes[l_14].plan == 11)) {
            w /= l_6c + 1;
        } else if (VehPrototypes[l_14].plan == 7 && l_6c == 2) {
            w *= 2;
        }
    }
    score *= w;
    if (!skip_governor_check) {
        int s = score;
        if (GameDataStateStorage.fields_.lock_masks_.human_mask_ & l_1c) {
            // Governor permission the unit's plan needs (jump table 0x500018).
            // The Mac build has separate 0x800000 cases at 0x1FD3C0 and 0x1FD3DC.
            int mask = 0;
            switch (VehPrototypes[l_14].plan) {
            case 0:
                mask = 0x200;
                break;
            case 1:
                mask = (BaseCurrent->governor & 0x200) ? 0x200 : 0x1000;
                break;
            case 2:
                mask = 0x1000;
                break;
            case 3:
                mask = ((BaseCurrent->governor & 0x1000) && !VehPrototypes[l_14].chassis_id)
                    ? 0x1000 : 0x400000;
                break;
            case 4:
                mask = 0x2000;
                break;
            case 5:
                mask = 0x800;
                break;
            case 6:
                mask = 0x400;
                break;
            case 7:
                mask = 0x800000;
                break;
            case 8:
                mask = 0x20000;
                break;
            case 9:
                mask = 0x8000;
                break;
            case 10:
                mask = 0x800000;
                break;
            case 11:
                mask = 0x100000;
                break;
            }
            if (l_14 >= 64 && !(VehPrototypes[l_14].flags & 4)) {
                mask |= 0x80000;
            }
            if ((BaseCurrent->governor & mask) != mask) goto L_4fd8f6;
        }
        // Mac 0x1FD420-0x1FD448: the copy s (r22) is passed and incremented.
        if (out_score && base_claimed(l_14, s, l_64, l_3c, l_40, l_30)) {
            s += 100000;
        }
        if (s <= a_114[0]) {
            if (s >= a_114[0] && ((a_130[0] < 0 && l_28 < 3) || w >= unit_weight)) {
                score = 999999;
            } else {
                unit_weight = w;
                a_114[0] = s;
                a_130[0] = l_14;
            }
        }
    } else {
        l_90 = 0;
        if ((a_130[1] < 90000 && l_2c != 9 && l_2c != 8) || !VehPrototypes[l_14].plan
            || l_2c == 4 || l_2c == 6) {
            goto L_4fd8f6;
        }
    }
    if (score <= a_114[l_90 ? 2 : 1]) {
        a_114[l_90 ? 2 : 1] = score;
        a_130[l_90 ? 2 : 1] = l_14;
    }
L_4fd8f6:;
    }
    }

    // Facility loop: for (facility_id = 1; facility_id < 70; facility_id++); increment/test at 0x4ff11f (chunk 4).
    facility_id = 1;
    for (; facility_id < 70; facility_id++) {
    if (!facility_avail(facility_id, l_8, BaseIDCurrentSelected, 0)) continue;
    l_14 = 0;
    l_90 = 0;
    specialist_count = BaseCurrent->specialist_total - BaseCurrent->specialist_auto_count;
    bonus = l_40;
    best_weapon = 999;
    // The governor mask gains its facility bit with `|=` in each arm (Mac twin:
    // lis r20,1 here, ori/oris r20 at 0x259BE4, 0x259E98, 0x25A014, 0x25A0F0,
    // 0x25A7D8); VC6 folds each to an immediate store.
    need = 0x10000;
    w = 0x100;
    // Jump table 0x500048 through the byte index table 0x5000d8. Bodies past 0x4fe99d are
    // chunk 4's. Cases end in `break` (the end of the switch is 0x4fef49, chunk 4); the
    // image's shared tails are VC6 tail merges of identical `break` arms, which keep the
    // later copy (fusion/quantum lab, the `| l_40` 0-arm at 0x4fec33).
    switch (facility_id) {
    default:
        break;

    case FAC_HEADQUARTERS:
        if (l_c != 2
            && PlayersData[l_8].soc_effect_pending.values_[SocialEffect::EFFICIENCY] > -4
            && (!l_14c || (l_14c == 1 && BaseCurrent->queue_production_id[0] == -1))) {
            best_weapon = 3 - BaseCurrent->population_size / 5;
        }
        break;

    case FAC_CHILDREN_CRECHE: {
        // Image: `12 - ineff` is formed (esi) before the morale divisor is computed.
        best_weapon = 12 - ((PlayersData[l_8].soc_effect_pending.values_[SocialEffect::EFFICIENCY] > -4)
                          ? BaseCurrent->inefficiency[RSC_ENERGY] : 0);
        social_morale = PlayersData[l_8].soc_effect_pending.values_[SocialEffect::MORALE];
        best_weapon -= BaseCurrent->population_size * (l_c <= 2 ? 2 : 1)
                 / range((social_morale + (social_morale > 0 ? 1 : (social_morale < 0 ? -1 : 0)) + 6) / 2, 1, 999);
        if (!has_project(SP_CLONING_VATS, l_8) && BaseCurrent->surplus[RSC_MINERALS] > 2
            && best_weapon > 4) {
            best_weapon = 4;
        }
        if (Players[l_8].rule_morale
                + PlayersData[l_8].soc_effect_pending.values_[SocialEffect::MORALE] < 0
            && l_c == 2) {
            best_weapon /= 2;
        }
        best_weapon = range(best_weapon, 1, 12);
        if (!has_fac_built(FAC_RECYCLING_TANKS) && BaseCurrent->population_size < 5) {
            break;
        }
        if (BaseCurrent->inefficiency[RSC_ENERGY] < BaseCurrent->population_size / 2
            && BaseCurrent->inefficiency[RSC_ENERGY] < BaseCurrent->intake_2[RSC_ENERGY] / 2) {
            break;
        }
        bonus = l_40 * 2;
        break;
    }

    case FAC_RECYCLING_TANKS:
    case FAC_AQUAFARM:
    case FAC_SUBSEA_TRUNKLINE:
    case FAC_THERMOCLINE_TRANSDUCER: {
        score = l_60 - l_98 - l_58 + 4;
        if (facility_id != FAC_RECYCLING_TANKS) {
            score -= (Players[l_8].rule_flags & RFLAG_AQUATIC) ? 2 : 0;
        }
        if (l_c == 7) {
            score--;
        }
        if (l_c <= 2) {
            score++;
        }
        int thermal = BaseCurrent->state & 0x1000;
        if (thermal) {
            score -= ResourceInfo[4].energy;
        }
        int tidal = BaseCurrent->state & 0x2000;
        if (tidal) {
            score -= ResourceInfo[4].minerals;
        }
        if (l_38) {
            if ((BaseCurrent->state & 0x4000) && facility_id == FAC_AQUAFARM) {
                score /= 2;
            }
            if (tidal && facility_id == FAC_SUBSEA_TRUNKLINE) {
                score /= 2;
            }
            if (thermal && facility_id == FAC_THERMOCLINE_TRANSDUCER) {
                score /= 2;
            }
        }
        tally = 0;
        if (facility_id != FAC_RECYCLING_TANKS) {
            // l_6c holds the byte offset 4*index in the image (strength-reduced, 0..0x54).
            for (l_6c = 0; l_6c < 21; l_6c++) {
                int x = xrange(RadiusOffsetX[l_6c] + BaseCurrent->x);
                int y = RadiusOffsetY[l_6c] + BaseCurrent->y;
                if (on_map(x, y) && is_ocean(x, y)) {
                    if (facility_id == FAC_AQUAFARM) {
                        if (bit_at(x, y) & 0x8000) tally++;
                    } else if (facility_id == FAC_SUBSEA_TRUNKLINE) {
                        if (bit_at(x, y) & 0x10) tally++;
                    } else if (facility_id == FAC_THERMOCLINE_TRANSDUCER) {
                        if (bit_at(x, y) & 0x40) tally++;
                    }
                }
            }
            if (!tally) {
                best_weapon = 999;
                break;
            }
            score -= tally;
        }
        if (BaseCurrent->population_size < 5) {
            score--;
        }
        best_weapon = range(score, 1, 4);
        if (!(BaseCurrent->state & 0x1000000)
            && (l_c == 8
                || PlayersData[l_8].proto_id_active[0] + PlayersData[l_8].current_num_bases < 4)) {
            best_weapon *= 2;
        }
        if (!l_3c) break;
        if (!(BaseCurrent->state & 0x1000000) && l_c == 8) {
            goto L_4fef0c;  // the shared `bonus = 1` (chunk 4)
        }
        bonus = 2;
        break;
    }

    case FAC_PERIMETER_DEFENSE: {
        if (has_project(SP_CITIZENS_DEFENSE_FORCE, l_8)) break;
        l_90 = 1;
        int b = range(8 - BaseCurrent->population_size - (has_fac_built(FAC_HEADQUARTERS) ? 2 : 0),
                      1, 10);
        // Image: [ebp-0x68] is the induction pointer &PlayersData[i].region_total_bases[l_10].
        for (i = 1; i < 8; i++) {
            if (!has_treaty(l_8, i, 0x10)) {
                int t = has_treaty(l_8, i, 0x40020) | (PlayersData[i].integrity_blemishes >= 6);
                if (t) {
                    b -= PlayersData[i].region_total_bases[l_10] ? bit_count(t) : 1;
                    if (PlayersData[l_8].region_total_bases[l_10] == 1) {
                        b--;
                    }
                }
            }
        }
        if (PlayersData[l_8].planet_ecology >= 4) {
            b -= range(BaseCurrent->eco_damage / 10, 1, 4);
        }
        if (b < 1 && !l_28) {
            w = 0x80;
        }
        best_weapon = range(b, 1, 10);
        bonus = (l_30 && l_c == 2 && !l_28) | l_40;  // 0-arm merges with chunk 4's 0x4fec33
        break;
    }

    case FAC_TACHYON_FIELD:
    case FAC_FLECHETTE_DEFENSE_SYS: {
        l_90 = 1;
        int b = range(10 - BaseCurrent->population_size / 2
                          - (has_fac_built(FAC_HEADQUARTERS) ? 2 : 0),
                      1, 10);
        for (i = 1; i < 8; i++) {
            if (!has_treaty(l_8, i, 0x10)) {
                int t = has_treaty(l_8, i, 0x40020);
                if (t) {
                    b -= (GameDataStateStorage.fields_.lock_masks_.human_mask_ & (1 << i))
                             ? bit_count(t) : 1;
                }
            }
        }
        if (PlayersData[l_8].planet_ecology >= 4 && facility_id != FAC_FLECHETTE_DEFENSE_SYS) {
            b -= range(BaseCurrent->eco_damage / 10, 1, 4);
        }
        if (b < 1 && !l_28) {
            w = 0x80;
        }
        best_weapon = range(b, 1, 10);
        bonus = (l_30 && l_c == 2 && !l_28) | l_40;  // 0-arm merges with chunk 4's 0x4fec33
        break;
    }

    case FAC_ENERGY_BANK:
        best_weapon = range((6 - l_98) * 2 - BaseCurrent->intake_2[RSC_ENERGY] / 2, 1, 10);
        if (!has_fac_built(FAC_RECYCLING_TANKS) && BaseCurrent->population_size < 5) {
            break;
        }
        bonus = l_40 * 2;
        break;

    case FAC_HAB_COMPLEX:
    case FAC_HABITATION_DOME: {
        int lim = ((facility_id == FAC_HAB_COMPLEX) ? Rules.pop_limit_sans_hab_complex
                                             : Rules.pop_limit_sans_hab_dome)
            - Players[l_8].rule_population;
        if (has_project(SP_ASCETIC_VIRTUES, l_8)) {
            lim += 2;
        }
        if ((BaseCurrent->surplus[RSC_NUTRIENTS] + 1) / range(Rules.nutrient_req_citizen, 1, 10)
                + BaseCurrent->population_size
            >= lim) {
            best_weapon = range(lim
                                  - (Rules.nutrient_req_citizen / 2 + BaseCurrent->surplus[RSC_NUTRIENTS])
                                        / range(Rules.nutrient_req_citizen, 1, 10)
                                  - BaseCurrent->population_size + 4,
                              1, 10);
            if (l_c > 2) {
                best_weapon /= 2;
            }
        }
        if (has_project(SP_CLONING_VATS, l_8)) {
            best_weapon /= 2;
        }
        bonus = l_40 | l_64;
        if (BaseCurrent->population_size < lim) break;
        if (!l_30) {
            bonus *= 2;
        }
        // Image: the call is followed by `jmp 0x4feda1`, a tail shared with chunk 4's
        // `if (has_project(...)) value /= 2;` (sky hydro lab).
        if (aah_ooga(l_8, l_8)) {
            best_weapon /= 2;
        }
        break;
    }

    case FAC_RECREATION_COMMONS:
        if (l_74 < 2) {
            best_weapon = (has_project(SP_VIRTUAL_WORLD, l_8) ? 6 : 7) - (l_74 + 2) * specialist_count;
            bonus = l_40 | l_3c;
            if (PlayersData[l_8].diff_level > 3 && l_3c) {
                bonus = 2;
            }
            if (has_project(SP_CLONING_VATS, l_8)) {
                best_weapon /= 2;
            }
        } else {
            need = 0;
            best_weapon = -10;
        }
        break;

    case FAC_HOLOGRAM_THEATRE:
        if (l_74 < 2) {
            best_weapon = 8 - (l_74 + 2) * specialist_count;
            if (has_project(SP_CLONING_VATS, l_8)) {
                best_weapon /= 2;
            }
        } else {
            need = 0;
            best_weapon = -8;
        }
        break;

    case FAC_RESEARCH_HOSPITAL:
        if (l_74 < 2) {
            best_weapon = range((5 - l_58 - stack_check(l_4c, 2, 12, l_8, -1)) * 2
                                  - BaseCurrent->intake_2[RSC_ENERGY] / 4,
                              1, 10);
            bonus = l_3c;
        } else {
            need = 0;
            best_weapon = -4;
        }
        break;

    case FAC_NANOHOSPITAL:
        if (l_74 < 2) {
            best_weapon = range((6 - l_58 - stack_check(l_4c, 2, 12, l_8, -1)) * 2
                                  - BaseCurrent->intake_2[RSC_ENERGY] / 5,
                              1, 10);
            bonus = l_3c;
        } else {
            need = 0;
            best_weapon = -2;
        }
        break;

    case FAC_PARADISE_GARDEN:
        if (l_74 < 2) {
            best_weapon = 8 - specialist_count;
        } else {
            need = 0;
            best_weapon = -6;
        }
        break;

    case FAC_NETWORK_NODE:
        best_weapon = range((5 - l_58 - stack_check(l_4c, 2, 12, l_8, -1)) * 2
                              - BaseCurrent->intake_2[RSC_ENERGY] / 3,
                          1, 10);
        if (has_project(SP_VIRTUAL_WORLD, l_8)) {
            if (l_74 < 2) {
                int v = 6 - (l_74 + 2) * specialist_count;
                if (best_weapon >= v) {
                    best_weapon = v;
                }
            } else {
                need = 0;
                best_weapon = -10;
            }
        }
        bonus = (has_project(SP_VIRTUAL_WORLD, l_8) ? 3 : 1) * l_3c;
        break;

    case FAC_BIOLOGY_LAB: {
        best_weapon = (5 - l_58 - l_a4) * 2;
        if (Players[l_8].rule_psi > 0) {
            best_weapon = best_weapon * 100 / range(Players[l_8].rule_psi + 100, 50, 200);
            l_14 = l_70;
        }
        social_morale = PlayersData[l_8].soc_effect_pending.values_[SocialEffect::MORALE];
        if (social_morale < 0) {
            best_weapon = (social_morale - 1) / 2 + best_weapon / 2;
            l_14 = l_70;
        }
        if (l_3c
            || (l_30 && social_morale < 0 && l_c != 2 && !(PlayersData[l_8].region_flags[l_10] & 0x4000))) {
            bonus = 1;
            break;
        }
    }
        // `bonus = 0; break;` (0x4fe410). The later cases write their own `bonus = 0;
        // break;` arms (VC6 cross-jumps them here); each written copy counts for bonus's
        // reference total, which puts bonus in ebx as in the image (round 42b).
        bonus = 0;
        break;

    case FAC_SKUNKWORKS:
        best_weapon = (l_ec - l_60) * 2 + 6
                    - ((GameDataStateStorage.fields_.lock_masks_.human_mask_ & l_1c) ? 0 : l_7c)
                    + l_120;
        need |= 0x80000;
        if (has_fac_built(FAC_COMMAND_CENTER)) {
            best_weapon--;
        }
        if (has_fac_built(FAC_BIOENHANCEMENT_CENTER)) {
            best_weapon--;
        }
        // Image: the two stores follow the range call and the arm keeps its own
        // `mov esi, eax` (it is not merged into the psi gate's tail).
        best_weapon = PlayersData[l_8].best_mineral_output * best_weapon / range(l_e0, 1, 999);
        bonus = l_3c;
        l_14 = 1;
        break;

    case FAC_FUSION_LAB:
        best_weapon = range((6 - l_58) * 2 - BaseCurrent->intake_2[RSC_ENERGY] / 3, 1, 12);
        bonus = l_40 | l_3c;
        break;

    case FAC_QUANTUM_LAB:
        best_weapon = range((6 - l_58) * 2 - BaseCurrent->intake_2[RSC_ENERGY] / 4, 1, 12);
        bonus = l_40 | l_3c;
        break;

    case FAC_TREE_FARM:
        if (aah_ooga(l_8, l_8)) {
            l_84 *= 2;
        }
        best_weapon = range(12 - (l_84 + 2) / 4 - (BaseCurrent->eco_damage + 1) / 2
                              - BaseCurrent->intake_2[RSC_ENERGY] / 3,
                          1, 10);
        break;

    case FAC_HYBRID_FOREST:
        best_weapon = range(12 - (l_84 + 2) / 4 - (BaseCurrent->eco_damage + 2) / 3
                              - BaseCurrent->intake_2[RSC_ENERGY] / 4,
                          1, 10);
        break;

    case FAC_COVERT_OPS_CENTER:
        // The image extracts the bit with `shr ecx,3` (0x4FE5CA): the flag
        // test is the masked ternary, not a signed `>> 3` of the int word.
        best_weapon = (2 - ((PlayersData[l_8].extension_words_[PD_FLAGS_EXT] & 8) ? 1 : 0)) * 5;
        break;

    case FAC_GEOSYNC_SURVEY_POD:
        best_weapon = 7;
        // BUG(original): adjusts l_4c (this base's stack id) instead of value.
        if (PlayersData[l_8].ai_growth) {
            l_4c++;
        }
        if (PlayersData[l_8].ai_tech) {
            l_4c--;
        }
        if (PlayersData[l_8].ai_wealth) {
            l_4c -= 3;
        }
        if (PlayersData[l_8].ai_power) {
            l_4c--;
        }
        break;

    case FAC_COMMAND_CENTER:
    case FAC_BIOENHANCEMENT_CENTER:
    case FAC_BROOD_PIT: {
        // Both arms store the facility count at [ebp-0x68] (0x4FE643 and 0x4FE64E).
        // The Mac keeps this temporary in r20 at 0x1F7208.
        need |= 0x200;
        l_90 = 1;
        l_14 = 1;
        int center_count;
        if (facility_id == FAC_COMMAND_CENTER) {
            center_count = l_11c;
        } else {
            center_count = l_134;
        }
        best_weapon = l_120 + (l_58 - l_60) * 2 + 5;
        if (facility_id == FAC_BROOD_PIT) {
            best_weapon += 5;
        } else {
            best_weapon += center_count;
        }
        if (!(GameDataStateStorage.fields_.lock_masks_.human_mask_ & l_1c)) {
            best_weapon -= l_7c * 2;
        }
        int v = (fac_maint(facility_id, l_8) + 4) * best_weapon / 4;
        if (Players[l_8].rule_psi > 0) {
            v = (Players[l_8].rule_psi + 100) * v / 100;
        }
        if (facility_id == FAC_COMMAND_CENTER && !center_count && l_c != 7
            && PlayersData[l_8].region_total_bases[l_10] >= 4) {
            v /= 2;
        }
        best_weapon = range(v, 1, 99);
        if (PlayersData[l_8].region_total_combat_vehs[l_10]
                < PlayersData[l_8].region_total_bases[l_10] * 2
            || (PlayersData[l_8].region_flags[l_10] & 0x4000)
            || (GameDataStateStorage.fields_.turn_current_num_ >= 100
                && PlayersData[l_8].region_total_bases[l_10] <= 8 && l_c != 7)) {
            bonus = 0;
            break;
        }
        bonus = l_30;
        break;
    }

    case FAC_NAVAL_YARD:
        if (naval_base(BaseIDCurrentSelected)) {
            need |= 0x400;
            l_90 = 1;
            // BUG(original): base_id holds the base loop index of chunk 0 here (stale base).
            int c = (l_58 - l_7c - l_60 + l_a4) * 2 + 24 - Bases[base_id].population_size / 3
                    - PlayersData[l_8].enemy_naval_reactor_total - l_15c / 2 + l_118;
            if (l_c == 7) {
                c /= 2;
            }
            best_weapon = range(c, 1, 24);
            if (Players[l_8].rule_flags & 0x100) {
                best_weapon /= 3;
            }
        }
        goto L_4feef7;  // chunk 4's identical tail at 0x4feef7

    case FAC_AEROSPACE_COMPLEX: {
        need |= 0x800;
        l_90 = 1;
        l_14 = 1;
        // BUG(original): base_id holds the base loop index of chunk 0 here (stale base).
        int c = (l_58 - PlayersData[l_8].enemy_air_attackers - l_7c + l_a4) * 2
                - Bases[base_id].population_size / 3 - PlayersData[l_8].enemy_missiles
                + (8 - l_60) * 3 - l_164 / 3 + aerospace_count;
        if (l_c == 7) {
            c /= 2;
        }
        if (BaseCurrent->state & 0x100000) {
            c /= 2;
        }
        if (l_100 < 2) {
            c *= 2;
        }
        best_weapon = range(c, 1, 24);
        // Image: `test` here, then `jmp 0x4fef06` (chunk 4's jne L_4fe410 / bonus = 1).
        if (!l_30 || l_c == 2 || (PlayersData[l_8].region_flags[l_10] & 0x4000)) {
            bonus = 0;
            break;
        }
        bonus = 1;
        break;
    }

    case FAC_PRESSURE_DOME:
        if (alt_at(BaseCurrent->x, BaseCurrent->y) != 3) break;
        if (alt_detail_at(BaseCurrent->x, BaseCurrent->y) - MapSeaLevel
            < (int)AltNatural[3] + GameDataStateStorage.fields_.climate_sea_level_delta_) {
            best_weapon = -16;
            break;
        }
        // Falls through into chunk 4 (0x4fe99d), the rest of this case.
    // ---- chunk 4: 0x4FE99D-0x4FFFB8 ----
    // We are inside the facility loop (for facility_id = 1..69) and inside the
    // switch (facility_id) whose dispatch is at 0x4fd97c (chunk 3). `value` is esi
    // (999 by default), `bonus` is ebx (l_40 by default), both set by chunk 3.

        // case FAC_PRESSURE_DOME (26), continued from chunk 3 (0x4fe949):
        // the base is below the current sea level.
        if (PlayersData[l_8].flags & 0x80000) {
            best_weapon = 0;
            break;
        }
        for (i = 0; i < 64; i++) {
            if (base_project(i) == BaseIDCurrentSelected) {
                // This base holds a secret project.
                if (alt_detail_at(BaseCurrent->x, BaseCurrent->y) - MapSeaLevel
                    < (int)(WorldBuilder.sea_level_rises
                            + GameDataStateStorage.fields_.climate_sea_level_delta_
                            + AltNatural[3])) {
                    best_weapon = range(8 - BaseCurrent->population_size / 3,
                        (GameDataStateStorage.fields_.lock_masks_.human_mask_ & l_1c) ? 4 : 2,
                        8);
                } else {
                    best_weapon = range(20 - BaseCurrent->population_size / 2,
                        (GameDataStateStorage.fields_.lock_masks_.human_mask_ & l_1c) ? 6 : 4,
                        12);
                }
                // Leaves the loop to the case's own `break` (the original's spelling: with a
                // `goto` to a user label here, robotic's 0-arm does not host the shared tail).
                break;
            }
        }
        break;

    case FAC_SUBSPACE_GENERATOR:
        if (Players[l_8].rule_flags & RFLAG_ALIEN) {
            if (generators(l_8, NULL) < Rules.subspace_generators_needed) {
                // BUG(original): base_id is the stale base-loop index (Bases[base count]),
                // not the current base.
                if (Bases[base_id].population_size >= Rules.size_base_subspace_gen) {
                    best_weapon = 1;
                } else if (Bases[base_id].population_size >= Rules.size_base_subspace_gen * 4 / 5) {
                    best_weapon = 6;
                }
            }
        }
        break;

    case FAC_GENEJACK_FACTORY:
        if (GameDataStateStorage.fields_.lock_masks_.human_mask_ & l_1c) {
            break;
        }
        best_weapon = range((BaseCurrent->drone_total - BaseCurrent->talent_total
                       - has_fac_built(FAC_BROOD_PIT)) * 2 + 16
                      - BaseCurrent->intake_1[RSC_MINERALS]
                      - PlayersData[l_8].soc_effect_pending.values_[SocialEffect::POLICE],
                      1, 16);
        if (!l_30 || l_c <= 2) {
            bonus = 0;
            break;
        }
        bonus = 1;
        break;

    case FAC_PUNISHMENT_SPHERE:
        if (GameDataStateStorage.fields_.lock_masks_.human_mask_ & l_1c) {
            break;
        }
        if (PlayersData[l_8].soc_effect_pending.values_[SocialEffect::POLICE]
                + has_fac_built(FAC_BROOD_PIT) * 2 <= 0
            && BaseCurrent->drone_total >= 2
            && l_c <= 2
            && PlayersData[l_8].soc_effect_pending.values_[SocialEffect::ECONOMY] > 1
            && (BaseCurrent->assimilation_turns_left || !l_140)) {
            best_weapon = range((8 - BaseCurrent->drone_total) * 2 - BaseCurrent->population_size / 2,
                          1, 16);
            bonus = l_30;  // arm-order lever (gt2): the store at the end of both arms, tail-merged
        } else {
            bonus = l_30;
        }
        break;

    case FAC_ROBOTIC_ASSEMBLY_PLANT:
        best_weapon = range(10 - BaseCurrent->intake_1[RSC_MINERALS], 1, 10);
        // The image materializes the condition (ebx = 1 / ebx = 0, then `or ebx, l_40`);
        // its 0-arm (0x4fec33) is the merged tail of the perimeter/tachyon cases too.
        bonus = (l_30 && l_c > 2) | l_40;
        // The image's single shared 0-arm copy is this case's (0x4fec33). It hosts only when the
        // pressure-dome loop leaves by `break` and the switch end carries at most one user
        // label (two or more, referenced or not, move the host to perimeter; BACKEND 9.3c).
        break;

    // The image places case 21's body before case 20's; the two are identical.
    case FAC_QUANTUM_CONVERTER:
        best_weapon = range(10 - BaseCurrent->intake_1[RSC_MINERALS] / 2, 1, 10);
        break;

    case FAC_NANOREPLICATOR:
        best_weapon = range(10 - BaseCurrent->intake_1[RSC_MINERALS] / 2, 1, 10);
        break;

    case FAC_CENTAURI_PRESERVE:
    case FAC_TEMPLE_OF_PLANET:
        best_weapon = 11 - BaseCurrent->eco_damage;
        if (Players[l_8].rule_psi > 0) {
            best_weapon = best_weapon * 100 / range(Players[l_8].rule_psi + 100, 50, 200);
            l_14 = l_70;
        }
        social_morale = PlayersData[l_8].soc_effect_pending.values_[SocialEffect::MORALE];
        if (social_morale < 0) {
            best_weapon = (social_morale - 1) / 2
                    + best_weapon / 2;
            l_14 = l_70;
            bonus = (l_30 && !(PlayersData[l_8].region_flags[l_10] & 0x4000)) | l_40;
        }
        best_weapon = range(best_weapon, 1, 12);
        break;

    case FAC_SKY_HYDRO_LAB:
    case FAC_NESSUS_MINING_STATION:
    case FAC_ORBITAL_POWER_TRANS:
    {
        int sat = facility_id - FAC_SKY_HYDRO_LAB;
        if (PlayersData[l_8].satellites_[sat]
            < BaseCurrent->population_size) {
            best_weapon = range((PlayersData[l_8].satellites_[sat]
                           + (4 - l_98) * 2 + l_60) * 2 - BaseCurrent->population_size,
                          2, 16);
            if (facility_id == FAC_SKY_HYDRO_LAB && has_project(SP_CLONING_VATS, l_8)) {
                best_weapon = best_weapon / 2;
            }
        }
    }
        break;

    case FAC_ORBITAL_DEFENSE_POD:
        {
            int best = 1;  // ebx: largest enemy planet-buster / ODP threat
            need |= 0x2000;
            l_90 = 1;
            for (rival_faction = 1; rival_faction < 8; rival_faction++) {
                if (rival_faction != l_8) {
                    if (!has_treaty(l_8, rival_faction, 1)) {
                        if (best <= (PlayersData[rival_faction].major_atrocities
                                         ? PlayersData[rival_faction].planet_busters
                                         : (PlayersData[rival_faction].planet_busters + 1) / 2)) {
                            best = PlayersData[rival_faction].major_atrocities
                                       ? PlayersData[rival_faction].planet_busters
                                       : (PlayersData[rival_faction].planet_busters + 1) / 2;
                        }
                        if (has_treaty(l_8, rival_faction, 0x30)
                            || (GameDataStateStorage.fields_.lock_masks_.human_mask_
                                & (1 << rival_faction))) {
                            if (best <= PlayersData[rival_faction].satellites_[3]) {
                                best = PlayersData[rival_faction].satellites_[3];
                            }
                        }
                    }
                }
            }
            if (PlayersData[l_8].satellites_[3] < best + 2) {
                best_weapon = range((PlayersData[l_8].satellites_[3] - best) * 2 + 12
                              - BaseCurrent->population_size, 1, 12);
                if (!PlayersData[GameDataStateStorage.fields_.top_human_faction_].planet_busters
                    && !PlayersData[GameDataStateStorage.fields_.top_human_faction_].major_atrocities
                    && PlayersData[GameDataStateStorage.fields_.top_human_faction_].satellites_[3]
                           <= PlayersData[l_8].satellites_[3]) {
                    best_weapon *= 2;
                }
            }
        }
        l_14 = 1;
        // Shared tail; chunk 3's FAC_NAVAL_YARD case jumps here.
L_4feef7:
        if (!l_30 || l_c != 7) {
            bonus = 0;
            break;
        }
L_4fef0c:
        bonus = 1;
        break;

    case FAC_PSI_GATE:
        best_weapon = range((climactic_battle() ? 2 : 4) - at_climax(l_8) - l_154, 0, 4);
        break;
    }   // end of switch (facility_id)
    {
        int lost = base_lose_minerals(BaseIDCurrentSelected, -facility_id);
        if (lost > 0
            && (!(GameDataStateStorage.fields_.lock_masks_.human_mask_ & l_1c)
                || ((BaseCurrent->governor & 0x80000000) && !out_score))) {
            mineral_cost = cost_factor(l_8, 1, -1) * Facility[facility_id].cost;
            if (mineral_cost) {
                w = (lost + mineral_cost) * w / mineral_cost;
            }
        }
    }
    score = best_weapon * w * 32 / ((l_98 - l_60 + 3) * (bonus + 1));
    if ((l_14 != 0) != (l_70 != 0) || (l_70 && l_28)) {
        score *= 2;
    }
    if (l_c == 2 || (PlayersData[l_8].region_flags[l_10] & 0x4000)) {
        score *= 2;
    }
    if (l_c <= 2 && !l_90) {
        score *= 2;
    }
    if (l_f8 >= 0 && !l_90
        && (l_7c > 0
            || ((GameDataStateStorage.fields_.lock_masks_.human_mask_ & (1 << l_f8))
                && (l_7c >= 0 || has_treaty(l_8, l_f8, 0x20))))) {
        score *= 2;
    }
    for (i = 0; i < 2; i++) {
        int s = score;
        int slot;
        if (i == 0) {
            if (GameDataStateStorage.fields_.lock_masks_.human_mask_ & l_1c) {
                if (!(BaseCurrent->governor & 0x10000)) {
                    continue;
                }
                if ((BaseCurrent->governor & need) != need) {
                    s += 100000;
                }
                if (out_score && base_claimed(-facility_id, s, l_64, l_3c, l_40, l_30)) {
                    s += 100000;
                }
            }
        }
        // Mac 0x1FF76C retests i after the block (`i ? (l_90 ? 2 : 1) : 0`); VC6
        // threads the i != 0 edge into the l_90 arm and lays it out of line at
        // 0x4FF26E, as in the image.
        slot = i ? (l_90 ? 2 : 1) : 0;
        if (s < a_114[slot]) {
            a_114[slot] = s;
            a_130[slot] = -facility_id;
        }
    }
    }   // end of the facility loop (for facility_id = 1; facility_id < 70; facility_id++), opened in chunk 3

    // Secret projects.
    if (skip_projects) {
        goto L_4ffea4;
    }
    if ((!l_b0
         || (PlayersData[l_8].region_base_plan[l_10] <= 2
             && l_d4 >= (PlayersData[l_8].region_base_plan[l_10] != 2) + 1))
        && (!(GameDataStateStorage.fields_.lock_masks_.human_mask_ & l_1c)
            || (BaseCurrent->governor & 0xDFBE00) != 0x40000)) {
        if (PlayersData[l_8].region_base_plan[l_10] == 2
            || BaseCurrent->population_size < 3
            || l_28 >= 2
            || (l_28 && l_88 <= 1
                && !(GameDataStateStorage.fields_.lock_masks_.human_mask_ & l_1c))
            || l_e0 < BaseCurrent->population_size * 2
            || BaseCurrent->drone_total > BaseCurrent->talent_total
            || (BaseCurrent->state & 2)
            || (BaseCurrent->drone_total
                && BaseCurrent->drone_total >= BaseCurrent->talent_total
                && BaseCurrent->specialist_total > BaseCurrent->specialist_auto_count
                && BaseCurrent->population_size < 8)
            || (BaseCurrent->population_size <= (max_population + 1) / 2
                && l_e0 <= (PlayersData[l_8].best_mineral_output + 1) / 2)) {
            goto L_4ffea4;
        }
        if ((l_c == 7 ? PlayersData[l_8].current_num_bases
                      : PlayersData[l_8].region_total_bases[l_10]) - l_d4 * 3
            < (l_c == 8) - l_3c - l_58 + l_60 + 3) {
            goto L_4ffea4;
        }
    }
    // base_id (dead parameter slot) is the project index here.
    for (base_id = 0; base_id < 64; base_id++) {
        int cap;
        // The image keeps the project's facility id (`lea esi, [eax + 0x46]`,
        // 0x4FF2CE) as a value and indexes Facility by it (esi*48 at 0x4FF319);
        // Mac 0x1FFA40 holds it in r24 the same way. A folded `base_id + 70` index
        // costs 160 rows. The three cost reads use it too (`imul r, [esi + cost]` at
        // 0x4FF94A, 0x4FF9AD, 0x4FFAB8). The negated project ids are `-fac_id`: VC6
        // rematerializes fac_id from [ebp+8] (`add/lea +0x46; neg`, 0x4FFB09, 0x4FFDB4,
        // 0x4FFE34) where `-(base_id + 70)` folds to `-70 - base_id` and is CSE'd into
        // one reloaded temp; Mac 0x200138 `neg r23, r24` negates fac_id too.
        int fac_id = base_id + FacilitySPStart;
        if (!facility_avail(fac_id, l_8, BaseIDCurrentSelected, 0)) {
            continue;
        }
        if (!(GameDataStateStorage.fields_.lock_masks_.human_mask_ & l_1c)
            && GameDataStateStorage.fields_.diff_level_current_ < 3
            && Facility[fac_id].preq_tech >= 0
            && !(GameDataStateStorage.fields_.game_tech_achieved_[Facility[fac_id].preq_tech]
                 & GameDataStateStorage.fields_.lock_masks_.human_mask_)) {
            continue;
        }
        l_14 = 0;
        project_in_production = a_694[base_id] & l_1c;
        // Projects are grouped by eight consecutive project IDs.
        project_count = a_3e4[base_id / 8];
        const PlayerData *owner = &PlayersData[l_8];
        int project_bias = l_d4 * 2 + 8
               - Facility[fac_id].sp_ai_fight * l_7c
               - Facility[fac_id].sp_ai_power * l_60
               - Facility[fac_id].sp_ai_wealth * l_98
               - Facility[fac_id].sp_ai_tech * l_58
               - Facility[fac_id].sp_ai_growth * l_a4
               - (owner->ranking >= 5)
               - BaseCurrent->population_size;
        score = l_148 / 2 + project_count + (project_bias - GameDataStateStorage.fields_.turn_current_num_ / 40) + nearby_enemy_units;
        weight = 0x100;
        int project_penalty = l_40;
        if (l_3c) {
            project_penalty = 2;
        }
        if (base_id == SP_PLANETARY_TRANS_SYS || base_id == SP_HUMAN_GENOME_PROJ) {
            if (l_c == 8) {
                weight = 0xAA;
            }
        }
        if (base_id == SP_HUMAN_GENOME_PROJ) {
            if (Players[l_8].rule_talent
                || owner->soc_effect_pending.values_[SocialEffect::TALENT] > 0) {
                weight *= 2;
            }
        }
        if (base_id == SP_XENOEMPATYH_DOME || base_id == SP_PHOLUS_MUTAGEN
            || base_id == SP_DREAM_TWISTER || base_id == SP_NEURAL_AMPLIFIER) {
            weight = (Players[l_8].rule_morale
                      + owner->soc_effect_pending.values_[SocialEffect::MORALE] + 8)
                     * weight / 8;
        }
        if (base_id == SP_HUMAN_GENOME_PROJ || base_id == SP_VIRTUAL_WORLD
            || base_id == SP_LONGEVITY_VACCINE || base_id == SP_CLINICAL_IMMORTALITY
            || base_id == SP_TELEPATHIC_MATRIX) {
            if (Players[l_8].rule_talent) {
                weight = weight * 3 / 2;
            }
            if (Players[l_8].rule_drone) {
                weight /= 2;
            }
        }
        if (base_id == SP_CITIZENS_DEFENSE_FORCE) {
            l_14 = l_70;
            for (i = 0; i < Players[l_8].faction_bonus_count; i++) {
                if ((Players[l_8].faction_bonus_id[i] == 2 && Players[l_8].faction_bonus_val1[i] == 4)
                    || (Players[l_8].faction_bonus_id[i] == 12 && Players[l_8].faction_bonus_val1[i] == 4)) {
                    break;
                }
            }
            if (i < Players[l_8].faction_bonus_count) {
                continue;
            }
        }
        if (base_id == SP_COMMAND_NEXUS || base_id == SP_CITIZENS_DEFENSE_FORCE) {
            if (PlayersData[l_8].region_flags[l_10] & 0x40) {
                weight /= 2;
            } else if (PlayersData[l_8].region_flags[l_10] & 0x20) {
                weight = weight * 2 / 3;
            }
        }
        if ((base_id == SP_MARITIME_CONTROL_CENTER || base_id == SP_WEATHER_PARADIGM) && l_c == 7) {
            weight /= 2;
        }
        if (base_id == SP_HUNTER_SEEKER_ALGO) {
            if (!PlayersData[l_8].ai_power) {
                weight /= 2;
            }
            if (PlayersData[l_8].ai_tech) {
                weight /= 2;
            }
            if (PlayersData[l_8].soc_effect_base.values_[SocialEffect::PROBE] < 0) {
                weight /= 2;
            }
            if (PlayersData[l_8].soc_effect_base.values_[SocialEffect::PROBE] > 0) {
                weight *= 2;
            }
        }
        if (base_id == SP_NETHACK_TERMINUS) {
            if (PlayersData[l_8].extension_words_[PD_FLAGS_EXT] & 8) {
                weight /= 2;
            }
        }
        if ((base_id == SP_PLANETARY_ENERGY_GRID || base_id == SP_MANIFOLD_HARMONICS)
            && PlayersData[l_8].ai_wealth) {
            weight /= 2;
        }
        if (base_id == SP_CLOUDBASE_ACADEMY) {
            if (PlayersData[l_8].region_flags[l_10] & 0x40) {
                weight /= 2;
            } else if (PlayersData[l_8].region_flags[l_10] & 0x20) {
                weight = weight * 2 / 3;
            }
        }
        if (base_id == SP_PLANETARY_DATALINKS) {
            // Includes the own faction.
            for (i = 1; i < 8; i++) {
                if (PlayersData[i].tech_ranking >= PlayersData[l_8].tech_ranking) {
                    weight = weight * 7 / 8;
                }
            }
        }
        if (base_id == SP_EMPATH_GUILD) {
            for (i = 1; i < 8; i++) {
                if (l_8 != i) {
                    weight = (has_treaty(l_8, i, 8) ? 9 : 7) * weight / 8;
                }
            }
            if (GameDataStateStorage.fields_.governor_faction_ == l_8) {
                weight /= 2;
            }
            if (PlayersData[l_8].ranking == 7) {
                weight /= 2;
            }
            for (i = 0; i < Players[l_8].faction_bonus_count; i++) {
                if (Players[l_8].faction_bonus_id[i] == 11) {
                    weight /= 2;
                    break;
                }
            }
        }
        if (!l_b0 && base_id < SP_VOICE_OF_PLANET
            && (l_c == 2 || (PlayersData[l_8].region_flags[l_10] & 0x4000))) {
            weight *= 2;
        }
        if (base_id == SP_VOICE_OF_PLANET && !l_dc
            && (GameDataStateStorage.fields_.game_rules_ & 0x800)) {
            weight /= 2;
            if (Facility[fac_id].preq_tech >= 0) {
                // The rival counter shares [ebp-0x5c] with the earlier stack_check result
                // in the image (0x4FF681, 0x4FF813, 0x4FF823).
                for (rival_faction = 1; rival_faction < 8; rival_faction++) {
                    // Image 0x4FF684 `cmp eax,[ebp-8]; je` to the increment: a separate
                    // continue test keeps l_8 out of a register across <VOICE/VOICE.
                    if (rival_faction == l_8) {
                        continue;
                    }
                    if (PlayersData[rival_faction].ranking > PlayersData[l_8].ranking) {
                        if (!has_tech(Facility[fac_id].preq_tech, rival_faction)) {
                            weight /= 2;
                        } else {
                            weight *= 2;
                        }
                    }
                }
            }
        }
        if (!project_count && !l_d4) {
            weight /= 4;
        }
        if (base_id == SP_ASCENT_TO_TRANSCENDENCE && !l_dc
            && l_e0 >= PlayersData[l_8].best_mineral_output / 2) {
            weight /= 4;
        }
        clear();
        says(Players[l_8].filename);
        CharUpperA(StringTemp);
        if (!strcmp(StringTemp, "CARETAKE") && base_id == SP_ASCENT_TO_TRANSCENDENCE) {
            score = 99;
            weight = 0x400;
        }
        score = range(score, 1, 99);
        // The original reuses the aerospace count slot for the project score
        // (0x4FFA96, 0x4FFD60) and the population maximum slot for the ID (0x4FFCC2, 0x4FFD08).
        int project_score = score * weight * 32;
        int project_item = -fac_id;
        {
            int lost = base_lose_minerals(BaseIDCurrentSelected, project_item);
            if (lost > 0
                && (!(GameDataStateStorage.fields_.lock_masks_.human_mask_ & l_1c)
                    || (!out_score && (BaseCurrent->governor & 0x80000000)))) {
                mineral_cost = cost_factor(l_8, 1, -1) * Facility[fac_id].cost;
                weight = (lost + mineral_cost) * weight / mineral_cost;  // no zero test here
            }
        }
        weight = (PlayersData[l_8].best_mineral_output + 8) * score * weight * 32
                 / ((l_58 - l_60 + 3) * (l_e0 + 8));
        if (l_14 != l_70) {
            int cost = cost_factor(l_8, 1, -1) * Facility[fac_id].cost + 1;
            weight += (cost - BaseCurrent->minerals_accumulated) * weight / cost;
        }
        bonus = project_in_production ? 2 : l_dc + 1;
        weight = weight * bonus * 1024 / (PlayersData[l_8].energy_reserves + 1024);
        const Base *current = BaseCurrent;
        weight = weight * 8
                 / (range(current->surplus[RSC_MINERALS]
                          / (GameDataStateStorage.fields_.turn_current_num_ / 100 + 3), 0, 8) + 8);
        if (project_penalty) {
            weight /= project_penalty + 1;
        }
        if (has_fac_built(FAC_HEADQUARTERS) && !project_in_production) {
            weight = weight * 3 / 4;
        }
        if (!(GameDataStateStorage.fields_.lock_masks_.human_mask_ & l_1c)
            && BaseCurrent->queue_production_id[0] == project_item) {
            project_score /= 4;
            if (BaseCurrent->minerals_accumulated
                >= cost_factor(l_8, 1, -1) * Facility[fac_id].cost) {
                weight /= 2;
                if (l_28 < 3) {
                    l_28 = 0;
                }
            }
        }
        // Other own bases already building this project.
        for (i = 0; i < GameDataStateStorage.fields_.base_current_count_; i++) {
            if (Bases[i].faction_id_current == l_8
                && i != BaseIDCurrentSelected
                && Bases[i].queue_production_id[0] == -fac_id) {
                if (region_at(Bases[i].x, Bases[i].y) != l_10) {
                    weight = -1;  // Mac 0x2003E0 `li r31, -1; b`; VC6 threads it past `weight < 0`
                    break;
                }
                if (!project_in_production || l_b0) {
                    weight *= 2;
                }
            }
        }
        if (weight < 0) {
            continue;
        }
        cap = 9999;
        if (!has_fac_built(FAC_HAB_COMPLEX)
            && has_tech(Facility[FAC_HAB_COMPLEX].preq_tech, l_8)) {
            cap = Rules.pop_limit_sans_hab_complex;
        } else if (!has_fac_built(FAC_HABITATION_DOME)
                   && has_tech(Facility[FAC_HABITATION_DOME].preq_tech, l_8)) {
            cap = Rules.pop_limit_sans_hab_dome;
        }
        if (BaseCurrent->population_size >= cap - Players[l_8].rule_population && !l_b0) {
            continue;
        }
        if (l_b0) {
            if (PlayersData[l_8].region_base_plan[l_10] != 2 || !l_28) {
                if (PlayersData[l_8].region_base_plan[l_10] <= 2) {
                    if (!l_28) {
                        weight /= 2;
                    }
                } else {
                    weight /= 3;
                    if (l_28 < 3 && l_74 < 2) {
                        weight /= 2;
                        if (!(BaseCurrent->state & 8)
                            && GameDataStateStorage.fields_.secret_project_.project_base[base_id] == -1
                            && a_130[0] > -FacilitySPStart) {
                            a_114[0] = 9999999;
                            l_74 = 0;
                            l_28 = 0;
                        }
                    }
                }
            }
        }
        if (project_in_production) {
            if (!l_d4) continue;
            if (is_ocean(BaseCurrent->x, BaseCurrent->y) || a_2ec[30] + a_3c4[30] > 2) continue;
        }
        int project_facility = fac_id;
        if (!has_fac_built(FAC_RECREATION_COMMONS)) {
            if (!(GameDataStateStorage.fields_.lock_masks_.human_mask_ & l_1c)
                || (BaseCurrent->governor & 0x10000)) {
                if (!has_tech(Facility[FAC_RECREATION_COMMONS].preq_tech, l_8)) {
                    continue;
                }
                project_facility = FAC_RECREATION_COMMONS;
            }
        }
        if (GameDataStateStorage.fields_.lock_masks_.human_mask_ & l_1c) {
            if (project_in_production) {
                continue;
            }
        } else if (project_in_production && !veh_avail(5, l_8, BaseIDCurrentSelected)) {
            project_in_production = 0;
        }
        if (a_130[0] <= -FacilitySPStart && !project_in_production) {
            if (project_score < project_weight) {
                project_weight = project_score;
                for (j = 0; j < 2; j++) {
                    int s = weight;
                    if (!(GameDataStateStorage.fields_.lock_masks_.human_mask_ & l_1c)
                        || (BaseCurrent->governor & 0x40000)) {
                        if (out_score
                            && base_claimed(-fac_id, weight, l_64, l_3c, l_40, l_30)) {
                            s = weight + 100000;
                        }
                        a_130[j] = -project_facility;
                        if (weight < a_114[j]) {
                            a_114[j] = s;
                        }
                    }
                }
            }
        } else {
            for (j = 0; j < 2; j++) {
                int s = weight;
                if (!(GameDataStateStorage.fields_.lock_masks_.human_mask_ & l_1c)
                    || (BaseCurrent->governor & 0x40000)) {
                    if (out_score
                        && base_claimed(-fac_id, weight, l_64, l_3c, l_40, l_30)) {
                        s = weight + 100000;
                    }
                    if (s < a_114[j]) {
                        a_114[j] = s;
                        a_130[j] = project_in_production ? 5 : -project_facility;
                        project_weight = project_score;
                    }
                }
            }
        }
    }
L_4ffea4:
    if (out_secondary) {
        *out_secondary = a_130[1];
        parse_num(1, a_114[1]);
    }
    if (out_tertiary) {
        *out_tertiary = a_130[2];
        parse_num(0, a_114[2]);
    }
    // No offensive choice: fall back to the cheapest available defensive unit when
    // the base tile is empty.
    // The return value is its own scalar web (esi in the image), reloaded from
    // a_130[0] after the fallback scan.
    int unit_id = a_130[0];
    if (unit_id < 0 || !Weapon[VehPrototypes[unit_id].weapon_id].offense_rating) {
        if (veh_who(BaseCurrent->x, BaseCurrent->y) < 0 && l_74 < 2
            && (!(GameDataStateStorage.fields_.lock_masks_.human_mask_ & l_1c)
                || (BaseCurrent->governor & 0x1000))) {
            int best = 99999;
            for (i = 0; i < MaxVehProtoNum; i++) {
                if (veh_avail(i, l_8, BaseIDCurrentSelected)
                    && (VehPrototypes[i].plan == 2 || VehPrototypes[i].plan == 3
                        || VehPrototypes[i].plan == 1)
                    && (VehPrototypes[i].flags & 4)
                    && VehPrototypes[i].cost < best) {
                    best = VehPrototypes[i].cost;
                    a_130[0] = i;
                }
            }
            unit_id = a_130[0];
        }
    }
    if (out_score) {
        *out_score = a_114[0];
    }
    return unit_id;
}

// Clear the first character without disturbing the reusable buffer storage.
// ORIGINAL: 0x00500120 ?clear@@YAXXZ 0x00500120-0x00500128 BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["image:0x00500120-0x00500128 writes 0x009B86A0", "git:49d164a4:src/recovered/00500120.cpp;source:src/strings.cpp:StringTemp"], "reason": "The original zeroes the first byte of the shared scratch buffer, whose real storage is StringTemp in this translation unit."}
// body src/strings.h
// BODY IN strings.h, as `MEASURED inline`.


// Append a caller-supplied string to the shared scratch buffer.
// ORIGINAL: 0x00500130 ?says@@YAXPBD@Z 0x00500130-0x00500146 BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["image:0x00500130-0x00500146 calls strcat with 0x009B86A0", "git:49d164a4:src/recovered/units/00500130.cpp;source:src/strings.cpp:StringTemp"], "reason": "The original appends a caller string into the source-owned shared StringTemp buffer."}
// body src/strings.h
// BODY IN strings.h, as `MEASURED inline`.

/*
Purpose: Get the bit shifted (down) altitude of the specified tile.
// ORIGINAL: 0x00500150 ?alt_at@@YAHHH@Z 0x00500150-0x0050017B BYTE_EXACT
// body      src/map.h
// TRIED: best 12/16, 0.875 similar (MISMATCH) at every flag set - image
//            schedules `xor ecx,ecx` (the future zero-extend register) right
//            after computing the tile index, before loading the map_tiles()
//            pointer into edx; this tree always loads the pointer first and
//            zeroes the OTHER register later for the byte-load. Tried: a
//            local `Map *tile` before the field read; a local `uint32_t
//            climate` read before the shift. Neither moved the schedule -
//            same plateau shape as abstract_at's register-tie, but here the
//            mnemonics themselves differ (xor vs mov), not just the operand,
//            so it does not qualify for `semantic` either.
// size      43 bytes
// prototype int (__cdecl ?alt_at@@YAHHH@Z)(int xCoord, int yCoord)
// callers   1   call targets   0
// kind      game
// flags     frame;sp_ready;purged_ok
// calls     (none)
Return Value: Altitude
Status: Complete
*/
// BODY IN map.h, as `MEASURED inline`: the image writes it out at
// some call sites and calls it at others, and a .cpp definition is only ever
// one of those. The marker stays here because that is where the catalogue
// reads it.
// TRIED: best MNEMONIC_ONLY, 10/12 instructions, 1.000 similar (best flag
//            set /O2 /Gy /GR- /Oy- /GX). Same index-fold plateau as
//            alt_at/alt_detail_at: the image computes `edx + eax` then
//            indexes `[ecx + edx]` (map_tiles()-style base loaded before the
//            offset add), this tree's `(x >> 1) + y * (bounds >> 1)` compiles
//            `eax + ecx` then `[eax + edx]` - operands and registers both
//            swapped from a single array-index expression. Not chased
//            further; register-allocation-only, not a source-shape fix.



/*
Purpose: Get the altitude details of the specified tile.
// ORIGINAL: 0x00500180 ?alt_detail_at@@YAHHH@Z 0x00500180-0x005001A9 BYTE_EXACT
// body      src/map.h
// TRIED: same plateau as `alt_at` - image schedules `xor ecx,ecx` before
//            loading the map_tiles() pointer into edx; this tree loads the
//            pointer into ecx first and zeroes edx later for the byte-load.
//            Best 11/15, MISMATCH at every flag set.
// size      41 bytes
// prototype int (__cdecl ?alt_detail_at@@YAHHH@Z)(int xCoord, int yCoord)
// callers   1   call targets   0
// kind      game
// flags     frame;sp_ready;purged_ok
// calls     (none)
Return Value: Altitude detail
Status: Complete
*/

/*
Purpose: Get the bit of the specified tile.
// ORIGINAL: 0x005001B0 ?bit_at@@YAHHH@Z 0x005001B0-0x005001D5 BYTE_EXACT
// body      src/map.h
// size      37 bytes
// prototype int (__cdecl ?bit_at@@YAHHH@Z)(int xCoord, int yCoord)
// callers   1   call targets   0
// kind      game
// flags     frame;hidden;sp_ready;purged_ok
// calls     (none)
Return Value: Bitfield
Status: Complete
*/


/*
Purpose: Check whether the specified tile is part of an ocean.
// ORIGINAL: 0x005001E0 ?is_ocean@@YAHHH@Z 0x005001E0-0x00500211 BYTE_EXACT
// body      src/map.h
// TRIED: same root plateau as `alt_at` (image schedules `xor ecx,ecx`
//            before loading the map_tiles() pointer; this tree loads the
//            pointer first). Downstream that also means the image has a
//            spare zeroed register (`eax`) to build the boolean with
//            `setl al`, while this tree materialises it with `sbb eax,eax;
//            neg eax` instead - a consequence of the same register-tie, not
//            an independent divergence. Best 9/18, 0.800 similar, MISMATCH.
// size      49 bytes
// prototype int (__cdecl ?is_ocean@@YAHHH@Z)(int xCoord, int yCoord)
// callers   3   call targets   0
// kind      game
// flags     frame;hidden;sp_ready;purged_ok
// calls     (none)
Return Value: Is tile ocean? true/false
Status: Complete
*/


/*
Purpose: Get the region of the specified tile.
// ORIGINAL: 0x00500220 ?region_at@@YAHHH@Z 0x00500220-0x00500249 BYTE_EXACT
// body      src/map.h
// TRIED: same plateau as `alt_at` - image schedules `xor ecx,ecx` before
//            loading the map_tiles() pointer into edx; this tree loads the
//            pointer into ecx first and zeroes edx later for the byte-load.
//            Tried a local `Map *tile` before the field read - no change.
//            Best 11/15, MISMATCH at every flag set.
// size      41 bytes
// prototype int (__cdecl ?region_at@@YAHHH@Z)(int xCoord, int yCoord)
// callers   2   call targets   0
// kind      game
// flags     frame;hidden;sp_ready;purged_ok
// calls     (none)
Return Value: Region
Status: Complete
*/

/*
Purpose: Get the owner of the specified tile if there is a unit in it.
// ORIGINAL: 0x00500250 ?veh_who@@YAHHH@Z 0x00500250-0x00500288 BYTE_EXACT
// body      src/map.h
// size      56 bytes
// prototype int (__cdecl ?veh_who@@YAHHH@Z)(int xCoord, int yCoord)
// callers   3   call targets   0
// kind      game
// flags     frame;hidden;sp_ready;purged_ok
// calls     (none)
Return Value: Owner (faction id) or -1
Status: Complete
*/
// BODY IN map.h, as `MEASURED inline`: the image writes it out at
// some call sites and calls it at others, and a .cpp definition is only ever
// one of those. The marker stays here because that is where the catalogue
// reads it.






/*
Purpose: Checks whether the facility (non-SP) has been build in the currently selected base.
// ORIGINAL: 0x00500290 ?has_fac_built@@YA_NH@Z 0x00500290-0x005002DE BYTE_EXACT
// symbol    ?has_fac_built@@YAHH@Z
// body      src/base.h
// size      78 bytes
// prototype bool (__cdecl ?has_fac_built@@YA_NH@Z)(int facilityID)
// callers   1   call targets   1
// kind      game
// flags     frame;sp_ready;purged_ok
// calls     0x0050BA00
// LEVER: body in base.h hoists `int base_id = BaseIDCurrentSelected;` above the
//        ternary guard so the global is read unconditionally, before the
//        `facility_id >= FacilityRepStart` early-out - the image does the
//        same (its `mov esi,[0x689370]` precedes the `cmp/jl`). The tool's
//        agreeing-instruction count is pinned at 2/34 either way because
//        `measure` can only isolate this address by forcing /Ob0, which also
//        disables inlining the has_fac_built(facility_id,base_id) callee and
//        so never reaches the image's real bitmask-call shape; but similarity
//        at that flag set moved 0.571 -> 0.612, confirming the reorder is
//        real. Two divergences remain, not fixable from this call site: the
//        image's early return clears full `eax` (int width) where a `bool`
//        return clears only `al`, and the callee's bitmask() is a real call
//        in the image but constant-folds here - both are the documented
//        systemic gaps (return-width note above; bitmask folding TRIED
//        on has_fac base.cpp:104).
Return Value: Does current base have facility? true/false
Status: Complete
*/
// Header inline (base.h): base_build calls it at its last sixteen sites, so
// the copy follows base_build; has_fac is expanded in the copy (the offset
// local takes the dead parameter's home, [ebp+8]).


/*
Purpose: Get the current status of the specified project.
// ORIGINAL: 0x005002E0 ?base_project@@YAHH@Z 0x005002E0-0x005002EF BYTE_EXACT
// body      src/base.h
// size      15 bytes
// prototype int (__cdecl ?base_project@@YAHH@Z)(int projectID)
// callers   1   call targets   0
// kind      game
// flags     frame;hidden;sp_ready;purged_ok
// calls     (none)
Return Value: Base id, if not built (-1) or destroyed (-2)
Status: Complete
*/
// BODY IN base.h, as `MEASURED inline`: the image writes it out at
// some call sites and calls it at others, and a .cpp definition is only ever
// one of those. The marker stays here because that is where the catalogue
// reads it.
