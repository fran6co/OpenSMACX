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
#define DIALOGS_DTOR_CALLED  // stand-in: see ~Dialogs in dialogs.h
#include "stdafx.h"
#include "labels.h"
#include "probe.h"
#include <mmsystem.h>
#include "strings.h"
// 0x005A58D0 (`jmp [__imp__timeGetTime@0]`, among probe's own COMDATs, called
// only from probe): an inline wrapper around timeGetTime. /Ob2 expands it at
// the two early random_reseed sites (import-slot calls in the image) and
// calls the copy at the four late `& 1` coin flips (0x5A31B8, 0x5A3231,
// 0x5A4434, 0x5A4466). Its original name and header are unknown.
// ORIGINAL: 0x005A58D0 timeGetTime 0x005A58D0-0x005A58D6 FILE BYTE_EXACT
// symbol    ?probe_time@@YAKXZ
inline DWORD probe_time() { return timeGetTime(); }

#include "random.h"
#include "alpha.h"
#include "console.h"
#include "basepop.h"
#include "dialogs.h"
#include "map.h"

#include "sprite.h"
#include "tutwin.h"
#include "text.h"
#include "technology.h"
#include "setupwin.h"
#include "reportif.h"

#include "xpops.h"
#include "buffer.h"
#include "netdaemon.h"
#include "general.h"
#include "apopup.h"

#include "base_port.h"
#include "game.h"
#include "netmsg.h"
#include "infowin.h"

#include "base.h"
#include "veh.h"

#include <cstdlib>
#include <cstring>

// RECOVERY_OBJECT: v2 0x00945B30 0x00945B34 ?ProbeHasAlgoEnhancement@@3HA 0x0059F3B7
BOOL ProbeHasAlgoEnhancement = 0;
// RECOVERY_OBJECT: v2 0x00945B34 0x00945B38 ?ProbeTargetFactionID@@3IA 0x0059F1AD
unsigned int ProbeTargetFactionID = 0;
// RECOVERY_OBJECT: v2 0x00945B38 0x00945B3C ?ProbeTargetHasHSA@@3HA 0x0059F3A9
BOOL ProbeTargetHasHSA = 0;

/*
Purpose: Calculate how vulnerable the coordinates are for the specified faction based on how far
         away this tile is from the faction's Headquarters.
// ORIGINAL: 0x0059E980 ?vulnerable@@YAHHHH@Z 0x0059E980-0x0059EA73 BYTE_EXACT
// size      243 bytes
// prototype int (__cdecl ?vulnerable@@YAHHHH@Z)(int factionID, int xCoord, int yCoord)
// callers   1   call targets   2
// kind      game
// flags     frame;hidden;sp_ready;purged_ok
// calls     0x0050BA00 0x00644F3A
// LEVER: moved here from base.cpp - the image places it directly before
//        mind_control in this TU (0x0059E980..0x0059EA73).
Return Value: Radial distance between coordinates and faction's HQ or 12 if no HQ/bases
Status: Complete
*/
int __cdecl vulnerable(int faction_id, int x, int y) {
    for (int i = 0; i < GameDataStateStorage.fields_.base_current_count_; i++) {
        if (Bases[i].faction_id_current == faction_id && has_fac(FAC_HEADQUARTERS, i, 0)) {
            return vector_dist(x, y, Bases[i].x, Bases[i].y);
        }
    }
    return 12; // no bases or no HQ
}

/*
Purpose: Calculate the cost for the faction to be able to mind control the specified base. The 3rd
         parameter determines if this cost is for cornering the market (true) or via probe (false).
// ORIGINAL: 0x0059EA80 ?mind_control@@YAHHHH@Z 0x0059EA80-0x0059EE42 BYTE_EXACT
// size      962 bytes
// prototype int (__cdecl ?mind_control@@YAHHHH@Z)(int baseID, int factionID, BOOL isCornerMarket)
// callers   2   call targets   7
// kind      game
// flags     frame;sp_ready;purged_ok
// calls     0x00421670 0x004F8090 0x0050BA00 0x005B8E10 0x005B9580 0x005BFE90 0x00644F3A
Return Value: Mind control cost
Status: Complete
*/
int __cdecl mind_control(int base_id, int faction_id, BOOL is_corner_market) {
    int target_faction_id = Bases[base_id].faction_id_current;
    int cost = vulnerable(target_faction_id, Bases[base_id].x, Bases[base_id].y);
    if (cost <= 0) {
        if (is_corner_market) {
            cost = 1;
        } else {
            return -1;
        }
    }
    if (has_fac(FAC_GENEJACK_FACTORY, base_id, 0)) {
        cost *= 2;
    }
    if (has_fac(FAC_CHILDREN_CRECHE, base_id, 0)) {
        cost /= 2; // Reduces base's vulnerability to enemy mind control
    }
    if (has_fac(FAC_PUNISHMENT_SPHERE, base_id, 0)) {
        cost /= 2;
    }
    if (Bases[base_id].nerve_staple_turns_left) {
        cost /= 2;
    }
    short y = Bases[base_id].y;
    int veh_id = stack_fix(veh_at(Bases[base_id].x, y));
    cost = ((stack_check(veh_id, 2, PLAN_COMBAT, -1, -1)
        + stack_check(veh_id, 2, PLAN_OFFENSIVE, -1, -1))
        * (stack_check(veh_id, 6, ABL_POLY_ENCRYPTION, -1, -1) + 1)
        + (int)PlayersData[faction_id].mind_control_total / 4 + Bases[base_id].population_size)
        * ((PlayersData[target_faction_id].energy_reserves
            + PlayersData[target_faction_id].extension_words_[PD_CORNER_MARKET_ACTIVE] + 1200) / (cost + 4));
    int human_mask = GameDataStateStorage.fields_.lock_masks_.human_mask_;
    if (!(human_mask & (1 << faction_id)) && (human_mask & (1 << target_faction_id))) {
        int diff = PlayersData[target_faction_id].diff_level;
        if (diff > DLVL_LIBRARIAN) {
            cost = (cost * 3) / diff;
        }
    }
    if (is_corner_market) {
        if (has_treaty(faction_id, target_faction_id, DTREATY_PACT)) {
            cost /= 2;
        }
        if (has_treaty(faction_id, target_faction_id, DTREATY_TREATY)) {
            cost /= 2;
        }
        int tech_comm_target = PlayersData[target_faction_id].tech_commerce_bonus;
        tech_comm_target *= tech_comm_target;
        int tech_comm_probe = PlayersData[faction_id].tech_commerce_bonus;
        tech_comm_probe *= tech_comm_probe;
        cost = (cost * (tech_comm_target + 1)) / (tech_comm_probe + 1);
    } else if (has_treaty(faction_id, target_faction_id, DTREATY_PACT)) {
        cost *= 2;
    }
    if (Bases[base_id].faction_id_former == faction_id) {
        cost /= 2;
    }
    if (Bases[base_id].state & BSTATE_DRONE_RIOTS_ACTIVE) {
        cost /= 2;
    }
    if (Bases[base_id].state & BSTATE_GOLDEN_AGE_ACTIVE) {
        cost *= 2;
    }
    if (has_treaty(target_faction_id, faction_id, DTREATY_ATROCITY_VICTIM)) {
        cost *= 2;
    } else if (has_treaty(target_faction_id, faction_id, DTREATY_WANT_REVENGE)) {
        cost += cost / 2;
    }
    return cost;
}

/*
Purpose: Calculate the cost for the faction to corner the Global Energy Market (Economic Victory).
// ORIGINAL: 0x0059EE50 ?corner_market@@YAHH@Z 0x0059EE50-0x0059EEDD BYTE_EXACT
// size      141 bytes
// prototype int (__cdecl ?corner_market@@YAHH@Z)(int factionID)
// callers   2   call targets   1
// kind      game
// flags     frame;hidden;sp_ready;purged_ok
// calls     0x0059EA80
Return Value: Cost to corner the Global Energy Market
Status: Complete
*/
int __cdecl corner_market(int faction_id) {
    int cost = 0;
    for (int i = 0; i < GameDataStateStorage.fields_.base_current_count_; i++) {
        unsigned int target_faction_id = Bases[i].faction_id_current;
        if (target_faction_id != faction_id) {
            if (!has_treaty(target_faction_id, faction_id, DTREATY_PACT)
                || !has_treaty(target_faction_id, faction_id, DTREATY_HAVE_SURRENDERED)) {
                cost += mind_control(i, faction_id, true);
            }
        }
    }
    return max(1000, cost);
}

/*
Purpose: Calculate the success and survival rates for a probe action based on the probe's morale and
         the difficulty of the action. These are used to generate a chances probability string for
         provided id. A baseID is an optional parameter to factor in its probe defenses.
// ORIGINAL: 0x0059EEE0 ?success_rates@@YAHHHHH@Z 0x0059EEE0-0x0059F11E BYTE_EXACT
// size      574 bytes
// prototype int (__cdecl ?success_rates@@YAHHHHH@Z)(unsigned int id, unsigned int morale, unsigned int diffModifier, int baseID)
// callers   1   call targets   4
// kind      game
// flags     frame;sp_ready;purged_ok
// calls     0x0050BA00 0x00625EC0 0x00645470 0x0064FC88
Return Value: Success rate of probe
Status: Complete
// LEVER: /Oy- - the doc's own `frame` tag says the image keeps a real ebp
//   frame, and it also earns the `lea eax,[esi+1]; test eax,eax` idiom for
//   `base_id != -1`; spelling that comparison as `(base_id + 1) != 0`
//   instead of `base_id != -1` reproduces it (both prb_defense sites).
//   `StringTemp[0] = '\0'` scheduled BEFORE the `morale < 1` guard (both
//   unconditional; the image hoists the clear first) also helped.
// TRIED: 23/208 (0.916 similar), plateaued at this size. The remaining gap
//   is the `has_fac_built`-shaped bit test in the block that reads
//   `soc_effect_active.probe` - the image indexes a table with a `lea`
//   chain (`esi+esi*8`, `esi+edx*2`, `esi+eax*4`) this tree's equivalent
//   expression does not reproduce, plus pervasive esi/edi register-role
//   swaps through the rest of the body. This is a body-shape question for
//   its own pass, not another spelling of the preamble - see the
//   `mind_control` LEVER note just above this function for the same shape
//   of ceiling.
*/
int __cdecl success_rates(int id, int morale, int diff_modifier, int base_id) {
    // STRINGTEMP CLEARED BEFORE THE MORALE GUARD. The image's
    // `mov byte ptr [StringTemp], 0` is scheduled ahead of the `cmp ebx, 1`
    // that guards `morale = 1` - both are unconditional, but the image
    // hoists the string clear first.
    clear();
    int morale_level;
    if (morale < 1) {
        morale_level = 1;
    } else {
        morale_level = morale;
    }
    // The Mac (and the image) copy morale into its own local; the image
    // reuses morale's dead home slot for has_fac's bitmask output.
    // success_rate is left unset on the "100%" path, as in the Mac; VC6
    // homes it in diff_modifier's slot, so the image returns diff_modifier.
    int success_rate;
    if (diff_modifier < 0) {
        says("100%");
    } else {
        // The image evaluates prb_defense twice, once for failure_rate and again
        // for loss_rate - it never caches it in a shared local, and each use
        // makes its own real has_fac_built() call (via has_fac_built_call's
        // bitmask() E8, matching the image's two `call 0x50ba00` sites).
        int prb_defense = ((base_id + 1) != 0)
            ? (has_fac(FAC_COVERT_OPS_CENTER, base_id, 0) ? 2 : 0) : 0;
        prb_defense = range(PlayersData[ProbeTargetFactionID].soc_effect_active.values_[SocialEffect::PROBE]
            + prb_defense, -2, 0);
        int failure_rate = (diff_modifier * 100) / ((morale_level / 2) - prb_defense + 1);
        if (ProbeHasAlgoEnhancement && !ProbeTargetHasHSA) {
            failure_rate /= 2; // Algo Ench: failure cut in half when acting against normal targets
        }
        success_rate = 100 - failure_rate;
        if (ProbeTargetHasHSA) {
            success_rate /= 2; // Chance of success is half what the chance would have been w/o HSA
        }
        say_num(success_rate);
        says("%");

        int prb_defense_2 = ((base_id + 1) != 0)
            ? (has_fac(FAC_COVERT_OPS_CENTER, base_id, 0) ? 2 : 0) : 0;
        prb_defense_2 = range(PlayersData[ProbeTargetFactionID].soc_effect_active.values_[SocialEffect::PROBE]
            + prb_defense_2, -2, 0);
        int loss_rate = ((diff_modifier + 1) * 100) / (morale_level - prb_defense_2);
        if (ProbeHasAlgoEnhancement && !ProbeTargetHasHSA) {
            loss_rate /= 2;
        }
        int survival_rate = 100 - loss_rate;
        if (ProbeTargetHasHSA) {
            // BUG IN THE SHIPPED GAME: this hits success_rate a second time instead
            // of halving survival_rate - the image's ProbeTargetHasHSA branch
            // here divides edi (still holding success_rate) rather than esi
            // (survival_rate). Reproduced deliberately; a "fixed" version that
            // divides survival_rate here does not match the shipped bytes.
            success_rate /= 2;
        }
        if (survival_rate != success_rate) {
            says(", ");
            say_num(survival_rate);
            says("%");
        }
    }
    parse_says(id, StringTemp, -1, -1);
    return success_rate;
}

const int PROBE_CHOICE_SHIFT = 3;

// Values other than facility IDs in the sabotage menu.
enum SabotageTarget {
    SABOTAGE_PRODUCTION = 0,
    SABOTAGE_PLANET_BUSTER = 98,
    SABOTAGE_ABORT = 99
};

static inline unsigned faction_bit(int faction) { return 1u << faction; }

