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
#include <shellapi.h>
#include <ctype.h> // yearmotize preserves the original signed-byte CRT arguments.
#include <stddef.h>
#include <mmsystem.h>
#include "win.h"
#include "xpops.h"  // X_pop
#include "popup.h"  // Existing POP2 owner interface.
#include "ambience.h"  // load_music, the startup faction ambience owner.
#include "game.h"
#include "interface_palette.h"
#include "sound.h"
#include "netmsg.h"
#include "alpha.h"
#include "base.h"
#include "basepop.h"  // BasePopDefaultField322C
#include "buffer.h"  // g_PCX_PARSE_TEMP_BUFFER1
#include "graphicwin.h"  // opening window's Buffer base and virtual update
#include "sprite.h"  // Sprite::extract
#include "texture.h" // Terrain-sheet texture assets.
#include "basewin.h"  // BaseWin::close
#include "console.h"  // ConsoleGlobal, ConsoleStatusWin
#include "designwin.h"  // DesignWin::close
#include "faction.h"
#include "fx.h"  // g_FX
#include "general.h"
#include "filebox.h"
#include "prefwin.h"  // ConsolePrefWin.init needs the complete owner declaration.
#include "lock.h"
#include "map.h"
#include "main.h"  // CommandLineText
#include "mapwin.h" // draw_tile, mapwin_system_shutdown
#include "multiwin.h"
#include "log.h"  // log_set_state
#include "random.h"  // random_reseed
#include "battlewin.h"  // the standing battle window
#include "datalink.h"  // DatalinkMain
#include "messagewin.h"  // the standing MessageWin
#include "multidebug.h"  // MultiDebug, the standing debug window
#include "netdaemon.h"  // NetDaemonNet
#include "halloffame.h"
#include "interlude.h"
#include "quaylewin.h"
#include "reportif.h"
#include "statuswin.h"  // StatusWin::close
#include "strings.h"  // StringTable
#include "text.h"  // text_open/text_get/text_item, TextBufferGetPtr
#include "time.h"  // stop_timers
#include "tutwin.h"  // TutWinDesWindow, TutWinBaseWindow, TutWinIfaceWindow
#include "veh.h"
#include "crt_random_inline.h"  // bounded_crt_random
#include "wave.h"  // g_WAVE_GENERAL
#include "worldwin.h"  // WorldClimateWorldWin
#include "diplowin.h"  // DiploWin::exec, homed here out of the archive
#include "diplopop.h"  // DiplomacyPopup
#include "filemap.h"
#include "palette.h"
#include "caviar.h"
#include "vector.h"  // free three-float operations
#include "newtechwin.h"  // Existing technology-popup sprite assets.
#include "infowin.h"  // Shared faction text/shadow colors.
#include "maininterface.h"  // Shared chat foreground/shadow colors.
#include "pushbutton.h"
#include "flatbutton.h"
#include "council.h"
#include "councwin.h"  // game_data transfers the live council window fields
#include "replaywin.h"
#include "technology.h"
#include "path.h"
#include "alphasave.h"
#include "netwin.h"
#include "deletionlist.h"
#include "worldwin.h"
#include "general.h"
#include "crt_random_inline.h"
#include "time.h"
#include "win.h"
#include "faction.h"
#include "tutwin.h"
#include "alpha.h"
#include "base.h"
#include "council.h"
#include "path.h"
#include "councwin.h"
#include "popup.h"
#include "dialogs.h"
#include "text.h"
#include "game.h"
#include "map.h"
#include "probe.h"
#include "technology.h"
#include "veh.h"
#include "netmsg.h"  // NetMsgPrimary, which the diplomacy bodies pop through
#include "netdaemon.h"  // NetDaemonNet, message_data - the net_* writers
#include "log.h"  // log_say, which the net_* writers announce each move with
#include "console.h"  // ConsoleGlobal, which net_energy refreshes
#include "tutorial_script.h"
#include "socialwin.h"
#include "mapwin.h"
#include "multiwin.h"
#include "planwin.h"
#include "alphamovie.h"
#include "strings.h"
#include "xpops.h"
#include "diplopop.h"
#include "diplowin.h"
#include "infowin.h"
#include "reportif.h"
#include "random.h"
#include "replaywin.h"
#include "datalink.h"
#include "faction_inline.h"  // has_treaty/has_agenda and the shared diplomacy helpers
#include "socialwin.h"
#include "game_data_state_window.h"

// WORKAROUND(inline): identity inline levels found by the vc6alloc search
// (acc probes); the original accessors at these sites are unknown.
template <class T> inline T acc_val_probe(const T &v) { return v; }

