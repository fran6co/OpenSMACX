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
#include "strings.h"
#include "map.h"
#include "popup.h"
#include "base.h"
#include "planwin.h"
#include "council.h"
#include "alpha.h"
#include "faction.h"
#include "game.h"
#include "log.h"
#include "technology.h"
#include "veh.h"
#include "base_port.h"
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
#include "video.h"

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
// ORIGINAL: 0x004F81A0 ?base_build@@YAHHPAH00@Z 0x004F81A0-0x004FFFB8 BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["source:src/unrecovered/004f81a0.cpp", "source:src/base.cpp:base_reset", "source:src/unrecovered/004f81a0.cpp: complete original identity/span and historical seed findings preserved", "Pinned image 01901cbf7196b0c5d0df9540a029520f5df8fd9a6b343deef8b5663872805fcf; original32280-byte span and68-selector/36-target facility dispatcher", "build/recovery/base-build-owner-resume-oct6/review-receipt-oct6.md: bounded independent review, not exhaustive or native acceptance", "recovery/tests/test_base_build_owner.py: actual-source bounded host/damage controls", "BaseSecretProject true64-word storage; historical scalar-member bindings remain unresolved primitive-array accessor interpretations"], "reason": "Recover complete build selection through real Base, faction, map, prototype, facility and project owners, preserving original unchecked indexes, arithmetic, lifecycle and output contracts. Prior source decision retained as history: Explicitly unfinished Base-owned dependency required to link the recovered base_reset caller; full 72-arm build-selection behavior remains in its seed"}
// TRIED: mismatch #3 (call vs test) - this is the largest function in the batch (32280 bytes, a 72-entry switch reached via the jump table at 0x4FA56E documented in the brief, one arm per buildable unit/facility/project id) preceded by ~0x360 bytes of reactor/rules-bit eligibility computation and several 0x200/0x36-int array-zeroing blocks. Only the entry parameter normalization (a1<0 fold) plus set_base()/base_compute(1) are transcribed; the switch and its scoring tables are not modelled - the body returns the same -1/"no candidate" sentinel the original's accumulator starts in, rather than fabricate any of the 72 per-item eligibility rules.
int __cdecl base_build(int base_id, int *out_secondary, int *out_tertiary, int *out_score) {
    // Short-lived roles with their own (light) variables; one l_XX name per role
    // packs the slots differently (frame packing, MATCHING_GUIDE 3.3).
    // The prototype scan shares [ebp-0xb4] with the earlier census in the image.
    // The planet buster flag and the count of
    // bases building the same item are variables of their own that share tile_or_best_armor's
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
    int queued_by_proto[512];
    int region_units_by_proto[512];
    int region_queued_by_proto[512];
    int supported_by_plan[54];
    int project_builder_mask[64];
    int region_queued_by_plan[54];
    int region_units_by_plan[54];
    int projects_owned_by_group[8];
    int queued_by_plan[54];
    int units_by_plan[54];
    int best_speed_by_triad[3];
    int region_queued_by_triad[3];
    int best_item[3];
    int best_score[3];
    int nearest_aerospace_dist;
    int nearest_naval_yard_dist;
    int unproven_protos_queued;
    int human_ascent_builders;
    int colony_site_count;      // own variable, not psi_gate_count: the item_id loop's psi_gate_count scan reaches its L1246 read through the back edge
    int headquarters_count;
    int projects_at_this_base;
    int largest_other_population;
    int punishment_sphere_count;
    int regional_enemy;
    int target_proximity;
    int bioenhancement_count;
    int has_skunkworks;
    int same_item_at_our_bases;
    int command_center_count;
    int naval_yard_count;
    int skip_projects;
    int pact_attack_target_flags;
    int newest_reactor;
    int settled_region_count;
    int overseas_enemy;
    int enemy_sees_our_base;
    int garrison_needed;
    int skunkworks_count;
    int units_outside_bases;
    int supported_trance_units;
    int mineral_output_key;
    int faster_project_builders;
    int region_projects_queued;
    int bases_with_state_100000;
    int transport_plan_at_war;
    int defense_limit;
    int naval_units_wanted;
    int score;  // one image home (rolesplit 2026-11-26; slot membership, r109d): the production score (was l_18) and the recycling-tanks group's need before range(.., 1, 4) (was need)
    int foreign_presence_nearby;
    int target_difficulty;
    int mineral_cost;
    int preserve_count;  // Centauri Preserve count (never read; the Mac drops the increment at 0x1F79FC); shares target_difficulty's [ebp-0xbc] home
    int air_strength;
    unsigned short rflags;
    int psi_gate_count;
    int allow_specialist_scan;
    int aerospace_count;
    int ocean_base_count;
    int growth_priority;
    int lost_base_count;
    // Own variables, not lost_base_count webs: the image's operand order at 0x4FC551
    // (`stolen_data_total + mind_control_total`, the mind-control sum is the
    // destination) and 0x4FC881 (best_weapon is the destination) needs symbols
    // numbered at their own first mentions (L1793, L1970), after stolen_data_total.
    int mind_control_total;
    int best_weapon;
    // One scratch local for the fleet scale, the armor scale and the facility value (999, then
    // each arm's value): first used at the fleet scale, it is numbered in w's locals chunk after
    // w, so the image multiplies it first at 0x4FEFC3 (`mov eax,esi`; `imul eax,w`). As its own
    // variable, or in best_weapon, it sorts second; named scales also fix 0x4FA4BC/0x4FAD1D,
    // and two separate scale locals swap 0x4FAEE2.
    int value;
    // Own variable, not an ascent_builders web: the image's L2344 test reads it from
    // [ebp-0x68] (0x4FD5D9), the home this symbol gets, not the merged ascent_builders's.
    int faction_veh_count;
    // Four locals the packer puts in one home, [ebp-0x9c] (slotmodel: the slot is opened by unit_weight,
    // count 3, last reference at the unit loop; merged as one variable it opens at count 10 and the
    // vendetta-flag temp packs elsewhere).
    int l_9c_L870;      // human flag
    int base_x;         // optional base x for the radius scan
    int unit_weight;    // best unit weight
    int project_weight; // best project weight; never initialized (see BUG at the radius scan)
    int wealth_priority;
    int nearby_enemy_units;
    int second_slot;
    int base_tile_y;
    int defender_count;
    int forest_weight;
    int project_in_production;
    int improves_on_existing;
    int aggression;
    int specialist_need;
    int war_stance;
    int base_alert_or_tile;
    int specialist_count;  // the base's non-automatic specialists (L2490): its own local (Mac r19 at 0x1FD7C8; the base_alert_or_tile flag has the Mac home 0x22DC)
    int ascent_builders;
    int focus_growth;
    int power_priority;
    int designated_defenders;
    int rival_faction;
    int tech_priority;
    int base_tile_x;
    int stand_down_threshold;
    int best_rival_defense_pods;  // highest orbital defense of the others (L1418..L1434). Its own variable: the Mac's base x (0x23b4) has one store, so x and this max are two roles; VC6 packs both into [ebp-0x54]
    int rival_id;
    int veh_id;
    int air_unit_count;  // air unit counts
    int proto_abilities;  // the other active prototypes' ability flags (L1965..L1986, never read); shares air_unit_count's [ebp-0x48] home
    int tile_or_best_armor;
    int same_item_count;  // bases building the current item (never read; the Mac drops it)
    int buster_halved;    // the planet buster arm: a target faction halved the weight already
    int formers_in_region, stolen_data_total;
    int focus_wealth;
    int focus_tech;
    int is_ocean_base;
    int focus_power;
    int unit_plan;
    int defense_need;
    int faction_mask;
    int item_id;
    int own_region;
    int region_plan;
    int own_faction;
    int i, j; int scan;  // region/faction scan index (was an i web)
    int plan;
    unsigned int gov;
    int scan_x, scan_y;
    int pact_partner;
    int social_morale;
    int w, weight, bonus;  // w: the unit weight, then the facility weight scale (was l_34)
    // The region-quiet flag, then the remaining convoy allowance: its own variable (the flag loads at
    // 0x4F9E8F/0x4F9FD3 and the [ebp-0x4C]/[ebp-0x50] order need it out of w); VC6 packs it into w's [ebp-0x34].
    int quiet_or_convoys;
    // Separate lifetimes. VC6 can share their stack slot with the air counts [ebp-0x48].
    unsigned int base_state;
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
    base_tile_x = Bases[base_id].x;
    base_tile_y = Bases[base_id].y;
    own_faction = Bases[base_id].faction_id_current;
    map_square = &MapTiles[(base_tile_x >> 1) + base_tile_y * MapLongitude];
    is_ocean_base = (map_square->climate & ~0x1F) < ALT_BIT_SHORE_LINE;
    own_region = map_square->region;
    region_plan = PlayersData[own_faction].region_base_plan[own_region];
    newest_reactor = best_reactor(own_faction);
    faction_mask = 1 << own_faction;

    // AI priorities, or the governor's priorities for a human base under governor control.
    if ((GameDataStateStorage.fields_.lock_masks_.human_mask_ & faction_mask)
        && ((gov = BaseCurrent->governor) & GOV_ACTIVE)) {
        if (!(gov & 0xF200000) && BaseIDCurrentSelected >= 8) {
            if (PlayersData[own_faction].region_base_plan[own_region] <= PLAN_DEFENSIVE) {
                gov |= 0x8000000;
            }
            if (PlayersData[own_faction].region_base_plan[own_region] == PLAN_COLONIZATION) {
                gov |= 0x1000000;
            }
            if (PlayersData[own_faction].region_base_plan[own_region] == PLAN_NAVAL_TRANSPORT) {
                gov |= 0x2000000;
            }
            gov |= 0x1000000 << (BaseIDCurrentSelected & 3);
        }
        growth_priority = (gov & 0x1000000) ? 1 : 0;
        tech_priority = (gov & 0x2000000) ? 1 : 0;
        wealth_priority = (gov & 0x4000000) ? 1 : 0;
        power_priority = (gov & 0x8000000) ? 1 : 0;
        if (power_priority) {
            aggression = 1;
        } else if (growth_priority) {
            aggression = 0;
        } else if (!tech_priority && !wealth_priority) {
            aggression = PlayersData[own_faction].ai_fight;
        } else {
            aggression = -1;
        }
        focus_growth = growth_priority;
        focus_tech = tech_priority;
        focus_wealth = wealth_priority;
        focus_power = power_priority;
        if (growth_priority && tech_priority && wealth_priority && power_priority) {
            focus_growth = focus_tech = focus_wealth = focus_power = 0;
        }
    } else {
        growth_priority = PlayersData[own_faction].ai_growth;
        tech_priority = PlayersData[own_faction].ai_tech;
        wealth_priority = PlayersData[own_faction].ai_wealth;
        power_priority = PlayersData[own_faction].ai_power;
        aggression = PlayersData[own_faction].ai_fight;
        focus_growth = focus_tech = focus_wealth = focus_power = 0;
    }
    settled_region_count = 0;
    for (scan = 0; scan < 128; scan++) {
        if (PlayersData[own_faction].region_total_bases[scan]) {
            settled_region_count++;
        }
    }
    for (int clear_region_queued = 0; clear_region_queued < 512; clear_region_queued++) {
        region_queued_by_proto[clear_region_queued] = 0;
    }
    for (int clear_queued = 0; clear_queued < 512; clear_queued++) {
        queued_by_proto[clear_queued] = 0;
    }
    for (int clear_region_units = 0; clear_region_units < 512; clear_region_units++) {
        region_units_by_proto[clear_region_units] = 0;
    }
    for (int triad_index = 0; triad_index < 3; triad_index++) {
        region_queued_by_triad[triad_index] = 0;
    }
    for (int plan_triad = 0; plan_triad < 54; plan_triad++) {
        region_queued_by_plan[plan_triad] = 0;
        units_by_plan[plan_triad] = 0;
        region_units_by_plan[plan_triad] = 0;
    }
    for (int clear_queued_plan = 0; clear_queued_plan < 54; clear_queued_plan++) {
        queued_by_plan[clear_queued_plan] = 0;
    }
    for (int clear_supported = 0; clear_supported < 54; clear_supported++) {
        supported_by_plan[clear_supported] = 0;
    }
    headquarters_count = 0;
    bioenhancement_count = 0;
    command_center_count = 0;
    int temple_count = 0;  // Shares the later vehicle tally slot at [ebp-0xe4].
    preserve_count = 0;
    naval_yard_count = 0;
    aerospace_count = 0;
    skunkworks_count = 0;
    pact_attack_target_flags = 0;
    has_skunkworks = has_fac_built(FAC_SKUNKWORKS);
    lost_base_count = 0;
    same_item_at_our_bases = 0;
    same_item_count = 0;
    faster_project_builders = 0;
    region_projects_queued = 0;
    unproven_protos_queued = 0;
    largest_other_population = 0;
    psi_gate_count = 0;
    ascent_builders = 0;
    human_ascent_builders = 0;
    ocean_base_count = 0;
    transport_plan_at_war = 0;
    punishment_sphere_count = 0;
    // One boolean store (Mac 0x1F696C `li r0,1; cmpwi r21,0; beq; cmpwi r21,2; beq; li r0,0`);
    // VC6 emits it as `mov [war_stance],0` / `mov [war_stance],1` with one shared 1-store (0x4F8537/0x4F8543).
    war_stance = !region_plan || region_plan == PLAN_DEFENSIVE;

    // Pact partner (a human one preferred).
    pact_partner = -1;
    for (scan = 1; scan < 8; scan++) {
        if (own_faction != scan && (PlayersData[own_faction].diplo_treaties[scan] & DTREATY_PACT)
            && ((GameDataStateStorage.fields_.lock_masks_.human_mask_ & (1 << scan)) || pact_partner < 0)) {
            pact_partner = scan;
        }
    }

    // Vendettas: threat, enemies in this region / elsewhere, bases seen by enemies.
    regional_enemy = -1;
    overseas_enemy = -1;
    enemy_sees_our_base = 0;
    for (scan = 1; scan < 8; scan++) {
        if (own_faction == scan) {
            continue;
        }
        base_id = PlayersData[own_faction].diplo_treaties[scan];  // param slot reused: treaty flags
        if ((base_id & DTREATY_VENDETTA) || ((GameDataStateStorage.fields_.lock_masks_.human_mask_ & (1 << scan)) && (base_id & 8) && !(base_id & 1))) {
            for (j = 0; j < GameDataStateStorage.fields_.base_current_count_; j++) {
                if (Bases[j].faction_id_current == own_faction
                    && (Bases[j].faction_id_current == scan || (Bases[j].visibility & (1 << scan)))) {
                    enemy_sees_our_base = 1;
                    break;
                }
            }
        }
        // The visibility paths rejoin at 0x4F8669. The original reloads the full flag here.
        if (!(base_id & DTREATY_VENDETTA)) {
            continue;
        }
        if (region_plan == PLAN_NAVAL_TRANSPORT) {
            transport_plan_at_war = 1;
        }
        if ((pact_partner >= 0 && (PlayersData[pact_partner].diplo_treaties[scan] & DTREATY_VENDETTA))
            || ((GameDataStateStorage.fields_.lock_masks_.human_mask_ & (1 << scan)) && (GameDataStateStorage.fields_.game_rules_ & RULES_INTENSE_RIVALRY))
            || ((base_id & 0x20) && PlayersData[scan].diff_level >= DLVL_LIBRARIAN)
            || (base_id & 0x40)
            || (PlayersData[scan].ranking > PlayersData[own_faction].ranking && aggression >= 0)) {
            if (region_plan == PLAN_NAVAL_TRANSPORT) {
                war_stance = 1;
            }
            if (!PlayersData[scan].region_total_bases[own_region]) {
                if (region_plan == PLAN_NAVAL_TRANSPORT) {
                    overseas_enemy = scan;
                }
            } else {
                regional_enemy = scan;
            }
        }
    }
    if (region_plan == PLAN_NAVAL_TRANSPORT && transport_plan_at_war && (GameDataStateStorage.fields_.game_state_ & 0x200)) {
        war_stance = 2;
    }

    // Attack target in this region (2: this base's own square).
    target_proximity = 0;
    if (PlayersData[own_faction].x_target >= 0) {
        if (region_at(PlayersData[own_faction].x_target, PlayersData[own_faction].y_target) == own_region) {
            target_proximity = 1;
        }
        if (base_tile_x == PlayersData[own_faction].x_target && base_tile_y == PlayersData[own_faction].y_target) {
            target_proximity = 2;
        }
    }

    // Colony sites in this region not claimed by another faction.
    colony_site_count = 0;
    for (scan = 0; scan < 25; scan++) {
        if (PlayersData[own_faction].sites[scan].type == AI_GOAL_SCOUT && PlayersData[own_faction].sites[scan].priority > 0
            && region_at(PlayersData[own_faction].sites[scan].x, PlayersData[own_faction].sites[scan].y) == own_region) {
            int owner = whose_territory(own_faction, PlayersData[own_faction].sites[scan].x,
                                        PlayersData[own_faction].sites[scan].y, NULL, 0);
            if (owner < 0 || owner == own_faction) {
                colony_site_count++;
            }
        }
    }

    // Need for psych facilities.
    specialist_need = 0;
    if (BaseCurrent->drone_total) {
        if (BaseCurrent->drone_total >= BaseCurrent->talent_total) {
            specialist_need = 1;
        }
        if (!(GameDataStateStorage.fields_.lock_masks_.human_mask_ & faction_mask)
            || BaseCurrent->minerals_accumulated <= Rules.retool_exemption) {
            if ((BaseCurrent->state & BSTATE_DRONE_RIOTS_ACTIVE)
                || (specialist_need && BaseCurrent->specialist_total - BaseCurrent->specialist_auto_count > 1)) {
                specialist_need++;
            }
        }
    }
    // A short-lived local: the image keeps it in base_id's dead parameter home
    // ([ebp+8], stored 0x4F88C0, reloaded 0x4F899F for the specialist test).
    base_id = BaseCurrent->surplus[RSC_MINERALS];
    mineral_output_key = BaseCurrent->intake_2[RSC_MINERALS] + base_id * 2;
    allow_specialist_scan = out_score
        ? (BaseCurrent->production_id_last <= -70
           && BaseCurrent->minerals_accumulated > Rules.retool_exemption)
        : (BaseCurrent->queue_production_id[0] <= -70);

    // Secret projects: those of this base, and of the faction per group of eight.
    projects_at_this_base = 0;
    for (int clear_projects = 0; clear_projects < 8; clear_projects++) {
        projects_owned_by_group[clear_projects] = 0;
    }
    // project_builder_mask is cleared inside the census loop: VC6 distributes the store into
    // the rep stosd at 0x004F891D, and the second i-indexed array keeps the
    // census on `[esi*4+project_base]` with i in esi and BaseIDCurrentSelected
    // hoisted into edi (a separate clearing loop lets VC6 strength-reduce
    // project_base[i] into a pointer that takes edi's place; MATCHING_GUIDE 2.7).
    for (int project_id = 0; project_id < 64; project_id++) {
        project_builder_mask[project_id] = 0;
        if (GameDataStateStorage.fields_.secret_project_[project_id] == BaseIDCurrentSelected) {
            projects_at_this_base++;
        }
        if (has_project(project_id, own_faction)) {
            projects_owned_by_group[project_id / 8]++;
        }
    }
    if (allow_specialist_scan && BaseCurrent->surplus[RSC_NUTRIENTS] > 0 && base_id > 0
        && BaseCurrent->specialist_total - BaseCurrent->specialist_auto_count
               <= BaseCurrent->population_size / 4 + 1) {
        specialist_need = 1;
    }

    // All bases: targets, production, facilities, distances and garrisons.
    nearest_naval_yard_dist = 24;
    base_alert_or_tile = 0;
    nearest_aerospace_dist = 24;
    bases_with_state_100000 = 0;
    surplus_count = 0;
    // The support count spans the base census (0x4F89F9, 0x4F945F, 0x4F9473).
    // Only the per-base assigned_defenders count resets at each base.
    int support_count = 0;
    int max_population = 0;
    for (base_id = 0; base_id < GameDataStateStorage.fields_.base_current_count_; base_id++) {
        // param slot reused: base loop index
        int owner = Bases[base_id].faction_id_current;
        if (own_faction != owner) {
            if (PlayersData[own_faction].base_id_atk_target == base_id
                && (PlayersData[own_faction].diplo_treaties[owner] & DTREATY_VENDETTA)) {
                if (region_at(Bases[base_id].x, Bases[base_id].y) == own_region) {
                    pact_attack_target_flags |= 2;
                } else if (region_plan == PLAN_NAVAL_TRANSPORT) {
                    pact_attack_target_flags |= 1;
                }
            }
            if (Bases[base_id].queue_production_id[0] == -FAC_ASCENT_TO_TRANSCENDENCE) {
                ascent_builders++;
                if (GameDataStateStorage.fields_.lock_masks_.human_mask_ & (1 << owner)) {
                    human_ascent_builders++;
                }
            }
            if (Bases[base_id].queue_production_id[0] == BaseCurrent->queue_production_id[0]) {
                same_item_count++;
            }
            if (Bases[base_id].queue_production_id[0] <= -70) {
                project_builder_mask[-Bases[base_id].queue_production_id[0] - 70] |= 1 << owner;
            }
            if ((GameDataStateStorage.fields_.lock_masks_.human_mask_ & (1 << owner)) && Bases[base_id].faction_id_former == own_faction
                && region_at(Bases[base_id].x, Bases[base_id].y) == own_region
                && !(PlayersData[own_faction].diplo_treaties[owner] & DTREATY_PACT)) {
                lost_base_count++;
                if (lost_base_count > 1 - aggression) {
                    war_stance = 1;
                }
            }
            continue;
        }
        if (Bases[base_id].population_size > max_population) {
            max_population = Bases[base_id].population_size;
        }
        if (is_ocean(Bases[base_id].x, Bases[base_id].y)) {
            ocean_base_count++;
        }
        int dist = vector_dist(base_tile_x, base_tile_y, Bases[base_id].x, Bases[base_id].y);
        // has_fac(.., 0): the image keeps each inline's materialized is_built store.
        if (has_fac(FAC_NAVAL_YARD, base_id, 0) && dist < nearest_naval_yard_dist) {
            nearest_naval_yard_dist = dist;
        }
        if ((has_fac(FAC_AEROSPACE_COMPLEX, base_id, 0)
             || has_project(SP_CLOUDBASE_ACADEMY, Bases[base_id].faction_id_current))
            && dist < nearest_aerospace_dist) {
            nearest_aerospace_dist = dist;
        }
        if (has_fac(FAC_PSI_GATE, base_id, 0)) {
            psi_gate_count++;
        }
        if (has_fac(FAC_PUNISHMENT_SPHERE, base_id, 0)) {
            punishment_sphere_count++;
        }
        if (has_fac(FAC_HEADQUARTERS, base_id, 0)
            || Bases[base_id].queue_production_id[0] == -FAC_HEADQUARTERS) {
            headquarters_count++;
        }
        if (base_id == BaseIDCurrentSelected) {
            continue;
        }
        if (Bases[base_id].state & 0x100000) {
            bases_with_state_100000++;
        }
        if (Bases[base_id].population_size > largest_other_population) {
            largest_other_population = Bases[base_id].population_size;
        }
        if (Bases[base_id].queue_production_id[0] == BaseCurrent->queue_production_id[0]) {
            same_item_at_our_bases++;
            if (BaseCurrent->queue_production_id[0] <= -70) {
                if (BaseCurrent->mineral_surplus_final <= 0) {
                    if (Bases[base_id].mineral_surplus_final > 0) {
                        faster_project_builders++;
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
                        faster_project_builders++;
                    }
                }
            }
        }
        // The queue snapshot and later prototype loop share the scaled index at [ebp-0x24]. Keep the snapshot across queue rereads.
        item_id = Bases[base_id].queue_production_id[0];
        if (item_id <= -70) {
            project_builder_mask[-item_id - 70] |= faction_mask;
        }
        // BUG(original): for facility items (item_id < 0) plan/triad are read from
        // VehPrototypes[item_id] (before the table) and has_abil(item_id, 0x8000) may be called.
        plan = VehPrototypes[item_id].plan;
        unit_triad = Chassis[VehPrototypes[item_id].chassis_id].triad;
        if (plan == PLAN_NAVAL_TRANSPORT
            && (VehPrototypes[item_id].carry_capacity < 2
                || VehPrototypes[item_id].carry_capacity < PlayersData[own_faction].naval_census_packed / 0x400000)) {
            plan = 15;
        }
        if (!unit_triad && has_abil(item_id, ABL_ARTILLERY)) {
            plan = 16;
        }
        if (item_id >= 0) {
            queued_by_plan[unit_triad + plan * 3] += (VehPrototypes[item_id].reactor_id >= newest_reactor) + 1;
            queued_by_proto[item_id]++;
        }
        if (own_region != region_at(Bases[base_id].x, Bases[base_id].y)) {
            continue;
        }
        if (Bases[base_id].state & 1) {
            base_alert_or_tile = 1;
        }
        if (Bases[base_id].queue_production_id[0] <= -70) {
            region_projects_queued++;
        }
        if (has_fac(FAC_COMMAND_CENTER, base_id, 0)
            || Bases[base_id].queue_production_id[0] == -FAC_COMMAND_CENTER) {
            command_center_count++;
        }
        if (has_fac(FAC_BIOENHANCEMENT_CENTER, base_id, 0)
            || Bases[base_id].queue_production_id[0] == -FAC_BIOENHANCEMENT_CENTER) {
            bioenhancement_count++;
        }
        if (has_fac(FAC_NAVAL_YARD, base_id, 0)
            || Bases[base_id].queue_production_id[0] == -FAC_NAVAL_YARD) {
            naval_yard_count++;
        }
        if (has_fac(FAC_AEROSPACE_COMPLEX, base_id, 0)
            || Bases[base_id].queue_production_id[0] == -FAC_AEROSPACE_COMPLEX) {
            aerospace_count++;
        }
        if (has_fac(FAC_SKUNKWORKS, base_id, 0)
            || Bases[base_id].queue_production_id[0] == -FAC_SKUNKWORKS) {
            skunkworks_count++;
        }
        if (has_fac(FAC_CENTAURI_PRESERVE, base_id, 0)) {
            preserve_count++;
        }
        if (has_fac(FAC_TEMPLE_OF_PLANET, base_id, 0)) {
            temple_count++;  // The original counts temples but never reads this total.
        }
        if (Bases[base_id].queue_production_id[0] >= 0) {
            region_queued_by_proto[Bases[base_id].queue_production_id[0]]++;
            region_queued_by_plan[unit_triad + plan * 3] += (VehPrototypes[item_id].reactor_id >= newest_reactor) + 1;
            region_queued_by_triad[unit_triad]++;
            if (Bases[base_id].queue_production_id[0] >= 64
                && !(VehPrototypes[Bases[base_id].queue_production_id[0]].flags & PROTO_TYPED_COMPLETE)) {
                unproven_protos_queued++;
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
        // The per-base garrison need shares garrison_needed's home ([ebp-0xf0]) with the
        // selected base's garrison need below (roles.py).
        garrison_needed = garrison_check(base_id);
        defense_limit = defensive_check(base_id);
        designated_defenders = stack_check(veh, 11, 0x10000000, 0x10000000, own_faction);
        int def;
        int t = stack_check(veh, 2, 2, own_faction, -1);
        def = (t < 0 || defense_limit < 0) ? 0 : (t > defense_limit ? defense_limit : t);
        if (def && designated_defenders) {
            def++;
        }
        if (PlayersData[own_faction].region_base_plan[own_region] == PLAN_DEFENSIVE
            || PlayersData[own_faction].region_base_plan[own_region] == PLAN_COLONIZATION) {
            def += stack_check(veh, 2, 1, own_faction, -1);
        }
        if (PlayersData[own_faction].best_armor_value < 2) {
            def += stack_check(veh, 2, 3, -1, -1);
        } else if (!def) {
            def = stack_check(veh, 2, 3, -1, -1) != 0;
        }
        int assigned_defenders = 0;
        for (j = 0; j < GameDataStateStorage.fields_.vehicle_current_count_; j++) {
            if (Vehs[j].faction_id == own_faction
                && (VehPrototypes[Vehs[j].proto_id].plan == PLAN_DEFENSIVE || (Vehs[j].state & 0x10000000))
                && region_at(Vehs[j].x, Vehs[j].y) == own_region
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
        if (def < garrison_needed) {
            // The image loads the production item once, before the designated_defenders test.
            int prod = Bases[base_id].queue_production_id[0];
            if (designated_defenders || garrison_needed == defense_limit) {
                if (prod >= 0 && VehPrototypes[prod].plan == PLAN_DEFENSIVE && ++def >= garrison_needed) {
                    continue;
                }
            } else if (prod >= 0 && VehPrototypes[prod].plan <= PLAN_COMBAT && ++def >= garrison_needed) {
                continue;
            }
            surplus_count++;
        }
    }
    if (BaseCurrent->state & 1) {
        base_alert_or_tile = 2;
    }

    // The faction's vehicles per plan/triad: everywhere, homed here, in this region.
    faction_veh_count = 0;
    supported_trance_units = 0;
    units_outside_bases = 0;
    for (veh_id = 0; veh_id < GameDataStateStorage.fields_.vehicle_current_count_; veh_id++) {
        if (Vehs[veh_id].faction_id != own_faction) {
            continue;
        }
        faction_veh_count++;
        // The plan first, then the triad (Mac 0x1F7EC8 `lbz r22,0x2a` before the
        // chassis triad; image 0x4F9553 loads the plan into ebx first).
        plan = VehPrototypes[Vehs[veh_id].proto_id].plan;
        // The vehicle and prototype triads share [ebp-0x20]
        // (0x4F9570, 0x4F95AF).
        unit_triad = get_triad(veh_id);
        if (plan == PLAN_NAVAL_TRANSPORT && veh_cargo(veh_id) < 2) {
            plan = 15;
        }
        if (plan == PLAN_NAVAL_TRANSPORT && veh_cargo(veh_id) < PlayersData[own_faction].naval_census_packed / 0x400000) {
            plan = 15;
        }
        if (!unit_triad && has_abil(Vehs[veh_id].proto_id, ABL_ARTILLERY)) {
            plan = 16;
        }
        if (VehPrototypes[Vehs[veh_id].proto_id].category == 0x15) {
            plan = 17;
        }
        if (Vehs[veh_id].state & 0x10000000) {
            plan = PLAN_DEFENSIVE;
        }
        units_by_plan[unit_triad + plan * 3] += (VehPrototypes[Vehs[veh_id].proto_id].reactor_id >= newest_reactor) + 1;
        if (Vehs[veh_id].home_base_id == BaseIDCurrentSelected) {
            supported_by_plan[unit_triad + plan * 3]++;
            if (VehPrototypes[Vehs[veh_id].proto_id].plan == PLAN_RECONNAISANCE
                && has_abil(Vehs[veh_id].proto_id, ABL_TRANCE)
                && own_region == region_at(Vehs[veh_id].x, Vehs[veh_id].y)) {
                supported_trance_units++;
            }
        }
        if (own_region == region_at(Vehs[veh_id].x, Vehs[veh_id].y)) {
            region_units_by_proto[Vehs[veh_id].proto_id]++;
            region_units_by_plan[unit_triad + plan * 3] += (VehPrototypes[Vehs[veh_id].proto_id].reactor_id >= newest_reactor) + 1;
            if (base_who(Vehs[veh_id].x, Vehs[veh_id].y) < 0 && plan <= PLAN_RECONNAISANCE) {
                units_outside_bases++;
            }
        }
    }
    // Halve the statistics of plans 0-16 (plan 17 is left alone).
    for (int plan_index = 0; plan_index < 17; plan_index++) {
        for (j = 0; j < 3; j++) {
            queued_by_plan[j + plan_index * 3] /= 2;
            region_queued_by_plan[j + plan_index * 3] /= 2;
            units_by_plan[j + plan_index * 3] /= 2;
            region_units_by_plan[j + plan_index * 3] /= 2;
        }
    }

    // Naval goal.
    naval_units_wanted = 0;
    for (j = 0; j < 64; j++) {
        if (PlayersData[own_faction].region_total_bases[j] >= 3) {
            naval_units_wanted++;
        }
    }
    if (PlayersData[own_faction].current_num_bases >= 10) {
        naval_units_wanted++;
    }
    if (PlayersData[own_faction].current_num_bases >= 20) {
        naval_units_wanted++;
    }
    naval_units_wanted += (ocean_base_count + 2) / 3;
    if (has_project(SP_MARITIME_CONTROL_CENTER, own_faction)) {
        naval_units_wanted = naval_units_wanted * 2 + 1;
    }
    // The image loads the police rating before the brood pit bit: it is the right operand.
    if (has_fac_built(FAC_BROOD_PIT) * 2
            + PlayersData[own_faction].soc_effect_pending.values_[SocialEffect::POLICE] <= -3) {
        naval_units_wanted = (naval_units_wanted + 1) / 2;
    }
    if (has_fac_built(FAC_BROOD_PIT) * 2
            + PlayersData[own_faction].soc_effect_pending.values_[SocialEffect::POLICE] <= -5) {
        naval_units_wanted /= 2;
    }

    // Base radius: enemy units nearby and farmable special tiles.
    nearby_enemy_units = 0;
    forest_weight = 0;
    for (i = 0; i < 21; i++) {
        int tile_x = wrap_map_x(base_tile_x + RadiusOffsetX[i]);
        int tile_y = RadiusOffsetY[i] + base_tile_y;
        if (on_map(tile_x, tile_y)) {
            Map *tile = map_loc(tile_x, tile_y);
            if (tile->bit & BIT_FOREST) {
                forest_weight += ((1 << i) & BaseCurrent->resource_sqr_radius) ? 2 : 1;
            }
            int v = veh_at(tile_x, tile_y);
            if (v >= 0 && Vehs[v].faction_id != own_faction
                && has_treaty(own_faction, Vehs[v].faction_id, DTREATY_VENDETTA | DTREATY_WANT_REVENGE)) {
                nearby_enemy_units += stack_check(v, 1, -1, -1, -1);
            }
        }
    }

    // Defenders of this base.
    veh_id = stack_fix(veh_at(BaseCurrent->x, BaseCurrent->y));
    garrison_needed = garrison_check(BaseIDCurrentSelected);
    defense_limit = defensive_check(BaseIDCurrentSelected);
    designated_defenders = stack_check(veh_id, 11, 0x10000000, 0x10000000, own_faction);
    {
        int t = stack_check(veh_id, 2, 2, own_faction, -1);
        if (t >= 0 && defense_limit >= 0) {
            defender_count = (t > defense_limit) ? defense_limit : t;  // one store: the image computes it in a register
        } else {
            defender_count = 0;
        }
    }
    if (defender_count && designated_defenders) {
        defender_count++;
    }
    if ((BaseCurrent->state & 0x4000000) && PlayersData[own_faction].region_base_plan[own_region] > PLAN_DEFENSIVE) {
        defender_count++;
    }
    if (PlayersData[own_faction].region_base_plan[own_region] == PLAN_DEFENSIVE
        || PlayersData[own_faction].region_base_plan[own_region] == PLAN_COLONIZATION) {
        defender_count += stack_check(veh_id, 2, 1, own_faction, -1);
    }
    if (PlayersData[own_faction].best_armor_value < 2) {
        defender_count += stack_check(veh_id, 2, 3, -1, -1);
    } else if (!defender_count) {
        defender_count += stack_check(veh_id, 2, 3, -1, -1) != 0;
    }
    stack_check(veh_id, 2, 7, own_faction, -1);
    stack_check(veh_id, 2, 6, own_faction, -1);
    if (faction_mask & VehPrototypes[2].obsolete_factions) {
        defender_count -= range(stack_check(veh_id, 0, 2, own_faction, -1), 0, 1);
    }
    if (PlayersData[own_faction].region_base_plan[own_region] > PLAN_DEFENSIVE && (BaseCurrent->state & 0x8000000)) {
        defender_count++;
    }

    // Need for defense (0-3).
    // One store after the chain; the image keeps the value in a register for the
    // governor test below.
    if (defender_count < 1) {
        defense_need = 3;
    } else if (defender_count < garrison_needed - 1) {
        defense_need = 2;
    } else if (defender_count < garrison_needed) {
        defense_need = 1;
    } else {
        defense_need = 0;
    }
    l_9c_L870 = GameDataStateStorage.fields_.lock_masks_.human_mask_ & faction_mask;
    if (l_9c_L870 && BaseCurrent->minerals_accumulated > Rules.retool_exemption
        && !(BaseCurrent->state & BSTATE_COMBAT_LOSS_LAST_TURN)
        && (focus_growth || focus_tech || focus_wealth || focus_power)) {
        if (focus_power || focus_growth) {
            if (defense_need > 1) {
                defense_need = 1;
            }
        } else {
            defense_need = 0;
        }
    // Normal need: lower it when the region looks safe.
    } else if (region_plan == PLAN_COLONIZATION
        || (region_plan == PLAN_NAVAL_TRANSPORT && (PlayersData[own_faction].current_num_bases < 4 || !enemy_sees_our_base))
        || (l_9c_L870 && !focus_power)) {
        quiet_or_convoys = 1;  // no (possibly) hostile units or bases in the region
        for (i = 1; i < 8; i++) {
            if (own_faction != i
                && (PlayersData[i].region_total_combat_vehs[own_region]
                    || PlayersData[i].region_total_bases[own_region])) {
                if ((PlayersData[own_faction].diplo_treaties[i] & (DTREATY_VENDETTA | DTREATY_WANT_REVENGE))
                    || ((GameDataStateStorage.fields_.lock_masks_.human_mask_ & (1 << i))
                        && (PlayersData[i].diplo_treaties[own_faction] & DTREATY_COMMLINK)
                        && (!(PlayersData[own_faction].diplo_treaties[i] & DTREATY_TREATY)
                            || PlayersData[i].integrity_blemishes))) {
                    quiet_or_convoys = 0;
                }
            }
        }
        if (defense_need && quiet_or_convoys
            && ((l_9c_L870 && !focus_power)
                || (BaseCurrent->population_size < 3
                    && (growth_priority || PlayersData[own_faction].current_num_bases < 3)
                    && !(BaseCurrent->state & 0x1000000)))) {
            defense_need--;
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
                    if (map_square->region == own_region
                        && ((PlayersData[own_faction].flags & PFLAG_MAP_REVEALED) || (map_square->visibility & faction_mask))
                        && (map_square->bit & 3)) {
                        int owner = map_square->val2 & 0xf;
                        if (owner < 8 && owner >= 0 && owner != own_faction
                            && (!owner || (PlayersData[own_faction].diplo_treaties[owner] & (DTREATY_VENDETTA | DTREATY_WANT_REVENGE)))) {
                            defense_need++;
                            break;
                        }
                    }
                }
            }
        }
    }
    // Frontier: unexplored or foreign (unfriendly) tiles in the base radius.
    foreign_presence_nearby = 0;
    tile_or_best_armor = 0;
    do {
        scan_x = xrange(RadiusOffsetX[tile_or_best_armor] + BaseCurrent->x);
        scan_y = RadiusOffsetY[tile_or_best_armor] + BaseCurrent->y;
        if (on_map(scan_x, scan_y)) {
            Map *sq = map_loc(scan_x, scan_y);
            if (region_at(scan_x, scan_y) == own_region) {
                if (!(PlayersData[own_faction].flags & PFLAG_MAP_REVEALED) && !(sq->visibility & faction_mask)) {
                    foreign_presence_nearby = 1;
                    break;
                }
                if (sq->bit & 3) {
                    int owner = sq->val2 & 0xf;
                    if (owner < 8 && owner > 0 && owner != own_faction) {
                        foreign_presence_nearby = 1;
                        break;
                    }
                }
                int territory = whose_territory(own_faction, scan_x, scan_y, NULL, 0);
                if (territory > 0 && territory != own_faction) {
                    if (GameDataStateStorage.fields_.lock_masks_.human_mask_ & (1 << territory)) {
                        if (!(PlayersData[own_faction].diplo_treaties[territory] & DTREATY_PACT)) {
                            foreign_presence_nearby = 1;
                            break;
                        }
                    } else if (!(PlayersData[own_faction].diplo_treaties[territory] & DTREATY_TREATY)) {
                        foreign_presence_nearby = 1;
                        break;
                    }
                }
            }
        }
    } while (++tile_or_best_armor < 49);
    // Best choices: best_score scores, best_item ids.
    // One loop for both arrays, as the Mac twin (0x1F8F6C-0x1F8FD8: stwu 999999 and the
    // -69/99999 store per iteration). VC6 then stores best_score ahead of the loop (0x4F9FEF..)
    // and indexes best_item[i] (0x4FA010); a separate best_item loop is strength-reduced to a pointer.
    for (i = 0; i < 3; i++) {
        best_score[i] = 999999;
        best_item[i] = i ? 99999 : -69;
    }
    // Mac witness: the unit loop is a `for` guarded by the vehicle cap
    // (its body keeps its old indentation).
    if (PlayersData[own_faction].total_mil_veh < 512) {
    unit_weight = 999999;
    for (item_id = 0; item_id < 512; item_id++) {
    // Unit loop body (item_id = prototype id); the increment/test is at 0x4fd8f6 (chunk 3).
    if (veh_avail(item_id, own_faction, BaseIDCurrentSelected)) {
        unit_triad = Chassis[VehPrototypes[item_id].chassis_id].triad;
        unit_plan = VehPrototypes[item_id].plan;
        if (!unit_triad && has_abil(item_id, ABL_ARTILLERY)) {
            unit_plan = 16;
        }
        skip_governor_check = 0;
        second_slot = VehPrototypes[item_id].plan < PLAN_COLONIZATION;
        w = (VehPrototypes[item_id].cost + 2) << 8;
        // Triad switch. Case source order is land, sea, air, as in the Mac twin (its
        // command-center bitmask 0x1F9430 precedes the sea arm's is_coast 0x1F95CC).
        // VC6 lays air first (the dispatch fall-through), sea follows it and falls into
        // the join at 0x4fa54b, land is deferred past the plan dispatch (0x4fa5a9); the
        // case order does not change the code.
        switch (unit_triad) {
        case 0:
            if (Weapon[VehPrototypes[item_id].weapon_id].mode <= WPN_MODE_MISSILE) {
                int lim = 99;
                if (VehPrototypes[item_id].plan <= PLAN_COMBAT) {
                    // Mac 0x1F931C-0x1F9368: lim = 1, else lim = 2, each an `||` test. VC6
                    // threads the known region_plan == 2 into a second lim = 2 store (0x4FA603).
                    if (PlayersData[own_faction].target_assault_units
                        || (region_plan == PLAN_DEFENSIVE && (PlayersData[own_faction].region_flags[own_region] & 0x400))) {
                        lim = 1;
                    } else if (region_plan == PLAN_DEFENSIVE || (PlayersData[own_faction].region_flags[own_region] & 0x600)) {
                        lim = 2;
                    }
                }
                score = (region_queued_by_proto[item_id]
                        + range(region_units_by_proto[item_id] + queued_by_plan[unit_plan * 3] + region_units_by_plan[unit_plan * 3], 0, lim)
                        // Mac 0x1F93B8-0x1F93F4: the extra term is a conditional inside
                        // the sum; a separate `extra` if/else lets VC6 thread lim's
                        // region_plan == 2 path into its else arm, which the image does not.
                        + ((region_plan != PLAN_DEFENSIVE && !(PlayersData[own_faction].region_flags[own_region] & 0x400))
                               ? region_queued_by_plan[unit_plan * 3] : 0)
                        + 1) / 2;
                if (has_fac(FAC_COMMAND_CENTER, BaseIDCurrentSelected, 0)) {
                    w = (command_center_count + 2) * w / (command_center_count + 3);
                }
                if (!(GameDataStateStorage.fields_.lock_masks_.human_mask_ & faction_mask)
                    && (PlayersData[own_faction].flags & PFLAG_EMPHASIZE_LAND_POWER)) {
                    w /= 2;  // cross-jumped into the air arm's is_ocean_base tail (0x4fa2fe)
                }
            } else if (unit_plan == PLAN_COLONIZATION && region_plan == PLAN_COLONIZATION && !(BaseCurrent->state & 0x2000000)
                       && GameDataStateStorage.fields_.diff_level_current_ >= DLVL_LIBRARIAN) {
                score = 0;
            } else {
                score = region_units_by_plan[unit_plan * 3];
                if (!(unit_plan == PLAN_COLONIZATION && region_plan == PLAN_COLONIZATION && !(BaseCurrent->state & 0x1000000)
                      && GameDataStateStorage.fields_.diff_level_current_ >= DLVL_LIBRARIAN)) {
                    score += region_queued_by_plan[unit_plan * 3];
                    score += region_queued_by_proto[item_id];
                    if (unit_plan == PLAN_COLONIZATION) {
                        score += queued_by_plan[24];
                    }
                }
            }
            break;
        case 1: {
            if (region_plan != PLAN_NAVAL_TRANSPORT && !is_ocean_base
                && PlayersData[own_faction].region_total_combat_vehs[own_region]
                       < PlayersData[own_faction].region_total_bases[own_region] * 2 + 2) {
                goto next_unit_candidate;
            }
            if (!is_port(BaseIDCurrentSelected, 0)) {
                goto next_unit_candidate;
            }
            int coast = base_coast(BaseIDCurrentSelected);
            if (bad_reg(coast)) goto next_unit_candidate;
            if (sea_coasts(coast) < 2 && !is_ocean_base
                && (unit_plan == PLAN_NAVAL_TRANSPORT || Continents[coast].tile_count < 48)) {
                goto next_unit_candidate;
            }
            score = units_by_plan[unit_triad + unit_plan * 3] + queued_by_plan[unit_triad + unit_plan * 3] * 2;
            if (region_plan != PLAN_NAVAL_TRANSPORT && !is_ocean_base) {
                if (region_plan == PLAN_DEFENSIVE) score++;
                if (PlayersData[own_faction].region_flags[own_region] & 0x400) score++;
                score += region_queued_by_triad[1];
            }
            if (!(GameDataStateStorage.fields_.lock_masks_.human_mask_ & faction_mask)
                && (PlayersData[own_faction].flags & PFLAG_EMPHASIZE_SEA_POWER)) {
                w /= 2;
            }
            if (!(GameDataStateStorage.fields_.lock_masks_.human_mask_ & faction_mask)
                && (Players[own_faction].rule_flags & RFLAG_AQUATIC)) {
                w /= 2;
                settled_region_count++;  // BUG(original): persists for the following units
            }
            value = range(8 - settled_region_count, 4, 8);
            w = value * w / 8;
            int minerals = range(BaseCurrent->surplus[RSC_MINERALS], 1, 999);
            // Mac 0x1F9748: the scaled weight is its own value (r22), and so are the bounds.
            int lo = w;
            w = range(veh_cost(item_id, BaseIDCurrentSelected, NULL) * cost_factor(own_faction, 1, -1) * lo
                             / (minerals * 15),
                         lo, lo * 10);
            break;
        }
        case 2: {
            if (region_plan != PLAN_NAVAL_TRANSPORT && !is_ocean_base
                && PlayersData[own_faction].region_total_combat_vehs[own_region]
                       < PlayersData[own_faction].region_total_bases[own_region] * 2 + 2) {
                goto next_unit_candidate;
            }
            // The triad is the case value: VC6 propagates it after the row CSE, so
            // the image scales unit_plan*3 in each operand ([ebp+eax*4-0x3BC],
            // 0x4FA13E); a literal 2 would share a byte offset (shl eax,2).
            air_unit_count = queued_by_plan[unit_triad + unit_plan * 3];
            air_strength = units_by_plan[unit_triad + unit_plan * 3];
            int air_weight = (air_unit_count + air_strength != 0) + 1;
            if (region_plan != PLAN_NAVAL_TRANSPORT && unit_plan != PLAN_PLANET_BUSTER && !is_ocean_base) {
                if (PlayersData[own_faction].x_target >= 0) air_weight++;
                if (region_plan == PLAN_DEFENSIVE) air_weight++;
                if (PlayersData[own_faction].region_flags[own_region] & 0x400) air_weight++;
                air_weight += region_queued_by_triad[2];
            }
            w = air_weight * w;
            if (has_fac(FAC_AEROSPACE_COMPLEX, BaseIDCurrentSelected, 0)) {
                w = (aerospace_count + 2) * w / (aerospace_count + 3);
            }
            if (!(GameDataStateStorage.fields_.lock_masks_.human_mask_ & faction_mask)
                && (PlayersData[own_faction].flags & PFLAG_EMPHASIZE_AIR_POWER)) {
                w /= 2;
            }
            // Mac 0x1F9978: the store, then a reload for `score += air_strength`.
            int air_bonus = range(air_weight - 2, 0, 99);
            score = ((unit_plan != PLAN_AIR_SUPERIORITY) + 1) * air_unit_count + air_bonus;
            score += air_strength;
            int s = range(8 - settled_region_count, 4, 8) * w / 8;
            w = range(veh_cost(item_id, BaseIDCurrentSelected, NULL) * cost_factor(own_faction, 1, -1) * s
                               / (range(BaseCurrent->surplus[RSC_MINERALS], 1, 999) * 15),
                           s, s * 10);
            if (is_ocean_base) {
                w /= 2;  // tail shared with the triad 0 test at 0x4fa2fe
            }
            break;
        }
        }
        score++;
        // Plan switch (jump table 0x4fffb8). Its bodies for plans 9-11 lie in chunk 2 and
        // its end is 0x4fc68f (chunk 2).
        // Reads the plan field, as the Mac does (lbz 0x2a(r13) at 0x1f9a54, kept in r0 for the
        // convoy loop at 0x1fbd94); the image byte at [ebp-0x50] is VC6's CSE temp for that load, so the
        // switch copies dl (0x4FA55B `mov eax, edx`) and the loop compares dl (0x4FC609).
        switch (VehPrototypes[item_id].plan) {
        case PLAN_OFFENSIVE:  // offense
            w *= (region_plan <= PLAN_DEFENSIVE || ((region_plan == PLAN_NAVAL_TRANSPORT || is_ocean_base) && transport_plan_at_war)) ? 32 : 64;
            if (defender_count && !designated_defenders
                && PlayersData[own_faction].region_total_offensive_vehs[own_region] < guard_check(own_faction, own_region)) {
                w /= 2;
            }
            if (pact_attack_target_flags & 2) {
                w /= 2;
            } else if (pact_attack_target_flags & 1) {
                w = w * 3 / 4;
            }
            if (is_ocean_base && !unit_triad) {
                w *= 2;
            }
            if (focus_power && (unit_triad == 2 || !is_ocean_base)) {
                w /= 2;
                if (GameDataStateStorage.fields_.turn_current_num_ < 50) {
                    w /= 2;
                }
            }
            if (unit_triad == 2 && region_plan != PLAN_DEFENSIVE) {
                if (max(PlayersData[own_faction].enemy_air_attackers, PlayersData[own_faction].enemy_air_threat)
                    > queued_by_plan[unit_triad + unit_plan * 3] + units_by_plan[unit_triad + unit_plan * 3]) {
                    w /= 2;
                }
                if (max(PlayersData[own_faction].enemy_air_attackers, PlayersData[own_faction].enemy_air_threat) * 2
                    > queued_by_plan[unit_triad + unit_plan * 3] + units_by_plan[unit_triad + unit_plan * 3]) {
                    w /= 2;
                }
            }
            if (!(GameDataStateStorage.fields_.lock_masks_.human_mask_ & faction_mask)
                && Chassis[VehPrototypes[item_id].chassis_id].missile
                && (PlayersData[own_faction].extension_words_[PD_FLAGS_EXT] & 0x10)) {
                w /= 3;
            }
            break;
        case PLAN_COMBAT:  // combat
            i = (region_plan <= PLAN_DEFENSIVE || ((region_plan == PLAN_NAVAL_TRANSPORT || is_ocean_base) && transport_plan_at_war)) ? 24 : 32;
            w *= i;
            if (defender_count && !designated_defenders
                && PlayersData[own_faction].region_total_offensive_vehs[own_region] < guard_check(own_faction, own_region)) {
                w /= 2;
            }
            if (is_ocean_base && !unit_triad) {
                w *= 2;
            }
            if (focus_power && !is_ocean_base) {
                w /= 2;
                if (GameDataStateStorage.fields_.turn_current_num_ > 50) {
                    w /= 2;
                }
            }
            break;
        case PLAN_DEFENSIVE:  // defense
            w *= 16;
            if (surplus_count && !defense_need && has_fac_built(FAC_COMMAND_CENTER)) {
                w /= 2;
            }
            if (defender_count > 1 && !designated_defenders
                && PlayersData[own_faction].region_total_offensive_vehs[own_region] < guard_check(own_faction, own_region)) {
                w *= 2;
            }
            if (has_abil(item_id, ABL_TRANCE) && !stack_check(veh_id, 6, 0x40000, -1, -1)
                && PlayersData[own_faction].planet_ecology >= 4) {
                w = w * 2 / 3;
                social_morale = PlayersData[own_faction].soc_effect_pending.values_[SocialEffect::MORALE];
                if (social_morale <= 0) {
                    w = w * 2 / 3;
                }
            }
            if (has_abil(item_id, ABL_AAA)) {
                if (BaseCurrent->state & 0x100000) {
                    w /= 2;
                } else {
                    if (stack_check(veh_at(BaseCurrent->x, BaseCurrent->y), 6, 0x100, -1, -1)) {
                        w *= 3;
                    }
                    if (bases_with_state_100000) {
                        w /= 2;
                    } else if (!PlayersData[own_faction].enemy_air_attackers && !PlayersData[own_faction].enemy_missiles) {
                        w *= 4;
                    }
                }
            }
            if (focus_power || focus_tech || focus_growth) {
                if (GameDataStateStorage.fields_.turn_current_num_ > 25) {
                    w *= 2;
                }
                if (GameDataStateStorage.fields_.turn_current_num_ > 75) {
                    w *= 2;
                }
            }
            break;
        case PLAN_RECONNAISANCE: {  // reconnaissance
            const int has_trance = has_abil(item_id, ABL_TRANCE);
            if (!defense_need && (supported_trance_units || !has_trance)) {
                if ((!focus_growth && !region_plan && (region_units_by_proto[item_id] || region_queued_by_proto[item_id])) || region_plan == PLAN_DEFENSIVE) {
                    skip_governor_check = 1;
                }
                if (region_units_by_proto[item_id] + region_queued_by_proto[item_id] * 2
                        > (region_plan == PLAN_NAVAL_TRANSPORT ? 1 : (Continents[own_region].tile_count + 199) / 200)
                    && region_plan != PLAN_COLONIZATION) {
                    skip_governor_check = 1;
                }
                if (region_units_by_proto[item_id] > PlayersData[own_faction].current_num_bases
                        - range(GameDataStateStorage.fields_.turn_current_num_ / 50, 0,
                                     PlayersData[own_faction].current_num_bases - 1)) {
                    skip_governor_check = 1;
                }
            }
            if ((region_plan == PLAN_COLONIZATION || !units_outside_bases) && units_outside_bases < colony_site_count + focus_growth * 2
                && (focus_growth || (!focus_power && !focus_wealth && !focus_tech))
                && units_outside_bases < (PlayersData[own_faction].current_num_bases + 1) / ((focus_growth == 0) + 1)) {
                w *= 16;
            } else if (has_trance && !supported_trance_units) {
                w *= 32;
                if (BaseCurrent->eco_damage && region_plan != PLAN_DEFENSIVE) {
                    w /= 2;
                }
                if (region_plan > PLAN_DEFENSIVE) {
                    w /= 2;
                }
            } else {
                value = (!defense_need && !focus_growth && PlayersData[own_faction].best_armor_value >= 2) ? 0x80 : 0x20;
                w = value * w;
            }
            if (focus_power && PlayersData[own_faction].best_armor_value < 2 && !is_ocean_base) {
                w /= 2;
            }
            break;
        }
        case 6: {  // naval superiority (laid between reconnaissance and air superiority, 0x4fad54)
            if (!naval_base(BaseIDCurrentSelected)) goto next_unit_candidate;
            w = (war_stance != 1 ? 128 : 256) * w * 56 / MapAreaSqRoot;
            if (region_plan == PLAN_NAVAL_TRANSPORT) {
                w = w * 2 / 3;
            }
            if (has_fac_built(FAC_NAVAL_YARD)) {
                w = (naval_yard_count + 2) * w / (naval_yard_count + 3);
            }
            if (VehPrototypes[item_id].category == 21) {
                if (is_ocean_base) {
                    w /= 2;
                }
                if (units_by_plan[unit_plan * 3 + 1] + queued_by_plan[unit_plan * 3 + 1] >= units_by_plan[22]) {
                    w *= 2;
                }
                if (units_by_plan[22] > (queued_by_plan[unit_plan * 3 + 1] + units_by_plan[unit_plan * 3 + 1]) * 3 / 2) {
                    w /= 2;
                }
                break;
            }
            if (at_goal(own_faction, 6, BaseCurrent->x, BaseCurrent->y)) {
                w /= 2;
            }
            w = (range((units_by_plan[unit_triad + 18] - (PlayersData[own_faction].enemy_transports_packed & 0x7ff)) * 2 + 8
                                - PlayersData[own_faction].enemy_naval_reactor_total / 2, 0, 8) + 8) * w / 16;
            if (units_by_plan[19] + queued_by_plan[19] * 2 < naval_units_wanted) {
                w /= 2;
                if (region_plan == PLAN_NAVAL_TRANSPORT) {
                    w /= 2;
                }
            }
            if (queued_by_plan[19] + units_by_plan[19] < queued_by_plan[22] + units_by_plan[22]) {
                w /= 2;
                if (region_plan == PLAN_NAVAL_TRANSPORT) {
                    w /= 2;
                }
            }
            if (focus_growth) {
                w = w * 3 / 4;
            }
            if (PlayersData[own_faction].flags & 0x80000) {
                w /= 2;
            }
            if (Players[own_faction].rule_flags & RFLAG_AQUATIC) {
                w /= 2;
            }
            if (is_ocean_base) {
                w /= 2;
            }
            if (focus_power && is_ocean_base) {
                w /= 2;
            }
            break;
        }
        case 4:  // air superiority
            w *= 64;
            if (PlayersData[own_faction].extension_words_[PD_AIR_SUPERIORITY_UNITS] * 2 >= PlayersData[own_faction].extension_words_[PD_AIR_OFFENSIVE_UNITS]) {
                air_unit_count = queued_by_plan[unit_triad + unit_plan * 3] + units_by_plan[unit_triad + unit_plan * 3];
                if (air_unit_count > PlayersData[own_faction].enemy_air_attackers * 4 / 3) {
                    w *= 2;
                }
            } else if (PlayersData[own_faction].extension_words_[PD_AIR_SUPERIORITY_UNITS] < PlayersData[own_faction].extension_words_[PD_AIR_OFFENSIVE_UNITS] / 2) {
                w /= 2;
                if (PlayersData[own_faction].extension_words_[PD_AIR_SUPERIORITY_UNITS] < PlayersData[own_faction].extension_words_[PD_AIR_OFFENSIVE_UNITS] / 4) {
                    w /= 2;
                }
            }
            // The air count again in air_unit_count: the image adds units_by_plan into queued_by_plan's register and keeps
            // units_by_plan for the two tests (0x4FB01E-0x4FB032; r105 nm).
            air_unit_count = queued_by_plan[unit_triad + unit_plan * 3] + units_by_plan[unit_triad + unit_plan * 3];
            if (PlayersData[own_faction].enemy_air_attackers > air_unit_count) {
                if (!units_by_plan[unit_triad + unit_plan * 3]) {
                    w /= 2;
                }
                w /= 2;
                if (region_plan != PLAN_DEFENSIVE) {
                    if (!units_by_plan[unit_triad + unit_plan * 3]) {
                        w /= 2;
                    }
                    if (PlayersData[own_faction].enemy_air_attackers >= air_unit_count * 2) {
                        w /= 2;
                    }
                    w /= 2;
                }
            }
            if (!(BaseCurrent->state & 0x100000) && bases_with_state_100000) {
                w /= 2;
            }
            break;
        case 5:  // planet buster
            w *= 64;
            if (focus_power) {
                w /= 2;
                if (focus_wealth) {
                    w /= 2;
                }
            }
            if (region_queued_by_plan[unit_triad + unit_plan * 3] >= 2) goto next_unit_candidate;
            if (!queued_by_plan[unit_triad + unit_plan * 3] && units_by_plan[unit_triad + unit_plan * 3] < 2) {
                w /= 2;
            }
            best_rival_defense_pods = 4;  // highest orbital defense of the others
            buster_halved = 0;  // a target faction halved the weight already
            for (rival_id = 1; rival_id < 8; rival_id++) {
                if (rival_id != own_faction
                    && (!has_treaty(own_faction, rival_id, DTREATY_PACT)
                        || (GameDataStateStorage.fields_.lock_masks_.human_mask_ & (1 << rival_id)))) {
                    best_rival_defense_pods = max(best_rival_defense_pods, PlayersData[rival_id].satellites_[3]);
                    if (!buster_halved && (has_treaty(own_faction, rival_id, DTREATY_VENDETTA | DTREATY_WANT_REVENGE) || PlayersData[rival_id].major_atrocities)
                        && PlayersData[own_faction].planet_busters < PlayersData[rival_id].satellites_[3] + 1) {
                        buster_halved = 1;
                        w /= 2;
                    }
                }
            }
            if (PlayersData[own_faction].planet_busters > best_rival_defense_pods) goto next_unit_candidate;
            if (!(GameDataStateStorage.fields_.lock_masks_.human_mask_ & faction_mask)) {
                if (PlayersData[own_faction].extension_words_[PD_FLAGS_EXT] & 0x10) {
                    w /= 2;
                }
                if (PlayersData[own_faction].flags & PFLAG_COMMIT_ATROCIT_WANTONLY) {
                    w /= 2;
                }
            }
            break;
        case 13:  // tectonic payload
            w *= 64;
            if (region_queued_by_plan[unit_triad + unit_plan * 3] >= 2) goto next_unit_candidate;
            if (GameDataStateStorage.fields_.lock_masks_.human_mask_ & faction_mask) break;
            if (tech_priority && !power_priority) {
                w /= 2;
            }
            if (PlayersData[own_faction].extension_words_[PD_FLAGS_EXT] & 0x10) {
                w /= 2;
            }
            break;
        case 14:  // fungal payload
            w *= 64;
            if (PlayersData[own_faction].soc_effect_pending.values_[SocialEffect::PLANET] > 0) {
                w /= 2;
            }
            if (region_queued_by_plan[unit_triad + unit_plan * 3] >= 2) goto next_unit_candidate;
            if (GameDataStateStorage.fields_.lock_masks_.human_mask_ & faction_mask) break;
            if (growth_priority && !power_priority) {
                w /= 2;
            }
            if (PlayersData[own_faction].extension_words_[PD_FLAGS_EXT] & 0x10) {
                w /= 2;
            }
            break;
        case 7: {  // transport
            if (unit_triad == 1 && !transport_base(BaseIDCurrentSelected)) goto next_unit_candidate;
            w = (region_plan == PLAN_NAVAL_TRANSPORT ? 16 : (region_plan != PLAN_COLONIZATION ? 128 : 64)) * w;
            if (focus_growth || (focus_power && region_plan == PLAN_NAVAL_TRANSPORT)) {
                w /= 2;
                if (!queued_by_plan[unit_triad + 21] && !PlayersData[own_faction].proto_id_active[item_id] && unit_plan == PLAN_NAVAL_TRANSPORT) {
                    w /= 4;
                }
            }
            if (is_ocean_base && defense_need < 3) {
                w /= 4;
                if (!units_by_plan[unit_triad + 21]) {
                    w /= 4;
                }
            }
            if (has_abil(item_id, ABL_HEAVY_TRANSPORT)) {
                w = w * 3 / 4;
            }
            int lim = PlayersData[own_faction].current_num_bases / 2;
            if (lim < 2) {
                lim = 2;
            }
            if (units_by_plan[unit_triad + 21] >= lim) {
                w *= 2;
            }
            if (unit_plan == PLAN_NAVAL_TRANSPORT) {
                if (queued_by_plan[unit_triad + 18] + units_by_plan[unit_triad + 18] + units_by_plan[unit_triad + 21] + queued_by_plan[unit_triad + 21] < 2
                    && GameDataStateStorage.fields_.turn_current_num_ < 100) {
                    w /= 2;
                }
                if (!units_by_plan[unit_triad + 21] && !queued_by_plan[unit_triad + 21]
                    && (units_by_plan[unit_triad + 24] || queued_by_plan[unit_triad + 24]) && region_plan > PLAN_DEFENSIVE) {
                    w /= 2;
                }
            }
            if (BaseCurrent->assembly_turns) {
                w *= 2;
            }
            if (region_plan == PLAN_NAVAL_TRANSPORT) {
                if (defense_need >= 2 || unit_plan != PLAN_NAVAL_TRANSPORT) break;
                int regions = 0;
                const PlayerData &player = PlayersData[own_faction];
                for (int j = 1; j < 128; j++) {
                    if (player.region_total_bases[j]) {
                        regions++;
                    }
                }
                int want = (player.region_total_bases[own_region] + 3) / 4;
                if (regions > want) {
                    want = regions;
                }
                if (units_by_plan[unit_triad + unit_plan * 3] - (PlayersData[own_faction].proto_id_active[13] != 0) >= want) break;
                if (queued_by_plan[unit_triad + unit_plan * 3]) break;
                w /= 4;
            } else {
                if (war_stance == 1) {
                    w *= 2;
                }
                if (GameDataStateStorage.fields_.lock_masks_.human_mask_ & faction_mask) break;
                if (region_units_by_proto[item_id] > 1 || region_plan == PLAN_DEFENSIVE || (PlayersData[own_faction].region_flags[own_region] & 0x400)) {
                    skip_governor_check = 1;
                }
            }
            break;
        }
        default:
            break;  // also plan 12 and plans > 14 (position in the switch is immaterial)
        case 8:  // colony
            // The whole block below is skipped (to 0x4fb650) for a governed human base
            // whose governor only has the 0x20000 permission among 0xDFBE00.
            if (!(GameDataStateStorage.fields_.lock_masks_.human_mask_ & faction_mask)
                || (BaseCurrent->governor & 0xdfbe00) != 0x20000) {
                if (!((GameDataStateStorage.fields_.lock_masks_.human_mask_ & faction_mask)
                      && (BaseCurrent->governor & GOV_ACTIVE))) {
                    if (((GameDataStateStorage.fields_.lock_masks_.human_mask_ & faction_mask) || defense_need >= 3)
                        && BaseCurrent->population_size < 2) {
                        goto next_unit_candidate;
                    }
                    if (region_units_by_plan[unit_triad + 24] + region_queued_by_plan[unit_triad + 24] > 1 && region_plan != PLAN_COLONIZATION) goto next_unit_candidate;
                }
                if (BaseCurrent->surplus[RSC_NUTRIENTS] < 1 && (units_by_plan[unit_triad + 24] || region_queued_by_plan[unit_triad + 24])) {
                    goto next_unit_candidate;
                }
                if (unit_triad) {
                    if (!is_ocean_base
                        && ((GameDataStateStorage.fields_.lock_masks_.human_mask_ & faction_mask)
                            || !(PlayersData[own_faction].extension_words_[PD_FLAGS_EXT] & 4))
                        && (PlayersData[own_faction].proto_id_active[item_id] || queued_by_proto[item_id])) {
                        goto next_unit_candidate;
                    }
                } else {
                    if (is_ocean_base && (ocean_base_count < PlayersData[own_faction].current_num_bases || ocean_base_count < 3)) {
                        goto next_unit_candidate;
                    }
                    if (region_plan == PLAN_DEFENSIVE) {
                        goto next_unit_candidate;
                    }
                }
            }
            // The image keeps `state & 0x1000000` and the dword human test (chunk 1's esi)
            // in registers across this block: common subexpressions, not variables.
            if (BaseCurrent->state & 0x1000000) {
                // Mac 0x1FAC44-0x1FAC8C computes the expression twice: written out, not a variable.
                score += (PlayersData[own_faction].current_num_bases
                    - GameDataStateStorage.fields_.turn_current_num_
                        / ((GameDataStateStorage.fields_.lock_masks_.human_mask_ & faction_mask) ? 40 : 20)
                    - power_priority - growth_priority - 1 < 0) ? 0 : PlayersData[own_faction].current_num_bases
                    - GameDataStateStorage.fields_.turn_current_num_
                        / ((GameDataStateStorage.fields_.lock_masks_.human_mask_ & faction_mask) ? 40 : 20)
                    - power_priority - growth_priority - 1;
            }
            w *= 5;
            if (BaseCurrent->population_size < 2
                && (BaseCurrent->surplus[RSC_NUTRIENTS] < BaseCurrent->surplus[RSC_MINERALS]
                    || BaseCurrent->surplus[RSC_NUTRIENTS] < 1)) {
                w *= 2;
            } else if (region_plan > PLAN_DEFENSIVE && !(BaseCurrent->state & 0x1000000)) {
                if (!(GameDataStateStorage.fields_.lock_masks_.human_mask_ & faction_mask) || region_plan != PLAN_NAVAL_TRANSPORT
                    || PlayersData[own_faction].current_num_bases < GameDataStateStorage.fields_.base_current_count_ / 5
                    || PlayersData[own_faction].current_num_bases < 10) {
                    if ((GameDataStateStorage.fields_.lock_masks_.human_mask_ & faction_mask)
                        && (BaseCurrent->governor & GOV_ACTIVE)) {
                        if (focus_growth) {
                            w /= range(GameDataStateStorage.fields_.diff_level_current_ + 1, 2, 99);
                        } else if (focus_wealth || focus_power) {
                            w /= 2;
                        }
                    } else {
                        w /= GameDataStateStorage.fields_.diff_level_current_ + 1;
                    }
                }
            }
            if (PlayersData[own_faction].extension_words_[PD_FLAGS_EXT] & 1) {
                w /= 2;
            }
            if (PlayersData[own_faction].region_flags[own_region] & 0x400) {
                w *= 2;
                skip_governor_check = 1;
            }
            if (GameDataStateStorage.fields_.game_rules_ & RULES_SCN_VICT_ALL_BASE_COUNT_OBJ) {
                w /= 2;
                if (region_plan == PLAN_COLONIZATION) {
                    w /= 2;
                }
            }
            if (!unit_triad) {
                if ((GameDataStateStorage.fields_.lock_masks_.human_mask_ & faction_mask)
                    && GameDataStateStorage.fields_.turn_current_num_ > 100) {
                    goto next_unit_candidate;
                }
                // region_units_by_plan/region_queued_by_plan [9] = land reconnaissance, [27] = land terraforming
                if (region_plan == PLAN_COLONIZATION
                    && (region_units_by_plan[PLAN_TERRAFORMING] || region_queued_by_plan[PLAN_TERRAFORMING] || !PlayersData[own_faction].region_territory_pods[own_region])
                    && (region_units_by_plan[27] || region_queued_by_plan[27] || !has_tech(VehPrototypes[1].preq_tech, own_faction))
                    && !(PlayersData[own_faction].region_flags[own_region] & 0x20)) {
                    w /= 2;
                }
                if (!units_by_plan[unit_plan * 3] && !queued_by_plan[unit_plan * 3] && BaseCurrent->surplus[RSC_NUTRIENTS] >= 0
                    && region_plan != PLAN_DEFENSIVE
                    && (!(PlayersData[own_faction].region_flags[own_region] & 0x401) || region_plan == PLAN_NAVAL_TRANSPORT)) {
                    w /= 2;
                }
                if (defense_need < 3 && !region_units_by_plan[unit_plan * 3] && !region_queued_by_plan[unit_plan * 3]) {
                    if (region_plan == PLAN_COLONIZATION || (region_plan == PLAN_NAVAL_TRANSPORT && !(BaseCurrent->state & 0x1000000) && MapOceanCoverage < 1)) {
                        w /= 2;
                        if (PlayersData[own_faction].current_num_bases == 1) {
                            w /= 4;
                        }
                    }
                }
            } else {
                if (is_ocean_base) {
                    w /= 2;
                    if (PlayersData[own_faction].current_num_bases < 4) {
                        w /= 2;
                    }
                    if (PlayersData[own_faction].current_num_bases < 8) {
                        w /= 2;
                    }
                    if (Players[own_faction].rule_flags & RFLAG_AQUATIC) {
                        w /= 2;
                    }
                }
                if (MapOceanCoverage > 1) {
                    w /= 2;
                    if (defense_need < 3 && !region_queued_by_plan[unit_triad + unit_plan * 3] && !region_units_by_plan[unit_triad + unit_plan * 3]
                        && !(BaseCurrent->state & 0x1000000)) {
                        w /= 2;
                    }
                }
                if (BaseCurrent->surplus[RSC_NUTRIENTS] >= Rules.nutrient_req_citizen && (region_plan == PLAN_NAVAL_TRANSPORT || is_ocean_base)) {
                    w /= 2;
                }
                if (!is_ocean_base && region_plan != PLAN_NAVAL_TRANSPORT
                    && ((GameDataStateStorage.fields_.lock_masks_.human_mask_ & faction_mask)
                        || !(PlayersData[own_faction].extension_words_[PD_FLAGS_EXT] & 4))) {
                    w *= 2;
                }
                if (!(GameDataStateStorage.fields_.lock_masks_.human_mask_ & faction_mask)
                    && (PlayersData[own_faction].extension_words_[PD_FLAGS_EXT] & 4)) {
                    w /= 2;
                }
            }
            if (region_plan != PLAN_COLONIZATION || PlayersData[own_faction].region_total_bases[own_region] > 1) {
                if (PlayersData[own_faction].current_num_bases >= 3 && mineral_output_key == PlayersData[own_faction].best_mineral_output) {
                    w *= 2;
                }
                if (PlayersData[own_faction].current_num_bases >= 4 && BaseCurrent->population_size > largest_other_population) {
                    w *= 2;
                }
                if ((GameDataStateStorage.fields_.lock_masks_.human_mask_ & faction_mask)
                    && PlayersData[own_faction].current_num_bases
                        >= (PlayersData[own_faction].diff_level + 1) * GameDataStateStorage.fields_.turn_current_num_ / 40) {
                    w *= 3;
                }
            }
            if (!strcmp(Players[own_faction].filename, "BELIEVE")
                && !(GameDataStateStorage.fields_.lock_masks_.human_mask_ & faction_mask)
                && !(PlayersData[own_faction].region_flags[own_region] & 1)) {
                w /= 2;
            }
            if (focus_growth) {
                w /= 2;
            }
            break;

        case PLAN_TERRAFORMING:
            w *= war_stance ? 6 : 4;
            if (focus_wealth) {
                w /= 2;
            } else if (focus_power) {
                w *= 2;
            }
            if (PlayersData[own_faction].extension_words_[PD_FLAGS_EXT] & 2) {
                w /= 2;
            }
            if (unit_triad == 1) {
                // sea formers; units_by_plan/region_units_by_plan [28] = sea terraforming
                if ((region_queued_by_proto[item_id] || units_by_plan[28] > ocean_base_count / 2) && !is_ocean_base) {
                    goto next_unit_candidate;
                }
                if (BaseCurrent->state & 0x80000) {
                    goto next_unit_candidate;
                }
                if (!is_ocean_base && (region_plan <= PLAN_DEFENSIVE || (region_plan != PLAN_NAVAL_TRANSPORT && units_by_plan[28]))) {
                    goto next_unit_candidate;
                }
                if (transport_plan_at_war && !is_ocean_base && units_by_plan[28]) {
                    goto next_unit_candidate;
                }
                if (!defense_need) {
                    if (is_ocean_base && region_units_by_proto[item_id] < ocean_base_count) {
                        w /= 2;
                    }
                    if (region_units_by_proto[item_id] < ocean_base_count / 2) {
                        w /= 2;
                    }
                    if (!units_by_plan[28] && !transport_plan_at_war) {
                        w /= 2;
                    }
                }
                if (region_units_by_plan[28] >= ocean_base_count) {
                    goto next_unit_candidate;
                }
                if (is_ocean_base) {
                    w /= 2;
                }
                break;
            }
            if (is_ocean_base) {
                goto next_unit_candidate;
            }
            formers_in_region = region_units_by_plan[unit_triad + 27];  // formers of this triad in the region
            if (!formers_in_region && !region_queued_by_proto[item_id] && GameDataStateStorage.fields_.turn_current_num_ < 25
                && !focus_power && !focus_growth) {
                defense_need = 0;  // BUG(original): the need persists for the following units
            }
            // The image's `defense_need = 0` path jumps to this test (0x4FBCE3 -> 0x4FBCEB) instead of past it: the
            // test reads the array, not formers_in_region, so jump threading cannot prove it.
            if (defense_need < 3 && !region_units_by_plan[unit_triad + 27] && !region_queued_by_proto[item_id]) {
                if (!(GameDataStateStorage.fields_.lock_masks_.human_mask_ & faction_mask)
                    && (region_plan == PLAN_COLONIZATION || GameDataStateStorage.fields_.turn_current_num_ < 40)) {
                    w /= 16;
                }
                if (region_plan == PLAN_NAVAL_TRANSPORT) {
                    w /= 2;
                }
            }
            if (region_plan == PLAN_DEFENSIVE) {
                goto next_unit_candidate;
            }
            rflags = PlayersData[own_faction].region_flags[own_region];
            if (rflags & 0x400) {
                w <<= 2;
            }
            if (!defense_need && !focus_power) {
                base_state = BaseCurrent->state;
                if (!(base_state & 0x20)
                    && region_units_by_plan[unit_triad + unit_plan * 3] < PlayersData[own_faction].region_total_bases[own_region]) {
                    if (region_plan != PLAN_DEFENSIVE && (wealth_priority || tech_priority || (!foreign_presence_nearby && region_plan > PLAN_DEFENSIVE))) {
                        w /= 2;
                    }
                    if (region_plan == PLAN_NAVAL_TRANSPORT || (base_state & 0x2000000)) {
                        if (!wealth_priority && !tech_priority && foreign_presence_nearby) {
                            w /= 2;
                        } else {
                            w /= 4;
                        }
                    }
                }
                if (region_plan > PLAN_DEFENSIVE) {
                    if (region_units_by_plan[unit_triad + unit_plan * 3] <= PlayersData[own_faction].region_total_bases[own_region]) {
                        w /= 2;
                    }
                    if (region_units_by_plan[unit_triad + unit_plan * 3] <= (PlayersData[own_faction].region_total_bases[own_region] + 1) / 2
                        && (!(rflags & 0x20) || !foreign_presence_nearby)
                        && (wealth_priority || tech_priority || !foreign_presence_nearby)) {
                        w /= 2;
                    }
                }
            }
            if (BaseCurrent->state & 0x20) {
                w *= 3;
            }
            if (formers_in_region >= PlayersData[own_faction].region_total_bases[own_region]) {
                goto next_unit_candidate;
            }
            if (formers_in_region >= PlayersData[own_faction].region_total_bases[own_region] * 2 / 3 && (!region_plan || region_plan == PLAN_DEFENSIVE)) {
                w = w * 3 / 2;
            }
            if (!MapCloudCover) {
                w /= 2;
            }
            break;

        case PLAN_INFO_WARFARE: {
            int candidate;
            if (region_units_by_plan[unit_triad + unit_plan * 3] >= PlayersData[own_faction].region_total_bases[own_region]) {
                goto next_unit_candidate;
            }
            if ((GameDataStateStorage.fields_.lock_masks_.human_mask_ & faction_mask)
                && queued_by_plan[unit_triad + unit_plan * 3] + units_by_plan[unit_triad + unit_plan * 3] > 1) {
                goto next_unit_candidate;
            }
            stand_down_threshold = 0;
            if (defense_need < 2 && GameDataStateStorage.fields_.diff_level_current_ > DLVL_TALENT && specialist_need < 2) {
                if (!strcmp(Players[own_faction].filename, "PEACE")) {
                    stand_down_threshold = 1;
                }
                if (at_climax(own_faction)) {
                    stand_down_threshold++;
                }
            }
            if (PlayersData[own_faction].extension_words_[PD_FLAGS_EXT] & 8) {
                stand_down_threshold += 2;
            }
            if (region_queued_by_plan[unit_triad + unit_plan * 3] > stand_down_threshold) {
                goto next_unit_candidate;
            }
            candidate = -1;
            // The stolen-data sum shares tile_or_best_armor's slot in the image (slot membership).
            stolen_data_total = 0;
            mind_control_total = 0;
            int rival_count = 0;
            for (i = 1; i < 8; i++) {
                if (i == own_faction) {
                    continue;
                }
                mind_control_total += PlayersData[own_faction].diplo_mind_control[i];
                stolen_data_total += PlayersData[own_faction].stolen_data_count[i];
                if (!PlayersData[i].region_total_bases[own_region]) {
                    continue;
                }
                if (has_project(SP_HUNTER_SEEKER_ALGO, i)) {
                    continue;
                }
                if (!has_treaty(own_faction, i, DTREATY_COMMLINK)) {
                    continue;
                }
                rival_count++;
                if (has_treaty(own_faction, i, DTREATY_PACT | DTREATY_TREATY | DTREATY_TRUCE)) {
                    if (!(GameDataStateStorage.fields_.lock_masks_.human_mask_ & (1 << i)) && !(GameDataStateStorage.fields_.lock_masks_.human_mask_ & faction_mask)) {
                        continue;
                    }
                    if (!stand_down_threshold) {
                        if (has_treaty(own_faction, i, 0x1000000)) {
                            if (PlayersData[i].ranking < PlayersData[own_faction].ranking) {
                                continue;
                            }
                            if ((PlayersData[i].tech_ranking - PlayersData[own_faction].tech_ranking) / 2
                                < ((PlayersData[i].ranking != 7) ? 3 : 6)) {
                                continue;
                            }
                        } else if (PlayersData[i].ranking < PlayersData[own_faction].ranking
                                   && PlayersData[i].tech_ranking < PlayersData[own_faction].tech_ranking) {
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
                if (((region_plan == PLAN_NAVAL_TRANSPORT && GameDataStateStorage.fields_.diff_level_current_ > DLVL_SPECIALIST) || focus_tech)
                    && !region_units_by_plan[unit_triad + unit_plan * 3]) {
                    candidate = GameDataStateStorage.fields_.faction_rankings_[7];
                }
                if (candidate < 0) {
                    goto next_unit_candidate;
                }
            }
            if (candidate == own_faction) {
                goto next_unit_candidate;
            }
            int target = candidate;
            // Its own local (Mac stack home 0x2514; air_strength and triad_speed live in registers there): numbered here, it sorts
            // between stand_down_threshold and military_ratio, so the chain subtracts in source order as the image does.
            const PlayerData *actor = &PlayersData[own_faction];
            int energy_ratio;
            if (GameDataStateStorage.fields_.lock_masks_.human_mask_ & faction_mask) {
                energy_ratio = 0;
            } else {
                energy_ratio = actor->energy_reserves / range(PlayersData[target].energy_reserves, 100, 999999);
            }
            int military_ratio;
            if (GameDataStateStorage.fields_.lock_masks_.human_mask_ & faction_mask) {
                military_ratio = 0;
            } else {
                military_ratio = PlayersData[target].mil_strength_1
                    / range(actor->mil_strength_1, actor->current_num_bases + 1, 999999);
            }
            // The target's difficulty is target_difficulty (image [ebp-0xbc], 5 at 0x4FC290). The Centauri Preserve
            // count (0x4F8484/0x4F918A) shares that home but is its own variable, preserve_count: as
            // one target_difficulty the summed count walks it into the wrong home (slotpack need 21 -> 18 moves).
            if (GameDataStateStorage.fields_.game_rules_ & RULES_INTENSE_RIVALRY) {
                target_difficulty = 5;
            } else {
                target_difficulty = PlayersData[target].diff_level;
            }
            w = range(actor->tech_ranking
                          / ((GameDataStateStorage.fields_.lock_masks_.human_mask_ & faction_mask) ? 4 : 2)
                          - PlayersData[target].tech_ranking
                          / ((GameDataStateStorage.fields_.lock_masks_.human_mask_ & faction_mask) ? 4 : 2)
                          + PlayersData[target].soc_effect_pending.values_[SocialEffect::PROBE]
                          - target_difficulty - military_ratio - energy_ratio - stand_down_threshold
                          + region_units_by_plan[unit_triad + unit_plan * 3] + bit_count(has_treaty(own_faction, target, DTREATY_PACT | DTREATY_TREATY | DTREATY_TRUCE)) + 13,
                      1, 16)
                * w * 3 / (tech_priority - power_priority + 3);
            if (!(GameDataStateStorage.fields_.lock_masks_.human_mask_ & faction_mask)) {
                if (has_tech(Chassis[5].preq_tech, target) && !has_tech(Chassis[5].preq_tech, own_faction)) {
                    w /= 2;
                }
                if (has_tech(Chassis[8].preq_tech, target) && !has_tech(Chassis[8].preq_tech, own_faction)) {
                    w /= 2;
                }
                if (has_tech(Weapon[16].preq_tech, target) && !has_tech(Weapon[16].preq_tech, own_faction)) {
                    w /= 2;
                }
                if (has_tech(Facility[FAC_ASCENT_TO_TRANSCENDENCE].preq_tech, target) && !has_tech(Facility[FAC_ASCENT_TO_TRANSCENDENCE].preq_tech, own_faction)) {
                    w /= 2;
                }
                for (int reactor = 1; reactor <= 3; reactor++) {
                    if (has_tech(Reactor[reactor].preq_tech, target) && !has_tech(Reactor[reactor].preq_tech, own_faction)) {
                        w /= 2;
                    }
                }
                if (PlayersData[target].best_weapon_value > PlayersData[own_faction].best_weapon_value
                    || PlayersData[target].best_armor_value > PlayersData[own_faction].best_armor_value) {
                    w /= 2;
                }
            }
            if (region_plan != PLAN_NAVAL_TRANSPORT && (PlayersData[own_faction].region_flags[own_region] & 0x20) && rival_count) {
                if (focus_tech && !units_by_plan[unit_triad + unit_plan * 3] && !queued_by_plan[unit_triad + unit_plan * 3]) {
                    w /= 2;
                }
            } else {
                if (!has_tech(Chassis[3].preq_tech, own_faction)) {
                    goto next_unit_candidate;
                }
                if (region_units_by_plan[unit_triad + unit_plan * 3] && stolen_data_total + mind_control_total < 3) {
                    goto next_unit_candidate;
                }
                if (GameDataStateStorage.fields_.lock_masks_.human_mask_ & faction_mask) {
                    w *= 2;
                }
                if (queued_by_plan[unit_triad + unit_plan * 3] + units_by_plan[unit_triad + unit_plan * 3]) {
                    w *= 2;
                }
            }
            if (!(GameDataStateStorage.fields_.lock_masks_.human_mask_ & faction_mask)
                && (PlayersData[own_faction].extension_words_[PD_FLAGS_EXT] & 8)) {
                w /= 4;
            }
            if (war_stance == 1 && aggression > 0) {
                score *= 2;
            }
            break;
        }

        case PLAN_SUPPLY_CONVOY: {
            if (GameDataStateStorage.fields_.lock_masks_.human_mask_ & faction_mask) {
                goto next_unit_candidate;
            }
            if (region_plan <= PLAN_DEFENSIVE) {
                goto next_unit_candidate;
            }
            int convoy_weight = w;
            quiet_or_convoys = 3;  // Remaining convoy allowance, in the weight slot at 0x4FC5EB.
            for (i = 0; i < GameDataStateStorage.fields_.vehicle_current_count_; i++) {
                if (Vehs[i].faction_id == own_faction
                    && VehPrototypes[Vehs[i].proto_id].plan == VehPrototypes[item_id].plan) {
                    if (Vehs[i].home_base_id == BaseIDCurrentSelected) {
                        convoy_weight *= 2;
                    }
                    if (Vehs[i].order != ORDER_CONVOY) {
                        quiet_or_convoys = 0;
                        break;
                    }
                    if (quiet_or_convoys) {
                        quiet_or_convoys--;
                    }
                    convoy_weight = convoy_weight * 3 / 2;
                }
            }
            if (!quiet_or_convoys) {
                goto next_unit_candidate;
            }
            if (!allow_specialist_scan && region_plan == PLAN_NAVAL_TRANSPORT && PlayersData[own_faction].ai_tech) {
                convoy_weight /= 2;
            }
            w = convoy_weight * 768 / BaseCurrent->population_size;
            break;
        }
        }
        // Prototypes: compare with the faction's best active designs.
        if (item_id >= 64 && !(VehPrototypes[item_id].flags & PROTO_TYPED_COMPLETE)) {
            // One chained assignment: best_weapon is numbered before improves_on_existing, so it is the destination of
            // the add at 0x4FC881; the stores still run improves_on_existing first.
            best_weapon = tile_or_best_armor = proto_abilities = best_speed_by_triad[0] = best_speed_by_triad[1] = best_speed_by_triad[2] = improves_on_existing = 0;
            for (int prototype_scan = 0; prototype_scan < 128; prototype_scan++) {
                int id = (prototype_scan < 64) ? prototype_scan : own_faction * 64 + prototype_scan - 64;
                if (id == item_id) {
                    continue;
                }
                if (!(VehPrototypes[id].flags & PROTO_ACTIVE)) {
                    continue;
                }
                if (id >= 64 && !(VehPrototypes[id].flags & PROTO_TYPED_COMPLETE)) {
                    continue;
                }
                best_weapon = max(best_weapon, weap_val(id, own_faction));
                // BUG(original): arm_val takes an armor id but is passed the prototype id.
                tile_or_best_armor = max(tile_or_best_armor, arm_val(id, own_faction));
                proto_abilities |= VehPrototypes[id].ability_flags;
                best_speed_by_triad[Chassis[VehPrototypes[id].chassis_id].triad]
                    = max(best_speed_by_triad[Chassis[VehPrototypes[id].chassis_id].triad], speed_proto(id));
            }
            int wv = weap_val(item_id, own_faction);
            int av = arm_val(item_id, own_faction);  // BUG(original): prototype id as armor id
            int sp = speed_proto(item_id);
            if (unit_plan == PLAN_DEFENSIVE) {
                if (Armor[VehPrototypes[item_id].armor_id].defense_rating != 1 && av > tile_or_best_armor
                    && (av > tile_or_best_armor + 1 || region_plan == PLAN_NAVAL_TRANSPORT)) {
                    w = w * 2 / 3;
                    improves_on_existing = 1;
                }
            } else if (unit_plan <= PLAN_COMBAT && wv > best_weapon + ((region_plan == PLAN_NAVAL_TRANSPORT && enemy_sees_our_base) ? 0 : 1)) {
                    improves_on_existing = 1;
                }
            if (sp > best_speed_by_triad[Chassis[VehPrototypes[item_id].chassis_id].triad]) {
                improves_on_existing = 1;
            }
            if (!has_skunkworks) {
                if (unit_plan != PLAN_PLANET_BUSTER || PlayersData[own_faction].planet_busters) {
                    if (!improves_on_existing) {
                        score += range((region_plan > PLAN_DEFENSIVE) - (focus_power || focus_tech) + growth_priority, 0, 2);
                    }
                    if (region_plan == PLAN_COLONIZATION || (region_plan == PLAN_NAVAL_TRANSPORT && !(BaseCurrent->state & 0x1000000))) {
                        if (unit_plan != PLAN_COLONIZATION) {
                            if (!focus_power) {
                                score++;
                                if (!enemy_sees_our_base && !(GameDataStateStorage.fields_.lock_masks_.human_mask_ & faction_mask)) {
                                    w *= 2;
                                }
                            }
                            if (!improves_on_existing) {
                                if (GameDataStateStorage.fields_.turn_current_num_ < 50) {
                                    w *= 2;
                                }
                                if (GameDataStateStorage.fields_.turn_current_num_ < 100
                                    && !(GameDataStateStorage.fields_.lock_masks_.human_mask_ & faction_mask)) {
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
                if (defense_need >= 3) {
                    w <<= 3;
                }
            }
            if (!queued_by_proto[item_id]) {
                int lim = min(PlayersData[own_faction].best_mineral_output - 1,
                              PlayersData[own_faction].best_mineral_output * 3 / 4);
                if (mineral_output_key >= lim && BaseCurrent->queue_production_id[0] > -70 && !has_skunkworks) {
                    if (skunkworks_count < 2) {
                        w /= 2;
                    }
                    if (VehPrototypes[item_id].plan == PlayersData[own_faction].region_base_plan[own_region]) {
                        w /= 2;
                    }
                    if (VehPrototypes[item_id].plan == PLAN_COMBAT && PlayersData[own_faction].region_base_plan[own_region] <= PLAN_DEFENSIVE) {
                        w /= 2;
                    }
                    if (improves_on_existing && PlayersData[own_faction].region_base_plan[own_region] == PLAN_NAVAL_TRANSPORT && enemy_sees_our_base) {
                        w /= 2;
                    }
                    if (VehPrototypes[item_id].plan == PLAN_COMBAT && (tech_priority || wealth_priority)) {
                        w /= 2;
                    }
                    if (VehPrototypes[item_id].plan == PLAN_OFFENSIVE && (power_priority || growth_priority)) {
                        w /= 2;
                    }
                }
                if (has_skunkworks) {
                    w = w * 2 / 3;
                } else if (skunkworks_count) {
                    w = (skunkworks_count + 5) * w / 5;
                }
                if (has_skunkworks || skunkworks_count < PlayersData[own_faction].current_num_bases / 4) {
                    switch (PlayersData[own_faction].region_base_plan[own_region]) {
                    case 0:
                    case 2:
                        if (VehPrototypes[item_id].plan == PlayersData[own_faction].region_base_plan[own_region]) {
                            w /= 2;
                        }
                        if (VehPrototypes[item_id].plan != PLAN_COMBAT) {
                            break;
                        }
                        // fall through
                    case 8:
                        w = w * 3 / 4;
                        break;
                    case 7:
                        if (VehPrototypes[item_id].plan == PLAN_NAVAL_TRANSPORT) {
                            w /= 2;
                        }
                        if (VehPrototypes[item_id].plan == PLAN_NAVAL_SUPERIORITY) {
                            w = w * 3 / 4;
                        }
                        break;
                    }
                }
            } else if (!has_skunkworks) {
                goto next_unit_candidate;
            }
            if (Weapon[VehPrototypes[item_id].weapon_id].mode > WPN_MODE_MISSILE && !has_skunkworks) {
                w *= 2;
            }
            if (mineral_output_key >= PlayersData[own_faction].best_mineral_output * 2 / 3 && region_plan != PLAN_COLONIZATION) {
                w = w * 2 / 3;
            }
            if (mineral_output_key < PlayersData[own_faction].best_mineral_output / 2) {
                if (!has_skunkworks && !(improves_on_existing && unit_plan == PLAN_DEFENSIVE)) {
                    w *= 2;
                }
            } else {
                if (!unproven_protos_queued && region_plan != PLAN_COLONIZATION) {
                    w = w * 3 / 4;
                }
                if (focus_tech && !has_skunkworks) {
                    w /= 2;
                }
            }
        }

        // Defense needs (prio capped by the need), or the cost of supporting one more unit.
        // if (defense_need) { ... } else { L_4fce99 (chunk 3) } ; join at unit_scored (chunk 3)
        if (defense_need) {
        // Mac witness: one test chain; plan 0 needs the ability and the base flag,
        // plan 1 the guard condition, then the plan-3 armor test is a separate if.
        if (unit_plan != PLAN_DEFENSIVE && unit_plan != PLAN_RECONNAISANCE
            && (unit_plan != PLAN_OFFENSIVE || (has_abil(item_id, ABL_ARTILLERY) && (BaseCurrent->state & 0x200000)))
            && (unit_plan != PLAN_COMBAT || defense_need == 3
                || (designated_defenders + defense_limit >= garrison_needed
                    && PlayersData[own_faction].region_total_offensive_vehs[own_region] >= guard_check(own_faction, own_region)))
            && (unit_plan != PLAN_COMBAT || ((!region_plan || region_plan == PLAN_NAVAL_TRANSPORT) && designated_defenders + defense_limit >= garrison_needed))) {
            if (defense_need == 3
                && (!(GameDataStateStorage.fields_.lock_masks_.human_mask_ & faction_mask)
                    || (BaseCurrent->governor & GOV_MAY_PROD_LAND_DEFENS))) {
                skip_governor_check = 1;
            }
        } else {
            if (unit_plan == PLAN_RECONNAISANCE && PlayersData[own_faction].best_armor_value > 1 && defense_need < 3) {
                w *= 2;
            }
            if (!designated_defenders && defense_limit < garrison_needed && VehPrototypes[item_id].plan > PLAN_COMBAT) {
                w *= 2;
            }
            if (has_abil(item_id, ABL_TRANCE) && stack_check(veh_id, 6, 0x40000, -1, -1) < defense_limit / 2 - 1) {
                w /= 2;
            }
            if (has_abil(item_id, ABL_COMM_JAMMER) && stack_check(veh_id, 6, 0x200, -1, -1) < defense_limit / 2 - 1) {
                w /= 2;
            }
            if (defense_need == 3) {
                mineral_cost = VehPrototypes[item_id].cost;
                w *= (mineral_cost + 1) / 2;
                if ((unit_plan == PLAN_DEFENSIVE || PlayersData[own_faction].best_armor_value == 1)
                    && (item_id < 64 || (VehPrototypes[item_id].flags & PROTO_TYPED_COMPLETE))) {
                    score = 0;
                    goto apply_region_combat_flags;
                }
            }
            // falls into the rank cap at L_4fce6a/L_4fce6d (chunk 3)
            // ---- chunk 3: 0x4FCE6A-0x4FE99D ----
            // Unit loop, tail of the plan weighting (need == 3 handled by chunk 2): cap the rank.
            // Mac 0x1FC7D8-0x1FC7F8: an unconditional store of the smaller value (score reloaded on
            // the `<` arm) inside the specialist_need test.
            if (specialist_need < 2) {
                score = min(score, 1 << (3 - defense_need));
            }
        }
        } else {
        // Else-branch of chunk 2's `if (defense_need)` (0x4fcc7b): no defense need.
        if (VehPrototypes[item_id].plan <= PLAN_TERRAFORMING && BaseCurrent->intake_2[RSC_MINERALS]
            && (VehPrototypes[item_id].plan != PLAN_NAVAL_TRANSPORT || region_plan != PLAN_NAVAL_TRANSPORT)) {
            // SUPPORT is read in each test (one CSE load, 0x4FCECC..0x4FCED5 builds
            // it in eax from [ebp-4]); a `support` local takes edx for the base (ap r90).
            int cons = BaseCurrent->consumption[RSC_MINERALS];
            int free_units, extra;
            if (PlayersData[own_faction].soc_effect_pending.values_[SocialEffect::SUPPORT] >= 3) {
                free_units = BaseCurrent->population_size;
                extra = 1;
            } else if (PlayersData[own_faction].soc_effect_pending.values_[SocialEffect::SUPPORT] <= -4) {
                free_units = 0;
                extra = 2;
            } else if (PlayersData[own_faction].soc_effect_pending.values_[SocialEffect::SUPPORT] <= -3) {
                free_units = 0;
                extra = 1;
            } else if (PlayersData[own_faction].soc_effect_pending.values_[SocialEffect::SUPPORT] == -2) {
                free_units = 1;
                extra = 1;
            } else {
                free_units = PlayersData[own_faction].soc_effect_pending.values_[SocialEffect::SUPPORT] + 2;
                extra = 1;
            }
            if (BaseCurrentForcesSupported >= free_units) {
                cons += extra;
            }
            int t = (wealth_priority - (war_stance || transport_plan_at_war) - power_priority + 3) * cons;
            w = (t * t / 9 + BaseCurrent->intake_2[RSC_MINERALS]) * w
                   / BaseCurrent->intake_2[RSC_MINERALS];
        }
        }
    apply_region_combat_flags:
        if (PlayersData[own_faction].region_flags[own_region] & 0x4200) {
            if (VehPrototypes[item_id].plan == PLAN_OFFENSIVE || VehPrototypes[item_id].plan == PLAN_COMBAT
                || VehPrototypes[item_id].plan == PLAN_AIR_SUPERIORITY || VehPrototypes[item_id].plan == PLAN_INFO_WARFARE
                || VehPrototypes[item_id].plan == PLAN_PLANET_BUSTER) {
                w /= 2;
                if (region_plan == PLAN_DEFENSIVE && (PlayersData[own_faction].region_flags[own_region] & 0x4000)) {
                    w /= 2;
                }
            }
        }
        if (target_proximity && (!region_plan || overseas_enemy > 0)) {
            if (unit_triad) {
                if (target_proximity > 1) {
                    w *= 2;
                }
            } else if (VehPrototypes[item_id].plan < PLAN_DEFENSIVE) {
                w = (4 - target_proximity) * w / 4;
            }
        }
        if (Weapon[VehPrototypes[item_id].weapon_id].mode <= WPN_MODE_MISSILE
            && has_fac_built(FAC_BIOENHANCEMENT_CENTER)) {
            w = (bioenhancement_count + 2) * w / (bioenhancement_count + 3);
        }
        if (PlayersData[own_faction].enemy_air_attackers && PlayersData[own_faction].enemy_air_attackers > PlayersData[own_faction].extension_words_[PD_AIR_SUPERIORITY_UNITS]
            && PlayersData[own_faction].enemy_air_attackers > PlayersData[own_faction].extension_words_[PD_AIR_OFFENSIVE_UNITS]) {
            if (has_abil(item_id, ABL_AIR_SUPERIORITY | ABL_AAA)) {
                w /= 2;
            } else if (has_abil(item_id, ABL_ARTILLERY)) {
                w *= 2;
            } else if (!unit_triad && !unit_plan) {
                w = w * 2 / 3;
            }
        }
        if (has_abil(item_id, ABL_ARTILLERY)) {
            if (!(PlayersData[own_faction].extension_words_[PD_FLAGS_EXT] & 0x40)
                && !at_goal(own_faction, AI_GOAL_PRIORITY_COMBAT, BaseCurrent->x, BaseCurrent->y)
                && !(BaseCurrent->state & 0x200000)) {
                // Mac 0x1FCB30: two updates, region_queued_by_plan first.
                score += region_queued_by_plan[unit_triad + unit_plan * 3];
                score += region_units_by_plan[unit_triad + unit_plan * 3];
            }
            if (!stack_check(veh_id, 15, -1, -1, -1)) {
                if (at_goal(own_faction, AI_GOAL_PRIORITY_COMBAT, BaseCurrent->x, BaseCurrent->y)
                    || (BaseCurrent->state & 0x200000)) {
                    w /= 3;
                } else if (BaseCurrent->event & 0x100) {
                    w = w * 2 / 3;
                }
                if (region_plan <= PLAN_DEFENSIVE) {
                    w = w * 2 / 3;
                }
            }
            if ((regional_enemy >= 0 || overseas_enemy >= 0) && (!stack_check(veh_id, 15, -1, -1, -1) || !defense_need)) {
                w = w * 2 / 3;  // tail shared with the else branch (0x4fd242)
            }
        } else if (overseas_enemy >= 0 && !defense_need) {
            if (!unit_plan) {
                w /= 2;
            } else if (unit_plan == PLAN_COMBAT) {
                w = w * 2 / 3;
            }
        } else if (regional_enemy >= 0 && !defense_need) {
            if (!unit_plan) {
                w = w * 2 / 3;
            } else if (unit_plan == PLAN_COMBAT) {
                w = w * 4 / 5;
            }
        }
        if (has_abil(item_id, ABL_AMPHIBIOUS) && (is_ocean_base || region_plan == PLAN_NAVAL_TRANSPORT)) {
            w = w * 2 / 3;
        }
        if (has_abil(item_id, ABL_DROP_POD)) {
            if (region_plan != PLAN_NAVAL_TRANSPORT && region_plan) {
                w = w * 2 / 3;
            } else {
                w /= 2;
                if (!PlayersData[own_faction].proto_id_active[item_id] && !PlayersData[own_faction].proto_id_queue[item_id]) {
                    w /= 2;
                }
            }
        }
        if (Weapon[VehPrototypes[item_id].weapon_id].offense_rating) {
            int worm = worm_mod(BaseIDCurrentSelected, own_faction);
            int morale = morale_mod(BaseIDCurrentSelected, own_faction,
                                    Chassis[VehPrototypes[item_id].chassis_id].triad)
                         + PlayersData[own_faction].soc_effect_pending.values_[SocialEffect::MORALE];
            if (unit_plan == PLAN_DEFENSIVE && has_fac_built(FAC_CHILDREN_CRECHE)) {
                morale = max(morale, morale - PlayersData[own_faction].soc_effect_pending.values_[SocialEffect::MORALE] + 1);
            }
            if (Weapon[VehPrototypes[item_id].weapon_id].offense_rating < 0 && item_id < 64) {
                score += 2 - range(worm_mod(BaseIDCurrentSelected, own_faction), 0, 2);
                if (morale > worm) {
                    score += morale - worm;
                }
                w = w * 8 / range(worm - morale + 6, 1, 16);
                if (Players[own_faction].rule_psi) {
                    w = w * 100 / range(Players[own_faction].rule_psi + 100, 50, 200);
                }
                if ((GameDataStateStorage.fields_.lock_masks_.human_mask_ & faction_mask)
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
            int armor = arm_strat(VehPrototypes[item_id].armor_id, own_faction);
            // Own variable, not a scan web: the image adds the weapon strategy (esi) before
            // armor (edi) at 0x4FD520-0x4FD525; with scan, VC6 orders armor first.
            int weap;
            if (planet_buster2(item_id)) {
                weap = 50;
            } else {
                weap = weap_strat(VehPrototypes[item_id].weapon_id, own_faction);
            }
            if (defense_need && (unit_plan == PLAN_DEFENSIVE || unit_plan == PLAN_RECONNAISANCE || (unit_plan == PLAN_COMBAT && (region_plan == PLAN_DEFENSIVE || region_plan == PLAN_COLONIZATION)))) {
                armor *= 2;
            }
            // BUG(original): veh_id may be -1 (no defenders), Vehs[-1] is read then.
            w = w
                   / (range(bit_count(VehPrototypes[item_id].ability_flags) + weap + armor, 1, 999)
                      * (Chassis[VehPrototypes[Vehs[veh_id].proto_id].chassis_id].speed
                             / Rules.move_rate_roads
                         + 1));
        }
        if (transport_plan_at_war && region_plan == PLAN_NAVAL_TRANSPORT && VehPrototypes[item_id].plan <= PLAN_COMBAT && !defense_need) {
            switch (aggression) {
            case 1:
                w /= 2;
                break;
            case 0:
                w = w * 2 / 3;
                break;
            }
            if (!region_queued_by_plan[unit_triad + unit_plan * 3]) {
                w /= 2;
            }
        }
        if (faction_veh_count >= 0x100) {
            w *= 2;
        }
        if (focus_power && Weapon[VehPrototypes[item_id].weapon_id].offense_rating && unit_plan != PLAN_DEFENSIVE) {
            w /= 2;
        }
        if (focus_tech) {
            w *= 2;
        }
        if (focus_wealth && VehPrototypes[item_id].plan != PLAN_TERRAFORMING) {
            w *= (unit_plan != PLAN_DEFENSIVE) ? 8 : 2;
        }
        if (focus_growth) {
            if (VehPrototypes[item_id].plan <= PLAN_COMBAT) {
                w *= 2;
            }
            if (VehPrototypes[item_id].plan >= PLAN_RECONNAISANCE) {
                w /= 2;
            }
        }
        {
            int lost = base_lose_minerals(BaseIDCurrentSelected, item_id);
            if (lost > 0
                && (!(GameDataStateStorage.fields_.lock_masks_.human_mask_ & faction_mask)
                    || (!out_score && (BaseCurrent->governor & GOV_ACTIVE)))
                && region_plan != PLAN_DEFENSIVE) {
                mineral_cost = veh_cost(item_id, BaseIDCurrentSelected, NULL) * cost_factor(own_faction, 1, -1);
                w = (lost + mineral_cost) * w / mineral_cost;
            }
        }
        if (base_alert_or_tile == 1 && region_plan != PLAN_NAVAL_TRANSPORT) {
            base_alert_or_tile = 0;  // BUG(original): persists for the following units
        } else if (base_alert_or_tile) {
            if (region_plan > PLAN_DEFENSIVE && (VehPrototypes[item_id].plan != PLAN_DEFENSIVE || defense_need)
                && (VehPrototypes[item_id].plan <= PLAN_RECONNAISANCE || VehPrototypes[item_id].plan == PLAN_COLONIZATION
                    || VehPrototypes[item_id].plan == PLAN_INFO_WARFARE)) {
                w /= base_alert_or_tile + 1;
            } else if (VehPrototypes[item_id].plan == PLAN_NAVAL_TRANSPORT && base_alert_or_tile == 2) {
                w *= 2;
            }
        }
        score *= w;
        if (!skip_governor_check) {
            int s = score;
            if (GameDataStateStorage.fields_.lock_masks_.human_mask_ & faction_mask) {
                // Governor permission the unit's plan needs (jump table 0x500018).
                // The Mac build has separate 0x800000 cases at 0x1FD3C0 and 0x1FD3DC.
                int mask = 0;
                switch (VehPrototypes[item_id].plan) {
                case PLAN_OFFENSIVE:
                    mask = 0x200;
                    break;
                case PLAN_COMBAT:
                    mask = (BaseCurrent->governor & GOV_MAY_PROD_LAND_COMBAT) ? 0x200 : 0x1000;
                    break;
                case PLAN_DEFENSIVE:
                    mask = 0x1000;
                    break;
                case PLAN_RECONNAISANCE:
                    mask = ((BaseCurrent->governor & GOV_MAY_PROD_LAND_DEFENS) && !VehPrototypes[item_id].chassis_id)
                        ? 0x1000 : 0x400000;
                    break;
                case PLAN_AIR_SUPERIORITY:
                    mask = 0x2000;
                    break;
                case PLAN_PLANET_BUSTER:
                    mask = 0x800;
                    break;
                case PLAN_NAVAL_SUPERIORITY:
                    mask = 0x400;
                    break;
                case PLAN_NAVAL_TRANSPORT:
                    mask = 0x800000;
                    break;
                case PLAN_COLONIZATION:
                    mask = 0x20000;
                    break;
                case PLAN_TERRAFORMING:
                    mask = 0x8000;
                    break;
                case PLAN_SUPPLY_CONVOY:
                    mask = 0x800000;
                    break;
                case PLAN_INFO_WARFARE:
                    mask = 0x100000;
                    break;
                }
                if (item_id >= 64 && !(VehPrototypes[item_id].flags & PROTO_TYPED_COMPLETE)) {
                    mask |= 0x80000;
                }
                if ((BaseCurrent->governor & mask) != mask) continue;
            }
            // Mac 0x1FD420-0x1FD448: the copy s (r22) is passed and incremented.
            if (out_score && base_claimed(item_id, s, focus_growth, focus_tech, focus_wealth, focus_power)) {
                s += 100000;
            }
            if (s <= best_score[0]) {
                if (s >= best_score[0] && ((best_item[0] < 0 && defense_need < 3) || w >= unit_weight)) {
                    score = 999999;
                } else {
                    unit_weight = w;
                    best_score[0] = s;
                    best_item[0] = item_id;
                }
            }
        } else {
            second_slot = 0;
            if ((best_item[1] < 90000 && unit_plan != PLAN_TERRAFORMING && unit_plan != PLAN_COLONIZATION) || !VehPrototypes[item_id].plan
                || unit_plan == PLAN_AIR_SUPERIORITY || unit_plan == PLAN_NAVAL_SUPERIORITY) {
                continue;
            }
        }
        if (score <= best_score[second_slot ? 2 : 1]) {
            best_score[second_slot ? 2 : 1] = score;
            best_item[second_slot ? 2 : 1] = item_id;
        }
    }
next_unit_candidate:;
    }
    }

    // Facility loop: for (facility_id = 1; facility_id < 70; facility_id++); increment/test at 0x4ff11f (chunk 4).
    facility_id = 1;
    for (; facility_id < 70; facility_id++) {
    if (!facility_avail(facility_id, own_faction, BaseIDCurrentSelected, 0)) continue;
    item_id = 0;
    second_slot = 0;
    specialist_count = BaseCurrent->specialist_total - BaseCurrent->specialist_auto_count;
    bonus = focus_wealth;
    value = 999;
    // The governor mask gains its facility bit with `|=` in each arm (Mac twin:
    // lis r20,1 here, ori/oris r20 at 0x259BE4, 0x259E98, 0x25A014, 0x25A0F0,
    // 0x25A7D8); VC6 folds each to an immediate store.
    need = 0x10000;
    w = 0x100;
    // Jump table 0x500048 through the byte index table 0x5000d8. Bodies past 0x4fe99d are
    // chunk 4's. Cases end in `break` (the end of the switch is 0x4fef49, chunk 4); the
    // image's shared tails are VC6 tail merges of identical `break` arms, which keep the
    // later copy (fusion/quantum lab, the `| focus_wealth` 0-arm at 0x4fec33).
    switch (facility_id) {
    default:
        break;

    case FAC_HEADQUARTERS:
        if (region_plan != PLAN_DEFENSIVE
            && PlayersData[own_faction].soc_effect_pending.values_[SocialEffect::EFFICIENCY] > -4
            && (!headquarters_count || (headquarters_count == 1 && BaseCurrent->queue_production_id[0] == -1))) {
            value = 3 - BaseCurrent->population_size / 5;
        }
        break;

    case FAC_CHILDREN_CRECHE: {
        // Image: `12 - ineff` is formed (esi) before the morale divisor is computed.
        value = 12 - ((PlayersData[own_faction].soc_effect_pending.values_[SocialEffect::EFFICIENCY] > -4)
                          ? BaseCurrent->inefficiency[RSC_ENERGY] : 0);
        social_morale = PlayersData[own_faction].soc_effect_pending.values_[SocialEffect::MORALE];
        value -= BaseCurrent->population_size * (region_plan <= PLAN_DEFENSIVE ? 2 : 1)
                 / range((social_morale + (social_morale > 0 ? 1 : (social_morale < 0 ? -1 : 0)) + 6) / 2, 1, 999);
        if (!has_project(SP_CLONING_VATS, own_faction) && BaseCurrent->surplus[RSC_MINERALS] > 2
            && value > 4) {
            value = 4;
        }
        if (Players[own_faction].rule_morale
                + PlayersData[own_faction].soc_effect_pending.values_[SocialEffect::MORALE] < 0
            && region_plan == PLAN_DEFENSIVE) {
            value /= 2;
        }
        value = range(value, 1, 12);
        if (!has_fac_built(FAC_RECYCLING_TANKS) && BaseCurrent->population_size < 5) {
            break;
        }
        if (BaseCurrent->inefficiency[RSC_ENERGY] < BaseCurrent->population_size / 2
            && BaseCurrent->inefficiency[RSC_ENERGY] < BaseCurrent->intake_2[RSC_ENERGY] / 2) {
            break;
        }
        bonus = focus_wealth * 2;
        break;
    }

    case FAC_RECYCLING_TANKS:
    case FAC_AQUAFARM:
    case FAC_SUBSEA_TRUNKLINE:
    case FAC_THERMOCLINE_TRANSDUCER: {
        score = power_priority - wealth_priority - tech_priority + 4;
        if (facility_id != FAC_RECYCLING_TANKS) {
            score -= (Players[own_faction].rule_flags & RFLAG_AQUATIC) ? 2 : 0;
        }
        if (region_plan == PLAN_NAVAL_TRANSPORT) {
            score--;
        }
        if (region_plan <= PLAN_DEFENSIVE) {
            score++;
        }
        int thermal = BaseCurrent->state & BSTATE_TERRA_WANT_ENERGY;
        if (thermal) {
            score -= ResourceInfo[RSCINFO_RECYCLING_TANKS].yield[RSC_ENERGY];
        }
        int tidal = BaseCurrent->state & BSTATE_TERRA_WANT_MINERALS;
        if (tidal) {
            score -= ResourceInfo[RSCINFO_RECYCLING_TANKS].yield[RSC_MINERALS];
        }
        if (is_ocean_base) {
            if ((BaseCurrent->state & BSTATE_TERRA_WANT_NUTRIENTS) && facility_id == FAC_AQUAFARM) {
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
            // base_alert_or_tile holds the byte offset 4*index in the image (strength-reduced, 0..0x54).
            for (base_alert_or_tile = 0; base_alert_or_tile < 21; base_alert_or_tile++) {
                int x = xrange(RadiusOffsetX[base_alert_or_tile] + BaseCurrent->x);
                int y = RadiusOffsetY[base_alert_or_tile] + BaseCurrent->y;
                if (on_map(x, y) && is_ocean(x, y)) {
                    if (facility_id == FAC_AQUAFARM) {
                        if (bit_at(x, y) & BIT_FARM) tally++;
                    } else if (facility_id == FAC_SUBSEA_TRUNKLINE) {
                        if (bit_at(x, y) & BIT_MINE) tally++;
                    } else if (facility_id == FAC_THERMOCLINE_TRANSDUCER) {
                        if (bit_at(x, y) & BIT_SOLAR_TIDAL) tally++;
                    }
                }
            }
            if (!tally) {
                value = 999;
                break;
            }
            score -= tally;
        }
        if (BaseCurrent->population_size < 5) {
            score--;
        }
        value = range(score, 1, 4);
        if (!(BaseCurrent->state & 0x1000000)
            && (region_plan == PLAN_COLONIZATION
                || PlayersData[own_faction].proto_id_active[0] + PlayersData[own_faction].current_num_bases < 4)) {
            value *= 2;
        }
        if (!focus_tech) break;
        if (!(BaseCurrent->state & 0x1000000) && region_plan == PLAN_COLONIZATION) {
            goto grant_flat_bonus;  // the shared `bonus = 1` (chunk 4)
        }
        bonus = 2;
        break;
    }

    case FAC_PERIMETER_DEFENSE: {
        if (has_project(SP_CITIZENS_DEFENSE_FORCE, own_faction)) break;
        second_slot = 1;
        int b = range(8 - BaseCurrent->population_size - (has_fac_built(FAC_HEADQUARTERS) ? 2 : 0),
                      1, 10);
        // Image: [ebp-0x68] is the induction pointer &PlayersData[i].region_total_bases[own_region].
        for (i = 1; i < 8; i++) {
            if (!has_treaty(own_faction, i, DTREATY_VENDETTA)) {
                int t = has_treaty(own_faction, i, DTREATY_WANT_REVENGE | DTREATY_ATROCITY_VICTIM) | (PlayersData[i].integrity_blemishes >= 6);
                if (t) {
                    b -= PlayersData[i].region_total_bases[own_region] ? bit_count(t) : 1;
                    if (PlayersData[own_faction].region_total_bases[own_region] == 1) {
                        b--;
                    }
                }
            }
        }
        if (PlayersData[own_faction].planet_ecology >= 4) {
            b -= range(BaseCurrent->eco_damage / 10, 1, 4);
        }
        if (b < 1 && !defense_need) {
            w = 0x80;
        }
        value = range(b, 1, 10);
        bonus = (focus_power && region_plan == PLAN_DEFENSIVE && !defense_need) | focus_wealth;  // 0-arm merges with chunk 4's 0x4fec33
        break;
    }

    case FAC_TACHYON_FIELD:
    case FAC_FLECHETTE_DEFENSE_SYS: {
        second_slot = 1;
        int b = range(10 - BaseCurrent->population_size / 2
                          - (has_fac_built(FAC_HEADQUARTERS) ? 2 : 0),
                      1, 10);
        for (i = 1; i < 8; i++) {
            if (!has_treaty(own_faction, i, DTREATY_VENDETTA)) {
                int t = has_treaty(own_faction, i, DTREATY_WANT_REVENGE | DTREATY_ATROCITY_VICTIM);
                if (t) {
                    b -= (GameDataStateStorage.fields_.lock_masks_.human_mask_ & (1 << i))
                             ? bit_count(t) : 1;
                }
            }
        }
        if (PlayersData[own_faction].planet_ecology >= 4 && facility_id != FAC_FLECHETTE_DEFENSE_SYS) {
            b -= range(BaseCurrent->eco_damage / 10, 1, 4);
        }
        if (b < 1 && !defense_need) {
            w = 0x80;
        }
        value = range(b, 1, 10);
        bonus = (focus_power && region_plan == PLAN_DEFENSIVE && !defense_need) | focus_wealth;  // 0-arm merges with chunk 4's 0x4fec33
        break;
    }

    case FAC_ENERGY_BANK:
        value = range((6 - wealth_priority) * 2 - BaseCurrent->intake_2[RSC_ENERGY] / 2, 1, 10);
        if (!has_fac_built(FAC_RECYCLING_TANKS) && BaseCurrent->population_size < 5) {
            break;
        }
        bonus = focus_wealth * 2;
        break;

    case FAC_HAB_COMPLEX:
    case FAC_HABITATION_DOME: {
        int lim = ((facility_id == FAC_HAB_COMPLEX) ? Rules.pop_limit_sans_hab_complex
                                             : Rules.pop_limit_sans_hab_dome)
            - Players[own_faction].rule_population;
        if (has_project(SP_ASCETIC_VIRTUES, own_faction)) {
            lim += 2;
        }
        if ((BaseCurrent->surplus[RSC_NUTRIENTS] + 1) / range(Rules.nutrient_req_citizen, 1, 10)
                + BaseCurrent->population_size
            >= lim) {
            value = range(lim
                                  - (Rules.nutrient_req_citizen / 2 + BaseCurrent->surplus[RSC_NUTRIENTS])
                                        / range(Rules.nutrient_req_citizen, 1, 10)
                                  - BaseCurrent->population_size + 4,
                              1, 10);
            if (region_plan > PLAN_DEFENSIVE) {
                value /= 2;
            }
        }
        if (has_project(SP_CLONING_VATS, own_faction)) {
            value /= 2;
        }
        bonus = focus_wealth | focus_growth;
        if (BaseCurrent->population_size < lim) break;
        if (!focus_power) {
            bonus *= 2;
        }
        // Image: the call is followed by `jmp 0x4feda1`, a tail shared with chunk 4's
        // `if (has_project(...)) value /= 2;` (sky hydro lab).
        if (aah_ooga(own_faction, own_faction)) {
            value /= 2;
        }
        break;
    }

    case FAC_RECREATION_COMMONS:
        if (specialist_need < 2) {
            value = (has_project(SP_VIRTUAL_WORLD, own_faction) ? 6 : 7) - (specialist_need + 2) * specialist_count;
            bonus = focus_wealth | focus_tech;
            if (PlayersData[own_faction].diff_level > DLVL_LIBRARIAN && focus_tech) {
                bonus = 2;
            }
            if (has_project(SP_CLONING_VATS, own_faction)) {
                value /= 2;
            }
        } else {
            need = 0;
            value = -10;
        }
        break;

    case FAC_HOLOGRAM_THEATRE:
        if (specialist_need < 2) {
            value = 8 - (specialist_need + 2) * specialist_count;
            if (has_project(SP_CLONING_VATS, own_faction)) {
                value /= 2;
            }
        } else {
            need = 0;
            value = -8;
        }
        break;

    case FAC_RESEARCH_HOSPITAL:
        if (specialist_need < 2) {
            value = range((5 - tech_priority - stack_check(veh_id, 2, 12, own_faction, -1)) * 2
                                  - BaseCurrent->intake_2[RSC_ENERGY] / 4,
                              1, 10);
            bonus = focus_tech;
        } else {
            need = 0;
            value = -4;
        }
        break;

    case FAC_NANOHOSPITAL:
        if (specialist_need < 2) {
            value = range((6 - tech_priority - stack_check(veh_id, 2, 12, own_faction, -1)) * 2
                                  - BaseCurrent->intake_2[RSC_ENERGY] / 5,
                              1, 10);
            bonus = focus_tech;
        } else {
            need = 0;
            value = -2;
        }
        break;

    case FAC_PARADISE_GARDEN:
        if (specialist_need < 2) {
            value = 8 - specialist_count;
        } else {
            need = 0;
            value = -6;
        }
        break;

    case FAC_NETWORK_NODE:
        value = range((5 - tech_priority - stack_check(veh_id, 2, 12, own_faction, -1)) * 2
                              - BaseCurrent->intake_2[RSC_ENERGY] / 3,
                          1, 10);
        if (has_project(SP_VIRTUAL_WORLD, own_faction)) {
            if (specialist_need < 2) {
                int v = 6 - (specialist_need + 2) * specialist_count;
                value = min(value, v);
            } else {
                need = 0;
                value = -10;
            }
        }
        bonus = (has_project(SP_VIRTUAL_WORLD, own_faction) ? 3 : 1) * focus_tech;
        break;

    case FAC_BIOLOGY_LAB: {
        value = (5 - tech_priority - growth_priority) * 2;
        if (Players[own_faction].rule_psi > 0) {
            value = value * 100 / range(Players[own_faction].rule_psi + 100, 50, 200);
            item_id = war_stance;
        }
        social_morale = PlayersData[own_faction].soc_effect_pending.values_[SocialEffect::MORALE];
        if (social_morale < 0) {
            value = (social_morale - 1) / 2 + value / 2;
            item_id = war_stance;
        }
        if (focus_tech
            || (focus_power && social_morale < 0 && region_plan != PLAN_DEFENSIVE && !(PlayersData[own_faction].region_flags[own_region] & 0x4000))) {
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
        value = (skunkworks_count - power_priority) * 2 + 6
                    - ((GameDataStateStorage.fields_.lock_masks_.human_mask_ & faction_mask) ? 0 : aggression)
                    + same_item_at_our_bases;
        need |= 0x80000;
        if (has_fac_built(FAC_COMMAND_CENTER)) {
            value--;
        }
        if (has_fac_built(FAC_BIOENHANCEMENT_CENTER)) {
            value--;
        }
        // Image: the two stores follow the range call and the arm keeps its own
        // `mov esi, eax` (it is not merged into the psi gate's tail).
        value = PlayersData[own_faction].best_mineral_output * value / range(mineral_output_key, 1, 999);
        bonus = focus_tech;
        item_id = 1;
        break;

    case FAC_FUSION_LAB:
        value = range((6 - tech_priority) * 2 - BaseCurrent->intake_2[RSC_ENERGY] / 3, 1, 12);
        bonus = focus_wealth | focus_tech;
        break;

    case FAC_QUANTUM_LAB:
        value = range((6 - tech_priority) * 2 - BaseCurrent->intake_2[RSC_ENERGY] / 4, 1, 12);
        bonus = focus_wealth | focus_tech;
        break;

    case FAC_TREE_FARM:
        if (aah_ooga(own_faction, own_faction)) {
            forest_weight *= 2;
        }
        value = range(12 - (forest_weight + 2) / 4 - (BaseCurrent->eco_damage + 1) / 2
                              - BaseCurrent->intake_2[RSC_ENERGY] / 3,
                          1, 10);
        break;

    case FAC_HYBRID_FOREST:
        value = range(12 - (forest_weight + 2) / 4 - (BaseCurrent->eco_damage + 2) / 3
                              - BaseCurrent->intake_2[RSC_ENERGY] / 4,
                          1, 10);
        break;

    case FAC_COVERT_OPS_CENTER:
        // The image extracts the bit with `shr ecx,3` (0x4FE5CA): the flag
        // test is the masked ternary, not a signed `>> 3` of the int word.
        value = (2 - ((PlayersData[own_faction].extension_words_[PD_FLAGS_EXT] & 8) ? 1 : 0)) * 5;
        break;

    case FAC_GEOSYNC_SURVEY_POD:
        value = 7;
        // BUG(original): adjusts veh_id (this base's stack id) instead of value.
        if (PlayersData[own_faction].ai_growth) {
            veh_id++;
        }
        if (PlayersData[own_faction].ai_tech) {
            veh_id--;
        }
        if (PlayersData[own_faction].ai_wealth) {
            veh_id -= 3;
        }
        if (PlayersData[own_faction].ai_power) {
            veh_id--;
        }
        break;

    case FAC_COMMAND_CENTER:
    case FAC_BIOENHANCEMENT_CENTER:
    case FAC_BROOD_PIT: {
        // Both arms store the facility count at [ebp-0x68] (0x4FE643 and 0x4FE64E).
        // The Mac keeps this temporary in r20 at 0x1F7208.
        need |= 0x200;
        second_slot = 1;
        item_id = 1;
        int center_count;
        if (facility_id == FAC_COMMAND_CENTER) {
            center_count = command_center_count;
        } else {
            center_count = bioenhancement_count;
        }
        value = same_item_at_our_bases + (tech_priority - power_priority) * 2 + 5;
        if (facility_id == FAC_BROOD_PIT) {
            value += 5;
        } else {
            value += center_count;
        }
        if (!(GameDataStateStorage.fields_.lock_masks_.human_mask_ & faction_mask)) {
            value -= aggression * 2;
        }
        int v = (fac_maint(facility_id, own_faction) + 4) * value / 4;
        if (Players[own_faction].rule_psi > 0) {
            v = (Players[own_faction].rule_psi + 100) * v / 100;
        }
        if (facility_id == FAC_COMMAND_CENTER && !center_count && region_plan != PLAN_NAVAL_TRANSPORT
            && PlayersData[own_faction].region_total_bases[own_region] >= 4) {
            v /= 2;
        }
        value = range(v, 1, 99);
        if (PlayersData[own_faction].region_total_combat_vehs[own_region]
                < PlayersData[own_faction].region_total_bases[own_region] * 2
            || (PlayersData[own_faction].region_flags[own_region] & 0x4000)
            || (GameDataStateStorage.fields_.turn_current_num_ >= 100
                && PlayersData[own_faction].region_total_bases[own_region] <= 8 && region_plan != PLAN_NAVAL_TRANSPORT)) {
            bonus = 0;
            break;
        }
        bonus = focus_power;
        break;
    }

    case FAC_NAVAL_YARD:
        if (naval_base(BaseIDCurrentSelected)) {
            need |= 0x400;
            second_slot = 1;
            // BUG(original): base_id holds the base loop index of chunk 0 here (stale base).
            int c = (tech_priority - aggression - power_priority + growth_priority) * 2 + 24 - Bases[base_id].population_size / 3
                    - PlayersData[own_faction].enemy_naval_reactor_total - nearest_naval_yard_dist / 2 + naval_yard_count;
            if (region_plan == PLAN_NAVAL_TRANSPORT) {
                c /= 2;
            }
            value = range(c, 1, 24);
            if (Players[own_faction].rule_flags & RFLAG_AQUATIC) {
                value /= 3;
            }
        }
        if (!focus_power || region_plan != PLAN_NAVAL_TRANSPORT) {
            bonus = 0;
            break;
        }
        bonus = 1;
        break;

    case FAC_AEROSPACE_COMPLEX: {
        need |= 0x800;
        second_slot = 1;
        item_id = 1;
        // BUG(original): base_id holds the base loop index of chunk 0 here (stale base).
        int c = (tech_priority - PlayersData[own_faction].enemy_air_attackers - aggression + growth_priority) * 2
                - Bases[base_id].population_size / 3 - PlayersData[own_faction].enemy_missiles
                + (8 - power_priority) * 3 - nearest_aerospace_dist / 3 + aerospace_count;
        if (region_plan == PLAN_NAVAL_TRANSPORT) {
            c /= 2;
        }
        if (BaseCurrent->state & 0x100000) {
            c /= 2;
        }
        if (newest_reactor < 2) {
            c *= 2;
        }
        value = range(c, 1, 24);
        // Image: `test` here, then `jmp 0x4fef06` (chunk 4's jne L_4fe410 / bonus = 1).
        if (!focus_power || region_plan == PLAN_DEFENSIVE || (PlayersData[own_faction].region_flags[own_region] & 0x4000)) {
            bonus = 0;
            break;
        }
        bonus = 1;
        break;
    }

    case FAC_PRESSURE_DOME:
        if (alt_at(BaseCurrent->x, BaseCurrent->y) != ALT_SHORE_LINE) break;
        if (alt_detail_at(BaseCurrent->x, BaseCurrent->y) - MapSeaLevel
            < AltNatural[3] + GameDataStateStorage.fields_.climate_sea_level_delta_) {
            value = -16;
            break;
        }
        // Falls through into chunk 4 (0x4fe99d), the rest of this case.
    // ---- chunk 4: 0x4FE99D-0x4FFFB8 ----
    // We are inside the facility loop (for facility_id = 1..69) and inside the
    // switch (facility_id) whose dispatch is at 0x4fd97c (chunk 3). `value` is esi
    // (999 by default), `bonus` is ebx (focus_wealth by default), both set by chunk 3.

        // case FAC_PRESSURE_DOME (26), continued from chunk 3 (0x4fe949):
        // the base is below the current sea level.
        if (PlayersData[own_faction].flags & 0x80000) {
            value = 0;
            break;
        }
        for (i = 0; i < 64; i++) {
            if (base_project(i) == BaseIDCurrentSelected) {
                // This base holds a secret project.
                if (alt_detail_at(BaseCurrent->x, BaseCurrent->y) - MapSeaLevel
                    < (WorldBuilder.sea_level_rises
                            + GameDataStateStorage.fields_.climate_sea_level_delta_
                            + AltNatural[3])) {
                    value = range(8 - BaseCurrent->population_size / 3,
                        (GameDataStateStorage.fields_.lock_masks_.human_mask_ & faction_mask) ? 4 : 2,
                        8);
                } else {
                    value = range(20 - BaseCurrent->population_size / 2,
                        (GameDataStateStorage.fields_.lock_masks_.human_mask_ & faction_mask) ? 6 : 4,
                        12);
                }
                // Leaves the loop to the case's own `break` (the original's spelling: with a
                // `goto` to a user label here, robotic's 0-arm does not host the shared tail).
                break;
            }
        }
        break;

    case FAC_SUBSPACE_GENERATOR:
        if (Players[own_faction].rule_flags & RFLAG_ALIEN) {
            if (generators(own_faction, NULL) < Rules.subspace_generators_needed) {
                // BUG(original): base_id is the stale base-loop index (Bases[base count]),
                // not the current base.
                if (Bases[base_id].population_size >= Rules.size_base_subspace_gen) {
                    value = 1;
                } else if (Bases[base_id].population_size >= Rules.size_base_subspace_gen * 4 / 5) {
                    value = 6;
                }
            }
        }
        break;

    case FAC_GENEJACK_FACTORY:
        if (GameDataStateStorage.fields_.lock_masks_.human_mask_ & faction_mask) {
            break;
        }
        value = range((BaseCurrent->drone_total - BaseCurrent->talent_total
                       - has_fac_built(FAC_BROOD_PIT)) * 2 + 16
                      - BaseCurrent->intake_1[RSC_MINERALS]
                      - PlayersData[own_faction].soc_effect_pending.values_[SocialEffect::POLICE],
                      1, 16);
        if (!focus_power || region_plan <= PLAN_DEFENSIVE) {
            bonus = 0;
            break;
        }
        bonus = 1;
        break;

    case FAC_PUNISHMENT_SPHERE:
        if (GameDataStateStorage.fields_.lock_masks_.human_mask_ & faction_mask) {
            break;
        }
        if (PlayersData[own_faction].soc_effect_pending.values_[SocialEffect::POLICE]
                + has_fac_built(FAC_BROOD_PIT) * 2 <= 0
            && BaseCurrent->drone_total >= 2
            && region_plan <= PLAN_DEFENSIVE
            && PlayersData[own_faction].soc_effect_pending.values_[SocialEffect::ECONOMY] > 1
            && (BaseCurrent->assimilation_turns_left || !punishment_sphere_count)) {
            value = range((8 - BaseCurrent->drone_total) * 2 - BaseCurrent->population_size / 2,
                          1, 16);
            bonus = focus_power;  // arm-order lever (gt2): the store at the end of both arms, tail-merged
        } else {
            bonus = focus_power;
        }
        break;

    case FAC_ROBOTIC_ASSEMBLY_PLANT:
        value = range(10 - BaseCurrent->intake_1[RSC_MINERALS], 1, 10);
        // The image materializes the condition (ebx = 1 / ebx = 0, then `or ebx, focus_wealth`);
        // its 0-arm (0x4fec33) is the merged tail of the perimeter/tachyon cases too.
        bonus = (focus_power && region_plan > PLAN_DEFENSIVE) | focus_wealth;
        // The image's single shared 0-arm copy is this case's (0x4fec33). It hosts only when the
        // pressure-dome loop leaves by `break` and the switch end carries at most one user
        // label (two or more, referenced or not, move the host to perimeter; BACKEND 9.3c).
        break;

    // The image places case 21's body before case 20's; the two are identical.
    case FAC_QUANTUM_CONVERTER:
        value = range(10 - BaseCurrent->intake_1[RSC_MINERALS] / 2, 1, 10);
        break;

    case FAC_NANOREPLICATOR:
        value = range(10 - BaseCurrent->intake_1[RSC_MINERALS] / 2, 1, 10);
        break;

    case FAC_CENTAURI_PRESERVE:
    case FAC_TEMPLE_OF_PLANET:
        value = 11 - BaseCurrent->eco_damage;
        if (Players[own_faction].rule_psi > 0) {
            value = value * 100 / range(Players[own_faction].rule_psi + 100, 50, 200);
            item_id = war_stance;
        }
        social_morale = PlayersData[own_faction].soc_effect_pending.values_[SocialEffect::MORALE];
        if (social_morale < 0) {
            value = (social_morale - 1) / 2
                    + value / 2;
            item_id = war_stance;
            bonus = (focus_power && !(PlayersData[own_faction].region_flags[own_region] & 0x4000)) | focus_wealth;
        }
        value = range(value, 1, 12);
        break;

    case FAC_SKY_HYDRO_LAB:
    case FAC_NESSUS_MINING_STATION:
    case FAC_ORBITAL_POWER_TRANS:
    {
        int sat = facility_id - FAC_SKY_HYDRO_LAB;
        if (PlayersData[own_faction].satellites_[sat]
            < BaseCurrent->population_size) {
            value = range((PlayersData[own_faction].satellites_[sat]
                           + (4 - wealth_priority) * 2 + power_priority) * 2 - BaseCurrent->population_size,
                          2, 16);
            if (facility_id == FAC_SKY_HYDRO_LAB && has_project(SP_CLONING_VATS, own_faction)) {
                value /= 2;
            }
        }
    }
        break;

    case FAC_ORBITAL_DEFENSE_POD:
        {
            int best = 1;  // ebx: largest enemy planet-buster / ODP threat
            need |= 0x2000;
            second_slot = 1;
            for (rival_faction = 1; rival_faction < 8; rival_faction++) {
                if (rival_faction != own_faction) {
                    if (!has_treaty(own_faction, rival_faction, DTREATY_PACT)) {
                        if (best <= (PlayersData[rival_faction].major_atrocities
                                         ? PlayersData[rival_faction].planet_busters
                                         : (PlayersData[rival_faction].planet_busters + 1) / 2)) {
                            best = PlayersData[rival_faction].major_atrocities
                                       ? PlayersData[rival_faction].planet_busters
                                       : (PlayersData[rival_faction].planet_busters + 1) / 2;
                        }
                        if (has_treaty(own_faction, rival_faction, DTREATY_VENDETTA | DTREATY_WANT_REVENGE)
                            || (GameDataStateStorage.fields_.lock_masks_.human_mask_
                                & (1 << rival_faction))) {
                            best = max(best, PlayersData[rival_faction].satellites_[3]);
                        }
                    }
                }
            }
            if (PlayersData[own_faction].satellites_[3] < best + 2) {
                value = range((PlayersData[own_faction].satellites_[3] - best) * 2 + 12
                              - BaseCurrent->population_size, 1, 12);
                if (!PlayersData[GameDataStateStorage.fields_.top_human_faction_].planet_busters
                    && !PlayersData[GameDataStateStorage.fields_.top_human_faction_].major_atrocities
                    && PlayersData[GameDataStateStorage.fields_.top_human_faction_].satellites_[3]
                           <= PlayersData[own_faction].satellites_[3]) {
                    value *= 2;
                }
            }
        }
        item_id = 1;
        // Shared tail; chunk 3's FAC_NAVAL_YARD case jumps here.
        if (!focus_power || region_plan != PLAN_NAVAL_TRANSPORT) {
            bonus = 0;
            break;
        }
grant_flat_bonus:
        bonus = 1;
        break;

    case FAC_PSI_GATE:
        value = range((climactic_battle() ? 2 : 4) - at_climax(own_faction) - human_ascent_builders, 0, 4);
        break;
    }   // end of switch (facility_id)
    {
        int lost = base_lose_minerals(BaseIDCurrentSelected, -facility_id);
        if (lost > 0
            && (!(GameDataStateStorage.fields_.lock_masks_.human_mask_ & faction_mask)
                || ((BaseCurrent->governor & GOV_ACTIVE) && !out_score))) {
            mineral_cost = cost_factor(own_faction, 1, -1) * Facility[facility_id].cost;
            if (mineral_cost) {
                w = (lost + mineral_cost) * w / mineral_cost;
            }
        }
    }
    score = value * w * 32 / ((wealth_priority - power_priority + 3) * (bonus + 1));
    if ((item_id != 0) != (war_stance != 0) || (war_stance && defense_need)) {
        score *= 2;
    }
    if (region_plan == PLAN_DEFENSIVE || (PlayersData[own_faction].region_flags[own_region] & 0x4000)) {
        score *= 2;
    }
    if (region_plan <= PLAN_DEFENSIVE && !second_slot) {
        score *= 2;
    }
    if (overseas_enemy >= 0 && !second_slot
        && (aggression > 0
            || ((GameDataStateStorage.fields_.lock_masks_.human_mask_ & (1 << overseas_enemy))
                && (aggression >= 0 || has_treaty(own_faction, overseas_enemy, DTREATY_WANT_REVENGE))))) {
        score *= 2;
    }
    for (i = 0; i < 2; i++) {
        int s = score;
        int slot;
        if (i == 0) {
            if (GameDataStateStorage.fields_.lock_masks_.human_mask_ & faction_mask) {
                if (!(BaseCurrent->governor & GOV_MAY_PROD_FACILITIES)) {
                    continue;
                }
                if ((BaseCurrent->governor & need) != need) {
                    s += 100000;
                }
                if (out_score && base_claimed(-facility_id, s, focus_growth, focus_tech, focus_wealth, focus_power)) {
                    s += 100000;
                }
            }
        }
        // Mac 0x1FF76C retests i after the block (`i ? (second_slot ? 2 : 1) : 0`); VC6
        // threads the i != 0 edge into the second_slot arm and lays it out of line at
        // 0x4FF26E, as in the image.
        slot = i ? (second_slot ? 2 : 1) : 0;
        if (s < best_score[slot]) {
            best_score[slot] = s;
            best_item[slot] = -facility_id;
        }
    }
    }   // end of the facility loop (for facility_id = 1; facility_id < 70; facility_id++), opened in chunk 3

    // Secret projects.
    if (!skip_projects) {
        if ((!allow_specialist_scan
             || (PlayersData[own_faction].region_base_plan[own_region] <= PLAN_DEFENSIVE
                 && region_projects_queued >= (PlayersData[own_faction].region_base_plan[own_region] != PLAN_DEFENSIVE) + 1))
            && (!(GameDataStateStorage.fields_.lock_masks_.human_mask_ & faction_mask)
                || (BaseCurrent->governor & 0xDFBE00) != 0x40000)) {
            if (PlayersData[own_faction].region_base_plan[own_region] == PLAN_DEFENSIVE
                || BaseCurrent->population_size < 3
                || defense_need >= 2
                || (defense_need && defender_count <= 1
                    && !(GameDataStateStorage.fields_.lock_masks_.human_mask_ & faction_mask))
                || mineral_output_key < BaseCurrent->population_size * 2
                || BaseCurrent->drone_total > BaseCurrent->talent_total
                || (BaseCurrent->state & BSTATE_DRONE_RIOTS_ACTIVE)
                || (BaseCurrent->drone_total
                    && BaseCurrent->drone_total >= BaseCurrent->talent_total
                    && BaseCurrent->specialist_total > BaseCurrent->specialist_auto_count
                    && BaseCurrent->population_size < 8)
                || (BaseCurrent->population_size <= (max_population + 1) / 2
                    && mineral_output_key <= (PlayersData[own_faction].best_mineral_output + 1) / 2)) {
                skip_projects = 1;
            } else if ((region_plan == PLAN_NAVAL_TRANSPORT ? PlayersData[own_faction].current_num_bases
                          : PlayersData[own_faction].region_total_bases[own_region]) - region_projects_queued * 3
                < (region_plan == PLAN_COLONIZATION) - focus_tech - tech_priority + power_priority + 3) {
                skip_projects = 1;
            }
        }
    }
    if (!skip_projects) {
        // base_id (dead parameter slot) is the project index here.
        for (base_id = 0; base_id < 64; base_id++) {
            int cap;
            int project_facility;
            // The image keeps the project's facility id (`lea esi, [eax + 0x46]`,
            // 0x4FF2CE) as a value and indexes Facility by it (esi*48 at 0x4FF319);
            // Mac 0x1FFA40 holds it in r24 the same way. A folded `base_id + 70` index
            // costs 160 rows. The three cost reads use it too (`imul r, [esi + cost]` at
            // 0x4FF94A, 0x4FF9AD, 0x4FFAB8). The negated project ids are `-fac_id`: VC6
            // rematerializes fac_id from [ebp+8] (`add/lea +0x46; neg`, 0x4FFB09, 0x4FFDB4,
            // 0x4FFE34) where `-(base_id + 70)` folds to `-70 - base_id` and is CSE'd into
            // one reloaded temp; Mac 0x200138 `neg r23, r24` negates fac_id too.
            int fac_id = base_id + FacilitySPStart;
            if (!facility_avail(fac_id, own_faction, BaseIDCurrentSelected, 0)) {
                continue;
            }
            if (!(GameDataStateStorage.fields_.lock_masks_.human_mask_ & faction_mask)
                && GameDataStateStorage.fields_.diff_level_current_ < DLVL_LIBRARIAN
                && Facility[fac_id].preq_tech >= 0
                && !(GameDataStateStorage.fields_.game_tech_achieved_[Facility[fac_id].preq_tech]
                     & GameDataStateStorage.fields_.lock_masks_.human_mask_)) {
                continue;
            }
            item_id = 0;
            project_in_production = project_builder_mask[base_id] & faction_mask;
            // Projects are grouped by eight consecutive project IDs.
            project_count = projects_owned_by_group[base_id / 8];
            const PlayerData *owner = &PlayersData[own_faction];
            int project_bias = region_projects_queued * 2 + 8
                   - Facility[fac_id].sp_ai_fight * aggression
                   - Facility[fac_id].sp_ai_power * power_priority
                   - Facility[fac_id].sp_ai_wealth * wealth_priority
                   - Facility[fac_id].sp_ai_tech * tech_priority
                   - Facility[fac_id].sp_ai_growth * growth_priority
                   - (owner->ranking >= 5)
                   - BaseCurrent->population_size;
            score = projects_at_this_base / 2 + project_count + project_bias - GameDataStateStorage.fields_.turn_current_num_ / 40 + nearby_enemy_units;
            weight = 0x100;
            int project_penalty = focus_wealth;
            if (focus_tech) {
                project_penalty = 2;
            }
            if (base_id == SP_PLANETARY_TRANS_SYS || base_id == SP_HUMAN_GENOME_PROJ) {
                if (region_plan == PLAN_COLONIZATION) {
                    weight = 0xAA;
                }
            }
            if (base_id == SP_HUMAN_GENOME_PROJ) {
                if (Players[own_faction].rule_talent
                    || owner->soc_effect_pending.values_[SocialEffect::TALENT] > 0) {
                    weight *= 2;
                }
            }
            if (base_id == SP_XENOEMPATYH_DOME || base_id == SP_PHOLUS_MUTAGEN
                || base_id == SP_DREAM_TWISTER || base_id == SP_NEURAL_AMPLIFIER) {
                weight = (Players[own_faction].rule_morale
                          + owner->soc_effect_pending.values_[SocialEffect::MORALE] + 8)
                         * weight / 8;
            }
            if (base_id == SP_HUMAN_GENOME_PROJ || base_id == SP_VIRTUAL_WORLD
                || base_id == SP_LONGEVITY_VACCINE || base_id == SP_CLINICAL_IMMORTALITY
                || base_id == SP_TELEPATHIC_MATRIX) {
                if (Players[own_faction].rule_talent) {
                    weight = weight * 3 / 2;
                }
                if (Players[own_faction].rule_drone) {
                    weight /= 2;
                }
            }
            if (base_id == SP_CITIZENS_DEFENSE_FORCE) {
                item_id = war_stance;
                for (i = 0; i < Players[own_faction].faction_bonus_count; i++) {
                    if ((Players[own_faction].faction_bonus_id[i] == 2 && Players[own_faction].faction_bonus_val1[i] == 4)
                        || (Players[own_faction].faction_bonus_id[i] == 12 && Players[own_faction].faction_bonus_val1[i] == 4)) {
                        break;
                    }
                }
                if (i < Players[own_faction].faction_bonus_count) {
                    continue;
                }
            }
            if (base_id == SP_COMMAND_NEXUS || base_id == SP_CITIZENS_DEFENSE_FORCE) {
                if (PlayersData[own_faction].region_flags[own_region] & 0x40) {
                    weight /= 2;
                } else if (PlayersData[own_faction].region_flags[own_region] & 0x20) {
                    weight = weight * 2 / 3;
                }
            }
            if ((base_id == SP_MARITIME_CONTROL_CENTER || base_id == SP_WEATHER_PARADIGM) && region_plan == PLAN_NAVAL_TRANSPORT) {
                weight /= 2;
            }
            if (base_id == SP_HUNTER_SEEKER_ALGO) {
                if (!PlayersData[own_faction].ai_power) {
                    weight /= 2;
                }
                if (PlayersData[own_faction].ai_tech) {
                    weight /= 2;
                }
                if (PlayersData[own_faction].soc_effect_base.values_[SocialEffect::PROBE] < 0) {
                    weight /= 2;
                }
                if (PlayersData[own_faction].soc_effect_base.values_[SocialEffect::PROBE] > 0) {
                    weight *= 2;
                }
            }
            if (base_id == SP_NETHACK_TERMINUS) {
                if (PlayersData[own_faction].extension_words_[PD_FLAGS_EXT] & 8) {
                    weight /= 2;
                }
            }
            if ((base_id == SP_PLANETARY_ENERGY_GRID || base_id == SP_MANIFOLD_HARMONICS)
                && PlayersData[own_faction].ai_wealth) {
                weight /= 2;
            }
            if (base_id == SP_CLOUDBASE_ACADEMY) {
                if (PlayersData[own_faction].region_flags[own_region] & 0x40) {
                    weight /= 2;
                } else if (PlayersData[own_faction].region_flags[own_region] & 0x20) {
                    weight = weight * 2 / 3;
                }
            }
            if (base_id == SP_PLANETARY_DATALINKS) {
                // Includes the own faction.
                for (i = 1; i < 8; i++) {
                    if (PlayersData[i].tech_ranking >= PlayersData[own_faction].tech_ranking) {
                        weight = weight * 7 / 8;
                    }
                }
            }
            if (base_id == SP_EMPATH_GUILD) {
                for (i = 1; i < 8; i++) {
                    if (own_faction != i) {
                        weight = (has_treaty(own_faction, i, DTREATY_COMMLINK) ? 9 : 7) * weight / 8;
                    }
                }
                if (GameDataStateStorage.fields_.governor_faction_ == own_faction) {
                    weight /= 2;
                }
                if (PlayersData[own_faction].ranking == 7) {
                    weight /= 2;
                }
                for (i = 0; i < Players[own_faction].faction_bonus_count; i++) {
                    if (Players[own_faction].faction_bonus_id[i] == 11) {
                        weight /= 2;
                        break;
                    }
                }
            }
            if (!allow_specialist_scan && base_id < SP_VOICE_OF_PLANET
                && (region_plan == PLAN_DEFENSIVE || (PlayersData[own_faction].region_flags[own_region] & 0x4000))) {
                weight *= 2;
            }
            if (base_id == SP_VOICE_OF_PLANET && !faster_project_builders
                && (GameDataStateStorage.fields_.game_rules_ & RULES_VICTORY_TRANSCENDENCE)) {
                weight /= 2;
                if (Facility[fac_id].preq_tech >= 0) {
                    // The rival counter shares [ebp-0x5c] with the earlier stack_check result
                    // in the image (0x4FF681, 0x4FF813, 0x4FF823).
                    for (rival_faction = 1; rival_faction < 8; rival_faction++) {
                        // Image 0x4FF684 `cmp eax,[ebp-8]; je` to the increment: a separate
                        // continue test keeps own_faction out of a register across <VOICE/VOICE.
                        if (rival_faction == own_faction) {
                            continue;
                        }
                        if (PlayersData[rival_faction].ranking > PlayersData[own_faction].ranking) {
                            if (!has_tech(Facility[fac_id].preq_tech, rival_faction)) {
                                weight /= 2;
                            } else {
                                weight *= 2;
                            }
                        }
                    }
                }
            }
            if (!project_count && !region_projects_queued) {
                weight /= 4;
            }
            if (base_id == SP_ASCENT_TO_TRANSCENDENCE && !faster_project_builders
                && mineral_output_key >= PlayersData[own_faction].best_mineral_output / 2) {
                weight /= 4;
            }
            clear();
            says(Players[own_faction].filename);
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
                    && (!(GameDataStateStorage.fields_.lock_masks_.human_mask_ & faction_mask)
                        || (!out_score && (BaseCurrent->governor & GOV_ACTIVE)))) {
                    mineral_cost = cost_factor(own_faction, 1, -1) * Facility[fac_id].cost;
                    weight = (lost + mineral_cost) * weight / mineral_cost;  // no zero test here
                }
            }
            weight = (PlayersData[own_faction].best_mineral_output + 8) * score * weight * 32
                     / ((tech_priority - power_priority + 3) * (mineral_output_key + 8));
            if (item_id != war_stance) {
                int cost = cost_factor(own_faction, 1, -1) * Facility[fac_id].cost + 1;
                weight += (cost - BaseCurrent->minerals_accumulated) * weight / cost;
            }
            bonus = project_in_production ? 2 : faster_project_builders + 1;
            weight = weight * bonus * 1024 / (PlayersData[own_faction].energy_reserves + 1024);
            weight = weight * 8
                     / (range(BaseCurrent->surplus[RSC_MINERALS]
                              / (GameDataStateStorage.fields_.turn_current_num_ / 100 + 3), 0, 8) + 8);
            if (project_penalty) {
                weight /= project_penalty + 1;
            }
            if (has_fac_built(FAC_HEADQUARTERS) && !project_in_production) {
                weight = weight * 3 / 4;
            }
            if (!(GameDataStateStorage.fields_.lock_masks_.human_mask_ & faction_mask)
                && BaseCurrent->queue_production_id[0] == project_item) {
                project_score /= 4;
                if (BaseCurrent->minerals_accumulated
                    >= cost_factor(own_faction, 1, -1) * Facility[fac_id].cost) {
                    weight /= 2;
                    if (defense_need < 3) {
                        defense_need = 0;
                    }
                }
            }
            // Other own bases already building this project.
            for (i = 0; i < GameDataStateStorage.fields_.base_current_count_; i++) {
                if (Bases[i].faction_id_current == own_faction
                    && i != BaseIDCurrentSelected
                    && Bases[i].queue_production_id[0] == -fac_id) {
                    if (region_at(Bases[i].x, Bases[i].y) != own_region) {
                        weight = -1;  // Mac 0x2003E0 `li r31, -1; b`; VC6 threads it past `weight < 0`
                        break;
                    }
                    if (!project_in_production || allow_specialist_scan) {
                        weight *= 2;
                    }
                }
            }
            if (weight < 0) {
                continue;
            }
            cap = 9999;
            if (!has_fac_built(FAC_HAB_COMPLEX)
                && has_tech(Facility[FAC_HAB_COMPLEX].preq_tech, own_faction)) {
                cap = Rules.pop_limit_sans_hab_complex;
            } else if (!has_fac_built(FAC_HABITATION_DOME)
                       && has_tech(Facility[FAC_HABITATION_DOME].preq_tech, own_faction)) {
                cap = Rules.pop_limit_sans_hab_dome;
            }
            if (BaseCurrent->population_size >= cap - Players[own_faction].rule_population && !allow_specialist_scan) {
                continue;
            }
            if (allow_specialist_scan) {
                if (PlayersData[own_faction].region_base_plan[own_region] != PLAN_DEFENSIVE || !defense_need) {
                    if (PlayersData[own_faction].region_base_plan[own_region] <= PLAN_DEFENSIVE) {
                        if (!defense_need) {
                            weight /= 2;
                        }
                    } else {
                        weight /= 3;
                        if (defense_need < 3 && specialist_need < 2) {
                            weight /= 2;
                            if (!(BaseCurrent->state & BSTATE_COMBAT_LOSS_LAST_TURN)
                                && GameDataStateStorage.fields_.secret_project_.project_base[base_id] == -1
                                && best_item[0] > -FacilitySPStart) {
                                best_score[0] = 9999999;
                                specialist_need = 0;
                                defense_need = 0;
                            }
                        }
                    }
                }
            }
            if (project_in_production) {
                if (!region_projects_queued) goto next_project;
                // WORKAROUND(volatile): 0x4FFC85 reloads BaseCurrent once for both coordinates.
                Base *volatile &current_base = BaseCurrent;
                Base *ocean_base = current_base;
                if (is_ocean(ocean_base->x, ocean_base->y) || units_by_plan[30] + queued_by_plan[30] > 2) continue;
            }
            project_facility = fac_id;
            if (!has_fac_built(FAC_RECREATION_COMMONS)) {
                if (!(GameDataStateStorage.fields_.lock_masks_.human_mask_ & faction_mask)
                    || (BaseCurrent->governor & GOV_MAY_PROD_FACILITIES)) {
                    if (!has_tech(Facility[FAC_RECREATION_COMMONS].preq_tech, own_faction)) {
                        continue;
                    }
                    project_facility = FAC_RECREATION_COMMONS;
                }
            }
            if (GameDataStateStorage.fields_.lock_masks_.human_mask_ & faction_mask) {
                if (project_in_production) {
                    continue;
                }
            } else if (project_in_production && !veh_avail(5, own_faction, BaseIDCurrentSelected)) {
                project_in_production = 0;
            }
            if (best_item[0] <= -FacilitySPStart && !project_in_production) {
                if (project_score < project_weight) {
                    project_weight = project_score;
                    for (j = 0; j < 2; j++) {
                        int s = weight;
                        if (!(GameDataStateStorage.fields_.lock_masks_.human_mask_ & faction_mask)
                            || (BaseCurrent->governor & GOV_MAY_PROD_SP)) {
                            if (out_score
                                && base_claimed(-fac_id, weight, focus_growth, focus_tech, focus_wealth, focus_power)) {
                                s = weight + 100000;
                            }
                            best_item[j] = -project_facility;
                            if (weight < best_score[j]) {
                                best_score[j] = s;
                            }
                        }
                    }
                }
            } else {
                for (j = 0; j < 2; j++) {
                    int s = weight;
                    if (!(GameDataStateStorage.fields_.lock_masks_.human_mask_ & faction_mask)
                        || (BaseCurrent->governor & GOV_MAY_PROD_SP)) {
                        if (out_score
                            && base_claimed(-fac_id, weight, focus_growth, focus_tech, focus_wealth, focus_power)) {
                            s = weight + 100000;
                        }
                        if (s < best_score[j]) {
                            best_score[j] = s;
                            best_item[j] = project_in_production ? 5 : -project_facility;
                            project_weight = project_score;
                        }
                    }
                }
            }
    next_project:;
        }
    }
    if (out_secondary) {
        *out_secondary = best_item[1];
        parse_num(1, best_score[1]);
    }
    if (out_tertiary) {
        *out_tertiary = best_item[2];
        parse_num(0, best_score[2]);
    }
    // No offensive choice: fall back to the cheapest available defensive unit when
    // the base tile is empty.
    // The return value is its own scalar web (esi in the image), reloaded from
    // best_item[0] after the fallback scan.
    int unit_id = best_item[0];
    if (unit_id < 0 || !Weapon[VehPrototypes[unit_id].weapon_id].offense_rating) {
        if (veh_who(BaseCurrent->x, BaseCurrent->y) < 0 && specialist_need < 2
            && (!(GameDataStateStorage.fields_.lock_masks_.human_mask_ & faction_mask)
                || (BaseCurrent->governor & GOV_MAY_PROD_LAND_DEFENS))) {
            int best = 99999;
            for (i = 0; i < MaxVehProtoNum; i++) {
                if (veh_avail(i, own_faction, BaseIDCurrentSelected)
                    && (VehPrototypes[i].plan == PLAN_DEFENSIVE || VehPrototypes[i].plan == PLAN_RECONNAISANCE
                        || VehPrototypes[i].plan == PLAN_COMBAT)
                    && (VehPrototypes[i].flags & PROTO_TYPED_COMPLETE)
                    && VehPrototypes[i].cost < best) {
                    best = VehPrototypes[i].cost;
                    best_item[0] = i;
                }
            }
            unit_id = best_item[0];
        }
    }
    if (out_score) {
        *out_score = best_score[0];
    }
    return unit_id;
}

// Clear the first character without disturbing the reusable buffer storage.
// ORIGINAL: 0x00500120 ?clear@@YAXXZ 0x00500120-0x00500128 BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["image:0x00500120-0x00500128 writes 0x009B86A0", "git:49d164a4:src/recovered/00500120.cpp;source:src/strings.cpp:StringTemp"], "reason": "The original zeroes the first byte of the shared scratch buffer, whose real storage is StringTemp in this translation unit."}
// body libs/jackal/string_table.h
// BODY IN strings.h, as `MEASURED inline`.


// Append a caller-supplied string to the shared scratch buffer.
// ORIGINAL: 0x00500130 ?says@@YAXPBD@Z 0x00500130-0x00500146 BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["image:0x00500130-0x00500146 calls strcat with 0x009B86A0", "git:49d164a4:src/recovered/units/00500130.cpp;source:src/strings.cpp:StringTemp"], "reason": "The original appends a caller string into the source-owned shared StringTemp buffer."}
// body libs/jackal/string_table.h
// BODY IN strings.h, as `MEASURED inline`.

/*
Purpose: Get the bit shifted (down) altitude of the specified tile.
// ORIGINAL: 0x00500150 ?alt_at@@YAHHH@Z 0x00500150-0x0050017B BYTE_EXACT
// body      game/map.h
// TRIED: best 12/16, 0.875 similar (MISMATCH) at every flag set - image
//            schedules `xor ecx,ecx` (the future zero-extend register) right
//            after computing the tile index, before loading the map_tiles()
//            pointer into edx; this tree always loads the pointer first and
//            zeroes the OTHER register later for the byte-load. Tried: a
//            local `Map *tile` before the field read; a local `unsigned int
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
// body      game/map.h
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
// body      game/map.h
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
// body      game/map.h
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
// body      game/map.h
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
// body      game/map.h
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
// body      game/base.h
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
// body      game/base.h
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