// RECOVERY_LITERAL: v2 merged 0x00682820 0x00682822 ??_C@_01FCOA@?5?$AA@ 0x0059F120
// RECOVERY_LITERAL: v2 merged 0x00682E9C 0x00682E9E ??_C@_01GFI@?$CI?$AA@ 0x0059F120
// RECOVERY_LITERAL: v2 merged 0x00682E98 0x00682E9A ??_C@_01KMMP@?$CJ?$AA@ 0x0059F120
// RECOVERY_LITERAL: v1 0x006902CC 0x006902E0 $SG60426 0x0059F120
// RECOVERY_LITERAL: v1 0x006902E0 0x006902F5 $SG60432 0x0059F120
// RECOVERY_LITERAL: v1 0x006902F8 0x00690306 $SG60449 0x0059F120
// RECOVERY_LITERAL: v1 0x00690308 0x00690315 $SG60450 0x0059F120
// RECOVERY_LITERAL: v1 0x00690318 0x00690326 $SG60453 0x0059F120
// RECOVERY_LITERAL: v1 0x00690328 0x00690336 $SG60454 0x0059F120
// RECOVERY_LITERAL: v1 0x00690338 0x0069033E $SG60464 0x0059F120
// RECOVERY_LITERAL: v1 0x00690340 0x00690350 $SG60466 0x0059F120
// RECOVERY_LITERAL: v1 0x00690350 0x0069035D $SG60467 0x0059F120
// RECOVERY_LITERAL: v1 0x00690360 0x00690370 $SG60468 0x0059F120
// RECOVERY_LITERAL: v1 0x00690370 0x0069037D $SG60469 0x0059F120
// RECOVERY_LITERAL: v1 0x00690380 0x0069038A $SG60471 0x0059F120
// RECOVERY_LITERAL: v1 0x00690394 0x006903A4 $SG60545 0x0059F120
// RECOVERY_LITERAL: v1 0x006903A4 0x006903B1 $SG60546 0x0059F120
// RECOVERY_LITERAL: v1 0x006903B4 0x006903C5 $SG60547 0x0059F120
// RECOVERY_LITERAL: v1 0x006903C8 0x006903D8 $SG60551 0x0059F120
// RECOVERY_LITERAL: v1 0x006903D8 0x006903E5 $SG60552 0x0059F120
// RECOVERY_LITERAL: v1 0x006903E8 0x006903F3 $SG60553 0x0059F120
// RECOVERY_LITERAL: v1 0x006903F4 0x00690401 $SG60563 0x0059F120
// RECOVERY_LITERAL: v1 0x00690404 0x00690414 $SG60566 0x0059F120
// RECOVERY_LITERAL: v1 0x00690414 0x00690421 $SG60567 0x0059F120
// RECOVERY_LITERAL: v1 0x00690424 0x00690430 $SG60568 0x0059F120
// RECOVERY_LITERAL: v1 0x0069043C 0x0069044C $SG60583 0x0059F120
// RECOVERY_LITERAL: v1 0x0069044C 0x00690459 $SG60584 0x0059F120
// RECOVERY_LITERAL: v1 0x0069045C 0x00690465 $SG60585 0x0059F120
// RECOVERY_LITERAL: v1 0x00690468 0x00690475 $SG60595 0x0059F120
// RECOVERY_LITERAL: v1 0x00690478 0x00690483 $SG60603 0x0059F120
// RECOVERY_LITERAL: v1 0x00690484 0x00690494 $SG60606 0x0059F120
// RECOVERY_LITERAL: v1 0x00690494 0x006904A1 $SG60607 0x0059F120
// RECOVERY_LITERAL: v1 0x006904A4 0x006904AE $SG60608 0x0059F120
// RECOVERY_LITERAL: v1 0x006904C8 0x006904D8 $SG60639 0x0059F120
// RECOVERY_LITERAL: v1 0x006904D8 0x006904E5 $SG60640 0x0059F120
// RECOVERY_LITERAL: v1 0x006904E8 0x006904F1 $SG60641 0x0059F120
// RECOVERY_LITERAL: v1 0x006904F4 0x006904FA $SG60647 0x0059F120
// RECOVERY_LITERAL: v1 0x006904FC 0x00690508 $SG60655 0x0059F120
// RECOVERY_LITERAL: v1 0x00690508 0x00690518 $SG60665 0x0059F120
// RECOVERY_LITERAL: v1 0x00690518 0x00690525 $SG60666 0x0059F120
// RECOVERY_LITERAL: v1 0x00690528 0x00690530 $SG60667 0x0059F120
// RECOVERY_LITERAL: v1 0x00690530 0x00690540 $SG60674 0x0059F120
// RECOVERY_LITERAL: v1 0x00690540 0x0069054D $SG60675 0x0059F120
// RECOVERY_LITERAL: v1 0x00690550 0x00690559 $SG60676 0x0059F120
// RECOVERY_LITERAL: v1 0x0069055C 0x00690567 $SG60695 0x0059F120
// RECOVERY_LITERAL: v1 0x00690568 0x00690578 $SG60698 0x0059F120
// RECOVERY_LITERAL: v1 0x00690578 0x00690585 $SG60699 0x0059F120
// RECOVERY_LITERAL: v1 0x00690588 0x00690591 $SG60700 0x0059F120
// RECOVERY_LITERAL: v1 0x00690594 0x006905A0 $SG60706 0x0059F120
// RECOVERY_LITERAL: v1 0x006905A0 0x006905B0 $SG60709 0x0059F120
// RECOVERY_LITERAL: v1 0x006905B0 0x006905BD $SG60710 0x0059F120
// RECOVERY_LITERAL: v1 0x006905C0 0x006905CA $SG60711 0x0059F120
// RECOVERY_LITERAL: v1 0x006905CC 0x006905E1 $SG60720 0x0059F120
// RECOVERY_LITERAL: v1 0x006905E4 0x006905EF $SG60726 0x0059F120
// RECOVERY_LITERAL: v1 0x006905F0 0x006905FE $SG60734 0x0059F120
// RECOVERY_LITERAL: v1 0x00690600 0x00690609 $SG60751 0x0059F120
// RECOVERY_LITERAL: v1 0x0069060C 0x00690614 $SG60789 0x0059F120
// RECOVERY_LITERAL: v1 0x00690614 0x00690620 $SG60791 0x0059F120
// RECOVERY_LITERAL: v1 0x00690620 0x0069062D $SG60808 0x0059F120
// RECOVERY_LITERAL: v1 0x00690630 0x00690639 $SG60828 0x0059F120
// RECOVERY_LITERAL: v1 0x0069063C 0x0069064B $SG60838 0x0059F120
// RECOVERY_LITERAL: v1 0x0069064C 0x0069065B $SG60840 0x0059F120
// RECOVERY_LITERAL: v1 0x0069065C 0x00690668 $SG60841 0x0059F120
// RECOVERY_LITERAL: v1 0x00690668 0x0069066E $SG60864 0x0059F120
// RECOVERY_LITERAL: v1 0x00690670 0x0069067A $SG60866 0x0059F120
// RECOVERY_LITERAL: v1 0x0069067C 0x00690686 $SG60888 0x0059F120
// RECOVERY_LITERAL: v1 0x00690688 0x00690696 $SG60893 0x0059F120
// RECOVERY_LITERAL: v1 0x00690698 0x0069069F $SG60894 0x0059F120
// RECOVERY_LITERAL: v1 0x006906A0 0x006906AF $SG60896 0x0059F120
// RECOVERY_LITERAL: v1 0x006906B0 0x006906B7 $SG60897 0x0059F120
// RECOVERY_LITERAL: v1 0x006906B8 0x006906C6 $SG60905 0x0059F120
// RECOVERY_LITERAL: v1 0x006906C8 0x006906CF $SG60906 0x0059F120
// RECOVERY_LITERAL: v1 0x006906D0 0x006906DF $SG60908 0x0059F120
// RECOVERY_LITERAL: v1 0x006906E0 0x006906E7 $SG60909 0x0059F120
// RECOVERY_LITERAL: v1 0x006906E8 0x006906F1 $SG60918 0x0059F120
// RECOVERY_LITERAL: v1 0x006906F4 0x006906FF $SG60920 0x0059F120
// RECOVERY_LITERAL: v1 0x00690700 0x00690702 $SG60921 0x0059F120
// RECOVERY_LITERAL: v1 0x00690704 0x00690706 $SG60922 0x0059F120
// RECOVERY_LITERAL: v1 0x00690708 0x00690718 $SG60923 0x0059F120
// RECOVERY_LITERAL: v1 0x00690718 0x00690725 $SG60924 0x0059F120
// RECOVERY_LITERAL: v1 0x00690728 0x00690733 $SG60927 0x0059F120
// RECOVERY_LITERAL: v1 0x00690734 0x0069073E $SG60930 0x0059F120
// RECOVERY_LITERAL: v1 0x00690740 0x00690742 $SG60931 0x0059F120
// RECOVERY_LITERAL: v1 0x00690744 0x00690746 $SG60932 0x0059F120
// RECOVERY_LITERAL: v1 0x00690748 0x00690758 $SG60935 0x0059F120
// RECOVERY_LITERAL: v1 0x00690758 0x00690765 $SG60936 0x0059F120
// RECOVERY_LITERAL: v1 0x00690768 0x00690778 $SG60945 0x0059F120
// RECOVERY_LITERAL: v1 0x00690778 0x00690785 $SG60946 0x0059F120
// RECOVERY_LITERAL: v1 0x00690788 0x00690795 $SG60947 0x0059F120
// RECOVERY_LITERAL: v1 0x00690798 0x006907A8 $SG60950 0x0059F120
// RECOVERY_LITERAL: v1 0x006907A8 0x006907B5 $SG60951 0x0059F120
// RECOVERY_LITERAL: v1 0x006907B8 0x006907C7 $SG60952 0x0059F120
// RECOVERY_LITERAL: v1 0x006907C8 0x006907D1 $SG60957 0x0059F120
// RECOVERY_LITERAL: v1 0x006907D4 0x006907D6 $SG60958 0x0059F120
// RECOVERY_LITERAL: v1 0x006907D8 0x006907DA $SG60959 0x0059F120
// RECOVERY_LITERAL: v1 0x006907DC 0x006907EC $SG60962 0x0059F120
// RECOVERY_LITERAL: v1 0x006907EC 0x006907F9 $SG60963 0x0059F120
// RECOVERY_LITERAL: v1 0x006907FC 0x00690808 $SG60967 0x0059F120
// RECOVERY_LITERAL: v1 0x00690808 0x00690818 $SG60970 0x0059F120
// RECOVERY_LITERAL: v1 0x00690818 0x00690825 $SG60971 0x0059F120
// RECOVERY_LITERAL: v1 0x00690828 0x00690832 $SG60972 0x0059F120
// RECOVERY_LITERAL: v1 0x00690834 0x00690840 $SG60973 0x0059F120
// RECOVERY_LITERAL: v1 0x00690840 0x00690850 $SG60976 0x0059F120
// RECOVERY_LITERAL: v1 0x00690850 0x0069085D $SG60977 0x0059F120
// RECOVERY_LITERAL: v1 0x00690860 0x0069086B $SG60978 0x0059F120
// RECOVERY_LITERAL: v1 0x0069086C 0x00690879 $SG60979 0x0059F120
// RECOVERY_LITERAL: v1 0x0069087C 0x0069088B $SG60987 0x0059F120
// RECOVERY_LITERAL: v1 0x0069088C 0x00690899 $SG60988 0x0059F120
// RECOVERY_LITERAL: v1 0x0069089C 0x006908A9 $SG60992 0x0059F120
// RECOVERY_LITERAL: v1 0x006908AC 0x006908B9 $SG60993 0x0059F120
// RECOVERY_LITERAL: v1 0x006908BC 0x006908CB $SG60998 0x0059F120
// RECOVERY_LITERAL: v1 0x006908CC 0x006908D9 $SG60999 0x0059F120
// RECOVERY_LITERAL: v1 0x006908DC 0x006908E9 $SG61003 0x0059F120
// RECOVERY_LITERAL: v1 0x006908EC 0x006908F9 $SG61004 0x0059F120
// RECOVERY_LITERAL: v1 0x006908FC 0x0069090A $SG61007 0x0059F120
// RECOVERY_LITERAL: v1 0x0069090C 0x0069091C $SG61010 0x0059F120
// RECOVERY_LITERAL: v1 0x0069091C 0x00690929 $SG61011 0x0059F120
// RECOVERY_LITERAL: v1 0x0069092C 0x00690939 $SG61012 0x0059F120
// RECOVERY_LITERAL: v1 0x0069093C 0x00690944 $SG61015 0x0059F120
// RECOVERY_LITERAL: v1 0x00690944 0x00690954 $SG61019 0x0059F120
// RECOVERY_LITERAL: v1 0x00690954 0x00690961 $SG61020 0x0059F120
// RECOVERY_LITERAL: v1 0x00690964 0x00690974 $SG61021 0x0059F120
// RECOVERY_LITERAL: v1 0x00690974 0x00690981 $SG61022 0x0059F120
// RECOVERY_LITERAL: v1 0x00690984 0x00690996 $SG61040 0x0059F120
// RECOVERY_LITERAL: v1 0x00690998 0x006909A2 $SG61041 0x0059F120
// RECOVERY_LITERAL: v1 0x006909A4 0x006909B3 $SG61066 0x0059F120
// RECOVERY_LITERAL: v1 0x006909B4 0x006909B6 $SG61068 0x0059F120
// RECOVERY_LITERAL: v1 0x006909B8 0x006909BA $SG61070 0x0059F120
// RECOVERY_LITERAL: v1 0x006909BC 0x006909CC $SG61071 0x0059F120
// RECOVERY_LITERAL: v1 0x006909CC 0x006909D9 $SG61072 0x0059F120
// RECOVERY_LITERAL: v1 0x006909DC 0x006909EC $SG61082 0x0059F120
// RECOVERY_LITERAL: v1 0x006909EC 0x006909F9 $SG61083 0x0059F120
// RECOVERY_LITERAL: v1 0x006909FC 0x00690A06 $SG61084 0x0059F120
// RECOVERY_LITERAL: v1 0x00690A08 0x00690A15 $SG61094 0x0059F120
// RECOVERY_LITERAL: v1 0x00690A18 0x00690A26 $SG61118 0x0059F120
// RECOVERY_LITERAL: v1 0x00690A28 0x00690A2A $SG61120 0x0059F120
// RECOVERY_LITERAL: v1 0x00690A2C 0x00690A3C $SG61123 0x0059F120
// RECOVERY_LITERAL: v1 0x00690A3C 0x00690A49 $SG61124 0x0059F120
// RECOVERY_LITERAL: v1 0x00690A4C 0x00690A58 $SG61131 0x0059F120
// RECOVERY_LITERAL: v1 0x00690A58 0x00690A5A $SG61133 0x0059F120
// RECOVERY_LITERAL: v1 0x00690A5C 0x00690A5E $SG61136 0x0059F120
// RECOVERY_LITERAL: v1 0x00690A60 0x00690A62 $SG61138 0x0059F120
// RECOVERY_LITERAL: v1 0x00690A64 0x00690A74 $SG61139 0x0059F120
// RECOVERY_LITERAL: v1 0x00690A74 0x00690A81 $SG61140 0x0059F120
// RECOVERY_LITERAL: v1 0x00690A84 0x00690A92 $SG61159 0x0059F120
// RECOVERY_LITERAL: v1 0x00690A94 0x00690AA1 $SG61160 0x0059F120
// RECOVERY_LITERAL: v1 0x00690AA4 0x00690AB0 $SG61161 0x0059F120
// RECOVERY_LITERAL: v1 0x00690AB0 0x00690ABF $SG61163 0x0059F120
// RECOVERY_LITERAL: v1 0x00690AC0 0x00690ACD $SG61164 0x0059F120
// RECOVERY_LITERAL: v1 0x00690AD0 0x00690ADC $SG61165 0x0059F120
// RECOVERY_LITERAL: v1 0x00690ADC 0x00690AEA $SG61177 0x0059F120
// RECOVERY_LITERAL: v1 0x00690AEC 0x00690AF6 $SG61178 0x0059F120
// RECOVERY_LITERAL: v1 0x00690AF8 0x00690B07 $SG61180 0x0059F120
// RECOVERY_LITERAL: v1 0x00690B08 0x00690B12 $SG61181 0x0059F120
// RECOVERY_LITERAL: v1 0x00690B14 0x00690B24 $SG61185 0x0059F120
// RECOVERY_LITERAL: v1 0x00690B24 0x00690B32 $SG61188 0x0059F120
// RECOVERY_LITERAL: v1 0x00690B34 0x00690B43 $SG61189 0x0059F120
// RECOVERY_LITERAL: v1 0x00690B44 0x00690B53 $SG61191 0x0059F120
// RECOVERY_LITERAL: v1 0x00690B54 0x00690B63 $SG61192 0x0059F120
// RECOVERY_LITERAL: v1 0x00690B64 0x00690B72 $SG61196 0x0059F120
// RECOVERY_LITERAL: v1 0x00690B74 0x00690B84 $SG61197 0x0059F120
// RECOVERY_LITERAL: v1 0x00690B84 0x00690B93 $SG61198 0x0059F120
// RECOVERY_LITERAL: v1 0x00690B94 0x00690BA4 $SG61199 0x0059F120
// RECOVERY_LITERAL: v1 0x00690BA4 0x00690BB2 $SG61202 0x0059F120
// RECOVERY_LITERAL: v1 0x00690BB4 0x00690BC0 $SG61203 0x0059F120
// RECOVERY_LITERAL: v1 0x00690BC0 0x00690BCF $SG61204 0x0059F120
// RECOVERY_LITERAL: v1 0x00690BD0 0x00690BDC $SG61205 0x0059F120
// RECOVERY_LITERAL: v1 0x00690BDC 0x00690BE3 $SG61211 0x0059F120
// RECOVERY_LITERAL: v1 0x00690BE4 0x00690BF2 $SG61215 0x0059F120
// RECOVERY_LITERAL: v1 0x00690BF4 0x00690C02 $SG61216 0x0059F120
// RECOVERY_LITERAL: v1 0x00690C04 0x00690C13 $SG61220 0x0059F120
// RECOVERY_LITERAL: v1 0x00690C14 0x00690C23 $SG61221 0x0059F120
// RECOVERY_LITERAL: v1 0x00690C24 0x00690C2E $SG61222 0x0059F120
// RECOVERY_LITERAL: v1 0x00690C30 0x00690C3D $SG61224 0x0059F120
// RECOVERY_LITERAL: v1 0x00690C40 0x00690C47 $SG61228 0x0059F120
// RECOVERY_LITERAL: v1 0x00690C48 0x00690C56 $SG61232 0x0059F120
// RECOVERY_LITERAL: v1 0x00690C58 0x00690C66 $SG61233 0x0059F120
// RECOVERY_LITERAL: v1 0x00690C68 0x00690C77 $SG61237 0x0059F120
// RECOVERY_LITERAL: v1 0x00690C78 0x00690C87 $SG61238 0x0059F120
// RECOVERY_LITERAL: v1 0x00690C88 0x00690C93 $SG61239 0x0059F120
// RECOVERY_LITERAL: v1 0x00690C94 0x00690C9B $SG61243 0x0059F120
// RECOVERY_LITERAL: v1 0x00690C9C 0x00690CAA $SG61247 0x0059F120
// RECOVERY_LITERAL: v1 0x00690CAC 0x00690CBA $SG61248 0x0059F120
// RECOVERY_LITERAL: v1 0x00690CBC 0x00690CCB $SG61252 0x0059F120
// RECOVERY_LITERAL: v1 0x00690CCC 0x00690CDB $SG61253 0x0059F120
// RECOVERY_LITERAL: v1 0x00690CDC 0x00690CE3 $SG61254 0x0059F120
// RECOVERY_LITERAL: v1 0x00690CE4 0x00690CF4 $SG61261 0x0059F120
// RECOVERY_LITERAL: v1 0x00690CF4 0x00690D01 $SG61262 0x0059F120
// RECOVERY_LITERAL: v1 0x00690D04 0x00690D0D $SG61263 0x0059F120
// RECOVERY_LITERAL: v1 0x00690D10 0x00690D20 $SG61265 0x0059F120
// RECOVERY_LITERAL: v1 0x00690D20 0x00690D2D $SG61266 0x0059F120
// RECOVERY_LITERAL: v1 0x00690D30 0x00690D37 $SG61267 0x0059F120
// RECOVERY_LITERAL: v1 0x00690D38 0x00690D43 $SG61271 0x0059F120
// RECOVERY_LITERAL: v1 0x00690D44 0x00690D4D $SG61273 0x0059F120
// RECOVERY_LITERAL: v1 0x00690D50 0x00690D5C $SG61277 0x0059F120
// RECOVERY_LITERAL: v1 0x00690D5C 0x00690D67 $SG61280 0x0059F120
// RECOVERY_LITERAL: v1 0x00690D68 0x00690D6D $SG61293 0x0059F120
// RECOVERY_LITERAL: v1 0x00690D70 0x00690D7B $SG61296 0x0059F120
// RECOVERY_ASSOCIATED: v1 switch_targets 0x0059F120 0x005A5838 0x005A5850 0x005A1795
// RECOVERY_ASSOCIATED: v1 switch_selector 0x0059F120 0x005A5850 0x005A5860 0x005A178F
// RECOVERY_ASSOCIATED: v1 switch_targets 0x0059F120 0x005A5860 0x005A5878 0x005A23A7
// ORIGINAL: 0x0059F120 ?probe@@YAHHHHH@Z 0x0059F120-0x005A5837;0x006613D0-0x00661B3D BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned original instructions establish distinct actor, target-base and fallback-vehicle roles, genuine PlayerData/Map/Base/Veh owners and one automatic Popup with class-owned teardown.", "The actor lock/state edge skips strategy scoring and energy checks before its shared mode/selector tail. Action-six raw UI results and normalized remote bit tests have distinct threshold stores; false edges retain the original path-local value, with no eager initialization.", "Bounded actual-source controls and native compilation are not full CFG, VC6 unwind-state, linked-preservation or game-runtime proof. Ordered comparison/reload fidelity and historical matching remain restoration obligations.", "Pinned5A292F..5A2961 operands96CD3C equal PlayersData96C9E0+35C, the signed tech_ranking word; trade_source actually begins36C, so its former+8 alias selected the wrong374 word. Preserve target rank/2 > actor rank/2+4 with truncation toward zero and the existing facility/action/pact short-circuit guards."], "reason": "Complete typed Probe action/UI owner in its existing translation unit, retaining the four-argument ABI and both original main/unwind spans."}
int __cdecl probe(int veh_id, int base_id, int veh_id_tgt, int mode) {
    // Vehicle subversion, mind control and stolen energy share [ebp-0x10]. The production
    // cost for sabotage occupies [ebp-0x1C] at 0x5A05B7 and 0x5A0651.
    int cost;
    int target_vehicle;
    int menu_choice;
    Popup popup;
    int busted_action = 0;
    int ai_action_dispatched = 0;
    int found_monument;
    int dist;
    int region;
    int is_alien = 0;
    int rescue_faction = -1;
    int faction = Vehs[veh_id].faction_id;
    int faction_tgt = base_id >= 0 ? Bases[base_id].faction_id_current
                                   : Vehs[veh_id_tgt].faction_id;
    ProbeTargetFactionID = faction_tgt;
    if (Players[faction].rule_flags & RFLAG_ALIEN) {
        is_alien = 1;
    }
    int pcx_height;
    int pcx_width;
    int has_flag10_tech;
    int flag20_count;
    int flag20_known;
    int tech_id;
    int action;
    int index;
    if (is_ocean(Vehs[veh_id].x, Vehs[veh_id].y)
        && (base_id >= 0 ? !is_ocean(Bases[base_id].x, Bases[base_id].y)
                         : !is_ocean(Vehs[veh_id_tgt].x, Vehs[veh_id_tgt].y))
        && get_triad(veh_id) != TRIAD_SEA
        && !has_abil(Vehs[veh_id].proto_id, ABL_AMPHIBIOUS)) {
        if (faction == ConsoleGlobal.faction_id_ && mode
            && (GameDataStateStorage.fields_.lock_masks_.human_mask_ & faction_bit(faction))
            && (NetDaemonNet.action_mode_ & 1)) {
            index = abil_index(ABL_AMPHIBIOUS);
            parse_say(0, Ability[index].name, -1, -1);
            NetMsgPrimary.pop("PROBEABILAMPHIBIOUS", 5000, 0, 0);
        }
        return 0;
    }
    if ((base_id < 0 && is_ocean(Vehs[veh_id_tgt].x, Vehs[veh_id_tgt].y)
         || base_id >= 0 && is_ocean(Bases[base_id].x, Bases[base_id].y))
        && !is_ocean(Vehs[veh_id].x, Vehs[veh_id].y)
        && !has_abil(Vehs[veh_id].proto_id, ABL_AMPHIBIOUS)) {
        if (faction == ConsoleGlobal.faction_id_ && mode
            && (GameDataStateStorage.fields_.lock_masks_.human_mask_ & faction_bit(faction))
            && (NetDaemonNet.action_mode_ & 1)) {
            index = abil_index(ABL_AMPHIBIOUS);
            parse_say(0, Ability[index].name, -1, -1);
            NetMsgPrimary.pop("PROBEABILAMPHIBIOUS2", 5000, 0, 0);
        }
        return 0;
    }
    ProbeTargetHasHSA = 0;
    ProbeHasAlgoEnhancement = 0;
    if (has_abil(Vehs[veh_id].proto_id, ABL_ALGO_ENHANCEMENT)) {
        ProbeHasAlgoEnhancement = 1;
        if (has_project(SP_HUNTER_SEEKER_ALGO, faction_tgt)) {
            if (!mode
                && (GameDataStateStorage.fields_.lock_masks_.human_mask_ & faction_bit(faction))) {
                return 0;
            }
            if ((NetDaemonNet.action_mode_ & 2) && mode) {
                ProbeTargetHasHSA = 1;
            } else {
                return 1;
            }
        }
    } else if (has_project(SP_HUNTER_SEEKER_ALGO, faction_tgt)) {
        if (!mode && (GameDataStateStorage.fields_.lock_masks_.human_mask_ & faction_bit(faction))) {
            return 0;
        }
        if (!(NetDaemonNet.action_mode_ & 2) || !mode) {
            return 1;
        }
        if (faction == ConsoleGlobal.faction_id_) {
            parse_says(0, get_adjective(faction_tgt), -1, -1);
            NetMsgPrimary.pop("HUNTERSEEKER", "huntsk_sm.pcx");
        } else if (faction_tgt == ConsoleGlobal.faction_id_) {
            parse_says(0, get_adjective(faction), -1, -1);
            NetMsgPrimary.pop("HUNTERSEEKER2", "huntsk_sm.pcx");
        }
        kill(veh_id);
        return 1;
    }

    has_flag10_tech = 0;
    flag20_count = 0;
    flag20_known = 0;
    for (tech_id = 0; tech_id < MaxTechnologyNum; tech_id++) {
        if ((Technology[tech_id].flags & TFLAG_ALLOW_GENE_WARFARE) && has_tech(tech_id, faction)) {
            has_flag10_tech = 1;
        }
        if (Technology[tech_id].flags & TFLAG_INC_GENE_WARFARE_DEFENSE) {
            flag20_count++;
            if (has_tech(tech_id, faction_tgt)) {
                flag20_known++;
            }
        }
    }

    if (base_id >= 0) {
        if (faction == ConsoleGlobal.faction_id_
            && (GameDataStateStorage.fields_.lock_masks_.human_mask_ & faction_bit(faction))
            && (NetDaemonNet.action_mode_ & 1)) {
            parse_says(1, get_adjective(faction_tgt), -1, -1);
            popup.start(PopupStartCaption, "PROBE", -1, 0, 0x40, 0);
            if (!Buffer::get_pcx_dimensions(
                    is_alien ? "al_infil_sm.pcx" : "infil_sm.pcx",
                    &pcx_width, &pcx_height)
                && !popup.sprite_.init(
                    (char *)(is_alien ? "al_infil_sm.pcx" : "infil_sm.pcx"),
                    pcx_width, pcx_height)) {
                popup.caller_sprite_ = &popup.sprite_;
            }
            if (X_text_open(ScriptPopupFile, "PROBEMENU")) {
                return 0;
            }
            text_get();
            if (!has_treaty(faction, faction_tgt, DTREATY_HAVE_INFILTRATOR)) {
                popup.item(TextBufferGetPtr, 0);
            }
            text_get();
            if (Rules.tgl_probe_can_steal_tech) {
                popup.item(TextBufferGetPtr, 1);
            }
            text_get();
            popup.item(TextBufferGetPtr, 2);
            text_get();
            popup.item(TextBufferGetPtr, 3);
            text_get();
            popup.item(TextBufferGetPtr, 4);
            text_get();
            if (has_fac(FAC_HEADQUARTERS, base_id, 0)) {
                popup.item(TextBufferGetPtr, 5);
            }
            text_get();
            if (!has_fac(FAC_HEADQUARTERS, base_id, 0)) {
                popup.item(TextBufferGetPtr, 6);
            }
            text_get();
            if (has_flag10_tech) {
                popup.item(TextBufferGetPtr, 7);
            }
            if (ExpansionEnabled && !IsMultiplayerNet) {
                text_get();
                found_monument = 0;
                if (has_fac(FAC_HEADQUARTERS, base_id, 0)) {
                    // Image reads seven records from 15: the last one,
                    // records_[21], is past the declared 21-record array
                    // (FactionMonuments+0x4A8, inside opaque_tail_prefix_).
                    for (int i = 15; i < 22; i++) {
                        if (FactionMonuments[faction_tgt].records_[i].achieved_) {
                            found_monument = 1;
                        }
                    }
                    if (found_monument) {
                        popup.item(TextBufferGetPtr, 8);
                    }
                }
            }
            action = popup.exec();
            if (action < 0) {
                return 0;
            }
            Vehs[veh_id].probe_action = (unsigned char)action;
        } else {
            if (!(GameDataStateStorage.fields_.lock_masks_.human_mask_ & faction_bit(faction))) {
choose_probe_action:
                action = has_treaty(faction, faction_tgt, DTREATY_VENDETTA | DTREATY_WANT_REVENGE) ? 2 : 0;
                region = region_at(Bases[base_id].x, Bases[base_id].y);
                if (has_treaty(faction, faction_tgt, DTREATY_VENDETTA | DTREATY_WANT_REVENGE)) {
                    if (PlayersData[faction].region_base_plan[region]
                        && Bases[base_id].talent_total == Bases[base_id].drone_total
                        && !rnd(2, "PRAHOBE")
                        && Bases[base_id].population_size > 3) {
                        action = 4;
                    }
                }
                if (has_flag10_tech) {
                    if (Bases[base_id].population_size >= 6
                        && (has_treaty(faction, faction_tgt, DTREATY_ATROCITY_VICTIM)
                            || (GameDataStateStorage.fields_.council_resolution_count_[8]
                                    > GameDataStateStorage.fields_.council_resolution_count_[9]
                                && has_treaty(faction, faction_tgt, DTREATY_WANT_REVENGE)))
                        && PlayersData[faction].region_base_plan[region] == PLAN_DEFENSIVE) {
                        action = 7;
                    }
                    if (Bases[base_id].population_size >= 4
                        && (PlayersData[faction].flags & PFLAG_COMMIT_ATROCIT_WANTONLY)
                        && (!has_treaty(faction, faction_tgt, DTREATY_PACT | DTREATY_TREATY | DTREATY_TRUCE)
                            || has_treaty(faction, faction_tgt, DTREATY_WANT_REVENGE))) {
                        action = 7;
                    }
                }
                int found = 0;
                if (has_treaty(faction, faction_tgt, DTREATY_VENDETTA | DTREATY_WANT_REVENGE)) {
                    for (int i = 0; i < 21; i++) {
                        int x = xrange(Bases[base_id].x + RadiusOffsetX[i]);
                        int y = Bases[base_id].y + RadiusOffsetY[i];
                        if (!on_map(x, y)) continue;
                        if (is_ocean(x, y)) continue;
                        int nearby_vehicle = stack_fix(veh_at(x, y));
                        if (nearby_vehicle < 0 || Vehs[nearby_vehicle].faction_id != faction) {
                            continue;
                        }
                        if (stack_check(nearby_vehicle, 4, faction, -1, -1)) {
                            found = 1;
                            action = 2;
                            break;
                        }
                    }
                }
                if (Rules.tgl_probe_can_steal_tech) {
                    if (!(Bases[base_id].state & BSTATE_RESEARCH_DATA_STOLEN)
                        || morale_veh(veh_id, 1, 0) >= 4
                        || (!action && has_treaty(faction, faction_tgt, DTREATY_HAVE_INFILTRATOR))) {
                        if (!found && PlayersData[faction_tgt].region_base_plan[region] != PLAN_DEFENSIVE) {
                            action = 1;
                        }
                    }
                }
                if (has_flag10_tech
                    && Bases[base_id].population_size >= 4
                    && aah_ooga(faction, faction) == faction_tgt
                    && climactic_battle()
                    && (PlayersData[faction].ai_fight > 0
                        || (!PlayersData[faction].ai_fight
                            && has_treaty(faction, faction_tgt, DTREATY_WANT_REVENGE)))
                    && has_treaty(faction, faction_tgt, 0xC30)) {
                    action = 7;
                }
                if (ai_action_dispatched) {
                    goto confirm_action;
                }
                if (has_fac(FAC_HEADQUARTERS, base_id, 0)) {
                    if (action != 1
                        && PlayersData[faction_tgt].tech_accumulated
                            >= PlayersData[faction_tgt].tech_cost / 2
                        && (has_treaty(faction, faction_tgt, DTREATY_VENDETTA | DTREATY_WANT_REVENGE)
                            || PlayersData[faction_tgt].tech_ranking / 2
                                > PlayersData[faction].tech_ranking / 2 + 4)) {
                        action = 5;
                    }
                    if (ExpansionEnabled && !IsMultiplayerNet) {
                        found_monument = 0;
                        if (has_fac(FAC_HEADQUARTERS, base_id, 0)) {
                            // records_[15 + 6] runs one past the declared array (image does)
                            for (int i = 0; i < 7; i++) {
                                if (FactionMonuments[faction_tgt].records_[i + 15].achieved_
                                    && !has_treaty(faction, i + 1, DTREATY_VENDETTA)) {
                                    found_monument = 1;
                                    if (rescue_faction == -1
                                        || has_treaty(faction, i + 1, DTREATY_PACT)
                                        || (has_treaty(faction, i + 1, DTREATY_TREATY)
                                            && !has_treaty(faction, rescue_faction + 1, DTREATY_PACT))) {
                                        rescue_faction = i + 1;
                                    }
                                }
                            }
                            if (found_monument) {
                                action = 8;
                            }
                        }
                    }
                } else if (has_treaty(faction, faction_tgt, DTREATY_VENDETTA | DTREATY_WANT_REVENGE) != 0
                    && (PlayersData[faction_tgt].diff_level > DLVL_TALENT
                        || !(GameDataStateStorage.fields_.lock_masks_.human_mask_ & faction_bit(faction_tgt)))
                    && PlayersData[faction_tgt].soc_effect_active.values_[SocialEffect::PROBE] < 3) {
                    action = 6;
                }
                ai_action_dispatched = 1;
            } else {
                action = Vehs[veh_id].probe_action & 7;
            }
        }
    } else {
        action = -1;
    }

confirm_action:
    if (!action && (NetDaemonNet.action_mode_ & 2)) {
        if (!has_treaty(faction, faction_tgt, DTREATY_HAVE_INFILTRATOR)) {
            set_treaty(faction, faction_tgt, DTREATY_HAVE_INFILTRATOR, 1);
            if (faction == ConsoleGlobal.faction_id_) {
                report_intel(faction_tgt);
            }
        }
        if (faction_tgt == ConsoleGlobal.faction_id_) {
            parse_says(0, get_title(faction), -1, -1);
            parse_says(1, get_name(faction), -1, -1);
            parse_says(2, get_noun(faction), -1, -1);
            NetMsgPrimary.pop("DETECTINFILTRATE",
                              is_alien ? "al_infil_sm.pcx" : "infil_sm.pcx");
        }
    }
    if (faction == ConsoleGlobal.faction_id_
        && (GameDataStateStorage.fields_.lock_masks_.human_mask_ & faction_bit(faction))
        && (NetDaemonNet.action_mode_ & 1)
        && has_treaty(faction, faction_tgt, DTREATY_PACT | DTREATY_TREATY | DTREATY_TRUCE)
        && (!has_treaty(faction_tgt, faction, DTREATY_PACT)
            || !has_treaty(faction_tgt, faction, DTREATY_HAVE_SURRENDERED))
        && action > 0) {
        parse_says(0, get_title(faction_tgt), -1, -1);
        parse_says(1, get_name(faction_tgt), -1, -1);
        if (!popp(ScriptPopupFile, "RISKEXCUSE", 0,
                  is_alien ? "al_infil_sm.pcx" : "infil_sm.pcx", 0)) {
            return 0;
        }
    }

    // Index into the faction bonuses, then the covert ops defense bonus.
    int bonus;
    int sabotage_id;
    char prod_name[256];
    int diff_modifier = 0;
    if (action == 1) {
        if (Bases[base_id].state & BSTATE_RESEARCH_DATA_STOLEN) {
            diff_modifier = 1;
            if (faction == ConsoleGlobal.faction_id_
                && (GameDataStateStorage.fields_.lock_masks_.human_mask_ & faction_bit(faction))
                && (NetDaemonNet.action_mode_ & 1)) {
                parse_says(0, Bases[base_id].name_string, -1, -1);
                success_rates(1, morale_veh(veh_id, 1, 0), -1, base_id);
                if (!success_rates(2, morale_veh(veh_id, 1, 0), 1, base_id)) {
                    NetMsgPrimary.pop("ADVDECIPHER1", 0);
                    return 0;
                }
                if (!popp(ScriptPopupFile, "ADVDECIPHER", 0,
                          is_alien ? "al_infil_sm.pcx" : "infil_sm.pcx", 0)) {
                    return 0;
                }
            }
        }
        int tech_start;
        if (IsMultiplayerNet
            && (GameDataStateStorage.fields_.lock_masks_.human_mask_ & faction_bit(faction))) {
            random_reseed(GameDataStateStorage.fields_.turn_current_num_ + MapRandSeed + faction);
            tech_start = random(0, MaxTechnologyNum);
            random_reseed(probe_time());
        } else {
            tech_start = rnd(MaxTechnologyNum, "DECIPHER");
        }
        int i;
        for (i = 0; i < MaxTechnologyNum; i++) {
            tech_id = (tech_start + tech_id) % MaxTechnologyNum;
            if (has_tech(tech_id, faction_tgt) && !has_tech(tech_id, faction)) {
                break;
            }
        }
        if (i >= MaxTechnologyNum) {
            tech_id = 9999;
        }
        if (faction == ConsoleGlobal.faction_id_
            && (GameDataStateStorage.fields_.lock_masks_.human_mask_ & faction_bit(faction))) {
            success_rates(1, morale_veh(veh_id, 1, 0), diff_modifier, base_id);
            if (success_rates(2, morale_veh(veh_id, 1, 0), diff_modifier + 1,
                              base_id)) {
                if (!(NetDaemonNet.action_mode_ & 2)) {
                    menu_choice = popp(ScriptPopupFile, "DECIPHER", 0x40,
                                  is_alien ? "al_infil_sm.pcx" : "infil_sm.pcx",
                                  0);
                    if (menu_choice < 0) {
                        return 0;
                    }
                    Vehs[veh_id].probe_action |= menu_choice << PROBE_CHOICE_SHIFT;
                } else {
                    menu_choice = (Vehs[veh_id].probe_action >> PROBE_CHOICE_SHIFT) & 1;
                }
                if (menu_choice == 1) {
                    diff_modifier++;
                    tech_id = -1;
                    goto resolve_mission;
                }
            }
        }
        if (tech_id == 9999 && (PlayersData[faction].flags & PFLAG_MAP_REVEALED)) {
            if (!(GameDataStateStorage.fields_.lock_masks_.human_mask_ & faction_bit(faction))) {
                action = has_treaty(faction, faction_tgt, DTREATY_VENDETTA | DTREATY_WANT_REVENGE)
                    ? 2 : 0;
                goto confirm_action;
            }
            if (faction == ConsoleGlobal.faction_id_
                && (NetDaemonNet.action_mode_ & 2)) {
                NetMsgPrimary.pop("STOLENOTHING", 0);
                return 0;
            }
        }
        goto resolve_mission;
    } else if (action == 3) {
        if (Bases[base_id].state & BSTATE_ENERGY_RESERVES_DRAINED) {
            diff_modifier++;
            if (faction == ConsoleGlobal.faction_id_
                && (GameDataStateStorage.fields_.lock_masks_.human_mask_ & faction_bit(faction))
                && (NetDaemonNet.action_mode_ & 1)) {
                parse_says(0, Bases[base_id].name_string, -1, -1);
                success_rates(1, morale_veh(veh_id, 1, 0), -1, base_id);
                if (!success_rates(2, morale_veh(veh_id, 1, 0), diff_modifier, base_id)) {
                    NetMsgPrimary.pop("ADVENERGY1", 0);
                    return 0;
                }
                if (!popp(ScriptPopupFile, "ADVENERGY", 0,
                          is_alien ? "al_infil_sm.pcx" : "infil_sm.pcx", 0)) {
                    return 0;
                }
            }
        }
    } else if (action == 2) {

    // action == 2 (5a051b)
    int production_cost;
    sabotage_id = SABOTAGE_PRODUCTION;
    prod_name[0] = '\0';
    {
        if (Bases[base_id].queue_production_id[0] >= 0) {
            // Both strcat sources are named (sk r42): the image's argument takes the dying
            // index register without moving the scratch cursor (0x5A054E `lea eax`), so it is
            // a candidate, not a temporary; with both arms on the image's cursor the cost
            // results meet in ecx and VC6 merges the two stores into one at the join (0x5A05B7).
            char *name = VehPrototypes[Bases[base_id].queue_production_id[0]].veh_name;
            strcat(prod_name, name);
            production_cost = VehPrototypes[Bases[base_id].queue_production_id[0]].cost;
        } else {
            LPSTR label = Facility[-Bases[base_id].queue_production_id[0]].name;
            strcat(prod_name, StringTable.get(label));
            production_cost = Facility[-Bases[base_id].queue_production_id[0]].cost;
        }
        int rnd_amount;
        if (IsMultiplayerNet
            && (GameDataStateStorage.fields_.lock_masks_.human_mask_ & faction_bit(faction))) {
            random_reseed(GameDataStateStorage.fields_.turn_current_num_ + MapRandSeed + faction);
            rnd_amount = random(0, morale_veh(veh_id, 1, 0) / 2 + 2);
            random_reseed(probe_time());
        } else {
            rnd_amount = rnd(morale_veh(veh_id, 1, 0) / 2 + 2, "SABCHANCE");
        }
        if (Bases[base_id].minerals_accumulated
                < cost_factor(faction, 1, -1) * production_cost
            || rnd_amount) {
            int ofs = rnd(69, "PROBEFAC");
            for (int i = 1; i < 70; i++) {
                int fac = (i + ofs) % 69 + 1;
                if (fac == 1) {
                    if (stack_check(veh_at(Bases[base_id].x, Bases[base_id].y),
                                    2, 5, -1, -1)) {
                        sabotage_id = SABOTAGE_PLANET_BUSTER;
                        break;
                    }
                } else if ((fac != FAC_PRESSURE_DOME
                            || !is_ocean(Bases[base_id].x, Bases[base_id].y))
                           && has_fac(fac, base_id, 0)) {
                    sabotage_id = fac;
                    break;
                }
            }
            if (!sabotage_id
                && !(GameDataStateStorage.fields_.lock_masks_.human_mask_ & faction_bit(faction))) {
                action = Bases[base_id].population_size > 3 ? 4 : 0;
                goto confirm_action;
            }
        }
    }

    // L_5a074b
    if (GameDataStateStorage.fields_.lock_masks_.human_mask_ & faction_bit(faction)) {
    success_rates(1, morale_veh(veh_id, 1, 0), diff_modifier, base_id);
    {
        if (faction == ConsoleGlobal.faction_id_
            && (GameDataStateStorage.fields_.lock_masks_.human_mask_ & faction_bit(faction))
            && (NetDaemonNet.action_mode_ & 1)) {
            if (success_rates(2, morale_veh(veh_id, 1, 0), diff_modifier + 1, base_id)) {
                menu_choice = popp("ADVVIRUS", is_alien ? "al_infil_sm.pcx" : "infil_sm.pcx", 0);
            } else {
                menu_choice = 0;
            }
            Vehs[veh_id].probe_action |= menu_choice << PROBE_CHOICE_SHIFT;
        } else {
            menu_choice = (Vehs[veh_id].probe_action >> PROBE_CHOICE_SHIFT) & 1;
        }
        if (!menu_choice) {
            goto resolve_mission;
        }
    }
    diff_modifier++;
    if (faction == ConsoleGlobal.faction_id_
        && (GameDataStateStorage.fields_.lock_masks_.human_mask_ & faction_bit(faction))
        && (NetDaemonNet.action_mode_ & 1)) {
        popup.start(PopupStartCaption, "VIRUS", -1, 0, 0, 0);
        if (stack_check(veh_at(Bases[base_id].x, Bases[base_id].y),
                        2, 5, -1, -1)) {
            popup.item(StringTable.get(Labels.strings_ptr[0x404]), SABOTAGE_PLANET_BUSTER);
        }
        for (int fac = 1; fac < 70; fac++) {
            if (fac != 1
                && (fac != FAC_PRESSURE_DOME
                    || !is_ocean(Bases[base_id].x, Bases[base_id].y))
                && has_fac(fac, base_id, 0)) {
                popup.item(StringTable.get(Facility[fac].name), fac);
            }
        }
        StringTemp[0] = '\0';
        says(prod_name);
        space();
        paren_on();
        says(label_get(249));
        paren_off();
        popup.item(StringTemp, 0);
        parse_it(ScriptPopupFile, "ABORTSTRING");
        popup.item(StringTemp, SABOTAGE_ABORT);
        sabotage_id = popup.exec();
        if (sabotage_id < 0) {
            return 0;
        }
        Vehs[veh_id].probe_sabotage_id = (signed char)sabotage_id;
    } else {
        // movsx at 5a0af5: the field is a signed char.
        sabotage_id = Vehs[veh_id].probe_sabotage_id;
    }
    if (sabotage_id == SABOTAGE_ABORT) {
        goto resolve_mission;
    }
    if (has_fac(FAC_HEADQUARTERS, base_id, 0)) {
        if (faction == ConsoleGlobal.faction_id_
            && (GameDataStateStorage.fields_.lock_masks_.human_mask_ & faction_bit(faction))
            && (NetDaemonNet.action_mode_ & 1)) {
            parse_says(0, Bases[base_id].name_string, -1, -1);
            parse_says(1, get_adjective(faction_tgt), -1, -1);
            success_rates(2, morale_veh(veh_id, 1, 0), diff_modifier + 1, base_id);
            if (!popp(ScriptPopupFile, "HQVIRUS", 0,
                      is_alien ? "al_infil_sm.pcx" : "infil_sm.pcx", 0)) {
                return 0;
            }
        }
    } else if (sabotage_id == FAC_PERIMETER_DEFENSE || sabotage_id == FAC_TACHYON_FIELD) {
    if (faction == ConsoleGlobal.faction_id_
        && (GameDataStateStorage.fields_.lock_masks_.human_mask_ & faction_bit(faction))
        && (NetDaemonNet.action_mode_ & 1)) {
        parse_says(0, Bases[base_id].name_string, -1, -1);
        parse_say(1, Facility[sabotage_id].name, -1, -1);
        success_rates(2, morale_veh(veh_id, 1, 0), diff_modifier + 1, base_id);
        if (!popp(ScriptPopupFile, "MILVIRUS", 0,
                  is_alien ? "al_infil_sm.pcx" : "infil_sm.pcx", 0)) {
            return 0;
        }
    }
    } else {
        goto resolve_mission;
    }
    // ---- 5a0d96: last statement of the human player arm of action 2
    diff_modifier++;
    } else {
    if (morale_veh(veh_id, 1, 0) >= 5) {
        if (stack_check(veh_at(Bases[base_id].x, Bases[base_id].y), 2, 5, -1, -1)) {
            sabotage_id = SABOTAGE_PLANET_BUSTER;
            diff_modifier++;
        } else if (has_fac(FAC_TACHYON_FIELD, base_id, 0)) {
            sabotage_id = FAC_TACHYON_FIELD;
            diff_modifier++;
        } else if (has_fac(FAC_PERIMETER_DEFENSE, base_id, 0)) {
            sabotage_id = FAC_PERIMETER_DEFENSE;
            diff_modifier++;
        } else if (has_fac(FAC_CHILDREN_CRECHE, base_id, 0)) {
            sabotage_id = FAC_CHILDREN_CRECHE;
            diff_modifier++;
        } else if (has_fac(FAC_COMMAND_CENTER, base_id, 0)) {
            sabotage_id = FAC_COMMAND_CENTER;
            diff_modifier++;
        }
    }
    }
    // ---- 5a0ee6: else of `action == 2`
    } else if (action == 5) {
        diff_modifier++;
        if (!success_rates(1, morale_veh(veh_id, 1, 0), diff_modifier, base_id)) {
            if (faction == ConsoleGlobal.faction_id_
                && (GameDataStateStorage.fields_.lock_masks_.human_mask_ & faction_bit(faction))
                && (NetDaemonNet.action_mode_ & 1)) {
                NetMsgPrimary.pop("NOASSASSIN", NULL);
            }
            return 0;
        }
        if (faction == ConsoleGlobal.faction_id_
            && (GameDataStateStorage.fields_.lock_masks_.human_mask_ & faction_bit(faction))
            && (NetDaemonNet.action_mode_ & 1)
            && !popp(ScriptPopupFile, "ASSASSIN", 0,
                     is_alien ? "al_infil_sm.pcx" : "infil_sm.pcx", NULL)) {
            return 0;
        }
    } else if (action == 8) {
        diff_modifier++;
        if (!success_rates(1, morale_veh(veh_id, 1, 0), diff_modifier, base_id)) {
            if (faction == ConsoleGlobal.faction_id_
                && (GameDataStateStorage.fields_.lock_masks_.human_mask_ & faction_bit(faction))) {
                NetMsgPrimary.pop("NOFREEWILLY", NULL);
            }
            return 0;
        }
        if (faction == ConsoleGlobal.faction_id_
            && (GameDataStateStorage.fields_.lock_masks_.human_mask_ & faction_bit(faction))
            && (NetDaemonNet.action_mode_ & 1)
            && !popp(ScriptPopupFile, "FREEWILLY", 0,
                     is_alien ? "al_infil_sm.pcx" : "infil_sm.pcx", NULL)) {
            return 0;
        }
    } else if (action == -1) {
        // 5a1252: target is a vehicle stack
        if (stack_check(veh_id_tgt, 1, -1, -1, -1) > 1) {
            return 0;
        }
        if (Chassis[VehPrototypes[Vehs[veh_id_tgt].proto_id].chassis_id].triad == TRIAD_AIR
            && !has_abil(Vehs[veh_id].proto_id, ABL_AIR_SUPERIORITY)) {
            if (faction == ConsoleGlobal.faction_id_ && mode
                && (GameDataStateStorage.fields_.lock_masks_.human_mask_ & faction_bit(faction))
                && (NetDaemonNet.action_mode_ & 1)) {
                int air_ability = abil_index(ABL_AIR_SUPERIORITY);
                parse_say(0, Ability[air_ability].name, -1, -1);
                NetMsgPrimary.pop("PROBEABILSUPERIORITY", 5000, 0, NULL);
            }
            return 0;
        }
        if (!faction_tgt
            || (Vehs[veh_id_tgt].proto_id < 0x40
                && (Weapon[VehPrototypes[Vehs[veh_id_tgt].proto_id].weapon_id].offense_rating < 0
                    || Vehs[veh_id_tgt].proto_id == BSC_SPORE_LAUNCHER))) {
            // 5a201d
            if (faction == ConsoleGlobal.faction_id_ && mode
                && (GameDataStateStorage.fields_.lock_masks_.human_mask_ & faction_bit(faction))
                && (NetDaemonNet.action_mode_ & 1)) {
                NetMsgPrimary.pop("ALIENPROBE", NULL);
            }
            return 0;
        } else {
            // 5a1460..5a16f4: inlined vulnerable() (x/y param temps in
            // [ebp-0x34]/[ebp-0x60]; has_fac and 2-arg vector_dist stay calls)
            // The image keeps dist then cost in esi through the switch. The bonus
            // loop writes cost back at 0x5A1742 before the later plan discount.
            dist = vulnerable(faction_tgt, Vehs[veh_id_tgt].x, Vehs[veh_id_tgt].y);
            if (Vehs[veh_id_tgt].home_base_id >= 0
                && has_fac(FAC_PUNISHMENT_SPHERE, Vehs[veh_id_tgt].home_base_id, 0)) {
                dist /= 2;
            }
            // The function-scope cost, not a block local: a shadowing local leaves the
            // image's block and jump counts 3 short (1048/153 against 1051/156).
            cost = (PlayersData[faction_tgt].energy_reserves + 800) / (dist + 2)
                * VehPrototypes[Vehs[veh_id_tgt].proto_id].cost;
            const BOOL human = (GameDataStateStorage.fields_.lock_masks_.human_mask_ & faction_bit(faction));
            if (!human
                && (GameDataStateStorage.fields_.lock_masks_.human_mask_ & faction_bit(faction_tgt))
                && PlayersData[faction_tgt].diff_level > DLVL_LIBRARIAN) {
                cost = cost * 3 / PlayersData[faction_tgt].diff_level;
            }
            if (Players[faction_tgt].rule_flags & RFLAG_MINDCONTROL) {
                if (faction == ConsoleGlobal.faction_id_ && human && mode
                    && (NetDaemonNet.action_mode_ & 1)) {
                    parse_says(0, Players[faction_tgt].adj_name_faction, -1, -1);
                    NetMsgPrimary.pop("MINDIMMUNITY2", NULL);
                }
                return 0;
            }
            for (bonus = 0; bonus < Players[faction].faction_bonus_count; bonus++) {
                if (Players[faction].faction_bonus_id[bonus] == RULE_PROBECOST) {
                    // The bonus value is read in place: the image folds it into the multiply
                    // at 0x5A1720 (`imul esi,dword ptr [ecx]`).
                    cost = cost * Players[faction].faction_bonus_val1[bonus] / 100;
                }
            }
            if (has_project(SP_NETHACK_TERMINUS, faction)) {
                cost = cost * 3 / 4;
            }
            // 5a1795: byte table at 0x5A5850, selector + 6
            switch (PlayersData[faction_tgt].soc_effect_active.values_[SocialEffect::PROBE]) {
            case -6:
            case -5:
            case -4:
            case -3:
            case -2:
                cost /= 2;
                break;
            case -1:
                cost -= cost / 4; // image: neg + add shared with case 1 (UNRESOLVED 1)
                break;
            case 1:
                cost += cost / 2;
                break;
            case 2:
                cost *= 2;
                break;
            case 3:
            case 4:
            case 5:
            case 6:
            case 7:
            case 8:
            case 9:
                if (faction == ConsoleGlobal.faction_id_ && human && mode
                    && (NetDaemonNet.action_mode_ & 1)) {
                    parse_says(0, Players[faction_tgt].adj_name_faction, -1, -1);
                    NetMsgPrimary.pop("IMMUNITY", NULL);
                }
                return 0;
            }
            if (has_abil(Vehs[veh_id_tgt].proto_id, ABL_POLY_ENCRYPTION)) {
                cost *= 2;
            }
            if (VehPrototypes[Vehs[veh_id_tgt].proto_id].plan != PLAN_COLONIZATION
                && VehPrototypes[Vehs[veh_id_tgt].proto_id].plan != PLAN_TERRAFORMING) {
                cost /= 2;
            }
            parse_says(0, VehPrototypes[Vehs[veh_id_tgt].proto_id].veh_name, -1, -1);
            if (!(GameDataStateStorage.fields_.lock_masks_.human_mask_ & faction_bit(faction))
                || (Vehs[veh_id].state & VSTATE_AUTOMATED)) {
                int score = (PlayersData[faction].ai_power - PlayersData[faction].ai_wealth + 2)
                    * cost * 4;
                if (GameDataStateStorage.fields_.lock_masks_.human_mask_ & faction_bit(faction_tgt)) {
                    score /= 2;
                }
                int weap = weap_strat(VehPrototypes[Vehs[veh_id_tgt].proto_id].weapon_id, faction);
                int arm = arm_strat(VehPrototypes[Vehs[veh_id_tgt].proto_id].armor_id, faction);
                int speed = Chassis[VehPrototypes[Vehs[veh_id_tgt].proto_id].chassis_id].speed;
                region = region_at(Vehs[veh_id_tgt].x, Vehs[veh_id_tgt].y);
                if (PlayersData[faction].region_total_bases[region]) {
                    if (PlayersData[faction_tgt].region_force_rating[region]
                        > PlayersData[faction].region_force_rating[region] / 2
                            + PlayersData[faction].region_total_combat_vehs[region]) {
                        score /= 2;
                    }
                }
                if (PlayersData[faction].region_force_rating[region]
                    > PlayersData[faction_tgt].region_total_combat_vehs[region]) {
                    score *= 2;
                }
                if (weap > PlayersData[faction].best_weapon_value) {
                    score /= 2;
                }
                if (arm > PlayersData[faction].best_armor_value) {
                    score /= 2;
                }
                if (speed > PlayersData[faction].best_land_speed) {
                    score = score * 2 / 3;
                }
                if (has_treaty(faction, faction_tgt, DTREATY_TREATY)) {
                    score *= 2;
                }
                if (!has_treaty(faction, faction_tgt, DTREATY_WANT_REVENGE)
                    && !(GameDataStateStorage.fields_.game_state_ & 0x200)
                    && !at_climax(faction)
                    && has_treaty(faction, faction_tgt, DTREATY_UNK_1000000)
                    && has_treaty(faction, faction_tgt, DTREATY_TREATY | DTREATY_TRUCE)) {
                    int territory = whose_territory(faction, Vehs[veh_id_tgt].x, Vehs[veh_id_tgt].y, NULL, 0);
                    if (territory != faction) {
                        return 0;
                    }
                }
                if (weap < PlayersData[faction].best_weapon_value
                    && arm < PlayersData[faction].best_armor_value) {
                    score *= 2;
                }
                if (weap > PlayersData[faction].best_weapon_value) {
                    score /= 2;
                }
                Map *tile = map_loc(Vehs[veh_id_tgt].x, Vehs[veh_id_tgt].y);
                if ((map_loc(Vehs[veh_id_tgt].x, Vehs[veh_id_tgt].y)->val3 & ~0x3F) >= TERRAIN_BIT_ROCKY
                    || ((tile->bit & BIT_FUNGUS) && (tile->climate & ~0x1F) >= ALT_BIT_OCEAN_SHELF)
                    || (tile->bit & BIT_BUNKER)) {
                    score /= 2;
                }
                if (VehPrototypes[Vehs[veh_id_tgt].proto_id].plan <= PLAN_COMBAT) {
                    score /= 2;
                }
                if (VehPrototypes[Vehs[veh_id_tgt].proto_id].plan >= PLAN_DEFENSIVE) {
                    score *= 3;
                }
                if (PlayersData[faction].energy_reserves < score) {
                    return 0;
                }
                if (PlayersData[faction].energy_reserves < cost) {
                    return 0;
                }
            }
            if (!mode) {
                return 1; // 5a1da9 falls into the 5a1e28 epilogue
            }
            if (GameDataStateStorage.fields_.lock_masks_.human_mask_ & faction_bit(faction)) {
                if (faction == ConsoleGlobal.faction_id_
                    && (NetDaemonNet.action_mode_ & 1)) {
                    parse_num(0, cost);
                    parse_num(1, PlayersData[faction].energy_reserves);
                    success_rates(1, morale_veh(veh_id, 1, 0), 0, -1);
                    success_rates(2, morale_veh(veh_id, 1, 0), 1, -1);
                    popup.start(PopupStartCaption, "SUBVERT", -1, 0, 0, 0);
                    if (PlayersData[faction].energy_reserves >= cost) {
                        popup.start(PopupStartCaption, "SUBVERTMENU", -1, 0, 0x80);
                    }
                    menu_choice = popup.exec();
                    if (!menu_choice) {
                        return 0;
                    }
                    Vehs[veh_id].probe_action |= (menu_choice - 1u) << PROBE_CHOICE_SHIFT;
                } else {
                    menu_choice = (Vehs[veh_id].probe_action & 8) ? 2 : 1;
                }
                diff_modifier = menu_choice - 1;
            }
            if (NetDaemonNet.action_mode_ & 2) {
                PlayersData[faction].energy_reserves -= cost;
                if (faction == ConsoleGlobal.faction_id_) {
                    ConsoleGlobal.update_data(0); // image cross-jumps to 5a2dc1
                }
            }
        }
    } else if (action == 6) {
        int probe;
        int mind_control_level;
        int human_mask;
        cost = mind_control(base_id, faction, 0);
        if (cost < 0) {
            if (!(GameDataStateStorage.fields_.lock_masks_.human_mask_ & faction_bit(faction))) {
                action = 1;
                goto confirm_action;
            }
            return 0;
        }
        if (Players[faction_tgt].rule_flags & RFLAG_MINDCONTROL) {
            if (!(GameDataStateStorage.fields_.lock_masks_.human_mask_ & faction_bit(faction))) {
                goto choose_probe_action; // image: 5a2574
            }
            if (faction == ConsoleGlobal.faction_id_
                && (NetDaemonNet.action_mode_ & 1)) {
                parse_says(0, Players[faction_tgt].adj_name_faction, -1, -1);
                NetMsgPrimary.pop("MINDIMMUNITY", NULL);
            }
            return 0;
        }
        for (index = 0; Players[faction].faction_bonus_count > index; index++) {
            if (Players[faction].faction_bonus_id[index] == RULE_PROBECOST) {
                cost = cost * Players[faction].faction_bonus_val1[index] / 100;
            }
        }
        if (has_project(SP_NETHACK_TERMINUS, faction)) {
            cost = cost * 3 / 4;
        }
        probe = PlayersData[faction_tgt].soc_effect_active.values_[SocialEffect::PROBE];
        if (has_fac(FAC_GENEJACK_FACTORY, base_id, 0)) {
            probe--;
        }
        if (has_fac(FAC_COVERT_OPS_CENTER, base_id, 0)) {
            probe += 2;
        }
        // 5a23a7: jump table at 0x5A5860, selector + 2
        switch (probe) {
        case -2:
            cost /= 2;
            break;
        case -1:
            cost -= cost / 4; // image: neg + add shared with case 1 (UNRESOLVED 1)
            break;
        case 1:
            cost += cost / 2;
            break;
        case 2:
            cost *= 2;
            break;
        case 3:
            if (!(GameDataStateStorage.fields_.lock_masks_.human_mask_ & faction_bit(faction))) {
                action = 1;
                goto confirm_action;
            }
            if (faction == ConsoleGlobal.faction_id_
                && (NetDaemonNet.action_mode_ & 1)) {
                parse_says(0, Players[faction_tgt].adj_name_faction, -1, -1);
                NetMsgPrimary.pop("IMMUNITY", NULL);
            }
            return 0;
        }
        human_mask = GameDataStateStorage.fields_.lock_masks_.human_mask_;
        if (!(human_mask & (1 << faction))) {
            if (human_mask & (1 << faction_tgt)) {
                if (PlayersData[faction].energy_reserves
                    < cost + range(PlayersData[faction].energy_reserves / 10, 0, 50) + 2) {
                    goto choose_probe_action; // image: 5a2574
                }
            } else if (PlayersData[faction].energy_reserves
                       < (PlayersData[faction].ai_power - PlayersData[faction].ai_wealth + 3)
                           * cost * 2 / 3) {
                goto choose_probe_action;

            }
        }

    // ---- 5a2ab0: thought control ----
    if (GameDataStateStorage.fields_.lock_masks_.human_mask_ & faction_bit(faction)) {
        if (faction == ConsoleGlobal.faction_id_
            && (NetDaemonNet.action_mode_ & 1)) {
            parse_says(0, Bases[base_id].name_string, -1, -1);
            parse_num(0, cost);
            parse_num(1, PlayersData[faction].energy_reserves);
            success_rates(1, morale_veh(veh_id, 1, 0), 0, -1);
            success_rates(2, morale_veh(veh_id, 1, 0), 1, -1);
            if (PlayersData[faction].energy_reserves < cost) {
                wave_it(9);
                NetMsgPrimary.pop("THOUGHTCONTROL", NULL);
                return 0;
            }
            wave_it(0x20);
            popup.start(PopupStartCaption, "THOUGHTCONTROL", -1, 0, 0);
            popup.start(PopupStartCaption, "THOUGHTMENU", -1, 0, 0x80);
            mind_control_level = popup.exec();
            if (mind_control_level <= 0) {
                return 0;
            }
            Vehs[veh_id].probe_action |= (mind_control_level - 1) << PROBE_CHOICE_SHIFT;
        } else {
            mind_control_level = (Vehs[veh_id].probe_action & 8) ? 2 : 1;
        }
        if (mind_control_level > 1) {
            diff_modifier = 1;
        }
    }
    if (NetDaemonNet.action_mode_ & 2) {
        PlayersData[faction].energy_reserves -= cost;
        PlayersData[faction].mind_control_total += 4;
        PlayersData[faction_tgt].diplo_mind_control[faction] += 4;
        if (faction == ConsoleGlobal.faction_id_) {
            ConsoleGlobal.update_data(0);
        }
    }

    }

    // ---- 5a2dcd: shared resolution ----
resolve_mission:
    int home_base_id;
    int framed_faction = 0;
    if ((action < 6 && action > 0) || action == 8) {
        if (!(GameDataStateStorage.fields_.lock_masks_.human_mask_ & faction_bit(faction))) {
            if (morale_veh(veh_id, 1, 0) >= 5 && !diff_modifier
                && !(GameDataStateStorage.fields_.lock_masks_.human_mask_ & faction_bit(faction_tgt))) {
                for (framed_faction = 1; framed_faction < MaxPlayerNum; framed_faction++) {
                    if (framed_faction == faction) {
                        continue;
                    }
                    if (framed_faction != faction_tgt
                        && (GameDataStateStorage.fields_.lock_masks_.human_mask_ & faction_bit(framed_faction))
                        && is_alive(framed_faction)
                        && framed_faction == GameDataStateStorage.fields_.top_human_faction_
                        && !has_treaty(faction_tgt, framed_faction, DTREATY_VENDETTA)
                        && has_treaty(faction_tgt, framed_faction, DTREATY_COMMLINK)) {
                        break;
                    }
                }
                // natural loop exit goes straight to framed_faction = 0 (5a2e97);
                // the break path tests < 8 then shares the tail at 5a30f6
                if (framed_faction >= MaxPlayerNum) {
                    framed_faction = 0;
                }
            }
        } else if (!(GameDataStateStorage.fields_.lock_masks_.human_mask_ & faction_bit(faction_tgt))) {
            if (faction == ConsoleGlobal.faction_id_
                && (NetDaemonNet.action_mode_ & 1)) {
                popup.start(PopupStartCaption, "FRAME", -1, 0, 0);
                success_rates(2, morale_veh(veh_id, 1, 0), diff_modifier, base_id);
                if (success_rates(3, morale_veh(veh_id, 1, 0), diff_modifier + 1, base_id)
                    && !X_text_open(ScriptPopupFile, "FRAMEMENU")) {
                    text_get();
                    parse_string(TextBufferGetPtr, StringTemp);
                    popup.item(StringTemp, 0);
                    text_get();
                    int candidate_count = 0;
                    for (int i = 1; i < MaxPlayerNum; i++) {
                        if (i == faction || i == faction_tgt) {
                            continue;
                        }
                        if (has_treaty(faction, i, DTREATY_COMMLINK)
                            && (GameDataStateStorage.fields_.lock_masks_.alive_mask_ & (1u << i))) {
                            candidate_count++;
                            parse_says(0, get_title(i), -1, -1);
                            parse_says(1, get_name(i), -1, -1);
                            clear();
                            parse_string(TextBufferGetPtr, StringTemp);
                            popup.item(StringTemp, i);
                        }
                    }
                    if (candidate_count) {
                        framed_faction = popup.exec();
                    } else {
                        framed_faction = 0;
                    }
                }
                Vehs[veh_id].probe_action |= framed_faction << 5;
            } else {
                framed_faction = Vehs[veh_id].probe_action >> 5;
            }
        }
        if (framed_faction) {
            diff_modifier++;
        }
    }
    if (!(NetDaemonNet.action_mode_ & 2)) {
        return 1;
    }
    {
        int veh_morale;
        if ((action + 1) != 0) {
            bonus = has_fac(FAC_COVERT_OPS_CENTER, base_id, 0) ? 2 : 0;
        } else {
            bonus = 0;
        }
        if (morale_veh(veh_id, 1, 0) < 1) {
            veh_morale = 1;
        } else {
            veh_morale = morale_veh(veh_id, 1, 0);
        }
        if ((int)rnd(veh_morale / 2
                - range(PlayersData[faction_tgt].soc_effect_active.values_[SocialEffect::PROBE]
                        + bonus, -2, 0) + 1, "PROBEBUST") < diff_modifier) {
            if (!ProbeHasAlgoEnhancement || ProbeTargetHasHSA || (probe_time() & 1)) {
                framed_faction = -framed_faction;
                if (faction == ConsoleGlobal.faction_id_) {
                    if (Players[faction].rule_flags & RFLAG_ALIEN) {
                        NetMsgPrimary.pop("BUSTED", "al_cap_sm.pcx");
                    } else {
                        NetMsgPrimary.pop("BUSTED", "capture_sm.pcx");
                    }
                }
                if (faction_tgt == ConsoleGlobal.faction_id_) {
                    busted_action = action;
                }
                kill(veh_id);
                goto finish_mission;
            }
        } else if (ProbeTargetHasHSA && (probe_time() & 1)) {
            framed_faction = -framed_faction;
            if (faction == ConsoleGlobal.faction_id_) {
                if (Players[faction].rule_flags & RFLAG_ALIEN) {
                    NetMsgPrimary.pop("BUSTED", "al_cap_sm.pcx");
                } else {
                    NetMsgPrimary.pop("BUSTED", "capture_sm.pcx");
                }
            }
            if (faction_tgt == ConsoleGlobal.faction_id_) {
                busted_action = action;
            }
            kill(veh_id);
            goto finish_mission;
        }
    }

    // ---- 5a329d: action dispatch (chunk D supplies the final -1 arm) ----
    // Independent `if (action == N)` statements, not an else-if chain: the
    // Mac tests each value after the previous arm (an arm's exit branches to
    // the next test), and VC6 threads the decided tests into the image's
    // per-arm `jmp` exits (each NetMsg::pop tail keeps its own copy).
    if (action == 1) {
        PlayersData[faction_tgt].stolen_data_count[faction]++;
        if (tech_id < 0) {
            steal_tech(faction, faction_tgt, 1);
        } else {
            if (faction == ConsoleGlobal.faction_id_ || faction_tgt == ConsoleGlobal.faction_id_) {
                parse_says(0, get_adjective(faction_tgt), -1, -1);
                parse_says(2, get_adjective(faction), -1, -1);
                clear();
                if (tech_id == 9999) {
                    says("STOLEMAP");
                } else {
                    say_tech(tech_id, 0);
                    parse_says(1, StringTemp, -1, -1);
                    clear();
                    says("DECIPHERED");
                }
                says(faction == ConsoleGlobal.faction_id_ ? "0" : "1");
                NetMsgPrimary.pop(StringTemp, is_alien ? "al_infil_sm.pcx" : "infil_sm.pcx");
            }
            tech_achieved(faction, tech_id, faction_tgt, 0);
        }
        Bases[base_id].state |= BSTATE_RESEARCH_DATA_STOLEN;
    }
    if (action == 2) {
        if (sabotage_id == SABOTAGE_ABORT) {
            NetMsgPrimary.pop("VIRUSABORT", NULL);
            return 1;
        }
        clear();
        if (sabotage_id == SABOTAGE_PRODUCTION) {
            Bases[base_id].minerals_accumulated_2 = 0;
            Bases[base_id].minerals_accumulated = 0;
            parse_says(0, prod_name, -1, -1);
            says("PRODVIRUS");
            parse_says(1, Bases[base_id].name_string, -1, -1);
            parse_says(2, get_adjective(faction), -1, -1);
            says(faction == ConsoleGlobal.faction_id_ ? "0" : "1");
            if (faction == ConsoleGlobal.faction_id_ || faction_tgt == ConsoleGlobal.faction_id_) {
                NetMsgPrimary.pop(StringTemp, is_alien ? "al_infil_sm.pcx" : "infil_sm.pcx");
            }
        } else if (sabotage_id == SABOTAGE_PLANET_BUSTER) {
            target_vehicle = veh_at(Bases[base_id].x, Bases[base_id].y);
            if (target_vehicle >= 0) {
                while (target_vehicle >= 0) {
                    if (VehPrototypes[Vehs[target_vehicle].proto_id].plan == PLAN_PLANET_BUSTER) {
                        if (Vehs[target_vehicle].faction_id == ConsoleGlobal.faction_id_) {
                            parse_says(0, VehPrototypes[Vehs[target_vehicle].proto_id].veh_name, -1, -1);
                            parse_says(1, get_adjective(faction), -1, -1);
                            NetMsgPrimary.pop("BUSTMYPLANET",
                                              is_alien ? "al_infil_sm.pcx" : "infil_sm.pcx");
                        } else if (faction == ConsoleGlobal.faction_id_) {
                            parse_says(0, VehPrototypes[Vehs[target_vehicle].proto_id].veh_name, -1, -1);
                            parse_says(2, get_adjective(Vehs[target_vehicle].faction_id), -1, -1);
                            NetMsgPrimary.pop("BUSTYOURPLANET",
                                              is_alien ? "al_infil_sm.pcx" : "infil_sm.pcx");
                        }
                        kill(target_vehicle);
                        if (veh_id > target_vehicle) {
                            veh_id--;
                        }
                        break;
                    }
                    target_vehicle = veh_down(target_vehicle);
                }
            } else {
                return 1;
            }
        } else {
            set_fac(sabotage_id, base_id, 0);
            parse_say(0, Facility[sabotage_id].name, -1, -1);
            says("FACVIRUS");
            parse_says(1, Bases[base_id].name_string, -1, -1);
            parse_says(2, get_adjective(faction), -1, -1);
            says(faction == ConsoleGlobal.faction_id_ ? "0" : "1");
            if (faction == ConsoleGlobal.faction_id_ || faction_tgt == ConsoleGlobal.faction_id_) {
                NetMsgPrimary.pop(StringTemp, is_alien ? "al_infil_sm.pcx" : "infil_sm.pcx");
            }
        }
        TutWinBaseWindow.check_base(base_id);
        draw_tile(Bases[base_id].x, Bases[base_id].y, 2);
    }
    if (action == 3) {
        cost = steal_energy(base_id);
        int morale = morale_veh(veh_id, 1, 0) * cost / 6;
        // Two statements: the image calls rnd before pushing range's other arguments (one add esp, 0x24).
        cost = morale + (int)rnd(cost - morale, "PROBEENERGY") / 2;
        cost = range(cost, 0, PlayersData[faction_tgt].energy_reserves);
        if (cost == 1) {
            cost = 0;
        }
        PlayersData[faction_tgt].energy_reserves -= cost;
        PlayersData[faction].energy_reserves += cost;
        if (faction == ConsoleGlobal.faction_id_) {
            ConsoleGlobal.update_data(0);
            parse_num(0, cost);
            parse_says(0, Bases[base_id].name_string, -1, -1);
            parse_says(2, get_adjective(faction_tgt), -1, -1);
            NetMsgPrimary.pop(cost ? "GOTENERGY" : "GOTNOENERGY",
                              is_alien ? "al_infil_sm.pcx" : "infil_sm.pcx");
        } else if (faction_tgt == ConsoleGlobal.faction_id_) {
            ConsoleGlobal.update_data(0);
            parse_num(0, cost);
            parse_says(0, Bases[base_id].name_string, -1, -1);
            parse_says(2, get_adjective(faction), -1, -1);
            NetMsgPrimary.pop(cost ? "TOOKENERGY" : "TOOKNOENERGY",
                              is_alien ? "al_infil_sm.pcx" : "infil_sm.pcx");
        }
    }
    if (action == 4) {
        // image: max(assim, pop*10/4) computed first (pushed as the 3rd arg)
        int limit = Bases[base_id].population_size * 10 / 4;
        if (Bases[base_id].assimilation_turns_left > limit) {
            limit = Bases[base_id].assimilation_turns_left;
        }
        Bases[base_id].assimilation_turns_left =
            range(Bases[base_id].assimilation_turns_left + 10, 0, limit);
        set_base(base_id);
        base_compute(1);
        parse_says(0, Bases[base_id].name_string, -1, -1);
        if (BaseCurrent->drone_total > BaseCurrent->talent_total) {
            BaseCurrent->state |= BSTATE_DRONE_RIOTS_ACTIVE;
            draw_tile(Bases[base_id].x, Bases[base_id].y, 2);
            if (Players[faction].rule_flags & RFLAG_ALIEN) {
                if (faction == ConsoleGlobal.faction_id_ || faction_tgt == ConsoleGlobal.faction_id_) {
                    NetMsgPrimary.pop("DRONEINCITE0", "ALdrone_sm.pcx");
                }
            } else {
                if (faction == ConsoleGlobal.faction_id_ || faction_tgt == ConsoleGlobal.faction_id_) {
                    NetMsgPrimary.pop("DRONEINCITE0", "drone_sm.pcx");
                }
            }
        } else {
            if (Players[faction].rule_flags & RFLAG_ALIEN) {
                if (faction == ConsoleGlobal.faction_id_ || faction_tgt == ConsoleGlobal.faction_id_) {
                    NetMsgPrimary.pop("DRONEINCITE1", "ALdrone_sm.pcx");
                }
            } else {
                if (faction == ConsoleGlobal.faction_id_ || faction_tgt == ConsoleGlobal.faction_id_) {
                    NetMsgPrimary.pop("DRONEINCITE1", "drone_sm.pcx");
                }
            }
        }
    }
    if (action == 5) {
        int stolen = rnd(PlayersData[faction_tgt].tech_accumulated, "PROBEASSASSIN");
        PlayersData[faction_tgt].tech_accumulated -= stolen;
        if (faction == ConsoleGlobal.faction_id_ || faction_tgt == ConsoleGlobal.faction_id_) {
            parse_num(0, stolen);
            parse_says(0, Bases[base_id].name_string, -1, -1);
            parse_says(1, get_adjective(faction_tgt), -1, -1);
            NetMsgPrimary.pop("ASSASSINATED", is_alien ? "al_infil_sm.pcx" : "infil_sm.pcx");
        }
    }
    if (action == 8) {
        if ((GameDataStateStorage.fields_.lock_masks_.human_mask_ & (1u << faction)) && faction == ConsoleGlobal.faction_id_) {
            parse_says(1, get_adjective(faction_tgt), -1, -1);
            popup.start("FREEWHO", 0x40);
            if (!Buffer::get_pcx_dimensions(is_alien ? "al_infil_sm.pcx" : "infil_sm.pcx",
                                            &pcx_width, &pcx_height)
                && !popup.sprite_.init(
                       is_alien ? (char *)"al_infil_sm.pcx" : (char *)"infil_sm.pcx",
                       pcx_width, pcx_height)) {
                popup.caller_sprite_ = &popup.sprite_;
            }
            for (int k = 15; k < 21; k++) {
                if (FactionMonuments[faction_tgt].records_[k].achieved_) {
                    clear();
                    says(get_title(FactionMonuments[faction_tgt].records_[k].word_8_));
                    space();
                    says(get_name(FactionMonuments[faction_tgt].records_[k].word_8_));
                    space();
                    say_label(180);
                    space();
                    says(get_noun(FactionMonuments[faction_tgt].records_[k].word_8_));
                    popup.item(StringTemp, FactionMonuments[faction_tgt].records_[k].word_8_);
                }
            }
            rescue_faction = popup.exec();
            if (rescue_faction < 0) {
                return 0;
            }
        }
        // The image tests the -1 sentinel as `rescue_faction + 1` (lea/test at
        // 0x005A3C53), the spelling mon_killed_faction uses for the same
        // monument-record sentinel (0x00477A99, 0x00477AAC).
        if (rescue_faction + 1 != 0) {
            home_base_id = Vehs[veh_id].home_base_id;
            if (home_base_id < 0) {
                veh_kill(veh_id);
            }
            GameDataStateStorage.fields_.lock_masks_.alive_mask_ |= (unsigned char)(1 << rescue_faction);
            setup_player(rescue_faction, faction_tgt, 1);
            PlayersData[faction_tgt].extension_words_[PD_FACTIONS_ELIMINATED]--;
            for (int k = 15; k < 21; k++) {
                if (FactionMonuments[faction_tgt].records_[k].achieved_
                    && FactionMonuments[faction_tgt].records_[k].word_8_ == rescue_faction) {
                    FactionMonuments[faction_tgt].records_[k].achieved_ = 0;
                }
            }
            if (faction == ConsoleGlobal.faction_id_ || faction_tgt == ConsoleGlobal.faction_id_) {
                parse_says(0, get_title(rescue_faction), -1, -1);
                parse_says(1, get_name(rescue_faction), -1, -1);
                parse_says(2, get_noun(rescue_faction), -1, -1);
                NetMsgPrimary.pop("WILLYFREE", "fac_escape_sm.pcx");
            }
            if (!(GameDataStateStorage.fields_.game_rules_ & RULES_SCN_NO_TECH_TRADING)) {
                for (tech_id = 0; tech_id < MaxTechnologyNum; tech_id++) {
                    if (has_tech(tech_id, rescue_faction) && !has_tech(tech_id, faction)) {
                        net_tech(faction, tech_id, rescue_faction, 0);
                    }
                }
            }
            ConsoleInfoWin.redraw_phase_ = 0;
            ConsoleGlobal.update_data(0);
            PlayersData[faction].diplo_friction[rescue_faction] = 0;
            net_treaty_off(rescue_faction, faction, DTREATY_WANT_REVENGE, 1);
            net_treaty_on(faction, rescue_faction, 0x0800000A, 0);
            net_set_treaty(rescue_faction, faction, DTREATY_HAVE_SURRENDERED, 1, 0);
            net_treaty_on(rescue_faction, faction, 0x01000001, 0);
            PlayersData[rescue_faction].diplo_patience[faction] = 0;
            PlayersData[faction].diplo_spoke[rescue_faction] = 0;
            diplomacy_check(faction, rescue_faction, 0);
            PlayersData[faction].global_reputation++;
            PlayersData[rescue_faction].global_reputation++;
        }
    }
    if (action == 7) {
        atrocity(faction, faction_tgt, 1, 0);
        if (flag20_count < 1) {
            flag20_count++;
        }
        if (PlayersData[faction_tgt].flags & PFLAG_GENETIC_PLAGUE_INTRO) {
            flag20_known++;
        }
        int known = range(flag20_known, 1, flag20_count);
        PlayersData[faction_tgt].flags |= PFLAG_GENETIC_PLAGUE_INTRO;
        int pop_loss = (flag20_count - known) * Bases[base_id].population_size / flag20_count;
        if (Bases[base_id].state & BSTATE_GENETIC_PLAGUE_INTRO) {
            pop_loss /= 2;
        }
        if (has_fac(FAC_RESEARCH_HOSPITAL, base_id, 0)) {
            pop_loss /= 2;
        }
        if (has_fac(FAC_NANOHOSPITAL, base_id, 0)) {
            pop_loss /= 2;
        }
        if (++pop_loss >= Bases[base_id].population_size) {
            pop_loss = Bases[base_id].population_size - 1;
        }
        for (target_vehicle = veh_at(Bases[base_id].x, Bases[base_id].y); target_vehicle >= 0;
             target_vehicle = veh_down(target_vehicle)) {
            int damage = rnd((veh_health(target_vehicle) + 1) / 2, NULL)
                + veh_health(target_vehicle) / 2;
            if (has_fac(FAC_RESEARCH_HOSPITAL, base_id, 0)) {
                damage /= 2;
            }
            if (has_fac(FAC_NANOHOSPITAL, base_id, 0)) {
                damage /= 2;
            }
            if (Bases[base_id].state & BSTATE_GENETIC_PLAGUE_INTRO) {
                damage /= 2;
            }
            Vehs[target_vehicle].dmg_incurred += damage;
        }
        Bases[base_id].state |= BSTATE_GENETIC_PLAGUE_INTRO;
        if (pop_loss) {
            Bases[base_id].population_size -= pop_loss;
        }
        Bases[base_id].nutrients_accumulated = 0;
        spot_base(base_id, faction);
        draw_tile(Bases[base_id].x, Bases[base_id].y, 2);
        if (faction == ConsoleGlobal.faction_id_ || faction_tgt == ConsoleGlobal.faction_id_
            || (GameDataStateStorage.fields_.game_state_ & STATE_OMNISCIENT_VIEW)) {
            parse_says(0, Bases[base_id].name_string, -1, -1);
            parse_says(1, get_noun(faction), -1, -1);
            clear();
            says("GENETICWARFARE");
            if (faction == ConsoleGlobal.faction_id_) {
                says("0");
            } else {
                says("1");
            }
            popp(StringTemp, is_alien ? "al_infil_sm.pcx" : "infil_sm.pcx", NULL);
        }
    }
    if (action == -1) {  // L_5a4101
        unsigned char *active_prototypes = PlayersData[faction_tgt].proto_id_active;
        int proto_id = Vehs[veh_id_tgt].proto_id;
        active_prototypes[proto_id]--;
        if (proto_id > 0x40) {
            proto_id = propose_proto(faction, VehPrototypes[proto_id].chassis_id,
                VehPrototypes[proto_id].weapon_id, VehPrototypes[proto_id].armor_id,
                VehPrototypes[proto_id].ability_flags,
                VehPrototypes[proto_id].reactor_id, -2,
                VehPrototypes[proto_id].veh_name);
            if (proto_id >= 0) {
                Vehs[veh_id_tgt].proto_id = (short)proto_id;
            }
        }
        PlayersData[faction].proto_id_active[Vehs[veh_id_tgt].proto_id]++;
        Vehs[veh_id_tgt].faction_id = (unsigned char)faction;
        PlayersData[faction].mind_control_total++;
        PlayersData[faction_tgt].diplo_mind_control[faction]++;
        owner_set(Vehs[veh_id_tgt].x, Vehs[veh_id_tgt].y, faction);
        Vehs[veh_id_tgt].home_base_id = (short)base_find(Vehs[veh_id_tgt].x,
            Vehs[veh_id_tgt].y, faction);
        Vehs[veh_id_tgt].moves_expended = 0;
        Vehs[veh_id_tgt].order = ORDER_NONE;
        Vehs[veh_id_tgt].state &= 0xFCFFBDFF;
        spot_stack(veh_id_tgt, faction_tgt);
        draw_tile(Vehs[veh_id_tgt].x, Vehs[veh_id_tgt].y, 2);
        if (faction_tgt == ConsoleGlobal.faction_id_) {
            ConsoleGlobal.focus(Vehs[veh_id_tgt].x, Vehs[veh_id_tgt].y, faction);
            parse_says(1, get_noun(faction), -1, -1);
            NetMsgPrimary.pop("SUBVERTED",
                is_alien ? "al_infil_sm.pcx" : "infil_sm.pcx");
        }
        if (diff_modifier) {
            return 1;
        }
        goto check_incident;
    }
    {
        int reloc_base;
        if ((action + 1) != 0) {
            bonus = has_fac(FAC_COVERT_OPS_CENTER, base_id, 0) ? 2 : 0;
        } else {
            bonus = 0;
        }
        if ((int)rnd(morale_veh(veh_id, 1, 0)
                - range(PlayersData[faction_tgt].soc_effect_active.values_[SocialEffect::PROBE]
                    + bonus, -2, 0),
                "PROBESURVIVE") > diff_modifier) {
            reloc_base = base_find(Vehs[veh_id].x, Vehs[veh_id].y, faction);
            if (Chassis[VehPrototypes[Vehs[veh_id].proto_id].chassis_id].triad == TRIAD_SEA
                && reloc_base >= 0 && !is_port(reloc_base, 0)) {
                for (reloc_base = 0;
                     reloc_base < GameDataStateStorage.fields_.base_current_count_;
                     reloc_base++) {
                    if (Bases[reloc_base].faction_id_current == faction
                        && is_port(reloc_base, 0)
                        && (!is_ocean(Vehs[veh_id].x, Vehs[veh_id].y)
                            || base_on_sea(reloc_base,
                                   region_at(Vehs[veh_id].x, Vehs[veh_id].y)))) {
                        break;
                    }
                }
                if (reloc_base >= GameDataStateStorage.fields_.base_current_count_) {
                    reloc_base = -1;
                }
                if (ProbeTargetHasHSA && (probe_time() & 1)) {
                    reloc_base = -1;
                    framed_faction = -framed_faction;
                }
            }
        } else if (!ProbeTargetHasHSA && ProbeHasAlgoEnhancement
                   && (probe_time() & 1)) {
            reloc_base = base_find(Vehs[veh_id].x, Vehs[veh_id].y, faction);
            if (Chassis[VehPrototypes[Vehs[veh_id].proto_id].chassis_id].triad == TRIAD_SEA
                && reloc_base >= 0 && !is_port(reloc_base, 0)) {
                for (reloc_base = 0;
                     reloc_base < GameDataStateStorage.fields_.base_current_count_;
                     reloc_base++) {
                    if (Bases[reloc_base].faction_id_current == faction
                        && is_port(reloc_base, 0)
                        && (!is_ocean(Vehs[veh_id].x, Vehs[veh_id].y)
                            || base_on_sea(reloc_base,
                                   region_at(Vehs[veh_id].x, Vehs[veh_id].y)))) {
                        break;
                    }
                }
                if (reloc_base >= GameDataStateStorage.fields_.base_current_count_) {
                    reloc_base = -1;
                }
            }
        } else {
            reloc_base = -1;
            framed_faction = -framed_faction;
        }
        if (reloc_base < 0 && action == 8
            && VehPrototypes[Vehs[veh_id].proto_id].weapon_id != WPN_PROBE_TEAM) {
            reloc_base = home_base_id;
        }
        if (reloc_base >= 0) {
            veh_put(veh_id, Bases[reloc_base].x, Bases[reloc_base].y);
            Vehs[veh_id].terraforming_turns = 0;
            draw_tiles(Bases[base_id].x, Bases[base_id].y, 2);
            draw_tile(Bases[reloc_base].x, Bases[reloc_base].y, 2);
            parse_says(1, Bases[reloc_base].name_string, -1, -1);
            int morale_before = morale_veh(veh_id, 1, 0);
            Vehs[veh_id].morale = (unsigned char)range(Vehs[veh_id].morale + 1, 0, 6);
            veh_skip(veh_id);
            if (faction == ConsoleGlobal.faction_id_) {
                parse_says(0, VehPrototypes[Vehs[veh_id].proto_id].veh_name, -1, -1);
                parse_say(2, Morale[morale_veh(veh_id, 1, 0)].name, -1, -1);
                clear();
                says("PROBESURVIVAL");
                if (action == 8) {
                    says("X");
                } else {
                    say_num(morale_before != morale_veh(veh_id, 1, 0)
                        && morale_veh(veh_id, 1, 0) >= 1);
                }
                if (faction == ConsoleGlobal.faction_id_) {
                    NetMsgPrimary.pop(StringTemp,
                        is_alien ? "al_infil_sm.pcx" : "infil_sm.pcx");
                }
            }
        } else {
            veh_kill(veh_id);
        }
        if (action == 6) {
            if (faction == ConsoleGlobal.faction_id_
                || faction_tgt == ConsoleGlobal.faction_id_
                || spying(faction) || spying(faction_tgt)
                || (GameDataStateStorage.fields_.game_state_ & STATE_OMNISCIENT_VIEW)) {
                if ((GameDataStateStorage.fields_.game_state_ & STATE_OMNISCIENT_VIEW)
                    || Bases[base_id].faction_id_current == ConsoleGlobal.faction_id_
                    || (Bases[base_id].visibility & (1 << ConsoleGlobal.faction_id_))) {
                    ConsoleGlobal.focus(Bases[base_id].x, Bases[base_id].y,
                        Bases[base_id].faction_id_current);
                }
                parse_says(0, get_title(faction), -1, -1);
                parse_says(1, get_name(faction), -1, -1);
                parse_says(2, get_noun(faction), -1, -1);
                parse_says(3, Bases[base_id].name_string, -1, -1);
                parse_says(4, get_title(faction_tgt), -1, -1);
                parse_says(5, get_name(faction_tgt), -1, -1);
                clear();
                says("MINDCONTROL");
                // Image 0x5A48CA..0x5A48E4: per-arm `push` + `jmp` to one says call
                // (per-arm calls cross-jumped), not a nested ?: select.
                if (faction == ConsoleGlobal.faction_id_) {
                    says("0");
                } else if (faction_tgt == ConsoleGlobal.faction_id_) {
                    says("1");
                } else {
                    says("2");
                }
                popp(StringTemp, is_alien ? "al_infil_sm.pcx" : "infil_sm.pcx", 0);
            }
            for (target_vehicle = GameDataStateStorage.fields_.vehicle_current_count_ - 1;
                 target_vehicle >= 0; target_vehicle--) {
                if (target_vehicle < GameDataStateStorage.fields_.vehicle_current_count_
                    && Vehs[target_vehicle].faction_id == faction_tgt) {
                    dist = vector_dist(Vehs[target_vehicle].x, Vehs[target_vehicle].y,
                        Bases[base_id].x, Bases[base_id].y);
                    if (dist <= 1
                        && (!dist || base_who(Vehs[target_vehicle].x, Vehs[target_vehicle].y) < 0)) {
                        PlayersData[faction_tgt].proto_id_active[Vehs[target_vehicle].proto_id]--;
                        if (Vehs[target_vehicle].proto_id > 0x40) {
                            int new_proto = propose_proto(faction,
                                VehPrototypes[Vehs[target_vehicle].proto_id].chassis_id,
                                VehPrototypes[Vehs[target_vehicle].proto_id].weapon_id,
                                VehPrototypes[Vehs[target_vehicle].proto_id].armor_id,
                                VehPrototypes[Vehs[target_vehicle].proto_id].ability_flags,
                                VehPrototypes[Vehs[target_vehicle].proto_id].reactor_id, -2,
                                VehPrototypes[Vehs[target_vehicle].proto_id].veh_name);
                            if (new_proto >= 0) {
                                Vehs[target_vehicle].proto_id = (short)new_proto;
                            }
                        }
                        PlayersData[faction].proto_id_active[Vehs[target_vehicle].proto_id]++;
                        Vehs[target_vehicle].faction_id = (unsigned char)faction;
                        Vehs[target_vehicle].home_base_id = (short)base_id;
                        Vehs[target_vehicle].moves_expended = 0;
                        if (Chassis[VehPrototypes[Vehs[target_vehicle].proto_id].chassis_id].range) {
                            Vehs[target_vehicle].terraforming_turns = 0;
                        }
                        if (Vehs[target_vehicle].order != ORDER_HOLD) {
                            Vehs[target_vehicle].order = ORDER_NONE;
                        }
                        owner_set(Vehs[target_vehicle].x, Vehs[target_vehicle].y, faction);
                        Vehs[target_vehicle].visibility |= (unsigned char)(1 << faction_tgt);
                    }
                }
            }
            if (!diff_modifier) {
                act_of_aggression(faction, faction_tgt);
            }
            capture_base(base_id, faction, 1);
        }
        if (faction == ConsoleGlobal.faction_id_ && reloc_base < 0) {
            if (Players[faction].rule_flags & RFLAG_ALIEN) {
                NetMsgPrimary.pop(action == 6 ? "PROBESUCCUMB" : "PROBECAUGHT",
                    "al_cap_sm.pcx");
            } else {
                NetMsgPrimary.pop(action == 6 ? "PROBESUCCUMB" : "PROBECAUGHT",
                    "capture_sm.pcx");
            }
        }
    }
finish_mission:
    if (action == 0) {
        return 1;
    }
check_incident:
    if (!has_treaty(faction, faction_tgt, DTREATY_PACT | DTREATY_TREATY | DTREATY_TRUCE)) {
        return 1;
    }
    if (has_treaty(faction_tgt, faction, DTREATY_PACT)
        && has_treaty(faction_tgt, faction, DTREATY_HAVE_SURRENDERED)) {
        return 1;
    }
    if (action == 6 && diff_modifier) {
        set_treaty(faction_tgt, faction, DTREATY_WANT_REVENGE | DTREATY_SHALL_BETRAY, 1);
        return 1;
    }
    if (framed_faction < 0 && !(GameDataStateStorage.fields_.lock_masks_.human_mask_ & (1u << -framed_faction))) {
        framed_faction = -framed_faction;
        if (faction == ConsoleGlobal.faction_id_) {
            parse_says(0, get_title(framed_faction), -1, -1);
            parse_says(1, get_name(framed_faction), -1, -1);
            if (Players[faction].rule_flags & RFLAG_ALIEN) {
                NetMsgPrimary.pop("FRAMEFLOP", "al_cap_sm.pcx");
            } else {
                NetMsgPrimary.pop("FRAMEFLOP", "capture_sm.pcx");
            }
        }
        treaty_on(framed_faction, faction, DTREATY_VENDETTA);
        framed_faction = -framed_faction;
    }
    if (framed_faction < 0 && (GameDataStateStorage.fields_.lock_masks_.human_mask_ & (1u << -framed_faction))) {
        framed_faction = -framed_faction;
        parse_says(0, get_title(faction), -1, -1);
        parse_says(1, get_name(faction), -1, -1);
        parse_says(2, get_pact_hood(faction, framed_faction), -1, -1);
        parse_says(3, get_noun(faction), -1, -1);
        parse_says(4, get_his_her(faction, 0), -1, -1);
        parse_says(5, get_him_her(faction, 0), -1, -1);
        parse_says(6, get_title(faction_tgt), -1, -1);
        parse_says(7, get_name(faction_tgt), -1, -1);
        parse_says(8, get_noun(faction_tgt), -1, -1);
        if (IsMultiplayerNet) {
            agenda_on(framed_faction, faction, 0x20);
            if (framed_faction == ConsoleGlobal.faction_id_) {
                NetMsgPrimary.pop("HAVEFRAMEEXCUSE", 0);
            }
            if (faction == ConsoleGlobal.faction_id_) {
                parse_says(0, get_title(framed_faction), -1, -1);
                parse_says(1, get_name(framed_faction), -1, -1);
                parse_says(2, get_noun(framed_faction), -1, -1);
                if (Players[faction].rule_flags & RFLAG_ALIEN) {
                    NetMsgPrimary.pop("HASFRAMEEXCUSE", "al_cap_sm.pcx");
                } else {
                    NetMsgPrimary.pop("HASFRAMEEXCUSE", "capture_sm.pcx");
                }
            }
        } else if (has_treaty(framed_faction, faction, DTREATY_PACT)) {
            if ((Players[faction].rule_flags & RFLAG_ALIEN)
                    ? popp("PACTFRAMEEXCUSE", "al_cap_sm.pcx", 0)
                    : popp("PACTFRAMEEXCUSE", "capture_sm.pcx", 0)) {
                pact_ends(faction, framed_faction);
                PlayersData[framed_faction].diplo_spoke[faction] =
                    GameDataStateStorage.fields_.turn_current_num_;
            }
        } else {
            if ((Players[faction].rule_flags & RFLAG_ALIEN)
                    ? popp("FRAMEEXCUSE", "al_cap_sm.pcx", 0)
                    : popp("FRAMEEXCUSE", "capture_sm.pcx", 0)) {
                treaty_on(faction, framed_faction, DTREATY_VENDETTA);
                PlayersData[framed_faction].diplo_spoke[faction] =
                    GameDataStateStorage.fields_.turn_current_num_;
            }
        }
        framed_faction = -framed_faction;
    }
    if (GameDataStateStorage.fields_.lock_masks_.human_mask_ & (1u << faction_tgt)) {
        parse_says(0, get_title(faction), -1, -1);
        parse_says(1, get_name(faction), -1, -1);
        parse_says(2, get_pact_hood(faction, faction_tgt), -1, -1);
        parse_says(3, get_noun(faction), -1, -1);
        parse_says(4, get_his_her(faction, 0), -1, -1);
        parse_says(5, get_him_her(faction, 0), -1, -1);
        if (IsMultiplayerNet) {
            agenda_on(faction_tgt, faction, 0x20);
            if (action >= 6) {
                PlayersData[faction].integrity_blemishes++;
            }
            if (faction_tgt == ConsoleGlobal.faction_id_) {
                if (busted_action) {
                    clear();
                    says("BUSTED");
                    say_num(busted_action);
                    popup.start(StringTemp);
                    if (Players[faction].rule_flags & RFLAG_ALIEN) {
                        if (!Buffer::get_pcx_dimensions("al_cap_sm.pcx",
                                &pcx_width, &pcx_height)
                            && !popup.sprite_.init((char *)"al_cap_sm.pcx",
                                pcx_width, pcx_height)) {
                            popup.caller_sprite_ = &popup.sprite_;
                        }
                    } else {
                        if (!Buffer::get_pcx_dimensions("capture_sm.pcx",
                                &pcx_width, &pcx_height)
                            && !popup.sprite_.init((char *)"capture_sm.pcx",
                                pcx_width, pcx_height)) {
                            popup.caller_sprite_ = &popup.sprite_;
                        }
                    }
                }
                popup.start("NETEXCUSE", busted_action ? 0x80 : 0);
                popup.exec();
            }
            if (faction == ConsoleGlobal.faction_id_) {
                parse_says(0, get_title(faction_tgt), -1, -1);
                parse_says(1, get_name(faction_tgt), -1, -1);
                parse_says(2, get_noun(faction_tgt), -1, -1);
                NetMsgPrimary.pop("HASNETEXCUSE", 0);
            }
        } else if (has_treaty(faction_tgt, faction, DTREATY_PACT)) {
            if (busted_action) {
                clear();
                says("BUSTED");
                say_num(busted_action);
                popup.start(StringTemp);
                if (Players[faction].rule_flags & RFLAG_ALIEN) {
                    if (!Buffer::get_pcx_dimensions("al_cap_sm.pcx",
                            &pcx_width, &pcx_height)
                        && !popup.sprite_.init((char *)"al_cap_sm.pcx",
                            pcx_width, pcx_height)) {
                        popup.caller_sprite_ = &popup.sprite_;
                    }
                } else {
                    if (!Buffer::get_pcx_dimensions("capture_sm.pcx",
                            &pcx_width, &pcx_height)
                        && !popup.sprite_.init((char *)"capture_sm.pcx",
                            pcx_width, pcx_height)) {
                        popup.caller_sprite_ = &popup.sprite_;
                    }
                }
            }
            popup.start("PACTEXCUSE", busted_action ? 0x80 : 0);
            if (popup.exec()) {
                pact_ends(faction, faction_tgt);
                PlayersData[faction_tgt].diplo_spoke[faction] =
                    GameDataStateStorage.fields_.turn_current_num_;
            }
        } else {
            if (busted_action) {
                clear();
                says("BUSTED");
                say_num(busted_action);
                popup.start(StringTemp);
                if (Players[faction].rule_flags & RFLAG_ALIEN) {
                    if (!Buffer::get_pcx_dimensions("al_cap_sm.pcx",
                            &pcx_width, &pcx_height)
                        && !popup.sprite_.init((char *)"al_cap_sm.pcx",
                            pcx_width, pcx_height)) {
                        popup.caller_sprite_ = &popup.sprite_;
                    }
                } else {
                    if (!Buffer::get_pcx_dimensions("capture_sm.pcx",
                            &pcx_width, &pcx_height)
                        && !popup.sprite_.init((char *)"capture_sm.pcx",
                            pcx_width, pcx_height)) {
                        popup.caller_sprite_ = &popup.sprite_;
                    }
                }
            }
            popup.start("EXCUSE", busted_action ? 0x80 : 0);
            if (popup.exec()) {
                if (action < 6) {
                    treaty_on(faction, faction_tgt, DTREATY_VENDETTA);
                } else {
                    double_cross(faction, faction_tgt, -1);
                }
                PlayersData[faction_tgt].diplo_spoke[faction] =
                    GameDataStateStorage.fields_.turn_current_num_;
            }
        }
        return 1;
    }
    if (framed_faction > 0) {
        treaty_on(faction_tgt, framed_faction, DTREATY_COMMLINK | DTREATY_VENDETTA | DTREATY_HOSTILE_INTENT);
        set_treaty(faction_tgt, framed_faction, DTREATY_WANT_REVENGE, 1);
        if (framed_faction == ConsoleGlobal.faction_id_) {
            parse_says(0, get_title(faction_tgt), -1, -1);
            parse_says(1, get_name(faction_tgt), -1, -1);
            parse_says(2, get_noun(faction_tgt), -1, -1);
            NetMsgPrimary.pop("FRAMEJOB",
                is_alien ? "al_infil_sm.pcx" : "infil_sm.pcx");
        }
        if (faction == ConsoleGlobal.faction_id_) {
            parse_says(0, get_title(faction_tgt), -1, -1);
            parse_says(1, get_name(faction_tgt), -1, -1);
            parse_says(2, get_noun(faction_tgt), -1, -1);
            parse_says(3, get_title(framed_faction), -1, -1);
            parse_says(4, get_name(framed_faction), -1, -1);
            parse_says(5, get_noun(framed_faction), -1, -1);
            NetMsgPrimary.pop("FRAMED",
                is_alien ? "al_infil_sm.pcx" : "infil_sm.pcx");
        }
        return 1;  // 5a5509 (C's L_5a5501 / L_5a5509 tails land here)
    }
    diplomacy_check(faction, faction_tgt, 0);
    diplomacy_caption(faction, faction_tgt);
    parse_says(0, get_title(faction), -1, -1);
    parse_says(1, get_name(faction), -1, -1);
    parse_says(2, get_pact_hood(faction, faction_tgt), -1, -1);
    if (has_treaty(faction, faction_tgt, DTREATY_PACT)) {
        if (action == 1
            && PlayersData[faction_tgt].tech_ranking > PlayersData[faction].tech_ranking
            && PlayersData[faction].ranking < 6 && !DiploGreatSatan) {
            cause_friction(faction_tgt, faction, rnd(4, "PROBEFRICT"));
            if (faction == ConsoleGlobal.faction_id_) {
                clear();
                says("KEPTPACT");
                say_num(1);
                X_pops(StringTemp, FactionDiplomacyPortraits[faction_tgt], 0);
            }
            return 1;
        }
        if (action < 6
            && PlayersData[faction].ranking < PlayersData[faction_tgt].ranking
            && PlayersData[faction].ranking < 5) {
            if (faction == ConsoleGlobal.faction_id_) {
                X_pops("EXCUSEDPACT", FactionDiplomacyPortraits[faction_tgt], 0);
            }
            return 1;
        }
        if (faction == ConsoleGlobal.faction_id_) {
            X_pops("USEDEXCUSE", FactionDiplomacyPortraits[faction_tgt], 0);
        }
        if (action < 6) {
            pact_ends(faction, faction_tgt);
        } else {
            double_cross(faction, faction_tgt, -1);
            treaty_on(faction, faction_tgt, DTREATY_VENDETTA);
        }
        return 1;
    } else if (!has_treaty(faction_tgt, faction, DTREATY_WANT_REVENGE) && action < 6
               && (((action == 1 || action == 5)
                    && PlayersData[faction_tgt].tech_ranking > PlayersData[faction].tech_ranking
                    && PlayersData[faction].ranking < 6 && !DiploGreatSatan
                    && rnd(8, 0))
                   || ((action == 2 || action == 4)
                       && ((DiploFearScale && !DiploGreatSatan)
                           || (PlayersData[faction_tgt].ranking > PlayersData[faction].ranking
                               && !DiploTributeDemand && rnd(8, 0)))))) {
        cause_friction(faction_tgt, faction, rnd(4, 0));
        if (faction == ConsoleGlobal.faction_id_) {
            clear();
            says("KEPT");
            say_num(action);
            X_pops(StringTemp, FactionDiplomacyPortraits[faction_tgt], 0);
        }
        return 1;
    }
    if (faction == ConsoleGlobal.faction_id_) {
        X_pops("USEDEXCUSE", FactionDiplomacyPortraits[faction_tgt], 0);
    }
    if (action < 6) {
        treaty_on(faction, faction_tgt, DTREATY_VENDETTA);
    } else {
        double_cross(faction, faction_tgt, -1);
    }
    return 1;  // 5a5813/5a5816/5a5821: the function's final return
}