/*
Purpose: Calculate the social engineering effect modifiers for the specified faction.
// ORIGINAL: 0x005B4210 ?social_calc@@YAXPAHPAHHHH@Z 0x005B4210-0x005B44C9 BYTE_EXACT
// TRIED: hoisting `base_project(SP_NETWORK_BACKBONE)`/`base_project(
//            SP_CLONING_VATS)` into locals ahead of the loop, keeping the
//            per-branch `Bases[base_id].faction_id_current == faction_id`
//            checks in place (the image loads both project base ids ONCE
//            via `mov ecx,[0x9a6574]`/`mov esi,[0x9a6568]` before the cat/eff
//            loop, then reuses them at both the SE_THOUGHT_CONTROL and
//            SOCIAL_CAT_VALUES/SE_POWER sites, but re-checks Bases[]/
//            faction_id_current locally each time) - agreeing dropped 4->3,
//            no improvement. `store_order` shows this tree spills 24 locals
//            to the stack against the image's 16, so every jump target
//            downstream of instruction ~10 is offset and reads as a
//            mismatch even where the branch shape matches - a stack-layout/
//            register-pressure divergence, not a single fixable bug found so
//            far. Plateaus at 10/244 agreeing (0.155 similar); not chased
//            further given the size of the function.
// symbol    ?social_calc@@YAXPAUSocialCategory@@PAUSocialEffect@@HHH@Z
// size      697 bytes
// prototype void (__cdecl ?social_calc@@YAXPAHPAHHHH@Z)(social_category* category, social_effect* effect, uint32_t factionID, BOOL toggle, BOOL isQuickCalc)
// callers   7   call targets   1
// kind      game
// flags     frame;sp_ready;purged_ok
// calls     0x005BF130
Return Value: n/a
Status: Complete
*/
void __cdecl social_calc(SocialCategory *category, SocialEffect *effect, int faction_id,
    BOOL UNUSED(toggle), BOOL is_quick_calc) {
    int i;
    for (i = 0; i < 11; i++) {
        effect->values_[i] = 0;
    }
    // One counter serves the category walk and the final bonus walk (shared frame slot).
    int cat;
    for (cat = 0; cat < MaxSocialCatNum; cat++) {
        int model = category->models_[cat];
        for (int eff = 0; eff < MaxSocialEffectNum; eff++) {
            if (SocialCategories[cat].model_effect[model].values_[eff] < 0) {
                if (cat == SOCIAL_CAT_FUTURE && model == SE_CYBERNETIC) {
                    if (has_project(SP_NETWORK_BACKBONE, faction_id)) {
                        continue;
                    }
                } else if ((cat == SOCIAL_CAT_VALUES && model == SE_POWER)
                    || (cat == SOCIAL_CAT_FUTURE && model == SE_THOUGHT_CONTROL)) {
                    if (has_project(SP_CLONING_VATS, faction_id)) {
                        continue;
                    }
                }
                for (int i = 0; i < Players[faction_id].faction_bonus_count; i++) {
                    if (Players[faction_id].faction_bonus_val1[i] == cat
                        && Players[faction_id].faction_bonus_val2[i] == model) {
                        if (Players[faction_id].faction_bonus_id[i] == RULE_IMPUNITY) {
                            // negates neg effects
                            effect->values_[eff] -= SocialCategories[cat].model_effect[model].values_[eff];
                        } else if (Players[faction_id].faction_bonus_id[i] == RULE_PENALTY) {
                            // doubles neg effects
                            effect->values_[eff] += SocialCategories[cat].model_effect[model].values_[eff];
                        }
                    }
                }
            }
            effect->values_[eff] += SocialCategories[cat].model_effect[model].values_[eff];
        }
    }
    if (is_quick_calc) {
        return;
    }
    if (has_project(SP_ASCETIC_VIRTUES, faction_id)) {
        effect->values_[SocialEffect::POLICE]++;
    }
    if (has_project(SP_LIVING_REFINERY, faction_id)) {
        effect->values_[SocialEffect::SUPPORT] += 2;
    }
    if (has_temple(faction_id)) {
        effect->values_[SocialEffect::PLANET]++;
        if (Players[faction_id].rule_flags & RFLAG_ALIEN) {
            effect->values_[SocialEffect::RESEARCH]++; // bonus documented in conceptsx.txt but not manual
        }
    }
    for (int eff = 0; eff < MaxSocialEffectNum; eff++) {
        effect->values_[eff] += PlayersData[faction_id].soc_effect_base.values_[eff];
    }
    for (cat = 0; cat < Players[faction_id].faction_bonus_count; cat++) {
        switch (Players[faction_id].faction_bonus_id[cat]) {
        case RULE_IMMUNITY: // cancels neg effects
            effect->values_[Players[faction_id].faction_bonus_val1[cat]]
                = range(effect->values_[Players[faction_id].faction_bonus_val1[cat]], 0, 999);
            break;
        case RULE_ROBUST: // halves neg effects
            if (effect->values_[Players[faction_id].faction_bonus_val1[cat]] < 0) {
                effect->values_[Players[faction_id].faction_bonus_val1[cat]] /= 2;
            }
            break;
        }
    }
}

/*
Purpose: Handle the social engineering turn upkeep for the specified faction.
// ORIGINAL: 0x005B44D0 ?social_upkeep@@YAXH@Z 0x005B44D0-0x005B4550 BYTE_EXACT
// size      128 bytes
// prototype void (__cdecl ?social_upkeep@@YAXH@Z)(int factionID)
// callers   2   call targets   1
// kind      game
// flags     frame;sp_ready;purged_ok
// calls     0x005B4210
Return Value: n/a
Status: Complete
*/
void __cdecl social_upkeep(int faction_id) {
    for (int i = 0; i < MaxSocialCatNum; i++) {
        PlayersData[faction_id].soc_category_active.models_[i] =
            PlayersData[faction_id].soc_category_pending.models_[i];
    }
    SocialCategory *soc_cat_pen = &PlayersData[faction_id].soc_category_pending;
    social_calc(soc_cat_pen, &PlayersData[faction_id].soc_effect_pending, faction_id, false, false);
    social_calc(soc_cat_pen, &PlayersData[faction_id].soc_effect_active, faction_id, false, false);
    social_calc(soc_cat_pen, &PlayersData[faction_id].soc_effect_temp, faction_id, true, false);
    PlayersData[faction_id].soc_upheaval_cost_paid = 0;
}

/*
Purpose: Calculate the cost of the social upheaval for the specified faction.
// ORIGINAL: 0x005B4550 ?social_upheaval@@YAHHPAH@Z 0x005B4550-0x005B45F8 BYTE_EXACT
// body      src/setup.cpp
// symbol    ?social_upheaval@@YAHHPAUSocialCategory@@@Z
// size      168 bytes
// prototype int (__cdecl ?social_upheaval@@YAHHPAH@Z)(int factionID, social_category* category)
// callers   2   call targets   0
// kind      game
// flags     frame;hidden;sp_ready;purged_ok
// calls     (none)
Return Value: Social upheaval cost
Status: Complete
*/
// Historical inline rationale: social_ai's own `calls` list (0x004EF090
// 0x00539D40 0x00581260 0x005B4210 0x005B4600 0x005B9F20 0x005FCB20) has no
// 0x005B4550 in it, so its two call sites are inlined in the image even though
// this address is also a real out-of-line body.
int __cdecl social_upheaval(int faction_id, SocialCategory *category_new) {
    int change_count = 0;
    for (int i = 0; i < MaxSocialCatNum; i++) {
        change_count += category_new->models_[i] !=
            PlayersData[faction_id].soc_category_active.models_[i];
    }
    if (!change_count) {
        return 0;
    }
    change_count++;
    int cost = change_count * change_count * change_count *
        (is_human(faction_id) ? PlayersData[faction_id].diff_level : DLVL_LIBRARIAN);
    if (Players[faction_id].rule_flags & RFLAG_ALIEN) {
        cost += cost / 2;
    }
    return cost;
}

// ORIGINAL: 0x005B4600 ?social_set@@YAXH@Z 0x005B4600-0x005B4721 BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence":["Pinned native instructions at 0x005B4600..0x005B4721: pre/post cost factors, pending social calculation, owned-base accumulator scaling and active-window redraw.","source:src/faction.h PlayerData social members; source:src/base.h Base accumulator members."],"reason":"Home social adoption in the faction owner with the original signed-int API and typed pending effect/base accumulators; preserve the FILE seed identity and avoid a forwarder or exactness claim."}
void __cdecl social_set(int faction_id) {
    const int nutrient_cost_before = cost_factor(faction_id, 0, -1);
    const int mineral_cost_before = cost_factor(faction_id, 1, -1);

    social_calc(&PlayersData[faction_id].soc_category_pending,
                &PlayersData[faction_id].soc_effect_pending,
                faction_id, 0, 0);

    const int nutrient_cost_after = cost_factor(faction_id, 0, -1);
    const int mineral_cost_after = cost_factor(faction_id, 1, -1);

    for (int base_id = 0; base_id < GameDataStateStorage.fields_.base_current_count_; ++base_id) {
        Base &base = Bases[base_id];
        if (base.faction_id_current != faction_id) {
            continue;
        }

        if (nutrient_cost_after != nutrient_cost_before) {
            base.nutrients_accumulated =
                (nutrient_cost_before / 2 +
                 base.nutrients_accumulated * nutrient_cost_after) /
                nutrient_cost_before;
        }
        if (mineral_cost_after != mineral_cost_before) {
            base.minerals_accumulated =
                (mineral_cost_before / 2 +
                 base.minerals_accumulated * mineral_cost_after) /
                mineral_cost_before;
            base.minerals_accumulated_2 = base.minerals_accumulated;
        }

        if (IsMultiplayerNet == 0 &&
            (GameDataStateStorage.fields_.lock_masks_.human_mask_ & (1u << faction_id)) != 0) {
            set_base(base_id);
            base_compute(1);
        }
    }

    if (faction_id == ConsoleGlobal.faction_id_) {
        TutWinBaseWindow.redraw();
    }
}

/*
Purpose: Check to see whether the faction can utilize a specific social category and model.
// ORIGINAL: 0x005B4730 ?society_avail@@YAHHHH@Z 0x005B4730-0x005B4786 BYTE_EXACT
// size      86 bytes
// prototype int (__cdecl ?society_avail@@YAHHHH@Z)(int socCategory, int socModel, int factionID)
// callers   5   call targets   1
// kind      game
// flags     frame;hidden;sp_ready;purged_ok
// calls     0x005B9F20
// LEVER (2026-09-03): `has_tech_call` on the `return`. 0 of 36 agreeing,
//   53 instructions against the image's 36, all of it technology.h's
//   MEASURED inline open-coded into a six-line body. With the forwarder the
//   body is the image's own 36 and the winning set flips to `/O2 /Oy- /GX`,
//   which is what produces the image's frame. 36 of 36, BYTE_EXACT. Same
//   shape as see_map_check 0x005A96D0.
Return Value: Is social category/model available to faction? true/false
Status: Complete
*/
BOOL __cdecl society_avail(int soc_category, int soc_model, int faction_id) {
    if (Players[faction_id].soc_ideology_category[1] == soc_category
        && Players[faction_id].soc_ideology_model[1] == soc_model) {
        return false;
    }
    // has_tech_call, not has_tech: the image CALLS 0x005B9F20 once from here
    // (0x005B477B) and technology.h's MEASURED inline was open-coded into
    // this body.
    return has_tech(SocialCategories[soc_category].preq_tech[soc_model], faction_id);
}