/*
Purpose: Get the label string and concatenate it to the stringTemp buffer.
// ORIGINAL: 0x005A5880 ?say_label@@YAXH@Z 0x005A5880-0x005A58AA BYTE_EXACT
// LEVER: `strcat_s` was calling the CRT's inlined byte-copy loop (29
//        instructions) instead of the image's plain `call strcat`; `strcat`
//        drops it to 10/14 MNEMONIC_ONLY.
// TRIED: remaining divergence is load order inside the inlined
//            `label_get` - image loads `label_offset` before
//            `Labels.strings_ptr`, this tree's forceinline loads the
//            reverse. Caching `label_offset` in a local first, caching the
//            `label_get` result first, and manually inlining the
//            `StringTable.get(...)` expression in place of the call all
//            score identically (10/14) - not a lever found at this call
//            site; `label_get` itself is shared and used correctly
//            elsewhere.
// size      42 bytes
// prototype void (__cdecl ?say_label@@YAXH@Z)(int labelID)
// callers   1   call targets   2
// kind      game
// flags     frame;sp_ready;purged_ok
// calls     0x006169A0 0x00645470
Return Value: n/a
Status: Complete
*/

// ORIGINAL: 0x005A58B0 ?space@@YAXXZ 0x005A58B0-0x005A58C3 BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["git:edbf268ff962712fadc389b8283e4c795b6d27a2:src/recovered/units/005a58b0.cpp", "pinned:terranx_original.exe:01901cbf7196b0c5d0df9540a029520f5df8fd9a6b343deef8b5663872805fcf", "recovery/tasks/game-logic-seed-owner-coverage.json"], "reason": "strings.cpp / strings.h: append one ordinary space to the existing StringTemp via strcat. Complete reviewed source translation; historical claims remain restoration obligations, not proof of current matching, linked preservation or game acceptance."}
// body libs/jackal/strings.h
// BODY IN strings.h, as `MEASURED inline`.