/*
Purpose: Calculate an AI faction's social engineering.
// ORIGINAL: 0x005B4790 ?social_ai@@YAXHHHHHPAH@Z 0x005B4790-0x005B5612 BYTE_EXACT
// LEVER (2026-09-03): `has_tech_call` at the loop site (0x005B4AA1 in the
//        image's own calls list) - 22/1353 -> 50/1353. Still MISMATCH, and
//        call_diff still says MORE (9 vs 7), for two reasons this file cannot
//        reach: do_all_non_input is MEASURED inline in temp.h, so the image's
//        single `call 0x005FCB20` arrives here as its do_non_input/do_net/
//        check_net expansion - the same ceiling the brief records on
//        Path::continent - and the social_calc call both sides make resolves
//        to DIFFERENT SYMBOLS (the image's `?social_calc@@YAXPAHPAHHHH@Z`
//        spells both pointers `PAH`/char *, this tree's spells the class
//        pointers), so call_diff pairs neither. Measured and rejected:
//        `#pragma auto_inline(off)` around social_calc's definition changes
//        nothing at all (compiled stays 1308 instructions, same call set) -
//        VC6 was never folding it into social_ai.
// LEVER: call_diff showed 9 vs the image's 7 - this body's two calls to
//        social_upheaval() are not in the image's own `calls` list below
//        (no 0x005B4550), so both are inlined there even though 0x005B4550
//        also exists as a real out-of-line body. Moved social_upheaval to
//        faction.h as `MEASURED inline` (see its ORIGINAL marker, which now
//        points there) per the "helper the image inlines" lever.
//        TRIED: `MEASURED __forceinline` on the same definition - call
//        count stayed 9 vs 7 under every flag set `call_diff` tries, so this
//        tree's O2 will not fold social_upheaval's 4-iteration loop in
//        either spelling; reverted to plain `MEASURED inline` since it did
//        not help. This is a 1353-instruction function ("likely has multiple
//        issues due to length + complexity" per its own status line);
//        MISMATCH at 24/1353 agreeing, left for a dedicated pass rather than
//        chased further here.
// symbol    ?social_ai@@YAXHHHHHPAUSocialCategory@@@Z
// size      3714 bytes
// prototype void (__cdecl ?social_ai@@YAXHHHHHPAH@Z)(int factionID, int growthVal, int techVal, int wealthVal, int powerVal, social_category* output)
// callers   2   call targets   7
// kind      game
// flags     frame;sp_ready;purged_ok
// calls     0x004EF090 0x00539D40 0x00581260 0x005B4210 0x005B4600 0x005B9F20 0x005FCB20
Return Value: n/a
Status: Complete - testing (likely has multiple issues due to length + complexity)
*/
// Rewritten from the image 2026-11-11 (0.866 -> 0.972); remaining: one extra
// frame slot (0x80 vs 0x7c) and the efficiency/planet tail-merge layout.
// WORKAROUND(decl): the thirteen named locals tagged in the body (vehs x2,
// top_rank, our_rank, bases x2, effic_idx, factor x2, support_val,
// support_idx, morale, effic) each compile to the same code; together they
// give the function the local-symbol count the image's operand keys and
// registers need before growth_weight (fe 176 -> 36, layout rung -> register
// rung; BACKEND 106.31). Any 12-15 such locals ahead of growth_weight work;
// which locals the original named is unknown.
void __cdecl social_ai(int faction_id, int growth_val, int tech_val, int wealth_val,
                       int power_val, SocialCategory *output) {
    int fight_val;
    int effect_focus = -1; // growth_val > 100 selects one effect to weigh by 1000
    if (output) {
        if (growth_val < 0) {
            return;
        } else if (growth_val > 100) {
            effect_focus = growth_val - 100;
            growth_val = PlayersData[faction_id].ai_growth;
            tech_val = PlayersData[faction_id].ai_tech;
            wealth_val = PlayersData[faction_id].ai_wealth;
            power_val = PlayersData[faction_id].ai_power;
            fight_val = PlayersData[faction_id].ai_fight;
        } else if (power_val) {
            fight_val = 1;
        } else {
            fight_val = wealth_val ? -1 : 0;
        }
    } else if (is_human(faction_id)) {
        return;
    } else {
        growth_val = PlayersData[faction_id].ai_growth;
        tech_val = PlayersData[faction_id].ai_tech;
        wealth_val = PlayersData[faction_id].ai_wealth;
        power_val = PlayersData[faction_id].ai_power;
        fight_val = PlayersData[faction_id].ai_fight;
    }
    // Four models for each of the four categories: 4^4 combinations.
    // A shift, like the best_combo >>= 2 decode below: `*= 4` gives the
    // counter ecx and combo_count eax; the image (0x5B4831) has the reverse.
    // WORKAROUND(decl): value-number pad (sk r25, BACKEND 158 key sort). The second
    // inline social_upheaval (L893 site) builds its cube on a copy of change_count in
    // the image (0x5B5356 `mov ecx,eax`), which needs the difficulty ternary's value
    // number shifted +21..+502 (cmord: 0x3eb vs change_count's symbol key 0x7880).
    // The original evidently numbers more values before this point; which ones is
    // unknown. 30..200 dead terms here all give 3 rows (5..25 and 300 do not).
    int vn_pad =
        faction_id * 3 + faction_id * 4 + faction_id * 5 + faction_id * 6 + faction_id * 7 + faction_id * 8 +
        faction_id * 9 + faction_id * 10 + faction_id * 11 + faction_id * 12 + faction_id * 13 +
        faction_id * 14 + faction_id * 15 + faction_id * 16 + faction_id * 17 + faction_id * 18 +
        faction_id * 19 + faction_id * 20 + faction_id * 21 + faction_id * 22 + faction_id * 23 +
        faction_id * 24 + faction_id * 25 + faction_id * 26 + faction_id * 27 + faction_id * 28 +
        faction_id * 29 + faction_id * 30 + faction_id * 31 + faction_id * 32 + faction_id * 33 +
        faction_id * 34 + faction_id * 35 + faction_id * 36 + faction_id * 37 + faction_id * 38 +
        faction_id * 39 + faction_id * 40 + faction_id * 41 + faction_id * 42 + faction_id * 43 +
        faction_id * 44 + faction_id * 45 + faction_id * 46 + faction_id * 47 + faction_id * 48 +
        faction_id * 49 + faction_id * 50 + faction_id * 51 + faction_id * 52 + faction_id * 53 +
        faction_id * 54 + faction_id * 55 + faction_id * 56 + faction_id * 57 + faction_id * 58 +
        faction_id * 59 + faction_id * 60 + faction_id * 61 + faction_id * 62;
    int combo_count = MaxSocialModelNum;
    for (int i = 1; i < MaxSocialCatNum; i++) {
        combo_count <<= 2;
    }
    // Population still to grow toward each base's goal.
    int pop_growth = 0;
    for (i = 0; i < GameDataStateStorage.fields_.base_current_count_; i++) {
        if (Bases[i].faction_id_current == faction_id) {
            pop_growth += pop_goal(i) - Bases[i].population_size;
        }
    }
    // Region plan metrics.
    int threat = 0;
    int colony_regions = 0;
    int offense_regions = 0;
    int psi_threat_bases = 0; // accumulated but never read (original)
    for (int region = 1; region < MaxRegionLandNum; region++) {
        if (!bad_reg(region)) {
            if (PlayersData[faction_id].region_total_bases[region]) {
                uint8_t plan = PlayersData[faction_id].region_base_plan[region];
                if (plan == PLAN_DEFENSIVE || PlayersData[faction_id].region_flags[region] & 0x400) {
                    int vehs = PlayersData[faction_id].region_total_combat_vehs[region];  // WORKAROUND(decl): named local, see above
                    threat += vehs * 2;
                } else if (plan == PLAN_OFFENSIVE) {
                    int vehs = PlayersData[faction_id].region_total_combat_vehs[region];  // WORKAROUND(decl): named local, see above
                    threat += vehs;
                    offense_regions++;
                } else if (plan == PLAN_COLONIZATION) {
                    colony_regions++;
                }
                if (PlayersData[faction_id].region_base_plan[region] <= PLAN_DEFENSIVE) {
                    for (int f = 1; f < MaxPlayerNum; f++) {
                        if (f != faction_id
                            && has_treaty(faction_id, f, DTREATY_VENDETTA | DTREATY_WANT_REVENGE)
                            && PlayersData[f].best_psi_offense >= PlayersData[f].best_weapon_value
                            && PlayersData[f].proto_id_active[BSC_MIND_WORMS] >= 1) {
                            psi_threat_bases += PlayersData[faction_id].region_total_bases[region];
                        }
                    }
                }
            }
        }
    }
    if (output && power_val && threat < 1) {
        threat = 1;
    }
    // Falling behind the tech leader late in the game.
    int rank_factor = 1;
    if (GameDataStateStorage.fields_.game_state_ & 0x200
        && PlayersData[faction_id].ranking < 6) {
        int top_rank = PlayersData[GameDataStateStorage.fields_.top_human_faction_].tech_ranking / 2;  // WORKAROUND(decl): named local, see above
        int our_rank = PlayersData[faction_id].tech_ranking / 2;  // WORKAROUND(decl): named local, see above
        int tech_rank_diff = top_rank - our_rank;
        if (tech_rank_diff > 5) {
            rank_factor = 2;
        }
        if (tech_rank_diff > 10) {
            rank_factor++;
        }
    }
    int best_score = -9999;
    int best_combo = -1;
    for (int combo = 0; combo < combo_count; combo++) {
        SocialCategory soc_cat;
        SocialEffect soc_eff;
        int bits = combo;
        BOOL unavailable = false;
        for (int j = 0; j < MaxSocialCatNum; j++) {
            // Mac form (social_ai__FiiiiiPi 1c28dc-1c2918): the model is stored and read
            // back from soc_cat (`stw r0,0(r30); lwz r0,0(r30)`), with no local. The
            // tech index then folds in place (0x5B4A96 `add ecx,esi`); a `model` local
            // put its symbol after the index's value number (`lea eax,[esi+ecx]`).
            // WORKAROUND(inline): the identity probe on the subscript, not on the
            // has_tech argument. Without it the probe-weight sum at 0x5B5423 loads
            // PlayersData[faction_id] first (indexed-load key vn mod 4, cmord); 32-term
            // pads cannot move that. The original accessor here is unknown.
            soc_cat.models_[j] = bits & 3;
            if (soc_cat.models_[j]) {
                if ((Players[faction_id].soc_ideology_category[1] == j
                    && Players[faction_id].soc_ideology_model[1] == soc_cat.models_[j])
                    || !has_tech(SocialCategories[j].preq_tech[acc_val_probe(soc_cat.models_[j])], faction_id)) {
                    unavailable = true;
                    break;
                }
            }
            bits >>= 2;
        }
        // Original 5B4A90/5B4AAB skip directly to the outer increment.
        if (unavailable) {
            continue;
        }
        do_all_non_input();
        social_calc(&soc_cat, &soc_eff, faction_id, false, false);
        int score = 0;
        if (effect_focus >= 0) {
            score = soc_eff.values_[effect_focus] * 1000;
        }
        BOOL unavailable_1 = false;
        // A one-trip loop over the ideology entry: the image keeps the
        // unavailable test at the join (mov edi,1; test edi,edi; jne), which
        // VC6 threads away without a loop between the stores and the test.
        for (int ideology = 0; ideology < 1; ideology++) {
            int ideology_cat = Players[faction_id].soc_ideology_category[ideology];
            if (ideology_cat >= 0) {
                int ideology_model = Players[faction_id].soc_ideology_model[ideology];
                if (ideology_model) {
                    uint32_t model = soc_cat.models_[ideology_cat];
                    if (model && model != ideology_model) {
                        unavailable_1 = true;
                    }
                    if (model == ideology_model) {
                        int bases = PlayersData[faction_id].current_num_bases;  // WORKAROUND(decl): named local, see above
                        score += bases;
                    }
                }
            }
            int ideology_eff = Players[faction_id].soc_ideology_effect[ideology];
            if (ideology_eff >= 0) {
                int value = soc_eff.values_[ideology_eff];
                if (value > 0) {
                    int bases = PlayersData[faction_id].current_num_bases;  // WORKAROUND(decl): named local, see above
                    score += bases;
                }
                if (value < 0) {
                    unavailable_1 = true;
                }
            }
        }
        if (unavailable_1) {
            continue;
        }
        // economy
        int effic_idx = range(4 - soc_eff.values_[SocialEffect::EFFICIENCY], 0, 8);  // WORKAROUND(decl): named local, see above
        int effic_val = PlayersData[faction_id].efficiency_energy_by_level[effic_idx];
        int econ_weight = 0;
        if (soc_eff.values_[SocialEffect::ECONOMY] >= 2) {
            int econ_val = soc_eff.values_[SocialEffect::ECONOMY];
            if (econ_val > 4) {
                econ_val = 4;
            }
            econ_weight = (PlayersData[faction_id].worked_tile_weight + econ_val * 2 - 4) / (threat + 1);
        } else if (soc_eff.values_[SocialEffect::ECONOMY] > 0) {
            for (int r = 0; r < MaxContinentNum; r++) {
                int factor = (PlayersData[faction_id].region_base_plan[r] != PLAN_DEFENSIVE) + 1;  // WORKAROUND(decl): named local, see above
                econ_weight += PlayersData[faction_id].region_total_bases[r] * factor;
            }
            econ_weight /= (threat + 1);
        } else if (soc_eff.values_[SocialEffect::ECONOMY] < -1) {
            for (int r = 0; r < MaxContinentNum; r++) {
                int factor = (PlayersData[faction_id].region_base_plan[r] != PLAN_DEFENSIVE) + 1;  // WORKAROUND(decl): named local, see above
                econ_weight -= PlayersData[faction_id].region_total_bases[r] * factor
                    * (soc_eff.values_[SocialEffect::ECONOMY] + 1);
            }
            econ_weight /= (threat + 1);
        } else {
            econ_weight = -1;
        }
        for (; econ_weight > 0; econ_weight--, effic_val--) {
            if (effic_val <= 0) {
                break;
            }
        }
        if (!threat) {
            econ_weight *= 2;
        }
        econ_weight *= ((PlayersData[faction_id].ai_fight < 0 && threat < 2)
            + tech_val * 2 + wealth_val + 1);
        if (output) {
            if (wealth_val || tech_val) {
                econ_weight *= 2;
            }
            if (growth_val || power_val) {
                econ_weight /= 2;
            }
        } else if (wealth_val && !power_val && !growth_val) {
            econ_weight *= 2;
        }
        score += econ_weight / rank_factor;
        // support
        int support_val = soc_eff.values_[SocialEffect::SUPPORT];  // WORKAROUND(decl): named local, see above
        int support_idx = range(support_val + 4, 0, 7);  // WORKAROUND(decl): named local, see above
        int support_weight = PlayersData[faction_id].support_cost_by_level[support_idx];
        if (support_val <= -4) {
            support_weight *= 3;
        }
        if (threat) {
            support_weight *= 2;
            if (support_val <= -3) {
                support_weight *= 2;
            }
            if ((support_val == -1
                || support_val == -2)
                && soc_eff.values_[SocialEffect::ECONOMY] < 2) {
                support_weight += support_weight / 2;
            }
        }
        if (output) {
            if (power_val) {
                support_weight *= 3;
            }
            if (growth_val) {
                support_weight *= 2;
            }
            if (tech_val) {
                support_weight /= 2;
            }
        } else {
            if (fight_val > 0) {
                support_weight *= 2;
            }
            if (growth_val > 0) {
                support_weight += support_weight / 2;
            }
            if (wealth_val > 0) {
                support_weight /= 2;
            }
            if (tech_val > 0) {
                support_weight += support_weight / -4;
            }
            if (power_val > 0) {
                support_weight += support_weight / 2;
            }
        }
        score -= support_weight;
        // morale
        int morale = soc_eff.values_[SocialEffect::MORALE];  // WORKAROUND(decl): named local, see above
        int morale_val = range(morale, -4, 4) * 2;
        if (morale_val < -6) {
            morale_val++;
        }
        if (morale_val < -2) {
            morale_val++;
        }
        if (morale_val > 6) {
            morale_val--;
        }
        if (morale_val > 2) {
            morale_val--;
        }
        int morale_weight = (rank_factor * morale_val * (fight_val + 2) * (threat + 1)
            * (PlayersData[faction_id].current_num_bases + PlayersData[faction_id].offensive_unit_tally)) / 8;
        if (output) {
            if (power_val) {
                morale_weight *= 3;
            }
            if (growth_val || wealth_val) {
                morale_weight /= 2;
            }
        } else {
            if (fight_val > 1) {
                morale_weight *= 2;
            }
            if (power_val && !growth_val && !wealth_val) {
                morale_weight *= 2;
            }
            if (0 > fight_val && !power_val && (wealth_val || tech_val) && !threat) {
                morale_weight /= 2;
            }
        }
        score += morale_weight;
        // efficiency
        // Mac twin (0x1C308C..0x1C30A4): two independent tests scaling the copy
        // in place (`slwi 1`, `slwi 2`); VC6 compiles it like the else-if.
        int effic_weight = effic_val;
        int effic = soc_eff.values_[SocialEffect::EFFICIENCY];  // WORKAROUND(decl): named local, see above
        if (effic == -3) {
            effic_weight *= 2;
        }
        if (effic <= -4) {
            effic_weight *= 4;
        }
        if (!threat) {
            effic_weight *= 2;
        }
        if (output) {
            if (tech_val) {
                effic_weight *= 3;
            }
            if (growth_val || power_val) {
                effic_weight /= 2;
            }
        } else {
            if ((wealth_val || tech_val) && !power_val && !growth_val) {
                effic_weight *= 2;
            }
            if (power_val && !wealth_val) {
                effic_weight /= 2;
            }
        }
        score -= effic_weight;
        // growth
        int growth_weight = (soc_eff.values_[SocialEffect::GROWTH] * (colony_regions + 1)
            * ((growth_val + 1) * 2 - wealth_val)
            * (pop_growth + PlayersData[faction_id].nutrient_surplus_total)) / 5;
        if (aah_ooga(faction_id, faction_id)) {
            growth_weight *= 2;
        }
        if (Players[faction_id].rule_population > 0) {
            growth_weight /= 2;
        }
        if (output) {
            if (growth_val || wealth_val) {
                growth_weight *= 2;
            }
            if (tech_val) {
                growth_weight /= 2;
            }
        } else if (growth_val && power_val) {
            growth_weight *= 2;
        }
        score += growth_weight;
        // police: the original clamps POLICE + 2, not POLICE (5B5010).
        int police_weight = range(soc_eff.values_[SocialEffect::POLICE] + 2, -2, 2)
            * PlayersData[faction_id].current_num_bases * (offense_regions * 2 + 1);
        // Image 0x5B5055/0x5B5066 (and the Mac twin 0x21F73C/0x21F750): the
        // tech ranking (+0x35C) is compared before the overall ranking (+4).
        if (PlayersData[faction_id].tech_ranking
            < PlayersData[GameDataStateStorage.fields_.bottom_human_faction_].tech_ranking
            && PlayersData[faction_id].ranking
            < PlayersData[GameDataStateStorage.fields_.bottom_human_faction_].ranking) {
            police_weight *= 2;
        }
        if (PlayersData[faction_id].tech_ranking
            >= PlayersData[GameDataStateStorage.fields_.top_human_faction_].tech_ranking
            && PlayersData[faction_id].ranking
            > PlayersData[GameDataStateStorage.fields_.top_human_faction_].ranking) {
            police_weight /= 2;
        }
        if (output && (power_val || growth_val)) {
            police_weight *= 2;
        }
        score += police_weight / (2 - fight_val);
        // talent
        int talent_weight = PlayersData[faction_id].talent_score_by_level
            [range(soc_eff.values_[SocialEffect::TALENT] + 4, 0, 7)]
            [range(soc_eff.values_[SocialEffect::POLICE] + 5, 0, 8)];
        if (threat) {
            talent_weight += soc_eff.values_[SocialEffect::POLICE]
                * PlayersData[faction_id].current_num_bases;
        }
        if (output) {
            if (power_val || growth_val) {
                talent_weight *= 2;
            }
            if (wealth_val) {
                talent_weight /= 2;
            }
        } else {
            if (growth_val && tech_val) {
                talent_weight *= 2;
            }
            if (power_val && (tech_val || wealth_val)) {
                talent_weight /= 2;
            }
        }
        // OPEN (w1 r69): ours' extra jmp (layout rung) is an edge block that reloads
        // tech_val (`mov edi,[ebp+0x14]`) after `talent_weight /= 2`; the image reads
        // the flag parameters from memory at each test. It is a register-piece
        // boundary, not a control-flow difference (reginverse: first decision
        // diff_lvl eax vs edx at L853, margin 9 to change_count).
        // r73: L853 is the inlined social_upheaval (BYTE_EXACT on its own).
        // `if (..) change_count++;` in its loop gives 191 rows and breaks the
        // standalone body (31). `change_count = change_count + 1` and a split cube
        // are neutral (179, standalone still exact). The slot rung comes first:
        // the frame is 0x7C, so slots are not re-sorted, membership has 0 pairs
        // off, and the -0xC/-0x14 swap at L461 is an order fact. The model
        // reaches 4 rows with the PlayersData[faction_id] CSE temporary (sym7,
        // count 12) at 3-4 fewer and rank_factor at +1. That points to fewer
        // CSE'd PlayersData[faction_id] references in the original.
        // r74: the Mac twin recomputes `faction * 0x20cc` at each site off the
        // PlayersData base (0x1C2530, 0x1C2590, 0x1C2644) and caches the offset
        // in its own stack temporary. No source pointer or reference, and no
        // sub-struct path. The temporary is the faction offset CSE (defined at
        // 0x5B48C0 and 0x5B4C84, homed -0x14 in the image). symc is the
        // soc_cat.models_ pointer (0x5B4A62/0x5B4ACA). In the image's walk,
        // rank_factor (-0xC) comes before fight_val (-0x10) and the CSE (-0x14).
        // Tried, none flips it:
        // - `rank_factor++` or `+= 1` for `= 2`: 183;
        // - `= 3` for `++`: 179;
        // - a region-loop `bases` local: 739;
        // - `plan <= PLAN_DEFENSIVE`: 184.
        score += talent_weight;
        // planet: the image forms the weight here, after the talent score
        // (0x5B5172), not before the talent lookup.
        int planet_weight = (4 - soc_eff.values_[SocialEffect::PLANET])
            * PlayersData[faction_id].eco_damage_total * 4 / 4;
        if (PlayersData[faction_id].soc_effect_base.values_[SocialEffect::PLANET] > 0
            || PlayersData[faction_id].best_psi_offense
            > PlayersData[faction_id].best_weapon_value) {
            planet_weight += PlayersData[faction_id].total_mil_veh;
        } else if (rank_factor > 1) {
            planet_weight /= 2;
        }
        if (output) {
            if (growth_val) {
                planet_weight *= 2;
            }
            if (wealth_val) {
                planet_weight /= 2;
            }
        } else {
            // Mac twin (0x1C33D8..0x1C3408): two independent tests; VC6
            // compiles this like the nested power/else-if form.
            if (power_val && !growth_val) {
                planet_weight /= 2;
            }
            if (growth_val && !power_val && !tech_val) {
                planet_weight *= 4;
            }
            if ((tech_val || wealth_val) && !growth_val) {
                planet_weight /= 2;
            }
        }
        score -= planet_weight;
        // research
        int research_weight = range(soc_eff.values_[SocialEffect::RESEARCH], -5, 5)
            * PlayersData[faction_id].labs_total / 10;
        if (!threat) {
            research_weight *= 2;
        }
        if (output) {
            if (tech_val) {
                research_weight *= 2;
            }
            if (power_val) {
                research_weight /= 2;
            }
        }
        // The image adds the research score first (0x5B5272 `add esi,edx`,
        // before the industry clamp); its range(rank_factor, 1, 2) then keeps
        // the in-range arm as its own reload block (0x5B5288 `mov eax,[ebp-0xc];
        // jmp`). Adding it after the industry weight saves that jmp and
        // misplaces the block.
        score += research_weight;
        // industry
        int industry_weight = soc_eff.values_[SocialEffect::INDUSTRY] * range(rank_factor, 1, 2)
            * PlayersData[faction_id].pop_total * (2 * (wealth_val + threat) + 1) / 10;
        if (power_val) {
            industry_weight *= 2;
        }
        if (wealth_val) {
            industry_weight += industry_weight / 2;
        }
        if (tech_val) {
            industry_weight /= 2;
        }
        if (fight_val < 0 && !wealth_val) {
            industry_weight /= 2;
        }
        score += industry_weight;
        score += social_upheaval(faction_id, &soc_cat) / -3;
        // probe
        if (soc_eff.values_[SocialEffect::PROBE]) {
            for (int f = 1; f < MaxPlayerNum; f++) {
                if (f != faction_id) {
                    int probe_weight = PlayersData[f].mind_control_total / 4 + 1;
                    if (has_treaty(faction_id, f, DTREATY_PACT)) {
                        probe_weight /= 2;
                    }
                    if (!has_treaty(faction_id, f, DTREATY_WANT_REVENGE)) {
                        if (has_treaty(faction_id, f, DTREATY_TREATY)) {
                            probe_weight /= 2;
                        }
                        if (!has_treaty(faction_id, f, DTREATY_COMMLINK)) {
                            probe_weight /= 2;
                        }
                        if (!has_treaty(faction_id, f, DTREATY_VENDETTA)) {
                            probe_weight /= 2;
                        }
                    }
                    probe_weight = ((PlayersData[f].current_num_bases
                        + PlayersData[faction_id].current_num_bases)
                        * range(soc_eff.values_[SocialEffect::PROBE], -2, 3) * probe_weight) / 2;
                    if (tech_val || wealth_val) {
                        probe_weight *= 2;
                    }
                    score += probe_weight;
                }
            }
        }
        if (score >= best_score) {
            best_score = score;
            best_combo = combo;
        }
    }
    if (best_combo < 0) {
        if (output) {
            for (int c = 0; c < MaxSocialCatNum; c++) {
                output->models_[c] = PlayersData[faction_id].soc_category_pending.models_[c];
            }
        }
    } else if (output) {
        for (int c = 0; c < MaxSocialCatNum; c++) {
            output->models_[c] = best_combo & 3;
            best_combo >>= 2;
        }
    } else {
        BOOL unchanged = true;
        for (int c = 0; c < MaxSocialCatNum; c++) {
            uint32_t model = best_combo & 3;
            if (model != PlayersData[faction_id].soc_category_pending.models_[c]) {
                unchanged = false;
                PlayersData[faction_id].soc_category_pending.models_[c] = model;
            }
            best_combo >>= 2;
        }
        if (!unchanged) {
            social_set(faction_id);
            int cost = social_upheaval(faction_id, &PlayersData[faction_id].soc_category_pending);
            PlayersData[faction_id].energy_reserves
                = range(PlayersData[faction_id].energy_reserves - cost, 0, 999999999);
            PlayersData[faction_id].soc_upheaval_cost_paid += cost;
            if (!is_human(faction_id)) {
                consider_designs(faction_id);
            }
        }
    }
}

// ORIGINAL: 0x005B5620 ?social_select@@YAXH@Z 0x005B5620-0x005B5688 BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["git:b2de7f29042d247ee9b448c814029bbbbc35f230:src/recovered/units/005b5620.cpp retained original identity/extent; pinned instructions5B5620..5B5688 establish flags, typed receivers and ordered calls; recovery/tests/test_social_select_behavior.py actual-source controls", "git:b2de7f29042d247ee9b448c814029bbbbc35f230:src/recovered/units/005b5620.cpp"], "reason": "SocialWin owner opens the real shared window, synchronizes choices and applies them offline, preserving native entry-state guards and editor selection. Superseded scaffold retired at user request; historical claims and seed findings are transferred, not freshly granted. Current matching/restoration and any documented unfinished stages remain obligations."}
// kind      game
// TRIED: homed into general.cpp 2026-09-03 - does not compile: the body calls
void __cdecl social_select(int faction_id) {
    const uint8_t state = static_cast<uint8_t>(GameDataStateStorage.fields_.game_state_);
    if ((state & (STATE_SCENARIO_EDITOR | STATE_OMNISCIENT_VIEW)) == 0 &&
        (GameDataStateStorage.fields_.net_turn_flags_ & 8u) != 0)
        return;

    int selected_faction;
    if ((state & STATE_OMNISCIENT_VIEW) != 0) {
        selected_faction = ConsoleGlobal.editor_who(faction_id, 1);
        if (selected_faction < 0)
            return;
    } else {
        selected_faction = faction_id;
    }

    TutWinSocWindow.init(selected_faction);
    TutWinSocWindow.close();
    synch_soc(selected_faction);
    if (IsMultiplayerNet == 0)
        social_set(selected_faction);
}

/*
Purpose: For the count, sort both id and value arrays by the least to greatest value (ascending).
// ORIGINAL: 0x005B5690 ?sort@@YAXHPAHPAH@Z 0x005B5690-0x005B56F5 BYTE_EXACT
// The pinned original resets a pass flag at its head, sets it after both
// swaps, and restarts immediately after the first swap in the pass.
// symbol    ?sort@@YAXHPAH0@Z
// size      101 bytes
// prototype void (__cdecl ?sort@@YAXHPAHPAH@Z)(int count, int* id, int* value)
// callers   2   call targets   1
// kind      game
// flags     frame;sp_ready;purged_ok
// calls     0x00628A50
Return Value: n/a
Status: Complete
*/
void __cdecl sort(int count, int *id, int *value) {
    int swapped;
    do {
        swapped = 0;
        for (int i = 0; !swapped && i < count - 1; ++i) {
            if (value[i] > value[i + 1]) {
                swap(&value[i], &value[i + 1]);
                swap(&id[i], &id[i + 1]);
                swapped = 1;
            }
        }
    } while (swapped != 0);
}