/*
Purpose: Set the global gender and plurality variables used by various parse functions.
// ORIGINAL: 0x005A58E0 ?parse_set@@YAXHH@Z 0x005A58E0-0x005A58F6 BYTE_EXACT
// body      libs/jackal/general.h
// size      22 bytes
// prototype
// callers   1   call targets   0
// kind      game
// flags     frame;sp_ready;purged_ok
// calls     (none)
Return Value: n/a
Status: Complete
*/
// BODY IN general.h, as `MEASURED inline`: the image writes it out at
// some call sites and calls it at others, and a .cpp definition is only ever
// one of those. The marker stays here because that is where the catalogue
// reads it.

/*
Purpose: Take two points and calculate how far out they radiate. This is mainly used to determine
         proximity or how far away the two points are from each other in a rough circle shape.
// ORIGINAL: 0x005A5910 ?vector_dist@@YAHHHHH@Z 0x005A5910-0x005A5987 BYTE_EXACT
// body      game/map.h
// Historical LEVER: inlining the two-argument overload here removed the
//        original function call from this body. The overload now has an
//        ordinary map.cpp definition above; same-translation-unit visibility
//        is retained for measurement rather than forcing a call boundary.
// TRIED: `__forceinline` instead of `inline` - identical score, so the
//            call-count fix, not the inlining strength, was the lever.
//            Remaining gap (14/50 raw, 0.929 similar, best of every flag
//            set) is x_dist's inner subtraction: the image caches
//            x_point_b in edi before subtracting, this tree reads it
//            straight from the stack slot - same register-caching family
//            as base_on_sea/base_coast, not fixable from source shape.
// size      119 bytes
// prototype
// callers   1   call targets   1
// kind      game
// flags     frame;sp_ready;purged_ok
// calls     0x00644F3A
Return Value: Distance radius
Status: Complete
*/
// BODY IN map.h as `MEASURED inline`: vulnerable inlines it; probe calls it.

/*
Purpose: Start a popup from just a label, defaulting the rest.
// ORIGINAL: 0x005A5990 ?start@Popup@@QAEXPBD@Z 0x005A5990-0x005A59AD BYTE_EXACT
// size      29 bytes
// prototype void (__thiscall ?start@Popup@@QAEXPBD@Z)(Popup* this, int8*)
// callers   1   call targets   1
// kind      game
// flags     frame;sp_ready;purged_ok
// calls     0x00406380
Return Value: n/a
Status: Complete
*/
// body libs/jackal/popup.h
// BODY IN popup.h, as an in-class `MEASURED` inline member.

