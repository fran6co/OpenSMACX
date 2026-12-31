// Per-vehicle enemy movement, using genuine source-owned game APIs.
#include "stdafx.h"
#include "win.h"

enum CombatMoveWeight {
    SupportWeight = 4,
    CrowdingPenalty = 2,
    TransportCrowdingPenalty = 8,
    ZocDefenseWeight = 2,
    BaseDefenseWeight = 8,
    MinAttackOdds = 8,
    FungusNativeBonus = 256,
    FungusMoveBonus = 8,
    FungusMovePenalty = 256
};

#include "crt_random.h"
#include "base.h"
#include <stddef.h>
#include "game.h"
#include "xpops.h"
#include "probe.h"
#include "path.h"
#include "technology.h"
#include "general.h"
#include "stack_query.h"
#include "terraforming.h"
#include "netmsg.h"
#include "veh.h"
#include "alpha.h"
#include "base_port.h"
#include <stdlib.h>
#include "netdaemon.h"
#include <string.h>
#include "faction_agenda.h"
#include "council.h"
#include "console_commands.h"
#include "video.h"
#include "map.h"
#include "path_inline.h"

static const int SupplyIntactBonus = 8;
static const int FungusTileBonus = 8;
static const int MonolithTileBonus = 8;
static const int ExploreDistanceWeight = 2;
static const int UnsettledLandBonus = 8;
static const int ForeignTilePenalty = 6;
static const int NonpolarSiteBonus = 4;

const unsigned int BombardableImprovements = BIT_MINE | BIT_SOLAR_TIDAL | BIT_BUNKER | BIT_FARM
    | BIT_FOREST | BIT_THERMAL_BORE | BIT_SENSOR_ARRAY;

/*
Purpose: Direct the unit to start moving automatically towards the specified tile.
// ORIGINAL: 0x00560AD0 ?go_to@@YAXHDHH@Z 0x00560AD0-0x00560B25 BYTE_EXACT
// size      85 bytes
// prototype void (__cdecl ?go_to@@YAXHDHH@Z)(int vehID, int8 type, int xCoord, int yCoord)
// callers   1   call targets   0
// kind      game
// flags     frame;hidden;sp_ready;purged_ok
// calls     (none)
Return Value: n/a
Status: Complete
*/
void __cdecl go_to(int veh_id, char type, int x, int y) {
    Vehs[veh_id].order = ORDER_MOVE_TO;
    Vehs[veh_id].move_to_ai_type = type;
    Vehs[veh_id].waypoint_x[0] = (short)x;
    Vehs[veh_id].waypoint_y[0] = (short)y;
    if (VehPrototypes[Vehs[veh_id].proto_id].plan == PLAN_COLONIZATION) {
        Vehs[veh_id].terraforming_turns = 0;
    }
}

/*
Purpose: Determine ideal non-offense (defense, combat, recon) unit count for the specified base.
// ORIGINAL: 0x00560B30 ?garrison_check@@YAHH@Z 0x00560B30-0x00560D30 BYTE_EXACT
// size      512 bytes
// prototype int (__cdecl ?garrison_check@@YAHH@Z)(int baseID)
// callers   4   call targets   3
// kind      game
// flags     frame;sp_ready;purged_ok
// calls     0x0050BA00 0x005AC060 0x005C8BA0
// LEVER: deleted the `BOOL is_obj = is_objective(base_id);` local and wrote
//        is_objective(base_id) at both use sites - the image calls
//        0x5AC060 (is_objective) twice, not once with a cached result. Best
//        similarity 0.763 -> 0.809; agreeing count unchanged at 4/170. The
//        bitmask() half of the evidence (has_fac_built folding to a byte
//        test) is the documented systemic gap - TRIED on has_fac
//        base.cpp:104 - and not fixable here.
// LEVER: that gap IS fixable here, for this one site - the FAC_HEADQUARTERS
//        test has a LITERAL facility id, so routing it through
//        has_fac_built_call forces the real `call 0x50ba00` the image makes
//        (base_making/pop_goal/population_limit's lever). Compiled body
//        159 -> 167 instructions against the image's 170, differing runs
//        26 -> 19. NOTE the same lever is the WRONG way round in
//        value_of_base (0x0054CB50): its `has_fac_built(fac, base_id)` has
//        a RUNTIME fac, and forcing the call there costs 3 instructions and
//        5 more differing runs - reverted.
Return Value: Amount of non-offensive units needed (1-10)
Status: Complete
*/
int __cdecl garrison_check(int base_id) {
    unsigned int faction_id = Bases[base_id].faction_id_current;
    int region = region_at(Bases[base_id].x, Bases[base_id].y);
    int sp_count = 0;
    for (int project = 0; project < MaxSecretProjectNum; project++) {
        if (base_project(project) == base_id) {
            sp_count++;
        }
    }
    int garrison = (sp_count + 2) / 3 + (Bases[base_id].population_size + 1) / 4 + 1;
    if (has_fac(FAC_HEADQUARTERS, base_id, 0)
        || bit_at(Bases[base_id].x, Bases[base_id].y) & BIT_DOUBLE_SEA
        || is_objective(base_id)) {
        garrison++;
    }
    if (is_objective(base_id) && PlayersData[faction_id].flags & PFLAG_STRAT_DEF_OBJECTIVES) {
        garrison++;
    }
    if (PlayersData[faction_id].region_base_plan[region] == PLAN_COLONIZATION) {
        garrison--;
    }
    int faction_id_sea = zoc_sea(Bases[base_id].x, Bases[base_id].y, faction_id) - 1;
    if (faction_id_sea > 0
        && (has_treaty(faction_id, faction_id_sea, DTREATY_VENDETTA | DTREATY_WANT_REVENGE)
        || has_treaty(faction_id_sea, faction_id, DTREATY_WANT_REVENGE)
        || PlayersData[faction_id_sea].integrity_blemishes >= 4)) {
        garrison++;
    }
    int support = PlayersData[faction_id].soc_effect_pending.values_[SocialEffect::SUPPORT];
    if (support <= -4) {
        garrison--;
    }
    if (support <= -3 && garrison > 2) {
        garrison--;
    }
    return range(garrison, 1, 10);
}

/*
Purpose: Determine the number of defensive units needed to protect the specified base.
// ORIGINAL: 0x00560D30 ?defensive_check@@YAHH@Z 0x00560D30-0x00560D4D BYTE_EXACT
// size      29 bytes
// prototype int (__cdecl ?defensive_check@@YAHH@Z)(int baseID)
// callers   2   call targets   1
// kind      game
// flags     frame;hidden;sp_ready;purged_ok
// calls     0x00560B30
Return Value: Amount of defensive units needed (1-8)
Status: Complete
*/
int __cdecl defensive_check(int base_id) {
    int defenses = garrison_check(base_id);
    if (defenses > 5) {
        defenses--;
    }
    if (defenses > 2) {
        defenses--;
    }
    return defenses;
}

/*
Purpose: Determine the ideal unit count to protect a faction's bases in the specified land region.
// ORIGINAL: 0x00560D50 ?guard_check@@YAHHH@Z 0x00560D50-0x00560DC3 BYTE_EXACT
// LEVER: `plan_region` as `unsigned int` forced the image's byte load into a
//        zero-extend (`xor edx,edx; mov dl,...`) followed by 32-bit `cmp edx,N`;
//        the field is `unsigned char region_base_plan[128]`, and typing the local
//        `unsigned char` drops the `xor` and compares `dl` directly, matching the
//        image byte-for-byte. Also needed `--flags` with `/Oy-` to see the kept
//        frame pointer - the tool's own default flag set omits it.
// size      115 bytes
// prototype int (__cdecl ?guard_check@@YAHHH@Z)(int factionID, int region)
// callers   1   call targets   0
// kind      game
// flags     frame;sp_ready;purged_ok
// calls     (none)
Return Value: Amount of non-offensive units needed to guard region
Status: Complete
*/
int __cdecl guard_check(int faction_id, int region) {
    if (region >= MaxRegionLandNum) {
        return 0;
    }
    int factor = 2 - PlayersData[faction_id].ai_fight;
    unsigned char plan_region = PlayersData[faction_id].region_base_plan[region];
    if (plan_region == PLAN_COLONIZATION) {
        factor += 2;
    } else if (plan_region == PLAN_DEFENSIVE) {
        factor = 1; // 1-1 unit per base ratio
    }
    if (PlayersData[faction_id].flags & PFLAG_STRAT_DEF_OBJECTIVES) {
        factor = 1; // 1-1 unit per base ratio
    }
    return (PlayersData[faction_id].region_total_bases[region] + factor - 1) / factor;
}

/*
Purpose: Calculate specified faction's best available weapon and armor ratings as well as the
         fastest moving ground Veh chassis. Compare these capabilities to faction's best opponent
         capabilities based on current diplomacy.
// ORIGINAL: 0x00560DD0 ?enemy_capabilities@@YAXH@Z 0x00560DD0-0x00561076 BYTE_EXACT
// LEVER: call_diff showed this tree FEWER (8 vs 9) - the image calls
//        veh_avail(BSC_MIND_WORMS,...) TWICE, once for the best_psi_offense
//        ternary and again for best_psi_defense, rather than caching the
//        result in one `has_worms` local and reusing it. Un-cached both call
//        sites to match. Also every "keep the running max" comparison in the
//        function compiles non-strict in the image (`jl`/`jg` skip-the-store,
//        i.e. store on >=/<=) where this tree had strict `>`/`<`: fixed
//        weap_val/best_psi_offense, weap_val/best_weapon_value, arm_val/
//        best_psi_defense, arm_val/best_armor_value, Chassis[i].speed/
//        best_land_speed, and all five enemy_best_X vs PlayersData[j].best_X
//        comparisons in the closing loop (storing the same value back on a
//        tie is behaviourally inert, so this only affects codegen). Moved
//        0.430 -> 0.606 similar at the winning flag set. Remaining
//        divergence is the closing loop's has_treaty(i,j,*) reuse: the image
//        loads `PlayersData[i].diplo_treaties[j]` ONCE and reuses the byte
//        for all four DTREATY_* bit tests plus a `+=4`-per-j pointer walk;
//        this tree's O2 recomputes the address per has_treaty() call site -
//        register/CSE allocation, not chased per the no-register-only rule.
// LEVER (2026-09-03): both of those "register/CSE" residuals were the two
//        inlined helpers, and both closed. 18/210 (0.711 at the recorded
//        /O1 set) -> 133/210 at the DEFAULT /O2 /Gy /GR- /Oy- /GX:
//        (1) has_tech_call in all three loops - the image CALLS 0x005B9F20
//        three times, and technology.h's MEASURED inline was open-coded at
//        every site (measured 133/210 under /Ob0 /O2 BEFORE the switch,
//        which is what named the inline as the defect); (2) the closing
//        loop's four has_treaty() calls are now ONE read of
//        `PlayersData[i].diplo_treaties[j]` into a local with the DTREATY_*
//        tests applied to it, which is exactly what the image's single load
//        and byte reuse is. First divergence moved from instruction 4 to
//        126. Remaining: the closing loop's register roles and the
//        `+=4`-per-j pointer walk.
// size      678 bytes
// prototype void (__cdecl ?enemy_capabilities@@YAXH@Z)(int factionID)
// callers   3   call targets   4
// kind      game
// flags     frame;sp_ready;purged_ok
// calls     0x0057D270 0x0057D2E0 0x005B9F20 0x005BA910
Return Value: n/a
Status: Complete - testing / WIP
*/
void __cdecl enemy_capabilities(int faction_id) {
    PlayersData[faction_id].best_psi_offense = veh_avail(BSC_MIND_WORMS, faction_id, -1)
        ? weap_strat(WPN_PSI_ATTACK, faction_id) : 0;
    PlayersData[faction_id].best_weapon_value = 1;
    // has_tech_call, not has_tech, in all three loops: the image CALLS
    // 0x005B9F20 at 0x00560E2F / 0x00560EC1 / 0x00560F20 rather than
    // open-coding the preq walk, so /Ob0 (which stops technology.h's
    // MEASURED inline) agrees with the image on 133 of 210 instructions
    // where plain /O2 manages 33.
    int i;
    for (i = 0; i < MaxWeaponNum; i++) {
        if (has_tech(Weapon[i].preq_tech, faction_id) && Weapon[i].offense_rating < 99) {
            int weap_val = weap_strat(i, faction_id);
            if (Weapon[i].offense_rating < 0 && weap_val
                >= PlayersData[faction_id].best_psi_offense) {
                PlayersData[faction_id].best_psi_offense = weap_val;
            }
            if (weap_val >= PlayersData[faction_id].best_weapon_value) {
                PlayersData[faction_id].best_weapon_value = weap_val;
            }
        }
    }
    PlayersData[faction_id].best_psi_defense = veh_avail(BSC_MIND_WORMS, faction_id, -1)
        ? arm_strat(ARM_PSI_DEFENSE, faction_id) : 0;
    PlayersData[faction_id].best_armor_value = 1;
    for (i = 0; i < MaxArmorNum; i++) {
        if (has_tech(Armor[i].preq_tech, faction_id)) {
            int arm_val = arm_strat(i, faction_id);
            if (Armor[i].defense_rating < 0 && arm_val >= PlayersData[faction_id].best_psi_defense) {
                PlayersData[faction_id].best_psi_defense = arm_val;
            }
            if (arm_val >= PlayersData[faction_id].best_armor_value) {
                PlayersData[faction_id].best_armor_value = arm_val;
            }
        }
    }
    PlayersData[faction_id].best_land_speed = 1;
    for (i = 0; i < MaxChassisNum; i++) {
        if (has_tech(Chassis[i].preq_tech, faction_id) && Chassis[i].triad == TRIAD_LAND) {
            if (Chassis[i].speed >= PlayersData[faction_id].best_land_speed) {
                PlayersData[faction_id].best_land_speed = Chassis[i].speed;
            }
        }
    }
    PlayersData[faction_id].enemy_best_land_speed = 0;
    PlayersData[faction_id].enemy_best_armor_value = 0;
    PlayersData[faction_id].enemy_best_weapon_value = 0;
    PlayersData[faction_id].enemy_best_psi_defense = 0;
    PlayersData[faction_id].enemy_best_psi_offense = 0;
    for (int pass = 0; pass < 4 && !PlayersData[faction_id].enemy_best_weapon_value; pass++) {
        // 1st pass: vendetta, no treaty, has commlink
        // 2nd pass: no treaty, has commlink
        // 3rd pass: has commlink
        // 4th pass: any non-pact faction
        for (int j = 1; j < MaxPlayerNum; j++) {
            if (j == faction_id) continue;
            if (has_treaty(faction_id, j, DTREATY_PACT)) continue;
            if (pass == 0 && !has_treaty(faction_id, j, DTREATY_VENDETTA)) continue;
            if (pass <= 1 && has_treaty(faction_id, j, DTREATY_TREATY)) continue;
            if (pass <= 2 && !has_treaty(faction_id, j, DTREATY_COMMLINK)) continue;
            {
                int best = PlayersData[faction_id].enemy_best_weapon_value;
                const int other = PlayersData[j].best_weapon_value;
                if (best <= other) best = other;
                PlayersData[faction_id].enemy_best_weapon_value = best;
            }
            {
                int best = PlayersData[faction_id].enemy_best_armor_value;
                const int other = PlayersData[j].best_armor_value;
                if (best <= other) best = other;
                PlayersData[faction_id].enemy_best_armor_value = best;
            }
            {
                int best = PlayersData[faction_id].enemy_best_land_speed;
                const int other = PlayersData[j].best_land_speed;
                if (best <= other) best = other;
                PlayersData[faction_id].enemy_best_land_speed = best;
            }
            {
                int best = PlayersData[faction_id].enemy_best_psi_offense;
                const int other = PlayersData[j].best_psi_offense;
                if (best <= other) best = other;
                PlayersData[faction_id].enemy_best_psi_offense = best;
            }
            {
                int best = PlayersData[faction_id].enemy_best_psi_defense;
                const int other = PlayersData[j].best_psi_defense;
                if (best <= other) best = other;
                PlayersData[faction_id].enemy_best_psi_defense = best;
            }
        }
    }
}

// ORIGINAL: 0x00561080 ?enemy_strategy@@YAXH@Z 0x00561080-0x00564888 BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned 0x00561080..0x00564888 instructions drive genuine PlayersData, Base, Veh, Map, Goal and Continent accesses; preserve original arithmetic, branch ordering and state mutations.", "The entry reset does not clear region_total_offensive_vehs; the later region 1..127 clear leaves index zero intact. Preserve the original prior-value behavior.", "Historical seed caution about scaled pointer indices remains above; former UNBLOCKER: cross-check indexed/scaled fields against pinned address and relocation evidence, not decompiler index arithmetic. No exactness or full-game acceptance claim."], "reason": "Complete typed faction strategy owner; source separation does not assert an original translation-unit boundary."}
// DEFERRED: this is the AI military-planning engine (single `int factionID` param), not a UI or I/O function - 4239 instructions, 1875 Ghidra lines, frame 0x288 bytes (moderate: real locals, no giant embedded C++ object graph the way the Popup/Dialogs-heavy addresses in this batch have). Its call list is the opposite shape from goody_box/game_data: LOW repetition, many DISTINCT one- or two-off calls (?stack_check@@ 17x is the only high-frequency one; ?add_goal@@ 7x; then base_at/veh_at/weap_val/veh_cargo/is_coast/ has_abil/garrison_check/zoc_sea/weap_strat/wants_to_attack/ veh_kill/terraform_cost/stack_fix/planet_buster/kill/contiguous/ bitmask each 1-5x, plus 20x _abs). That is the same risk profile as tech_achieved (0x005BB000, deferred earlier in this batch for a confirmed hand-arithmetic error on scaled-pointer-index field offsets) rather than game_data's or goody_box's - bespoke per-site reasoning, not a mechanically repeatable pattern, so the same caution applies: a first hand pass is exactly where a wrong PlayersData/base/veh field offset would compile clean and be wrong.
void __cdecl enemy_strategy(int faction_id) {
    // One region variable for the unit census, the region pass and the unit assignment pass
    // (image [ebp-0x10]; sv2 r81).
    int region;
    int goal_priority;
    // The base and goal searches share the best value and winner slots.
    // The bridge search also uses the value slot ([ebp-0x20]) for its maximum.
    // The bridge x cursor and later winning indices share [ebp-0x18]
    // with the earlier faction scan.
    int winner;
    // Only plan 9 overwrites the ocean test
    // with a home-base choice before the final test for plans 0 through 7.
    int best_value, j;
    int index;
    // [ebp-0x2c] holds the vehicle triad, regional path test and goal distance in turn.
    int movement;
    // The census, target search and goal lookups reuse the index at [ebp-0x30].
    int search_id;
    int y, base_id, veh_id;
    int map_x, proto_id, plan;
    int colony_count = 0;
    int transports = 0;
    int transport_cap = 2;

    PlayersData[faction_id].total_mil_veh = 0;
    PlayersData[faction_id].current_num_bases = 0;
    PlayersData[faction_id].mil_strength_1 = 0;
    PlayersData[faction_id].mil_strength_2 = 0;
    PlayersData[faction_id].pop_total = 0;
    PlayersData[faction_id].naval_census_packed = 0;
    PlayersData[faction_id].planet_busters = 0;
    PlayersData[faction_id].target_assault_units = 0;
    PlayersData[faction_id].target_assault_flags = 0;
    int attackers = 0;
    // Shared scratch variables. `value` carries the amount roles (defence margin, former
    // distance, force value, target mode, transport count, threat level, good tiles, growth
    // flag, region score); `k` both prototype loops and the bridge row stride; `index`, `veh_id`, `i`, `j`, `best_value`
    // and `movement` each take one or two more short roles below. Evidence: the image needs
    // 16 fewer local records before the bridge search for 0x563265 and 0x563361 (ty must be
    // numbered after MapLongitude). Which variable carries which role is not witnessed.
    int i, value, k;
    for (region = 0; region < 128; region++) {
        PlayersData[faction_id].region_total_combat_vehs[region] = 0;
        PlayersData[faction_id].region_total_bases[region] = 0;
        PlayersData[faction_id].region_force_rating[region] = 0;
        // Every 16th turn (staggered per region) the retained bit 8 clears too.
        PlayersData[faction_id].region_flags[region] &=
            ((GameDataStateStorage.fields_.turn_current_num_ + faction_id + region) & 0xF) ? 8 : 0;
    }
    for (proto_id = 0; proto_id < 512; proto_id++) {
        PlayersData[faction_id].proto_id_active[proto_id] = 0;
        PlayersData[faction_id].proto_id_queue[proto_id] = 0;
    }

    for (search_id = 0; search_id < GameDataStateStorage.fields_.base_current_count_; search_id++) {
        map_x = Bases[search_id].x;
        const int base_y = Bases[search_id].y;
        // No owner local: the Mac twin re-reads the owner byte for the second has_treaty
        // (0x18b88 `lbz r4,4(r13)` after the first call), and the image forms the treaty
        // index in the owner's register (0x5611B4 `add edx, eax`).
        if (faction_id != Bases[search_id].faction_id_current) {
            // Open-coded as in the Mac twin, which has no helper call here and tests
            // ownership again before the visibility mask (0x18b54/0x18b5c; 0x7E220 and
            // 0x24E0B0 in both Mac builds), even on the foreign-base path.
            if (!(Bases[search_id].faction_id_current == faction_id
                  || (Bases[search_id].visibility & (1 << faction_id)))) {
                continue;
            }
            if (!has_treaty(faction_id, Bases[search_id].faction_id_current, 0xC10)
                || has_treaty(faction_id, Bases[search_id].faction_id_current, DTREATY_PACT)) {
                continue;
            }
            goal_priority = 1;
            if (veh_who(map_x, base_y) < 0) {
                goal_priority = 2;
                add_goal(faction_id, AI_GOAL_DEFEND, 2, map_x, base_y, -1);
                add_goal(faction_id, AI_GOAL_SCOUT, 2, map_x, base_y, -1);
            }
            if (Bases[search_id].faction_id_former == faction_id) {
                goal_priority++;
            }
            if (PlayersData[faction_id].region_total_bases[region_at(map_x, base_y)]) {
                goal_priority++;
            }
            if (!has_fac(FAC_PERIMETER_DEFENSE, search_id, 0)) {
                goal_priority++;
            }
            if (Bases[search_id].queue_production_id[0] == -102) {
                goal_priority *= 4;
            }
            if (has_fac(FAC_HEADQUARTERS, search_id, 0)) {
                goal_priority++;
                if (PlayersData[faction_id].flags & PFLAG_STRAT_ATK_ENEMY_HQ) {
                    goal_priority *= 2;
                }
                if (PlayersData[Bases[search_id].faction_id_current].extension_words_[PD_CORNER_MARKET_TURN]
                    > GameDataStateStorage.fields_.turn_current_num_) {
                    goal_priority *= 8;
                }
            }
            if (PlayersData[faction_id].base_id_atk_target == search_id
                && has_treaty(faction_id, Bases[search_id].faction_id_current, DTREATY_VENDETTA)) {
                goal_priority *= 4;
            } else if (is_objective(search_id)) {
                goal_priority *= 4;
            }
            add_goal(faction_id, AI_GOAL_ATTACK, goal_priority, map_x, base_y, -1);
            if (on_map(Bases[search_id].landing_x, Bases[search_id].landing_y)) {
                base_id = base_find(Bases[search_id].landing_x, Bases[search_id].landing_y);
                if (base_id >= 0
                    && Bases[base_id].faction_id_current == Bases[search_id].faction_id_current
                    && terraform_cost(Bases[search_id].landing_x, Bases[search_id].landing_y, faction_id)
                        <= PlayersData[faction_id].energy_reserves / 8) {
                    add_goal(faction_id, AI_GOAL_LANDING_SITE, 2,
                             Bases[search_id].landing_x, Bases[search_id].landing_y, -1);
                }
            }
        } else {
            Bases[search_id].state &= 0xF3FFFFFF;
            if (Bases[search_id].assembly_turns) {
                Bases[search_id].assembly_turns--;
            }
            PlayersData[faction_id].current_num_bases++;
            PlayersData[faction_id].pop_total += Bases[search_id].population_size;
            // One statement: the Mac twin calls stack_fix straight after veh_at (0x18dec, 0x18df0).
            veh_id = stack_fix(veh_at(map_x, base_y));
            if (!stack_check(veh_id, STACK_DEFENDERS, faction_id, -1, -1)
                && !stack_check(veh_id, STACK_PLAN, PLAN_RECONNAISANCE, faction_id, -1)) {
                add_goal(faction_id, AI_GOAL_DEFEND, 4, map_x, base_y, -1);
            }
            for (i = 0; i <= Bases[search_id].queue_size; i++) {
                if (Bases[search_id].queue_production_id[i] >= 0) {
                    PlayersData[faction_id].proto_id_queue[
                        Bases[search_id].queue_production_id[i]]++;
                }
            }
            region = region_at(map_x, base_y);
            PlayersData[faction_id].region_total_bases[region]++;
            // The Mac twin calls bad_reg and compares its result without a branch (0x18ec0,
            // 0x18ec4); the image keeps the region mask at 0x561565 and nothing else. An arm
            // that ORs in a zero flag gives both. Which flag name stood here is not witnessed.
            if (bad_reg(region)) {
                PlayersData[faction_id].region_flags[region] |= 0;
            }
            if (is_port(search_id, 0)) {
                PlayersData[faction_id].region_flags[region] |= 0x80;
            }
            if (!((GameDataStateStorage.fields_.turn_current_num_ + search_id) & 3)) {
                Bases[search_id].event &= 0xFFFFFF00;
            }
        }
    }

    if (!((1 << faction_id) & GameDataStateStorage.fields_.lock_masks_.human_mask_)) {
        for (i = 0; i < GameDataStateStorage.fields_.base_current_count_; i++) {
            if (Bases[i].faction_id_current == faction_id
                && Bases[i].queue_production_id[0] == -69) {
                base_reset(i, 0);
            }
        }
    }

    int formers[128];
    for (i = 0; i < 128; i++) {
        formers[i] = 0;
    }

    enemy_capabilities(faction_id);
    PlayersData[faction_id].enemy_missiles = 0;
    PlayersData[faction_id].enemy_air_attackers = 0;
    PlayersData[faction_id].enemy_naval_reactor_total = 0;
    PlayersData[faction_id].enemy_transports_packed = 0;
    PlayersData[faction_id].extension_words_[PD_AIR_SUPERIORITY_UNITS] = 0;
    PlayersData[faction_id].extension_words_[PD_AIR_OFFENSIVE_UNITS] = 0;

    const int self_bit = 1 << faction_id;
    for (veh_id = GameDataStateStorage.fields_.vehicle_current_count_ - 1; veh_id >= 0; veh_id--) {
        if (veh_id >= GameDataStateStorage.fields_.vehicle_current_count_) {
            continue;
        }
        if (faction_id != Vehs[veh_id].faction_id) {
            if (!has_treaty(faction_id, Vehs[veh_id].faction_id, DTREATY_COMMLINK)
                || (has_treaty(faction_id, Vehs[veh_id].faction_id, DTREATY_PACT | DTREATY_TREATY)
                    && !has_treaty(faction_id, Vehs[veh_id].faction_id, 0xC20))) {
                continue;
            }
            if (VehPrototypes[Vehs[veh_id].proto_id].plan == PLAN_NAVAL_TRANSPORT) {
                PlayersData[faction_id].enemy_transports_packed++;
            }
            if (VehPrototypes[Vehs[veh_id].proto_id].plan == PLAN_NAVAL_SUPERIORITY) {
                PlayersData[faction_id].enemy_naval_reactor_total += VehPrototypes[Vehs[veh_id].proto_id].reactor_id;
            }
            if (get_triad(veh_id) == TRIAD_AIR) {
                if (!VehPrototypes[Vehs[veh_id].proto_id].plan
                    && !is_missile(veh_id)
                    && weap_val(Vehs[veh_id].proto_id, faction_id) >= PlayersData[faction_id].enemy_best_armor_value) {
                    PlayersData[faction_id].enemy_air_attackers++;
                }
                if (is_missile(veh_id)
                    && !planet_buster(veh_id)) {
                    PlayersData[faction_id].enemy_missiles++;
                }
            }
            if (VehPrototypes[Vehs[veh_id].proto_id].plan == PLAN_TERRAFORMING
                && get_triad(veh_id) == TRIAD_SEA
                && is_ocean(Vehs[veh_id].x, Vehs[veh_id].y)
                && base_who(Vehs[veh_id].x, Vehs[veh_id].y) < 0
                && ((Vehs[veh_id].faction_id == faction_id
                     && (Vehs[veh_id].flags & (VFLAG_LURKER | VFLAG_INVISIBLE)) != (VFLAG_LURKER | VFLAG_INVISIBLE))
                    || (Vehs[veh_id].visibility & (unsigned char)self_bit))) {
                add_goal(faction_id, AI_GOAL_UNK_1,
                         (PlayersData[faction_id].flags & 0x80000) ? 4 : 2,
                         Vehs[veh_id].x, Vehs[veh_id].y, -1);
            }
            continue;
        }

        map_x = Vehs[veh_id].x;
        y = Vehs[veh_id].y;
        region = region_at(map_x, y);
        j = is_ocean(map_x, y);
        proto_id = Vehs[veh_id].proto_id;
        plan = VehPrototypes[proto_id].plan;
        movement = get_proto_triad(proto_id);
        PlayersData[faction_id].proto_id_active[proto_id]++;
        if (Vehs[veh_id].year_end_lurking) {
            // Two statements, as in the Mac twin, which reloads the byte after its store
            // (0x193e8-0x193ec).
            Vehs[veh_id].year_end_lurking--;
            if (!Vehs[veh_id].year_end_lurking) {
                Vehs[veh_id].flags &= 0xFBBF;
            }
        }
        // Obsolete designs far from danger disband when a better one exists.
        if (!((1 << faction_id) & GameDataStateStorage.fields_.lock_masks_.human_mask_)
            && (VehPrototypes[Vehs[veh_id].proto_id].obsolete_factions & self_bit)
            && !ConsoleGlobal.upgrade(veh_id)
            && !((GameDataStateStorage.fields_.turn_current_num_ + veh_id) & 3)
            && GameDataStateStorage.fields_.turn_current_num_ > 50
            && Vehs[veh_id].move_to_ai_type != 'F'
            && Vehs[veh_id].move_to_ai_type != '1'
            && Vehs[veh_id].move_to_ai_type != '2') {
            if ((VehPrototypes[Vehs[veh_id].proto_id].plan != PLAN_COMBAT || PlayersData[faction_id].region_base_plan[region] > PLAN_DEFENSIVE)
                && VehPrototypes[Vehs[veh_id].proto_id].plan < PLAN_COLONIZATION
                && VehPrototypes[Vehs[veh_id].proto_id].plan != PlayersData[faction_id].region_base_plan[region]
                && (VehPrototypes[Vehs[veh_id].proto_id].plan != PLAN_RECONNAISANCE || PlayersData[faction_id].region_base_plan[region] != PLAN_COLONIZATION
                    || Vehs[veh_id].order == ORDER_HOLD)
                && (base_who(map_x, y) < 0 || stack_check(veh_id, STACK_COUNT, faction_id, -1, -1) > 1)
                && !is_ocean(map_x, y)
                && PlayersData[faction_id].region_base_plan[region] != PLAN_DEFENSIVE
                && !zoc_sea(map_x, y, faction_id)) {
                int obsolete = false;
                unsigned char veh_plan = VehPrototypes[Vehs[veh_id].proto_id].plan;
                if (veh_plan <= PLAN_COMBAT) {
                    for (k = 0; k < 64; k++) {
                        int other = faction_id * 64 + k;
                        if ((VehPrototypes[faction_id * 64 + k].flags & PROTO_ACTIVE)
                            && !(self_bit & VehPrototypes[faction_id * 64 + k].obsolete_factions)
                            && VehPrototypes[faction_id * 64 + k].plan == VehPrototypes[Vehs[veh_id].proto_id].plan
                            && Chassis[VehPrototypes[faction_id * 64 + k].chassis_id].triad
                                == get_triad(veh_id)
                            && weap_val(other, faction_id) > weap_val(proto_id, faction_id)) {
                            obsolete = true;
                        }
                    }
                } else if (veh_plan != PLAN_DEFENSIVE) {
                    obsolete = true;
                } else {
                    for (k = 0; k < 64; k++) {
                        int other = faction_id * 64 + k;
                        if ((VehPrototypes[other].flags & PROTO_ACTIVE)
                            && !(self_bit & VehPrototypes[other].obsolete_factions)
                            && VehPrototypes[other].plan == VehPrototypes[Vehs[veh_id].proto_id].plan
                            && Chassis[VehPrototypes[other].chassis_id].triad
                                == get_triad(veh_id)
                            // BUG(original): arm_val is given prototype ids. The current
                            // design is rated first (0x561BDB), then the alternative (0x561BEA).
                            && arm_val(other, faction_id) > arm_val(proto_id, faction_id)) {
                            obsolete = true;
                        }
                    }
                }
                if (obsolete) {
                    if (!(Vehs[veh_id].flags & VFLAG_IS_OBJECTIVE)) {
                        kill(veh_id);
                    }
                    continue;
                }
            }
        }
        // Scouts in settled regions.
        if (!((1 << faction_id) & GameDataStateStorage.fields_.lock_masks_.human_mask_)
            && ((GameDataStateStorage.fields_.turn_current_num_ + veh_id) & 3)
            && GameDataStateStorage.fields_.turn_current_num_ > 25
            && proto_id == BSC_SCOUT_PATROL
            && (PlayersData[faction_id].region_base_plan[region] == PLAN_NAVAL_TRANSPORT || Vehs[veh_id].order == ORDER_HOLD)
            && (base_who(map_x, y) < 0 || stack_check(veh_id, STACK_DEFENDERS, faction_id, -1, -1) > 1)
            && !is_ocean(map_x, y)
            && PlayersData[faction_id].region_base_plan[region] != PLAN_DEFENSIVE
            && !zoc_sea(map_x, y, faction_id)
            && Vehs[veh_id].move_to_ai_type != '1') {
            kill(veh_id);
            continue;
        }
        Vehs[veh_id].state &= 0xCFFFFFDB;
        if (!((1 << faction_id) & GameDataStateStorage.fields_.lock_masks_.human_mask_)
            && Vehs[veh_id].order == ORDER_SENTRY_BOARD && (movement || !j)) {
            Vehs[veh_id].order = ORDER_NONE;
        }
        if (j && !movement && base_who(map_x, y) < 0) {
            if (stack_check(veh_id, STACK_PLAN, PLAN_NAVAL_TRANSPORT, -1, -1)) {
                if (Vehs[veh_id].order != ORDER_SENTRY_BOARD) {
                    sleep(veh_id);
                }
            } else {
                if (!(Vehs[veh_id].flags & VFLAG_IS_OBJECTIVE)) {
                    veh_kill(veh_id);
                }
                continue;
            }
        }
        if (!j && movement == TRIAD_SEA && base_who(map_x, y) < 0) {
            if (!(Vehs[veh_id].flags & VFLAG_IS_OBJECTIVE)) {
                veh_kill(veh_id);
            }
            continue;
        }
        // Defensive units in a base short of defenders join its garrison.
        if (plan <= PLAN_COMBAT && !(Vehs[veh_id].state & VSTATE_TARGET_ASSIGNED)) {
            base_id = base_at(Vehs[veh_id].x, Vehs[veh_id].y);
            if (base_id < 0 && Vehs[veh_id].move_to_ai_type == 'F') {
                base_id = Vehs[veh_id].home_base_id;
            }
            if (base_id >= 0) {
                int wanted = garrison_check(base_id);
                value = defensive_check(base_id);
                if (wanted > stack_check(veh_at(Bases[base_id].x, Bases[base_id].y), STACK_STATE,
                                         0x10000000, 0x10000000, faction_id) + value) {
                    Vehs[veh_id].state |= 0x10000000;
                }
            }
        }
        if (Vehs[veh_id].move_to_ai_type == 'F' && plan == PLAN_DEFENSIVE) {
            if (Vehs[veh_id].home_base_id >= 0
                && (Bases[Vehs[veh_id].home_base_id].x != Vehs[veh_id].x
                    || Bases[Vehs[veh_id].home_base_id].y != Vehs[veh_id].y)) {
                Bases[Vehs[veh_id].home_base_id].state |= 0x4000000;
            }
        } else if (plan == PLAN_TERRAFORMING) {
            Vehs[veh_id].flags &= ~0x800;
            formers[region]++;
            if (Vehs[veh_id].home_base_id >= 0) {
                index = Vehs[veh_id].home_base_id;
                unsigned int mask = (movement != TRIAD_SEA) ? 0x20 : 0x80000;
                unsigned int state = Bases[index].state;
                if ((mask & state)
                    && !((1 << faction_id) & GameDataStateStorage.fields_.lock_masks_.human_mask_)) {
                    best_value = 9999;
                    j = -1;
                    for (search_id = 0; search_id < GameDataStateStorage.fields_.base_current_count_; search_id++) {
                        if (search_id == Vehs[veh_id].home_base_id) {
                            continue;
                        }
                        i = Bases[search_id].x;
                        k = Bases[search_id].y;
                        if (region_at(i, k) == region
                            && !(Bases[search_id].state & mask)
                            && Bases[search_id].surplus[RSC_MINERALS] < 2) {
                            value = vector_dist(Vehs[veh_id].x, Vehs[veh_id].y, i, k);
                            if (value < best_value) {
                                best_value = value;
                                j = search_id;
                            }
                        }
                    }
                    if (j >= 0) {
                        Bases[j].state |= mask;
                        Vehs[veh_id].home_base_id = (short)j;
                    }
                } else {
                    Bases[index].state = state | mask;
                }
            }
        } else if (plan == PLAN_COLONIZATION) {
            if (PlayersData[faction_id].region_flags[region] & 2) {
                PlayersData[faction_id].region_flags[region] |= 0x800;
            } else {
                PlayersData[faction_id].region_flags[region] |= 2;
            }
            colony_count++;
        } else if (plan == PLAN_INFO_WARFARE) {
            PlayersData[faction_id].region_flags[region] |= 0x1000;
        } else if (plan == PLAN_RECONNAISANCE) {
            if (base_who(map_x, y) < 0) {
                PlayersData[faction_id].region_flags[region] |= 0x2000;
            }
        }
        if (plan <= PLAN_NAVAL_TRANSPORT) {
            PlayersData[faction_id].total_mil_veh++;
            if (region >= 0 && !movement && !j) {
                PlayersData[faction_id].region_total_combat_vehs[region]++;
            }
        }
        if (movement == TRIAD_SEA) {
            PlayersData[faction_id].naval_census_packed++;
        }
        if (movement == TRIAD_AIR) {
            if (!plan) {
                PlayersData[faction_id].extension_words_[PD_AIR_OFFENSIVE_UNITS]++;
            } else if (plan == PLAN_AIR_SUPERIORITY) {
                PlayersData[faction_id].extension_words_[PD_AIR_SUPERIORITY_UNITS]++;
            }
        }
        if (plan == PLAN_NAVAL_TRANSPORT) {
            transports++;
            transport_cap = max(transport_cap, veh_cargo(veh_id));
        }
        if (planet_buster(veh_id)) {
            PlayersData[faction_id].planet_busters++;
            continue;
        }
        int weapon_strat = weap_strat(VehPrototypes[Vehs[veh_id].proto_id].weapon_id, faction_id);
        int armor_strat = arm_strat(VehPrototypes[Vehs[veh_id].proto_id].armor_id, faction_id);
        int morale = morale_veh(veh_id, 0, 0) + 6;
        PlayersData[faction_id].mil_strength_1 += (armor_strat + weapon_strat) * morale / 8;
        if (weapon_strat > armor_strat || Vehs[veh_id].order != ORDER_HOLD) {
            value = morale * weapon_strat / 8;
            PlayersData[faction_id].mil_strength_2 += value;
            if (region >= 0) {
                PlayersData[faction_id].region_force_rating[region] += (unsigned short)value;
            }
        }
        value = Vehs[veh_id].state & (VSTATE_MARAUDER | VSTATE_TARGET_ASSIGNED);
        if (value == 0x40000) {
            if (on_map(PlayersData[faction_id].x_target, PlayersData[faction_id].y_target)
                && region == region_at(PlayersData[faction_id].x_target,
                                       PlayersData[faction_id].y_target)) {
                PlayersData[faction_id].target_assault_units++;
                if (plan == PLAN_INFO_WARFARE) {
                    PlayersData[faction_id].target_assault_flags |= 2;
                } else if (armor_strat > weapon_strat) {
                    PlayersData[faction_id].target_assault_flags |= 1;
                }
            } else {
                Vehs[veh_id].state |= VSTATE_MARAUDER;
                attackers++;
            }
        } else if (value == 0x60000) {
            attackers++;
        }
    }

    PlayersData[faction_id].naval_census_packed += (transport_cap * 0x800 + transports) * 0x800;
    best_value = 0;
    for (index = 1; index < MaxPlayerNum; index++) {
        if (index != faction_id) {
            if (has_treaty(faction_id, index, DTREATY_COMMLINK) && !has_treaty(faction_id, index, DTREATY_PACT)) {
                value = PlayersData[index].naval_census_packed / 0x400000;
                best_value = max(best_value, value);
            }
        }
    }
    PlayersData[faction_id].enemy_transports_packed += best_value * 0x800;
    if (transports > 1) {
        for (veh_id = 0; veh_id < GameDataStateStorage.fields_.vehicle_current_count_; veh_id++) {
            if (Vehs[veh_id].faction_id == faction_id) {
                if (get_triad(veh_id) == TRIAD_SEA
                    && VehPrototypes[Vehs[veh_id].proto_id].plan == PLAN_NAVAL_TRANSPORT
                    && (Vehs[veh_id].proto_id == BSC_UNITY_FOIL
                        || PlayersData[faction_id].proto_id_active[Vehs[veh_id].proto_id] >= 2)) {
                    Vehs[veh_id].state |= 0x20000000;
                    break;
                }
            }
        }
    }
    // Regions with three or more formers and bases release them from base duty.
    for (veh_id = 0; veh_id < GameDataStateStorage.fields_.vehicle_current_count_; veh_id++) {
        if (Vehs[veh_id].faction_id == faction_id && VehPrototypes[Vehs[veh_id].proto_id].plan == PLAN_TERRAFORMING) {
            region = region_at(Vehs[veh_id].x, Vehs[veh_id].y);
            if (region < 0x40 && formers[region] >= 3
                && PlayersData[faction_id].region_total_bases[region] >= 3) {
                Vehs[veh_id].flags |= 0x800;
                if (Vehs[veh_id].home_base_id >= 0) {
                    Bases[Vehs[veh_id].home_base_id].state &= ~0x20;
                }
                formers[region] = 0;
            }
        }
    }

    int combat_count;
    // Keep or give up the current attack target.
    // Between the two vehicle passes the y slot [ebp-0x38] holds the
    // decision to abandon the current attack target. The next pass reloads y.
    y = GameDataStateStorage.fields_.lock_masks_.human_mask_ & (1 << faction_id);
    // The target region and the subsequent launch-base scan share [ebp-0x30].
    search_id = -1;
    if (PlayersData[faction_id].x_target >= 0) {
        base_id = base_at(PlayersData[faction_id].x_target, PlayersData[faction_id].y_target);
        search_id = region_at(PlayersData[faction_id].x_target, PlayersData[faction_id].y_target);
        if (base_id >= 0 && Bases[base_id].faction_id_current == faction_id) {
            i = stack_fix(veh_at(Bases[base_id].x, Bases[base_id].y));
            if (i >= 0) {
                int count = stack_check(i, STACK_STATE, VSTATE_MARAUDER | VSTATE_TARGET_ASSIGNED, VSTATE_TARGET_ASSIGNED, -1);
                int limit = range(PlayersData[faction_id].region_total_bases[search_id] * 2 / 3, 3, 8);
                combat_count = count - bit_count(PlayersData[faction_id].target_assault_flags);
                if (combat_count >= limit) {
                    y = 1;
                }
                if (PlayersData[faction_id].region_base_plan[search_id] == PLAN_DEFENSIVE
                    || (PlayersData[faction_id].region_flags[search_id] & 0x4200)) {
                    y = 1;
                }
                if (PlayersData[faction_id].region_base_plan[search_id] > PLAN_DEFENSIVE
                    && stack_check(i, STACK_PLAN, PLAN_NAVAL_TRANSPORT, -1, -1)) {
                    if (count >= PlayersData[faction_id].naval_census_packed / 0x400000 * 2) {
                        y = 1;
                    }
                    if (stack_check(i, STACK_PLAN, PLAN_NAVAL_TRANSPORT, -1, -1) > 1
                        && count >= stack_check(i, STACK_FREE_BERTHS, -1, -1, -1) + stack_check(i, STACK_TRIAD, TRIAD_LAND, -1, -1)) {
                        y = 1;
                    }
                }
            }
            if (!y) {
                if (PlayersData[faction_id].region_base_plan[search_id] > PLAN_DEFENSIVE) {
                    // 0x5628A8: plan 8 and the non-port case store the abandon flag
                    // separately; the port test falls through to the flag.
                    if (PlayersData[faction_id].region_base_plan[search_id] == PLAN_COLONIZATION) {
                        y = 1;
                    } else if (is_port(base_id, 0)) {
                        PlayersData[faction_id].flags |= 0x800;
                    } else {
                        y = 1;
                    }
                } else {
                    PlayersData[faction_id].flags &= ~0x800;
                }
            }
        } else {
            y = 1;
        }
    }
    if (y) {
        for (veh_id = 0; veh_id < GameDataStateStorage.fields_.vehicle_current_count_; veh_id++) {
            if (Vehs[veh_id].faction_id == faction_id && (Vehs[veh_id].state & VSTATE_TARGET_ASSIGNED)) {
                Vehs[veh_id].state |= VSTATE_MARAUDER;
            }
        }
        PlayersData[faction_id].y_target = -1;
        PlayersData[faction_id].x_target = -1;
        PlayersData[faction_id].target_assault_flags = 0;
        PlayersData[faction_id].target_assault_units = 0;
    }

    // Plan every region from the balance of forces there.
    // Between vehicle passes, the plan slot [ebp-0x24] holds the selected region.
    // The best regional score and the later assault vehicle index share [ebp-8].
    int n = 0;
    plan = -1;

    for (region = 1; region < 128; region++) {
        PlayersData[faction_id].region_total_offensive_vehs[region] = 0;
        if (bad_reg(region) && !PlayersData[faction_id].region_total_bases[region]) {
            PlayersData[faction_id].region_base_plan[region] = PLAN_COLONIZATION;
            continue;
        }
        // Mac twin (0x1A490..0x1A4E0): nine zeroed locals in this order, with the
        // two write-only sums (0x3A8 combat, 0x3A4 bases) among them; the image
        // zeroes nine slots from one scratch register (0x5629A3..0x5629CD).
        int threat = 0;
        int strong = 0;
        int weak = 0;
        int total_combat = 0;
        int total_bases = 0;
        int old_plan = PlayersData[faction_id].region_base_plan[region];
        int my_combat = PlayersData[faction_id].region_total_combat_vehs[region];
        int my_force = PlayersData[faction_id].region_force_rating[region];
        // The base count occupies [ebp-0x20] until the bridge search reuses it for its best score.
        best_value = PlayersData[faction_id].region_total_bases[region];
        int occupied = 0;
        int contact = 0;
        int wars = 0;
        int hostile = 0;
        for (j = 1; j < MaxPlayerNum; j++) {
            combat_count = PlayersData[j].region_total_combat_vehs[region];
            int their_force = PlayersData[j].region_force_rating[region];
            int their_bases = PlayersData[j].region_total_bases[region];
            if (has_treaty(faction_id, j, DTREATY_PACT)) {
                combat_count *= 2;
                their_bases *= 2;
            }
            total_combat += combat_count;
            total_bases += their_bases;
            if (their_bases) {
                occupied++;
                PlayersData[faction_id].region_flags[region] |= (faction_id != j) ? 0x20 : 0x10;
                if (has_treaty(faction_id, j, DTREATY_VENDETTA)) {
                    PlayersData[faction_id].region_flags[region] |= 0x40;
                }
            } else if (!combat_count || my_force > their_force * 5) {
                continue;
            }
            if (faction_id == j) {
                continue;
            }
            if (has_treaty(faction_id, j, DTREATY_PACT)) {
                continue;
            }
            if (!has_treaty(faction_id, j, DTREATY_COMMLINK)) {
                continue;
            }
            int reach;
            if (GameDataStateStorage.fields_.turn_current_num_ > 1
                && (Continents[region].tile_count >= 500
                    || PlayersData[j].region_total_bases[region] * best_value >= 50)
                && ((Continents[region].tile_count < 1000)
                    ? (GameDataStateStorage.fields_.turn_current_num_ + faction_id) & 7
                    : (GameDataStateStorage.fields_.turn_current_num_ + faction_id * 2) & 0xF)) {
                // The Mac build computes both reach and path as truth values (0x1a664..0x1a6ec).
                movement = !their_bases || PlayersData[faction_id].region_base_plan[region] <= PLAN_DEFENSIVE;
                reach = movement;
            } else {
                // A truth value too (Mac 0x1a690..0x1a6bc `clrlwi.` of the `||`).
                reach = !their_bases || contiguous(faction_id, j, region, 0);
                movement = reach || contiguous(faction_id, j, region, 1);
            }
            if (has_treaty(faction_id, j, 0xC10)) {
                if (movement) {
                    contact++;
                }
                if (reach && ++wars > 1) {
                    PlayersData[faction_id].region_flags[region] |= 0x200;
                }
                if ((my_force <= combat_count || my_force <= their_force)
                    && my_combat <= their_force && best_value && movement) {
                    strong++;
                } else {
                    weak++;
                }
                if (their_force >= my_force * 3 / 2 && best_value > their_bases && movement) {
                    PlayersData[faction_id].region_flags[region] |= 0x4000;
                }
                if (((1 << j) & GameDataStateStorage.fields_.lock_masks_.human_mask_)
                    && (reach || movement)) {
                    for (base_id = 0; base_id < GameDataStateStorage.fields_.base_current_count_;
                         base_id++) {
                        if (Bases[base_id].faction_id_current == j
                            && Bases[base_id].faction_id_former == faction_id
                            && region_at(Bases[base_id].x, Bases[base_id].y) == region) {
                            PlayersData[faction_id].region_flags[region] |= 0x400;
                            break;
                        }
                    }
                }
            } else if (best_value && has_treaty(faction_id, j, DTREATY_WANT_REVENGE) && their_force > my_combat) {
                threat |= ((my_force > combat_count && their_bases && their_force < my_force * 2)
                           || !movement) ? 2 : 1;
            }
            if (!has_treaty(faction_id, j, DTREATY_PACT | DTREATY_TREATY)
                || ((wants_to_attack(faction_id, j, 0) || wants_to_attack(j, faction_id, 0))
                    && movement)) {
                hostile = 1;
            }
        }
        int pressure = (GameDataStateStorage.fields_.turn_current_num_ > 75) + 3
            + (MapArea > 3200) + occupied
            + great_satan(GameDataStateStorage.fields_.faction_rankings_[7], 0)
            + ((PlayersData[faction_id].region_best_site[region] < 4) - ((GameDataStateStorage.fields_.game_state_ >> 7) & 2))
            + (PlayersData[faction_id].current_num_bases > 4);
        int settle = 0;
        if (best_value) {
            int few_sites = (PlayersData[faction_id].region_best_site[region] < 2 && PlayersData[faction_id].region_total_bases[region]) ? 1 : 0;
            value = PlayersData[faction_id].region_good_tiles[region];
            j = value - PlayersData[faction_id].region_good_tiles_in_radius[region];
            settle = (PlayersData[faction_id].region_flags[region] & 8) | (best_value >= 20) | (j < 4) | few_sites;
            // BUG(original): adds faction 0's count for the region.
            value = ((PlayersData[faction_id].ai_growth - PlayersData[faction_id].ai_wealth + pressure)
                            * best_value * 2
                        > PlayersData[0].region_good_tiles[region] + value
                        && j / ((best_value + 1) / 2) + PlayersData[faction_id].region_best_site[region] < pressure * 2) ? 1 : 0;
            settle |= value;
        }
        if (hostile) {
            PlayersData[faction_id].region_flags[region] |= 4;
        }
        if (settle) {
            PlayersData[faction_id].region_flags[region] |= 1;
        }
        PlayersData[faction_id].region_base_plan[region] = settle ? PLAN_NAVAL_TRANSPORT : PLAN_COLONIZATION;
        if (!contact && PlayersData[faction_id].region_total_bases[region]) {
            PlayersData[faction_id].region_flags[region] |= 0x100;
        } else {
            if (weak) {
                threat = 0;
                PlayersData[faction_id].region_base_plan[region] = PLAN_OFFENSIVE;
            } else if (threat & 2) {
                PlayersData[faction_id].region_base_plan[region] = PLAN_OFFENSIVE;
            }
            if (strong || (threat & 1)) {
                PlayersData[faction_id].region_base_plan[region] = PLAN_DEFENSIVE;
            }
        }
        if (region >= 0x40) {
            PlayersData[faction_id].region_base_plan[region] = PLAN_NAVAL_TRANSPORT;
            continue;
        }
        if (!y && region == search_id && wars >= 2) {
            for (index = 0; index < GameDataStateStorage.fields_.vehicle_current_count_; index++) {
                if (Vehs[index].faction_id == faction_id && (Vehs[index].state & VSTATE_TARGET_ASSIGNED)) {
                    Vehs[index].state |= VSTATE_MARAUDER;
                }
            }
            PlayersData[faction_id].y_target = -1;
            PlayersData[faction_id].x_target = -1;
            PlayersData[faction_id].target_assault_flags = 0;
            PlayersData[faction_id].target_assault_units = 0;
            search_id = -1;
        }
        if (PlayersData[faction_id].x_target < 0 && !y
            && !((1 << faction_id) & GameDataStateStorage.fields_.lock_masks_.human_mask_)) {
            if (PlayersData[faction_id].region_base_plan[region] < PLAN_DEFENSIVE && wars < 2
                && !(PlayersData[faction_id].region_flags[region] & 0x4000)) {
                value = PlayersData[faction_id].region_total_bases[region] + 1000;
                if (value > n) {
                    n = value;
                    plan = region;
                    int target_id = PlayersData[faction_id].base_id_atk_target;
                    if (target_id >= 0
                        && has_treaty(faction_id, Bases[target_id].faction_id_current, DTREATY_VENDETTA)
                        && region_at(Bases[target_id].x, Bases[target_id].y) == region) {
                        n = 0;
                    }
                }
            } else if (PlayersData[faction_id].region_base_plan[region] == PLAN_NAVAL_TRANSPORT
                       && PlayersData[faction_id].region_total_bases[region] > n) {
                n = PlayersData[faction_id].region_total_bases[region];
                plan = region;
            }
        }
        // Raise a land bridge from the region's best shore towards another region.
        if ((!((1 << faction_id) & GameDataStateStorage.fields_.lock_masks_.human_mask_)
             || (faction_id == ConsoleGlobal.faction_id_
                 && (GameDataStateStorage.fields_.game_preferences_ & PREF_AUTO_FORMER_RAISE_LWR_TERRAIN)))
            && PlayersData[faction_id].region_total_bases[region]
            && (PlayersData[faction_id].region_base_plan[region] == PLAN_NAVAL_TRANSPORT
                || (PlayersData[faction_id].region_base_plan[region] == PLAN_COLONIZATION
                    && Continents[region].tile_count < 150))) {
            best_value = 0;
            int bridge_x;
            int bridge_y;
            int site_x;
            int site_y;
            for (int abstract_y = 0; abstract_y < MapAbstractLatBounds; abstract_y++) {
                for (map_x = abstract_y & 1; map_x < MapAbstractLongBounds; map_x += 2) {
                    if (abstract_at(map_x, abstract_y) != region) {
                        continue;
                    }
                    // The Mac calls expand out of line once per cell, before the index
                    // loop (0x80368/0x80374), and the direction loop reads the results (r14/r13),
                    // so the source holds them. The holders are existing variables, not
                    // fresh locals: a fresh pair opens a locals chunk before
                    // VehMoveDeltaX and numbers MapLongitude above ty, losing the image's
                    // `imul reg,[MapLongitude]` form at the three ty products
                    // here and later. Which existing variables is not observable
                    // (i/value and value/i compile identically); i and value are scratch here.
                    i = expand(map_x);
                    value = expand(abstract_y);
                    goal_priority = 0;
                    int found = -1;
                    for (index = 0; index < 8; index++) {
                        movement = xrange_abstract(map_x + VehMoveDeltaX[index]);
                        int ny = abstract_y + VehMoveDeltaY[index];
                        if (!on_abstract(movement, ny)) {
                            continue;
                        }
                        int other_region = abstract_at(movement, ny);
                        if (other_region == region) {
                            goal_priority--;
                            continue;
                        }
                        goal_priority += 2;
                        // Half-width tile stride for the walk. The image multiplies
                        // the direction's y delta by this stride at 0x5632AF.
                        k = MapLongitude;
                        for (int direction = 0; direction < 8; direction++) {
                            // Both loops call xrange on Mac. The Windows starting tile
                            // uses the flat-first wrap, while the walk keeps xrange.
                            winner = wrap_map_x(i + VehMoveDeltaX[direction]);
                            int ty = value + VehMoveDeltaY[direction];
                            if (!on_map(winner, ty) || is_ocean(winner, ty)) {
                                continue;
                            }
                            int steps;
                            for (steps = 1; steps < 100; steps++) {
                                movement = xrange(winner + VehMoveDeltaX[index]);
                                ny = ty + VehMoveDeltaY[index];
                                if (!on_map(movement, ny)
                                    || (MapTiles[(movement >> 1) + ny * k].climate & ~0x1F) < ALT_BIT_SHORE_LINE) {
                                    break;
                                }
                                winner = movement;
                                ty = ny;
                            }
                            if (steps < 100) {
                                if (base_who(winner, ty) < 0) {
                                    found = index;
                                    goal_priority += 4;
                                    site_x = winner;
                                    site_y = ty;
                                    if (other_region && Continents[other_region].tile_count >= 40) {
                                        goal_priority += 2;
                                    }
                                }
                                break;
                            }
                        }
                    }
                    if (goal_priority > best_value && found >= 0) {
                        best_value = goal_priority;
                        bridge_x = site_x;
                        bridge_y = site_y;
                    }
                }
            }
            if (best_value > 0
                && terraform_cost(bridge_x, bridge_y, faction_id)
                    <= PlayersData[faction_id].energy_reserves / 8) {
                add_goal(faction_id, AI_GOAL_LANDING_SITE, 2, bridge_x, bridge_y, -1);
            }
        }
        if (!((1 << faction_id) & GameDataStateStorage.fields_.lock_masks_.human_mask_)) {
            bases_reset(region, faction_id, PlayersData[faction_id].region_base_plan[region] == old_plan);
        }
    }

    // New attack target: the own base nearest an enemy base in the best region.
    const int best_region = plan;
    if (best_region > 0 && best_region < 0x3F && !y
        && !((1 << faction_id) & GameDataStateStorage.fields_.lock_masks_.human_mask_)
        && !(PlayersData[faction_id].flags & PFLAG_STRAT_SEARCH_OBJECTIVES)) {
        int enemy_score = -1;
        int enemy = -1;
        for (i = 1; i < MaxPlayerNum; i++) {
            // faction_id first: the image compares edx (faction_id) with ecx (i)
            // at 0x56352B (ap r90).
            if (faction_id != i) {
                const int candidate_flags = has_treaty(faction_id, i,
                    DTREATY_TRUCE | DTREATY_VENDETTA | DTREATY_SHALL_BETRAY | DTREATY_UNK_800);
                if (candidate_flags
                    && (has_treaty(faction_id, i, DTREATY_VENDETTA | DTREATY_UNK_800)
                        || (attackers <= 3 && PlayersData[i].region_total_bases[best_region]))) {
                    int score = (has_treaty(faction_id, i, DTREATY_VENDETTA) << 7)
                        + PlayersData[i].region_total_bases[best_region];
                    if (score > enemy_score) {
                        enemy_score = score;
                        enemy = i;
                    }
                }
            }
        }
        if (enemy > 0) {
            int coast_only = (enemy_score == 0x800);
            best_value = 9999;
            winner = -1;
            for (search_id = 0; search_id < GameDataStateStorage.fields_.base_current_count_; search_id++) {
                if (Bases[search_id].faction_id_current != faction_id) {
                    continue;
                }
                const BOOL ocean_base = is_ocean(Bases[search_id].x, Bases[search_id].y);
                if (ocean_base
                    || region_at(Bases[search_id].x, Bases[search_id].y) != best_region) {
                    continue;
                }
                if (coast_only && !is_port(search_id, 0)) {
                    continue;
                }
                // Mac 0x1B218: the attack target is kept as a found id, tested apart.
                int found_id = -1;
                int target_id = PlayersData[faction_id].base_id_atk_target;
                if (target_id >= 0
                    && has_treaty(faction_id, Bases[target_id].faction_id_current, DTREATY_VENDETTA | DTREATY_UNK_800)
                    && region_at(Bases[target_id].x, Bases[target_id].y) == best_region) {
                    found_id = target_id;
                    BaseFindDist = vector_dist(Bases[search_id].x, Bases[search_id].y,
                                               Bases[target_id].x, Bases[target_id].y);
                }
                if (found_id < 0
                    && base_find(Bases[search_id].x, Bases[search_id].y, enemy, best_region, -1, -1) < 0) {
                    base_find(Bases[search_id].x, Bases[search_id].y, enemy);
                    BaseFindDist *= 2;
                }
                if (BaseFindDist < best_value) {
                    best_value = BaseFindDist;
                    winner = search_id;
                }
            }
            if (winner >= 0) {
                PlayersData[faction_id].x_target = Bases[winner].x;
                PlayersData[faction_id].y_target = Bases[winner].y;
                if (coast_only) {
                    PlayersData[faction_id].flags |= 0x800;
                } else {
                    PlayersData[faction_id].flags &= ~0x800;
                }
                for (n = 0; n < GameDataStateStorage.fields_.vehicle_current_count_; n++) {
                    if (!(Vehs[n].faction_id != faction_id || (Vehs[n].state & (VSTATE_MARAUDER | VSTATE_TARGET_ASSIGNED))
                          || VehPrototypes[Vehs[n].proto_id].plan > PLAN_DEFENSIVE
                          || Chassis[VehPrototypes[Vehs[n].proto_id].chassis_id].triad
                          || has_abil(Vehs[n].proto_id, ABL_DROP_POD)
                          || region_at(Vehs[n].x, Vehs[n].y) != best_region
                          || (Vehs[n].order && Vehs[n].order != ORDER_MOVE_TO))) {
                        base_find(Vehs[n].x, Vehs[n].y, enemy);
                        if (BaseFindDist <= vector_dist(Vehs[n].x, Vehs[n].y,
                                                        PlayersData[faction_id].x_target,
                                                        PlayersData[faction_id].y_target)) {
                            continue;
                        }
                        int weapon_strat = weap_strat(VehPrototypes[Vehs[n].proto_id].weapon_id, faction_id);
                        int armor_strat = arm_strat(VehPrototypes[Vehs[n].proto_id].armor_id, faction_id);
                        if (weapon_strat < armor_strat
                            && ((PlayersData[faction_id].target_assault_flags & 1) || coast_only)) {
                            continue;
                        }
                        // Two read-modify-writes, as in the Mac twin (0x1b4ac-0x1b4c0).
                        Vehs[n].state &= ~VSTATE_MARAUDER;
                        Vehs[n].state |= VSTATE_TARGET_ASSIGNED;
                        PlayersData[faction_id].target_assault_units++;
                        if (weapon_strat < armor_strat) {
                            PlayersData[faction_id].target_assault_flags |= 1;
                        }
                        if (PlayersData[faction_id].target_assault_units >= 8
                            || (coast_only
                                && PlayersData[faction_id].target_assault_units
                                    >= PlayersData[faction_id].naval_census_packed * 2 / 0x400000)) {
                            break;
                        }
                    }
                }
            }
        }
    }

    if (!GameDataStateStorage.fields_.turn_current_num_ || !faction_id) {
        return;
    }
    // Send units to the faction's goals: the retry pass, then everyone.
    int assigned[75];
    for (int slot = 0; slot < 75; slot++) {
        assigned[slot] = 0;
    }
    for (i = GameDataStateStorage.fields_.vehicle_current_count_ - 1; i >= 0; i--) {
        if (Vehs[i].faction_id == faction_id && Vehs[i].move_to_ai_type == '1') {
            Vehs[i].move_to_ai_type = '2';
        }
    }
    for (int pass = 0; pass < 2; pass++) {
        for (veh_id = GameDataStateStorage.fields_.vehicle_current_count_ - 1; veh_id >= 0; veh_id--) {
            if (veh_id >= GameDataStateStorage.fields_.vehicle_current_count_) {
                continue;
            }
            if (Vehs[veh_id].faction_id != faction_id) {
                continue;
            }
            if (!pass && Vehs[veh_id].move_to_ai_type != '2') {
                continue;
            }
            map_x = Vehs[veh_id].x;
            y = Vehs[veh_id].y;
            region = region_at(map_x, y);
            plan = VehPrototypes[Vehs[veh_id].proto_id].plan;
            if (pass && Vehs[veh_id].move_to_ai_type == '1') {
                if (plan == PLAN_TERRAFORMING) {
                    continue;
                }
                if (PlayersData[faction_id].region_base_plan[region] <= PLAN_DEFENSIVE && plan <= PLAN_DEFENSIVE) {
                    continue;
                }
            }
            Vehs[veh_id].state &= ~0x40000000;
            if (Vehs[veh_id].order >= 4 && Vehs[veh_id].order < 0x18) {
                continue;
            }
            if ((1 << faction_id) & GameDataStateStorage.fields_.lock_masks_.human_mask_) {
                if (!(Vehs[veh_id].state & VSTATE_AUTOMATED)) {
                    continue;
                }
                if (VehPrototypes[Vehs[veh_id].proto_id].plan == PLAN_TERRAFORMING && Vehs[veh_id].order_auto_type) {
                    continue;
                }
                const unsigned int state = Vehs[veh_id].state;
                if ((state & (VSTATE_AUTOMATED | VSTATE_PATROL)) == (VSTATE_AUTOMATED | VSTATE_PATROL)) {
                    continue;
                }
                if ((state & (VSTATE_AUTOMATED | VSTATE_UNK_2000000)) == (VSTATE_AUTOMATED | VSTATE_UNK_2000000)
                    && Vehs[veh_id].patrol_current_point < Vehs[veh_id].waypoint_count) {
                    continue;
                }
            }
            if (Vehs[veh_id].state & 0x10000000) {
                plan = PLAN_DEFENSIVE;
                PlayersData[faction_id].region_total_offensive_vehs[region]++;
            } else {
                int wanted = guard_check(faction_id, region);
                if (wanted && plan <= PLAN_COMBAT
                    && (PlayersData[faction_id].region_base_plan[region] > PLAN_DEFENSIVE
                        || (base_who(map_x, y) == faction_id
                            && (PlayersData[faction_id].region_base_plan[region] == PLAN_DEFENSIVE
                                || (PlayersData[faction_id].region_flags[region] & 0x4000))
                            && stack_check(veh_id, STACK_STATE, VSTATE_UNK_10000000, VSTATE_UNK_10000000, -1) < 1))
                    && !(Vehs[veh_id].state & (VSTATE_MARAUDER | VSTATE_TARGET_ASSIGNED))
                    && PlayersData[faction_id].region_total_offensive_vehs[region] < wanted) {
                    plan = PLAN_DEFENSIVE;
                    PlayersData[faction_id].region_total_offensive_vehs[region]++;
                    Vehs[veh_id].state |= 0x10000000;
                }
            }
            const unsigned char triad = get_triad(veh_id);
            if (triad != TRIAD_AIR) {
                const BOOL ocean_tile = is_ocean(map_x, y);
                if (ocean_tile != (triad == TRIAD_SEA)) {
                    if (base_who(map_x, y) < 0) {
                        continue;
                    }
                    // BUG(original): compares this tile's own altitude, never a neighbour's.
                    for (int direction = 0; direction < 8; direction++) {
                        // Mac calls xrange here too (0x80e98). The Windows inline keeps
                        // x in eax through both wrap arms (0x563df7 and 0x563dff).
                        int nx = wrap_map_x(VehMoveDeltaX[direction] + map_x);
                        int ny = VehMoveDeltaY[direction] + y;
                        const BOOL in_bounds = on_map(nx, ny);
                        if (in_bounds && is_ocean(map_x, y) == (triad == TRIAD_SEA)) {
                            map_x = nx;
                            y = ny;
                            region = region_at(map_x, y);
                            break;
                        }
                    }
                }
            }
            if (plan == PLAN_COMBAT) {
                // One ?: over both tests, as the Mac (0x1BA90-0x1BAC0).
                plan = (PlayersData[faction_id].region_base_plan[region] == PLAN_DEFENSIVE
                        || PlayersData[faction_id].region_base_plan[region] == PLAN_COLONIZATION) ? 2 : 0;
            }
            if ((Vehs[veh_id].state & (VSTATE_MARAUDER | VSTATE_TARGET_ASSIGNED)) == VSTATE_TARGET_ASSIGNED && PlayersData[faction_id].x_target >= 0) {
                go_to(veh_id, '0', PlayersData[faction_id].x_target, PlayersData[faction_id].y_target);
                continue;
            }
            if (plan == PLAN_NAVAL_TRANSPORT && stack_check(veh_id, STACK_FREE_BERTHS, -1, -1, -1) < veh_cargo(veh_id)) {
                continue;
            }
            if (Vehs[veh_id].move_to_ai_type == 'F' && plan == PLAN_DEFENSIVE) {
                continue;
            }
            int retreat = 0;
            if ((Vehs[veh_id].state & (VSTATE_MARAUDER | VSTATE_TARGET_ASSIGNED)) == (VSTATE_MARAUDER | VSTATE_TARGET_ASSIGNED)) {
                plan = PLAN_OFFENSIVE;
                retreat = 1;
            }
            if (Vehs[veh_id].order == ORDER_HOLD && !retreat && base_who(map_x, y) >= 0) {
                // One expression, as the Mac twin 0x1bba4-0x1bbc4 (stack_check(1) first, no local).
                if (stack_check(veh_id, STACK_COUNT, -1, -1, -1) - stack_check(veh_id, STACK_PLAN, PLAN_ALIEN_ARTIFACT, -1, -1) <= 1) {
                    continue;
                }
                if (plan == PLAN_DEFENSIVE || plan == PLAN_RECONNAISANCE || plan == PLAN_COMBAT) {
                    int base_id_here = base_at(map_x, y);
                    if (stack_check(veh_id, STACK_DEFENDERS_OR_RECON, -1, -1, -1) < garrison_check(base_id_here)) {
                        continue;
                    }
                }
            }
            if (plan == PLAN_TERRAFORMING && (Vehs[veh_id].flags & 0x800)) {
                continue;
            }
            best_value = 99999;
            winner = -1;
            // No `Goal &` reference: the image forms the row as an offset without the
            // table base (0x564051 `lea ebx, [ecx + edx]`, spilled to [ebp-0x5C]) and
            // reads every field as `[ebx + goals.field]`, the spelled-out index.
            for (index = 0; index < 75; index++) {
                if (PlayersData[faction_id].goals[index].priority <= 0
                    || PlayersData[faction_id].goals[index].type < 0) {
                    continue;
                }
                if ((PlayersData[faction_id].goals[index].type & 0xF) != plan
                    && (retreat || PlayersData[faction_id].goals[index].type != AI_GOAL_SCOUT
                        || plan > PLAN_RECONNAISANCE || Vehs[veh_id].order == ORDER_HOLD)) {
                    continue;
                }
                const BOOL valid_goal = on_map(PlayersData[faction_id].goals[index].x,
                    PlayersData[faction_id].goals[index].y);
                if (!valid_goal) {
                    PlayersData[faction_id].goals[index].x = -1;
                    PlayersData[faction_id].goals[index].y = -1;
                    continue;
                }
                // The goal's y goes through the free i for the three tile tests: the image
                // multiplies `mov eax,[MapLongitude]; imul eax,ecx` at 0x5640E9.
                if (region != region_at(PlayersData[faction_id].goals[index].x,
                    i = PlayersData[faction_id].goals[index].y)) {
                    continue;
                }
                proto_id = Vehs[veh_id].proto_id;
                unsigned char goal_triad = Chassis[VehPrototypes[proto_id].chassis_id].triad;
                if (goal_triad == TRIAD_AIR) {
                    continue;
                }
                const BOOL ocean_goal = is_ocean(PlayersData[faction_id].goals[index].x, i);
                if (ocean_goal != (goal_triad == TRIAD_SEA)) {
                    continue;
                }
                if (VehPrototypes[proto_id].category == 0x15) {
                    continue;
                }
                if (!plan) {
                    const Map *goal_tile = map_loc(PlayersData[faction_id].goals[index].x, i);
                    if (goal_tile->bit & BIT_MONOLITH) {
                        const BOOL needs_monolith = want_monolith(veh_id);
                        if (!needs_monolith || retreat || assigned[index]) {
                            continue;
                        }
                    }
                } else if (plan == PLAN_COLONIZATION) {
                    const int territory = base_territory(faction_id, PlayersData[faction_id].goals[index].x,
                        PlayersData[faction_id].goals[index].y);
                    if (territory >= 0) {
                        del_site(faction_id, AI_GOAL_COLONIZE, PlayersData[faction_id].goals[index].x,
                            PlayersData[faction_id].goals[index].y, 0);
                        continue;
                    }
                } else if (plan == PLAN_RECONNAISANCE) {
                    const BOOL empathic = has_abil(proto_id, ABL_EMPATHIC);
                    if (empathic) {
                        continue;
                    }
                }
                search_id = base_at(PlayersData[faction_id].goals[index].x,
                    PlayersData[faction_id].goals[index].y);
                movement = vector_dist(map_x, y, PlayersData[faction_id].goals[index].x,
                    PlayersData[faction_id].goals[index].y) << 8;
                // An else arm, not a zero initializer: the image zeroes in its
                // own block after the then arm's jmp (0x5642DA jmp; 0x5642DC xor).
                int taken;
                if (!retreat
                    && (search_id < 0 || Bases[search_id].faction_id_current != faction_id
                        || !Bases[search_id].assembly_turns)) {
                    taken = assigned[index];
                } else {
                    taken = 0;
                }
                int remaining_priority = PlayersData[faction_id].goals[index].priority - taken;
                if (remaining_priority <= 0) {
                    continue;
                }
                if (retreat && base_who(PlayersData[faction_id].goals[index].x,
                    PlayersData[faction_id].goals[index].y) < 0) {
                    continue;
                }
                if (PlayersData[faction_id].goals[index].type == AI_GOAL_SCOUT && plan != PLAN_RECONNAISANCE) {
                    movement *= 2;
                    if (Vehs[veh_id].state & 0x10000000) {
                        continue;
                    }
                    const int scout_base_owner = base_who(PlayersData[faction_id].goals[index].x,
                        PlayersData[faction_id].goals[index].y);
                    if (scout_base_owner < 0) {
                        continue;
                    }
                }
                if (taken && (PlayersData[faction_id].goals[index].type == AI_GOAL_SCOUT
                    || PlayersData[faction_id].goals[index].type == AI_GOAL_COLONIZE)) {
                    continue;
                }
                const int distance_limit = 6 / (taken + 1)
                    * Chassis[VehPrototypes[Vehs[veh_id].proto_id].chassis_id].speed
                    * remaining_priority - taken + 4;
                if (movement > distance_limit
                    && PlayersData[faction_id].region_base_plan[region] != plan
                    && PlayersData[faction_id].goals[index].type != AI_GOAL_SCOUT
                    && (taken || PlayersData[faction_id].goals[index].type != AI_GOAL_TERRAFORM_LAND)) {
                    continue;
                }
                if (PlayersData[faction_id].goals[index].type == AI_GOAL_COLONIZE) {
                    int site_value = range(site_at(PlayersData[faction_id].goals[index].x,
                        PlayersData[faction_id].goals[index].y, 0), 1, 15);
                    remaining_priority *= site_value;
                }
                if (Vehs[veh_id].state & 0x10000000) {
                    int other = veh_at(PlayersData[faction_id].goals[index].x,
                        PlayersData[faction_id].goals[index].y);
                    if (other >= 0
                        && stack_check(other, STACK_STATE, VSTATE_UNK_10000000, VSTATE_UNK_10000000, faction_id) > (movement == 0)) {
                        continue;
                    }
                }
                if (PlayersData[faction_id].goals[index].type == AI_GOAL_TERRAFORM_LAND) {
                    // Terraforming uses the assigned base, which can differ from the base at the site.
                    search_id = PlayersData[faction_id].goals[index].base_id;
                    if (search_id >= 0 && (Bases[search_id].state & 0x20)
                        && Vehs[veh_id].home_base_id != search_id) {
                        movement *= 3;
                    }
                    int closer = 0;
                    for (int other_id = 0; other_id < GameDataStateStorage.fields_.vehicle_current_count_;
                         other_id++) {
                        if (Vehs[other_id].faction_id == faction_id
                            && VehPrototypes[Vehs[other_id].proto_id].plan == PLAN_TERRAFORMING
                            && other_id != veh_id) {
                            int dist = vector_dist(Vehs[other_id].x, Vehs[other_id].y,
                                PlayersData[faction_id].goals[index].x,
                                PlayersData[faction_id].goals[index].y) << 8;
                            if (search_id >= 0 && (Bases[search_id].state & 0x20)
                                && Vehs[other_id].home_base_id != search_id) {
                                dist *= 3;
                            }
                            if (dist < movement) {
                                closer = 1;
                                break;
                            }
                        }
                    }
                    if (closer) {
                        continue;
                    }
                    if (assigned[index] && (search_id < 0 || Vehs[veh_id].home_base_id != search_id)) {
                        continue;
                    }
                }
                int owner = whose_territory(faction_id, PlayersData[faction_id].goals[index].x,
                    PlayersData[faction_id].goals[index].y, 0, 0);
                if (owner >= 0 && owner != faction_id) {
                    const int attack_flags = has_treaty(faction_id, owner,
                        DTREATY_VENDETTA | DTREATY_SHALL_BETRAY | DTREATY_UNK_800);
                    if (!attack_flags) {
                        if (has_treaty(faction_id, owner, DTREATY_UNK_100000)) {
                            continue;
                        }
                        if (!has_treaty(faction_id, owner, DTREATY_PACT)) {
                            if (has_treaty(faction_id, owner, DTREATY_TREATY)) {
                                continue;
                            }
                            // Mac twin (0x1C190 `slwi r22, r22, 1`): the distance
                            // itself is doubled, halved and divided; no copy.
                            movement *= 2;
                        }
                    }
                }
                if (PlayersData[faction_id].goals[index].type == AI_GOAL_PRIORITY_COMBAT) {
                    const BOOL artillery = has_abil(Vehs[veh_id].proto_id, ABL_ARTILLERY);
                    if (!artillery
                        || Chassis[VehPrototypes[Vehs[veh_id].proto_id].chassis_id].triad) {
                        continue;
                    }
                    movement /= 2;
                }
                const int cost = movement / remaining_priority;
                if (cost < best_value) {
                    best_value = cost;
                    winner = index;
                }
            }
            if (winner < 0) {
                continue;
            }
            if (Vehs[veh_id].move_to_ai_type < '3' || Vehs[veh_id].move_to_ai_type > '5') {
                assigned[winner]++;
            }
            int goal_x = PlayersData[faction_id].goals[winner].x;
            int goal_y = PlayersData[faction_id].goals[winner].y;
            go_to(veh_id, '1', goal_x, goal_y);
            if (PlayersData[faction_id].goals[winner].type == AI_GOAL_SCOUT) {
                Vehs[veh_id].state |= 0x40000000;
            }
            if (PlayersData[faction_id].goals[winner].type == AI_GOAL_DEFEND) {
                base_id = base_at(goal_x, goal_y);
                if (base_id >= 0 && Bases[base_id].faction_id_current == faction_id) {
                    Bases[base_id].state |= 0x8000000;
                    if (!((1 << faction_id) & GameDataStateStorage.fields_.lock_masks_.human_mask_)) {
                        base_reset(base_id, 0);
                    }
                }
            }
        }
    }
    wipe_goals(faction_id);
}


/*
Purpose: Send the unit toward the given tile the long way round - by water - choosing the anchorage
         next to it that fronts the most of the destination's own landmass.
// ORIGINAL: 0x00564890 ?set_course@@YAXHDHH@Z 0x00564890-0x00564B82 BYTE_EXACT
// TRIED: call structure already matches (`osmx calls --all` lists only
//            base_at and base_on_sea, same as the image's own `calls` list),
//            so the gap is register/control-flow noise across a 754-byte,
//            21-candidate scoring loop, not a missing inline or a wrong
//            callee. Best flag set /O2 /Ob0 /Gy /GR- /Oy- /GX, 0.558
//            similar. Not chased further in this pass - the semantic content
//            is already verified (mutant sweep kills 28/30, two equivalent).
// size      754 bytes
// prototype void (__cdecl ?set_course@@YAXHDHH@Z)(int vehID, int8 type, int xCoord, int yCoord)
// callers   2   call targets   2
// kind      game
// flags     frame;hidden;sp_ready;purged_ok
// calls     0x004E3A50 0x0050DE50
Return Value: n/a
Status: Complete

The direct answer comes first and is narrow: only when the destination is in the SAME region as
the unit AND the unit is itself afloat - its own tile below ALT_BIT_SHORE_LINE - does this hand
the coordinates straight to go_to. Anything else is a crossing, and the rest of the body picks
where to cross to.

The candidates are the 21 tiles of the destination's base radius, and each must be water. Which
water is decided by what the unit is sitting in: a unit inside a base asks base_on_sea whether
that base touches the candidate's sea region, and a unit at sea requires the candidate to be in
its own region. That is the reachability test, and it is the only one - nothing here checks
distance or fuel.

Each surviving candidate is then scored by FRONTAGE: how many of its eight neighbours are land,
belong to the DESTINATION's region, and hold no base. Land is the same ALT_BIT_SHORE_LINE line
read the other way round, the region is the destination's rather than the candidate's, and the
base test is base_who() - which answers -1 both for an empty tile and for a base tile whose owner
nibble is 0xF, so only a real faction-owned base takes a neighbour out of the count.

The best frontage wins, and the starting bar depends on the destination itself: zero when the
destination is land, minus one when it is water. A water destination therefore accepts an
anchorage that fronts NOTHING, which is what lets a unit be sent to open sea at all; a land
destination will not move the unit unless some anchorage fronts at least one tile of it.

Ties keep the earlier candidate, and every improvement re-issues the order, so the unit ends up
aimed at the last candidate that strictly beat everything before it.

The x wrap is the shared wrap_map_x inline (x < 0 tested first, as the image does).

Verification note: the sweep against recovery-gameplay-tests kills 28 of 30 valid mutants twice
over, and both survivors are equivalences rather than untested behaviour.

  - Widening the neighbour loop to nine reaches RadiusBase entry 8, which is (0, 0) - the
    anchorage itself. Three lines earlier the anchorage was required to be below
    ALT_BIT_SHORE_LINE, and a neighbour is required to be at or above it, so that iteration can
    never reach the count no matter what the map holds.
  - Swapping `best_frontage = frontage;` with the go_to call behind it. go_to writes Veh fields
    and reads Vehs and VehPrototypes; the assignment reads a local the callee cannot name and
    writes a local the callee cannot see. Neither statement observes the other's effect, in
    either order.
*/
void __cdecl set_course(int veh_id, char type, int x, int y) {
    Veh &veh = Vehs[veh_id];
    int veh_region = region_at(veh.x, veh.y);
    int base_id = base_at(veh.x, veh.y);
    Map *destination = map_loc(x, y);
    int dst_region = destination->region;
    if (veh_region == dst_region
        && is_ocean(veh.x, veh.y)) {
        go_to(veh_id, type, x, y);
        return;
    }
    int best_frontage = ((destination->climate & ~0x1F) >= ALT_BIT_SHORE_LINE) ? 0 : -1;
    for (int i = 0; i < 21; i++) {   // the destination's own base radius
        int x_radius = wrap_map_x(x + RadiusOffsetX[i]);
        int y_radius = y + RadiusOffsetY[i];
        if (!on_map(x_radius, y_radius)) {
            continue;
        }
        Map *anchorage = map_loc(x_radius, y_radius);
        if ((anchorage->climate & ~0x1F) >= ALT_BIT_SHORE_LINE) {
            continue;
        }
        if (base_id >= 0) {
            if (!base_on_sea(base_id, anchorage->region)) {
                continue;
            }
        } else if (anchorage->region != veh_region) {
            continue;
        }
        int frontage = 0;
        for (int j = 0; j < 8; j++) {
            int x_adj = wrap_map_x(x_radius + VehMoveDeltaX[j]);
            int y_adj = y_radius + VehMoveDeltaY[j];
            if (!on_map(x_adj, y_adj)) {
                continue;
            }
            Map *shore = map_loc(x_adj, y_adj);
            if ((shore->climate & ~0x1F) < ALT_BIT_SHORE_LINE) {
                continue;
            }
            if (shore->region != dst_region) {
                continue;
            }
            if (base_who(x_adj, y_adj) >= 0) {
                continue;
            }
            frontage++;
        }
        if (frontage > best_frontage) {
            best_frontage = frontage;
            go_to(veh_id, type, x_radius, y_radius);
        }
    }
}

// ORIGINAL: 0x00564B90 ?assemble_passengers@@YAXHHH@Z 0x00564B90-0x00564D90 BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["git:6e78872480ef8b4a486516e322f23e9f8652665d:src/recovered/units/00564b90.cpp", "pinned:terranx_original.exe:01901cbf7196b0c5d0df9540a029520f5df8fd9a6b343deef8b5663872805fcf", "recovery/tasks/game-logic-seed-owner-coverage.json; preserve original extents and historical seed lessons. Ordinary owned literals have pinned content provenance, not exact original data-allocation claims."], "reason": "Recover full passenger-goal orchestration with real region_total_bases and unk_77 arrays, vendetta/contiguity tests and colony/defend/attack/scout goal order."}
void __cdecl assemble_passengers(int base_id, int mode, int priority) {
    const int x = Bases[base_id].x;
    const int y = Bases[base_id].y;
    const int faction_id = Bases[base_id].faction_id_current;
    const int region = region_at(x, y);
    int disconnected_factions = 0;

    for (int other_faction = 1; other_faction < MaxPlayerNum; ++other_faction) {
        if (other_faction == faction_id) {
            continue;
        }

        if (!has_treaty(faction_id, other_faction, DTREATY_VENDETTA)) {
            continue;
        }

        if (PlayersData[other_faction].region_total_bases[region] == 0 ||
            contiguous(other_faction, faction_id, region, 1) == 0) {
            ++disconnected_factions;
        }
    }

    Bases[base_id].state |= BSTATE_UNK_1;
    Bases[base_id].assembly_turns = 2;

    if (mode != 8 || (PlayersData[faction_id].region_flags[region] & 0x0800) != 0) {
        if (disconnected_factions <
            range(PlayersData[faction_id].ai_growth -
                      PlayersData[faction_id].ai_fight -
                      GameDataStateStorage.fields_.turn_current_num_ / 100 + 2,
                  0, 99)) {
            add_goal(faction_id, AI_GOAL_COLONIZE,
                     stack_check(veh_at(x, y), STACK_PLAN, PLAN_COLONIZATION,
                                 faction_id, -1) != 0 ? 1 : priority,
                     x, y, -1);
        }

    }
    if (mode > 2) {

    add_goal(faction_id, AI_GOAL_DEFEND, priority, x, y, -1);
    add_goal(faction_id, AI_GOAL_ATTACK, priority, x, y, -1);
    add_goal(faction_id, AI_GOAL_UNK_3, priority, x, y, -1);
    }
    if (mode == 7) {
        add_goal(faction_id, AI_GOAL_SCOUT, 1, x, y, -1);
    }
}

/*
Purpose: Say whether a convoy-to-nearest-base order is possible from a tile:
         reject occupied-enemy stacks, then walk the base array - wrapping
         the x distance on a wrapping map - and reject when any base within
         convoy range (the hex distance minus the diamond correction below
         three) has the approach direction bit set in its worked-tile word.

// ORIGINAL: 0x00564D90 ?can_convoy@@YAHHH@Z 0x00564D90-0x00564EAA FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence":["veh.h owns the actual Veh and Base arrays and the vehicle APIs veh_at/stack_check; base.h/map.h own the traversed Base records, map globals, and radius_move API.","console.cpp and enemy.cpp are current source callers and both include veh.h; the duplicate console.h declaration is removed in favor of the actual vehicle API header.","The redundant four abs calls, x-wrap guard, pointer walk, worked-radius test, and early rejection order remain unchanged."],"reason":"Move the complete convoy eligibility helper beside the vehicle owner and expose its existing cdecl API through veh.h without simplifying its distance or call sequence."}
// TRIED: transcribing Ghidra's redundant double-abs() calls (abs(dx) and abs(abs(dx))) literally rather than simplifying them away, since the original genuinely emits four `_abs` calls per loop iteration, not two. Landed as MISMATCH at 0.78 similarity: the remaining gap starts with the prologue's `push ecx` filler (a one-slot local reserved with a throwaway push instead of `sub esp,4`) that this body's local declaration order does not reproduce.
// size      282 bytes
// prototype int (__cdecl ?can_convoy@@YAHHH@Z)(int32 xCoord, int32 yCoord)
// callers   2   call targets   4
// kind      game
// flags     frame;sp_ready;purged_ok
// calls     0x005A65D0 0x005B9580 0x005BFE90 0x00644F3A
// notes     Seed provenance (TRIED): the image's four _abs calls per
//           iteration are kept (including the redundant re-abs of the
//           already-wrapped dx) and the walk stays a pointer walk over the
//           0x134-byte base records. The surviving divergence is the
//           prologue's one-slot local reserved by a throwaway `push ecx`
//           (the mon_* family wall), so the body is not measured exact.
Return Value: 0 impossible, 1 possible
Status: Coverage transcription - unclaimed body, seed
        git:276d612614085e5d57743cf8cc92903d9468e346:src/unrecovered/00564d90.cpp retained.
LEVER: veh_at nested in the stack_check call, an indexed Bases[i] loop, and
        x_dist plus vector_dist(int, int) as inline helpers.
*/
int __cdecl can_convoy(int x, int y) {
    if (stack_check(veh_at(x, y), STACK_ORDER, ORDER_CONVOY, -1, -1) != 0) {
        return 0;
    }
    for (int i = 0; i < GameDataStateStorage.fields_.base_current_count_; i++) {
        const int base_y = Bases[i].y;
        if (vector_dist(x, y, Bases[i].x, base_y) <= 2) {
            const int dir = radius_move(Bases[i].x, Bases[i].y, x, y, 0x15);
            if (dir >= 0 && (Bases[i].resource_sqr_radius & (1 << dir)) != 0) {
                return 0;
            }
        }
    }
    return 1;
}

/*
Purpose: Check whether a sensor array is worth building on the specified tile.
// ORIGINAL: 0x00564EB0 ?good_sensor@@YAHHHH@Z 0x00564EB0-0x00565157 BYTE_EXACT
// size      679 bytes
// prototype int (__cdecl ?good_sensor@@YAHHHH@Z)(int factionID, int xCoord, int yCoord)
// callers   2   call targets   5
// kind      game
// flags     frame;hidden;sp_ready;purged_ok
// calls     0x004E3A50 0x004E3EF0 0x00592030 0x005B9F20 0x005BF010
Return Value: Is the tile a good sensor site? true/false
Status: Complete

TRIED: wrap_map_x in both loops, base_who, and the shift forms of the rocky and
altitude tests make the shape exact apart from the first loop's x_radius register
(edi in the image) and its flat-map block order. has_tech stays a real call.
LEVER: the first loop's wrap as a flat-first ternary gives the image's block order
(MNEMONIC_ONLY 240/242). The fungus test as the Mac's alt_at(x, y) call (round 31)
fixed the last reload order of faction/y/x (fe-exact).

Three questions in order, and every one of them can answer no on its own.

WHO OWNS IT. The tile must already be the faction's own territory, and if it is fungus at
ALT_BIT_OCEAN_SHELF or above the faction must hold Rules.tech_improve_fungus_sqr - the same
technology that lets it work a fungus square at all, at offset 0x3C of RulesBasic.

IS IT WANTED. The 25 tiles of the surrounding radius are scanned. Any one of them that already
carries a sensor standing on the faction's own territory answers no outright, which is what stops
sensors being stacked on top of each other. Then, for the NINE innermost tiles only, three
independent reasons to want one are collected as bits of a mask:

  1 - the tile is not the faction's own territory. A sensor on the border is worth having.
  2 - one of the nine holds a base of this faction.
  4 - that base has no sensor anywhere in its own 25-tile radius.

A mask of zero answers no. Nothing here weighs the three against each other; any one will do, and
2 without 4 is reachable because the base's radius is larger than the nine tiles just searched.

Note that bit 2 is set once per qualifying base and bit 4 is decided per base, so a second base
without cover sets 4 even when the first one had it. The original tests the flags only for being
nonzero, so this is a distinction without a difference, and it is reproduced as written.

IS THE TILE FREE. A resource bonus, a base, a monolith, a condenser, a thermal borehole, a mine or
a solar collector each answer no, because the sensor would displace something already there. What
is left answers yes when it is ROCKY, or when it is arid - neither RAINFALL_RAINY nor
RAINFALL_MOIST - which are the tiles worth least as terrain. Anything else answers yes only if it
is fungus at ALT_BIT_OCEAN_SHELF or above, and no otherwise.

Verification note: the sweep against recovery-gameplay-tests kills 23 of 31 valid mutants twice
over, and the eight survivors are two proven equivalences rather than untested behaviour.

BIT 4 CANNOT CHANGE THE ANSWER, and neither can the 25-tile search that decides it. Seven
survivors are that one fact: the `25 -> 0`, `0 -> 1` and `< -> <=` mutants of the inner loop, the
inverted territory comparison inside it, the dropped `base_covered = true`, the dropped
`reasons |= 4` and its `4 -> 0`. The proof is short. `reasons` is written in exactly three places
and read in exactly one, `if (!reasons)`. Bit 4 is set only inside the block that has already
executed `reasons |= 2` two statements earlier, so every state in which bit 4 could be set is
already nonzero, and nothing distinguishes 6 from 2. The whole cover search is therefore dead as
far as the return value goes - in the original as much as here, since this is a transcription of
what 0x00564FEE through 0x00565076 does.

It is kept because it is what the original executes, and because it is not quite side-effect
free: is_sensor falls through to base_find, which writes BaseFindDist. That write is overwritten
again by every later on-map iteration of the OUTER loop, so it survives the call only when the
base sits in the inner nine and every remaining radius tile is off the map - which no fixture
here builds and which changes nothing this function returns either way.

The eighth survivor is bonus_at's third argument. The parameter is declared UNUSED in
map_grid.cpp:00592030's recovery and read nowhere in its body, so 0 and 1 are the same call. The
original passes 0 and so does this.
*/
int __cdecl good_sensor(int faction_id, int x, int y) {
    if (whose_territory(faction_id, x, y, NULL, false) != faction_id) {
        return false;
    }
    Map *tile = map_loc(x, y);
    if (tile->bit & BIT_FUNGUS && alt_at(x, y) >= ALT_OCEAN_SHELF
        && !has_tech(Rules.tech_improve_fungus_sqr, faction_id)) {
        return false;
    }
    int reasons = 0;
    // Nested tests, no `continue`, and one && chain in the inner scan: the
    // Mac build's branch structure (2026-11-22, 5 -> 3 fe rows).
    for (int i = 0; i < 25; i++) {
        int x_radius = wrap_map_x(x + RadiusOffsetX[i]);
        int y_radius = y + RadiusOffsetY[i];
        if (on_map(x_radius, y_radius)) {
            if (is_sensor(x_radius, y_radius)
                && whose_territory(faction_id, x_radius, y_radius, NULL, false) == faction_id) {
                return false;
            }
            if (i < 9) {   // the inner ring only
                int base_id = base_at(x_radius, y_radius);
                if (base_id >= 0 && Bases[base_id].faction_id_current == faction_id) {
                    reasons |= 2;
                    BOOL base_covered = false;
                    for (int j = 0; j < 25; j++) {
                        int x_base = wrap_map_x(x_radius + RadiusOffsetX[j]);
                        int y_base = y_radius + RadiusOffsetY[j];
                        if (on_map(x_base, y_base) && is_sensor(x_base, y_base)
                            && whose_territory(faction_id, x_base, y_base, NULL, false) == faction_id) {
                            base_covered = true;
                            break;
                        }
                    }
                    if (!base_covered) {
                        reasons |= 4;
                    }
                }
                if (whose_territory(faction_id, x_radius, y_radius, NULL, false) != faction_id) {
                    reasons |= 1;
                }
            }
        }
    }
    if (!reasons || bonus_at(x, y, 0) || base_who(x, y) >= 0) {
        return false;
    }
    if (bit_at(x, y) & (BIT_MONOLITH | BIT_CONDENSER | BIT_THERMAL_BORE)
        || bit_at(x, y) & (BIT_MINE | BIT_SOLAR_TIDAL)) {
        return false;
    }
    if (rocky_at(x, y) > ROCKINESS_ROLLING || !climate_at(x, y)) {
        return true;   // rocky or arid
    }
    return (bit_at(x, y) & BIT_FUNGUS) && alt_at(x, y) >= ALT_OCEAN_SHELF;
}


/*
Purpose: Return 1 immediately for a unity-bonus tile. Otherwise select the
         last pact or own base in the eight-neighbor movement table, stopping
         early on an own base. Return 1 if that base has an adjacent tile
         other than the input whose altitude is below shore and which either
         lacks fungus or lies below the ocean-shelf altitude; else return 0.

// ORIGINAL: 0x00565160 sub_565160 0x00565160-0x0056531A FILE BYTE_EXACT
// symbol    ?nutrient_bonus_or_nearby_friendly_base@@YAHHHH@Z
// TRIED (seed): two-phase radius-table scan (find owning base, then scan
//            around it) with direct treaty-flags array indexing; reaches #11
//            before the second bonus_at-style helper call ordering
// size      442 bytes
// prototype
// callers   0   call targets   2
// kind      game
// flags     frame;sp_ready;purged_ok
// calls     0x004E3A50 0x00592030
Return Value: 1 for the bonus or a qualifying neighbor, 0 otherwise.
Status: Coverage transcription - unclaimed body. The original mapping and
        seed evidence remain in git:276d612614085e5d57743cf8cc92903d9468e346:src/unrecovered/00565160.cpp without a
        BYTE_EXACT claim. VehMoveDeltaX/Y provide the scan order, Bases
        provide the x/y/owner triple, PlayersData owns the pact flags, and
        Map owns the climate and fungus bits. The image calls bonus_at out
        of line; source inlining remains a separate measurement question.
*/
int __cdecl nutrient_bonus_or_nearby_friendly_base(int faction_id, int tile_x, int tile_y) {
    int found = -1;
    if (bonus_at(tile_x, tile_y, 0) == 3) {
        return 1;
    }
    for (int i = 0; i < 8; i++) {
        int x = wrap_map_x(tile_x + VehMoveDeltaX[i]);
        int y = tile_y + VehMoveDeltaY[i];
        if (on_map(x, y)) {
            int base_id = base_at(x, y);
            if (base_id >= 0) {
                int owner = Bases[base_id].faction_id_current;
                if (owner == faction_id
                    || has_treaty(faction_id, owner, DTREATY_PACT)) {
                    found = base_id;
                    if (owner == faction_id) {
                        break;
                    }
                }
            }
        }
    }
    if (found >= 0) {
        int base_x = Bases[found].x;
        int base_y = Bases[found].y;
        for (int i = 0; i < 8; i++) {
            int x = wrap_map_x(base_x + VehMoveDeltaX[i]);
            int y = base_y + VehMoveDeltaY[i];
            if ((x != tile_x || y != tile_y) && on_map(x, y)) {
                Map *tile = map_loc(x, y);
                int altitude = tile->climate & ~0x1F;
                if (altitude < ALT_BIT_SHORE_LINE
                    && (!(tile->bit & BIT_FUNGUS) || altitude < ALT_BIT_OCEAN_SHELF)) {
                    return 1;
                }
            }
        }
    }
    return 0;
}

/*
Purpose: Decide which Former order, if any, should be issued on the specified tile.
// PARKED (w1 r57): the Mac twin reads the soil tech at each call (no local), and so does the image's 0x565D71 edx temporary; written that way, plant_value's L2302 block references 3 candidates instead of 4, so it ranks -34 against sym2cc's -32 in pass 3, and from there crop beats faction_id for edi in pass 11 (73 rows: crop/elev slots swap). The image needs a 4th candidate in that block or a +2 elsewhere; 30 spellings in .opensmacx/work/w1/r57.
// ORIGINAL: 0x00565320 ?can_terraform@@YAHHHHHH@Z 0x00565320-0x00565F1E BYTE_EXACT
// LEVER: real-bitmask-calls the two facility checks in the forest-value block
//   are `has_fac_built_call` (base.h), not `has_fac_built`. The image CALLS
//   `bitmask` at 0x0050BA00 twice, from 0x00565449 and 0x00565487; the plain
//   spelling folds `MEASURED inline bitmask` into a shift/and and this body
//   then made 26 calls against the image's 28 - `call_diff` FEWER. With the
//   forwarder the counts agree, 28 against 28, and best similarity moved
//   0.168 -> 0.207 at `/c /O2 /Gy /GR- /Oy- /GX`. That is a call the image
//   really makes, so the fix stands on its own regardless of the tier.
// TRIED: not attempted to byte-exactness this pass - out of budget, and
//   said so rather than half-ground. Measured 2026-08-22 over all ten flag
//   sets: best 0.214 at `/c /O2 /Ob0 /Gy /GR- /Oy- /GX`, 15 of 1113
//   instructions. The gap is SIZE, not one lever: this tree compiles 1,566
//   instructions against the image's 1,113, a 40% excess, across 51 differing
//   runs, and that shape says the image leaves out-of-line what this tree
//   inlines somewhere in the accessor chain rather than that any one
//   expression is spelled wrong. The divergence opens at instruction 3, on
//   the `map_loc` index: the image reads MapLongitude at the fixed 0x0068FAF0
//   while this tree reads it as a linker symbol, and the base-in-tile test
//   arrives as `mov ecx, 1; test cl, bl` instead of a folded memory-operand
//   test. Anyone picking this up should start from `osmx calls` plus
//   `inline_candidates.py` on the accessors this body reaches, not from the
//   listing: with 453 instructions of excess, the first divergence is not
//   where the cause is.
// size      3070 bytes
// prototype int (__cdecl ?can_terraform@@YAHHHHHH@Z)(int factionID, int xCoord, int yCoord, int, int baseID)
// callers   3   call targets   6
// kind      game
// flags     frame;sp_ready;purged_ok
// calls     0x004E3EF0 0x004E6E50 0x0050BA00 0x00592030 0x005B9F20 0x005BAB40
Return Value: The ORDER_* to issue, or ORDER_NONE for none
Status: Complete

THE NAME IS A PREDICATE AND THE FUNCTION IS NOT ONE. It returns an OrderType id from veh.h -
ORDER_FARM, ORDER_MINE, ORDER_SOLAR_COLLECTOR, ORDER_PLANT_FOREST, ORDER_REMOVE_FUNGUS,
ORDER_PLANT_FUNGUS, ORDER_TERRAFORM_UP - or ORDER_NONE. ORDER_x is TERRA_x + 4, the same offset
contribution() above already uses, and every returned constant is guarded by the matching
Terraforming[] prerequisite: 4 by TERRA_FARM's, 6 by TERRA_MINE's, 7 by TERRA_SOLAR_TIDAL's,
8 by TERRA_FOREST's, 14 by TERRA_REMOVE_FUNGUS's, 15 by TERRA_PLANT_FUNGUS's, and 20 by
terrain_avail(TERRA_RAISE_LAND). Console::give_hints reads the answer as a value rather than a
truth, comparing it against 4 at 00513311.

ORDER_FARM covers the soil enricher as well as the farm: in this game the enricher is built by
issuing "build farm" on a tile that already has one, so the two share order 4.

WHERE IT SPLITS. A tile that already holds somebody's base is refused outright. Everything after
that divides on the tile's own altitude at ALT_BIT_SHORE_LINE.

BELOW THE SHORE LINE. Deep water - anything under ALT_BIT_OCEAN_SHELF - is only ever raised.
On the shelf, fungus is removed if the faction's fungus yield is worth less than 4 and the human
player has asked for automatic fungus removal; bare shelf gets a kelp farm, and failing that a
mining platform or a tidal harness chosen by censusing the owning base's own 21-tile radius for
mines and harnesses already standing on water. A shelf tile that already has a farm and not yet
an enricher gets order 4 again.

ABOVE IT. Foreign territory without a pact refuses. Fungus is removed unless the base's
eco-damage-adjusted terrain value says the fungus is worth more. A monolith refuses; so does an
existing forest that is worth more than the terrain. What is left runs a cascade of
solar / mine / farm / enricher rules over crop yield, rockiness, rainfall, elevation, resource
bonus and the owning base's three planning bits, and then asks two closing questions: is a
forest worth more than the terrain, and after that is fungus worth more than the forest.

force_improve is the fourth parameter and it is the AI's "I already want this tile improved"
flag - base_terraform passes 1, Console::give_hints passes 0, and enemy_move passes
at_goal(faction_id, AI_GOAL_TERRAFORM_LAND, x, y). Each of its four reads turns a marginal tile
into a definite order.

Verification note: five kinds of unreachable code are transcribed as written rather than
deleted, and a mutation sweep will report them as survivors.

  1. elev CANNOT BE ZERO here. The land tail is entered only when (climate & 0xE0) >=
     ALT_BIT_SHORE_LINE, which is alt_at(x, y) >= ALT_SHORE_LINE, and elev is alt_at(x, y) - 2 floored at
     zero, so elev >= 1 always. That makes `!elev` at the solar rule and at the rolling-mine
     rule, `elev == 0` in the plant_value adjustment, and the `elev != 0` forest rejection all
     constant. The last one is the one that matters: it means a tile that already has a farm can
     never be forested, and the rainfall and is_human tests behind it are unreachable. True of
     the original at 00565A23, 00565ADC, 00565B64, 00565DC5 and 00565E4C, not just of this
     transcription.

  2. `rockiness < ROCKINESS_ROCKY` inside the BSTATE_TERRA_WANT_MINERALS mine rule is reached only after
     `rockiness > ROCKINESS_ROLLING` has already been excluded (00565BB2), so it is constant.

  3. The owner nibble is masked to 0xF before `owner >= 0` is asked (0056535A), so that half of
     the base guard is constant.

  4. A DEAD COMPARISON, collapsed rather than transcribed. At 00565A7B the original computes
     `(crop >= has_farm) + 2` and branches on the result being zero; the value is 2 or 3, so the
     branch is never taken and both arms of the enclosing `if (crop)` reach order = ORDER_MINE.
     The block therefore is `if (bonus == 2 || rockiness == ROCKINESS_ROCKY) order = ORDER_MINE`,
     which is what is written below. The comparison has no side effect - only flags - so unlike
     a dead call there is nothing to preserve. Its shape shows the intent: has_farm is the RAW
     `bit & BIT_FARM`, 0 or 0x8000, so `crop >= has_farm` was meant to be the
     `crop >= (has_farm ? 2 : 1)` used three times elsewhere in this function.

  5. Two calls whose results the original throws away, kept because they are what it executes
     and because deleting one is a purity claim about another translation unit:
     bonus_at(x, y, 0) on the sea path (005655FD, EAX overwritten at 00565609) and
     has_tech(Terraforming[TERRA_FARM].preq_tech, faction_id) on the land path (005659F3, EAX
     overwritten at 005659F8 and the same question asked again for real at 00565BF1).

Bug note: both fungus-removal paths read Terraforming[TERRA_REMOVE_FUNGUS].preq_tech_SEA
(006919C4). On the sea path that is right. On the land path (0056596A) it should be preq_tech at
006919C0, and every other land/sea pair in the function is correctly discriminated. Stock
terraform.txt gives Remove Fungus the same technology for both, so it is invisible in a default
game and visible in a mod that splits them. Transcribed as written.
*/
int __cdecl can_terraform(int faction_id, int x, int y, int force_improve, int base_id) {
    if (base_who(x, y) >= 0) {
        return ORDER_NONE;
    }
    Map *tile = map_loc(x, y);
    unsigned int bit = tile->bit;
    // Fungus in deep water does not count: the altitude is the tile's own.
    BOOL has_fungus = (bit & BIT_FUNGUS) && alt_at(x, y) >= ALT_OCEAN_SHELF;
    unsigned int has_mine = bit & BIT_MINE;
    unsigned int has_solar = bit & BIT_SOLAR_TIDAL;
    unsigned int has_farm = bit & BIT_FARM;
    unsigned int has_soil_enricher = bit & BIT_SOIL_ENRICHER;
    unsigned int has_forest = bit & BIT_FOREST;
    BOOL is_special = (bit & (BIT_CONDENSER | BIT_ECH_MIRROR | BIT_THERMAL_BORE))
        || (((bit2_at(x, y) & (BIT2_LANDMARK_SUPPRESSED | BIT2_VOLCANO)) == BIT2_VOLCANO)
            && !code_at(x, y));  // landmark code zero, ie. the volcano's own tile
    int fungus_value = PlayersData[faction_id].tech_fungus_[RSC_NUTRIENTS]
        + PlayersData[faction_id].tech_fungus_[RSC_MINERALS]
        + PlayersData[faction_id].tech_fungus_[RSC_ENERGY];
    int forest_value = ResourceInfo[RSCINFO_FOREST_SQ].yield[RSC_NUTRIENTS]
        + ResourceInfo[RSCINFO_FOREST_SQ].yield[RSC_MINERALS]
        + ResourceInfo[RSCINFO_FOREST_SQ].yield[RSC_ENERGY];
    if (base_id >= 0) {
        // REAL bitmask() CALLS, not the folded shift/and: the image calls
        // 0x0050BA00 twice, at 0x00565449 and 0x00565487, which is what
        // `has_fac_built_call` (base.h) is for. Plain `has_fac_built` inlines
        // `MEASURED inline bitmask` and this body then makes 26 calls against
        // the image's 28.
        if (has_fac(FAC_TREE_FARM, base_id, 0)) {
            forest_value++;
        }
        if (has_fac(FAC_HYBRID_FOREST, base_id, 0)) {
            forest_value += 2;
        }
    }
    if (PlayersData[faction_id].ai_growth && !PlayersData[faction_id].ai_power
        && !PlayersData[faction_id].ai_wealth && !PlayersData[faction_id].ai_tech
        && PlayersData[faction_id].ai_fight < 0 && !is_human(faction_id)) {
        forest_value++;   // a growth-only AI plan likes forest one point more
    }
    // Mac twin: is_ocean(x, y), then alt_at / rocky / climate reads of the
    // same tile; VC6 CSEs the one climate load (eax, copied to esi only on
    // the land arm at 0x565849) and the shelf test reuses the masked value.
    if (is_ocean(x, y)) {
        // ---- water ---------------------------------------------------------
        if (has_fungus) {
            if (fungus_value >= 4) {
                return ORDER_NONE;
            }
            if (is_human(faction_id)
                && !(GameDataStateStorage.fields_.game_more_preferences_ & MPREF_AUTO_FORMER_REMOVE_FUNGUS)) {
                return ORDER_NONE;
            }
            return has_tech(Terraforming[TERRA_REMOVE_FUNGUS].prerequisite_tech[1], faction_id)
                ? ORDER_REMOVE_FUNGUS : ORDER_NONE;
        }
        if (alt_at(x, y) < ALT_OCEAN_SHELF) {
            return terrain_avail(TERRA_RAISE_LAND, true, faction_id)
                ? ORDER_TERRAFORM_UP : ORDER_NONE;
        }
        if (bit_at(x, y) & BIT_THERMAL_BORE) {
            return ORDER_NONE;
        }
        if (!has_farm
            && has_tech(Terraforming[TERRA_FARM].prerequisite_tech[1], faction_id)) {
            return ORDER_FARM;   // kelp farm
        }
        if (!has_solar && !has_mine && !is_special) {
            bonus_at(x, y, 0);   // result discarded by the original, see the note above
            if (base_id >= 0) {
                if ((Bases[base_id].state & BSTATE_TERRA_WANT_MINERALS)
                    && has_tech(Terraforming[TERRA_MINE].prerequisite_tech[1], faction_id)) {
                    return ORDER_MINE;
                }
                if ((Bases[base_id].state & BSTATE_TERRA_WANT_ENERGY)
                    && has_tech(Terraforming[TERRA_SOLAR_TIDAL].prerequisite_tech[1], faction_id)) {
                    return ORDER_SOLAR_COLLECTOR;
                }
                if (((Bases[base_id].state & BSTATE_TERRA_WANT_NUTRIENTS)
                        || Bases[base_id].surplus[RSC_NUTRIENTS] < 2)
                    && has_tech(Terraforming[TERRA_SOLAR_TIDAL].prerequisite_tech[1], faction_id)
                    && Rules.tgl_nutrient_effect_with_mine < 0) {
                    return ORDER_SOLAR_COLLECTOR;
                }
            }
            // Mac twin: a second base test for the census (VC6 threads the decided test).
            if (base_id >= 0) {
                // Census the base's own radius for water improvements already standing.
                int mine_count = 0;
                int solar_count = 0;
                if (Rules.tgl_nutrient_effect_with_mine < 0) {
                    mine_count = 1;
                }
                for (int i = 0; i < 21; i++) {
                    int x_radius = wrap_map_x(Bases[base_id].x + RadiusOffsetX[i]);
                    int y_radius = Bases[base_id].y + RadiusOffsetY[i];
                    if (!on_map(x_radius, y_radius)) {
                        continue;
                    }
                    if (!is_ocean(x_radius, y_radius)) {
                        continue;   // land
                    }
                    if (bit_at(x_radius, y_radius) & BIT_MINE) {
                        mine_count++;
                    }
                    if (bit_at(x_radius, y_radius) & BIT_SOLAR_TIDAL) {
                        solar_count++;
                    }
                }
                if (mine_count
                        + (has_tech(Terraforming[TERRA_MINE].prerequisite_tech[1], faction_id) ? 0 : 1)
                        > solar_count
                    && has_tech(Terraforming[TERRA_SOLAR_TIDAL].prerequisite_tech[1], faction_id)) {
                    return ORDER_SOLAR_COLLECTOR;
                }
            }
            if (has_tech(Terraforming[TERRA_MINE].prerequisite_tech[1], faction_id)
                && (Rules.tgl_nutrient_effect_with_mine >= 0
                    || (base_id >= 0 && Bases[base_id].surplus[RSC_NUTRIENTS] > 1
                        && !(Bases[base_id].state & BSTATE_TERRA_WANT_NUTRIENTS)))) {
                return ORDER_MINE;
            }
        }
        if (has_farm && !has_soil_enricher
            && has_tech(Terraforming[TERRA_SOIL_ENR].prerequisite_tech[1], faction_id)) {
            return ORDER_FARM;   // upgrade the kelp farm to an enricher
        }
        return ORDER_NONE;
    }
    // ---- land --------------------------------------------------------------
    // Mac twin order: order, alt, rockiness, rainfall, crop.
    // `order` is also the answer returned: the forest and fungus rules overwrite it
    // (no separate result local; with one, plant_value loses the pass-1 race that
    // decides the SOIL_ENR region's registers, 0x565CE2-0x565DA0).
    int order = ORDER_NONE;
    int alt = alt_at(x, y);
    int rockiness = rocky_at(x, y);                      // ROCKINESS_FLAT / ROLLING / ROCKY
    int rainfall = climate_at(x, y);
    int crop = crop_yield(faction_id, -1, x, y, 0);
    int elev = sunny(temp_at(x, y), alt);
    // The bonus runs none, nutrient, mineral, energy.
    int bonus = bonus_at(x, y, 0);
    int value = elev + rainfall + rockiness + 1;
    if (has_tech(Terraforming[TERRA_SOIL_ENR].prerequisite_tech[0], faction_id) && has_farm) {
        value++;
    }
    int territory = whose_territory(faction_id, x, y, NULL, false);
    if (territory >= 0 && territory != faction_id
        && !has_treaty(faction_id, territory, DTREATY_PACT)) {
        return ORDER_NONE;
    }
    if (has_fungus) {
        if (base_id >= 0 && Bases[base_id].eco_damage / 2 + value <= fungus_value) {
            return ORDER_NONE;   // the fungus is worth more than the terrain under it
        }
        if (is_human(faction_id)
            && !(GameDataStateStorage.fields_.game_more_preferences_ & MPREF_AUTO_FORMER_REMOVE_FUNGUS)) {
            return ORDER_NONE;
        }
        return has_tech(Terraforming[TERRA_REMOVE_FUNGUS].prerequisite_tech[1], faction_id)
            ? ORDER_REMOVE_FUNGUS : ORDER_NONE;
    }
    // 565987..5659A4: read the tile again after the intervening queries.
    if (bit_at(x, y) & BIT_MONOLITH) {
        return ORDER_NONE;
    }
    if (has_forest && value <= forest_value) {
        return ORDER_NONE;
    }
    BOOL mine_tech = has_tech(Terraforming[TERRA_MINE].prerequisite_tech[0], faction_id);
    BOOL solar_tech = has_tech(Terraforming[TERRA_SOLAR_TIDAL].prerequisite_tech[0], faction_id);
    has_tech(Terraforming[TERRA_FARM].prerequisite_tech[0], faction_id);   // result discarded, see above
    if (!has_mine && !has_solar && !is_special) {
        if (solar_tech && elev
            && (((rockiness == ROCKINESS_ROLLING || elev >= 2)
                    && crop >= (has_farm ? 2 : 1))
                || force_improve)) {
            order = ORDER_SOLAR_COLLECTOR;
        }
        if (mine_tech) {
            if (bonus == 2 /* mineral */ || rockiness == ROCKINESS_ROCKY) {
                // BUG(original): the ternary yields 3 or 2, both true, so this always holds.
                // One condition: the image's crop == 0 arm reloads has_farm itself (0x565A8F).
                if (!crop || (crop >= (int)has_farm ? 3 : 2)) {
                    order = ORDER_MINE;
                }
            }
            // Mac twin (2000): the mineral-and-rocky store is its own test;
            // a worked flat or rolling tile on a nutrient-capped mine rule
            // skips the rolling/energy stores.
            if (bonus == 2 && rockiness == ROCKINESS_ROCKY) {
                order = ORDER_MINE;
            }
            int worked;
            if (rockiness != ROCKINESS_ROCKY && Rules.tgl_nutrient_effect_with_mine < 0
                && (worked = crop + (has_farm ? 0 : 1)) > 1) {
                if (rockiness == ROCKINESS_FLAT && worked > 2
                    && force_improve && has_farm && !order) {
                    order = ORDER_MINE;
                }
            } else {
                if (rockiness == ROCKINESS_ROLLING && !elev) {
                    order = ORDER_MINE;
                }
                if (bonus == 3 /* energy */) {
                    order = ORDER_MINE;
                }
                if (force_improve && has_farm && !order) {
                    order = ORDER_MINE;
                }
            }
        }
        if (force_improve && has_farm && !order && elev && solar_tech) {
            order = ORDER_SOLAR_COLLECTOR;
        }
        if (base_id >= 0) {
            unsigned int state = Bases[base_id].state;
            if ((state & BSTATE_TERRA_WANT_ENERGY) && solar_tech && elev
                && (crop >= (has_farm ? 2 : 1) || elev > 1)) {
                order = ORDER_SOLAR_COLLECTOR;
            }
            if ((state & BSTATE_TERRA_WANT_MINERALS) && mine_tech) {
                if (crop >= (has_farm ? 3 : 2)) {
                    order = ORDER_MINE;
                }
                BOOL wants_mine = rockiness > ROCKINESS_ROLLING || bonus == 2
                    || (rainfall != 0 && rockiness < ROCKINESS_ROCKY && elev < 2);
                if (wants_mine && (has_farm || crop >= 2)) {
                    order = ORDER_MINE;
                }
            }
        }
    }
    if (has_tech(Terraforming[TERRA_FARM].prerequisite_tech[0], faction_id) && !has_farm
        && rockiness < ROCKINESS_ROCKY) {
        // 565C15..565C59: one fresh tile and bit snapshot for these guards.
        Map *const farm_tile = map_loc(x, y);
        const unsigned int farm_bits = farm_tile->bit;
        if (!(farm_bits & BIT_THERMAL_BORE)
            && (farm_tile->visible[0] & (BIT2_LANDMARK_SUPPRESSED | BIT2_VOLCANO)) != BIT2_VOLCANO
            && !(farm_bits & BIT_ECH_MIRROR)
            && (crop < 2 || has_tech(Rules.tech_three_nutrients_sqr, faction_id)
                || bonus == 1 /* nutrient */)) {
            // Mac twin (0x1DF08..0x1DF60): four independent tests, no else
            // chain or forced-farm flag (compiles identically).
            if (has_solar || has_mine) {
                order = ORDER_FARM;
            }
            if (base_id >= 0 && (Bases[base_id].state & BSTATE_TERRA_WANT_NUTRIENTS)) {
                order = ORDER_FARM;
            }
            if (order == ORDER_SOLAR_COLLECTOR && crop < 2) {
                order = ORDER_FARM;
            }
            if (order == ORDER_NONE || rainfall < 2) {
                order = ORDER_FARM;
            }
        }
    }
    if (has_tech(Terraforming[TERRA_SOIL_ENR].prerequisite_tech[0], faction_id) && has_farm
        && !has_soil_enricher) {
        // Mac twin: each rule stores ORDER_FARM itself (no enrich flag).
        if (crop > 1
            && (crop != 2 || has_tech(Rules.tech_three_nutrients_sqr, faction_id))) {
            if (has_solar || has_mine) {
                order = ORDER_FARM;
            }
            if (base_id >= 0 && (Bases[base_id].state & BSTATE_TERRA_WANT_NUTRIENTS)) {
                order = ORDER_FARM;
            }
        }
        if (order == ORDER_NONE && (force_improve || crop > 1)) {
            order = ORDER_FARM;
        }
    }
    // What the terrain would be worth if it were planted, scored separately from `value`.
    int plant_value = elev + rainfall + rockiness + 1;
    // The tech id is a scratch load at the call (0x565D71 edx, a round-robin pick).
    if (has_tech(Terraforming[TERRA_SOIL_ENR].prerequisite_tech[0], faction_id) && has_farm) {
        plant_value++;
    }
    if (base_id >= 0) {
        unsigned int state = Bases[base_id].state;
        if (state & BSTATE_TERRA_WANT_NUTRIENTS) {
            if (rainfall > 1) {
                plant_value++;
            }
            if (rainfall == 0) {
                plant_value--;
            }
        }
        if (state & BSTATE_TERRA_WANT_ENERGY) {
            if (elev > 1) {
                plant_value++;
            }
            if (elev == 0) {
                plant_value--;
            }
        }
        if (state & BSTATE_TERRA_WANT_MINERALS) {
            if (rockiness == ROCKINESS_FLAT) {
                plant_value--;
            }
        }
        if (!(state & (BSTATE_TERRA_WANT_MINERALS | BSTATE_TERRA_WANT_NUTRIENTS))) {
            if (has_solar) {
                plant_value++;
            }
        }
    }
    if (rainfall && elev && rockiness == ROCKINESS_ROLLING && GameDataStateStorage.fields_.turn_current_num_ < 50) {
        plant_value++;
    }
    if (has_tech(Terraforming[TERRA_FOREST].prerequisite_tech[0], faction_id)
        && rockiness < ROCKINESS_ROCKY && !has_mine && !has_forest
        && (!has_farm || (!elev && rainfall < 2 && !is_human(faction_id)))
        && !is_special
        // 565E6A..565E90: a fresh lookup at the final forest predicate.
        && (bit2_at(x, y) & (BIT2_LANDMARK_SUPPRESSED | BIT2_VOLCANO)) != BIT2_VOLCANO
        && plant_value < forest_value
        && (!is_human(faction_id)
            || (faction_id == ConsoleGlobal.faction_id_
                && (GameDataStateStorage.fields_.game_preferences_ & PREF_AUTO_FORMER_PLANT_FORESTS)))) {
        order = ORDER_PLANT_FOREST;
    }
    if (has_tech(Terraforming[TERRA_PLANT_FUNGUS].prerequisite_tech[0], faction_id)
        && !is_human(faction_id)) {
        if (rockiness == ROCKINESS_ROCKY) {
            plant_value += has_mine ? 2 : 1;
        }
        if (!is_special) {
            plant_value++;
            if (plant_value < fungus_value) {
                order = ORDER_PLANT_FUNGUS;
            }
        }
    }
    return order;
}

/*
Purpose: Weight the raw odds of an attack by how badly the faction's AI wants that particular
         stack dead. The odds arrive already computed by battle_fight; everything here is a
         strategic multiplier on top of them.
// ORIGINAL: 0x00565F20 ?compute_odds@@YAHHHHHH@Z 0x00565F20-0x005665CC BYTE_EXACT
// TRIED: call structure already matches exactly (`osmx calls --all`'s 15
//            call sites resolve to the same 5 targets as the image's own
//            `calls` list: base_at, at_goal, stack_check x9, has_abil,
//            veh_at x2), so the 123/572 (0.540 best, /O2 /Gy /GR- /Oy- /GX)
//            gap is register/control-flow noise across a 1708-byte function,
//            not a missing inline or wrong callee. Not chased further in
//            this pass - too large for the budget available here.
// size      1708 bytes
// prototype int (__cdecl ?compute_odds@@YAHHHHHH@Z)(int, int factionID, int vehID1, int vehID2, int)
// callers   2   call targets   5
// kind      game
// flags     frame;sp_ready;purged_ok
// calls     0x004E3A50 0x00579CC0 0x005B9580 0x005BF1F0 0x005BFE90
Return Value: Weighted attack odds
Status: Complete

THE BASIS is what the target is worth divided by what the attacker costs. Out in the field the
defender's own prototype cost counts in full and the rest of its stack counts at ONE FIFTH, so a
stack of ten is worth roughly three of them; an Alien Artifact anywhere in that stack adds half
again. On a base tile the stack is ignored and only the defender's own cost is used, because the
garrison gets its own rule below. Either way the result is divided by the attacker's prototype
cost, which is what makes this a cost-effectiveness number rather than a value.

EVERYTHING AFTER THAT IS A DOUBLING, and they compose:

  x2   the defender's plan is PLAN_NAVAL_TRANSPORT or later, i.e. it cannot fight back
  x3/2 an offensive or combat LAND attacker, on a region this faction has no base plan for
  x2   the attacker's domain matches the tile - a sea unit over water or a land unit over land,
       never an air unit - but only for a base tile or a declared AI_GOAL_ATTACK goal
  x2   a base tile whose garrison is one real combat unit or fewer (total minus the ones with no
       offense rating); mutually exclusive with the domain bonus, which returns first
  x4   the unit carries VFLAG_IS_OBJECTIVE

then one of two branches on the attacker's triad.

AN AIR ATTACKER additionally gets x2 for a missile aimed at open water away from a base; and, if
the stack is TERRAFORMING, x2 for not being a missile, x2 over water when the faction carries
player flag 0x80000, and x2 again for each of the two terraform orders. On a base tile it looks
at the eight neighbours for a friendly stack containing LAND units - something already in place
to take the base - and doubles once for the first one it finds. Then, if the garrison is no
larger than a tenth of the faction's active count of this attacker's prototype plus one, it
scans this faction's sixty-four prototype slots for an active, typed, in-service design with
ABL_DROP_POD, and doubles for it - twice if the attacker is a missile.

ANY OTHER ATTACKER on a base tile counts LAND units across all eight neighbouring friendly
stacks and doubles once per whole garrison's worth of them, stopping at a million.

THE TAIL undoes some of it. An air-superiority attacker aimed at something that is neither
airborne nor armed is worth HALF; a plain PLAN_OFFENSIVE air unit that is not a missile is worth
a THIRD, or two thirds where the region's base plan is 2, because it is expected to be doing
something else.

Bug notes, reproduced rather than corrected:

  - veh_at() answers -1 for an empty tile. Both original neighbour loops read
    byte[52*id + 0x952836] before comparing the faction (0x566308/0x566498).
    For -1 that is 0x952802, the low byte of Reactor[0].power at offset 0xA.
    The source arrays have independent storage, so indexing before Vehs does
    not preserve this alias. Read the named reactor field for exactly -1;
    retain other indices, the comparison, and stack_check(-1) when it agrees.
    This preserves the original defective lookup, not a safe fallback.
  - The division by the attacker's prototype cost is a bare idiv with no zero guard.
  - The two terraform-order tests are two independent ifs in the original, not an else-if. They
    are mutually exclusive in practice because `order` holds one value, so this is a shape
    difference only, and it is transcribed as written.
  - The `while` below terminates only because `defenders` is known nonzero; the guard is the
    original's, not an addition.

The x wrap is map.h's wrap_map_x() rather than the out-of-line xrange(), for the one bit that
separates them: the original reads the low BYTE of MapIsFlat and tests bit zero (`mov cl, byte
ptr [94988Ch] / test cl, 1`), exactly as set_course and reset_territory do.

Verification note: eighteen mutants survive the sweep and every one is an equivalence that can be
read off another recovered body.

SIXTEEN ARE ARGUMENTS stack_check DOES NOT LOOK AT. Its recovered switch takes cond1, cond2 and
cond3 but each arm reads only some of them, and the -1 in an unread slot is therefore free:
type 1, type 16 and type 19 read cond1 alone, so their cond2 and cond3 are dead - two survivors
each at the stack cost, the two thin-garrison censuses, the drop-pod censuses and the defender
count; type 2 and type 3 read cond1 and cond2, so their cond3 is dead - one survivor each at the
artifact test, the terraforming test and the two neighbour counts. The original passes -1 in all
of them and so does this, because the call is the same call.

THE OTHER TWO ARE THE NINTH RADIUSBASE ENTRY. Both neighbour loops stop at eight, and mutating
`i < 8` to `i <= 8` adds entry eight, which is (0,0) - the tile under attack. The stack there is
the defender's, and a tile in this game holds one faction's units, so
Vehs[veh_at(x_def, y_def)].faction_id is the defender's faction and the loop's
`!= faction_id` skips it for any caller that is attacking rather than reinforcing. Every other
tile of the ring is separately covered, including entry 0, which the first sweep found untested.

A NOTE ON THE SWEEP ITSELF, because it cost a pass to work out: the mutation harness perturbs
digits inside trailing comments as well as in code. A `// RadiusBase entry 8 is (0,0) ...` note
on the `for` line produced four unkillable survivors that read exactly like real coverage holes.
The comment is now on its own line and carries no digits.
*/
int __cdecl compute_odds(int odds, int faction_id, int veh_id_atk, int veh_id_def, int base_id) {
    const int x_def = Vehs[veh_id_def].x;
    const int y_def = Vehs[veh_id_def].y;
    const int triad_atk = get_triad(veh_id_atk);
    const int plan_atk = VehPrototypes[Vehs[veh_id_atk].proto_id].plan;
    if (base_id < -1) {
        // Strictly below -1 asks for the lookup; -1 asserts there is no base here.
        base_id = base_at(x_def, y_def);
    }
    const int region_plan =
        PlayersData[faction_id].region_base_plan[region_at(x_def, y_def)];

    if (base_id < 0) {
        const int cost_def = VehPrototypes[Vehs[veh_id_def].proto_id].cost;
        // The rest of the stack counts at one fifth; the defender itself counts in full.
        odds = ((stack_check(veh_id_def, STACK_COST, -1, -1, -1) - cost_def) / 5 + cost_def) * odds;
        if (stack_check(veh_id_def, STACK_PLAN, PLAN_ALIEN_ARTIFACT, -1, -1)) {
            odds = odds * 3 / 2;
        }
    } else {
        odds = VehPrototypes[Vehs[veh_id_def].proto_id].cost * odds;
    }
    odds /= VehPrototypes[Vehs[veh_id_atk].proto_id].cost;

    if (VehPrototypes[Vehs[veh_id_def].proto_id].plan >= PLAN_NAVAL_TRANSPORT) {
        odds *= 2;   // it cannot fight back
    }
    if (plan_atk <= PLAN_COMBAT && !region_plan && triad_atk == TRIAD_LAND) {
        odds = odds * 3 / 2;
    }
    if (base_id >= 0 || at_goal(faction_id, AI_GOAL_ATTACK, x_def, y_def)) {
        if ((triad_atk == TRIAD_SEA) == (is_ocean(x_def, y_def) != 0) && triad_atk != TRIAD_AIR) {
            odds *= 2;   // the attacker's own domain, and this returns before the next rule
        } else if (base_id >= 0) {
            if (stack_check(veh_id_def, STACK_COUNT, -1, -1, -1)
                    - stack_check(veh_id_def, STACK_NO_OFFENSE, -1, -1, -1) <= 1) {
                odds *= 2;   // one real defender or none
            }
        }
    }
    if (Vehs[veh_id_def].flags & VFLAG_IS_OBJECTIVE) {
        odds *= 4;
    }

    if (triad_atk == TRIAD_AIR) {
        if (is_proto_missile(Vehs[veh_id_atk].proto_id)
            && is_ocean(x_def, y_def) && base_id < 0) {
            odds *= 2;
        }
        if (stack_check(veh_id_def, STACK_PLAN, PLAN_TERRAFORMING, -1, -1)) {
            if (!is_proto_missile(Vehs[veh_id_atk].proto_id)) {
                odds *= 2;
            }
            if (is_ocean(x_def, y_def) && (PlayersData[faction_id].flags & 0x80000)) {
                odds *= 2;   // unnamed player flag; PlayerFlagsBitfield skips this bit
            }
            // Two separate tests in the original, not an else-if; `order` cannot be both.
            if (Vehs[veh_id_def].order == ORDER_TERRAFORM_UP) {
                odds *= 2;
            }
            if (Vehs[veh_id_def].order == ORDER_TERRAFORM_DOWN) {
                odds *= 2;
            }
        }
        if (base_id >= 0) {
            for (int i = 0; i < 8; i++) {
                // The ninth RadiusBase entry is the tile itself and is never reached.
                const int x_radius = wrap_map_x(x_def + VehMoveDeltaX[i]);
                const int y_radius = y_def + VehMoveDeltaY[i];
                if (!on_map(x_radius, y_radius)) {
                    continue;
                }
                const int veh_id = veh_at(x_radius, y_radius);
                // An empty tile (-1) reads before Vehs[], as the original does.
                if (Vehs[veh_id].faction_id != faction_id) {
                    continue;
                }
                if (stack_check(veh_id, STACK_TRIAD, TRIAD_LAND, -1, -1)) {
                    odds *= 2;   // somebody is already on the ground next to it
                    break;
                }
            }
            if (stack_check(veh_id_def, STACK_COUNT, -1, -1, -1) - stack_check(veh_id_def, STACK_NO_OFFENSE, -1, -1, -1)
                <= PlayersData[faction_id].proto_id_active[Vehs[veh_id_atk].proto_id] / 10 + 1) {
                for (int i = 0; i < MaxVehProtoFactionNum; i++) {
                    const int proto_id = faction_id * MaxVehProtoFactionNum + i;
                    if (!(VehPrototypes[proto_id].flags & PROTO_ACTIVE)) {
                        continue;
                    }
                    if (!(VehPrototypes[proto_id].flags & PROTO_TYPED_COMPLETE)) {
                        continue;
                    }
                    if (!PlayersData[faction_id].proto_id_active[proto_id]) {
                        continue;
                    }
                    if (!has_abil(proto_id, ABL_DROP_POD)) {
                        continue;
                    }
                    odds *= 2;
                    if (is_proto_missile(Vehs[veh_id_atk].proto_id)) {
                        odds *= 2;
                    }
                    break;
                }
            }
        }
    } else if (base_id >= 0) {
        // The count lives in the base_id parameter, which is dead past the test above.
        base_id = 0;
        for (int i = 0; i < 8; i++) {
            const int x_radius = wrap_map_x(x_def + VehMoveDeltaX[i]);
            const int y_radius = y_def + VehMoveDeltaY[i];
            if (!on_map(x_radius, y_radius)) {
                continue;
            }
            const int veh_id = veh_at(x_radius, y_radius);
            // The same unchecked -1 read as the air loop.
            if (Vehs[veh_id].faction_id != faction_id) {
                continue;
            }
            base_id += stack_check(veh_id, STACK_TRIAD, TRIAD_LAND, -1, -1);
        }
        const int defenders = stack_check(veh_id_def, STACK_DEFENDERS_OR_RECON, -1, -1, -1);
        if (defenders) {   // without this the subtraction below never terminates
            while (1) {
                if (base_id <= defenders || odds >= 1000000) {
                    break;
                }
                odds *= 2;
                base_id -= defenders;
            }
        }
    }

    if (plan_atk == PLAN_AIR_SUPERIORITY) {
        const int proto_def = Vehs[veh_id_def].proto_id;
        if (get_proto_triad(proto_def) == TRIAD_AIR) {
            return odds;   // an interceptor doing its job
        }
        if (!get_proto_offense_rating(proto_def)) {
            return odds;   // nothing there to intercept anything
        }
        return odds / 2;
    }
    if (triad_atk == TRIAD_AIR && plan_atk == PLAN_OFFENSIVE
        && !is_proto_missile(Vehs[veh_id_atk].proto_id)) {
        if (region_plan != PLAN_DEFENSIVE) {
            odds /= 3;
        } else {
            odds = odds * 2 / 3;
        }
        return odds;
    }
    return odds;
}

/*
Purpose: Choose which base a native life form standing on the specified tile should head for.
// ORIGINAL: 0x005665D0 ?alien_base@@YAHHHH@Z 0x005665D0-0x00566802 BYTE_EXACT
// size      562 bytes
// prototype int (__cdecl ?alien_base@@YAHHHH@Z)(int vehID, int xCoord, int yCoord)
// callers   1   call targets   4
// kind      game
// flags     frame;sp_ready;purged_ok
// calls     0x0050DE50 0x005B9580 0x005BFE90 0x00644F3A
Return Value: Base id of the most attractive target, or -1 when there is none
Status: Complete

WHAT THE SCORE MEANS. The comparison variable is a cost, not a merit: the loop keeps the LOWEST
value, seeded at 9999, and the winner is published in BaseFindDist for the caller. The cost is the
radiating distance from the unit to the base, scaled by 32 and then divided by that base's own
mineral plus energy intake plus 32, so a productive base pulls a worm from further away. Three
adjustments follow, each of which the original applies as a whole doubling or halving:

  - an Alien Artifact standing in the base halves the cost. stack_check type 2 counts units in the
    tile's stack whose prototype PLAN is PLAN_ALIEN_ARTIFACT, so this is literally "something is
    sitting there that Planet wants back".
  - the unit's own home base halves it again. Native life gets a home base when a faction breeds
    it, and this is what makes a bred worm drift back toward the base that made it.
  - a base whose owner runs a positive PLANET rating and has no eco damage DOUBLES it. That is the
    in-game promise that a green faction is left alone, expressed as a cost the worm has to pay.

Verification note: the third test compares Veh+0x26 against the base's owner. veh.h names that
byte order_auto_type, and on this path the original is reading it as a faction id rather than as
an order type - base.cpp reads the same byte as a resource id for convoys, so the field is already
known to be multi-purpose. Transcribed as the original reads it rather than corrected.

REACHABILITY. The region test only applies to a native standing on LAND. Water bodies are numbered
from MaxRegionLandNum upward (see the region notes in map.h), so a unit already at sea reaches
every base and the test is skipped - which is the whole reason it is written as a bound and not as
an equality. On land, the base has to share the unit's region, except for a Sealurk - prototype
14, the only native the loop names - which may also take a base that merely touches the region it
is standing in, and base_on_sea answers that.

Verification note: stack_check's fifth argument survives a mutation sweep and always will. Type 2
reads cond1 and cond2 and never looks at cond3, so the -1 the original pushes for it cannot be
observed by any fixture. The fourth argument is observable and is covered - the artifact unit in
the fixture carries a non-zero faction precisely so that turning that -1 into 0 changes the count.

The original inlines region_at (0x00500220), x_dist (0x00579790) and the two-argument vector_dist
(0x004F8090); each inlined copy is instruction-for-instruction the standalone body, so they are
called here. One consequence is visible in the disassembly and worth recording: the inlined
map_loc halves x with SAR, while the exported map_loc that region_at reaches takes unsigned int and
would halve it with SHR. The two agree on every non-negative x, and alien_move at 0x005668A0 -
the only caller - passes a unit's own sign-extended coordinates.

// LEVER: FEWER (6 calls vs image's 7) - the image calls `abs()` FOUR times
//        here and never calls vector_dist(int,int) itself (0x4F8090 is not
//        in its `calls` list, despite being a real, `callers 5`-elsewhere
//        function). Open-coded the `vector_dist(x_dist(...), abs(...))`
//        call as the abs()/largest/smallest expansion vector_dist's own
//        body performs - the same pattern base.cpp's black_market and
//        base_find already use for the 4-arg form. Call count now agrees
//        (0 disagree); best flag set's similarity 0.782 -> 0.883
//        (/O2 /Oi- /GR- /Oy- /GX).
*/
int __cdecl alien_base(int veh_id, int x, int y) {
    int best_value = 9999;
    BaseFindDist = 9999;
    int base_id_best = -1;
    const int region = region_at(x, y);
    for (int base_id = 0; base_id < GameDataStateStorage.fields_.base_current_count_; base_id++) {
        if (Vehs[veh_id].proto_id == BSC_SEALURK) {
            if (region < MaxRegionLandNum && region != (int)region_at(Bases[base_id].x, Bases[base_id].y)
                && !base_on_sea(base_id, region)) {
                continue;
            }
        } else if (region < MaxRegionLandNum && region != (int)region_at(Bases[base_id].x, Bases[base_id].y)) {
            continue;
        }
        const int base_y = Bases[base_id].y;
        int value = vector_dist(x, y, Bases[base_id].x, base_y) * 32
            / (Bases[base_id].intake_2[RSC_MINERALS] + Bases[base_id].intake_2[RSC_ENERGY] + 32);
        const int veh_id_at = veh_at(Bases[base_id].x, Bases[base_id].y);
        if (stack_check(veh_id_at, STACK_PLAN, PLAN_ALIEN_ARTIFACT, -1, -1)) {
            value /= 2;
        }
        if (base_id == Vehs[veh_id].home_base_id) {
            value /= 2;
        }
        int owner = Bases[base_id].faction_id_current;
        if (Vehs[veh_id].order_auto_type != owner
            && PlayersData[owner].soc_effect_active.values_[SocialEffect::PLANET] > 0
            && !Bases[base_id].eco_damage) {
            value *= 2;
        }
        if (value <= best_value) {
            best_value = value;
            base_id_best = base_id;
        }
    }
    if (base_id_best >= 0) {
        BaseFindDist = best_value;
    }
    return base_id_best;
}


// RECOVERY_LITERAL: v1 0x0068E834 0x0068E845 $SG61735 0x00566810
// RECOVERY_LITERAL: v1 0x0068E848 0x0068E856 $SG61736 0x00566810
// RECOVERY_LITERAL: v1 0x0068E858 0x0068E868 $SG61738 0x00566810
// RECOVERY_LITERAL: v1 0x0068E868 0x0068E879 $SG61739 0x00566810
// RECOVERY_LITERAL: v1 0x0068E87C 0x0068E88C $SG61740 0x00566810
// RECOVERY_LITERAL: v1 0x0068E88C 0x0068E89A $SG61741 0x00566810
// RECOVERY_LITERAL: v1 0x0068E89C 0x0068E8BA $SG61771 0x00566810
// RECOVERY_LITERAL: v1 0x0068E8BC 0x0068E8D0 $SG61773 0x00566810
// ORIGINAL: 0x00566810 ?alien_move@@YAHH@Z 0x00566810-0x005678B9 BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["historical retired seed src/unrecovered/00566810.cpp", "recovery/tasks/alien-buster-owner-oct5.json", "pinned full native instruction/argument and directed-field review; compiler-observed current function symbol", "PlayerData sites[14].base_id alias: native addresses and compiler offsetof witness; original policy order checked by actual-product controls"], "reason": "Full vehicle-owner semantic recovery with actual Base, PlayerData, vehicle, map and callback relationships. Preserve original no-base adjacent-storage reads, native radius exits and uninitialized launch scratch; byte restoration and runtime fidelity remain unfinished."}
// symbol    ?alien_move@@YAHH@Z
// TRIED: near-direct Ghidra transcription (clean decompile, no extraout/jumptable warnings). Per-vehicle/per-target table fields were unified onto two byte offsets (vehOff = a1*0x34, iVar18v = target*0x134) since every DAT_xxx family the disassembly touches shares that stride; a few element widths (e.g. DAT_0096da3c as byte vs int) were guessed rather than confirmed against the raw bytes.
int __cdecl alien_move(int veh_id) {
    int dir_selected = -1;
    int i;
    int best_score;
    // One score for the artillery and the move scans: the image stores every
    // assignment of both to [ebp-0x10]. The move scan does not reset it per
    // tile: only the 12345 sea-base sentinel survives the test there.
    int score;
    int x2, y2;
    if (!veh_moves(veh_id)) {
        return 0;
    }
    if (Vehs[veh_id].flags & (VFLAG_LURKER | VFLAG_INVISIBLE)) {
        veh_skip(veh_id);
        return 0;
    }
    if (Vehs[veh_id].proto_id == BSC_UNITY_SCOUT_CHOPPER) {
        veh_skip(veh_id);
        return 0;
    }
    const int x = Vehs[veh_id].x;
    const int y = Vehs[veh_id].y;
    int base_id = alien_base(veh_id, x, y);
    int faction_id;
    if (base_id >= 0) {
        faction_id = Bases[base_id].faction_id_current;
    } else {
        if (!zoc_any(x, y, 0)) {
            kill(veh_id);
            return 1;
        }
        faction_id = 0;
        BaseFindDist = 99;
    }
    // With no base this reads Bases[-1], as the original does.
    int region = region_at(Bases[base_id].x, Bases[base_id].y);
    Vehs[veh_id].terraforming_turns++;
    if (veh_cargo(veh_id) && stack_check(veh_id, STACK_TRIAD, TRIAD_LAND, -1, -1)) {
        if (Vehs[veh_id].terraforming_turns > 24) {
            kill(veh_id);
            return 1;
        }
        int found = 0;
        for (i = 0; i < 8; i++) {
            int x_raw = x + VehMoveDeltaX[i];
            x2 = wrap_map_x(x_raw);
            y2 = y + VehMoveDeltaY[i];
            if (!on_map(x2, y2)) {
                continue;
            }
            if (veh_who(x2, y2) > 0) {
                if (is_ocean(x2, y2)) {
                    dir_selected = i;
                    found = 1;
                    break;
                }
                continue;
            }
            if (is_ocean(x2, y2) || region_at(x2, y2) != region) {
                continue;
            }
            if (base_id >= 0 && cursor_dist(x2, y2, Bases[base_id].x, Bases[base_id].y) > 6) {
                continue;
            }
            {
                int visibility = map_loc(x2, y2)->visibility;
                for (int veh_id_stack = veh_top(veh_id); veh_id_stack >= 0;
                     veh_id_stack = veh_down(veh_id_stack)) {
                    Vehs[veh_id_stack].order = ORDER_NONE;
                    Vehs[veh_id_stack].visibility |= visibility;
                }
            }
            veh_skip(veh_id);
            if (faction_id != ConsoleGlobal.faction_id_) {
                return 0;
            }
            if ((Vehs[veh_id].faction_id != ConsoleGlobal.faction_id_
                    || (Vehs[veh_id].flags & (VFLAG_LURKER | VFLAG_INVISIBLE)) == (VFLAG_LURKER | VFLAG_INVISIBLE))
                && !(Vehs[veh_id].visibility & (1 << ConsoleGlobal.faction_id_))) {
                return 0;
            }
            if (!ConsoleGlobal.focus(x2, y2, ConsoleGlobal.faction_id_)) {
                draw_tile(x2, y2, 2);
            }
            parse_says(0, Bases[base_id].name_string, -1, -1);
            if (IsMultiplayerNet) {
                if (Vehs[veh_id].proto_id == BSC_SPORE_LAUNCHER) {
                    NetMsgPrimary.pop("SPORELAUNCHSWARM", 3000, 0, 0);
                    return 0;
                }
                NetMsgPrimary.pop("MINDWORMSWARM", 3000, 0, 0);
                return 0;
            }
            if (Vehs[veh_id].proto_id == BSC_SPORE_LAUNCHER) {
                popp("SPORELAUNCHSWARM", "sporlnch_sm.pcx", 0);
                return 0;
            }
            popp("MINDWORMSWARM", "mindworm_sm.pcx", 0);
            return 0;
        }
        if (!found) {
            set_course(veh_id, 99, Bases[base_id].x, Bases[base_id].y);
            if (Vehs[veh_id].order == ORDER_MOVE_TO
                && !is_ocean(Vehs[veh_id].waypoint_x[0], Vehs[veh_id].waypoint_y[0])
                && cursor_dist(x, y, Vehs[veh_id].waypoint_x[0], Vehs[veh_id].waypoint_y[0]) <= 1) {
                veh_skip(veh_id);
            }
            return 0;
        }
    } else {
    if ((BaseFindDist >= 8 || region_at(x, y) != region) && !zoc_any(x, y, 0)
        && Vehs[veh_id].terraforming_turns > (get_triad(veh_id) ? 16 : 6)
        && !((GameDataStateStorage.fields_.turn_current_num_ + veh_id) & 7)) {
        kill(veh_id);
        return 1;
    }
    int move_dir;
    if (base_id >= 0 && PlayersData[faction_id].current_num_bases > 2
        && GameDataStateStorage.fields_.turn_current_num_ > 50
        && (Vehs[veh_id].order_auto_type == faction_id
            || PlayersData[faction_id].soc_effect_active.values_[SocialEffect::PLANET] <= 0
            || Vehs[veh_id].proto_id == BSC_SEALURK)) {
        Vehs[veh_id].waypoint_x[0] = Bases[base_id].x;
        Vehs[veh_id].waypoint_y[0] = Bases[base_id].y;
        move_dir = Paths.move(veh_id, 0);
    } else {
        move_dir = Vehs[veh_id].facing;
    }
    if (can_arty(Vehs[veh_id].proto_id, true)) {
        best_score = 0;
        int best_offset = -1;
        for (i = 0; i < 25; i++) {
            x2 = wrap_map_x(x + RadiusOffsetX[i]);
            y2 = y + RadiusOffsetY[i];
            if (!on_map(x2, y2)) {
                continue;
            }
            if (anything_at(x2, y2) < 0) {
                if (is_ocean(x2, y2) || !(bit_at(x2, y2) & (BombardableImprovements | BIT_ROAD))) {
                    continue;
                }
                score = (bit_at(x2, y2) & BIT_SENSOR_ARRAY) ? 32 : 2;
                if (!i) {
                    score = 0;
                }
                if (score > best_score) {
                    best_score = score;
                    best_offset = i;
                }
            } else {
                int veh_id_stack = stack_fix(veh_at(x2, y2));
                if (veh_id_stack < 0) {
                    continue;
                }
                score = (stack_check(veh_id_stack, STACK_PLAN, PLAN_NAVAL_SUPERIORITY, -1, -1)
                    + stack_check(veh_id_stack, STACK_ABILITY, ABL_ARTILLERY, -1, -1)) * 8;
                if (!zoc_veh(x, y, 0) || i < 9) {
                    score += stack_check(veh_id_stack, STACK_OFFENSE, -1, -1, -1);
                }
                if (cursor_dist(x, y, x2, y2) > Rules.artillery_max_rng && score > 1) {
                    score = 1;
                }
                if (!i) {
                    score = 0;
                }
                if (score > best_score) {
                    best_score = score;
                    best_offset = i;
                }
            }
        }
        if (best_offset >= 0) {
            x2 = wrap_map_x(x + RadiusOffsetX[best_offset]);
            y2 = y + RadiusOffsetY[best_offset];
            if (cursor_dist(x, y, x2, y2) <= Rules.artillery_max_rng) {
                if (anything_at(x2, y2) < 0) {
                    log_say("Enemy doing ARTY destroy 1...", veh_id, x2, y2);
                    action_destroy(veh_id, 0, x2, y2);
                    synch_bit(x2, y2, 1);
                    synch_bit(x2, y2, 2);
                    synch_bit(x2, y2, 3);
                    synch_bit(x2, y2, 4);
                    synch_bit(x2, y2, 5);
                    synch_bit(x2, y2, 6);
                    synch_bit(x2, y2, 7);
                    draw_tile(x2, y2, 2);
                    return 1;
                }
                if (best_offset >= 9) {
                    log_say("Enemy doing ARTY...", veh_id, best_offset, 0);
                    battle_fight(veh_id, best_offset, 1, 1, 0);
                    return 1;
                }
            }
            // Unreachable in practice: best_offset never exceeds 24.
            if (best_offset >= 25 && anything_at(x2, y2) >= 0) {
                dir_selected = -1;
            }
        } else if (stack_check(veh_id, STACK_ARTILLERY, -1, -1, -1) <= 1 && bit_at(x, y) & BIT_CANAL_COAST) {
            dir_selected = -1;
        }
    }
    best_score = 0;
    const int morale = morale_alien(-1, 0);
    for (i = 0; i < 8; i++) {
        int x_raw = x + VehMoveDeltaX[i];
        x2 = wrap_map_x(x_raw);
        y2 = y + VehMoveDeltaY[i];
        if (!on_map(x2, y2)) {
            continue;
        }
        if (is_ocean(x2, y2)) {
            if (!get_triad(veh_id)) {
                continue;
            }
        } else {
            if (get_triad(veh_id) == TRIAD_SEA) {
                if (Vehs[veh_id].proto_id != BSC_SEALURK || base_at(x2, y2) + 1 == 0) {
                    continue;
                }
                score = 12345;
            }
            if (is_ocean(x, y) && !get_triad(veh_id) && veh_who(x2, y2) > 0) {
                continue;
            }
        }
        if (score != 12345) {
            score = 0;
        }
        if (base_who(x2, y2) > 0) {
            score += 9999;
        } else {
            int veh_id_tile = veh_at(x2, y2);
            if (veh_id_tile >= 0 && Vehs[veh_id_tile].faction_id) {
                if (Vehs[veh_id_tile].proto_id < MaxVehProtoFactionNum
                    && get_proto_offense_rating(Vehs[veh_id_tile].proto_id) < 0) {
                    continue;
                }
                if (get_triad(veh_id_tile) == TRIAD_AIR && get_triad(veh_id) != TRIAD_AIR) {
                    continue;
                }
                score += 999;
            }
        }
        unsigned int bits = bit_at(x2, y2);
        score += bit_count(bits & 0x80208054) * 4;
        if (GameDataStateStorage.fields_.diff_level_current_ > DLVL_TALENT) {
            score += (bits & BIT_MONOLITH && !(Vehs[veh_id].state & VSTATE_MONOLITH_UPGRADED)) ? 8 : 0;
        }
        score += rnd(8, "ENEMY1");
        int turn = ((move_dir ^ -4) - i) & 7;
        if (turn > 4) {
            turn = 8 - turn;
        }
        score += (morale + 1) * turn;
        if (i == move_dir) {
            score += morale * morale;
        }
        if (score > best_score) {
            best_score = score;
            dir_selected = i;
        }
    }
    int retreat;
    switch (morale) {
    case 0:
        retreat = 0;
        break;
    case 1:
        retreat = 1;
        break;
    case 2:
        retreat = 2;
        break;
    default:
        retreat = 4;
        break;
    }
    if (Vehs[veh_id].dmg_incurred) {
        retreat *= 2;
    }
    if ((1 << Bases[base_id].faction_id_current) & GameDataStateStorage.fields_.lock_masks_.human_mask_
        && retreat && (int)rnd(4, "ALIENACTION") < ((best_score < 999) * retreat ? 2 : 1)
        && veh_moves(veh_id) <= Rules.move_rate_roads && get_triad(veh_id) != TRIAD_AIR) {
        int level = (GameDataStateStorage.fields_.game_rules_ & RULES_INTENSE_RIVALRY)
            ? 5 : PlayersData[Bases[base_id].faction_id_current].diff_level;
        if (rnd(level + 1, "ALIENACTION2")) {
            if (bit_at(x, y) & 0x80E88058) {
                action_destroy(veh_id, 0, -1, -1);
                return 0;
            }
        }
    }
    if (best_score < 999 && !Vehs[veh_id].moves_expended && Vehs[veh_id].dmg_incurred) {
        if (!(bit_at(x, y) & BIT_FUNGUS) || altitude_at(x, y) < ALT_BIT_OCEAN_SHELF) {
            retreat = (retreat + 1) / 2;
        }
        if (rnd(retreat + 1, "ALIENREPAIR")) {
            dir_selected = -1;
        }
    }
    if (best_score < 99 && veh_cargo(veh_id) && !stack_check(veh_id, STACK_TRIAD, TRIAD_LAND, -1, -1)) {
        kill(veh_id);
        return 1;
    }
    }
    if (dir_selected < 0) {
        Vehs[veh_id].order = ORDER_NONE;
        Vehs[veh_id].state &= ~VSTATE_HAS_FACING;
        veh_skip(veh_id);
        return 0;
    }
    Vehs[veh_id].order = ORDER_AI_MOVE_TO;
    Vehs[veh_id].waypoint_x[0] = wrap_map_x(x + VehMoveDeltaX[dir_selected]);
    Vehs[veh_id].waypoint_y[0] = y + VehMoveDeltaY[dir_selected];
    return 0;
}

// Aircraft/missile movement and target selection, preserving the five-argument ABI.

// ORIGINAL: 0x005678C0 ?air_power@@YAHHHHPAH0@Z 0x005678C0-0x0056A89E BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["git:a50869c814a45a64bd9129441505354050a1c934:src/unrecovered/005678c0.cpp complete original identity/span and historical lessons", "pinned:terranx_original.exe:01901cbf7196b0c5d0df9540a029520f5df8fd9a6b343deef8b5663872805fcf:0x005678C0-0x0056A89E full native body and independently reviewed field/callback/branch evidence.", "source:src/veh.cpp and existing veh/map/base/game/netdaemon declarations; existing TU-local seven-argument battle_fight overload, no fake wrapper or executable-address dependency."], "reason": "Complete aircraft and missile movement/target selection through actual vehicle, map, player and base owners; original nullness, callbacks and range/ordering behavior retained."}
// TRIED: MISMATCH #4 mov/push at prologue; full-body transcription from Ghidra hypothesis, corrected against raw disasm for: veh_at (declared 2-arg, several call sites showed 6 - a dangling outer push for the immediately-following stack_check(int,int,int,int,int) 5-arg call), veh_lift/veh_drop split (PROPOSAL: veh_lift should be `int veh_lift(int)`, its mangled YAX return hides a real value the caller forwards into veh_drop's first arg), and the VEH struct field widths (short at 0x952828/2a/3c/3e/44/46, byte at 0x952836/38/39/4d/4e/4f/50/51/53) recovered from `movsx word/byte ptr [reg+ADDR]` on every g_009528xx access, since the scaffold's g_ globals are declared int* uniformly.
int __cdecl air_power(int veh_id, int home_dist, int zoc_moved, int *veh_x, int *veh_y) {
    const int max_moves = 999;
    if (Vehs[veh_id].order == ORDER_MOVE_TO
        && (Vehs[veh_id].waypoint_x[0] != *veh_x || Vehs[veh_id].waypoint_y[0] != *veh_y)) {
        if (zoc_moved && VehPrototypes[Vehs[veh_id].proto_id].plan != PLAN_AIR_SUPERIORITY) {
            return -1;
        }
        return -2;
    }
    int strike_range = 0;
    int faction_id = Vehs[veh_id].faction_id;
    int here_region = region_at(*veh_x, *veh_y);
    int return_range;
    int i;
    // [ebp-0x14] WORKAROUND(decl): the explore target's y (0x567BA3, 0x567CED), the interception
    // scan and the return-base loop share one index of their own that packs into i's home;
    // as one name with i the home outranks best/val (sv2 r81).
    int unit_id;
    int odds;
    int best;
    int target_x;
    int target_y;
    // WORKAROUND(decl): roles split off target_x/target_y/val2 so the frame slots are created in the
    // image's order: odds -0x18, target_x -0x1c, target_y -0x20, val2 -0x24 (frame 0x48, creation order;
    // the founders' counts must not rise along that order, sk r108 slotpack need: 3 -> 0 inversions,
    // fe 142 -> 98). The adjacent-unit flag shares target_x's slot at -0x1c.
    int friendly_nearby;
    int target_y2;
    // Function-scope scratch variables, one per image home (varset/slot timeline, par-6):
    // val   [ebp-0x0c] unseen count 0x567C3A, base pick 0x567D65/0x5693F2, tectonic and fungal
    //       base score 0x568117/0x56850D, drop-pod weight 0x568C10.., bombing score 0x56A3D9
    // val2 and base_value [ebp-0x24] explore x 0x567BFC, nearest-base distance 0x56829B/0x56871F/0x568EA5,
    //       best cost 0x5693FC, escort x 0x569C4D, bombing target x 0x56A1EB/0x56A657
    // flag  [ebp-0x2c] explore pick x 0x567BA6, close 0x5689A2/0x569607, risky 0x56A499;
    //       also the bombing scan's neighbour y (0x56A41F, in edx): the image loads the
    //       map width first for its map_loc (0x56A437 `mov eax,[G]; imul eax,edx`), so
    //       the y is a local numbered below 31 (MATCHING_GUIDE 3.4)
    // best  [ebp-0x10] also the drop-pod threshold 0x56892E, the interception distance
    //       0x5693F9 and the return-base distance 0x56A758
    int val;
    int val2;
    int base_value;
    int flag;
    // The close and risky flags are names of their own that pack into flag's home [ebp-0x2c]
    // (as one name the summed references rank it above [ebp-0x28]; sv2 r81).
    int close; int risky;
    // One function-scope y for the explore, tectonic, fungal and waypoint scans (nj2 r10): the image
    // multiplies `mov eax,[MapLongitude]; imul eax,y` at 0x568162, 0x568581, 0x568644 and 0x5691D4,
    // the order of a local numbered below 31 (MATCHING_GUIDE 3.4); as block-locals they print y first.
    int y;
    if (!Chassis[VehPrototypes[Vehs[veh_id].proto_id].chassis_id].range) {
        return_range = speed(veh_id, 0) * 6;
        strike_range = return_range;
    } else if (Chassis[VehPrototypes[Vehs[veh_id].proto_id].chassis_id].range == 1) {
        return_range = veh_moves(veh_id);
        strike_range = return_range;
        if (!Vehs[veh_id].dmg_incurred) {
            strike_range = speed(veh_id, 0) + return_range;
        }
    } else {
        int moves = veh_moves(veh_id);
        return_range = speed(veh_id, 0)
            * (Chassis[VehPrototypes[Vehs[veh_id].proto_id].chassis_id].range
               - Vehs[veh_id].terraforming_turns - 1)
            + moves;
        strike_range = return_range;
    }
    strike_range /= Rules.move_rate_roads;
    return_range /= Rules.move_rate_roads;
    if (Chassis[VehPrototypes[Vehs[veh_id].proto_id].chassis_id].range
        && Vehs[veh_id].terraforming_turns) {
        action_home(veh_id, 4);
        if (Vehs[veh_id].order == ORDER_MOVE_TO) {
            return -2;
        }
    }
    unsigned int state = Vehs[veh_id].state;
    // automated is assigned here as well as at the patrol test: the BOMBING_RUN goto
    // reaches base_attack with it still in eax (0x567AE6 `and eax,0x200`, 0x567B33 ->
    // 0x56A1D1 `test eax,eax`, no reload on that edge). The longer web's eax preference
    // pushes the plan CSE to edx (0x5693CB), and the vehicle offset stays in esi over
    // 0x567E90-0x567EAD and 0x5693BE-0x5693DC (w1m r142).
    unsigned int automated = state & VSTATE_AUTOMATED;
    if (((state & VSTATE_AUTOMATED) && Vehs[veh_id].order_auto_type == ORDERA_ON_ALERT)
        || ((state & VSTATE_AUTOMATED) && Vehs[veh_id].order_auto_type == ORDERA_AUTOMATE_AIR_DEFENSE)) {
        if (Vehs[veh_id].dmg_incurred) {
            action_home(veh_id, 0);
            return -2;
        }
    } else if ((state & VSTATE_AUTOMATED) && Vehs[veh_id].order_auto_type == ORDERA_BOMBING_RUN) {
        goto base_attack;
    } else {
        // Explore: the reach point with the most unseen tiles, else a random own base.
        if ((state & VSTATE_EXPLORE)
            || (!is_ocean(*veh_x, *veh_y)
                && PlayersData[faction_id].region_base_plan[here_region] == PLAN_COLONIZATION)) {
            int half_range = return_range / 2;
            unit_id = -1;
            flag = -1;
            best = 0;
            for (int dir = 0; dir < 8; dir++) {
                // The wrapped x is its own local: every wrap arm leaves it in ecx and
                // one store at the join copies it to val2 (0x567BFC), and the on_map
                // test reads ecx (0x567C20). Wrapping straight into val2 stores each
                // arm (w1g r115).
                int x = wrap_map_x(VehMoveDeltaX[dir] * half_range + *veh_x);
                val2 = x;
                y = VehMoveDeltaY[dir] * half_range + *veh_y;
                if (!on_map(val2, y)) {
                    continue;
                }
                val = 0;
                for (int k = 0; k < 9; k++) {
                    target_x = xrange(VehMoveDeltaX[k] + val2);
                    target_y = VehMoveDeltaY[k] + y;
                    if (on_map(target_x, target_y) && !is_known(target_x, target_y, faction_id)) {
                        val++;
                    }
                }
                if (val > best) {
                    best = val;
                    flag = val2;
                    unit_id = y;
                }
            }
            if (flag >= 0) {
                go_to(veh_id, 'a', flag, unit_id);
                return -2;
            }
            val = -1;
            best = -1;
            for (i = 0; i < GameDataStateStorage.fields_.base_current_count_; i++) {
                if (Bases[i].faction_id_current == faction_id) {
                    int dist = cursor_dist(*veh_x, *veh_y, Bases[i].x, Bases[i].y);
                    if (dist <= return_range) {
                        int value = rnd(dist + 1, "ENEMY2");
                        if (value > best) {
                            best = value;
                            val = i;
                        }
                    }
                }
            }
            if (val >= 0) {
                go_to(veh_id, 'c', Bases[val].x, Bases[val].y);
                return -2;
            }
            if (Vehs[veh_id].state & VSTATE_EXPLORE) {
                return -3;
            }
        }
        if (is_missile(veh_id)) {
            int self_bit = 1 << faction_id;
            if ((GameDataStateStorage.fields_.lock_masks_.human_mask_ & self_bit) && IsMultiplayerNet) {
                return -3;
            }
            if (VehPrototypes[Vehs[veh_id].proto_id].plan == PLAN_TECTONIC_MISSILE) {
                best = 0;
                target_x = -1;
                target_y = -1;
                for (int goal_id = 0; goal_id < 75; goal_id++) {
                    if (PlayersData[faction_id].goals[goal_id].type == AI_GOAL_LANDING_SITE) {
                        int score = PlayersData[faction_id].goals[goal_id].priority * 8;
                        if (cursor_dist(*veh_x, *veh_y, PlayersData[faction_id].goals[goal_id].x,
                                       PlayersData[faction_id].goals[goal_id].y)
                            > speed(veh_id, 0) / Rules.move_rate_roads - Rules.move_rate_roads) {
                            score /= 2;
                        }
                        if (anything_at(PlayersData[faction_id].goals[goal_id].x,
                                        PlayersData[faction_id].goals[goal_id].y) < 0
                            && !is_ocean(PlayersData[faction_id].goals[goal_id].x,
                                         PlayersData[faction_id].goals[goal_id].y)
                            && score > best) {
                            best = score;
                            target_x = PlayersData[faction_id].goals[goal_id].x;
                            target_y = PlayersData[faction_id].goals[goal_id].y;
                        }
                    }
                }
                for (i = 0; i < GameDataStateStorage.fields_.base_current_count_; i++) {
                    if (Bases[i].faction_id_current == faction_id
                        || !has_treaty(faction_id, Bases[i].faction_id_current, DTREATY_VENDETTA)
                        || is_ocean(Bases[i].x, Bases[i].y)) {
                        continue;
                    }
                    if (PlayersData[faction_id].region_total_bases[region_at(Bases[i].x, Bases[i].y)]) {
                        base_find(Bases[i].x, Bases[i].y, faction_id);
                        if (BaseFindDist < 10) {
                            continue;
                        }
                    }
                    val = (Bases[i].population_size + 4) / 5 * 8;
                    int x = xrange(Bases[i].x + 4);
                    y = Bases[i].y;
                    if (!on_map(x, y)) {
                        goto stockpile;
                    }
                    if (anything_at(x, y) >= 0) {
                        continue;
                    }
                    if (cursor_dist(*veh_x, *veh_y, x, y)
                        > speed(veh_id, 0) / Rules.move_rate_roads - Rules.move_rate_roads) {
                        val /= 2;
                    }
                    if (val > best) {
                        best = val;
                        target_x = x;
                        target_y = y;
                    }
                }
                if (target_x < 0) {
                    goto stockpile;
                }
                if (cursor_dist(*veh_x, *veh_y, target_x, target_y)
                    > speed(veh_id, 0) / Rules.move_rate_roads - Rules.move_rate_roads) {
                    base_value = 9999;
                    // BUG(original): walks every base slot, not just the live bases.
                    for (i = 0; i < MaxBaseNum; i++) {
                        if (Bases[i].faction_id_current != faction_id
                            || cursor_dist(*veh_x, *veh_y, Bases[i].x, Bases[i].y)
                                > speed(veh_id, 0) / Rules.move_rate_roads - Rules.move_rate_roads) {
                            continue;
                        }
                        int dist = cursor_dist(target_x, target_y, Bases[i].x, Bases[i].y);
                        if (dist < base_value) {
                            base_value = dist;
                            go_to(veh_id, 'M', Bases[i].x, Bases[i].y);
                        }
                    }
                } else {
                    // Mac twin (0x20674 `b 0x2068c`): one return after both arms.
                    go_to(veh_id, 'm', target_x, target_y);
                }
                return -3;
            } else if (VehPrototypes[Vehs[veh_id].proto_id].plan == PLAN_FUNGAL_MISSILE) {
                best = 0;
                target_x = -1;
                target_y = -1;
                for (i = 0; i < GameDataStateStorage.fields_.base_current_count_; i++) {
                    int owner = Bases[i].faction_id_current;
                    if (owner == faction_id
                        || !has_treaty(faction_id, owner, DTREATY_VENDETTA)
                        || PlayersData[Bases[i].faction_id_current].soc_effect_pending.values_[SocialEffect::PLANET] > 0) {
                        continue;
                    }
                    if (PlayersData[faction_id].region_total_bases[region_at(Bases[i].x, Bases[i].y)]) {
                        base_find(Bases[i].x, Bases[i].y, faction_id);
                        if (BaseFindDist < 5) {
                            continue;
                        }
                    }
                    val = Bases[i].population_size << 3;
                    for (int k = 0; k < 21; k++) {
                        int x = wrap_map_x(RadiusOffsetX[k] + Bases[i].x);
                        y = RadiusOffsetY[k] + Bases[i].y;
                        if (!on_map(x, y)) {
                            continue;
                        }
                        if ((bit_at(x, y) & BIT_FUNGUS)
                            && alt_at(x, y) >= ALT_OCEAN_SHELF) {
                            continue;
                        }
                        if (anything_at(x, y) >= 0) {
                            continue;
                        }
                        int score = val;
                        if (cursor_dist(*veh_x, *veh_y, x, y)
                            > speed(veh_id, 0) / Rules.move_rate_roads - Rules.move_rate_roads) {
                            score = val / 2;
                        }
                        score += bit_count(bit_at(x, y) & 0x1E8881C);
                        if (score > best) {
                            best = score;
                            target_x = x;
                            target_y = y;
                        }
                    }
                }
                if (target_x < 0) {
                    goto stockpile;
                }
                if (!(!(cursor_dist(*veh_x, *veh_y, target_x, target_y)
                    > speed(veh_id, 0) / Rules.move_rate_roads - Rules.move_rate_roads))) {
                    base_value = 9999;
                    // BUG(original): walks every base slot, not just the live bases.
                    for (i = 0; i < MaxBaseNum; i++) {
                        if (Bases[i].faction_id_current != faction_id
                            || cursor_dist(*veh_x, *veh_y, Bases[i].x, Bases[i].y)
                                > speed(veh_id, 0) / Rules.move_rate_roads - Rules.move_rate_roads) {
                            continue;
                        }
                        int dist = cursor_dist(target_x, target_y, Bases[i].x, Bases[i].y);
                        if (dist < base_value) {
                            base_value = dist;
                            go_to(veh_id, 'M', Bases[i].x, Bases[i].y);
                        }
                    }
                } else {
                    go_to(veh_id, 'm', target_x, target_y);
                }
            } else {
                int pods = 0;
                // BUG(original): steps the prototype id by faction_id from slot 64.
                for (int k = 0; k < 64; k++) {
                    int proto_id = k * faction_id + 64;
                    if ((VehPrototypes[proto_id].flags & PROTO_ACTIVE) && has_abil(proto_id, ABL_DROP_POD)) {
                        pods += PlayersData[faction_id].proto_id_active[proto_id];
                    }
                }
                best = VehPrototypes[Vehs[veh_id].proto_id].cost << 4;
                for (i = 0; i < GameDataStateStorage.fields_.vehicle_current_count_; i++) {
                    here_region = Vehs[i].faction_id;
                    if (Vehs[i].faction_id == faction_id
                        || !has_treaty(faction_id, here_region, DTREATY_VENDETTA)) {
                        continue;
                    }
                    int base_id = base_at(Vehs[i].x, Vehs[i].y);
                    close = 0;
                    int near_base;
                    // The vehicle's y goes through the named local y (here and at the three
                    // unit_id sites below): the image multiplies `mov eax,[MapLongitude];
                    // imul eax,y` at 0x5689B6/0x569476/0x56961D/0x5699DD, the form of a named
                    // local passed to the inline (MATCHING_GUIDE 3.4, mulorder/inl.py).
                    if (Vehs[i].order == ORDER_TERRAFORM_DOWN && is_ocean(Vehs[i].x, y = Vehs[i].y)
                        && (near_base = base_find(Vehs[i].x, y, faction_id)) >= 0
                        && cursor_dist(Vehs[i].x, Vehs[i].y, Bases[near_base].x, Bases[near_base].y) <= 2) {
                        close = 1;
                    } else if ((Vehs[i].faction_id != faction_id || (Vehs[i].flags & (VFLAG_LURKER | VFLAG_INVISIBLE)) == (VFLAG_LURKER | VFLAG_INVISIBLE))
                               && !(self_bit & Vehs[i].visibility)
                               && (base_id < 0
                                   || (Bases[base_id].faction_id_current != faction_id
                                       && !(Bases[base_id].visibility & self_bit)))) {
                        continue;
                    }
                    if (get_triad(i) == TRIAD_AIR
                        && base_id < 0) {
                        continue;
                    }
                    odds = battle_fight(veh_id, 0, Vehs[i].x, Vehs[i].y, 0, 0, 0);
                    odds = compute_odds(odds, faction_id, veh_id, i, -2);
                    if (base_id >= 0) {
                        if (!pods) {
                            for (int k = 0; k < 25; k++) {
                                target_x = wrap_map_x(RadiusOffsetX[k] + Bases[base_id].x);
                                target_y = RadiusOffsetY[k] + Bases[base_id].y;
                                if (on_map(target_x, target_y) && veh_who(target_x, target_y) == faction_id) {
                                    pods = 1;
                                    break;
                                }
                            }
                        }
                        if (pods) {
                            val = 16;
                        } else {
                            odds /= 2;
                            val = 4;
                        }
                    } else {
                        val = 4;
                        odds /= 2;
                        // PARKED (w3 r75-r78, BACKEND 84.6-84.9): the image keeps odds in edi
                        // here; ours loses edi to faction_id's b304 piece by 4 (24 vs 20).
                        // Positive test, the val = 2 arm first: b307 (the join) then takes the
                        // region of this arm in the re-split, as the image's i piece needs
                        // (BACKEND 84.6).
                        if (!stack_check(i, STACK_PLAN, PLAN_NAVAL_TRANSPORT, -1, -1)
                            && (!stack_check(i, STACK_PLAN, PLAN_TERRAFORMING, -1, -1) || !is_ocean(Vehs[i].x, Vehs[i].y))
                            && whose_territory(faction_id, Vehs[i].x, Vehs[i].y, 0, 0) != faction_id) {
                            val = 2;
                            odds /= 2;
                        } else {
                            pods++;
                        }
                    }
                    // No named locals: the image spills the difference across the third call
                    // into home_dist's dead home (0x568D16 `mov [ebp+0xc],edx`), as a temporary. A named
                    // `artifacts` local is a re-split trigger in edi that starves val and odds;
                    // as a temporary it is not, and the then-arm keeps odds/val/pods in registers
                    // with the else-edge reload block behind its jmp (0x568D3E, w1m r143).
                    if (stack_check(i, STACK_TRIAD, TRIAD_AIR, -1, -1)
                        >= stack_check(i, STACK_COUNT, -1, -1, -1) - stack_check(i, STACK_NO_OFFENSE, -1, -1, -1)) {
                        val *= 2;
                        odds *= 2;
                        pods++;
                    }
                    // `val *= 2`, not `val <<= 1`: the shift form keeps val in memory here
                    // (`shl [ebp-0xc],1`); the image holds it in eax across both tests (gt2 r32).
                    if (pods) {
                        if (is_human(here_region)) {
                            val *= 2;
                        }
                        if (PlayersData[here_region].ranking == 7) {
                            val *= 2;
                        }
                    }
                    if (close) {
                        odds <<= 3;
                    }
                    int value = odds / 2;
                    if (cursor_dist(*veh_x, *veh_y, Vehs[i].x, Vehs[i].y)
                        > speed(veh_id, 0) / Rules.move_rate_roads - Rules.move_rate_roads) {
                        val /= 2;
                    }
                    if (value >= 8) {
                        value *= val;
                        if (value >= best) {
                            best = value;
                            if (!(!(cursor_dist(*veh_x, *veh_y, Vehs[i].x, Vehs[i].y)
                                > speed(veh_id, 0) / Rules.move_rate_roads - Rules.move_rate_roads))) {
                                val2 = 9999;
                                // BUG(original): walks every base slot, not just the live bases.
                                for (int base_slot = 0; base_slot < MaxBaseNum; base_slot++) {
                                    if (Bases[base_slot].faction_id_current != faction_id
                                        || cursor_dist(*veh_x, *veh_y, Bases[base_slot].x, Bases[base_slot].y)
                                            > speed(veh_id, 0) / Rules.move_rate_roads
                                                - Rules.move_rate_roads) {
                                        continue;
                                    }
                                    int dist = cursor_dist(Vehs[i].x, Vehs[i].y,
                                                          Bases[base_slot].x, Bases[base_slot].y);
                                    if (dist < val2) {
                                        val2 = dist;
                                        go_to(veh_id, 'M', Bases[base_slot].x, Bases[base_slot].y);
                                    }
                                }
                            } else {
                                go_to(veh_id, 'm', Vehs[i].x, Vehs[i].y);
                            }
                        }
                    }
                }
            }
            // Launch: land on an own base on the way, or strike the target.
            if (Vehs[veh_id].order == ORDER_MOVE_TO) {
                if (base_who(Vehs[veh_id].waypoint_x[0], Vehs[veh_id].waypoint_y[0]) == faction_id) {
                    *veh_x = Vehs[veh_id].waypoint_x[0];
                    *veh_y = Vehs[veh_id].waypoint_y[0];
                    Vehs[veh_id].order = ORDER_NONE;
                    Vehs[veh_id].visibility = 0;
                    veh_put(veh_id, *veh_x, *veh_y);
                    return -3;
                }
                Vehs[veh_id].order = ORDER_NONE;
                if (VehPrototypes[Vehs[veh_id].proto_id].plan == PLAN_TECTONIC_MISSILE) {
                    veh_put(veh_id, target_x, target_y);
                    action_tectonic(veh_id, target_x, target_y);
                    return -5;
                }
                if (VehPrototypes[Vehs[veh_id].proto_id].plan == PLAN_FUNGAL_MISSILE) {
                    veh_put(veh_id, target_x, target_y);
                    action_fungal(veh_id, target_x, target_y);
                    return -5;
                }
                for (int dir = 0; dir < 8; dir++) {
                    int x = wrap_map_x(VehMoveDeltaX[dir] + Vehs[veh_id].waypoint_x[0]);
                    y = VehMoveDeltaY[dir] + Vehs[veh_id].waypoint_y[0];
                    if (on_map(x, y) && anything_at(x, y) < 0) {
                        *veh_x = x;
                        *veh_y = y;
                        Vehs[veh_id].visibility = 0;
                        veh_put(veh_id, x, y);
                        Vehs[veh_id].facing = (signed char)dir;
                        return dir ^ 4;
                    }
                }
                Vehs[veh_id].order = ORDER_NONE;
            }
        stockpile:
            // A missile in a stack of several moves to an own base holding fewer.
            int stacked = stack_check(veh_id, STACK_MISSILES, -1, -1, -1);
            if (stacked > 1) {
                for (i = 0; i < GameDataStateStorage.fields_.base_current_count_; i++) {
                    if (Bases[i].faction_id_current == faction_id
                        && stack_check(veh_at(Bases[i].x, Bases[i].y), STACK_MISSILES, -1, -1, -1) < stacked
                        && cursor_dist(*veh_x, *veh_y, Bases[i].x, Bases[i].y)
                            <= speed(veh_id, 0) / Rules.move_rate_roads - Rules.move_rate_roads) {
                        veh_put(veh_id, Bases[i].x, Bases[i].y);
                        Vehs[veh_id].visibility = 0;
                        *veh_x = Bases[i].x;
                        *veh_y = Bases[i].y;
                        // Mac twin (0x21178 `b 0x21194`): break to the one return.
                        break;
                    }
                }
            }
            return -3;
        }
    }
    // Interception and escort.
    if (VehPrototypes[Vehs[veh_id].proto_id].plan == PLAN_AIR_SUPERIORITY
        || ((Vehs[veh_id].state & VSTATE_AUTOMATED) && Vehs[veh_id].order_auto_type == ORDERA_AUTOMATE_AIR_DEFENSE)
        || !VehPrototypes[Vehs[veh_id].proto_id].plan) {
        best = 9999;
        val2 = 9999;
        val = -1;
        // The vehicle scan counts on unit_id, packed into the base-loop counter i's home (image home
        // -0x14 at 0x569404..0x569B26, the slot of every Bases[i] scan);
        // target_x keeps -0x1c (0x567C6B..0x569144, 0x56A488).
        // Rejection edges share the increment latch at 0x569B1A. The inner
        // scope keeps each jump outside initialized per-candidate locals.
        for (unit_id = 0; unit_id < GameDataStateStorage.fields_.vehicle_current_count_; unit_id++) {
            {
                if (faction_id == Vehs[unit_id].faction_id) {
                    // WORKAROUND(volatile): one reload at 0x5694C0 feeds all three calls in edi.
                    // Keep the existing vehicle address in esi for the inlined veh_moves read.
                    int escort_id;
                    if (VehPrototypes[Vehs[veh_id].proto_id].plan == PLAN_AIR_SUPERIORITY
                        && Chassis[VehPrototypes[Vehs[veh_id].proto_id].chassis_id].range != 1
                        && base_who(target_x = Vehs[unit_id].x, target_y = Vehs[unit_id].y) < 0
                        && !(bit_at(target_x, target_y) & BIT_AIRBASE)
                        && !stack_check(escort_id = (const volatile int &)unit_id,
                                        STACK_ABILITY, ABL_CARRIER, -1, -1)
                        && !range(speed(escort_id, false) - Vehs[unit_id].moves_expended, 0, max_moves)
                        && !stack_check(escort_id, STACK_PLAN, PLAN_AIR_SUPERIORITY, -1, -1)
                        && ((get_triad(unit_id) == TRIAD_AIR
                             && VehPrototypes[Vehs[unit_id].proto_id].plan != PLAN_AIR_SUPERIORITY)
                            || VehPrototypes[Vehs[unit_id].proto_id].plan == PLAN_NAVAL_TRANSPORT)) {
                        int dist = cursor_dist(*veh_x, *veh_y, Vehs[unit_id].x, Vehs[unit_id].y);
                        int cost = dist * 2 + 1;
                        if (speed(veh_id, 0) / Rules.move_rate_roads < dist) {
                            cost <<= 2;
                        }
                        cost /= stack_check(unit_id, STACK_COUNT, -1, -1, -1) + 1;
                        if (cost > val2) {
                            continue;
                        }
                        val2 = cost;
                        best = dist;
                        val = unit_id;
                    }
                    continue;
                }
                int treaty_faction;
                close = 0;
                int near_base;
                if (Vehs[unit_id].order == ORDER_TERRAFORM_DOWN && is_ocean(Vehs[unit_id].x, y = Vehs[unit_id].y)
                    && (near_base = base_find(Vehs[unit_id].x, y, faction_id)) >= 0
                    && cursor_dist(Vehs[unit_id].x, Vehs[unit_id].y, Bases[near_base].x, Bases[near_base].y) <= 2) {
                    close = 1;
                    treaty_faction = faction_id;
                } else {
                    // WORKAROUND(volatile): reload at 0x5696D4. The flags branch carries
                    // ecx into has_treaty, while the close and visible paths reload at 0x56970A.
                    treaty_faction = (const volatile int &)faction_id;
                    if (Vehs[unit_id].faction_id != treaty_faction
                        || (Vehs[unit_id].flags & (VFLAG_LURKER | VFLAG_INVISIBLE)) == (VFLAG_LURKER | VFLAG_INVISIBLE)) {
                        if (!(Vehs[unit_id].visibility & (1 << treaty_faction))) {
                            continue;
                        }
                        treaty_faction = faction_id;
                    }
                }
                if (has_treaty(treaty_faction, Vehs[unit_id].faction_id, DTREATY_PACT | DTREATY_TREATY | DTREATY_TRUCE)) {
                    continue;
                }
                if (get_triad(unit_id) != TRIAD_AIR) {
                    if (VehPrototypes[Vehs[veh_id].proto_id].plan == PLAN_AIR_SUPERIORITY
                        && (Vehs[veh_id].state & VSTATE_AUTOMATED)
                        && Vehs[veh_id].order_auto_type == ORDERA_ON_ALERT) {
                        continue;
                    }
                    odds = battle_fight(veh_id, 0, Vehs[unit_id].x, Vehs[unit_id].y, 0, 0, 0);
                    odds = compute_odds(odds, faction_id, veh_id, unit_id, -2);
                    if (base_who(Vehs[unit_id].x, Vehs[unit_id].y) >= 0) {
                        if (VehPrototypes[Vehs[veh_id].proto_id].plan) {
                            // One expression, as the Mac twin (0x21544-0x21580: both results in registers, no
                            // local): VC6 calls the 0x13 count first and spills it as a temporary (image
                            // 0x56983F `mov edx,eax` / [ebp-0x44], reload ecx), with unit_id in ebx for both.
                            if (stack_check(unit_id, STACK_COUNT, -1, -1, -1) - stack_check(unit_id, STACK_NO_OFFENSE, -1, -1, -1) != 1) {
                                odds /= 2;
                            }
                        } else {
                            continue;
                        }
                    }
                    odds = odds * 2 / 3;
                    if (close) {
                        odds <<= 3;
                    }
                    if (VehPrototypes[Vehs[veh_id].proto_id].plan == PLAN_AIR_SUPERIORITY
                        || !((Vehs[veh_id].state & VSTATE_AUTOMATED)
                             && Vehs[veh_id].order_auto_type == ORDERA_AUTOMATE_AIR_DEFENSE)) {
                        odds /= 2;
                    }
                    // Reject low odds through the same latch as the other candidates.
                    if (odds < MinAttackOdds) {
                        continue;
                    }
                } else {
                    if (VehPrototypes[Vehs[veh_id].proto_id].plan != PLAN_AIR_SUPERIORITY
                        || base_who(Vehs[unit_id].x, Vehs[unit_id].y) >= 0
                        || (bit_at(Vehs[unit_id].x, Vehs[unit_id].y) & BIT_AIRBASE)) {
                        continue;
                    }
                }
                if (PlayersData[faction_id].enemy_air_threat
                    && PlayersData[faction_id].extension_words_[PD_AIR_OFFENSIVE_UNITS] < PlayersData[faction_id].enemy_air_threat * 2
                    && whose_territory(faction_id, Vehs[unit_id].x, Vehs[unit_id].y, 0, 0) != faction_id) {
                    int near_id = base_find(Vehs[unit_id].x, Vehs[unit_id].y);
                    if ((near_id >= 0 && Bases[near_id].faction_id_current != faction_id) != 0) {
                        continue;
                    }
                }
                if ((Vehs[veh_id].state & VSTATE_AUTOMATED)
                    && Vehs[veh_id].order_auto_type == ORDERA_AUTOMATE_AIR_DEFENSE) {
                    if (is_ocean(Vehs[unit_id].x, y = Vehs[unit_id].y)) {
                        base_find(Vehs[unit_id].x, y, faction_id);
                        if (BaseFindDist > 2) {
                            goto next_intercept_unit;
                        }
                    } else if (whose_territory(faction_id, Vehs[unit_id].x, Vehs[unit_id].y, 0, 0) != faction_id) {
                        continue;
                    }
                }
                // The distance is held as the cost (image 0x569A91 ecx, scaled in
                // place at 0x569AE7/0x569AF8/0x569B07) and copied out to dist
                // (0x569AA4 `mov edi,ecx`), which best reads (w1g r114).
                int cost = cursor_dist(*veh_x, *veh_y, Vehs[unit_id].x, Vehs[unit_id].y);
                int dist = cost;
                if (strike_range / 2 >= dist) {
                    int region = region_at(Vehs[unit_id].x, Vehs[unit_id].y);
                    if (PlayersData[faction_id].region_base_plan[region] == PLAN_DEFENSIVE) {
                        cost /= 2;
                    } else if (!PlayersData[faction_id].region_total_bases[region]) {
                        cost *= 2;
                    }
                    if (close) {
                        cost = 0;  // 0x569B01 xor ecx before 0x569B03 xor edi
                        dist = 0;
                    }
                } else {
                    cost *= 2;
                }
                if (cost <= val2) {
                    val2 = cost;
                    best = dist;
                    val = unit_id;
                }
            }
        next_intercept_unit:
            ;
        }
        if (val >= 0) {
            if (Vehs[val].faction_id == faction_id) {
                best = (best - 8) / 2;
            }
            if (strike_range / 2 >= best) {
                go_to(veh_id, 'a', Vehs[val].x, Vehs[val].y);
                if (*veh_x == Vehs[val].x && *veh_y == Vehs[val].y) {
                    return -1;
                }
                return -2;
            }
            unsigned int on_alert = Vehs[veh_id].state & VSTATE_AUTOMATED;
            if (!(on_alert && Vehs[veh_id].order_auto_type == ORDERA_ON_ALERT)
                && (VehPrototypes[Vehs[veh_id].proto_id].plan
                    || (on_alert && Vehs[veh_id].order_auto_type == ORDERA_AUTOMATE_AIR_DEFENSE))) {
                val2 = Vehs[val].x;
                target_y2 = Vehs[val].y;
                for (unit_id = 0; unit_id < GameDataStateStorage.fields_.base_current_count_; unit_id++) {
                    if (Bases[unit_id].faction_id_current == faction_id
                        || has_treaty(faction_id, Bases[unit_id].faction_id_current, DTREATY_PACT)) {
                        int dist = cursor_dist(val2, target_y2, Bases[unit_id].x, Bases[unit_id].y);
                        if (return_range >= dist && dist < best) {
                            best = dist;
                            go_to(veh_id, 'a', Bases[unit_id].x, Bases[unit_id].y);
                        }
                    }
                }
                if (Vehs[veh_id].order == ORDER_MOVE_TO) {
                    return -2;
                }
            }
        }
        if (VehPrototypes[Vehs[veh_id].proto_id].plan) {
            if (home_dist) {
                action_home(veh_id, 0);
                return -2;
            }
            return -3;
        }
    }
    automated = Vehs[veh_id].state & VSTATE_AUTOMATED;
    if ((Vehs[veh_id].state & VSTATE_AUTOMATED) && Vehs[veh_id].order_auto_type == ORDERA_ON_ALERT) {
        // Patrol: strike the best enemy unit around the patrol point.
        if ((!VehPrototypes[Vehs[veh_id].proto_id].plan || VehPrototypes[Vehs[veh_id].proto_id].plan == PLAN_NAVAL_SUPERIORITY)
            && Vehs[veh_id].order != ORDER_MOVE_TO) {
            best = 0;
            int count = (strike_range > 1) ? 25 : 9;
            for (int k = 1; k < count; k++) {
                int x = wrap_map_x(RadiusOffsetX[k] + *veh_x);
                target_y = RadiusOffsetY[k] + *veh_y;
                if (!on_map(x, target_y)) {
                    continue;
                }
                i = stack_fix(veh_at(x, target_y));
                if (i < 0 || Vehs[i].faction_id == faction_id
                    || !has_treaty(faction_id, Vehs[i].faction_id, DTREATY_VENDETTA)
                    || get_triad(i) == TRIAD_AIR) {
                    continue;
                }
                unsigned char triad = get_triad(veh_id);
                if (triad != TRIAD_AIR) {
                    if (!is_known(x, target_y, faction_id)) {
                        continue;
                    }
                    if (base_who(x, target_y) < 0 && !(Vehs[i].visibility & (1 << faction_id))) {
                        continue;
                    }
                    if (is_ocean(x, target_y) != (triad == TRIAD_SEA)) {
                        continue;
                    }
                }
                int score = offense_proto(Vehs[i].proto_id, -1, 0);
                if (get_triad(i) == TRIAD_LAND) {
                    score *= 3;
                }
                if (is_ocean(x, target_y) && stack_check(i, STACK_PLAN, PLAN_TERRAFORMING, -1, -1)) {
                    score *= 2;
                    if (PlayersData[faction_id].flags & 0x80000) {
                        score *= 2;
                    }
                    // BUG(original): doubles the stale odds, not the score.
                    if (Vehs[i].order == ORDER_TERRAFORM_UP) {
                        odds *= 2;
                    }
                    if (Vehs[i].order == ORDER_TERRAFORM_DOWN) {
                        odds *= 2;
                    }
                }
                if (score > best) {
                    best = score;
                    go_to(veh_id, 'L', x, target_y);
                }
            }
            if (Vehs[veh_id].order == ORDER_MOVE_TO) {
                return zoc_moved ? -1 : -2;
            }
        }
        if (Vehs[veh_id].order != ORDER_MOVE_TO
            && (Vehs[veh_id].x != Vehs[veh_id].waypoint_x[1]
                || Vehs[veh_id].y != Vehs[veh_id].waypoint_y[1])) {
            go_to(veh_id, 'l', Vehs[veh_id].waypoint_x[1], Vehs[veh_id].waypoint_y[1]);
            return -2;
        }
        return -4;
    }
base_attack:
    if (!VehPrototypes[Vehs[veh_id].proto_id].plan
        || (automated && Vehs[veh_id].order_auto_type == ORDERA_BOMBING_RUN)) {
        base_value = -1;
        best = 0;
        target_y2 = -1;
        int risky_best;
        for (i = 0; i < GameDataStateStorage.fields_.base_current_count_; i++) {
            if (Bases[i].faction_id_current == faction_id
                || has_treaty(faction_id, Bases[i].faction_id_current, DTREATY_PACT | DTREATY_TREATY | DTREATY_TRUCE)) {
                continue;
            }
            if ((Vehs[veh_id].state & VSTATE_AUTOMATED) && Vehs[veh_id].order_auto_type == ORDERA_BOMBING_RUN
                && (Bases[i].x != Vehs[veh_id].waypoint_x[1] || Bases[i].y != Vehs[veh_id].waypoint_y[1])) {
                continue;
            }
            int target = stack_fix(veh_at(Bases[i].x, Bases[i].y));
            if (target < 0) {
                continue;
            }
            if (!((Vehs[veh_id].state & VSTATE_AUTOMATED) && Vehs[veh_id].order_auto_type == ORDERA_BOMBING_RUN)) {
                odds = battle_fight(veh_id, 0, Vehs[target].x, Vehs[target].y, 0, 0, 0);
                odds = compute_odds(odds, faction_id, veh_id, target, -2);
                if (base_who(Vehs[target].x, Vehs[target].y) < 0) {
                    odds /= 2;
                } else {
                    // One expression, as the Mac twin 0x21f04-0x21f24 (stack_check(1) first, no local).
                    if (stack_check(target, STACK_COUNT, -1, -1, -1) - stack_check(target, STACK_NO_OFFENSE, -1, -1, -1) != 1) {
                        odds /= 2;
                    }
                }
                if (odds < MinAttackOdds) {
                    continue;
                }
            }
            val = (Bases[i].population_size + PlayersData[faction_id].region_total_bases[region_at(Bases[i].x, Bases[i].y)] * 2) << 5;
            friendly_nearby = 0;
            for (int k = 1; k < 9; k++) {
                int x_k = xrange(RadiusOffsetX[k] + Bases[i].x);
                flag = RadiusOffsetY[k] + Bases[i].y;
                if (on_map(x_k, flag) && region_at(x_k, flag) == region_at(Bases[i].x, Bases[i].y)
                    && veh_who(x_k, flag) == faction_id) {
                    val = val * 2 + 1;
                    friendly_nearby = 1;
                    break;
                }
            }
            risky = 0;
            if (!friendly_nearby
                && !((Vehs[veh_id].state & VSTATE_AUTOMATED) && Vehs[veh_id].order_auto_type == ORDERA_BOMBING_RUN)) {
                if (PlayersData[faction_id].extension_words_[PD_AIR_OFFENSIVE_UNITS] < stack_check(veh_at(Bases[i].x, Bases[i].y), STACK_COUNT, -1, -1, -1) * 2) {
                    risky = 1;
                }
                if (!has_tech(Ability[abil_index(ABL_DROP_POD)].preq_tech, faction_id)) {
                    risky = 1;
                }
            }
            if (risky) {
                val /= 8;
            }
            if (Bases[i].event & (1 << faction_id)) {
                val *= 4;
            }
            if (Bases[i].state & BSTATE_COMBAT_LOSS_LAST_TURN) {
                val *= 3;
            }
            if (Bases[i].state & 0x100000) {
                val *= 2;
            }
            if (i == PlayersData[faction_id].base_id_atk_target) {
                val *= 2;
            }
            // region_at follows the two tests (image 0x56A585, after 0x56A566/0x56A572).
            // The base's region reuses odds (dead here): one home with odds in the image (cm census).
            odds = region_at(Bases[i].x, Bases[i].y);
            if (odds == here_region) {
                val *= 2;
            }
            if (PlayersData[faction_id].region_base_plan[odds] <= PLAN_DEFENSIVE) {
                val *= 4;
            }
            val /= (cursor_dist(*veh_x, *veh_y, Bases[i].x, Bases[i].y) - 1) / range(strike_range / 2, 1, 99) + 1;
            if (val >= best) {
                best = val;
                risky_best = risky;
                base_value = Bases[i].x;
                target_y2 = Bases[i].y;
            }
        }
        if (on_map(base_value, target_y2)) {
            if (cursor_dist(*veh_x, *veh_y, base_value, target_y2) <= strike_range / 2) {
                if (!risky_best) {
                    go_to(veh_id, 'a', base_value, target_y2);
                }
            } else {
                best = 9999;
                for (i = 0; i < GameDataStateStorage.fields_.base_current_count_; i++) {
                    if (Bases[i].faction_id_current == faction_id
                        || has_treaty(faction_id, Bases[i].faction_id_current, DTREATY_PACT)) {
                        int dist = cursor_dist(base_value, target_y2, Bases[i].x, Bases[i].y);
                        if (return_range >= dist && dist < best) {
                            best = dist;
                            go_to(veh_id, 'a', Bases[i].x, Bases[i].y);
                        }
                    }
                }
            }
        }
        if (Vehs[veh_id].order == ORDER_MOVE_TO) {
            if (zoc_moved && !((Vehs[veh_id].state & VSTATE_AUTOMATED)
                        && Vehs[veh_id].order_auto_type == ORDERA_BOMBING_RUN)) {
                return -1;
            }
            return -2;
        }
    }
    return -3;
}

// ORIGINAL: 0x0056A8A0 ?enemy_planet_buster@@YAHH@Z 0x0056A8A0-0x0056B31A BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["historical retired seed src/unrecovered/0056a8a0.cpp", "recovery/tasks/alien-buster-owner-oct5.json", "pinned full native instruction/argument and directed-field review; compiler-observed current function symbol", "PlayerData sites[14].base_id alias: native addresses and compiler offsetof witness; original policy order checked by actual-product controls"], "reason": "Full vehicle-owner semantic recovery with actual Base, PlayerData, vehicle, map and callback relationships. Preserve original no-base adjacent-storage reads, native radius exits and uninitialized launch scratch; byte restoration and runtime fidelity remain unfinished."}
// symbol    ?enemy_planet_buster@@YAHH@Z
// TRIED: full-fidelity register-level transcription; direct struct fields (Vehs/Bases/VehPrototypes/Weapon layouts confirmed via game/veh.h, game/base.h) instead of raw address casts didn't close the divergence either; prologue shape differs (#0 push vs sub) from local/frame layout, not from any single wrong op.
int __cdecl enemy_planet_buster(int vehicle_id) {
    int y;
    const int faction_id = Vehs[vehicle_id].faction_id;
    // The image tests only the mask's low byte; faction bits all live there.
    if ((1 << faction_id) & GameDataStateStorage.fields_.lock_masks_.human_mask_) {
        return -1;
    }
    int heavy_production_bases = 0;
    for (int base_id = 0; base_id < GameDataStateStorage.fields_.base_current_count_; base_id++) {
        if (Bases[base_id].faction_id_current == faction_id
            && Bases[base_id].queue_production_id[0] >= 0
            && get_proto_offense_rating(Bases[base_id].queue_production_id[0]) >= 99) {
            heavy_production_bases++;
        }
    }
    int carried_heavy_vehicles = 0;
    for (int veh_id = 0; veh_id < GameDataStateStorage.fields_.vehicle_current_count_; veh_id++) {
        if (Vehs[veh_id].faction_id == faction_id && get_offense_rating(veh_id) >= 99) {
            carried_heavy_vehicles++;
        }
    }
    const int blast_radius = RadiusRange[planet_buster(vehicle_id)];
    // Assigned only by the reachable-own-base scan; pass 0 reads it uninitialized.
    int launch_base_id;
    for (int pass = 0; pass < 2; pass++) {
        int best_score = 0;
        int best_target_base = -1;
        int best_launch_base = 0;
        for (int base_id = 0; base_id < GameDataStateStorage.fields_.base_current_count_; base_id++) {
            const int target_faction = Bases[base_id].faction_id_current;
            if (faction_id == target_faction) {
                continue;
            }
            if (has_treaty(faction_id, target_faction, DTREATY_PACT)) {
                continue;
            }
            if (has_treaty(faction_id, target_faction, DTREATY_PACT | DTREATY_TREATY | DTREATY_TRUCE)
                && (!has_treaty(faction_id, target_faction, DTREATY_WANT_REVENGE | DTREATY_SHALL_BETRAY | DTREATY_UNK_800)
                    || !at_climax(faction_id))) {
                continue;
            }
            int score = 0;
            int reachable = 0;
            if (!pass) {
                if (cursor_dist(Vehs[vehicle_id].x, Vehs[vehicle_id].y, Bases[base_id].x, Bases[base_id].y)
                    > speed(vehicle_id, 0) / Rules.move_rate_roads) {
                    continue;
                }
            } else {
                for (int i = 0; i < GameDataStateStorage.fields_.base_current_count_; i++) {
                    if (Bases[i].faction_id_current == faction_id
                        && cursor_dist(Bases[i].x, Bases[i].y, Bases[base_id].x, Bases[base_id].y)
                            <= speed(vehicle_id, 0) / Rules.move_rate_roads) {
                        reachable = 1;
                        launch_base_id = i;
                    }
                    if (Bases[i].faction_id_current == target_faction
                        && Bases[i].faction_id_former == faction_id) {
                        score++;
                    }
                }
                if (!reachable) {
                    continue;
                }
            }
            if (at_climax(faction_id)) {
                score += 2;
            }
            if (!has_treaty(faction_id, target_faction, DTREATY_WANT_REVENGE)
                && !(PlayersData[faction_id].flags & PFLAG_COMMIT_ATROCIT_WANTONLY)
                && score < 9 - ((GameDataStateStorage.fields_.game_rules_ & RULES_INTENSE_RIVALRY)
                    ? 6 : PlayersData[target_faction].diff_level)
                && (!((1 << target_faction) & GameDataStateStorage.fields_.lock_masks_.human_mask_)
                    || (!(GameDataStateStorage.fields_.game_rules_ & RULES_INTENSE_RIVALRY)
                        && (GameDataStateStorage.fields_.council_resolution_count_[PROP_REPEAL_UN_CHARTER]
                                <= GameDataStateStorage.fields_.council_resolution_count_[PROP_REINSTATE_UN_CHARTER]
                            || PlayersData[faction_id].ai_fight < 1))
                    || PlayersData[target_faction].ranking < PlayersData[faction_id].ranking
                    || !reputation(target_faction, faction_id))) {
                continue;
            }
            if (!at_climax(faction_id) || PlayersData[faction_id].ai_fight < 0
                || !(GameDataStateStorage.fields_.game_rules_ & RULES_INTENSE_RIVALRY)) {
                if (has_treaty(faction_id, target_faction, DTREATY_MAJOR_ATROCITY_VICTIM)) {
                    if (PlayersData[faction_id].major_atrocities >= PlayersData[target_faction].major_atrocities
                        && PlayersData[faction_id].mil_strength_1 * 2 >= PlayersData[target_faction].mil_strength_1
                        && !at_climax(faction_id)) {
                        if ((score < 4
                                && GameDataStateStorage.fields_.council_resolution_count_[PROP_REPEAL_UN_CHARTER]
                                    <= GameDataStateStorage.fields_.council_resolution_count_[PROP_REINSTATE_UN_CHARTER])
                            || PlayersData[faction_id].ranking > PlayersData[target_faction].ranking) {
                            continue;
                        }
                    }
                } else if (!(PlayersData[faction_id].flags & PFLAG_COMMIT_ATROCIT_WANTONLY)) {
                    const int difficulty = (GameDataStateStorage.fields_.game_rules_ & RULES_INTENSE_RIVALRY)
                        ? 6 : PlayersData[target_faction].diff_level;
                    if (PlayersData[target_faction].integrity_blemishes
                            + (GameDataStateStorage.fields_.council_resolution_count_[PROP_REPEAL_UN_CHARTER]
                                > GameDataStateStorage.fields_.council_resolution_count_[PROP_REINSTATE_UN_CHARTER]) * 4
                            + difficulty + score < 11) {
                        continue;
                    }
                    if (PlayersData[faction_id].mil_strength_1 * 2 >= PlayersData[target_faction].mil_strength_1) {
                        if (score < 4) {
                            continue;
                        }
                        if (PlayersData[faction_id].ranking > PlayersData[target_faction].ranking) {
                            continue;
                        }
                    }
                }
            }
            score = 0;
            for (int i = 0; i < blast_radius; i++) {
                int column = Bases[base_id].x + RadiusOffsetX[i];
                int x = wrap_map_x(column);
                y = Bases[base_id].y + RadiusOffsetY[i];
                if (!on_map(x, y)) {
                    continue;
                }
                int base_id_hit = base_at(x, y);
                if (base_id_hit >= 0) {
                    // A named read: the has_treaty index then adds into the reloaded
                    // faction row (`add ecx,eax`); the field read inline gives lea.
                    int hit_faction = Bases[base_id_hit].faction_id_current;
                    if (hit_faction == faction_id
                        || has_treaty(faction_id, hit_faction, DTREATY_PACT | DTREATY_TREATY | DTREATY_TRUCE)) {
                        score = -9999;
                        break;
                    }
                    score += PlayersData[Bases[base_id_hit].faction_id_current].ranking
                        * Bases[base_id_hit].population_size;
                    if (has_fac(FAC_HEADQUARTERS, base_id_hit, 0)
                        && PlayersData[Bases[base_id_hit].faction_id_current].extension_words_[PD_CORNER_MARKET_TURN]
                            > GameDataStateStorage.fields_.turn_current_num_) {
                        score += 2000;
                    }
                    if (Bases[base_id_hit].queue_production_id[0] == -FAC_ASCENT_TO_TRANSCENDENCE) {
                        score += Bases[base_id_hit].minerals_accumulated * 2;
                    }
                    if (base_project(SP_HUNTER_SEEKER_ALGO) == base_id_hit) {
                        score += 1000;
                    }
                    if (base_project(SP_CLONING_VATS) == base_id_hit) {
                        score += 500;
                    }
                    for (int project_id = 0; project_id < MaxSecretProjectNum; project_id++) {
                        if (base_project(project_id) == base_id_hit) {
                            score += PlayersData[Bases[base_id_hit].faction_id_current].ranking * 60;
                        }
                    }
                }
                int veh_id_hit = stack_fix(veh_at(x, y));
                if (veh_id_hit < 0) {
                    if (!i) {
                        score = -9999;
                        break;
                    }
                    continue;
                }
                {
                    if (Vehs[veh_id_hit].faction_id == faction_id) {
                        score -= stack_check(veh_id_hit, STACK_COST, -1, -1, -1) * PlayersData[faction_id].ranking;
                    } else {
                        int value = stack_check(veh_id_hit, STACK_COST, -1, -1, -1)
                            * PlayersData[Vehs[veh_id_hit].faction_id].ranking;
                        int region = region_at(Vehs[veh_id_hit].x, Vehs[veh_id_hit].y);
                        if (region < 64) {
                            if (PlayersData[faction_id].region_base_plan[region] == PLAN_DEFENSIVE) {
                                value *= 2;
                            } else if (PlayersData[faction_id].region_base_plan[region]) {
                                value /= 2;
                                if (!PlayersData[faction_id].region_total_bases[region]) {
                                    value /= 2;
                                }
                            }
                        }
                        score += value;
                    }
                }
            }
            const int defense = PlayersData[target_faction].satellites_[3]
                - PlayersData[target_faction].sat_odp_deployed;
            if (carried_heavy_vehicles < defense + 1) {
                if (heavy_production_bases) {
                    continue;
                }
                score /= 2;
                if (carried_heavy_vehicles < defense / 2) {
                    score /= 2;
                }
            }
            if (score > best_score) {
                best_score = score;
                best_target_base = base_id;
                best_launch_base = launch_base_id;
            }
        }
        if (!pass) {
            // No best_target_base >= 0 guard, as in the original.
            if (best_score >= VehPrototypes[Vehs[vehicle_id].proto_id].cost
                    * PlayersData[faction_id].ranking) {
                int x_target = Bases[best_target_base].x;
                int y_target = Bases[best_target_base].y;
                for (int i = 0; i < 8; i++) {
                    int x = wrap_map_x(x_target + VehMoveDeltaX[i]);
                    y = y_target + VehMoveDeltaY[i];
                    if (on_map(x, y) && anything_at(x, y) < 0) {
                        veh_put(vehicle_id, x, y);
                        Vehs[vehicle_id].visibility = 0;
                        return i ^ 4;
                    }
                }
            }
        } else if (best_launch_base >= 0 && Bases[best_launch_base].faction_id_current == faction_id) {
            // The image loads the base x before y (0x56B2A1): named first.
            int launch_x = Bases[best_launch_base].x;
            int launch_y = Bases[best_launch_base].y;
            veh_put(vehicle_id, launch_x, launch_y);
            Vehs[vehicle_id].visibility = 0;
        }
    }
    return -1;
}

/*
Purpose: Determine whether specified unit can physically reach the destination coordinates.
// ORIGINAL: 0x0056B320 ?get_there@@YAHHHH@Z 0x0056B320-0x0056B47D BYTE_EXACT
// size      349 bytes
// prototype int (__cdecl ?get_there@@YAHHHH@Z)(int vehID, int xCoord, int yCoord)
// callers   1   call targets   5
// kind      game
// flags     frame;hidden;sp_ready;purged_ok
// calls     0x004E3A50 0x0050DDC0 0x0050DE50 0x0050E030 0x0050E160
Return Value: Can unit reach tile? true/false
Status: Complete
*/
BOOL __cdecl get_there(int veh_id, int x_dst, int y_dst) {
    unsigned char triad = get_triad(veh_id);
    if (triad == TRIAD_AIR) {
        return true;
    }
    unsigned int region_src = region_at(Vehs[veh_id].x, Vehs[veh_id].y);
    unsigned int region_dst = region_at(x_dst, y_dst);
    if (triad) {
        int base_id_src = base_at(Vehs[veh_id].x, Vehs[veh_id].y);
        int base_id_dst = base_at(x_dst, y_dst);
        if (base_id_src >= 0) {
            if (base_id_dst >= 0) {
                return port_to_port(base_id_src, base_id_dst);
            }
        } else if (base_id_dst >= 0) {
            return base_on_sea(base_id_dst, region_src);
        }
        if (!is_ocean(x_dst, y_dst)) {
            if (base_id_src >= 0) {
                return port_to_coast(base_id_src, region_dst);
            }
            return sea_coast(region_dst, region_src);
        }
        if (base_id_src >= 0) {
            return base_on_sea(base_id_src, region_dst);
        }
    }
    return (region_src == region_dst);
}

/*
Purpose: Return the first neighboring tile index that satisfies the coast/border checks, or 0.
         Earlier recovery prose treated the point-B comparison and integer result as unnecessary;
         the pinned function reads both regions and returns the successful neighbor index.
// ORIGINAL: 0x0056B480 ?coast_or_border@@YAHHHHHH@Z 0x0056B480-0x0056B5A9 BYTE_EXACT
// size      297 bytes
// prototype int (__cdecl ?coast_or_border@@YAHHHHHH@Z)(int xCoordPtA, int yCoordPtA, int xCoordPtB, int yCoordPtB, int factionID)
// callers   1   call targets   1
// kind      game
// flags     frame;sp_ready;purged_ok
// calls     0x004E3EF0
Return Value: First qualifying neighbor index (1..8), or zero if none qualifies.
Status: Complete
*/
// Historical TRIED hypothesis below is contradicted by the pinned assembly: it checks ownership
// before rereading point A's region.
// TRIED: best 7/110, 0.826 similar (best flag set /O2 /Gy /GR- /GX; call
//            count already matches the image at 2, both to whose_territory).
//            The remaining gap looks like the `region_a != region_b` OR-term
//            being evaluated ahead of the `whose_territory(...)` call in the
//            image (a cheap loop-invariant compare scheduled before an
//            expensive call) - swapping the source's OR order to match
//            scored WORSE (0.780), so that is not the lever. Same
//            xrange/on_map/is_ocean-loop register-scheduling plateau as the
//            rest of this file otherwise. Not chased further.
int __cdecl coast_or_border(int x_point_a, int y_point_a, int x_point_b,
                            int y_point_b, int faction_id) {
    if (whose_territory(faction_id, x_point_a, y_point_a, NULL, false) != (int)faction_id) {
        return 0; // faction doesn't control point A
    }
    unsigned int region_b = region_at(x_point_b, y_point_b);
    for (int i = 1; i < 9; i++) {
        int x_radius = wrap_map_x(x_point_a + RadiusOffsetX[i]);
        int y_radius = y_point_a + RadiusOffsetY[i];
        if (on_map(x_radius, y_radius) && (is_ocean(x_radius, y_radius)
                || whose_territory(faction_id, x_radius, y_radius, NULL, false) != (int)faction_id
                || region_at(x_point_a, y_point_a) != region_b)) {
            return i;
        }
    }
    return 0;
}

// Native 56FE51 passes this storage address to message_base. Only its
// initial NUL byte is established; the historical complete capacity,
// TU/name and indirect writes remain unknown. This is a start-only view.
// Extent: compiled sizeof 0x1; next mapped object 0x0093FC34, gap unreferenced.
// RECOVERY_OBJECT: v2 0x0093FC30 0x0093FC31 ?EnemyBuildBaseMessageText@@3PADA 0x0056FE51
char EnemyBuildBaseMessageText[1] = {0};


static const int YieldScoreShift = 9;
static const int ProbeDistanceWeight = 16;
static const int SiteValueWeight = 10000;
static const int ApproachScore = 10;
static const int FastZocApproachScore = 20;
static const int ForeignTerritoryBonus = 3;
static const int FriendlyOccupantPenalty = 6;
static const int NearbyBaseBonus = 4;
static const int RegionFlagBonus = 16;

static const int RoadForeignPenalty = 100;
static const int RoadSeaZocPenalty = 10;
static const int FastRoadBonus = 256;
static const int RoadBonus = 8;

static const int MissingNodePenalty = 1000;
static const int NodeInUsePenalty = 2000;

static const int MonolithDetourPenalty = 1000;
static const int AwayFromHomePenalty = 1000;
static const int SameRegionBonus = 15;
static const int LinkedPortPenalty = 1000;

static const int TrucePenalty = 6;
static const int TreatyPenalty = 12;
static const int ArtifactBoardingBonus = 99;
static const int BoardingBonus = 16;
static const int StayPenalty = 12;
static const int TurnStepPenalty = 4;
static const int ReversePenalty = 256;
static const int RegionPlanBonus = 32;
static const int BaseProximityBonus = 32;

// Each enemy_move operand points to the same NUL-terminated text as its
// compiler literal. The four identical DESTROY messages have distinct addresses.
// RECOVERY_LITERAL: v1 0x0068E908 0x0068E916 $SG62681 0x0056B5B0
// RECOVERY_LITERAL: v1 0x0068E918 0x0068E926 $SG62683 0x0056B5B0
// RECOVERY_LITERAL: v1 0x0068E928 0x0068E933 $SG63010 0x0056B5B0
// RECOVERY_LITERAL: v1 0x0068E934 0x0068E952 $SG63132 0x0056B5B0
// RECOVERY_LITERAL: v1 0x0068E954 0x0068E972 $SG63133 0x0056B5B0
// RECOVERY_LITERAL: v1 0x0068E974 0x0068E98E $SG63137 0x0056B5B0
// RECOVERY_LITERAL: v1 0x0068E990 0x0068E9A4 $SG63138 0x0056B5B0
// RECOVERY_LITERAL: v1 0x0068E9A4 0x0068E9C4 $SG63192 0x0056B5B0
// RECOVERY_LITERAL: v1 0x0068E9C4 0x0068E9E1 $SG63336 0x0056B5B0
// RECOVERY_LITERAL: v1 0x0068E9E4 0x0068EA01 $SG63340 0x0056B5B0
// RECOVERY_LITERAL: v1 0x0068EA04 0x0068EA21 $SG63343 0x0056B5B0
// RECOVERY_LITERAL: v1 0x0068EA24 0x0068EA41 $SG63346 0x0056B5B0
// RECOVERY_LITERAL: v1 0x0068EA44 0x0068EA58 $SG63347 0x0056B5B0
// RECOVERY_LITERAL: v1 0x0068EA58 0x0068EA6F $SG63391 0x0056B5B0
// RECOVERY_LITERAL: v1 0x0068EA70 0x0068EA82 $SG63393 0x0056B5B0
// RECOVERY_LITERAL: v1 0x0068EA84 0x0068EA95 $SG63491 0x0056B5B0
// RECOVERY_LITERAL: v1 0x0068EA98 0x0068EAA2 $SG64337 0x0056B5B0
// RECOVERY_LITERAL: v1 0x0068EAA4 0x0068EAAB $SG64357 0x0056B5B0
// RECOVERY_LITERAL: v1 0x0068EAAC 0x0068EAB6 $SG64459 0x0056B5B0
// RECOVERY_LITERAL: v1 0x0068EAB8 0x0068EABF $SG64514 0x0056B5B0
// RECOVERY_LITERAL: v1 0x0068EAC0 0x0068EADE $SG64564 0x0056B5B0
// RECOVERY_LITERAL: v1 0x0068EAE0 0x0068EAFB $SG64568 0x0056B5B0

// Complete owner assembly. Native stack words are stored only on proven edges.
// RECOVERY_ASSOCIATED: v1 switch_targets 0x0056B5B0 0x00579208 0x00579238 0x00577DD3
// ORIGINAL: 0x0056B5B0 ?enemy_move@@YAHH@Z 0x0056B5B0-0x00579208 FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["git:ac587b44f8a4f670c7c73f0dfa434885adc49ebf:src/unrecovered/0056b5b0.cpp is deleted seed history; its original identity, full span, claims and useful lessons are retained here through the source writer.", "Pinned instructions establish distinct raw route/damage flags, integer stack priority, saved versus live callback reads, and original unguarded/uninitialized error paths.", "Complete selected, strategic, nonsea, sea and tactical continuations execute once; helpers do not introduce new original identities.", "Vehicle, prototype, PlayerData and Base fields use their real source owners; original matching and full runtime restoration obligations remain."], "reason": "Complete typed per-vehicle enemy movement owner with one path-dependent raw frame and genuine product owners; superseded executable forwarding and scaffold are removed together."}
// kind game
int __cdecl enemy_move(int veh_id) {
    // The coastal search pairs opposite tiles. Its second y coordinate
    // spills at 0x576C45 and feeds the map stride multiply at 0x576C63.
    int ax, coord;
    int drop_x, drop_y;
    int w;
    // VC6 packs unrelated locals into the same slot. Some original paths
    // read a slot that has not been written during this call.
    int tx, ty, faction_id, y, x, other_id, best_score, i, j;
    // Mac stack homes distinguish own_ground (0x2B0) from the ring
    // scan's raw tile value (0x260) and the separate goal and target flags.
    int moved_count, retained, spot, bias, bias_s, bias_r;
    int candidate_dist;
    // The nine-tile scan's ENEMYBIAS draw is its own variable, not bias: the image stores it
    // to [ebp-0x44] (0x5774A6, read at 0x5774AC), while bias's other roles (L6940-7662) all
    // live in [ebp-0x4c]; the Mac keeps it in 0x424(r1), used only at 0x2FFF8/0x3007C.
    int scan_bias;
    // m also indexes the later base and ring scans.
    // on_tgt is the best port's on-target flag; the image keeps it in tile_owner's
    // home [ebp-0x60] (0x5753b4 `mov [ebp-0x60],edx` from bias) as its own variable; with
    // the m merge it keeps the 0x5780c5 reload block (jmp 261, blocks 3120 -> 3118).
    int on_tgt;
    // The Mac keeps the airdrop destination x (0x2e8), prev_best (0x264)
    // and policy (r15) separate from tile_owner (0x2ac) and no_moves (0x2f4).
    // The Windows image shares [ebp-0x60] between the drop x, prev_best
    // and tile_owner, and [ebp-0xb8] between policy and no_moves.
    int region, dist, triad, k, keep_count, own_ground, og_b, plan, m, n;
    int resource_index, base_tile;
    // The faction mask dies before the transport scans. Their landing, coast
    // and port indices share its stack slot (-0x68). Source reuse is inferred.
    int home_base, tile_owner, home_dist, mask_or_region, hint_or_count, radius_index, owner, at_sea;
    int best_id, near_dist, region_plan, stay, damage;
    int zoc_owner, assault, alt, retreat, proto_id;
    int state_4000, defend, no_moves_or_policy, ray_dir, zoc_moved, coast_goal, keep_wp;
    int coast_y[64];
    int coast_x[64];
    int air_result;
    int rad;
    int cand;
    // The garrison need is its own variable: it shares frame slot -0x48 with
    // the early ring counters only through VC6's slot packing. As one variable
    // with them it stays live from the first counter to 0x574c61 (the
    // 0x571579 skip leaves it unwritten) and costs a 52nd slot (frame 0x2c8,
    // image 0x2c4). The other short-lived roles of that slot are separate
    // variables for the same reason; keep_count stays for the two ring scans
    // whose reduced index the image keeps there.
    int garrison;
    int best_site, mode;
    // Short-lived roles the image packs into the slots of j, k, own_ground,
    // tile_owner and mask_or_region are separate variables: one variable per slot
    // makes those founders heavy, so VC6 packs the loop temporaries elsewhere
    // (MATCHING_GUIDE 3.3, last-fit by reference count). Splitting these seven
    // moved best_score, i, j's ray role and the ray x/y to the image's slots.
    int ray_y, target_region, ray_x;
    int site_scan;
    int sea_unit, fights;
    int origin_x;
    int origin_y;
    int raw_value;
    int best_fights;
    int empath_recon;
    int terraform_order;
    // The frame places each of these pairs in adjacent words. Grouping
    // them is inferred, since the original local types are unavailable.
    struct { int base_id, score; } search;
    struct { int hostile_or_ocean, best_dir; } move_choice;
    struct { int remote_own, near_base; } nearby;

    // ---- chunk 0: 0x56b5b0-0x56d265 ----
    move_choice.best_dir = -1;
    move_choice.hostile_or_ocean = 0;
    keep_wp = 0;
    defend = 0;
    stay = 0;
    coast_goal = 0;
    no_moves_or_policy = 0;
    if (veh_id < 0) {
        // Hint mode: the caller passes -(veh_id + 1); the image expands ABS(veh_id + 1).
        veh_id = ABS(veh_id + 1);
        hint_or_count = 1;
    } else {
        hint_or_count = 0;
    }
    if (!IsMultiplayerNet || Vehs[veh_id].faction_id != ConsoleGlobal.faction_id_) {
        nearby.remote_own = 0;
    } else {
        nearby.remote_own = 1;
    }
    do_all_non_input();
    if (!Vehs[veh_id].faction_id && !nearby.remote_own) {
        return alien_move(veh_id);
    }
    proto_id = Vehs[veh_id].proto_id;
    faction_id = Vehs[veh_id].faction_id;
    x = Vehs[veh_id].x;
    y = Vehs[veh_id].y;
    plan = VehPrototypes[Vehs[veh_id].proto_id].plan;
    triad = Chassis[VehPrototypes[Vehs[veh_id].proto_id].chassis_id].triad;
    alt = alt_at(x, y);
    at_sea = is_ocean(x, y);
    region = region_at(x, y);
    assault = (Vehs[veh_id].state & (VSTATE_MARAUDER | VSTATE_TARGET_ASSIGNED)) == VSTATE_TARGET_ASSIGNED;
    retreat = (Vehs[veh_id].state & (VSTATE_MARAUDER | VSTATE_TARGET_ASSIGNED)) == (VSTATE_MARAUDER | VSTATE_TARGET_ASSIGNED);
    empath_recon = plan == PLAN_RECONNAISANCE && has_abil(Vehs[veh_id].proto_id, ABL_EMPATHIC);
    region_plan = PlayersData[faction_id].region_base_plan[region];
    {
        const int dmg = Vehs[veh_id].dmg_incurred;
        if (dmg >= proto_power(veh_id) / 2) {
            damage = 4;
        } else if (dmg > proto_power(veh_id) / 3) {
            damage = 3;
        } else if (dmg > VehPrototypes[Vehs[veh_id].proto_id].reactor_id * 2) {
            damage = 2;
        } else {
            damage = dmg != 0;
        }
    }
    if (planet_buster(veh_id)) {
        damage = 0;
    }
    if (proto_id == BSC_BATTLE_OGRE_MK1 || proto_id == BSC_BATTLE_OGRE_MK2 || proto_id == BSC_BATTLE_OGRE_MK3) {
        damage = 0;
    }
    zoc_moved = zoc_move(x, y, faction_id);
    zoc_owner = zoc_veh(x, y, faction_id);
    nearby.near_base = base_find(x, y, -1, triad == TRIAD_LAND ? region : -1, -1, -1);
    near_dist = BaseFindDist;
    home_base = base_find(x, y, faction_id, triad == TRIAD_LAND ? region : -1, -1, -1);
    home_dist = BaseFindDist;
    tile_owner = whose_territory(faction_id, x, y, NULL, 0);
    own_ground = tile_owner == faction_id;
    state_4000 = Vehs[veh_id].state & VSTATE_EXPLORE;
    if (hint_or_count) {
        goto weigh_land_move_directly;
    }
    if ((Vehs[veh_id].flags & (VFLAG_LURKER | VFLAG_INVISIBLE))
        && !(GameDataStateStorage.fields_.lock_masks_.human_mask_ & (1 << faction_id))) {
        veh_skip(veh_id);
        return 0;
    }
    if (!veh_moves(veh_id)) {
        no_moves_or_policy = 1;
        goto consider_sea_orders;
    }
    if (Vehs[veh_id].order >= 4 && Vehs[veh_id].order < 24) {
        if (!zoc_owner
            || (zoc_owner > 1
                && (!(GameDataStateStorage.fields_.lock_masks_.human_mask_ & (1 << faction_id))
                    || !has_treaty(faction_id, zoc_owner - 1, DTREATY_VENDETTA)))) {
            goto finish_orders;
        }
        if ((Vehs[veh_id].state & VSTATE_AUTOMATED)
            && (Vehs[veh_id].order_auto_type == ORDERA_TERRA_FARM_SOLAR_ROAD || Vehs[veh_id].order_auto_type == ORDERA_TERRA_FARM_MINE_ROAD)) {
            // Its own copy of the clear: it keeps the vehicle offset in edi as the image's
            // 0x56C2D1 does, apart from the copy at 0x56C9BF (image 0x56BA5A -> 0x56C2D1).
            Vehs[veh_id].order = ORDER_NONE;
            Vehs[veh_id].state &= ~VSTATE_AUTOMATED;
            return 0;
        }
        for (i = 0; i < 8; i++) {
            tx = xrange(x + VehMoveDeltaX[i]);
            ty = y + VehMoveDeltaY[i];
            if (on_map(tx, ty)
                && (triad == TRIAD_AIR || is_ocean(tx, ty) == (triad == TRIAD_SEA))) {
                owner = anything_at(tx, ty);
                if ((owner < 0 || owner == faction_id
                     || has_treaty(faction_id, owner, DTREATY_PACT))
                    && !zoc_veh(tx, ty, faction_id)
                    && (!zoc_moved || !zoc_move(tx, ty, faction_id))) {
                    move_choice.best_dir = i;
                    goto apply_best_dir;
                }
            }
        }
        if (Vehs[veh_id].state & VSTATE_AUTOMATED) {
            // Mac: the clear is written out here (cross-jumped into the farm and mine
            // terraformer's copy past its reload, image 0x56BBC5 -> 0x56C9C2).
            Vehs[veh_id].order = ORDER_NONE;
            Vehs[veh_id].state &= ~VSTATE_AUTOMATED;
            return 0;
        }
    }
    j = faction_id;
    if (zoc_owner > 1 && assault
        && has_treaty(faction_id, zoc_owner - 1, DTREATY_VENDETTA)) {
        assault = 0;
        Vehs[veh_id].state &= ~VSTATE_TARGET_ASSIGNED;
        if (x == PlayersData[j].x_target && y == PlayersData[j].y_target) {
            PlayersData[faction_id].x_target = -1;
            retreat = 1;
            for (other_id = veh_top(veh_id); other_id >= 0;
                 other_id = veh_down(other_id)) {
                if (other_id == veh_id || (Vehs[other_id].state & VSTATE_TARGET_ASSIGNED)) {
                    Vehs[other_id].state |= VSTATE_MARAUDER | VSTATE_TARGET_ASSIGNED;
                }
            }
        }
    }
    // 0x56BD52/0x56BD57: nested, the reload blocks of the failing edges are
    // laid out in the image's order (moves/human edges first).
    if (retreat) {
        if (Vehs[veh_id].moves_expended >= Rules.move_rate_roads && !zoc_owner
            && !(GameDataStateStorage.fields_.lock_masks_.human_mask_ & (1 << faction_id))
            && stack_check(veh_id, STACK_DEFENDERS, -1, -1, -1)) {
            veh_skip(veh_id);
            goto finish_orders;
        }
    }
    if (assault && Vehs[veh_id].x == PlayersData[j].x_target
        && Vehs[veh_id].y == PlayersData[j].y_target) {
        defend = 1;
        stay = 1;
        goto choose_tactical_move;
    }
    // Vehs[veh_id].state, not a copy: L_578de9 reuses this test's `state & 0x1000200` (eax, 0x578E14) and the
    // state word (edx), so the patrol compare takes cl/bl (0x56BDC3).
    if ((Vehs[veh_id].state & (VSTATE_AUTOMATED | VSTATE_PATROL)) == (VSTATE_AUTOMATED | VSTATE_PATROL)
        || ((Vehs[veh_id].state & 0x2000200) == 0x2000200
            && Vehs[veh_id].patrol_current_point < Vehs[veh_id].waypoint_count)) {
        // Entered with (state & 0x1000200) == 0x1000200, or a patrol route
        // ((state & 0x2000200) == 0x2000200 and current point < count).
        // The image keeps the state word read at the jump site in a register.
        if (Vehs[veh_id].order != ORDER_MOVE_TO) {
            if ((Vehs[veh_id].state & 0x2000200) == 0x2000200
                && Vehs[veh_id].patrol_current_point < Vehs[veh_id].waypoint_count
                && (Vehs[veh_id].state & (VSTATE_AUTOMATED | VSTATE_PATROL)) != (VSTATE_AUTOMATED | VSTATE_PATROL)) {
                Vehs[veh_id].order = ORDER_MOVE_TO;
                // BUG(original): index w + 1 reaches waypoint_x[4] (== waypoint_y[0])
                // and past waypoint_y[3].
                for (w = 0; w < Vehs[veh_id].waypoint_count; w++) {
                    Vehs[veh_id].waypoint_x[w] = Vehs[veh_id].waypoint_x[w + 1];
                    Vehs[veh_id].waypoint_y[w] = Vehs[veh_id].waypoint_y[w + 1];
                }
                if (!--Vehs[veh_id].waypoint_count)
                    Vehs[veh_id].state &= 0xFDFEFDFF;
            } else {
                tx = Vehs[veh_id].waypoint_x[0];
                ty = Vehs[veh_id].waypoint_y[0];
                for (w = 0; w < Vehs[veh_id].waypoint_count; w++) {
                    Vehs[veh_id].waypoint_x[w] = Vehs[veh_id].waypoint_x[w + 1];
                    Vehs[veh_id].waypoint_y[w] = Vehs[veh_id].waypoint_y[w + 1];
                }
                // BUG(original): stores at slot waypoint_count, not count - 1.
                Vehs[veh_id].waypoint_x[Vehs[veh_id].waypoint_count] = (short)tx;
                Vehs[veh_id].waypoint_y[Vehs[veh_id].waypoint_count] = (short)ty;
                Vehs[veh_id].state &= ~VSTATE_HAS_FACING;
                if (Vehs[veh_id].waypoint_x[0] == tx && Vehs[veh_id].waypoint_y[0] == ty
                    && Vehs[veh_id].waypoint_count == 1) {
                    Vehs[veh_id].order = ORDER_NONE;
                    Vehs[veh_id].state &= 0xFEFFFDFF;
                } else {
                    Vehs[veh_id].order = ORDER_MOVE_TO;
                }
            }
        }
        goto finish_orders;
    }
    mask_or_region = 1 << faction_id;
    if (!(GameDataStateStorage.fields_.lock_masks_.human_mask_ & mask_or_region)
        && (Vehs[veh_id].flags & 0x800)) {
        if (has_tech(Terraforming[TERRA_MAGTUBE].prerequisite_tech[0], faction_id)) {
            Vehs[veh_id].order_auto_type = ORDERA_TERRA_AUTO_MAGTUBE;
        }
        goto check_road_route;
    }
    if ((Vehs[veh_id].state & VSTATE_AUTOMATED) && plan == PLAN_TERRAFORMING) {
        if (Vehs[veh_id].order_auto_type == ORDERA_TERRA_AUTOIMPROVE_BASE) {
            search.base_id = Vehs[veh_id].home_base_id;
            if (search.base_id < 0) {
                search.base_id = home_base;
            }
            if (search.base_id >= 0) {
                goto consider_terraforming;
            }
            Vehs[veh_id].state &= ~VSTATE_AUTOMATED;
            veh_skip(veh_id);
            return 0;
        }
        if (Vehs[veh_id].order_auto_type == ORDERA_TERRA_FARM_SOLAR_ROAD || Vehs[veh_id].order_auto_type == ORDERA_TERRA_FARM_MINE_ROAD) {
            // Automatic farm/mine terraformer (order_auto_type 4 or 5).
            if (alt_at(x, y) >= ALT_OCEAN_SHELF
                && !(map_loc(x, y)->bit & BIT_MONOLITH)
                && base_who(x, y) < 0) {
                if ((map_loc(x, y)->bit & BIT_FUNGUS) && alt_at(x, y) >= ALT_OCEAN_SHELF) {
                    if (has_tech(Terraforming[TERRA_REMOVE_FUNGUS].prerequisite_tech[at_sea], faction_id)) {
                        Vehs[veh_id].order = ORDER_REMOVE_FUNGUS;
                        goto finish_orders;
                    }
                } else if (!at_sea && !(map_loc(x, y)->bit & BIT_FARM)
                           && rocky_at(x, y) < ROCKINESS_ROCKY
                           && (climate_at(x, y) < 2 || sunny(temp_at(x, y), alt) > 1)
                           && has_tech(Terraforming[TERRA_FARM].prerequisite_tech[at_sea], faction_id)) {
                    Vehs[veh_id].order = ORDER_FARM;
                    goto finish_orders;
                }
                if (!(map_loc(x, y)->bit & BIT_FUNGUS)
                    || alt_at(x, y) < ALT_OCEAN_SHELF
                    || has_tech(Rules.tech_improve_fungus_sqr, faction_id)) {
                    if (Vehs[veh_id].order_auto_type == ORDERA_TERRA_FARM_SOLAR_ROAD && !(map_loc(x, y)->bit & BIT_SOLAR_TIDAL)
                        && energy_yield(faction_id, -1, x, y, 1)
                        && has_tech(Terraforming[TERRA_SOLAR_TIDAL].prerequisite_tech[at_sea], faction_id)) {
                        Vehs[veh_id].order = ORDER_SOLAR_COLLECTOR;
                        goto finish_orders;
                    }
                    if (Vehs[veh_id].order_auto_type == ORDERA_TERRA_FARM_MINE_ROAD && !(map_loc(x, y)->bit & BIT_MINE)
                        && has_tech(Terraforming[TERRA_MINE].prerequisite_tech[at_sea], faction_id)) {
                        Vehs[veh_id].order = ORDER_MINE;
                        goto finish_orders;
                    }
                }
                if (!(map_loc(x, y)->bit & BIT_ROAD) && !at_sea
                    && (!(map_loc(x, y)->bit & BIT_FUNGUS)
                        || alt_at(x, y) < ALT_OCEAN_SHELF
                        || has_tech(Rules.tech_build_roads_fungus, faction_id))
                    && has_tech(Terraforming[TERRA_ROAD].prerequisite_tech[0], faction_id)) {
                    Vehs[veh_id].order = ORDER_ROAD;
                    goto finish_orders;
                }
                if (!at_sea && !(map_loc(x, y)->bit & BIT_FARM)
                    && rocky_at(x, y) < ROCKINESS_ROCKY
                    && has_tech(Terraforming[TERRA_FARM].prerequisite_tech[0], faction_id)) {
                    Vehs[veh_id].order = ORDER_FARM;
                    goto finish_orders;
                }
            }
            Vehs[veh_id].order = ORDER_NONE;
            Vehs[veh_id].state &= ~VSTATE_AUTOMATED;
            return 0;
        }
        if (Vehs[veh_id].order_auto_type == ORDERA_TERRA_AUTO_ROAD || Vehs[veh_id].order_auto_type == ORDERA_TERRA_AUTO_MAGTUBE) {
            if (Vehs[veh_id].order_auto_type == ORDERA_TERRA_AUTO_MAGTUBE) {
                if (!has_tech(Terraforming[TERRA_MAGTUBE].prerequisite_tech[0], faction_id)) {
                    Vehs[veh_id].order_auto_type = ORDERA_TERRA_AUTO_ROAD;
                }
            }
check_road_route:
            if (Vehs[veh_id].order == ORDER_ROAD_TO || Vehs[veh_id].order == ORDER_MAGTUBE_TO) {
                w = base_at(Vehs[veh_id].waypoint_x[0], Vehs[veh_id].waypoint_y[0]);
                if (w >= 0 && Bases[w].faction_id_current == faction_id) {
                    goto finish_orders;
                }
                Vehs[veh_id].order = ORDER_NONE;
            }
            // 0x56c35d: nearest reachable base for an auto road/magtube builder.
            best_score = 9999;
            if (Vehs[veh_id].order_auto_type == ORDERA_TERRA_AUTO_MAGTUBE) {
                j = ORDER_MAGTUBE_TO;
            } else {
                j = ORDER_ROAD_TO;
            }
            best_id = -1;
            for (search.base_id = 0; search.base_id < GameDataStateStorage.fields_.base_current_count_; search.base_id++) {
                if (Bases[search.base_id].faction_id_current == faction_id
                    || (has_treaty(faction_id, Bases[search.base_id].faction_id_current, DTREATY_PACT)
                        && (near_dist || Bases[nearby.near_base].faction_id_current == faction_id))) {
                    if (region_at(Bases[search.base_id].x, Bases[search.base_id].y) == region) {
                        coord = Bases[search.base_id].x;
                        int destination_y = Bases[search.base_id].y;
                        int px = x;
                        int py = y;
                        i = 0;
                        m = 1;
                        dist = 0;
                        do {
                            move_choice.best_dir = Paths.find(px, py, coord, destination_y, 0, -1,
                                (has_tech(Rules.tech_build_roads_fungus, faction_id)
                                 || has_tech(Terraforming[TERRA_REMOVE_FUNGUS].prerequisite_tech[0], faction_id))
                                ? 0 : 4, -1);
                            if (move_choice.best_dir < 0) {
                                break;
                            }
                            // wrap_map_x, not the in-place wrap: each arm makes a new
                            // value (0x56C4B9 `lea esi,[edx+eax]`, 0x56C4C2 `sub eax,edx;
                            // mov esi,eax`). An in-place spelling (H14) rotated
                            // the registers here and moved garrison_home_base's block after the
                            // airdrop code (+49 rows).
                            ax = px + VehMoveDeltaX[move_choice.best_dir];
                            px = wrap_map_x(ax);
                            py += VehMoveDeltaY[move_choice.best_dir];
                            dist++;
                            if (px == coord && py == destination_y) {
                                break;
                            }
                            if (base_who(px, py) < 0
                                && (!(map_loc(px, py)->bit & BIT_ROAD)
                                    || (!(map_loc(px, py)->bit & BIT_MAGTUBE)
                                        && Vehs[veh_id].order_auto_type == ORDERA_TERRA_AUTO_MAGTUBE))) {
                                m = 0;
                            }
                            if (++i > 100) {
                                break;
                            }
                        } while (m);
                        if (!m) {
                            if (Bases[search.base_id].faction_id_current != faction_id) {
                                dist *= 2;
                            }
                            w = whose_territory(faction_id, px, py, NULL, 0);
                            if (w >= 0 && w != faction_id
                                && !has_treaty(faction_id, w, DTREATY_PACT)) {
                                dist += RoadForeignPenalty;
                            }
                            if (zoc_sea(px, py, faction_id)) {
                                dist += RoadSeaZocPenalty;
                            }
                            if (dist < best_score) {
                                best_score = dist;
                                best_id = search.base_id;
                            }
                        }
                    }
                }
            }
            if (best_id >= 0) {
                Vehs[veh_id].move_to_ai_type = 0x52;
                Vehs[veh_id].order = (signed char)j;
                Vehs[veh_id].waypoint_x[0] = Bases[best_id].x;
                Vehs[veh_id].waypoint_y[0] = Bases[best_id].y;
                goto finish_orders;
            }
            if (!(GameDataStateStorage.fields_.lock_masks_.human_mask_ & mask_or_region)
                && (Vehs[veh_id].flags & 0x800)) {
                goto consider_empty_base;
            }
            Vehs[veh_id].order = ORDER_NONE;
            Vehs[veh_id].state &= ~VSTATE_AUTOMATED;
            veh_skip(veh_id);
            if (faction_id == ConsoleGlobal.faction_id_) {
                ConsoleGlobal.focus(x, y, faction_id);
                if (Vehs[veh_id].order_auto_type == ORDERA_TERRA_AUTO_ROAD) {
                    X_pop("AUTOROADSDONE", NULL);
                } else {
                    X_pop("AUTOTUBESDONE", NULL);
                }
            }
            return 0; // image: jne 0x5791ff, the function's shared `return 0` tail
        }
        if (Vehs[veh_id].order_auto_type == ORDERA_TERRA_AUTO_FUNGUS_REM
            || (has_abil(Vehs[veh_id].proto_id, ABL_FUNGICIDAL) && !Vehs[veh_id].order_auto_type
                && (GameDataStateStorage.fields_.game_more_preferences_ & MPREF_AUTO_FORMER_REMOVE_FUNGUS))) {
            // 0x56bf5f: the order_auto_type 6 / ability 0x2000 path.
            if (has_tech(Terraforming[TERRA_REMOVE_FUNGUS].prerequisite_tech[triad == TRIAD_SEA], faction_id)
                || has_abil(Vehs[veh_id].proto_id, ABL_FUNGICIDAL)
                || Vehs[veh_id].order_auto_type != ORDERA_TERRA_AUTO_FUNGUS_REM) {
                if (Vehs[veh_id].order == ORDER_MOVE_TO) {
                    goto finish_orders;
                }
                if ((map_loc(x, y)->bit & BIT_FUNGUS) && alt_at(x, y) >= ALT_OCEAN_SHELF) {
                    Vehs[veh_id].order = ORDER_REMOVE_FUNGUS;
                    goto finish_orders;
                }
                if (triad == TRIAD_SEA && !is_ocean(x, y)) {
                    goto choose_tactical_move;
                }
                best_score = 99999;
                // The image keeps the ring at -0x48, the base index at -0x24 and
                // the former automation flag used later at -0x30.
                {
                    for (int ring = 2; ring <= (Vehs[veh_id].order_auto_type == ORDERA_TERRA_AUTO_FUNGUS_REM ? 6 : 3)
                        && Vehs[veh_id].order != ORDER_MOVE_TO; ring++) {
                        for (search.base_id = 0;
                            search.base_id < GameDataStateStorage.fields_.base_current_count_; search.base_id++) {
                            if (Bases[search.base_id].faction_id_current == faction_id
                                // Two guarded tests, not a ?: value: the image tests
                                // base_on_sea's result and the region compare each with its
                                // own jump (0x0056C085, 0x0056C0B8), no sete join.
                                && (triad != TRIAD_SEA || base_on_sea(search.base_id, region))
                                && (triad == TRIAD_SEA
                                    || region_at(Bases[search.base_id].x, Bases[search.base_id].y) == region)) {
                                if (ring == 2) {
                                    i = 1;
                                } else {
                                    i = RadiusRange[ring - 1];
                                }
                                for (; i < RadiusRange[ring]; i++) {
                                    tx = wrap_map_x(Bases[search.base_id].x + RadiusOffsetX[i]);
                                    ty = Bases[search.base_id].y + RadiusOffsetY[i];
                                    if (on_map(tx, ty) && region_at(tx, ty) == region
                                        && (map_loc(tx, ty)->bit & BIT_FUNGUS)
                                        && alt_at(tx, ty) >= ALT_OCEAN_SHELF) {
                                        owner = anything_at(tx, ty);  // Occupying faction, if any.
                                        // BUG(original): `dist` is tested before this scan ever
                                        // writes it (uninitialised on the first hit).
                                        if (owner >= 0 && (owner != faction_id || dist != 0)) {
                                            continue;
                                        }
                                        dist = vector_dist(x, y, tx, ty);
                                        if (!zoc_move(tx, ty, faction_id) && dist < best_score) {
                                            best_score = dist;
                                            go_to(veh_id, 0x66, tx, ty);
                                        }
                                    }
                                }
                            }
                        }
                    }
                }
                if (Vehs[veh_id].order == ORDER_MOVE_TO) {
                    goto finish_orders;
                }
                if (Vehs[veh_id].order_auto_type != ORDERA_TERRA_AUTO_FUNGUS_REM) {
                    goto consider_empty_base;
                }
            }
            Vehs[veh_id].order = ORDER_NONE;
            Vehs[veh_id].state &= ~VSTATE_AUTOMATED;
            return 0;
        }
        if (Vehs[veh_id].order_auto_type == ORDERA_TERRA_AUTOMATIC_SENSOR) {
            if (good_sensor(faction_id, x, y)) {
                Vehs[veh_id].order = ORDER_SENSOR_ARRAY;
                goto finish_orders;
            } else {
                tx = x;
                ty = y;
                if (Paths.sensors(faction_id, &tx, &ty)) {
                    Vehs[veh_id].order = ORDER_NONE;
                    Vehs[veh_id].state &= ~VSTATE_AUTOMATED;
                    return 0;
                }
                if (tx == x && ty == y) {
                    Vehs[veh_id].order = ORDER_SENSOR_ARRAY;
                    goto finish_orders;
                }
                go_to(veh_id, 0x73, tx, ty);
                return 0;
            }


        }
    }
consider_empty_base:
    if (near_dist == 1 && Bases[nearby.near_base].faction_id_current != faction_id
        && triad != TRIAD_AIR
        && get_proto_offense_rating(Vehs[veh_id].proto_id)
        && veh_who(Bases[nearby.near_base].x, Bases[nearby.near_base].y) < 0
        && !has_treaty(faction_id, Bases[nearby.near_base].faction_id_current, DTREATY_PACT | DTREATY_TREATY | DTREATY_TRUCE)
        && (triad == TRIAD_SEA) == is_ocean(Bases[nearby.near_base].x, Bases[nearby.near_base].y)
        && plan <= PLAN_TERRAFORMING) {
        move_choice.hostile_or_ocean = 1;
        damage = 0;
        Vehs[veh_id].order = ORDER_NONE;
    }
    if (nearby.near_base != home_base) {
        if (has_treaty(faction_id, Bases[nearby.near_base].faction_id_current, DTREATY_TREATY)
            && !at_sea
            && !has_treaty(faction_id, Bases[nearby.near_base].faction_id_current, DTREATY_PACT)
            && Vehs[veh_id].order != ORDER_MOVE_TO
            && whose_territory(faction_id, x, y, NULL, 0) == Bases[nearby.near_base].faction_id_current
            && friction_level(faction_id, (j = Bases[nearby.near_base].faction_id_current)) < 10
            && !has_treaty(faction_id, j, 0xC00)
            && ((Vehs[veh_id].faction_id == Bases[nearby.near_base].faction_id_current
                 && (Vehs[veh_id].flags & (VFLAG_LURKER | VFLAG_INVISIBLE)) != (VFLAG_LURKER | VFLAG_INVISIBLE))
                || (Vehs[veh_id].visibility & (1 << Bases[nearby.near_base].faction_id_current)))) {
            if (home_base >= 0
                && region == region_at(Bases[home_base].x, coord = Bases[home_base].y)) {
                go_to(veh_id, 0x77, Bases[home_base].x, coord);
                goto choose_tactical_move;
            }
            if (!Chassis[VehPrototypes[Vehs[veh_id].proto_id].chassis_id].triad) {
                for (i = 0; i < 8; i++) {
                    tx = xrange(x + VehMoveDeltaX[i]);
                    ty = y + VehMoveDeltaY[i];
                    if (on_map(tx, ty) && is_ocean(tx, ty)) {
                        other_id = stack_fix(veh_at(tx, ty));
                        if (other_id >= 0 && Vehs[other_id].faction_id == faction_id
                            && stack_check(other_id, STACK_FREE_BERTHS, -1, -1, -1) > 0) {
                            // image: jg 0x56feee, a shared `best_dir = esi; goto 578b26` tail
                            move_choice.best_dir = i;
                            goto apply_best_dir;
                        }
                    }
                }
            }
        }
    }
    if ((Vehs[veh_id].state & VSTATE_AUTOMATED) && Vehs[veh_id].order_auto_type == ORDERA_ON_ALERT
        && triad != TRIAD_AIR) {
        stay = 1;
        goto choose_tactical_move;
    }
    if (Vehs[veh_id].move_to_ai_type == 0x46) {
        if (Vehs[veh_id].order != ORDER_MOVE_TO) {
            Vehs[veh_id].move_to_ai_type = 0x2D;
        }
        if ((Vehs[veh_id].state & VSTATE_MONOLITH_UPGRADED) && plan == PLAN_DEFENSIVE) {
            Vehs[veh_id].move_to_ai_type = 0x2D;
            if (Vehs[veh_id].home_base_id >= 0) {
                search.base_id = Vehs[veh_id].home_base_id;
                if (x != Bases[search.base_id].x || y != Bases[search.base_id].y) {
                    if (region_at(Bases[search.base_id].x, Bases[search.base_id].y) == region) {
                        go_to(veh_id, 0x46, Bases[search.base_id].x, Bases[search.base_id].y);
                        goto choose_tactical_move;
                    }
                } else {
                    Bases[search.base_id].state &= ~0x4000000;
                }
            }
check_tile_owner:
            owner = tile_owner;
            if ((mask_or_region & GameDataStateStorage.fields_.lock_masks_.human_mask_)
                || owner == faction_id || owner <= 0
                || !has_treaty(faction_id, owner, DTREATY_COMMLINK)
                || (get_proto_offense_rating(Vehs[veh_id].proto_id) <= 2
                    && plan != PLAN_DEFENSIVE)
                || plan == PLAN_RECONNAISANCE) {
                goto retreat_if_damaged;
            }
            if (has_treaty(faction_id, owner, DTREATY_VENDETTA | DTREATY_WANT_REVENGE
                           | DTREATY_SHALL_BETRAY | DTREATY_UNK_800 | DTREATY_ATROCITY_VICTIM)
                || !has_treaty(faction_id, owner, DTREATY_PACT | DTREATY_TREATY)
                || PlayersData[owner].integrity_blemishes > 2) {
                goto retreat_if_damaged;
            }
            owner = tile_owner; // stored a second time in the image (0x56ce84)
            if (Vehs[veh_id].order == ORDER_MOVE_TO) {
                int wt = whose_territory(faction_id, Vehs[veh_id].waypoint_x[0],
                                         Vehs[veh_id].waypoint_y[0], NULL, 0);
                if (wt != faction_id && wt != owner && wt > 0 && plan <= PLAN_COMBAT && !triad
                    && (PlayersData[owner].ranking < PlayersData[faction_id].ranking
                        || PlayersData[wt].mil_strength_1
                           > (has_treaty(faction_id, owner, DTREATY_PACT) ? 2 : 3)
                             * PlayersData[owner].mil_strength_1 / 2)
                    && has_treaty(faction_id, wt, DTREATY_VENDETTA)
                    && has_treaty(owner, wt, DTREATY_VENDETTA)) {
                    action_give(veh_id, owner);
                    return 1;
                }
            }
            goto offer_unit_to_ally;

        }
    }
    if (plan == PLAN_ALIEN_ARTIFACT) {
        if (!(Vehs[veh_id].flags & VFLAG_IS_OBJECTIVE)) {
            if (!home_dist) {
                if (nearby.remote_own) {
                    veh_skip(veh_id);
                    synch_veh(veh_id);
                    return 1;
                }
                if ((has_fac(FAC_NETWORK_NODE, home_base, 0) && !(Bases[home_base].state & BSTATE_ARTIFACT_LINKED))
                     || base_project(SP_UNIVERSAL_TRANSLATOR) == home_base) {
                    if (study_artifact(veh_id)) {
                        return 1;
                    }
                }
            }
            if (!(mask_or_region & GameDataStateStorage.fields_.lock_masks_.human_mask_)
                && !home_dist
                && Bases[home_base].queue_production_id[0] <= -0x46
                && Bases[home_base].minerals_accumulated >= 100) {
                Bases[home_base].minerals_accumulated
                    += VehPrototypes[Vehs[veh_id].proto_id].cost * 10 / 2;
                Bases[home_base].minerals_accumulated_2 = Bases[home_base].minerals_accumulated;
                Bases[home_base].production_id_last = Bases[home_base].queue_production_id[0];
                kill(veh_id);
                return 1;
            }
        }
        best_score = 9999;
        best_id = -1;
        for (search.base_id = 0; search.base_id < GameDataStateStorage.fields_.base_current_count_; search.base_id++) {
            if (Bases[search.base_id].faction_id_current == faction_id
                && region_at(Bases[search.base_id].x, coord = Bases[search.base_id].y) == region) {
                search.score = vector_dist(x, y, Bases[search.base_id].x, coord);
                if (base_project(SP_UNIVERSAL_TRANSLATOR) != search.base_id
                    && (Bases[search.base_id].queue_production_id[0] >= -0x46
                        || Bases[search.base_id].minerals_accumulated < 100
                        || (GameDataStateStorage.fields_.lock_masks_.human_mask_
                            & mask_or_region))) {
                    if (!has_fac(FAC_NETWORK_NODE, search.base_id, 0)) {
                        search.score += MissingNodePenalty;
                    }
                    // Mac: `score += 2000` per arm; the image calls stack_check
                    // before it tests the base square (named result).
                    if (Bases[search.base_id].state & BSTATE_ARTIFACT_LINKED) {
                        search.score += NodeInUsePenalty;
                    } else {
                        int stack_count
                            = stack_check(veh_at(Bases[search.base_id].x, Bases[search.base_id].y), STACK_PLAN, PLAN_ALIEN_ARTIFACT, -1, -1);
                        if (stack_count > (x == Bases[search.base_id].x && y == Bases[search.base_id].y)) {
                            search.score += NodeInUsePenalty;
                        }
                    }
                }
                if (search.score < best_score) {
                    best_score = search.score;
                    best_id = search.base_id;
                }
            }
        }
        if (best_id >= 0) {
            go_to(veh_id, 0x74, Bases[best_id].x, Bases[best_id].y);
            goto finish_orders;
        }
        goto choose_tactical_move;
    }
    // ---- chunk 1: 0x56d265-0x56ee44 ----
    if (plan == PLAN_SUPPLY_CONVOY) {
        // Plan 10 (terraformer-style economic unit): feed it into a base that is
        // building a secret project, else look for a site to work.
        if (!(GameDataStateStorage.fields_.lock_masks_.human_mask_ & mask_or_region)) {
            best_score = 9999;
            best_id = -1;  // Index of the closest project base.
            for (search.base_id = 0; search.base_id < GameDataStateStorage.fields_.base_current_count_; search.base_id++) {
                if (Bases[search.base_id].faction_id_current != faction_id) continue;
                coord = Bases[search.base_id].y;
                ax = Bases[search.base_id].x;
                if (region_at(ax, Bases[search.base_id].y) == region) {
                    int d = cursor_dist(x, y, ax, coord);
                    if (Bases[search.base_id].queue_production_id[0] <= -70 && d < best_score) {
                        best_score = d;
                        best_id = search.base_id;
                        if (!d) {
                            Bases[search.base_id].minerals_accumulated += veh_cost(Vehs[veh_id].proto_id, -1, NULL) * 10;
                            Bases[search.base_id].minerals_accumulated_2 = Bases[search.base_id].minerals_accumulated;
                            Bases[search.base_id].production_id_last = Bases[search.base_id].queue_production_id[0];
                            kill(veh_id);
                            return 1;
                        }
                    }
                }
            }
            if (best_id >= 0) {
                go_to(veh_id, 0x56, Bases[best_id].x, Bases[best_id].y);
                goto choose_tactical_move;
            }
        }
        if (Vehs[veh_id].order == ORDER_CONVOY) {
            // One flag tested after the switch (jump-threaded into each case): the
            // image materialises case 1 as a value (0x56D458 not/shr 4/and 1/test)
            // and shares one add_goal block. Case 2 tests the subtraction twice
            // (0x56D42A lea eax,[edx-2]; test; jl; jne), which `alt > 2` does not give.
            int ok = 0;
            switch (Vehs[veh_id].order_auto_type) {
            case RSC_NUTRIENTS:
                ok = !(map_loc(x, y)->bit & BIT_FARM) && rocky_at(x, y) < ROCKINESS_ROCKY;
                break;
            case RSC_MINERALS:
                ok = !(map_loc(x, y)->bit & BIT_MINE);
                break;
            case RSC_ENERGY:
                ok = !(map_loc(x, y)->bit & BIT_SOLAR_TIDAL) && sunny(temp_at(x, y), alt);
                break;
            }
            if (ok) {
                add_goal(faction_id, AI_GOAL_TERRAFORM_LAND, 1, x, y, -1);
            }
            goto finish_orders;
        }
        if (Vehs[veh_id].order == ORDER_MOVE_TO)
            goto choose_tactical_move;
        best_score = 0;
        for (resource_index = 0; resource_index < 289; resource_index++) {
            tx = xrange(x + RadiusOffsetX[resource_index]);
            ty = y + RadiusOffsetY[resource_index];
            if (on_map(tx, ty) && region_at(tx, ty) == region) {
                int convoy_is_sea_unit = triad == TRIAD_SEA;
                if (triad != TRIAD_AIR && is_ocean(tx, ty) != convoy_is_sea_unit)
                    continue;
                if (!can_convoy(tx, ty))
                    continue;
                if (!bonus_at(tx, ty, 0) && rocky_at(tx, ty) < ROCKINESS_ROCKY
                    && alt_at(tx, ty) < ALT_3_LEVELS_ABOVE_SEA)
                    continue;
                if (whose_territory(faction_id, tx, ty, NULL, 0) != faction_id)
                    continue;
                base_find(tx, ty, faction_id);
                if (BaseFindDist <= 2)
                    continue;
                int site_free = 1;
                for (other_id = 0; other_id < GameDataStateStorage.fields_.vehicle_current_count_; other_id++) {
                    if ((Vehs[other_id].faction_id == faction_id
                        && VehPrototypes[Vehs[other_id].proto_id].plan == PLAN_SUPPLY_CONVOY
                        && other_id != veh_id) != 0) {
                        if (Vehs[other_id].x == tx && Vehs[other_id].y == ty && Vehs[other_id].order == ORDER_CONVOY) {
                            site_free = 0;
                            break;
                        }
                        // BUG(original): compares this unit's own waypoint, not other_id's.
                        if (Vehs[other_id].order == ORDER_MOVE_TO && Vehs[veh_id].waypoint_x[0] == tx
                            && Vehs[veh_id].waypoint_y[0] == ty) {
                            site_free = 0;
                            break;
                        }
                    }
                }
                if (site_free) {
                    int d = cursor_dist(x, y, tx, ty);
                    int yield = 1;
                    best_id = 0;  // Resource index for the automatic order.
                    for (k = 0; k < 3; k++) {
                        int v = resource_yield(k, faction_id, Vehs[veh_id].home_base_id, tx, ty) * 2;
                        if (k == 1)
                            v++;
                        if (v >= yield) {
                            yield = v;
                            best_id = k;
                        }
                    }
                    search.score = (yield << YieldScoreShift) - d;
                    if (search.score > best_score) {
                        best_score = search.score;
                        go_to(veh_id, 0x76, tx, ty);
                        if (!resource_index) {
                            Vehs[veh_id].order = ORDER_CONVOY;
                            Vehs[veh_id].order_auto_type = (unsigned char)best_id;
                            goto finish_orders;
                        }
                    }
                }
            }
        }
        goto choose_tactical_move;
    }
    goto check_tile_owner;

offer_unit_to_ally:
    // Unit stands in owner's territory (continuation of the chunk 0 test).
    if (PlayersData[owner].region_base_plan[region] == PLAN_DEFENSIVE && plan <= PLAN_DEFENSIVE
        && has_treaty(faction_id, owner, DTREATY_PACT)) {
        action_give(veh_id, owner);
        return 1;
    }
    if (!PlayersData[faction_id].region_total_bases[region]
        && PlayersData[owner].region_total_bases[region]
        && !triad
        && ((PlayersData[owner].region_base_plan[region] == PLAN_DEFENSIVE
             && (has_treaty(faction_id, owner, DTREATY_PACT)
                 || PlayersData[owner].ranking < 7))
            || (PlayersData[owner].region_base_plan[region] != PLAN_COLONIZATION
                && has_treaty(faction_id, owner, DTREATY_PACT)))) {
        action_give(veh_id, owner);
        return 1;
    }

retreat_if_damaged:
    // Damaged unit: try to heal / retreat.
    if (damage && (!retreat || damage > 3)) {
        if (!near_dist || (triad == 2 && (map_loc(x, y)->bit & BIT_AIRBASE))) {
            if ((!(Vehs[veh_id].state & VSTATE_ATTACKED_IN_FIELD) && !(Bases[nearby.near_base].state & 0x200000))
                || (damage >= 4 && veh_moves(veh_id) <= Rules.move_rate_roads)) {
                Vehs[veh_id].move_to_ai_type = 0x64;
                stay = 1;
                defend = 1;
                goto weigh_land_move;
            }
        }
        if (has_project(SP_NANO_FACTORY, faction_id) && !move_choice.hostile_or_ocean && triad != 2
            && !Vehs[veh_id].moves_expended && (!zoc_moved || damage > 3)
            && !(Vehs[veh_id].state & VSTATE_ATTACKED_IN_FIELD)) {
            Vehs[veh_id].move_to_ai_type = 0x64;
            stay = 1;
            if (triad == 1)
                goto consider_sea_orders;
            goto choose_tactical_move;
        }
        if (home_dist == 1 && (damage >= 4 || !(Bases[home_base].state & 0x200000))) {
            go_to(veh_id, 0x64, Bases[home_base].x, Bases[home_base].y);
            goto finish_orders;
        }
        if ((near_dist <= (triad + 1) * (triad + 1) * damage * 2
             && !(Bases[nearby.near_base].state & 0x200000)
             && get_there(veh_id, Bases[nearby.near_base].x, Bases[nearby.near_base].y)
             && nearby.near_base == home_base)
            || has_treaty(faction_id, Bases[nearby.near_base].faction_id_current, DTREATY_PACT)) {
            go_to(veh_id, 0x64, Bases[nearby.near_base].x, Bases[nearby.near_base].y);
            if (triad == 1)
                goto consider_sea_orders;
            goto choose_tactical_move;
        }
        if (damage >= 3
            && get_proto_offense_rating(Vehs[veh_id].proto_id)
            && !move_choice.hostile_or_ocean && near_dist && !triad) {
            for (rad = 0; rad < 9; rad++) {
                tx = xrange(x + RadiusOffsetX[rad]);
                ty = y + RadiusOffsetY[rad];
                if (on_map(tx, ty) && !is_ocean(tx, ty)
                    && (map_loc(tx, ty)->bit & BIT_MONOLITH)
                    && (!ExpansionEnabled
                        || (Vehs[veh_id].proto_id != BSC_BATTLE_OGRE_MK1 && Vehs[veh_id].proto_id != BSC_BATTLE_OGRE_MK2
                            && Vehs[veh_id].proto_id != BSC_BATTLE_OGRE_MK3))) {
                    owner = anything_at(tx, ty);
                    if (owner < 0 || owner == faction_id
                        || has_treaty(faction_id, owner, DTREATY_PACT)) {
                        if (!rad) {
                            stay = 1;
                            Vehs[veh_id].move_to_ai_type = 0x64;
                            Vehs[veh_id].dmg_incurred = 0;
                            goto choose_tactical_move;
                        }
                        go_to(veh_id, 0x64, tx, ty);
                        goto choose_tactical_move;
                    }
                }
            }
        }
        if (damage >= 4 && !move_choice.hostile_or_ocean && near_dist && !Vehs[veh_id].moves_expended
            && !Chassis[VehPrototypes[Vehs[veh_id].proto_id].chassis_id].range
            && veh_moves(veh_id) == Rules.move_rate_roads && !zoc_moved
            && !(Vehs[veh_id].state & VSTATE_ATTACKED_IN_FIELD)
            && speed_proto(Vehs[veh_id].proto_id) > Rules.move_rate_roads
            && Vehs[veh_id].proto_id != BSC_BATTLE_OGRE_MK1 && Vehs[veh_id].proto_id != BSC_BATTLE_OGRE_MK2
            && Vehs[veh_id].proto_id != BSC_BATTLE_OGRE_MK3) {
            Vehs[veh_id].move_to_ai_type = 0x64;
            if (triad == 1) {
                stay = 1;
                goto consider_sea_orders;
            }
            goto drop_move_order;
        }
        if (damage >= 3 && !move_choice.hostile_or_ocean && !triad && near_dist
            && !veh_cargo(veh_id) && !(Vehs[veh_id].state & VSTATE_ATTACKED_IN_FIELD)) {
            for (i = 0; i < 8; i++) {
                tx = xrange(x + VehMoveDeltaX[i]);
                ty = y + VehMoveDeltaY[i];
                if (on_map(tx, ty) && is_ocean(tx, ty)) {
                    for (other_id = stack_fix(veh_at(tx, ty)); other_id >= 0;
                         other_id = veh_down(other_id)) {
                        if (Vehs[other_id].faction_id == faction_id
                            && VehPrototypes[Vehs[other_id].proto_id].plan == PLAN_NAVAL_TRANSPORT
                            && stack_check(other_id, STACK_FREE_BERTHS, -1, -1, -1) > 0) {
                            Vehs[veh_id].move_to_ai_type = 0x64;
                            move_choice.best_dir = i;
                            goto apply_best_dir;
                        }
                    }
                }
            }
        }
        if (damage > 2 && at_sea && !triad) {
            if (!near_dist) {
                Vehs[veh_id].move_to_ai_type = 0x64;
                goto drop_move_order;
            }
            {
                int healthy = 1;
                for (other_id = veh_top(veh_id); other_id >= 0;
                     other_id = veh_down(other_id)) {
                    if (VehPrototypes[Vehs[other_id].proto_id].plan == PLAN_NAVAL_TRANSPORT
                        && Vehs[other_id].dmg_incurred > proto_power(other_id) / 3)
                        healthy = 0;
                }
                if (healthy) {
                    Vehs[veh_id].move_to_ai_type = 0x64;
                    goto drop_move_order;
                }
            }
        }
        int base_owner;
        if (own_ground
            || !has_treaty(faction_id, (base_owner = Bases[nearby.near_base].faction_id_current), DTREATY_TREATY)
            || has_treaty(faction_id, base_owner, DTREATY_PACT)
            || reputation(base_owner, faction_id) >= 6) {
            if (!Vehs[veh_id].moves_expended && !zoc_owner
                && !Chassis[VehPrototypes[Vehs[veh_id].proto_id].chassis_id].triad
                && !(Vehs[veh_id].state & VSTATE_ATTACKED_IN_FIELD)
                && (damage > 1 || has_project(SP_NANO_FACTORY, faction_id))) {
                Vehs[veh_id].move_to_ai_type = 0x64;
                goto drop_move_order;
            }
        }
        if (damage >= 3 && triad) {
            action_home(veh_id, 2);
            if (Vehs[veh_id].order == ORDER_MOVE_TO) {
                Vehs[veh_id].move_to_ai_type = 0x64;
                if (triad == 1)
                    goto consider_sea_orders;
                goto choose_tactical_move;
            }
        }
        if (home_base >= 0 && ((Vehs[veh_id].state & VSTATE_ATTACKED_IN_FIELD) || zoc_owner) && damage >= 4
            && get_there(veh_id, Bases[home_base].x, Bases[home_base].y)) {
            go_to(veh_id, 0x64, Bases[home_base].x, Bases[home_base].y);
            if (triad == 1)
                goto consider_sea_orders;
            goto choose_tactical_move;
        }
    }

    // Plan 11 (probe team).
    if (plan == PLAN_INFO_WARFARE && nearby.remote_own) {
        Vehs[veh_id].order = ORDER_NONE;
        Vehs[veh_id].state &= ~VSTATE_AUTOMATED;
        synch_veh(veh_id);
        NetDaemonNet.await_synch();
        NetDaemonNet.unlock_veh();
        return 1;
    }
    if (plan == PLAN_INFO_WARFARE) {
        if (!state_4000) {
            sea_unit = triad == TRIAD_SEA;
            if (at_sea == sea_unit) {
                for (i = 0; i < 21; i++) {
                    tx = xrange(x + RadiusOffsetX[i]);
                    ty = y + RadiusOffsetY[i];
                    if (on_map(tx, ty)
                        && (triad == 2 || is_ocean(tx, ty) == sea_unit)
                        && region_at(tx, ty) == region
                        && (other_id = stack_fix(veh_at(tx, ty))) >= 0
                        && Vehs[other_id].faction_id != faction_id
                        && (stack_check(other_id, STACK_PLAN, PLAN_INFO_WARFARE, -1, -1)
                            || (base_who(tx, ty) < 0 && probe(veh_id, -1, other_id, 0)))) {
                        if ((!has_treaty(faction_id, Vehs[other_id].faction_id, DTREATY_PACT) || !has_treaty(faction_id, Vehs[other_id].faction_id, DTREATY_HAVE_SURRENDERED))
                            && (has_treaty(faction_id, Vehs[other_id].faction_id, DTREATY_VENDETTA | DTREATY_WANT_REVENGE)
                                || whose_territory(faction_id, tx, ty, NULL, 0) == faction_id)) {
                            go_to(veh_id, 0x50, tx, ty);
                            goto choose_tactical_move;
                        }
                    }
                }
                best_score = 99999;
                for (search.base_id = 0; search.base_id < GameDataStateStorage.fields_.base_current_count_; search.base_id++) {
                    if (region != region_at(Bases[search.base_id].x, Bases[search.base_id].y))
                        continue;
                    search.score = cursor_dist(x, y, Bases[search.base_id].x, Bases[search.base_id].y) * ProbeDistanceWeight;
                    if (Bases[search.base_id].faction_id_current != faction_id) {
                        if (has_project(SP_HUNTER_SEEKER_ALGO, Bases[search.base_id].faction_id_current))
                            continue;
                        if (Bases[search.base_id].state & BSTATE_RESEARCH_DATA_STOLEN) {
                            if (has_treaty(faction_id, Bases[search.base_id].faction_id_current, DTREATY_PACT | DTREATY_TREATY | DTREATY_TRUCE)) {
                                if (!has_treaty(faction_id, Bases[search.base_id].faction_id_current, DTREATY_WANT_REVENGE))
                                    continue;
                                if (PlayersData[faction_id].region_total_bases[region]
                                    && PlayersData[Bases[search.base_id].faction_id_current].region_force_rating[region]
                                       > PlayersData[faction_id].region_force_rating[region] / 2
                                         + PlayersData[faction_id].region_total_combat_vehs[region])
                                    continue;
                            }
                            search.score *= 2;
                        }
                        {
                            if (has_treaty(faction_id, Bases[search.base_id].faction_id_current, DTREATY_VENDETTA))
                                search.score /= 2;
                            if (has_treaty(faction_id, Bases[search.base_id].faction_id_current, DTREATY_PACT)) {
                                search.score *= 2;
                                if (PlayersData[Bases[search.base_id].faction_id_current].ranking < 6)
                                    continue;
                                if (has_treaty(faction_id, Bases[search.base_id].faction_id_current, 0x1000000))
                                    continue;
                            }
                            if (has_treaty(faction_id, Bases[search.base_id].faction_id_current, DTREATY_TREATY))
                                search.score *= 2;
                            if (has_treaty(faction_id, Bases[search.base_id].faction_id_current, DTREATY_PACT)
                                && has_treaty(faction_id, Bases[search.base_id].faction_id_current, DTREATY_HAVE_SURRENDERED))
                                continue;
                            if (has_treaty(faction_id, Bases[search.base_id].faction_id_current, DTREATY_PACT | DTREATY_TREATY | DTREATY_TRUCE) && !has_treaty(faction_id, Bases[search.base_id].faction_id_current, DTREATY_WANT_REVENGE)) {
                                if (PlayersData[faction_id].tech_ranking
                                    >= PlayersData[Bases[search.base_id].faction_id_current].tech_ranking)
                                    continue;
                                if (!at_climax(faction_id)
                                    && has_treaty(faction_id, Bases[search.base_id].faction_id_current, 0x1000000))
                                    continue;
                            }
                        }
                    } else {
                        base_find(Bases[search.base_id].x, Bases[search.base_id].y, -1, -1, faction_id, -1);
                        search.score += ((stack_check(veh_at(Bases[search.base_id].x, Bases[search.base_id].y), STACK_PLAN, PLAN_INFO_WARFARE, -1, -1)
                                  + (search.score != 0)) * 64 + BaseFindDist) * 64;
                    }
                    if (search.score < best_score) {
                        best_score = search.score;
                        go_to(veh_id, 0x70, Bases[search.base_id].x, Bases[search.base_id].y);
                    }
                }
                if (Vehs[veh_id].order == ORDER_MOVE_TO)
                    goto choose_tactical_move;
                kill(veh_id);
                return 1;
            }
        }
    }

    if (!triad) {
        // Drop-capable land unit.
        if (has_abil(Vehs[veh_id].proto_id, ABL_DROP_POD) && !Vehs[veh_id].moves_expended
            && get_proto_offense_rating(Vehs[veh_id].proto_id)
            && stack_check(veh_id, STACK_PLAN, PLAN_DEFENSIVE, -1, -1)
            && !(Vehs[veh_id].state & VSTATE_MADE_AIRDROP)
            && !(GameDataStateStorage.fields_.lock_masks_.human_mask_ & mask_or_region)
            && damage < 4) {
            // Mac twin order (maccalldiff): the airdrop search is the
            // then-arm and the whose_territory go_to the else-if; the
            // stay/defend test follows both at garrison_home_base.
            if (!near_dist || (map_loc(x, y)->bit & BIT_AIRBASE)) {
                dist = drop_range(faction_id);
                best_score = 99999;
                best_id = -1;
                for (search.base_id = 0; search.base_id < GameDataStateStorage.fields_.base_current_count_; search.base_id++) {
                    if (Bases[search.base_id].faction_id_current == faction_id) continue;
                    if (has_treaty(faction_id, Bases[search.base_id].faction_id_current, DTREATY_PACT)) continue;
                    if (!has_treaty(faction_id, Bases[search.base_id].faction_id_current, 0xC10)) continue;
                    if (has_fac(FAC_AEROSPACE_COMPLEX, search.base_id, 0)) continue;
                    if (has_project(SP_CLOUDBASE_ACADEMY, Bases[search.base_id].faction_id_current)) continue;
                    if (veh_who(Bases[search.base_id].x, Bases[search.base_id].y) >= 0) continue;
                    candidate_dist = cursor_dist(Bases[search.base_id].x, Bases[search.base_id].y, x, y);
                    if (candidate_dist <= dist) {
                        action_airdrop(veh_id, Bases[search.base_id].x, Bases[search.base_id].y, 3);
                        return 1;
                    }
                    if (candidate_dist < best_score) {
                        best_score = candidate_dist;
                        best_id = search.base_id;
                    }
                }
                if (best_id >= 0) {
                    search.base_id = best_id;
                    best_score = 99999;
                    for (m = 0; m < GameDataStateStorage.fields_.base_current_count_; m++) {
                        if (Bases[m].faction_id_current != faction_id
                            || cursor_dist(Bases[m].x, Bases[m].y, Bases[search.base_id].x, Bases[search.base_id].y) > dist) continue;
                        if (stack_check(veh_at(Bases[m].x, Bases[m].y), STACK_ABILITY, ABL_DROP_POD, -1, -1)) continue;
                        if (cursor_dist(Bases[m].x, Bases[m].y, x, y) <= dist) {
                            veh_skip(veh_id);
                            action_airdrop(veh_id, Bases[m].x, Bases[m].y, 3);
                            return 1;
                        }
                        if (region_at(Bases[m].x, Bases[m].y) == region) {
                            candidate_dist = cursor_dist(Bases[m].x, Bases[m].y, x, y);
                            if (candidate_dist < best_score) {
                                best_score = candidate_dist;
                                go_to(veh_id, 0x69, Bases[m].x, Bases[m].y);
                            }
                        }
                    }
                    goto garrison_home_base;
                } else {
                    Vehs[veh_id].order = ORDER_NONE;
                    if (PlayersData[faction_id].proto_id_active[proto_id] > 1) {
                        drop_x = drop_y = -1;
                        for (search.base_id = 0; search.base_id < GameDataStateStorage.fields_.base_current_count_; search.base_id++) {
                            owner = Bases[search.base_id].faction_id_current;
                            if (owner != faction_id
                                && !has_treaty(faction_id, owner, DTREATY_PACT)
                                && has_treaty(faction_id, owner, 0xC10)
                                && !has_fac(FAC_AEROSPACE_COMPLEX, search.base_id, 0)
                                && !has_project(SP_CLOUDBASE_ACADEMY, Bases[search.base_id].faction_id_current)) {
                                search.score = Bases[search.base_id].population_size;
                                if (PlayersData[owner].region_base_plan[region] == PLAN_NAVAL_TRANSPORT)
                                    search.score *= 3;
                                if (PlayersData[owner].region_base_plan[region] == PLAN_COLONIZATION)
                                    search.score *= 2;
                                if (!PlayersData[owner].region_base_plan[region])
                                    search.score /= 2;
                                other_id = stack_fix(veh_at(Bases[search.base_id].x, Bases[search.base_id].y));
                                if (!stack_check(other_id, STACK_PLAN, PLAN_AIR_SUPERIORITY, -1, -1)) {
                                    j = stack_check(other_id, STACK_DEFENDERS_OR_RECON, -1, -1, -1);
                                    for (k = 1; k < 25; k++) {
                                        tx = xrange(Bases[search.base_id].x + RadiusOffsetX[k]);
                                        ty = Bases[search.base_id].y + RadiusOffsetY[k];
                                        if (!on_map(tx, ty) || is_ocean(tx, ty)) continue;
                                        int d = cursor_dist(x, y, tx, ty);
                                        if (d <= dist) {
                                            int who = anything_at(tx, ty);
                                            if (who < 0 || who == faction_id) {
                                                cand = rnd(8, "ENEMYSTUFF") + search.score;
                                                if (who == faction_id)
                                                    cand = cand * 3 / 4;
                                                if (k < 9 && j > 1)
                                                    cand /= 2;
                                                if (bit_at(tx, ty) & 0x1608050)
                                                    cand *= 2;
                                                if (bit_at(tx, ty) & BIT_ROAD)
                                                    cand = cand * 4 / 3;
                                                for (i = 0; i < 8; i++) {
                                                    int x2 = xrange(tx + VehMoveDeltaX[i]);
                                                    int y2 = ty + VehMoveDeltaY[i];
                                                    if (on_map(x2, y2)) {
                                                        if (whose_territory(faction_id, x2, y2, NULL, 0) == faction_id)
                                                            cand = 0;
                                                        other_id = stack_fix(veh_at(x2, y2));
                                                        if (other_id >= 0) {
                                                            if (Vehs[other_id].faction_id == faction_id) {
                                                                if (has_abil(Vehs[other_id].proto_id, ABL_DROP_POD))
                                                                    cand += 32;
                                                            } else if (Vehs[other_id].faction_id == owner
                                                                       && VehPrototypes[Vehs[other_id].proto_id].plan <= PLAN_COMBAT) {
                                                                cand /= 2;
                                                            }
                                                        }
                                                    }
                                                }
                                                if (cand > best_score) {
                                                    best_score = cand;
                                                    drop_x = tx;
                                                    drop_y = ty;
                                                }
                                            }
                                        }
                                    }
                                }
                            }
                        }
                        if (on_map(drop_x, drop_y)) {
                            action_airdrop(veh_id, drop_x, drop_y, 3);
                            return 1;
                        }
                    }
                }
            } else if (whose_territory(faction_id, x, y, NULL, 0) == faction_id
                && Vehs[veh_id].order != ORDER_MOVE_TO && home_base >= 0)
                go_to(veh_id, 0x49, Bases[home_base].x, Bases[home_base].y);
        }
    }
garrison_home_base:
    if (!triad && !home_dist && region_plan != plan) {
        if (Bases[home_base].assembly_turns
            || (stack_check(veh_id, STACK_PLAN, PLAN_NAVAL_TRANSPORT, -1, -1) && plan != PLAN_TERRAFORMING
                && (plan != PLAN_COMBAT || region_plan > PLAN_DEFENSIVE))) {
            stay = 1;
            defend = 1;
            goto choose_tactical_move;
        }
    }

    if ((plan == PLAN_NAVAL_SUPERIORITY && (Vehs[veh_id].state & VSTATE_AUTOMATED) && Vehs[veh_id].order_auto_type == ORDERA_ON_ALERT)
        || triad == 2) {
        if (planet_buster(veh_id) && triad == 2) {
            move_choice.best_dir = enemy_planet_buster(veh_id);
            x = Vehs[veh_id].x;
            y = Vehs[veh_id].y;
            goto apply_best_dir;
        }
        air_result = air_power(veh_id, home_dist, zoc_moved, &x, &y);
        if (air_result == -5)
            return 1;
        if (air_result == -1) {
            if (Vehs[veh_id].x == Vehs[veh_id].waypoint_x[0] && Vehs[veh_id].y == Vehs[veh_id].waypoint_y[0]) {
                stay = 1;
                goto choose_tactical_move;
            }
            owner = anything_at(Vehs[veh_id].waypoint_x[0], Vehs[veh_id].waypoint_y[0]);
            // BUG(original): with nothing at the waypoint, owner == -1 still indexes the treaty row.
            if ((owner >= 0 && owner == faction_id)
                || has_treaty(faction_id, owner, DTREATY_PACT)) {
                goto finish_orders;
            }
            goto choose_tactical_move;
        } else if (air_result == -2) {
            if (Vehs[veh_id].x != Vehs[veh_id].waypoint_x[0]
                || Vehs[veh_id].y != Vehs[veh_id].waypoint_y[0]) {
                goto finish_orders;
            }
            stay = 1;
            goto choose_tactical_move;
        } else if (air_result == -4) {
            stay = 1;
            goto choose_tactical_move;
        } else if (air_result == -3) {
            if ((Vehs[veh_id].state & VSTATE_AUTOMATED) && Vehs[veh_id].order_auto_type == ORDERA_BOMBING_RUN) {
                Vehs[veh_id].order = ORDER_NONE;
                Vehs[veh_id].state &= ~VSTATE_AUTOMATED;
                return 0;
            }
        } else if (air_result >= 0) {
            move_choice.best_dir = air_result;
        }
        goto apply_best_dir;
    }

    if (state_4000) {
        goto scout_outward;
    }
    if (plan == PLAN_NAVAL_SUPERIORITY) {
        best_score = Vehs[veh_id].order == ORDER_MOVE_TO
            ? cursor_dist(x, y, Vehs[veh_id].waypoint_x[0], Vehs[veh_id].waypoint_y[0]) : 9999;
        // The radius bound is re-evaluated (veh_moves/range calls) every iteration.
        for (i = 0; i < RadiusRange[range(veh_moves(veh_id) / Rules.move_rate_roads, 1, 8)]; i++) {
            tx = xrange(x + RadiusOffsetX[i]);
            ty = y + RadiusOffsetY[i];
            if (on_map(tx, ty)
                && is_ocean(tx, ty)
                // Two guarded tests, not a ?: value (no sete join; see the
                // fungus scan above).
                && (home_dist || base_on_sea(home_base, region_at(tx, ty)))
                && (!home_dist || region_at(tx, ty) == region)
                && base_who(tx, ty) < 0) {
                for (other_id = stack_fix(veh_at(tx, ty)); other_id >= 0;
                     other_id = veh_down(other_id)) {
                    if (get_triad(other_id)
                        == TRIAD_SEA) {
                        break;
                    }
                }
                if (other_id < 0) {
                    continue;
                }
                dist = cursor_dist(x, y, tx, ty);
                if (Vehs[other_id].faction_id == faction_id) {
                    // Three statements: the last one's `continue` is a direct jg
                    // to the latch and the arm ends in a jmp (image 0x56F190).
                    if (VehPrototypes[Vehs[other_id].proto_id].plan != PLAN_NAVAL_TRANSPORT) {
                        continue;
                    }
                    if (veh_moves(other_id)) {
                        continue;
                    }
                    if (stack_check(other_id, STACK_PLAN, PLAN_NAVAL_SUPERIORITY, -1, -1)
                        > (Vehs[other_id].x == x && Vehs[other_id].y == y)) {
                        continue;
                    }
                } else if (!has_treaty(faction_id, Vehs[other_id].faction_id, DTREATY_VENDETTA)) {
                    continue;
                }
                if (dist < best_score) {
                    best_score = dist;
                    go_to(veh_id, 'n', tx, ty);
                }
            }
        }
        for (other_id = 0; other_id < GameDataStateStorage.fields_.vehicle_current_count_;
             other_id++) {
            if (Vehs[other_id].faction_id == faction_id
                || !has_treaty(faction_id, Vehs[other_id].faction_id, 0xC30)
                || !(mask_or_region & Vehs[other_id].visibility)
                || !is_ocean(Vehs[other_id].x, coord = Vehs[other_id].y)
                || base_who(Vehs[other_id].x, coord) >= 0) {
                continue;
            }
            dist = cursor_dist(x, y, Vehs[other_id].x, Vehs[other_id].y);
            if (VehPrototypes[Vehs[other_id].proto_id].plan != PLAN_NAVAL_TRANSPORT) {
                dist += dist;
            }
            if (stack_check(other_id, STACK_COUNT, -1, -1, -1) > 1) {
                dist /= 2;
            }
            // BUG(original): best_score is not lowered here, so every closer
            // target overrides the previous go_to.
            if (dist < best_score) {
                add_goal(faction_id, 6, 2, Vehs[other_id].x, Vehs[other_id].y, -1);
                go_to(veh_id, 'N', Vehs[other_id].x, Vehs[other_id].y);
            }
        }
    }

    // Artillery.
    if (can_arty(Vehs[veh_id].proto_id, 1)
        && (triad == TRIAD_SEA || !is_ocean(x, y) || !near_dist)
        && !move_choice.hostile_or_ocean) {
        best_score = 0;
        best_id = -1;
        for (i = 0; i < (home_dist ? 25 : 81); i++) {
            tx = xrange(x + RadiusOffsetX[i]);
            ty = y + RadiusOffsetY[i];
            if (!on_map(tx, ty)) {
                continue;
            }
            if (anything_at(tx, ty) < 0) {
                if (is_ocean(tx, ty)) {
                    continue;
                }
                {
                    int terr = whose_territory(faction_id, tx, ty, NULL, 0);
                    if (terr < 0 || terr == faction_id
                        || !has_treaty(faction_id, terr, DTREATY_VENDETTA)) {
                        continue;
                    }
                }
                {
                    // region_at first: bits then keeps edx, and the region byte takes
                    // ecx (0x56F513-0x56F51C; step2 solve: block ecx for bits over b872-b880).
                    target_region = region_at(tx, ty);
                    unsigned int bits = bit_at(tx, ty);
                    if (PlayersData[faction_id].region_total_bases[target_region]
                        && PlayersData[faction_id].region_base_plan[target_region] != PLAN_DEFENSIVE
                        && !triad && !(bits & BIT_SENSOR_ARRAY)) {
                        continue;
                    }
                    if (!(bits & (BIT_SENSOR_ARRAY | BIT_BASE_RADIUS))) {
                        continue;
                    }
                    if (!(bits & BIT_SENSOR_ARRAY) && triad == TRIAD_SEA
                        && Vehs[veh_id].order == ORDER_MOVE_TO) {
                        continue;
                    }
                    if (!(bits & (BombardableImprovements | BIT_ROAD))) {
                        continue;
                    }
                    int val = (bits & BIT_SENSOR_ARRAY) ? 32 : 2;
                    if (val > best_score) {
                        best_score = val;
                        best_id = i;
                    }
                }
            } else {
                other_id = stack_fix(veh_at(tx, ty));
                if (other_id < 0 || Vehs[other_id].faction_id == faction_id
                    || !has_treaty(faction_id, Vehs[other_id].faction_id, DTREATY_VENDETTA)) {
                    continue;
                }
                {
                    int val = (stack_check(other_id, STACK_PLAN, PLAN_NAVAL_SUPERIORITY, -1, -1)
                        + stack_check(other_id, STACK_ABILITY, ABL_ARTILLERY, -1, -1)) * 8;
                    if ((triad == TRIAD_SEA && is_ocean(tx, ty) && base_who(tx, ty) >= 0)
                        || (triad == TRIAD_SEA && is_ocean(tx, ty)
                            && veh_moves(veh_id) / Rules.move_rate_roads >= cursor_dist(x, y, tx, ty))) {
                        best_id = -1;
                        break;
                    }
                    if (triad == TRIAD_SEA && Vehs[veh_id].order == ORDER_MOVE_TO) {
                        continue;
                    }
                    if (!zoc_owner || i < 9) {
                        val += stack_check(other_id, STACK_OFFENSE, -1, -1, -1);
                    }
                    // slot -0x60 written with x here (spill, see above).
                    if (cursor_dist(x, y, tx, ty) > Rules.artillery_max_rng && val > 1) {
                        val = 1;
                    }
                    if (val > best_score) {
                        best_score = val;
                        best_id = i;
                    }
                }
            }
        }
        if (best_id >= 0) {
            tx = xrange(x + RadiusOffsetX[best_id]);
            ty = y + RadiusOffsetY[best_id];
            // slot -0x60 written with x here (spill, see above).
            if (cursor_dist(x, y, tx, ty) <= Rules.artillery_max_rng) {
                if (anything_at(tx, ty) < 0) {
                    if (nearby.remote_own) {
                        log_say("Auto sending DESTROY2 message", veh_id, tx, ty);
                        message_data(0x2413, veh_id, tx, ty, 0, 0);
                        NetDaemonNet.await_exec(1);
                        return 1;
                    }
                    log_say("Enemy doing ARTY destroy 1...", veh_id, tx, ty);
                    action_destroy(veh_id, 0, tx, ty);  // tail cross-jumped to 0x578d91
                    return 1;
                }
                if (best_id >= 9
                    || (triad == TRIAD_SEA && !is_ocean(tx, ty))) {
                    if (nearby.remote_own) {
                        log_say("Auto sending ARTY message", veh_id, faction_id, 0);
                        message_veh(0x2402, veh_id, best_id, 0);
                        NetDaemonNet.await_exec(1);  // tail cross-jumped to 0x578d67
                        return 1;
                    }
                    log_say("Enemy doing ARTY...", veh_id, best_id, 0);
                    battle_fight(veh_id, best_id, 1, 1, 0);
                    return 1;
                }
            }
            if (!home_dist && best_id >= 25 && (!retreat || region_plan)
                && anything_at(tx, ty) >= 0) {
                goto drop_move_order;
            }
        } else if (!home_dist && !retreat && region_plan
            && stack_check(veh_id, STACK_ARTILLERY, -1, -1, -1) <= 1
            && triad != TRIAD_SEA
            && ((map_loc(x, y)->bit & BIT_CANAL_COAST) || region_plan != PLAN_DEFENSIVE)) {
            goto drop_move_order;
        }

        // Base site selection (colony pods) / site bookkeeping.
    }
    del_site(faction_id, AI_GOAL_SCOUT, x, y, 0);
    if ((plan == PLAN_COLONIZATION || !triad) && !move_choice.hostile_or_ocean) {
        sea_unit = triad == TRIAD_SEA;
        if (at_sea != sea_unit) {
            goto seek_colony_site;
        }
        if (plan == PLAN_COLONIZATION) {
            del_site(faction_id, plan, x, y, 1);
        }
        search.base_id = 0;  // best site value so far
        if (plan == PLAN_COLONIZATION && Vehs[veh_id].order == ORDER_MOVE_TO
            && vector_dist(x, y, Vehs[veh_id].waypoint_x[0], Vehs[veh_id].waypoint_y[0]) > 2) {
            search.base_id = site_at(Vehs[veh_id].waypoint_x[0], Vehs[veh_id].waypoint_y[0], 0) - 1;
        }
        for (i = 0; i < 25; i++) {
            tx = xrange(x + RadiusOffsetX[i]);
            ty = y + RadiusOffsetY[i];
            if (!on_map(tx, ty)) {
                continue;
            }
            if (is_ocean(tx, ty) != sea_unit) {
                continue;
            }
            if ((map_loc(tx, ty)->bit & BIT_FUNGUS) && alt_at(tx, ty) >= ALT_OCEAN_SHELF) {
                continue;
            }
            if (rocky_at(tx, ty) > ROCKINESS_ROLLING && !is_ocean(tx, ty)) {
                continue;
            }
            if (region_at(tx, ty) != region) {
                continue;
            }
            if (map_loc(tx, ty)->bit & BIT_MONOLITH) {
                continue;
            }
            if (base_territory(faction_id, tx, ty) >= 0) {
                continue;
            }
            if (!triad) {
                if (!(PlayersData[faction_id].region_flags[region] & 0x80)
                    && !is_coast(tx, ty, 0)
                    && (Continents[region].open_terrain
                             - PlayersData[faction_id].region_good_tiles_in_radius[region]) < 20) {
                    continue;
                }
            }
            if (triad == TRIAD_SEA) {
                int site_clear = 1;
                for (n = 0; n < 81; n++) {
                    int nx = xrange(tx + RadiusOffsetX[n]);
                    int ny = ty + RadiusOffsetY[n];
                    if (on_map(nx, ny)) {
                        int b = base_at(nx, ny);
                        if (b >= 0 && Bases[b].faction_id_current != faction_id
                            && has_treaty(faction_id, Bases[b].faction_id_current, DTREATY_VENDETTA)
                            && (is_port(b, 0) || i < 21)) {
                            site_clear = 0;
                            break;
                        }
                        other_id = stack_fix(veh_at(nx, ny));
                        if (other_id >= 0 && Vehs[other_id].faction_id != faction_id
                            && has_treaty(faction_id, Vehs[other_id].faction_id, DTREATY_VENDETTA)
                            && stack_check(other_id, STACK_PLAN, PLAN_NAVAL_SUPERIORITY, -1, -1)) {
                            site_clear = 0;
                            break;
                        }
                    }
                }
                if (!site_clear) {
                    continue;
                }
            }
            {
                int site = site_at(tx, ty, 0);
                if (site <= search.base_id) {
                    continue;
                }
                base_find(tx, ty);  // for BaseFindDist
                if (site < (8 - BaseFindDist) * 2
                    && PlayersData[faction_id].region_total_bases[region]
                    && PlayersData[faction_id].current_num_bases >= 2) {
                    if (site < max(PlayersData[faction_id].region_best_site[region],
                                   region_plan != PLAN_COLONIZATION ? 4 : 1)
                        && (plan != PLAN_COLONIZATION || Vehs[veh_id].order == ORDER_MOVE_TO
                            || Continents[region].open_terrain
                                >= (PlayersData[faction_id].region_total_bases[region] + 1) * 6)) {
                        continue;
                    }
                }
                search.base_id = site;
                move_choice.best_dir = i;
            }
        }
        if (search.base_id && !move_choice.best_dir && plan == PLAN_COLONIZATION) {
            search.base_id += ++Vehs[veh_id].terraforming_turns;
        }
        if (!search.base_id || move_choice.best_dir < 0
            || (zoc_moved && !has_treaty(faction_id, zoc_moved - 1, DTREATY_PACT | DTREATY_TREATY | DTREATY_TRUCE))) {
            goto seek_colony_site;
        }
        if (plan == PLAN_COLONIZATION) {
            if (!move_choice.best_dir) {
                if (nearby.remote_own) {
                    log_say("Auto sending BUILD BASE message", veh_id, faction_id, 0);
                    message_base(0x2408, veh_id, EnemyBuildBaseMessageText, 0);
                    NetDaemonNet.await_exec(1);  // tail cross-jumped to 0x578d67
                    return 1;
                }
                action_build(veh_id, NULL);
                if (PlayersData[faction_id].current_num_bases == 1) {
                    for (int v = 0; v < GameDataStateStorage.fields_.vehicle_current_count_; v++) {
                        if (Vehs[v].faction_id == faction_id
                            && VehPrototypes[Vehs[v].proto_id].plan == PLAN_TERRAFORMING) {
                            go_to(v, 'C', x, y);
                        }
                    }
                }
                return 1;
            }
            Vehs[veh_id].move_to_ai_type = 'b';
            if (move_choice.best_dir < 9) {
                move_choice.best_dir--;  // radius index 1..8 -> direction 0..7
                // chunk 0 (0x56ccfc) jumps here with its direction in esi; the store
                // `mov [ebp-0x80], esi` at 0x56feee is the cross-jumped tail of its own
                // `best_dir = dir; goto apply_best_dir;` (see notes).
                goto apply_best_dir;
            }
            go_to(veh_id, 'b', xrange(x + RadiusOffsetX[move_choice.best_dir]), y + RadiusOffsetY[move_choice.best_dir]);
        } else if (move_choice.best_dir < 9) {
            tx = xrange(x + RadiusOffsetX[move_choice.best_dir]);
            ty = y + RadiusOffsetY[move_choice.best_dir];
            search.score = 2;
            if (search.base_id < 6) {
                search.score = 1;
            }
            if (near_dist >= 0) {
                dist = cursor_dist(tx, ty, Bases[nearby.near_base].x, Bases[nearby.near_base].y);
                if (dist <= 4) {
                    search.score = 1;
                }
                if (dist >= 6 && dist < 12 && search.base_id >= 10) {
                    search.score = 3;
                }
            }
            del_site(faction_id, AI_GOAL_COLONIZE, x, y, 2);
            add_site(faction_id, AI_GOAL_COLONIZE, search.score, tx, ty);
        }

    }
seek_colony_site:
    int neighbor_x, neighbor_y;
    // Sea colony pod: scan the whole map for the best sea site in this region.
    if (plan == PLAN_COLONIZATION && triad == TRIAD_SEA
        && Vehs[veh_id].order != ORDER_MOVE_TO && at_sea) {
        best_score = 0;
        for (ty = 0; ty < MapLatitudeBounds; ty++) {
            for (tx = ty & 1; tx < MapLongitudeBounds; tx += 2) {
                if (!on_map(tx, ty)) {
                    continue;
                }
                if (region_at(tx, ty) != region) {
                    continue;
                }
                if (anything_at(tx, ty) >= 0) {
                    continue;
                }
                if ((map_loc(tx, ty)->bit & BIT_FUNGUS)
                    && alt_at(tx, ty) >= ALT_OCEAN_SHELF) {
                    continue;
                }
                search.score = site_at(tx, ty, 0) * SiteValueWeight;
                search.score /= vector_dist(x, y, tx, ty) + 1;
                search.base_id = base_find(tx, ty);
                if (search.base_id >= 0 && Bases[search.base_id].faction_id_current != faction_id
                    && has_treaty(faction_id, Bases[search.base_id].faction_id_current, DTREATY_VENDETTA)) {
                    search.score /= 2;
                }
                if (search.score < best_score) {
                    continue;
                }
                // keep_count is strength-reduced by VC6: its slot holds 4*k (0..0x144).
                int site_clear = 1;
                for (keep_count = 0; keep_count < 81; keep_count++) {
                    neighbor_x = xrange(tx + RadiusOffsetX[keep_count]);
                    neighbor_y = ty + RadiusOffsetY[keep_count];
                    if (on_map(neighbor_x, neighbor_y) && is_ocean(neighbor_x, neighbor_y)) {
                        search.base_id = base_at(neighbor_x, neighbor_y);
                        // BUG(original)? these two tests read the other faction's
                        // row (PlayersData[owner].diplo_treaties[faction_id]).
                        if (search.base_id >= 0 && Bases[search.base_id].faction_id_current != faction_id
                            && has_treaty(Bases[search.base_id].faction_id_current, faction_id, DTREATY_VENDETTA)) {
                            site_clear = 0;
                            break;
                        }
                        other_id = stack_fix(veh_at(neighbor_x, neighbor_y));
                        if (other_id >= 0 && Vehs[other_id].faction_id != faction_id
                            && has_treaty(Vehs[other_id].faction_id, faction_id, DTREATY_VENDETTA)) {
                            site_clear = 0;
                            break;
                        }
                    }
                }
                if (site_clear) {
                    best_score = search.score;
                    go_to(veh_id, 'c', tx, ty);
                }
            }
        }
    }

    // Land colony pods and recon units: site census, then a whole-map scan.
    // 0x5702f7
    if ((plan == PLAN_COLONIZATION || plan == PLAN_RECONNAISANCE)
        && (Vehs[veh_id].order != ORDER_MOVE_TO || !near_dist) && !triad && !at_sea) {
        // All matching sites in the region (0x57037E..0x570AEC, [ebp-0x30]).
        j = 0;
        // Here site_scan counts useful sites. The Mac keeps this tally in r21 and the later garrison need at 0x294(r1).
        // Win32 reuses [ebp-0x48] for other values between the two scans.
        site_scan = 0;
        // VC6 turns this loop into a pointer walk with a 25..1 down-counter kept in
        // tile_owner's slot.
        for (k = 0; k < 25; k++) {
            if (PlayersData[faction_id].sites[k].type == plan
                && PlayersData[faction_id].sites[k].priority >= 1
                && region_at(PlayersData[faction_id].sites[k].x, PlayersData[faction_id].sites[k].y) == region) {
                j++;
                if (plan == PLAN_RECONNAISANCE) {
                    if (!goody_at(PlayersData[faction_id].sites[k].x,
                                 PlayersData[faction_id].sites[k].y)) {
                        continue;
                    }
                } else {
                    int threshold = min(8, PlayersData[faction_id].region_best_site[region]);
                    if (region_plan != PLAN_COLONIZATION && threshold < 4) {
                        threshold = 4;
                    }
                    if (site_at(PlayersData[faction_id].sites[k].x,
                                PlayersData[faction_id].sites[k].y, 0) < threshold) {
                        continue;
                    }
                }
                site_scan++;
            }
        }
        i = (Vehs[veh_id].order == ORDER_MOVE_TO);
        if (!j || !((GameDataStateStorage.fields_.turn_current_num_ + faction_id) & (3 + (site_scan ? 12 : 0)))
            || !near_dist) {
            best_score = 0;
            for (ty = 0; ty < MapLatitudeBounds; ty++) {
                for (tx = ty & 1; tx < MapLongitudeBounds; tx += 2) {
                    if (on_map(tx, ty)) {
                        if (region_at(tx, ty) != region) {
                            continue;
                        }
                        int site_owner = whose_territory(faction_id, tx, ty, NULL, 0);
                        if (!(region_plan != PLAN_COLONIZATION && site_owner != faction_id && site_owner >= 0)) {
                            if (base_territory(faction_id, tx, ty) < 0) {
                                if ((!j || !((GameDataStateStorage.fields_.turn_current_num_ + faction_id) & 15))
                                    && (is_known(tx, ty, faction_id)
                                        || (GameDataStateStorage.fields_.diff_level_current_ > DLVL_LIBRARIAN
                                            && !(mask_or_region & GameDataStateStorage.fields_.lock_masks_.human_mask_)))
                                    && goody_at(tx, ty)) {
                                    int b = base_find(tx, ty);
                                    if ((b >= 0 && Bases[b].faction_id_current == faction_id) || site_owner == faction_id) {
                                        add_site(faction_id, AI_GOAL_SCOUT, (BaseFindDist < 6) + 1, tx, ty);
                                    }
                                }
                                if (is_ocean(tx, ty)) {
                                    continue;
                                }
                                if ((map_loc(tx, ty)->bit & BIT_FUNGUS) && alt_at(tx, ty) >= ALT_OCEAN_SHELF) {
                                    continue;
                                }
                                if (map_loc(tx, ty)->bit & BIT_MONOLITH) {
                                    continue;
                                }
                                if (rocky_at(tx, ty) > ROCKINESS_ROLLING) {
                                    continue;
                                }
                                if ((site_owner == faction_id || site_owner < 0) && !is_known(tx, ty, faction_id)) {
                                    // Unexplored tile: rate how much unknown land/pods lie around it.
                                    search.score = 0;
                                    // keep_count is strength-reduced by VC6: its slot holds 4*k (0..0x54).
                                    for (keep_count = 0; keep_count < 21; keep_count++) {
                                        int nx = xrange(tx + RadiusOffsetX[keep_count]);
                                        int ny = ty + RadiusOffsetY[keep_count];
                                        if (on_map(nx, ny) && region_at(nx, ny) == region) {
                                            if (at_site(faction_id, AI_GOAL_SCOUT, nx, ny)) {
                                                search.score = 0;
                                                break;
                                            }
                                            if (is_known(nx, ny, faction_id)) {
                                                if ((GameDataStateStorage.fields_.diff_level_current_ > DLVL_LIBRARIAN
                                                     && !(mask_or_region
                                                          & GameDataStateStorage.fields_.lock_masks_.human_mask_))
                                                    || keep_count < 9) {
                                                    search.score |= 0x20;
                                                }
                                            } else {
                                                search.score++;
                                                if (goody_at(nx, ny)) {
                                                    search.score++;
                                                }
                                            }
                                        }
                                    }
                                    if (search.score >= 0x21) {
                                        add_site(faction_id, AI_GOAL_SCOUT, search.score >= 0x28 ? 3 : (search.score >= 0x23) + 1, tx, ty);
                                    }
                                }
                                if (region_plan != PLAN_COLONIZATION && site_owner != faction_id) {
                                    continue;
                                }
                                // keep_count's slot is written at 0x570758 with the byte offset
                                // faction_id*sizeof(PlayerData) + region*2 (VC6 CSE spill of the region_flags/region_good_tiles_in_radius
                                // element address, reused at 0x5708f7), not a source assignment.
                                if (!(!(PlayersData[faction_id].region_flags[region] & 0x80)
                                    && !is_coast(tx, ty, 0)
                                        && (Continents[region].open_terrain - PlayersData[faction_id].region_good_tiles_in_radius[region]) < 20)) {
                                    search.score = site_at(tx, ty, 0);
                                    if (search.score) {
                                        if (!(search.score < (8 - BaseFindDist) * 2
                                                    - (PlayersData[faction_id].region_total_bases[region] < 2 ? 2 : 0)
                                            && search.score < PlayersData[faction_id].region_best_site[region]
                                            && PlayersData[faction_id].region_total_bases[region]
                                                && PlayersData[faction_id].current_num_bases >= 2)) {
                                            // best_site: no better site in the surrounding ring.
                                            best_site = 1;
                                            // k is strength-reduced by VC6: its slot holds 4*k (0..0x60).
                                            for (k = 0; k < 24; k++) {
                                                int nx = xrange(tx + RadiusOffsetX[k + 1]);
                                                int ny = ty + RadiusOffsetY[k + 1];
                                                if (!on_map(nx, ny)) {
                                                    continue;
                                                }
                                                if (region_at(nx, ny) != region) {
                                                    continue;
                                                }
                                                if ((map_loc(nx, ny)->bit & BIT_FUNGUS) && alt_at(nx, ny) >= ALT_OCEAN_SHELF) {
                                                    continue;
                                                }
                                                if (map_loc(nx, ny)->bit & BIT_MONOLITH) {
                                                    continue;
                                                }
                                                if (rocky_at(nx, ny) > ROCKINESS_ROLLING) {
                                                    continue;
                                                }
                                                if (base_territory(faction_id, nx, ny) >= 0) {
                                                    continue;
                                                }
                                                if (bit_at(nx, ny) & BIT_BASE_RADIUS) {
                                                    continue;
                                                }
                                                {
                                                    int site = site_at(nx, ny, 0);
                                                    if (site < search.score || (site == search.score && !at_site(faction_id, AI_GOAL_COLONIZE, nx, ny))) {
                                                        continue;
                                                    }
                                                }
                                                if (!(PlayersData[faction_id].region_flags[region] & 0x80)
                                                    && !is_coast(nx, ny, 0)
                                                    && (Continents[region].open_terrain
                                                             - PlayersData[faction_id].region_good_tiles_in_radius[region]) < 20) {
                                                    continue;
                                                }
                                                if (region_plan == PLAN_COLONIZATION || whose_territory(faction_id, nx, ny, NULL, 0) == faction_id) {
                                                    best_site = 0;
                                                    break;
                                                }
                                            }
                                            {
                                                int s; // edi
                                                s = (search.score << 16) / (cursor_dist(x, y, tx, ty) + 1);
                                                if (best_site) {
                                                    if (s > best_score || is_known(tx, ty, faction_id) ||
                                                        (GameDataStateStorage.fields_.diff_level_current_ > DLVL_LIBRARIAN &&
                                                         !(mask_or_region & GameDataStateStorage.fields_.lock_masks_.human_mask_))) {
                                                        if (Paths.find(tx, ty, x, y, whose_territory(faction_id, tx, ty, NULL, 0),
                                                                       faction_id, 0x201, -1) >= 0) {
                                                            if (is_known(tx, ty, faction_id) ||
                                                                (GameDataStateStorage.fields_.diff_level_current_ > DLVL_LIBRARIAN &&
                                                                 !(mask_or_region & GameDataStateStorage.fields_.lock_masks_.human_mask_))) {
                                                                del_site(faction_id, AI_GOAL_COLONIZE, tx, ty, 2);
                                                                add_site(faction_id, AI_GOAL_COLONIZE, 2, tx, ty);
                                                                j++;
                                                            }
                                                            if (s > best_score) {
                                                                best_score = s;
                                                                if (!i && plan == PLAN_COLONIZATION) go_to(veh_id, 'c', tx, ty);
                                                            }
                                                        }
                                                    }
                                                }
                                            }
                                            // Rotated map scan loops opened in chunk 2 (x step 2, y step 1).
                                        }
                                    }
                                }
                            }
                        }
                    }
                }
            }
            if ((plan != PLAN_RECONNAISANCE && !i) != 0) {
                if (Vehs[veh_id].order == ORDER_MOVE_TO) {
                    if (!j) j++;
                    add_site(faction_id, AI_GOAL_SCOUT, 2, Vehs[veh_id].waypoint_x[0], Vehs[veh_id].waypoint_y[0]);
                    if (is_known(Vehs[veh_id].waypoint_x[0], Vehs[veh_id].waypoint_y[0], faction_id) ||
                        (GameDataStateStorage.fields_.diff_level_current_ > DLVL_LIBRARIAN &&
                         !(mask_or_region & GameDataStateStorage.fields_.lock_masks_.human_mask_))) {
                        // BUG(original): del_site uses the terminal scan coordinates tx/ty.
                        del_site(faction_id, AI_GOAL_COLONIZE, tx, ty, 2);
                        add_site(faction_id, AI_GOAL_COLONIZE, 3, Vehs[veh_id].waypoint_x[0], Vehs[veh_id].waypoint_y[0]);
                    } else {
                        Vehs[veh_id].order = ORDER_NONE;
                    }
                }
                if (!j) {
                    PlayersData[faction_id].region_good_tiles[region] += -10; // add word ptr ...,0xfff6
                    PlayersData[faction_id].region_flags[region] |= 9;
                    if (region_plan == PLAN_COLONIZATION) {
                        region_plan = PLAN_NAVAL_TRANSPORT;
                        PlayersData[faction_id].region_base_plan[region] = PLAN_NAVAL_TRANSPORT;
                    }
                }
            }
        }
        if (plan == PLAN_COLONIZATION && Vehs[veh_id].order != ORDER_MOVE_TO) {
            owner = whose_territory(faction_id, x, y, NULL, 0);
            if (owner >= 0 && owner != faction_id &&
                has_treaty(faction_id, owner, DTREATY_PACT | DTREATY_TREATY)) {
                search.base_id = base_find(x, y, faction_id, region, -1, -1);
                if (search.base_id >= 0) {
                    go_to(veh_id, 'k', Bases[search.base_id].x, Bases[search.base_id].y);
                    goto choose_tactical_move;
                }
            }
        }
    }
    // Mirrors and condensers have separate demolition tests. Roads are handled below.
    if (speed(veh_id, 0) <= Rules.move_rate_roads &&
        (map_loc(x, y)->bit & BIT_ECH_MIRROR) &&
        Chassis[VehPrototypes[Vehs[veh_id].proto_id].chassis_id].triad != TRIAD_AIR &&
        nearby.near_base >= 0) {
        tx = xrange(x + 6);
        search.base_id = base_find(tx, y);
        if (search.base_id >= 0 && BaseFindDist <= 2) {
            if (has_treaty(faction_id, Bases[search.base_id].faction_id_current, DTREATY_VENDETTA)) {
                if (nearby.remote_own) {
                    log_say("Auto sending DESTROY message", veh_id, BIT_ECH_MIRROR, 0);
                    message_data(0x2406, veh_id, BIT_ECH_MIRROR, 0, 0, 0);
                    NetDaemonNet.await_exec(1);
                    return 1;
                }
                action_destroy(veh_id, BIT_ECH_MIRROR, -1, -1);  // the image shares this call at 0x570DDF
                return 0;
            }
        } else {
            if (Bases[nearby.near_base].faction_id_current == faction_id && near_dist <= 2) {
                if (nearby.remote_own) {
                    log_say("Auto sending DESTROY message", veh_id, BIT_ECH_MIRROR, 0);
                    message_data(0x2406, veh_id, BIT_ECH_MIRROR, 0, 0, 0);
                    NetDaemonNet.await_exec(1);
                    return 1;
                }
                action_destroy(veh_id, BIT_ECH_MIRROR, -1, -1);
                return 0;
            }
        }
    }
    if (speed(veh_id, 0) <= Rules.move_rate_roads &&
        (map_loc(x, y)->bit & BIT_CONDENSER) &&
        Chassis[VehPrototypes[Vehs[veh_id].proto_id].chassis_id].triad != TRIAD_AIR &&
        nearby.near_base >= 0 && near_dist <= 2 &&
        Bases[nearby.near_base].faction_id_current != faction_id &&
        home_dist > 3 &&
        has_treaty(faction_id, Bases[nearby.near_base].faction_id_current, DTREATY_VENDETTA)) {
        if (nearby.remote_own) {
            log_say("Auto sending DESTROY message", veh_id, BIT_CONDENSER, 0);
            message_data(0x2406, veh_id, BIT_CONDENSER, 0, 0, 0);
            NetDaemonNet.await_exec(1);
            return 1;
        }
        action_destroy(veh_id, BIT_CONDENSER, -1, -1);
        return 0;
    }
    if ((speed(veh_id, 0) <= Rules.move_rate_roads && nearby.near_base >= 0 &&
        (GameDataStateStorage.fields_.lock_masks_.human_mask_ &
         (1 << Bases[nearby.near_base].faction_id_current)) &&
        has_treaty(faction_id, Bases[nearby.near_base].faction_id_current, DTREATY_VENDETTA) &&
        triad != TRIAD_AIR &&
        (is_ocean(x, y) == (triad == TRIAD_SEA)) &&
        get_proto_offense_rating(Vehs[veh_id].proto_id) &&
        !move_choice.hostile_or_ocean &&
        whose_territory(faction_id, x, y, NULL, 0) == Bases[nearby.near_base].faction_id_current &&
        ((map_loc(x, y)->bit & BombardableImprovements) ||
         ((map_loc(x, y)->bit & BIT_ROAD) && !PlayersData[faction_id].region_total_bases[region]))) != 0) {
        if (nearby.remote_own) {
            log_say("Auto sending DESTROY message", veh_id, 0, 0);
            message_data(0x2406, veh_id, 0, 0, 0, 0);
            NetDaemonNet.await_exec(1);
            return 1;
        }
        log_say("Enemy doing DESTROY", veh_id, x, y);
        action_destroy(veh_id, 0, -1, -1);
        goto finish_orders;
    }
    if (region_plan > PLAN_DEFENSIVE && !(PlayersData[faction_id].region_flags[region] & 0x2000) &&
        !zoc_owner && plan <= PLAN_RECONNAISANCE && !triad) {
        Vehs[veh_id].state |= 0x40000000;
    }
    // Look for a nearby supply pod.
    if (triad != 2 && plan != PLAN_COLONIZATION && plan != PLAN_TERRAFORMING
        && (home_dist || (Vehs[veh_id].state & 0x40000000)
            || (plan == PLAN_RECONNAISANCE && Vehs[veh_id].home_base_id != home_base && !zoc_owner)
            || (stack_check(veh_id, STACK_DEFENDERS_OR_RECON, -1, -1, -1)
                    > ((plan == PLAN_DEFENSIVE || plan == PLAN_RECONNAISANCE || plan == PLAN_COMBAT) ? 2 : (triad == 0))
                && !zoc_owner))
        && !move_choice.hostile_or_ocean
        && ((!Vehs[veh_id].order && plan != PLAN_NAVAL_TRANSPORT) || plan == PLAN_RECONNAISANCE
            || (Vehs[veh_id].state & 0x40000000)
            || (triad && (plan != PLAN_NAVAL_TRANSPORT || (Vehs[veh_id].state & 0x20000000))))
        && (plan != PLAN_NAVAL_SUPERIORITY || Vehs[veh_id].order != ORDER_MOVE_TO)
        && (GameDataStateStorage.fields_.turn_current_num_ < 100 || own_ground
            || home_dist <= 6 || Vehs[veh_id].order != ORDER_MOVE_TO
            || Vehs[veh_id].move_to_ai_type == 'X'
            || (Vehs[veh_id].state & 0x40000000) || plan == PLAN_RECONNAISANCE)) {
        m = 25;  // Exclusive radius-table limit.
        if (plan == PLAN_RECONNAISANCE || triad == 1) m = 49;
        if (plan == PLAN_NAVAL_TRANSPORT && (stack_check(veh_id, STACK_PLAN, PLAN_COLONIZATION, -1, -1) || damage > 1)) m = 9;
        if (GameDataStateStorage.fields_.turn_current_num_ >= (plan == PLAN_NAVAL_SUPERIORITY ? 400 : 100) &&
            Vehs[veh_id].order == ORDER_MOVE_TO && Vehs[veh_id].move_to_ai_type != 'X' && plan != PLAN_RECONNAISANCE) m = 9;
        for (i = 1; i < m; i++) {
            tx = xrange(x + RadiusOffsetX[i]);
            ty = y + RadiusOffsetY[i];
            if (on_map(tx, ty) && goody_at(tx, ty) &&
                (is_known(tx, ty, faction_id) ||
                 (GameDataStateStorage.fields_.diff_level_current_ > DLVL_LIBRARIAN &&
                  !(mask_or_region & GameDataStateStorage.fields_.lock_masks_.human_mask_))) &&
                (is_ocean(tx, ty) == (triad == 1)) &&
                region_at(tx, ty) == region) {
                // Image places this block at 0x571537 (after the OBLIT return).
                if (Vehs[veh_id].state & 0x40000000) {
                    PlayersData[faction_id].region_flags[region] |= 0x2000;
                }
                go_to(veh_id, 'G', tx, ty);
                goto choose_tactical_move;
            }
        }
    }
    move_choice.best_dir = -1;
weigh_land_move:
weigh_land_move_directly:
    mask_or_region = 1 << faction_id;
    if (!(GameDataStateStorage.fields_.lock_masks_.human_mask_ & mask_or_region) &&
        !home_dist && !hint_or_count && zoc_owner && !is_objective(home_base) &&
        (region_plan == PLAN_DEFENSIVE || PlayersData[faction_id].region_total_bases[region] == 1 ||
         (PlayersData[faction_id].flags & PFLAG_OBLIT_CAPTURED_BASES))) {
        owner = Bases[home_base].faction_id_former;
        if (stack_check(veh_id, STACK_COUNT, -1, -1, -1) <= (Bases[home_base].population_size + 1) / 2 &&
            stack_check(veh_id, STACK_DEFENDERS_OR_RECON, -1, -1, -1) < (Vehs[veh_id].dmg_incurred != 0) + 2 &&
            owner != faction_id &&
            (GameDataStateStorage.fields_.lock_masks_.human_mask_ & (1 << owner))) {
            if (has_treaty(faction_id, owner, DTREATY_WANT_REVENGE) &&
                !has_treaty(faction_id, owner, DTREATY_PACT | DTREATY_TREATY) &&
                (has_treaty(faction_id, owner, DTREATY_ATROCITY_VICTIM) ||
                 PlayersData[owner].integrity_blemishes > 5 ||
                 PlayersData[faction_id].diplo_betrayed[owner] > 3 - PlayersData[faction_id].ai_fight * 2)) {
                // The image keeps both texts, one after the other, and uses only the
                // second. How the original came to leave the first one unused is
                // inferred: two local texts reproduce every byte of the function.
                const char *ai_message = "Enemy doing OBLIT (ai)";
                const char *message = "Enemy doing OBLIT";
                log_say(message, veh_id, x, y);
                action_oblit(veh_id, home_base);
                return 1;
            }
        }
    }
    // Garrison/defence of the nearest base.
    if (near_dist || (home_dist && !damage) || state_4000) goto stop_if_hint_only;
    {
        int def;   // edi
        int avail; // esi
        garrison = garrison_check(nearby.near_base);
        def = defensive_check(nearby.near_base);
        j = stack_check(veh_id, STACK_STATE, VSTATE_UNK_10000000, VSTATE_UNK_10000000, -1);  // Garrison count.
        avail = range(stack_check(veh_id, STACK_PLAN, PLAN_DEFENSIVE, faction_id, -1), 0, def) + j;
        if (Vehs[veh_id].state & 0x10000000) {
            if (j <= max(1, garrison - def)) plan = PLAN_DEFENSIVE;
        }
        if (region_plan == PLAN_DEFENSIVE || region_plan == PLAN_COLONIZATION) {
            avail += stack_check(veh_id, STACK_PLAN, PLAN_COMBAT, faction_id, -1);
            if (plan == PLAN_COMBAT) plan = PLAN_DEFENSIVE;
        }
        if (!avail) avail = stack_check(veh_id, STACK_PLAN, PLAN_RECONNAISANCE, faction_id, -1);
        if (!assault) {
            if (!retreat) garrison += stack_check(veh_id, STACK_STATE, VSTATE_TARGET_ASSIGNED, VSTATE_TARGET_ASSIGNED, -1);
        }
        if (!zoc_veh(x, y, faction_id) && region_plan > PLAN_DEFENSIVE && !hint_or_count &&
            (plan == PLAN_RECONNAISANCE ||
             (plan <= PLAN_DEFENSIVE && PlayersData[faction_id].region_total_combat_vehs[region] < 2)) &&
            !(PlayersData[faction_id].region_flags[region] & 0x2000)) goto explore_radius;
        if (plan == PLAN_DEFENSIVE || plan == PLAN_RECONNAISANCE ||
            (plan == PLAN_COMBAT && (region_plan == PLAN_DEFENSIVE || region_plan == PLAN_COLONIZATION))) {
            if (avail < garrison) add_goal(faction_id, AI_GOAL_DEFEND, 2, x, y, -1);
            if ((avail > garrison && (plan != PLAN_DEFENSIVE || !j || avail > 2)) || assault || retreat) {
                if (avail > 1 && (!empath_recon || !zoc_owner)) goto stop_if_hint_only;
            }
            if (!home_dist && Vehs[veh_id].home_base_id >= 0 &&
                !(mask_or_region & GameDataStateStorage.fields_.lock_masks_.human_mask_)) {
                Vehs[veh_id].home_base_id = home_base;
            }
            Vehs[veh_id].order = ORDER_NONE;
            stay = 1;
            defend = (avail <= 1) + 1;
            if (hint_or_count) return 1;
            if (plan != PLAN_DEFENSIVE || region_plan <= PLAN_DEFENSIVE || avail < garrison ||
                (Bases[home_base].state & 0x4000000)) goto choose_tactical_move;
            // BUG(original)? region_total_combat_vehs is read from PlayersData[0].
            if (avail <= 1) {
                if (PlayersData[0].region_total_combat_vehs[region]) goto choose_tactical_move;
                if (PlayersData[faction_id].flags & PFLAG_TERRITORY_COMPLAINT) goto choose_tactical_move;
            }
            goto explore_radius;
        } else if (!stack_check(veh_id, STACK_PLAN, PLAN_DEFENSIVE, faction_id, -1)
                   && !stack_check(veh_id, STACK_PLAN, PLAN_RECONNAISANCE, faction_id, -1)
                   && stack_check(veh_id, STACK_PLAN, PLAN_COMBAT, faction_id, -1) <= (plan == PLAN_COMBAT)) {
            add_goal(faction_id, AI_GOAL_DEFEND,
                     stack_check(veh_id, range(Bases[nearby.near_base].population_size, 1, 3), -1, -1, -1),
                     x, y, -1);
            if (get_proto_offense_rating(Vehs[veh_id].proto_id) || zoc_sea(x, y, faction_id)) {
                defend = 1;
                stay = 1;
                if (hint_or_count) return 1;
                goto choose_tactical_move;
            }
        }
    }
stop_if_hint_only:
    if (hint_or_count) return 0;
explore_radius:
    if (Vehs[veh_id].order != ORDER_MOVE_TO && (empath_recon || plan == PLAN_DEFENSIVE)) {
        Vehs[veh_id].order = ORDER_NONE;
        // The hint flag is dead here. Its slot now holds the scaled ring index.
        for (radius_index = 0; radius_index < 289; radius_index++) {
            tx = xrange(x + RadiusOffsetX[radius_index]);
            ty = y + RadiusOffsetY[radius_index];
            if (on_map(tx, ty) && region_at(tx, ty) == region &&
                whose_territory(faction_id, tx, ty, NULL, 0) == faction_id) {
                dist = vector_dist(x, y, tx, ty);
                other_id = stack_fix(veh_at(tx, ty));
                if (other_id < 0 || Vehs[other_id].faction_id == faction_id) {
                    if (!(map_loc(tx, ty)->bit & BIT_MONOLITH) || (Vehs[veh_id].state & VSTATE_MONOLITH_UPGRADED) ||
                        !want_monolith(veh_id)) continue;
                    dist += MonolithDetourPenalty;
                } else {
                    if (!empath_recon) continue;
                    if (Vehs[other_id].faction_id) {
                        if (stack_check(other_id, STACK_COUNT, -1, -1, -1) > 1) continue;
                        if (!has_treaty(faction_id, Vehs[other_id].faction_id, DTREATY_VENDETTA)) continue;
                        if (Weapon[VehPrototypes[Vehs[other_id].proto_id].weapon_id].offense_rating >= 0) continue;
                    }
                    if (Chassis[VehPrototypes[Vehs[other_id].proto_id].chassis_id].triad) continue;
                }
                if (dist < 9999) {
                    int type; // ecx
                    dist = 9999;
                    type = 'F';
                    if (Vehs[veh_id].home_base_id >= 0) {
                        search.base_id = Vehs[veh_id].home_base_id;
                        if ((Bases[search.base_id].state & 0x4000000) &&
                            Vehs[veh_id].move_to_ai_type != 'F') type = 'y';
                    }
                    go_to(veh_id, type, tx, ty);
                }
            }
        }
        if (Vehs[veh_id].order == ORDER_MOVE_TO) {
            stay = 0;
            defend = 0;
            goto choose_tactical_move;
        }
        if (defend) goto choose_tactical_move;
        if (empath_recon) {
            for (search.base_id = 0; search.base_id < GameDataStateStorage.fields_.base_current_count_; search.base_id++) {
                if (Bases[search.base_id].faction_id_current == faction_id &&
                    region_at(Bases[search.base_id].x, Bases[search.base_id].y) == region) {
                    dist = vector_dist(x, y, Bases[search.base_id].x, Bases[search.base_id].y);
                    if (search.base_id != Vehs[veh_id].home_base_id) dist += AwayFromHomePenalty;
                    if (stack_check(veh_at(Bases[search.base_id].x, Bases[search.base_id].y), STACK_CATEGORY, 0x13, faction_id, -1)) {
                        dist *= 2;
                    }
                    if (dist < 9999) {
                        dist = 9999;
                        go_to(veh_id, 'f', Bases[search.base_id].x, Bases[search.base_id].y);
                    }
                }
            }
        }
    }
    // Psi gate to another region's base.
    if (plan != region_plan && region_plan > PLAN_DEFENSIVE && !home_dist &&
        has_fac(FAC_PSI_GATE, home_base, 0) && !(Bases[home_base].state & BSTATE_PSI_GATE_USED)) {
        for (search.base_id = 0; search.base_id < GameDataStateStorage.fields_.base_current_count_; search.base_id++) {
            // BUG(original): the second has_fac tests home_base, not base_id.
            if (Bases[search.base_id].faction_id_current == faction_id &&
                has_fac(FAC_PSI_GATE, home_base, 0) &&
                !(Bases[search.base_id].state & BSTATE_PSI_GATE_USED)) {
                int r; // ebx
                r = region_at(Bases[search.base_id].x, Bases[search.base_id].y);
                const unsigned char *plans = PlayersData[faction_id].region_base_plan;
                if (r != region &&
                    (plans[r] == plan ||
                     (plan <= PLAN_DEFENSIVE && plans[r] <= 2))) {
                    // Mac if/else; the image places both exits out of line
                    // at 0x5721de/0x5721fa.
                    if (nearby.remote_own) {
                        if (!NetDaemonNet.add_lock(0, Bases[search.base_id].x, Bases[search.base_id].y)) {
                            message_veh(0x2410, veh_id, search.base_id, 0);
                            NetDaemonNet.await_exec(1);
                            return 1;
                        }
                    } else {
                        log_say("Enemy doing GATE", veh_id, search.base_id, 0);
                        action_gate(veh_id, search.base_id);
                        return 1;
                    }
                }
            }
        }
    }
    if (!assault && !retreat &&
        x == PlayersData[faction_id].x_target && y == PlayersData[faction_id].y_target &&
        (VehPrototypes[Vehs[veh_id].proto_id].plan == PLAN_OFFENSIVE ||
         VehPrototypes[Vehs[veh_id].proto_id].plan == PLAN_COMBAT) &&
        !Chassis[VehPrototypes[Vehs[veh_id].proto_id].chassis_id].triad &&
        !has_abil(Vehs[veh_id].proto_id, ABL_DROP_POD)) {
        Vehs[veh_id].state |= VSTATE_TARGET_ASSIGNED;
    }
    // Siege staging next to an enemy base we are moving onto.
    if (plan <= PLAN_COMBAT || retreat) {
        if (Vehs[veh_id].order == ORDER_MOVE_TO) {
            // [ebp-0x4c] (own_ground) is only a spill slot for abs() across x_dist here.
            if (cursor_dist(x, y, Vehs[veh_id].waypoint_x[0], Vehs[veh_id].waypoint_y[0]) == 2) {
                search.base_id = base_at(Vehs[veh_id].waypoint_x[0], Vehs[veh_id].waypoint_y[0]);
                if (search.base_id >= 0) {
                    // 0x571faf/0x571fc2 store base_id*0x134 into hint's slot and
                    // faction_id*0x833 into j's slot: compiler CSE temps, not source.
                    if (has_treaty(faction_id, Bases[search.base_id].faction_id_current, DTREATY_VENDETTA)) {
                        Bases[search.base_id].event |= mask_or_region;
                        i = 0;
                        m = 0;
                        moved_count = 0;
                        {
                            int r; // esi (scaled)
                            for (r = 1; r < 9; r++) {
                                tx = xrange(Bases[search.base_id].x + RadiusOffsetX[r]);
                                ty = Bases[search.base_id].y + RadiusOffsetY[r];
                                if (on_map(tx, ty)) {
                                    other_id = stack_fix(veh_at(tx, ty));
                                    if (other_id >= 0) {
                                        for (other_id = veh_top(other_id); other_id >= 0;
                                             other_id = veh_down(other_id)) {
                                            if (Vehs[other_id].faction_id == faction_id &&
                                                VehPrototypes[Vehs[other_id].proto_id].plan <= PLAN_COMBAT &&
                                                !has_abil(Vehs[other_id].proto_id, ABL_ARTILLERY)) {
                                                i++;
                                            }
                                        }
                                    }
                                }
                            }
                            for (r = 9; r < 25; r++) {
                                tx = xrange(Bases[search.base_id].x + RadiusOffsetX[r]);
                                ty = Bases[search.base_id].y + RadiusOffsetY[r];
                                if (on_map(tx, ty)) {
                                    other_id = stack_fix(veh_at(tx, ty));
                                    if (other_id >= 0) {
                                        for (other_id = veh_top(other_id); other_id >= 0;
                                             other_id = veh_down(other_id)) {
                                            if (Vehs[other_id].faction_id == faction_id &&
                                                VehPrototypes[Vehs[other_id].proto_id].plan <= PLAN_COMBAT &&
                                                !has_abil(Vehs[other_id].proto_id, ABL_ARTILLERY) &&
                                                ((Vehs[other_id].move_to_ai_type >= 0x33 &&
                                                  Vehs[other_id].move_to_ai_type <= 0x35) ||
                                                 (Vehs[other_id].waypoint_x[0] == Vehs[veh_id].waypoint_x[0] &&
                                                  Vehs[other_id].waypoint_y[0] == Vehs[veh_id].waypoint_y[0]))) {
                                                if (Vehs[other_id].moves_expended) moved_count++;
                                                else m++;
                                            }
                                        }
                                    }
                                }
                            }
                            for (r = 25; r < 169; r++) {
                                tx = xrange(Bases[search.base_id].x + RadiusOffsetX[r]);
                                ty = Bases[search.base_id].y + RadiusOffsetY[r];
                                if (on_map(tx, ty)) {
                                    other_id = stack_fix(veh_at(tx, ty));
                                    if (other_id >= 0) {
                                        for (other_id = veh_top(other_id); other_id >= 0;
                                             other_id = veh_down(other_id)) {
                                            // BUG(original): the upper bound tests the actor's move_to_ai_type.
                                            if (Vehs[other_id].faction_id == faction_id &&
                                                VehPrototypes[Vehs[other_id].proto_id].plan <= PLAN_COMBAT &&
                                                !has_abil(Vehs[other_id].proto_id, ABL_ARTILLERY) &&
                                                ((Vehs[other_id].move_to_ai_type >= 0x33 &&
                                                  Vehs[veh_id].move_to_ai_type <= 0x35) ||
                                                 ((base_who(tx, ty) < 0 || (Vehs[other_id].state & VSTATE_HAS_FACING)) &&
                                                  Vehs[other_id].waypoint_x[0] == Vehs[veh_id].waypoint_x[0] &&
                                                  Vehs[other_id].waypoint_y[0] == Vehs[veh_id].waypoint_y[0]))) {
                                                moved_count++;
                                            }
                                        }
                                    }
                                }
                            }
                        }
                        if (m + i < 8 && moved_count > i) {
                            j = stack_check(veh_id, STACK_PLAN, PLAN_COMBAT, -1, -1) + stack_check(veh_id, STACK_PLAN, PLAN_OFFENSIVE, -1, -1);
                            if (zoc_move(x, y, faction_id) || j <= 1) {
                                stay = 1;
                                Vehs[veh_id].move_to_ai_type = 0x34;
                                goto choose_tactical_move;
                            }
                            best_id = -1;
                            best_score = 0;
                            for (i = 0; i < 8; i++) {
                                tx = xrange(x + VehMoveDeltaX[i]);
                                ty = y + VehMoveDeltaY[i];
                                if (on_map(tx, ty) && !is_ocean(tx, ty) &&
                                    cursor_dist(tx, ty, Bases[search.base_id].x, Bases[search.base_id].y) == 2) {
                                    owner = anything_at(tx, ty);
                                    if (owner >= 0 && owner != faction_id) continue;
                                    int stack; // edi
                                    search.score = ApproachScore;
                                    if (zoc_sea(tx, ty, faction_id)) {
                                        if (hex_cost(proto_id, faction_id, x, y, tx, ty, 0) < veh_moves(veh_id) - 1) {
                                            search.score = FastZocApproachScore;
                                        } else {
                                            continue;
                                        }
                                    }
                                    stack = veh_at(tx, ty);
                                    if (stack >= 0) {
                                        int c; // esi
                                        c = stack_check(stack, STACK_PLAN, PLAN_COMBAT, -1, -1) + stack_check(stack, STACK_PLAN, PLAN_OFFENSIVE, -1, -1);
                                        if (c >= j) continue;
                                        search.score -= c;
                                    }
                                    if (search.score > best_score) {
                                        best_score = search.score;
                                        best_id = i;
                                    }
                                }
                            }
                            if (best_id >= 0) {
                                move_choice.best_dir = best_id;
                                Vehs[veh_id].move_to_ai_type = 0x35;
                                goto apply_best_dir;
                            }
                            // ---- chunk 4: 0x5725b0-0x573fd0 ----
                            // best_id < 0 after the sea-escort scan
                            stay = 1;
                            Vehs[veh_id].move_to_ai_type = 0x34;
                            goto choose_tactical_move;
                        }
                        if (!zoc_move(x, y, faction_id)) {
                            best_score = -9999;
                            for (i = 0; i < 8; i++) {
                                tx = xrange(x + VehMoveDeltaX[i]);
                                ty = y + VehMoveDeltaY[i];
                                if (!on_map(tx, ty) || is_ocean(tx, ty)
                                    || cursor_dist(tx, ty, Bases[search.base_id].x, Bases[search.base_id].y) != 1) {
                                    continue;
                                }
                                search.score = defense_value(faction_id, tx, ty, veh_id, -1) * BaseDefenseWeight;
                                for (int direction = 0; direction < 8; direction++) {
                                    ax = xrange(tx + VehMoveDeltaX[direction]);
                                    coord = ty + VehMoveDeltaY[direction];
                                    if (!on_map(ax, coord)) continue;
                                    if (ax == Bases[search.base_id].x && coord == Bases[search.base_id].y)
                                        continue;
                                    other_id = stack_fix(veh_at(ax, coord));
                                    if (other_id < 0) continue;
                                    j = Vehs[other_id].faction_id;
                                    if (j == faction_id) continue;
                                    if (has_treaty(faction_id, j,
                                                   DTREATY_PACT | DTREATY_TREATY | DTREATY_TRUCE)) continue;
                                    if (stack_check(other_id, STACK_OFFENSE, -1, -1, -1)) search.score /= 2;
                                }
                                // The Mac adjusts score in place (r21, 0x2AE28-0x2AF48); no copy.
                                {
                                    if (!Vehs[veh_id].moves_expended) {
                                        if ((map_loc(x, y)->bit & BIT_ROAD)
                                            && (map_loc(tx, ty)->bit & BIT_ROAD)) {
                                            if (Chassis[VehPrototypes[Vehs[veh_id].proto_id].chassis_id].speed > 1) {
                                                search.score += FastRoadBonus;
                                            } else {
                                                search.score += RoadBonus;
                                            }
                                        }
                                    }
                                    if ((bit_at(tx, ty) & BIT_FUNGUS) && alt_at(tx, ty) >= ALT_OCEAN_SHELF) {
                                        if (has_project(SP_XENOEMPATYH_DOME, faction_id)
                                            || (get_proto_offense_rating(Vehs[veh_id].proto_id) < 0
                                                && proto_id < 0x40)) {
                                            if (Vehs[veh_id].proto_id < 0x40
                                                && (get_proto_offense_rating(Vehs[veh_id].proto_id) < 0
                                                    || Vehs[veh_id].proto_id == BSC_SPORE_LAUNCHER)) {
                                                search.score += FungusNativeBonus;
                                            } else {
                                                search.score += FungusMoveBonus;
                                            }
                                        } else if (!has_tech(Rules.tech_ease_fungus_movement, faction_id)) {
                                            search.score -= FungusMovePenalty;
                                        }
                                    }
                                    other_id = veh_at(tx, ty);
                                    search.score -= stack_check(other_id, STACK_COUNT, -1, -1, -1) * 8;
                                    if (search.score >= best_score) {
                                        best_score = search.score;
                                        move_choice.best_dir = i;
                                    }
                                }
                            }
                            // BUG(original): best_dir is not reset to -1 before this scan.
                            if (move_choice.best_dir >= 0) {
                                Vehs[veh_id].move_to_ai_type = 0x33;
                                goto apply_best_dir;
                            }
                        }
                    }
                }
            }
        }
    }
consider_terraforming:
    if (!state_4000 && (plan & 0xF) == 9) {
        if (zoc_owner == 1
            || (zoc_owner
                && (mask_or_region & GameDataStateStorage.fields_.lock_masks_.human_mask_)
                && has_treaty(faction_id, zoc_owner - 1, DTREATY_VENDETTA))) {
            goto choose_tactical_move;
        }
        // The former automation flag is reused by the border scan and transport logic.
        mode = (Vehs[veh_id].state & VSTATE_AUTOMATED) && VehPrototypes[Vehs[veh_id].proto_id].plan == PLAN_TERRAFORMING
            && Vehs[veh_id].order_auto_type == ORDERA_TERRA_AUTOIMPROVE_BASE;
        og_b = 0;
        if (Vehs[veh_id].order != ORDER_MOVE_TO) {
            if (!mode && home_base >= 0) {
                search.base_id = home_base;
            } else {
                search.base_id = Vehs[veh_id].home_base_id;
            }
            if (mode && search.base_id < 0) search.base_id = home_base;
            if (!mode && Vehs[veh_id].home_base_id >= 0 && search.base_id != Vehs[veh_id].home_base_id
                && search.base_id >= 0
                && vector_dist(x, y, Bases[Vehs[veh_id].home_base_id].x, Bases[Vehs[veh_id].home_base_id].y) < home_dist * 2) {
                search.base_id = Vehs[veh_id].home_base_id;
            }
            if (search.base_id >= 0) {
                // The goal index and can_terraform result share a slot in the image
                // (-0x44, 0x572A67..0x573798) after the reconnaissance tests.
                for (k = 0; k < 75; k++) {
                    if (PlayersData[faction_id].goals[k].type >= 0
                        && (PlayersData[faction_id].goals[k].type & 0xF) == 9
                        && PlayersData[faction_id].goals[k].type != AI_GOAL_LANDING_SITE
                        && on_map(PlayersData[faction_id].goals[k].x, PlayersData[faction_id].goals[k].y)
                        && PlayersData[faction_id].goals[k].priority != 0
                        && (vector_dist(PlayersData[faction_id].goals[k].x, PlayersData[faction_id].goals[k].y, Bases[search.base_id].x, Bases[search.base_id].y) <= 2
                            || (!mode && PlayersData[faction_id].goals[k].base_id == search.base_id))) {
                        if (!cursor_dist(x, y, PlayersData[faction_id].goals[k].x, PlayersData[faction_id].goals[k].y)) {
                            Vehs[veh_id].order = ORDER_NONE;
                            og_b = 1;
                            break;
                        }
                        if (is_ocean(PlayersData[faction_id].goals[k].x, PlayersData[faction_id].goals[k].y) == (triad == 1)
                            && (region_at(PlayersData[faction_id].goals[k].x, PlayersData[faction_id].goals[k].y) == region
                                || at_sea != is_ocean(PlayersData[faction_id].goals[k].x, PlayersData[faction_id].goals[k].y))) {
                            owner = anything_at(PlayersData[faction_id].goals[k].x, PlayersData[faction_id].goals[k].y);
                            if (owner < 0 || owner == faction_id
                                || has_treaty(faction_id, owner, DTREATY_PACT)) {
                                int goal_free = 1;
                                for (other_id = 0; other_id < GameDataStateStorage.fields_.vehicle_current_count_; other_id++) {
                                    if (Vehs[other_id].faction_id == faction_id
                                        && VehPrototypes[Vehs[other_id].proto_id].plan == PLAN_TERRAFORMING
                                        && other_id != veh_id
                                        && ((Vehs[other_id].x == PlayersData[faction_id].goals[k].x
                                             && Vehs[other_id].y == PlayersData[faction_id].goals[k].y)
                                            || (Vehs[other_id].order == ORDER_MOVE_TO
                                                && Vehs[other_id].waypoint_x[0] == PlayersData[faction_id].goals[k].x
                                                && Vehs[other_id].waypoint_y[0] == PlayersData[faction_id].goals[k].y))) {
                                        goal_free = 0;
                                        break;
                                    }
                                }
                                // The exit re-test is threaded by VC6 (image 0x572C52 jge
                                // straight to the go_to); without it the scan is not rotated.
                                if (goal_free) {
                                    go_to(veh_id, 0x67, PlayersData[faction_id].goals[k].x,
                                        PlayersData[faction_id].goals[k].y);
                                    break;
                                }
                            }
                        }
                    }
                }
            }
        }
        if (og_b && !home_dist) {
            move_choice.best_dir = -1;
            goto apply_best_dir;
        }
        // An order 0x18 unit arrives here with base_id from earlier code.
        if (mode && !og_b) {
            if (cursor_dist(x, y, Bases[search.base_id].x, Bases[search.base_id].y) > 2
                && Vehs[veh_id].order != ORDER_MOVE_TO) {
                go_to(veh_id, 0x68, Bases[search.base_id].x, Bases[search.base_id].y);
                if (Vehs[veh_id].order == ORDER_MOVE_TO) goto choose_tactical_move;
            }
        }
        if (triad == 1 && Vehs[veh_id].order != ORDER_MOVE_TO) {
            best_score = 9999999;
            for (search.base_id = 0; search.base_id < GameDataStateStorage.fields_.base_current_count_; search.base_id++) {
                if (Bases[search.base_id].faction_id_current != faction_id) continue;
                if (mode) {
                    if (Vehs[veh_id].home_base_id >= 0) {
                        if (search.base_id != Vehs[veh_id].home_base_id) continue;
                    } else if (search.base_id != home_base) {
                        continue;
                    }
                }
                for (hint_or_count = 0; hint_or_count < 21; hint_or_count++) {
                    tx = xrange(Bases[search.base_id].x + RadiusOffsetX[hint_or_count]);
                    ty = Bases[search.base_id].y + RadiusOffsetY[hint_or_count];
                    if (on_map(tx, ty) && is_ocean(tx, ty) && alt_at(tx, ty) >= ALT_OCEAN_SHELF) {
                        owner = anything_at(tx, ty);
                        if ((owner < 0 || owner == faction_id
                             || has_treaty(faction_id, owner, DTREATY_PACT))
                            && can_terraform(faction_id, tx, ty, 0, search.base_id)) {
                            dist = vector_dist(x, y, tx, ty) * 8;
                            if (is_ocean(Bases[search.base_id].x, Bases[search.base_id].y)) dist /= 2;
                            if (search.base_id == Vehs[veh_id].home_base_id) dist /= 2;
                            if (bonus_at(tx, ty, 0)) dist /= 2;
                            for (other_id = 0; other_id < GameDataStateStorage.fields_.vehicle_current_count_; other_id++) {
                                if (Vehs[other_id].faction_id == faction_id
                                    && VehPrototypes[Vehs[other_id].proto_id].plan == PLAN_TERRAFORMING
                                    && other_id != veh_id
                                    && ((Vehs[other_id].x == tx && Vehs[other_id].y == ty)
                                        || (Vehs[other_id].order == ORDER_MOVE_TO
                                            && Vehs[other_id].waypoint_x[0] == tx
                                            && Vehs[other_id].waypoint_y[0] == ty))) {
                                    goto next_improvement_tile;
                                }
                            }
                            if (dist < best_score) {
                                best_score = dist;
                                go_to(veh_id, 0x6F, tx, ty);
                            }
                        }
                    }
next_improvement_tile:
                    ;
                }
            }
        }
        // 0x57302d
        bias = 0;
        if (!PlayersData[faction_id].current_num_bases) {
            for (other_id = 0; other_id < GameDataStateStorage.fields_.vehicle_current_count_; other_id++) {
                if (Vehs[other_id].faction_id == faction_id
                    && VehPrototypes[Vehs[other_id].proto_id].plan == PLAN_COLONIZATION) {
                    go_to(veh_id, 0x23, Vehs[other_id].x, Vehs[other_id].y);
                    goto choose_tactical_move;
                }
            }
        }
        terraform_order = can_terraform(faction_id, x, y, at_goal(faction_id, AI_GOAL_TERRAFORM_LAND, x, y) || mode, home_base);
        if (!move_choice.hostile_or_ocean
            && (Chassis[VehPrototypes[Vehs[veh_id].proto_id].chassis_id].triad == TRIAD_AIR
                || at_sea == (Chassis[VehPrototypes[Vehs[veh_id].proto_id].chassis_id].triad == TRIAD_SEA))
            && home_dist) {
            del_site(faction_id, at_sea ? AI_GOAL_TERRAFORM_WATER : AI_GOAL_TERRAFORM_LAND, x, y, 0);
            if (at_goal(faction_id, AI_GOAL_SENSOR_ARRAY, x, y) && !is_sensor(x, y)) {
                Vehs[veh_id].order = ORDER_SENSOR_ARRAY;
                goto finish_orders;
            }
            if (at_goal(faction_id, AI_GOAL_LANDING_SITE, x, y) && !mode && alt <= 5) {
                {
                    int cost = range(terraform_cost(x, y, faction_id), 0, PlayersData[faction_id].energy_reserves / 4);
                    PlayersData[faction_id].energy_reserves = range(PlayersData[faction_id].energy_reserves - cost, 0, 99999);
                }
                Vehs[veh_id].order = ORDER_TERRAFORM_UP;
                del_site(faction_id, AI_GOAL_COLONIZE, x, y, 1);
                goto finish_orders;
            }
            if (at_goal(faction_id, AI_GOAL_CONDENSER, x, y) && terrain_avail(TERRA_CONDENSER, at_sea, faction_id)) {
                Vehs[veh_id].order = ORDER_CONDENSER;
                goto finish_orders;
            }
            if (at_goal(faction_id, AI_GOAL_ECHELON_MIRROR, x, y) && terrain_avail(TERRA_ECH_MIRROR, at_sea, faction_id)) {
                Vehs[veh_id].order = ORDER_ECHELON_MIRROR;
                goto finish_orders;
            }
            if (at_goal(faction_id, AI_GOAL_THERMAL_BOREHOLE, x, y) && terrain_avail(TERRA_THERMAL_BORE, at_sea, faction_id)) {
                Vehs[veh_id].order = ORDER_THERMAL_BOREHOLE;
                goto finish_orders;
            }
            if (!at_sea && !mode
                && !(mask_or_region & GameDataStateStorage.fields_.lock_masks_.human_mask_)
                && terrain_avail(TERRA_RAISE_LAND, at_sea, faction_id)
                && (Continents[region].tile_count < 50
                    || (Continents[region].tile_count < 150 && BaseFindDist >= 4))
                && near_dist >= 2
                && alt_at(x, y) < ALT_3_LEVELS_ABOVE_SEA) {
                {
                    int r;
                    for (r = 0; r < 49; r++) {
                        tx = xrange(x + RadiusOffsetX[r]);
                        ty = y + RadiusOffsetY[r];
                        if (on_map(tx, ty) && alt_at(tx, ty) >= ALT_3_LEVELS_ABOVE_SEA) goto improve_near_home;
                    }
                }
                Vehs[veh_id].order = ORDER_TERRAFORM_UP;
                goto finish_orders;
            }
improve_near_home:
            // Both tests repeat the outer distance guard in the Mac build (0x2BAE0, 0x2BBAC).
            if (home_dist && home_dist <= 2
                && ((bit_at(x, y) & BIT_MINE) || (bit_at(x, y) & BIT_FOREST))
                && !(bit_at(x, y) & BIT_ROAD)
                && (!(bit_at(x, y) & BIT_FUNGUS) || alt_at(x, y) < ALT_OCEAN_SHELF)
                && !at_sea
                && (!(mask_or_region & GameDataStateStorage.fields_.lock_masks_.human_mask_)
                    || !(GameDataStateStorage.fields_.game_more_preferences_ & MPREF_AUTO_FORMER_CANT_BUILD_ROADS))) {
                Vehs[veh_id].order = ORDER_ROAD;
                goto finish_orders;
            }
            if (home_dist && home_dist <= 2) {
                m = radius_move(Bases[home_base].x, Bases[home_base].y, x, y, 21);
            } else {
                m = 0;
            }
            i = (at_sea ? at_goal(faction_id, AI_GOAL_TERRAFORM_WATER, x, y) : at_goal(faction_id, AI_GOAL_TERRAFORM_LAND, x, y))
                || (x == Vehs[veh_id].waypoint_x[0] && y == Vehs[veh_id].waypoint_y[0])
                || stack_check(veh_id, STACK_ORDER, ORDER_CONVOY, -1, -1)
                || (m && (Bases[home_base].resource_sqr_radius & (1 << m)));
            if ((bit_at(x, y) & BIT_FUNGUS) && alt_at(x, y) >= ALT_OCEAN_SHELF && terraform_order
                && (has_abil(Vehs[veh_id].proto_id, ABL_FUNGICIDAL)
                    || has_tech(Terraforming[TERRA_REMOVE_FUNGUS].prerequisite_tech[is_ocean(x, y)], faction_id))
                && (i || (home_dist <= 2
                          && (Bases[home_base].eco_damage || Bases[home_base].population_size >= 6)))) {
                Vehs[veh_id].order = ORDER_REMOVE_FUNGUS;
                goto finish_orders;
            }
            // BUG(original): `&&` where `&` was meant; any nonzero resource word
            // and any m pass (the shifted bit itself is tested).
            if (terraform_order == 4 && (i || (m && Bases[home_base].resource_sqr_radius && (1 << m)))) {
                Vehs[veh_id].order = ORDER_FARM;
                Vehs[veh_id].move_to_ai_type = 0x2B;
                goto finish_orders;
            }
            if (!at_sea
                && (!(mask_or_region & GameDataStateStorage.fields_.lock_masks_.human_mask_)
                    || !(GameDataStateStorage.fields_.game_more_preferences_ & MPREF_AUTO_FORMER_CANT_BUILD_ROADS))
                && (i || (home_dist <= 2
                          && ((bit_at(x, y) & BIT_MINE) || (bit_at(x, y) & BIT_FARM)
                              || (((bit_at(x, y) & BIT_FOREST) || terraform_order)
                                  && (!(bit_at(x, y) & BIT_FUNGUS)
                                      || alt_at(x, y) < ALT_OCEAN_SHELF)))))) {
                unsigned int bits = bit_at(x, y);
                if (bits & BIT_ROAD) {
                    if (has_tech(Terraforming[TERRA_MAGTUBE].prerequisite_tech[0], faction_id)
                        && i && !(bits & BIT_MAGTUBE)) {
                        Vehs[veh_id].order = ORDER_ROAD;
                        Vehs[veh_id].move_to_ai_type = 0x52;
                        goto finish_orders;
                    }
                } else if (!(bit_at(x, y) & BIT_FUNGUS) || alt_at(x, y) < ALT_OCEAN_SHELF
                           || has_tech(Rules.tech_improve_fungus_sqr, faction_id)) {
                    Vehs[veh_id].order = ORDER_ROAD;
                    Vehs[veh_id].move_to_ai_type = 0x72;
                    goto finish_orders;
                }
            }
            if (terraform_order && (home_dist <= 2 || stack_check(veh_id, STACK_ORDER, ORDER_CONVOY, -1, -1))
                && (i || !Vehs[veh_id].order)) {
                Vehs[veh_id].order = (signed char)terraform_order;
                Vehs[veh_id].move_to_ai_type = 0x2B;
                goto finish_orders;
            }
            if ((!(mask_or_region & GameDataStateStorage.fields_.lock_masks_.human_mask_)
                 || (GameDataStateStorage.fields_.game_more_preferences_ & MPREF_AUTO_FORMER_BUILD_SENSORS))
                && (i || !Vehs[veh_id].order)) {
                if (is_sensor(x, y) && whose_territory(faction_id, x, y, 0, 0) == faction_id
                    && home_dist > 1 && !(bit_at(x, y) & BIT_BUNKER)
                    && has_tech(Terraforming[TERRA_BUNKER].prerequisite_tech[0], faction_id)) {
                    Vehs[veh_id].order = 0xB;
                    goto finish_orders;
                }
                if (good_sensor(faction_id, x, y)) {
                    Vehs[veh_id].order = ORDER_SENSOR_ARRAY;
                    goto finish_orders;
                }
                if (home_dist > 1 && home_dist <= 3
                    && (bit_at(x, y) & BIT_ROAD) && !(bit_at(x, y) & BIT_BUNKER)
                    && has_tech(Terraforming[TERRA_BUNKER].prerequisite_tech[0], faction_id)) {
                    {
                        int r;
                        for (r = 0; r < 9; r++) {
                            tx = xrange(x + RadiusOffsetX[r]);
                            ty = y + RadiusOffsetY[r];
                            if (on_map(tx, ty) && (bit_at(tx, ty) & BIT_BUNKER)) goto consider_sensor;
                        }
                    }
                    Vehs[veh_id].order = 0xB;
                    goto finish_orders;
                }
consider_sensor:
                if (i && has_tech(Terraforming[TERRA_SENSOR].prerequisite_tech[0], faction_id)) {
                    tx = x;
                    ty = y;
                    bias = 1;
                    if (!Paths.sensors(faction_id, &tx, &ty) && x == tx && y == ty) {
                        Vehs[veh_id].order = ORDER_SENSOR_ARRAY;
                        goto finish_orders;
                    }
                }
            }
        }
        // 0x5739aa
        if (!(Vehs[veh_id].order == ORDER_MOVE_TO || move_choice.hostile_or_ocean)) {
            if (mode) {
                search.base_id = Vehs[veh_id].home_base_id;
                origin_x = Bases[search.base_id].x;
                origin_y = Bases[search.base_id].y;
            } else {
                search.base_id = home_base;
                if (Vehs[veh_id].state & VSTATE_AUTOMATED) {
                    origin_x = Bases[home_base].x;
                    origin_y = Bases[home_base].y;
                } else {
                    origin_x = x;
                    origin_y = y;
                }
                search.score = 0;
                {
                    int r;
                    for (r = 1; r < 21; r++) {
                        tx = xrange(Bases[home_base].x + RadiusOffsetX[r]);
                        ty = Bases[home_base].y + RadiusOffsetY[r];
                        if (on_map(tx, ty) && region_at(tx, ty) == region) {
                            other_id = veh_at(tx, ty);
                            if (other_id >= 0 && Vehs[other_id].faction_id == faction_id) {
                                search.score += stack_check(other_id, STACK_PLAN, PLAN_TERRAFORMING, -1, -1);
                                if (tx == x && ty == y) search.score--;
                            }
                        }
                    }
                }
                if (search.score) {
                    best_score = 9999;
                    for (m = 0; m < GameDataStateStorage.fields_.base_current_count_; m++) {
                        if (Bases[m].faction_id_current == faction_id
                            && region_at(Bases[m].x, Bases[m].y) == region) {
                            int cnt = 0;
                            for (base_tile = 0; base_tile < 25; base_tile++) {
                                ax = xrange(Bases[m].x + RadiusOffsetX[base_tile]);
                                coord = Bases[m].y + RadiusOffsetY[base_tile];
                                if (on_map(ax, coord) && region_at(ax, coord) == region) {
                                    other_id = veh_at(ax, coord);
                                    if (other_id >= 0) cnt += stack_check(other_id, STACK_PLAN, PLAN_TERRAFORMING, -1, -1);
                                }
                            }
                            if (cnt < search.score) {
                                cnt++;
                                dist = vector_dist(x, y, Bases[m].x, Bases[m].y) * cnt * cnt;
                                if (dist < best_score) {
                                    best_score = dist;
                                    search.base_id = m;
                                }
                            }
                        }
                    }
                }
            }
            // 0x573ca0
            if (search.base_id >= 0) {
                best_score = 9999;
                for (i = 1; i < 21; i++) {
                    {
                        int r = (GameDataStateStorage.fields_.turn_current_num_ + i) % 21;
                        tx = xrange(origin_x + RadiusOffsetX[r]);
                        ty = origin_y + RadiusOffsetY[r];
                    }
                    if (on_map(tx, ty) && base_who(tx, ty) < 0
                        && is_ocean(tx, ty) == (triad == 1)
                        && (region_at(tx, ty) == region || at_sea != is_ocean(tx, ty))
                        && !zoc_move(tx, ty, faction_id)) {
                        other_id = veh_at(tx, ty);
                        if ((other_id < 0
                             || (Vehs[other_id].faction_id == faction_id
                                 && !stack_check(other_id, STACK_PLAN, PLAN_TERRAFORMING, -1, -1)))
                            && can_terraform(faction_id, tx, ty,
                                   (mask_or_region & GameDataStateStorage.fields_.lock_masks_.human_mask_) && mode,
                                   search.base_id)) {
                            search.score = vector_dist(Bases[search.base_id].x, Bases[search.base_id].y, tx, ty);
                            if (search.score <= 2) {
                                // BUG(original): tests the worked-tile bit of the loop
                                // counter i, not of the rotated radius index.
                                if (!(Bases[search.base_id].resource_sqr_radius & (1 << i))
                                    && (!(map_loc(tx, ty)->bit & BIT_FUNGUS)
                                        || alt_at(tx, ty) < ALT_OCEAN_SHELF)) {
                                    search.score *= 3;
                                }
                                if (search.score < best_score) {
                                    for (other_id = 0; other_id < GameDataStateStorage.fields_.vehicle_current_count_; other_id++) {
                                        if (Vehs[other_id].faction_id == faction_id
                                            && VehPrototypes[Vehs[other_id].proto_id].plan == PLAN_TERRAFORMING
                                            && other_id != veh_id
                                            && ((Vehs[other_id].x == tx && Vehs[other_id].y == ty)
                                                || (Vehs[other_id].order == ORDER_MOVE_TO
                                                    && Vehs[other_id].waypoint_x[0] == tx
                                                    && Vehs[other_id].waypoint_y[0] == ty))) {
                                            goto next_road_target;
                                        }
                                    }
                                    best_score = search.score;
                                    go_to(veh_id, 0x77, tx, ty);
                                }
                            }
                        }
                    }
next_road_target:
                    ;
                }
                if (Vehs[veh_id].order == ORDER_MOVE_TO) goto choose_tactical_move;
            }
            // 0x573f61
            if (!bias) {
                if (!((mask_or_region & GameDataStateStorage.fields_.lock_masks_.human_mask_)
                        && !(GameDataStateStorage.fields_.game_more_preferences_ & MPREF_AUTO_FORMER_BUILD_SENSORS))) {
                    tx = x;
                    ty = y;
                    if (!Paths.sensors(faction_id, &tx, &ty)) {
                        if (tx == x && ty == y) {
                            Vehs[veh_id].order = ORDER_SENSOR_ARRAY;
                            goto finish_orders;
                        }
                        // falls through into chunk 5 at 0x573fd0
                        // ---- chunk 5: 0x573fd0-0x575b27 ----
                        if (!mode || vector_dist(x, y, tx, ty) <= 2) {
                            for (other_id = 0; other_id < GameDataStateStorage.fields_.vehicle_current_count_; other_id++) {
                                if (Vehs[other_id].faction_id == faction_id
                                    && VehPrototypes[Vehs[other_id].proto_id].plan == PLAN_TERRAFORMING
                                    && other_id != veh_id
                                    && ((Vehs[other_id].x == tx && Vehs[other_id].y == ty)
                                        || (Vehs[other_id].order == ORDER_MOVE_TO
                                            && Vehs[other_id].waypoint_x[0] == tx
                                            && Vehs[other_id].waypoint_y[0] == ty))) {
                                    goto return_to_home_region;  // another former already has this tile
                                }
                            }
                            go_to(veh_id, 's', tx, ty);
                            goto choose_tactical_move;
                        }
                    }
                }
            }
return_to_home_region:
            if (home_dist && !at_sea && PlayersData[faction_id].region_total_bases[region]) {
                int b = (Vehs[veh_id].home_base_id < 0) ? home_base : Vehs[veh_id].home_base_id;
                if (b >= 0) {
                    if (region_at(Bases[b].x, Bases[b].y) != region) {
                        b = home_base;
                    }
                    if (b >= 0) {
                        if (vector_dist(x, y, Bases[b].x, Bases[b].y)
                                > (GameDataStateStorage.fields_.turn_current_num_ <= 50) + 3
                            || zoc_moved) {
                            go_to(veh_id, 'b', Bases[b].x, Bases[b].y);
                            goto choose_tactical_move;
                        }
                    }
                }
            }
            if (mode && !Vehs[veh_id].order) {
                Vehs[veh_id].state &= ~VSTATE_AUTOMATED;
                Vehs[veh_id].order = ORDER_NONE;
                return 0;
            }
        }
    }
    if (region_plan > PLAN_DEFENSIVE
        && PlayersData[faction_id].region_visible_tiles[region] >= Continents[region].tile_count
        && plan <= PLAN_RECONNAISANCE
        && !triad
        && Vehs[veh_id].order != ORDER_MOVE_TO
        && !at_sea) {
        if (coast_or_border(x, y, x, y, faction_id)) {
            int dir = (Vehs[veh_id].facing + 4) % 8;
            tx = xrange(x + VehMoveDeltaX[dir]);
            ty = y + VehMoveDeltaY[dir];
            if (!coast_or_border(tx, ty, tx, ty, faction_id)) {
                if (veh_id & 1) {
                    Vehs[veh_id].state |= 0x80000000;
                } else {
                    Vehs[veh_id].state &= 0x7FFFFFFF;
                }
            }
            mode = 0;  // Set once the scan leaves friendly territory.
            for (hint_or_count = 0; hint_or_count < 8; hint_or_count++) {
                dir = (Vehs[veh_id].facing
                       + ((Vehs[veh_id].state & 0x80000000) ? hint_or_count - 3 : -(hint_or_count - 3)) + 8) % 8;
                tx = xrange(x + VehMoveDeltaX[dir]);
                ty = y + VehMoveDeltaY[dir];
                if (!mode) {
                    if (on_map(tx, ty)
                        && (region_at(tx, ty) != region
                            || whose_territory(faction_id, tx, ty, NULL, 0) != faction_id)) {
                        mode = 1;
                    }
                } else if (on_map(tx, ty)
                           && region_at(tx, ty) == region
                           && whose_territory(faction_id, tx, ty, NULL, 0) == faction_id) {
                    move_choice.best_dir = dir;
                    Vehs[veh_id].move_to_ai_type = 'p';
                    goto apply_best_dir;
                }
            }
        }
        best_score = 0;
        for (ty = 0; ty < MapLatitudeBounds; ty++) {
            for (tx = ty & 1; tx < MapLongitudeBounds; tx += 2) {
                if (region_at(tx, ty) != region
                    || whose_territory(faction_id, tx, ty, NULL, 0) != faction_id) {
                    continue;
                }
                search.score = 1;
                // The inner radius index advances in bytes (0..0x24) in the image.
                for (k = 0; k < 9; k++) {
                    int xx = xrange(tx + RadiusOffsetX[k]);
                    int yy = ty + RadiusOffsetY[k];
                    if (on_map(xx, yy)) {
                        if (region_at(xx, yy) != region) {
                            search.score++;
                        } else {
                            if (whose_territory(faction_id, xx, yy, NULL, 0) != faction_id) {
                                search.score += ForeignTerritoryBonus;
                            }
                            if (anything_at(xx, yy) == faction_id) {
                                search.score -= FriendlyOccupantPenalty;
                            }
                        }
                    }
                }
                int value = cursor_dist(x, y, tx, ty) * search.score;
                for (other_id = 0; other_id < GameDataStateStorage.fields_.vehicle_current_count_; other_id++) {
                    if (Vehs[other_id].faction_id == faction_id
                        && Vehs[other_id].waypoint_x[0] == tx
                        && Vehs[other_id].waypoint_y[0] == ty) {
                        value /= 2;
                    }
                }
                if (value > best_score) {
                    best_score = value;
                    go_to(veh_id, 'P', tx, ty);
                }
            }
        }
    }
scout_outward:
    if (state_4000 || (plan == PLAN_RECONNAISANCE && GameDataStateStorage.fields_.turn_current_num_ < 100)) {
        if (triad != TRIAD_AIR
            && (Vehs[veh_id].order != ORDER_MOVE_TO || Vehs[veh_id].move_to_ai_type != '/')) {
            bias_r = 0;   // best tile's raw value
            best_score = 0;
            int prev_best = 0;   // previous ring's best score
            for (m = 0; m < 9; m++) {
                int ring_best = 0;        // this ring's best score
                for (i = m ? RadiusRange[m - 1] : 0; i < RadiusRange[m]; i++) {
                    tx = xrange(x + RadiusOffsetX[i]);
                    ty = y + RadiusOffsetY[i];
                    if (on_map(tx, ty) && region_at(tx, ty) == region) {
                        owner = whose_territory(faction_id, tx, ty, NULL, 0);
                        if (owner < 0 || owner == faction_id
                            || !has_treaty(faction_id, owner, DTREATY_PACT | DTREATY_TREATY | DTREATY_TRUCE)) {
                            int value = !is_known(tx, ty, faction_id) ? 0 : (goody_at(tx, ty) ? 512 : 0);
                            for (j = 0; j < 9; j++) {
                                // BUG(original): offsets by i, not j, so the same
                                // neighbour is examined nine times.
                                int xx = xrange(tx + RadiusOffsetX[i]);
                                int yy = ty + RadiusOffsetY[i];
                                if (on_map(xx, yy)) {
                                    if (is_known(xx, yy, faction_id)) {
                                        owner = veh_who(xx, yy);
                                        if (owner >= 0 && owner != faction_id) {
                                            value = 0;
                                            break;
                                        }
                                    } else {
                                        value++;
                                        if (region_at(xx, yy) == region) {
                                            value += SameRegionBonus;
                                        }
                                    }
                                }
                            }
                            if ((map_loc(tx, ty)->bit & BIT_FUNGUS)
                                && alt_at(tx, ty) >= ALT_OCEAN_SHELF
                                && PlayersData[faction_id].soc_effect_pending.values_[SocialEffect::PLANET] <= 0) {
                                value /= 2;
                            }
                            raw_value = value;
                            if (home_base >= 0) {
                                // max(0, 16 - dist): the macro evaluates the distance twice.
                                value += max(0, 16 - cursor_dist(tx, ty, Bases[home_base].x, Bases[home_base].y));
                            }
                            search.score = value * 256 / (cursor_dist(x, y, tx, ty) + 2);
                            if (search.score > ring_best) {
                                ring_best = search.score;
                            }
                            if (search.score > best_score) {
                                for (other_id = 0; other_id < GameDataStateStorage.fields_.vehicle_current_count_; other_id++) {
                                    if (Vehs[other_id].faction_id == faction_id
                                        && other_id != veh_id
                                        && Vehs[other_id].order == ORDER_MOVE_TO) {
                                        dist = cursor_dist(tx, ty, Vehs[other_id].waypoint_x[0], Vehs[other_id].waypoint_y[0]);
                                        if (dist <= 1
                                            && cursor_dist(x, y, tx, ty)
                                                >= cursor_dist(Vehs[other_id].x, Vehs[other_id].y, tx, ty) - 1) {
                                            goto next_scout_ring;  // a closer explorer already heads there
                                        }
                                    }
                                }
                                if (search.score) {
                                    best_score = search.score;
                                    bias_r = raw_value;
                                    go_to(veh_id, '/', tx, ty);
                                }
                            }
                        }
                    }
next_scout_ring:;
                }
                if (Vehs[veh_id].order == ORDER_MOVE_TO && ring_best < prev_best && bias_r >= 16) {
                    break;
                }
                prev_best = ring_best;
            }
            if (Vehs[veh_id].order == ORDER_MOVE_TO) {
                goto choose_tactical_move;
            }
        }
    }
consider_sea_orders:
    if (triad != TRIAD_SEA) {
        goto choose_tactical_move;
    }
    if (plan == PLAN_NAVAL_SUPERIORITY) {
        del_site(faction_id, plan, x, y, 0);
    }
    // The hint flag and passenger count both use [ebp-0x6C].
    hint_or_count = 0;
    // Count passengers retained for the garrison separately from those released.
    retained = 0;
    i = 0;
    m = 0;
    mode = 0;  // Passenger mix determines the transport mode below.
    int coastal_region;
    if (plan == PLAN_NAVAL_TRANSPORT) {
        {
            // n counts the passengers released to act on their own.
            if (!home_dist) {
                stack_sort_2(veh_id);
            }
            n = 0;
            for (other_id = veh_top(veh_id); other_id >= 0;
                 other_id = veh_down(other_id)) {
                if (other_id == veh_id) {
                    continue;
                }
                if (Chassis[VehPrototypes[Vehs[other_id].proto_id].chassis_id].triad != TRIAD_LAND) {
                    continue;
                }
                if (veh_cargo(other_id)) {
                    continue;
                }
                if (Vehs[other_id].faction_id != faction_id) {
                    continue;
                }
                if ((Vehs[other_id].state & VSTATE_TARGET_ASSIGNED) && !near_dist
                    && (!(Vehs[other_id].state & VSTATE_MARAUDER) || region_plan != PLAN_NAVAL_TRANSPORT)) {
                    continue;
                }
                {
                    int healthy = Vehs[other_id].dmg_incurred <= proto_power(other_id) / 3;
                    if (Vehs[other_id].order != ORDER_HOLD) {
                        if (at_sea) {
                            if ((Vehs[other_id].order == ORDER_SENTRY_BOARD
                                 && (Vehs[other_id].waypoint_x[0] < 0 || Vehs[other_id].waypoint_x[0] == veh_id))
                                || (Vehs[other_id].order == ORDER_NONE && near_dist)) {
                                hint_or_count++;
                                if (healthy) {
                                    i |= (VehPrototypes[Vehs[other_id].proto_id].plan == PLAN_COMBAT)
                                        ? 7 : (1 << VehPrototypes[Vehs[other_id].proto_id].plan);
                                } else {
                                    m++;
                                }
                                continue;
                            }
                        } else if (VehPrototypes[Vehs[other_id].proto_id].plan == PLAN_ALIEN_ARTIFACT) {
                            Vehs[other_id].order = ORDER_HOLD;
                            continue;
                        }
                        if (VehPrototypes[Vehs[other_id].proto_id].plan == PLAN_TERRAFORMING) {
                            continue;
                        }
                        if (VehPrototypes[Vehs[other_id].proto_id].plan == PLAN_DEFENSIVE
                            && retained < garrison && !home_dist) {
                            retained++;
                            Vehs[other_id].order = ORDER_HOLD;
                        } else if (!home_dist && !healthy) {
                            Vehs[other_id].order = ORDER_HOLD;
                        } else {
                            hint_or_count++;
                            Vehs[other_id].order = ORDER_NONE;
                            if (healthy) {
                                i |= (VehPrototypes[Vehs[other_id].proto_id].plan == PLAN_COMBAT)
                                    ? 7 : (1 << VehPrototypes[Vehs[other_id].proto_id].plan);
                            }
                        }
                    } else {
                        if (home_dist) {
                            continue;
                        }
                        if (VehPrototypes[Vehs[other_id].proto_id].plan == PLAN_ALIEN_ARTIFACT && !at_sea) {
                            continue;
                        }
                        if (!healthy) {
                            continue;
                        }
                        if (VehPrototypes[Vehs[other_id].proto_id].plan <= PLAN_COLONIZATION
                            && (VehPrototypes[Vehs[other_id].proto_id].plan == PLAN_DEFENSIVE
                                || (Vehs[other_id].state & 0x10000000)
                                || (!stack_check(other_id, STACK_PLAN, PLAN_DEFENSIVE, -1, -1)
                                    && (VehPrototypes[Vehs[other_id].proto_id].plan == PLAN_COMBAT
                                        || VehPrototypes[Vehs[other_id].proto_id].plan == PLAN_RECONNAISANCE))
                                || !stack_check(other_id, STACK_DEFENDERS_OR_RECON, -1, -1, -1))) {
                            if (++retained <= garrison) {
                                continue;
                            }
                            if (region_plan <= PLAN_DEFENSIVE && n) {
                                continue;
                            }
                            n++;
                        }
                        Vehs[other_id].order = ORDER_NONE;
                        hint_or_count++;
                        i |= (VehPrototypes[Vehs[other_id].proto_id].plan == PLAN_COMBAT)
                            ? 7 : (1 << VehPrototypes[Vehs[other_id].proto_id].plan);
                    }
                }
            }
            if (!hint_or_count) {
                if (Vehs[veh_id].order == ORDER_MOVE_TO
                    && (Vehs[veh_id].move_to_ai_type == 'J' || Vehs[veh_id].move_to_ai_type == 'r'
                        || Vehs[veh_id].move_to_ai_type == 'I' || Vehs[veh_id].move_to_ai_type == 'E')) {
                    Vehs[veh_id].order = ORDER_NONE;
                }
            }
            // i holds 1 << plan of the released passengers (combat sets 7).
            if ((i & 0xF) || (i & 0x800)) {
                mode = 2;
                if ((i & 0x100) && !(i & 3)) {
                    mode = 1;
                }
            }
            if (Vehs[veh_id].move_to_ai_type == 'E' || Vehs[veh_id].move_to_ai_type == 'r'
                || Vehs[veh_id].move_to_ai_type == 'I') {
                if (!mode || Vehs[veh_id].order != ORDER_MOVE_TO) {
                    Vehs[veh_id].move_to_ai_type = '-';
                }
            }
            if (!stay && !(Vehs[veh_id].order == ORDER_MOVE_TO && Vehs[veh_id].move_to_ai_type == 'd')) {
                if (((i & 0x1000) && near_dist)
                    || (m && m >= hint_or_count
                        && (near_dist <= 8 || GameDataStateStorage.fields_.turn_current_num_ < 50))) {
                    best_score = 9999;
                    for (search.base_id = 0; search.base_id < GameDataStateStorage.fields_.base_current_count_; search.base_id++) {
                        if (Bases[search.base_id].faction_id_current != faction_id || !base_on_sea(search.base_id, region)) {
                            continue;
                        }
                        dist = vector_dist(x, y, Bases[search.base_id].x, Bases[search.base_id].y);
                        if (!dist) {
                            goto drop_move_order;
                        }
                        if (Bases[search.base_id].state & BSTATE_ARTIFACT_LINKED) {
                            dist += LinkedPortPenalty;
                        }
                        if (dist < best_score) {
                            best_score = dist;
                            go_to(veh_id, 'a', Bases[search.base_id].x, Bases[search.base_id].y);
                        }
                    }
                }
                {
                    int space = veh_cargo(veh_id) - hint_or_count;
                    if ((Vehs[veh_id].state & VSTATE_UNK_20000000) && !hint_or_count) {
                        space = 0;
                    }
                    if (space == veh_cargo(veh_id)
                        || (!home_dist && space >= veh_cargo(veh_id) / 2 && !(i & 0x100))) {
                        // BUG(original): no winning port leaves the plan uninitialized.
                        // VC6 reuses the slot of n at [ebp-0x58] for the read at 0x5753E9.
                        int passenger_plan;
                        best_score = 9999;
                        // on_tgt: see its declaration (independent of mode).
                        on_tgt = 0;
                        for (search.base_id = 0; search.base_id < GameDataStateStorage.fields_.base_current_count_; search.base_id++) {
                            if (Bases[search.base_id].faction_id_current != faction_id || !is_port(search.base_id, 0)) {
                                continue;
                            }
                            target_region = region_at(Bases[search.base_id].x, Bases[search.base_id].y);  // port's sea region
                            if (PlayersData[faction_id].region_base_plan[target_region] == PLAN_DEFENSIVE) {
                                continue;
                            }
                            const int port_distance = cursor_dist(x, y, Bases[search.base_id].x, Bases[search.base_id].y);
                            dist = port_distance;
                            if (PlayersData[faction_id].x_target >= 0
                                && target_region == region_at(PlayersData[faction_id].x_target, PlayersData[faction_id].y_target)) {
                                bias_s = 1;
                                // Separate statements, as at 0x56F190 (image 0x57518D jge latch | jmp).
                                if (!(PlayersData[faction_id].flags & 0x800)
                                    || Bases[search.base_id].x != PlayersData[faction_id].x_target
                                    || Bases[search.base_id].y != PlayersData[faction_id].y_target) {
                                    continue;
                                }
                                if (stack_check(veh_at(Bases[search.base_id].x, Bases[search.base_id].y), STACK_PLAN, PLAN_NAVAL_TRANSPORT, -1, -1)
                                    >= ((port_distance && (Vehs[veh_id].waypoint_x[0] != Bases[search.base_id].x
                                               || Vehs[veh_id].waypoint_y[0] != Bases[search.base_id].y)) ? 1 : 2)) {
                                    continue;
                                }
                            } else if (!Bases[search.base_id].assembly_turns
                                       || (Vehs[veh_id].order == ORDER_MOVE_TO
                                           && Vehs[veh_id].waypoint_x[0] == Bases[search.base_id].x
                                           && Vehs[veh_id].waypoint_y[0] == Bases[search.base_id].y)
                                       || (!home_dist && home_base == search.base_id
                                           && stack_check(veh_id, STACK_PLAN, PLAN_NAVAL_TRANSPORT, -1, -1) <= 1)) {
                                if (stack_check(veh_at(Bases[search.base_id].x, Bases[search.base_id].y), STACK_PLAN, PLAN_NAVAL_TRANSPORT, -1, -1)
                                    >= ((port_distance && (Vehs[veh_id].waypoint_x[0] != Bases[search.base_id].x
                                               || Vehs[veh_id].waypoint_y[0] != Bases[search.base_id].y)) ? 1 : 2)) {
                                    continue;
                                }
                                bias_s = 0;
                            } else {
                                continue;
                            }
                            if (!home_dist) {
                                if (!port_to_port(home_base, search.base_id)) {
                                    continue;
                                }
                            } else if (!base_on_sea(search.base_id, region)) {
                                continue;
                            }
                            if (PlayersData[faction_id].region_total_combat_vehs[target_region]
                                    > PlayersData[faction_id].region_total_bases[target_region] * 2 + 1
                                || (PlayersData[faction_id].region_flags[target_region] & 3)
                                || (PlayersData[faction_id].region_flags[target_region] & 0x1800)) {
                                dist = port_distance + 4;
                                if (PlayersData[faction_id].region_base_plan[target_region] != PLAN_NAVAL_TRANSPORT
                                    && !(PlayersData[faction_id].region_flags[target_region] & 0x800)
                                    && !(Vehs[veh_id].waypoint_x[0] == Bases[search.base_id].x
                                         && Vehs[veh_id].waypoint_y[0] == Bases[search.base_id].y)) {
                                    if ((GameDataStateStorage.fields_.turn_current_num_ + search.base_id + veh_id) & 7) {
                                        continue;
                                    }
                                    dist *= 2;
                                }
                                if (stack_check(veh_at(Bases[search.base_id].x, Bases[search.base_id].y), STACK_PLAN, PLAN_NAVAL_TRANSPORT, faction_id, -1) > !port_distance) {
                                    dist *= 2;
                                }
                                dist += PlayersData[faction_id].region_total_bases[target_region] * 2
                                    - PlayersData[faction_id].region_total_combat_vehs[target_region];
                                if (dist < best_score) {
                                    best_score = dist;
                                    best_id = search.base_id;
                                    passenger_plan = PlayersData[faction_id].region_base_plan[target_region];
                                    on_tgt = bias_s;
                                    go_to(veh_id, 'e', Bases[search.base_id].x, Bases[search.base_id].y);
                                }
                            }
                        }
                        space = (on_tgt || passenger_plan == PLAN_NAVAL_TRANSPORT) ? 6 : 2;
                        space = range(space, 0, veh_cargo(veh_id));
                        if (on_tgt || best_score <= veh_moves(veh_id) * space / 2) {
                            assemble_passengers(best_id, passenger_plan, space);
                        }
                    }
                }
            }
            if (Vehs[veh_id].move_to_ai_type == 'e'
                && Vehs[veh_id].waypoint_x[0] == x && Vehs[veh_id].waypoint_y[0] == y) {
                Bases[nearby.near_base].state |= 1;
            }
            if (hint_or_count > m && Vehs[veh_id].move_to_ai_type != 'E') {
                // k is strength-reduced to a byte offset (0..0x20) in the image.
                k = 0;
                do {
                    tx = xrange(x + VehMoveDeltaX[k]);
                    ty = y + VehMoveDeltaY[k];
                    if (!on_map(tx, ty)) {
                        continue;
                    }
                    if (is_ocean(tx, ty)) {
                        continue;
                    }
                    mask_or_region = region_at(tx, ty);  // adjacent land region
                    if (bad_reg(mask_or_region)) {
                        continue;
                    }
                    m = damage > 2;
                    owner = whose_territory(faction_id, tx, ty, NULL, 0);
                    if (owner >= 0 && faction_id != owner) {
                        if (has_treaty(faction_id, owner, DTREATY_PACT)) {
                            continue;
                        }
                        if (!has_treaty(faction_id, owner, 0xC10)) {
                            if (has_treaty(faction_id, owner, DTREATY_TREATY)) {
                                if (!(GameDataStateStorage.fields_.lock_masks_.human_mask_ & (1 << owner))
                                    || !mode
                                    || GameDataStateStorage.fields_.turn_current_num_
                                        - PlayersData[owner].diplo_spoke[faction_id] < 16) {
                                    continue;
                                }
                                diplomacy_check(owner, faction_id, 0);
                                if (!DiploHostility && !DiploGreatSatan) {
                                    continue;
                                }
                            } else if (has_treaty(faction_id, owner, DTREATY_TRUCE)) {
                                if (!(GameDataStateStorage.fields_.lock_masks_.human_mask_ & (1 << owner))
                                    || GameDataStateStorage.fields_.turn_current_num_
                                        - PlayersData[owner].diplo_spoke[faction_id] < 16) {
                                    continue;
                                }
                            }
                            if (!has_treaty(faction_id, owner, DTREATY_COMMLINK) && mode && !(i & 0x100)) {
                                m = 1;
                            }
                        } else if (mode) {
                            m = 1;
                        }
                    }
                    owner = veh_who(tx, ty);
                    if (owner >= 0 && owner != faction_id) {
                        continue;
                    }
                    const unsigned char *plans = PlayersData[faction_id].region_base_plan;
                    if ((i & 0x100)
                        && Continents[mask_or_region].open_terrain >= 4
                        && (!PlayersData[faction_id].region_total_bases[mask_or_region]
                            || plans[mask_or_region] == 8)) {
                        if (mode || plans[region] > 2) {
                            m = 1;
                        }
                    }
                    if (mode) {
                        if (!m && !PlayersData[faction_id].region_total_bases[mask_or_region]
                            && plans[mask_or_region] == 8) {
                            for (owner = 1; owner < 8; owner++) {
                                if (PlayersData[owner].region_total_bases[mask_or_region]
                                    && (has_treaty(faction_id, owner, DTREATY_VENDETTA)
                                        || !has_treaty(faction_id, owner, DTREATY_COMMLINK)
                                        || GameDataStateStorage.fields_.turn_current_num_
                                            - PlayersData[owner].diplo_spoke[faction_id] > 16)) {
                                    m = 1;
                                }
                            }
                        }
                        if (plans[mask_or_region] <= 2) {
                            m = 1;
                        }
                    }
                    if (m) {
                        // Positive selects a landing direction, negative unloads in place.
                        if (!(i & (1 << PlayersData[faction_id].region_base_plan[mask_or_region]))
                            && damage <= 2
                            && !(GameDataStateStorage.fields_.game_state_ & 0x100)
                            && (Vehs[veh_id].order != ORDER_MOVE_TO
                                || mask_or_region != region_at(Vehs[veh_id].waypoint_x[0], Vehs[veh_id].waypoint_y[0])
                                || Vehs[veh_id].move_to_ai_type == 'e')) {
                            for (other_id = veh_top(veh_id); other_id >= 0;
                                 other_id = veh_down(other_id)) {
                                if (Chassis[VehPrototypes[Vehs[other_id].proto_id].chassis_id].triad == TRIAD_LAND
                                    && Vehs[other_id].order == ORDER_SENTRY_BOARD
                                    && (Vehs[other_id].waypoint_x[0] < 0 || Vehs[other_id].waypoint_x[0] == veh_id)
                                    && Vehs[other_id].home_base_id >= 0
                                    && region_at(Bases[Vehs[other_id].home_base_id].x, Bases[Vehs[other_id].home_base_id].y) == mask_or_region) {
                                    // a passenger is going home to this region
                                    owner = zoc_veh(tx, ty, faction_id);
                                    if (owner > 1
                                        && ((has_treaty(faction_id, owner - 1, DTREATY_VENDETTA) && mode && (i & 3))
                                            || !has_treaty(faction_id, owner - 1, DTREATY_COMMLINK))) {
                                        // The original checks m again after zoc_veh (0x575938).
                                        if (m) {
                                            m = -1;
                                        }
                                    } else {
                                        goto next_tile;
                                    }
                                    break;
                                }
                            }
                        }
                    }
                    if (!m) {
                        continue;
                    }
                    move_choice.best_dir = -1;
                    if (veh_moves(veh_id) >= Rules.move_rate_roads && near_dist && m > 0) {
                        best_score = -1;
                        for (j = 0; j < 9; j++) {
                            tx = xrange(x + RadiusOffsetX[j]);
                            ty = y + RadiusOffsetY[j];
                            if (!on_map(tx, ty) || region_at(tx, ty) != region
                                || (veh_who(tx, ty) >= 0 && veh_who(tx, ty) != faction_id)) {
                                continue;
                            }
                            search.score = 0;
                            {
                                for (int direction = 0; direction < 8; direction++) {
                                    int xx = xrange(tx + RadiusOffsetX[direction + 1]);
                                    int yy = ty + RadiusOffsetY[direction + 1];
                                    if (on_map(xx, yy) && region_at(xx, yy) == mask_or_region) {
                                        if (base_who(xx, yy) > 0) {
                                            search.score += NearbyBaseBonus;
                                        }
                                        search.score++;
                                    }
                                }
                            }
                            if (search.score > best_score) {
                                best_score = search.score;
                                move_choice.best_dir = j - 1;
                            }
                        }
                    }
                    for (other_id = veh_top(veh_id); other_id >= 0;
                         other_id = veh_down(other_id)) {
                        if (Chassis[VehPrototypes[Vehs[other_id].proto_id].chassis_id].triad == TRIAD_LAND) {
                            Vehs[other_id].order = ORDER_NONE;
                        }
                    }
                    Vehs[veh_id].move_to_ai_type = 'u';
                    if (no_moves_or_policy) goto choose_tactical_move;  // image 0x575B1C jne to the final return
                    goto apply_best_dir;
next_tile: ;
                } while (++k < 8);
            }
        }
        // ---- chunk 6: 0x575b27-0x577720 ----
        if (no_moves_or_policy) goto choose_tactical_move;
        if (stay) goto review_move_order;
        if (Vehs[veh_id].order == ORDER_MOVE_TO && Vehs[veh_id].move_to_ai_type == 'd') goto choose_tactical_move;
        // 0x575b5d `cmp al, al; je`: the re-test of `order != ORDER_MOVE_TO` below,
        // already known false on that path.
        if (Vehs[veh_id].order != ORDER_MOVE_TO && (i & 0x100) && mode < 1) {
            // Pick, per region, a coastal land tile away from the poles.
            for (int region = 0; region < 64; region++) {
                coast_x[region] = -1;
                coast_y[region] = -1;
            }
            for (ty = 1; ty < MapLatitudeBounds - 1; ty++) {
                for (tx = ty & 1; tx < MapLongitudeBounds; tx += 2) {
                    coastal_region = region_at(tx, ty);
                    if (coastal_region < 64
                        && (coast_y[coastal_region] < 10 || coast_y[coastal_region] > MapLatitudeBounds - 10)
                        && is_coast(tx, ty, 0)) {
                        coast_x[coastal_region] = tx;
                        coast_y[coastal_region] = ty;
                    }
                }
            }
            best_score = 0;
            best_id = -1;
            // [ebp-0x44] and [ebp-0x58] hold this loop's strength-reduced
            // induction pointers (&Continents[r], 4*(r-1)); not modelled.
            for (target_region = 1; target_region < 64; target_region++) {
                if (Continents[target_region].tile_count >= 10
                    && !PlayersData[faction_id].region_total_bases[target_region]
                    && on_map(coast_x[target_region], coast_y[target_region])) {
                    int count = 0;
                    for (owner = 1; owner < 8; owner++) {
                        if (PlayersData[owner].region_total_bases[target_region]) {
                            count++;
                            if (PlayersData[owner].region_total_bases[target_region] * 20
                                > Continents[target_region].tile_count / 4) {
                                count += 2;
                            }
                            if (has_treaty(faction_id, owner, DTREATY_PACT | DTREATY_TREATY | DTREATY_TRUCE)) {
                                count += 2;
                            }
                        }
                    }
                    if (count <= 1) {
                        k = vector_dist(x, y, coast_x[target_region], coast_y[target_region]);
                        search.score = Continents[target_region].tile_count * 100 / (k + 1);
                        if (search.score >= best_score) {
                            best_score = search.score;
                            best_id = target_region;
                        }
                    }
                }
            }
            if (best_id >= 0) {
                set_course(veh_id, 'c', coast_x[best_id], coast_y[best_id]);
            }
        }
        if (Vehs[veh_id].order != ORDER_MOVE_TO && mode) {
            // 0x575dd6: nearest own port on a region planned for defence ('E').
            best_score = 9999;
            for (search.base_id = 0; search.base_id < GameDataStateStorage.fields_.base_current_count_; search.base_id++) {
                if (Bases[search.base_id].faction_id_current != faction_id) continue;
                mask_or_region = region_at(Bases[search.base_id].x, Bases[search.base_id].y);
                if (PlayersData[faction_id].region_base_plan[mask_or_region] != PLAN_DEFENSIVE) continue;
                if (!home_dist) {
                    if (!port_to_port(home_base, search.base_id)) continue;
                } else if (!base_on_sea(search.base_id, region)) {
                    continue;
                }
                dist = cursor_dist(x, y, Bases[search.base_id].x, Bases[search.base_id].y);
                if (veh_who(Bases[search.base_id].x, Bases[search.base_id].y) < 0) dist /= 2;
                if (at_goal(faction_id, AI_GOAL_DEFEND, Bases[search.base_id].x, Bases[search.base_id].y)) dist /= 2;
                if (PlayersData[faction_id].base_id_atk_target >= 0
                    && has_treaty(faction_id, Bases[PlayersData[faction_id].base_id_atk_target].faction_id_current, DTREATY_VENDETTA)
                    && region_at(Bases[PlayersData[faction_id].base_id_atk_target].x, Bases[PlayersData[faction_id].base_id_atk_target].y)
                        == mask_or_region) {
                    dist = 0;
                }
                if (dist < best_score) {
                    best_score = dist;
                    go_to(veh_id, 'E', Bases[search.base_id].x, Bases[search.base_id].y);
                }
            }
            if (Vehs[veh_id].order != ORDER_MOVE_TO && mode > 1) {
                // 0x575fb4: foreign base to raid ('I').
                // [ebp-0x48] holds the &Bases[base_id].faction_id_current induction
                // pointer and [ebp-0x30] the cached faction_id*0x833 treaty row
                // index (0x57602d); compiler temps, not modelled.
                best_score = 9999;
                for (search.base_id = 0; search.base_id < GameDataStateStorage.fields_.base_current_count_; search.base_id++) {
                    if (Bases[search.base_id].faction_id_current == faction_id) continue;
                    if (!is_objective(search.base_id)
                        && !(PlayersData[faction_id].flags & PFLAG_STRAT_ATK_ENEMY_HQ)
                        && PlayersData[faction_id].base_id_atk_target != search.base_id
                        && ((GameDataStateStorage.fields_.turn_current_num_ + search.base_id) & 3)) continue;
                    j = Bases[search.base_id].faction_id_current;
                    if (has_treaty(faction_id, j, DTREATY_PACT)) continue;
                    if (has_treaty(faction_id, j, DTREATY_TREATY)
                        && (!(GameDataStateStorage.fields_.lock_masks_.human_mask_
                              & (1 << j))
                            || !has_treaty(faction_id, j, DTREATY_SHALL_BETRAY | DTREATY_UNK_800))) continue;
                    if (has_treaty(faction_id, j, DTREATY_TRUCE)) {
                        if (!(GameDataStateStorage.fields_.lock_masks_.human_mask_
                              & (1 << j))) continue;
                        if (!has_treaty(faction_id, j, DTREATY_SHALL_BETRAY | DTREATY_UNK_800)
                            && GameDataStateStorage.fields_.turn_current_num_
                                   - PlayersData[Bases[search.base_id].faction_id_current].diplo_spoke[faction_id]
                               < 16) continue;
                    }
                    {
                        target_region = region_at(Bases[search.base_id].x, Bases[search.base_id].y);
                        if (target_region == region && !at_sea) continue;
                        if (!home_dist) {
                            if (!port_to_coast(home_base, target_region)) continue;
                        } else if (!sea_coast(target_region, region)) {
                            continue;
                        }
                        m = 1;
                        for (other_id = veh_top(veh_id); other_id >= 0;
                             other_id = veh_down(other_id)) {
                            // Local inferred from the image: it sign-extends before the test (movsx; test ecx,ecx at 0x576136).
                            int other_home = Vehs[other_id].home_base_id;
                            if (other_home >= 0
                                && region_at(Bases[other_home].x, Bases[other_home].y) == target_region) {
                                m = 0;
                            }
                        }
                        if (!m
                            && !has_treaty(faction_id, Bases[search.base_id].faction_id_current, DTREATY_VENDETTA)
                            && has_treaty(faction_id, Bases[search.base_id].faction_id_current, DTREATY_COMMLINK)
                            && !(GameDataStateStorage.fields_.game_state_ & 0x100)
                            && !(i & (1 << PlayersData[faction_id].region_base_plan[target_region]))) continue;
                    }
                    dist = cursor_dist(x, y, Bases[search.base_id].x, Bases[search.base_id].y) * 32;
                    // BUG(original): redundant; foreign bases only reach here.
                    if (Bases[search.base_id].faction_id_current != faction_id
                        && !(Bases[search.base_id].visibility & (1 << faction_id))) {
                        dist *= 2;
                    }
                    if (Bases[search.base_id].queue_production_id[0] == -102) dist /= 4;
                    if (has_fac(FAC_HEADQUARTERS, search.base_id, 0)) {
                        dist /= 2;
                        if (PlayersData[faction_id].flags & PFLAG_STRAT_ATK_ENEMY_HQ) dist /= 2;
                        if (PlayersData[Bases[search.base_id].faction_id_current].extension_words_[PD_CORNER_MARKET_TURN]
                            > GameDataStateStorage.fields_.turn_current_num_) {
                            dist /= 8;
                        }
                    }
                    if (is_objective(search.base_id)) {
                        dist /= 2;
                        if (PlayersData[faction_id].flags & PFLAG_STRAT_ATK_OBJECTIVES) dist /= 2;
                    }
                    if (has_treaty(faction_id, Bases[search.base_id].faction_id_current, DTREATY_HOSTILE_INTENT)) {
                        dist /= 2;
                    }
                    if (has_treaty(faction_id, Bases[search.base_id].faction_id_current, DTREATY_VENDETTA)) {
                        dist /= 2;
                        if (veh_who(Bases[search.base_id].x, Bases[search.base_id].y) < 0) dist /= 2;
                        if (PlayersData[faction_id].base_id_atk_target == search.base_id) dist = 0;
                    }
                    // BUG(original): the headquarters halving is applied twice.
                    if (has_fac(FAC_HEADQUARTERS, search.base_id, 0)) dist /= 2;
                    other_id = veh_at(Bases[search.base_id].x, Bases[search.base_id].y);
                    if (other_id < 0
                        || stack_check(other_id, STACK_DEFENDERS, -1, -1, -1) < garrison_check(search.base_id)) {
                        j = Bases[search.base_id].faction_id_current;
                        if ((GameDataStateStorage.fields_.lock_masks_.human_mask_
                                & (1 << j))
                            && (PlayersData[j].diff_level >= DLVL_THINKER
                                || (PlayersData[faction_id].flags & PFLAG_MAP_REVEALED)
                                || has_treaty(faction_id, j, DTREATY_HAVE_INFILTRATOR))) {
                            dist /= 2;
                        }
                    }
                    if (dist < best_score) {
                        best_score = dist;
                        set_course(veh_id, 'I', Bases[search.base_id].x, Bases[search.base_id].y);
                    }
                }
            }
            if (Vehs[veh_id].order != ORDER_MOVE_TO) {
                // 0x576458: own port on another region we want to reinforce ('r').
                best_score = 9999;
                for (search.base_id = 0; search.base_id < GameDataStateStorage.fields_.base_current_count_; search.base_id++) {
                    if (Bases[search.base_id].faction_id_current != faction_id) continue;
                    target_region = region_at(Bases[search.base_id].x, Bases[search.base_id].y);
                    if (region == target_region) continue;
                    unsigned char r_plan = PlayersData[faction_id].region_base_plan[target_region];
                    if (r_plan == PLAN_NAVAL_TRANSPORT || (i & 0x100) || !(i & (1 << r_plan))) continue;
                    if (!home_dist) {
                        if (!port_to_port(home_base, search.base_id)) continue;
                    } else if (!base_on_sea(search.base_id, region)) {
                        continue;
                    }
                    dist = cursor_dist(x, y, Bases[search.base_id].x, Bases[search.base_id].y);
                    if (dist < best_score) {
                        best_score = dist;
                        go_to(veh_id, 'r', Bases[search.base_id].x, Bases[search.base_id].y);
                    }
                }
            }
            if (Vehs[veh_id].order != ORDER_MOVE_TO) {
                // 0x57658b: empty land region within radius 2*12 reachable by sea ('J').
                for (hint_or_count = 1; hint_or_count < 289; hint_or_count++) {
                    tx = xrange(x + RadiusOffsetX[hint_or_count] * 2);
                    ty = y + RadiusOffsetY[hint_or_count] * 2;
                    if (!on_map(tx, ty)) continue;
                    if (is_ocean(tx, ty)) continue;
                    target_region = region_at(tx, ty);
                    if (bad_reg(target_region)) continue;
                    if (PlayersData[faction_id].region_total_bases[target_region]) continue;
                    // BUG(original): tests the plan of the unit's own region.
                    if (!(i & (1 << PlayersData[faction_id].region_base_plan[region]))) continue;
                    if (!home_dist) {
                        if (!port_to_coast(home_base, target_region)) continue;
                    } else if (!sea_coast(target_region, region)) {
                        continue;
                    }
                    // Laid out out of line at 0x5767d2.
                    set_course(veh_id, 'J', tx, ty);
                    break;
                }
            }
        }
    }
    // Only reachable with stay != 0 from 0x574abe; every path through
    // 0x575b35 already knows stay == 0 and threads past this test (the image
    // keeps it out of line at 0x5767ed).
    if (stay) goto choose_tactical_move;
    if (Vehs[veh_id].order == ORDER_MOVE_TO && Vehs[veh_id].move_to_ai_type == 'd') goto choose_tactical_move;
    // Two plan tests as the Mac twin (0x2f16c, 0x2f2c8); the re-test lets the
    // order byte loaded after the 'C' loop (cl, 0x57681D) serve 0x576835 too.
    if (plan == PLAN_NAVAL_SUPERIORITY && VehPrototypes[Vehs[veh_id].proto_id].category == 21) {
        // 0x5766ad: meet one of our colony pods out at sea ('C').
        best_score = 9999;
        for (other_id = 0; other_id < GameDataStateStorage.fields_.vehicle_current_count_; other_id++) {
            if (Vehs[other_id].faction_id != faction_id) continue;
            if (VehPrototypes[Vehs[other_id].proto_id].plan != PLAN_NAVAL_TRANSPORT) continue;
            tx = Vehs[other_id].x;
            ty = Vehs[other_id].y;
            if (!is_ocean(tx, ty)) continue;
            if (base_who(tx, ty) >= 0) continue;
            dist = cursor_dist(x, y, tx, ty);
            if (dist) {
                if (stack_check(other_id, STACK_PLAN, PLAN_NAVAL_SUPERIORITY, -1, -1)) continue;
                // BUG(original): the divisor is not guarded against zero.
                dist /= stack_check(other_id, STACK_COUNT, -1, -1, -1);
            }
            if (dist < best_score) {
                best_score = dist;
                go_to(veh_id, 'C', tx, ty);
            }
        }
        if (Vehs[veh_id].order == ORDER_MOVE_TO) {
            if (dist == 0) goto drop_move_order;
            goto choose_tactical_move;
        }
    }
    if (plan == PLAN_NAVAL_SUPERIORITY) {
        if (Vehs[veh_id].order != ORDER_MOVE_TO || Vehs[veh_id].move_to_ai_type == '6') {
            if (Players[faction_id].rule_flags & RFLAG_AQUATIC) {
                // 0x576865: hostile coastal base worth raiding ('6').
                best_score = 0;
                best_id = -1;
                for (search.base_id = 0; search.base_id < GameDataStateStorage.fields_.base_current_count_; search.base_id++) {
                    if (Bases[search.base_id].faction_id_current == faction_id) continue;
                    if (!has_treaty(faction_id, Bases[search.base_id].faction_id_current, DTREATY_VENDETTA)) continue;
                    // BUG(original): the base_on_sea arm tests home_base, not base_id.
                    if (!home_dist) {
                        if (!port_to_port(home_base, search.base_id)) continue;
                    } else if (!base_on_sea(home_base, region)) {
                        continue;
                    }
                    search.score = Bases[search.base_id].population_size * Bases[search.base_id].population_size * 32
                        / (cursor_dist(x, y, Bases[search.base_id].x, Bases[search.base_id].y) + 1);
                    for (other_id = 0; other_id < GameDataStateStorage.fields_.vehicle_current_count_; other_id++) {
                        if (other_id == veh_id) continue;
                        if (Vehs[other_id].faction_id != faction_id) continue;
                        if (VehPrototypes[Vehs[other_id].proto_id].plan != PLAN_NAVAL_SUPERIORITY) continue;
                        if (cursor_dist(Vehs[other_id].x, Vehs[other_id].y, Bases[search.base_id].x, Bases[search.base_id].y) <= 2
                            || (Vehs[other_id].move_to_ai_type == '6'
                                && Vehs[other_id].waypoint_x[0] == Bases[search.base_id].x
                                && Vehs[other_id].waypoint_y[0] == Bases[search.base_id].y)) {
                            search.score /= 2;
                        }
                    }
                    if (search.score > best_score) {
                        best_score = search.score;
                        best_id = search.base_id;
                        go_to(veh_id, '6', Bases[search.base_id].x, Bases[search.base_id].y);
                    }
                }
                if (best_id >= 0
                    && cursor_dist(x, y, Bases[best_id].x, Bases[best_id].y) <= 1) {
                    Vehs[veh_id].order = ORDER_NONE;
                    goto choose_tactical_move;
                }
            }
        }
        if (Vehs[veh_id].order != ORDER_MOVE_TO
            && !((GameDataStateStorage.fields_.turn_current_num_ + veh_id) & 3)) {
            // 0x576ab9: open sea between a contested pair of land regions ('D').
            const unsigned char *base_counts = PlayersData[faction_id].region_total_bases;
            best_score = -9999;
            for (ty = 0; ty < MapLatitudeBounds; ty++) {
                for (tx = ty & 1; tx < MapLongitudeBounds; tx += 2) {
                    if (!is_ocean(tx, ty)) continue;
                    if (!home_dist) {
                        if (!base_on_sea(home_base, region_at(tx, ty))) continue;
                    } else if (region_at(tx, ty) != region) {
                        continue;
                    }
                    if (cursor_dist(x, y, tx, ty) < 8) continue;
                    for (other_id = 0; other_id < GameDataStateStorage.fields_.vehicle_current_count_; other_id++) {
                        if (Vehs[other_id].faction_id == faction_id && other_id != veh_id
                            && Vehs[other_id].waypoint_x[0] == tx
                            && Vehs[other_id].waypoint_y[0] == ty) {
                            goto next_map_tile;
                        }
                    }
                    search.score = 0;
                    for (spot = 9; spot < 81; spot++) {
                        ax = xrange(tx + RadiusOffsetX[spot]);
                        coord = ty + RadiusOffsetY[spot];
                        if (!on_map(ax, coord)) continue;
                        if (is_ocean(ax, coord)) continue;
                        // Check for a rival holding the opposite shore.
                        const int opposite_x = xrange(tx - RadiusOffsetX[spot]);
                        const int opposite_y = ty - RadiusOffsetY[spot];
                        if (!on_map(opposite_x, opposite_y)) continue;
                        if (is_ocean(opposite_x, opposite_y)) continue;
                        const int shore_region = region_at(ax, coord);
                        if (base_counts[shore_region] <= 1) continue;
                        target_region = region_at(opposite_x, opposite_y);
                        if (base_counts[target_region] > 1) continue;
                        for (owner = 1; owner < 8; owner++) {
                            if (owner != faction_id
                                && has_treaty(faction_id, owner, 0xC10)
                                && PlayersData[owner].region_total_bases[shore_region] <= 1
                                && PlayersData[owner].region_total_bases[target_region] > 1) {
                                search.score++;
                            }
                        }
                    }
                    if (search.score) {
                        // BUG(original): the divisor is not guarded against zero.
                        search.score = (search.score << 8) / vector_dist(x, y, tx, ty);
                        if (search.score > best_score) {
                            best_score = search.score;
                            go_to(veh_id, 'D', tx, ty);
                        }
                    }
next_map_tile:;
                }
            }
        }
    }
    // 0x576daf: explore unknown sea ('X').
    if (Vehs[veh_id].order == ORDER_MOVE_TO
        && (!(PlayersData[faction_id].flags & PFLAG_STRAT_SEARCH_OBJECTIVES)
            || stack_check(veh_id, STACK_COUNT, -1, -1, -1) != 1)) goto choose_tactical_move;
    if ((GameDataStateStorage.fields_.turn_current_num_ + veh_id) & 3) goto choose_tactical_move;
    best_score = -9999;
    for (ty = 0; ty < MapLatitudeBounds; ty++) {
        for (tx = ty & 1; tx < MapLongitudeBounds; tx += 2) {
            if (!is_known(tx, ty, faction_id)) continue;
            if (!is_ocean(tx, ty)) continue;
            if (!home_dist) {
                if (!base_on_sea(home_base, region_at(tx, ty))) continue;
            } else if (region_at(tx, ty) != region) {
                continue;
            }
            search.score = 0;
            if (PlayersData[faction_id].flags & PFLAG_STRAT_SEARCH_OBJECTIVES) {
                if (!(bit_at(tx, ty) & BIT_SUPPLY_REMOVE)) {
                    search.score = 1;
                    if ((bit_at(tx, ty) & BIT_FUNGUS)
                        && alt_at(tx, ty) >= ALT_OCEAN_SHELF) {
                        search.score = 2;
                    }
                    if (bit_at(tx, ty) & BIT_MONOLITH) search.score++;
                }
            }
            for (hint_or_count = 0; hint_or_count < 8; hint_or_count++) {
                ax = xrange(tx + VehMoveDeltaX[hint_or_count]);
                coord = ty + VehMoveDeltaY[hint_or_count];
                if (!on_map(ax, coord)) continue;
                if (PlayersData[faction_id].flags & PFLAG_STRAT_SEARCH_OBJECTIVES) {
                    if ((bit_at(ax, coord) & BIT_SUPPLY_REMOVE) && is_known(ax, coord, faction_id)) continue;
                } else {
                    if (is_known(ax, coord, faction_id)) continue;
                }
                search.score += 2;
                if (coord >= 2 && coord < MapLatitudeBounds - 3) search.score += NonpolarSiteBonus;
            }
            if (!search.score) continue;
            {
                int range_dist;
                if (home_base >= 0) {
                    range_dist = vector_dist(Bases[home_base].x, Bases[home_base].y, tx, ty);
                } else {
                    range_dist = vector_dist(x, y, tx, ty);
                }
                if (!range_dist) continue;
                int value = (search.score << 8) / range_dist;
                if (value > best_score) {
                    best_score = value;
                    go_to(veh_id, 'X', tx, ty);
                }
            }
        }
    }
choose_tactical_move:
    if (no_moves_or_policy) return 0;
    // Unbased ocean region: flag an adjacent sea tile as a goal.
    if (!triad && plan != PLAN_COLONIZATION
        && !PlayersData[faction_id].region_total_bases[region]
        && !(PlayersData[faction_id].region_flags[region] & 6)
        && PlayersData[faction_id].region_base_plan[region] > PLAN_DEFENSIVE
        && ((y > 0 && y < MapLatitudeBounds - 1) || plan == PLAN_ALIEN_ARTIFACT)) {
        for (hint_or_count = 0; hint_or_count < 8; hint_or_count++) {
            tx = xrange(x + VehMoveDeltaX[hint_or_count]);
            ty = y + VehMoveDeltaY[hint_or_count];
            // A continue test, not a guarded block with break: the image closes the
            // loop with `jl top; jmp out` (0x57715D), the rotated latch this gives
            // (the guarded form left an unrotated `jge out; jmp top`).
            if (!on_map(tx, ty)) continue;
            if (!is_ocean(tx, ty)) continue;
            // Laid out after the loop at 0x577161.
            add_goal(faction_id, 7, 1, tx, ty, -1);
            coast_goal = 1;
            break;
        }
    }
review_move_order:
    if (Vehs[veh_id].order == ORDER_MOVE_TO
        && (!get_proto_offense_rating(Vehs[veh_id].proto_id)
            || (Vehs[veh_id].moves_expended
                && speed(veh_id, false) > Rules.move_rate_roads
                && !plan && !triad))
        && !(Vehs[veh_id].state & VSTATE_ATTACKED_IN_FIELD)
        && cursor_dist(x, y, Vehs[veh_id].waypoint_x[0], Vehs[veh_id].waypoint_y[0]) > 1) {
        move_choice.best_dir = Paths.move(veh_id, faction_id);
        if (move_choice.best_dir >= 0) {
            tx = xrange(x + VehMoveDeltaX[move_choice.best_dir]);
            ty = y + VehMoveDeltaY[move_choice.best_dir];
            owner = zoc_sea(tx, ty, faction_id);
            if (owner == 1
                || (owner > 1
                    && has_treaty(faction_id, owner, DTREATY_VENDETTA)
                    && (plan != PLAN_INFO_WARFARE
                        || veh_moves(veh_id) - hex_cost(proto_id, faction_id, x, y, tx, ty, 0) < 1))) {
                if (!zoc_owner
                    || (plan != PLAN_INFO_WARFARE
                        && !get_proto_offense_rating(Vehs[veh_id].proto_id))) {
                    Vehs[veh_id].order = ORDER_NONE;
                }
                if (!zoc_owner) {
                    move_choice.best_dir = -1;
                    goto apply_best_dir;
                }
            }
        } else if (zoc_owner == 1) {
            Vehs[veh_id].order = ORDER_NONE;
            Vehs[veh_id].state &= 0xFCFFBDFF;
        }
    }
    if (Vehs[veh_id].order == ORDER_MOVE_TO && !move_choice.hostile_or_ocean && !stay) {
        if (!zoc_veh(x, y, faction_id)) goto finish_orders;
        if (cursor_dist(x, y, Vehs[veh_id].waypoint_x[0], Vehs[veh_id].waypoint_y[0]) == 1) {
            owner = anything_at(Vehs[veh_id].waypoint_x[0], Vehs[veh_id].waypoint_y[0]);
            if (owner >= 0 && owner != faction_id
                && !has_treaty(faction_id, owner, DTREATY_PACT)
                && Vehs[veh_id].move_to_ai_type != 'p') {
                Vehs[veh_id].order = ORDER_NONE;
            }
        }
        if (Vehs[veh_id].order == ORDER_MOVE_TO) keep_wp = 1;
    }
    // 0x577443: tactical scan of the nine tiles around the unit.
    best_score = -9999;
    best_fights = 0;
    // The Mac reads the assault mission at 0x288(r1) and stores the
    // exploration decision at 0x29c(r1). VC6 shares [ebp-0x98] between them.
    int explore;
    // The Windows scan reuses the spent hostile flag at [ebp-0x84] for
    // is_ocean. The Mac uses 0x308(r1) and r23 respectively (0x30134).
    int neighbor_dir;
    if (zoc_sea(x, y, faction_id) || keep_wp || assault || retreat || plan == PLAN_ALIEN_ARTIFACT) {
        explore = 0;
    } else {
        explore = 1;
    }
    scan_bias = rnd(9, "ENEMYBIAS");
    for (hint_or_count = 0; hint_or_count < 9; hint_or_count++) {   // 0x5774ac
        const int biased_direction = hint_or_count + scan_bias;
        i = biased_direction % 9;
        tx = xrange(x + RadiusOffsetX[i]);
        ty = y + RadiusOffsetY[i];
        if (on_map(tx, ty)) {
            if (!i && !zoc_owner && plan != PLAN_DEFENSIVE) continue;
            move_choice.hostile_or_ocean = is_ocean(tx, ty);
            other_id = stack_fix(veh_at(tx, ty));
            search.base_id = base_at(tx, ty);
            mask_or_region = region_at(tx, ty);
            if (triad == 1 && !move_choice.hostile_or_ocean) {
                // `owner` here is whatever 0x57728c/0x5773f9 or the previous
                // iteration last stored.
                if (other_id < 0 || owner == faction_id || !at_sea) continue;
            } else if (!at_sea && !move_choice.hostile_or_ocean && zoc_moved && !triad && other_id < 0
                       && !(VehPrototypes[Vehs[veh_id].proto_id].ability_flags & ABL_CLOAKED)
                       && VehPrototypes[Vehs[veh_id].proto_id].plan != PLAN_INFO_WARFARE
                       && zoc_move(tx, ty, faction_id)) {
                continue;
            }
            if (!get_proto_offense_rating(Vehs[veh_id].proto_id)
                && (other_id < 0 || !i)
                && search.base_id < 0
                && !(Vehs[veh_id].state & VSTATE_ATTACKED_IN_FIELD)) {
                owner = zoc_sea(tx, ty, faction_id);
                if (owner > 0) {
                    if (owner == 1) continue;
                    if (has_treaty(faction_id, owner - 1, DTREATY_PACT)
                        && has_treaty(faction_id, owner - 1, DTREATY_HAVE_SURRENDERED)) continue;
                    if (plan != PLAN_INFO_WARFARE
                        || (Vehs[veh_id].moves_expended
                            && veh_moves(veh_id) - hex_cost(proto_id, faction_id, x, y, tx, ty, 0) <= 0)) {
                        if (has_treaty(faction_id, owner - 1, DTREATY_VENDETTA)) continue;
                    }
                }
            }
            // falls through to 0x577720 (chunk 7)
            // ---- chunk 7: 0x577720-0x579208 ----
            // Tail of the nine-tile tactical scan (loop counter hint_or_count, tile index i,
            // candidate tile tx/ty), its post-scan, the shared order/waypoint tails and
            // the final path-safety check.
            // 0x577720 / 0x577723: one source point. The image's 3-byte instruction at
            // 0x577720 is the register reload of [ebp-0x50] for the paths that lost
            // ebx; the jumps to 0x577723 arrive with it loaded.
            search.score = rnd(6, "ENEMY3");
            if (move_choice.hostile_or_ocean && !triad) {
                if (!(search.base_id >= 0 && has_abil(Vehs[veh_id].proto_id, ABL_AMPHIBIOUS))) {
                    if (other_id < 0 || Vehs[other_id].faction_id != faction_id
                        || stack_check(other_id, STACK_FREE_BERTHS, -1, -1, -1) < 1
                        || Vehs[other_id].dmg_incurred
                               > VehPrototypes[Vehs[other_id].proto_id].reactor_id * 2)
                        continue;
                    if (plan == PLAN_ALIEN_ARTIFACT) {
                        search.score += ArtifactBoardingBonus;
                    } else {
                        if (plan == PLAN_COLONIZATION) {
                            if (PlayersData[faction_id].region_base_plan[region] != PLAN_NAVAL_TRANSPORT)
                                continue;
                            search.score += BoardingBonus;
                        } else {
                            if (plan == PLAN_TERRAFORMING)
                                continue;
                            if (!(PlayersData[faction_id].region_base_plan[region] == PLAN_NAVAL_TRANSPORT && plan < PLAN_DEFENSIVE)) {
                                if (PlayersData[faction_id].region_total_bases[region]
                                    || (PlayersData[faction_id].region_flags[region] & 6)
                                    || PlayersData[faction_id].region_base_plan[region] <= PLAN_DEFENSIVE)
                                    continue;
                            }
                            search.score += BoardingBonus;
                        }
                    }
                }
            }
            if (at_sea && !move_choice.hostile_or_ocean && !triad && !home_dist
                && !has_abil(Vehs[veh_id].proto_id, ABL_AMPHIBIOUS)
                && !stack_check(veh_id, STACK_PLAN, PLAN_NAVAL_TRANSPORT, -1, -1))
                continue;
            if (at_sea == move_choice.hostile_or_ocean && (Vehs[veh_id].state & VSTATE_HAS_FACING)
                && (!zoc_owner
                    || (zoc_owner > 1
                        && has_treaty(faction_id, zoc_owner - 1, DTREATY_PACT | DTREATY_TREATY | DTREATY_TRUCE)))) {
                if (!i) {
                    search.score -= StayPenalty;
                } else {
                    int turn;
                    if (Vehs[veh_id].facing - i + 1 < 0)
                        turn = i - Vehs[veh_id].facing - 1;
                    else
                        turn = Vehs[veh_id].facing - i + 1;
                    if (turn > 4)
                        turn = 8 - turn;
                    search.score -= turn * TurnStepPenalty;
                    if (turn == 4)
                        search.score -= ReversePenalty;
                }
            }
            if (plan == PLAN_ALIEN_ARTIFACT) {
                int coast = 0;
                if (zoc_veh(tx, ty, faction_id))
                    coast = -32;
                if (!is_coast(tx, ty, 0))
                    coast -= 32;
                if (!i && !coast) {
                    search.score += coast_goal ? 32 : 8;
                    base_find(tx, ty, faction_id);
                    if (BaseFindDist <= home_dist)
                        search.score += 8;
                }
                search.score += coast;
            } else if (coast_goal && !i) {
                search.score += 8;
            }
            if (PlayersData[faction_id].flags & PFLAG_STRAT_SEARCH_OBJECTIVES) {
                const unsigned int tile_bits = bit_at(tx, ty);
                if (!(tile_bits & 0x100000)) {
                    search.score += SupplyIntactBonus;
                    if ((tile_bits & 0x20) && alt_at(tx, ty) >= ALT_OCEAN_SHELF)
                        search.score += FungusTileBonus;
                    if (tile_bits & 0x2000)
                        search.score += MonolithTileBonus;
                }
            }
            owner = whose_territory(faction_id, tx, ty, 0, 0);
            if (owner >= 0 && owner != faction_id
                && VehPrototypes[Vehs[veh_id].proto_id].plan != PLAN_INFO_WARFARE
                && !has_treaty(faction_id, owner, 0xC10)) {
                if (has_agenda(faction_id, owner, DAGENDA_UNK_2)
                    || has_treaty(faction_id, owner, 0x100000))
                    continue;
                if (has_treaty(faction_id, owner, DTREATY_TRUCE))
                    search.score -= TrucePenalty;
                if (has_treaty(faction_id, owner, DTREATY_TREATY)) {
                    search.score -= TreatyPenalty;
                    if (!has_treaty(faction_id, owner, DTREATY_PACT)
                        && (at_sea || !has_treaty(faction_id, owner, DTREATY_WANT_REVENGE | DTREATY_WANT_TO_TALK)
                            || GameDataStateStorage.fields_.sunspot_duration_ > 0))
                        continue;
                }
            }
            if (retreat && plan == PLAN_DEFENSIVE && other_id >= 0 && owner == faction_id
                && zoc_veh(tx, ty, faction_id))
                search.score -= stack_check(veh_id, STACK_COUNT, -1, -1, -1) * 2;
            if (at_sea && !triad && home_dist) {
                // mask_or_region holds the candidate tile's region here (set in chunk 6).
                if (PlayersData[faction_id].region_base_plan[mask_or_region] == plan)
                    search.score += RegionPlanBonus;
                if (PlayersData[faction_id].region_base_plan[mask_or_region] != PLAN_NAVAL_TRANSPORT)
                    search.score += RegionPlanBonus;
                base_find(tx, ty);
                search.score += BaseProximityBonus - BaseFindDist;
                search.score -= stack_check(other_id, STACK_COUNT, -1, -1, -1);
            }
            if (goody_at(tx, ty)) {
                if (plan == PLAN_NAVAL_TRANSPORT && stack_check(veh_id, STACK_COUNT, -1, -1, -1) > 1)
                    continue;
                search.score += 99;
            }
            if (!at_sea && !move_choice.hostile_or_ocean && region != mask_or_region
                && PlayersData[faction_id].region_total_bases[region]) {
                if (!get_proto_offense_rating(Vehs[veh_id].proto_id)) {
                    if (plan != PLAN_COLONIZATION)
                        continue;
                    if (PlayersData[faction_id].region_best_site[region])
                        continue;
                } else if (plan != PLAN_RECONNAISANCE) {
                    if (region_plan <= PLAN_DEFENSIVE || (PlayersData[faction_id].region_flags[region] & 0x20))
                        continue;
                }
            }
            if (!explore || !state_4000) {
                no_moves_or_policy = retreat ? 2 : plan;   // the scoring policy, one ?: as the Mac (0x309C0-0x309CC)
                int friendly = other_id >= 0
                    && (Vehs[other_id].faction_id == faction_id
                        || has_treaty(faction_id, Vehs[other_id].faction_id, DTREATY_PACT));
                if (!i)
                    if (stack_check(other_id, STACK_COUNT, other_id, -1, -1) == 1)
                        friendly = 0;
                // BUG(original): Vehs[other_id] is read even when other_id < 0.
                if (at_sea && !triad && no_moves_or_policy != 8
                    && Vehs[other_id].faction_id == faction_id) {
                    if (stack_check(other_id, STACK_PLAN, PLAN_COLONIZATION, -1, -1))
                        search.score += 8;
                    if (no_moves_or_policy <= 1 || no_moves_or_policy == 11) {
                        if (PlayersData[faction_id].region_flags[mask_or_region] & 0x20)
                            search.score += RegionFlagBonus;
                        if (PlayersData[faction_id].region_flags[mask_or_region] & 0x40)
                            search.score += RegionFlagBonus;
                    }
                }
                switch (no_moves_or_policy) {
                case 0:
                    if (friendly && !explore)
                        search.score += stack_check(other_id, STACK_PLAN, PLAN_DEFENSIVE, -1, -1) * SupportWeight;
                    search.score -= stack_check(other_id, STACK_PLAN, PLAN_OFFENSIVE, -1, -1) * CrowdingPenalty;
                    search.score -= hex_cost(proto_id, faction_id, x, y, tx, ty, 0) / Rules.move_rate_roads;
                    break;
                case 1:
                    if (zoc_veh(tx, ty, faction_id))
                        search.score += defense_value(faction_id, tx, ty, veh_id, -1) * ZocDefenseWeight;
                    break;
                case 2:
                    if (zoc_veh(tx, ty, faction_id))
                        search.score += defense_value(faction_id, tx, ty, veh_id, -1) * ZocDefenseWeight;
                    if (friendly && !explore) {
                        // Two statements: the image adds the *4 term before the second call
                        // (0x577EDC) and subtracts the *2 term after it (neg/lea).
                        search.score += stack_check(other_id, STACK_PLAN, PLAN_OFFENSIVE, -1, -1) * SupportWeight;
                        search.score -= stack_check(other_id, STACK_PLAN, PLAN_DEFENSIVE, -1, -1) * CrowdingPenalty;
                    }
                    break;
                case 3:
                    search.score -= hex_cost(proto_id, faction_id, x, y, tx, ty, 0) / Rules.move_rate_roads;
                    break;
                case 6:
                    search.score += stack_check(other_id, STACK_PLAN, PLAN_NAVAL_TRANSPORT, -1, -1) * SupportWeight;
                    search.score -= stack_check(other_id, STACK_PLAN, PLAN_NAVAL_SUPERIORITY, -1, -1) * CrowdingPenalty;
                    break;
                case 7:
                    if (!explore)
                        search.score += stack_check(other_id, STACK_PLAN, PLAN_NAVAL_SUPERIORITY, -1, -1) * SupportWeight;
                    search.score -= stack_check(other_id, STACK_PLAN, PLAN_NAVAL_TRANSPORT, -1, -1) * TransportCrowdingPenalty;
                    break;
                case 8:
                    if (at_sea && zoc_sea(tx, ty, faction_id))
                        continue;
                    if (owner >= 0 && owner != faction_id
                        && has_treaty(faction_id, owner, DTREATY_PACT | DTREATY_TREATY)
                        && Vehs[veh_id].order != ORDER_MOVE_TO)
                        search.score -= 16;
                    if (at_sea && PlayersData[faction_id].region_base_plan[mask_or_region] == PLAN_COLONIZATION) {
                        search.score += Continents[mask_or_region].open_terrain + 16;
                        if (!(PlayersData[faction_id].region_flags[mask_or_region] & 0x20))
                            search.score += 8;
                        if (!(PlayersData[faction_id].region_flags[mask_or_region] & 0x10))
                            search.score += 16;
                    }
                    break;
                case 11:
                    if (friendly)
                        search.score += stack_check(other_id, STACK_DEFENDERS, -1, -1, -1) * 2;
                    break;
                }
                if (alt_at(tx, ty) > alt_at(x, y) && (Rules.combat_pct_atk_higher_elev || Rules.combat_pen_pct_atk_lwr_elev))
                    search.score += 2;
            }
            fights = 0;   // combat flag for this candidate
            if (other_id >= 0) {
                owner = Vehs[other_id].faction_id;
                if (triad == 2
                    && Chassis[VehPrototypes[Vehs[veh_id].proto_id].chassis_id].range
                    && Vehs[veh_id].terraforming_turns && Vehs[veh_id].order == ORDER_MOVE_TO
                    && (Vehs[veh_id].waypoint_x[0] != tx || Vehs[veh_id].waypoint_y[0] != ty))
                    continue;
                if (stack_check(other_id, STACK_COUNT, -1, -1, -1) == 1
                    && !has_treaty(faction_id, owner, DTREATY_PACT | DTREATY_VENDETTA)
                    && VehPrototypes[Vehs[other_id].proto_id].plan == PLAN_ALIEN_ARTIFACT
                    && get_proto_offense_rating(Vehs[veh_id].proto_id)
                    && search.base_id < 0) {
                    if (has_treaty(faction_id, owner, DTREATY_WANT_REVENGE)
                        || whose_territory(faction_id, tx, ty, 0, 0) == faction_id
                        || rnd(2, "ENEMYMISC")) {
                        fights = 1;
                        search.score += 8;
                    } else {
                        continue;
                    }
                } else if (plan == PLAN_INFO_WARFARE && owner == faction_id) {
                    // own probe team target: no combat score
                } else if (plan == PLAN_INFO_WARFARE && stack_check(other_id, STACK_PLAN, PLAN_INFO_WARFARE, -1, -1)
                           && (!has_treaty(faction_id, owner, DTREATY_PACT)
                               || !has_treaty(faction_id, owner, DTREATY_HAVE_SURRENDERED))) {
                    fights = 1;
                    int odds = battle_fight(veh_id, i - 1, 0, 0, &other_id);
                    if (whose_territory(faction_id, tx, ty, 0, 0) == faction_id)
                        odds *= 2;
                    else if (search.base_id < 0 && has_treaty(faction_id, owner, DTREATY_PACT | DTREATY_TREATY | DTREATY_TRUCE))
                        odds /= 2;
                    if (odds >= 8)
                        search.score += odds;
                    else if (search.base_id < 0)
                        continue;
                } else if (owner != faction_id
                           && !has_treaty(faction_id, owner, DTREATY_PACT)) {
                    if (at_sea && !move_choice.hostile_or_ocean && triad == 1 && !can_arty(proto_id, 1))
                        continue;
                    if (stack_check(other_id, STACK_COUNT, -1, -1, -1) == 1
                        && VehPrototypes[Vehs[other_id].proto_id].plan == PLAN_INFO_WARFARE
                        && has_treaty(faction_id, Vehs[other_id].faction_id, DTREATY_TREATY | DTREATY_TRUCE)
                        && whose_territory(faction_id, Vehs[other_id].x, Vehs[other_id].y, 0, 0)
                               == faction_id) {
                        search.score += 99;
                        fights = 1;
                    } else {
                        if (plan == PLAN_NAVAL_TRANSPORT) {
                            if (stack_check(veh_id, STACK_COUNT, -1, -1, -1) > 1)
                                continue;
                        } else if (plan >= PLAN_COLONIZATION && plan != PLAN_INFO_WARFARE) {
                            continue;
                        }
                        if (at_sea && !triad && !has_abil(Vehs[veh_id].proto_id, ABL_AMPHIBIOUS))
                            continue;
                        if (stack_check(other_id, STACK_TRIAD, TRIAD_AIR, -1, -1)
                            && !has_abil(Vehs[veh_id].proto_id, ABL_AIR_SUPERIORITY) && search.base_id < 0
                            && !(MapTiles[(tx >> 1) + ty * MapLongitude].bit & BIT_AIRBASE)
                            && !stack_check(other_id, STACK_ABILITY, ABL_CARRIER, -1, -1))
                            continue;
                        if (plan == PLAN_INFO_WARFARE) {
                            if (stack_check(other_id, STACK_COUNT, -1, -1, -1) > 1)
                                continue;
                            if (base_who(Vehs[other_id].x, Vehs[other_id].y) >= 0)
                                continue;
                            int vehicles = GameDataStateStorage.fields_.vehicle_current_count_;
                            if (!probe(veh_id, -1, other_id, 1))
                                continue;
                            if (vehicles != GameDataStateStorage.fields_.vehicle_current_count_)
                                return 1;
                            best_score = 999;
                            best_fights = 1;
                            move_choice.best_dir = i - 1;
                            continue;
                        }
                        if (!get_proto_offense_rating(Vehs[veh_id].proto_id))
                            continue;
                        if (!has_treaty(faction_id, owner, 0x810))
                            continue;
                        fights = 1;
                        int odds = battle_fight(veh_id, i - 1, 0, 0, &other_id);
                        if (defend
                            || (veh_moves(veh_id) < Rules.move_rate_roads && proto_id != BSC_MIND_WORMS)
                            || (!home_dist && plan >= PLAN_COMBAT)) {
                            int reverse = battle_fight(other_id, (i + 3) & 7, 0, 0, 0);
                            if (reverse) {
                                if ((4 - (defend ? defend + 1 : 0)) * reverse < odds * 4
                                    || reverse < 8 || odds < defend + 6)
                                    continue;
                            } else if (stack_check(veh_id, STACK_COUNT, -1, -1, -1) == 1
                                       && VehPrototypes[Vehs[other_id].proto_id].plan != PLAN_INFO_WARFARE) {
                                continue;
                            }
                        }
                        odds = compute_odds(odds, faction_id, veh_id, other_id, search.base_id);
                        if (!owner && (home_base < 0 || !Bases[home_base].eco_damage)
                            && Vehs[other_id].order_auto_type != faction_id) {
                            if (PlayersData[faction_id].soc_effect_active.values_[SocialEffect::PLANET] > 2)
                                odds *= 8;
                            else
                                odds *= 2;
                        }
                        if (odds < 8)
                            continue;
                        search.score += odds;
                    }
                }
            } else {
                if (search.base_id >= 0 && Bases[search.base_id].faction_id_current != faction_id
                    && !has_treaty(faction_id, owner, DTREATY_PACT)) {
                    if (plan == PLAN_INFO_WARFARE
                        && !(VehPrototypes[Vehs[veh_id].proto_id].ability_flags & ABL_ALGO_ENHANCEMENT)
                        && has_project(SP_HUNTER_SEEKER_ALGO, Bases[search.base_id].faction_id_current))
                        continue;
                    if (has_treaty(faction_id, owner, DTREATY_PACT | DTREATY_TREATY | DTREATY_TRUCE)
                        && !has_treaty(faction_id, owner, 0x800)) {
                        if (!has_treaty(faction_id, owner, DTREATY_WANT_REVENGE))
                            continue;
                        if (has_treaty(faction_id, owner, DTREATY_TREATY)
                            && (int)rnd(6, "ENEMY4")
                                   - PlayersData[faction_id].ai_fight
                               > reputation(owner, faction_id))
                            continue;
                    }
                    if (!get_proto_offense_rating(Vehs[veh_id].proto_id))
                        continue;
                    fights = 1;
                    search.score += 9999;
                }
                if ((map_loc(tx, ty)->bit & BIT_MONOLITH) && want_monolith(veh_id))
                    search.score += 99;
            }
            // Exploration bonus along the ray through the candidate tile.
            if ((explore || state_4000) && i
                && (triad == 2 || move_choice.hostile_or_ocean == (triad == 1))) {
                if (state_4000) {
                    base_find(tx, ty, faction_id);
                    search.score += BaseFindDist * ExploreDistanceWeight;
                }
                // The ray step is j (image home -0x30, 0x5788B0..0x578AB9).
                for (j = 0; j < 8; j++) {
                    // ray_x/ray_y: the ray tile (image slots -0x4c/-0x60, packed with
                    // own_ground and tile_owner).
                    ray_x = xrange(tx + RadiusOffsetX[i] * j);
                    ray_y = ty + RadiusOffsetY[i] * j;
                    if (!on_map(ray_x, ray_y))
                        continue;
                    if (triad != 2
                        && is_ocean(ray_x, ray_y) != (triad == 1))
                        continue;
                    for (ray_dir = 0; ray_dir < 8; ray_dir++) {
                        int nx = xrange(ray_x + VehMoveDeltaX[ray_dir]);
                        int ny = ray_y + VehMoveDeltaY[ray_dir];
                        if (!on_map(nx, ny))
                            continue;
                        if (PlayersData[faction_id].flags & PFLAG_STRAT_SEARCH_OBJECTIVES) {
                            if (!(bit_at(nx, ny) & BIT_SUPPLY_REMOVE)) {
                                search.score += SupplyIntactBonus;
                                if ((bit_at(nx, ny) & BIT_FUNGUS) && alt_at(nx, ny) >= ALT_OCEAN_SHELF)
                                    search.score += FungusTileBonus;
                                if (bit_at(nx, ny) & BIT_MONOLITH)
                                    search.score += MonolithTileBonus;
                            }
                        }
                        if (!is_known(nx, ny, faction_id)) {
                            search.score += state_4000 * 2 + 2;
                            if (triad == 1 && !is_ocean(nx, ny)
                                && !PlayersData[faction_id].region_total_bases[region_at(nx, ny)])
                                search.score += UnsettledLandBonus;
                        }
                        if (goody_at(nx, ny))
                            search.score += state_4000 * 2 + 2;
                        if (plan == PLAN_COLONIZATION) {
                            owner = whose_territory(faction_id, nx, ny, 0, 0);
                            if (owner >= 0 && owner != faction_id
                                && has_treaty(faction_id, owner, DTREATY_PACT | DTREATY_TREATY))
                                search.score -= ForeignTilePenalty;
                        }
                    }
                }
            }
            if (search.score > best_score) {
                best_score = search.score;
                move_choice.best_dir = i - 1;
                best_fights = fights;   // combat flag of the best candidate
            }
        }
    }   // nine-tile scan, opened in chunk 6 at 0x5774ac
    // Post-scan, in the Mac's text order (0x3194C-0x31BFC): the artillery
    // search holds its DESTROY 2 arm and falls into the shared 'x' join.
    if (best_fights) {
        if (planet_buster(veh_id)) {
            move_choice.best_dir = -1;
            Vehs[veh_id].order = ORDER_NONE;
        }
    } else {
        if (stay) {
            move_choice.best_dir = -1;
            Vehs[veh_id].order = ORDER_NONE;
        }
        if (keep_wp && Vehs[veh_id].order == ORDER_MOVE_TO)
            goto finish_orders;
        if (can_arty(proto_id, 1) && !Vehs[veh_id].order
            && (triad == 1 || !is_ocean(x, y) || !near_dist)) {
            for (int spot = 0; spot < 25; spot++) {
                tx = xrange(x + RadiusOffsetX[spot]);
                ty = y + RadiusOffsetY[spot];
                if (!on_map(tx, ty))
                    continue;
                if (is_ocean(tx, ty))
                    continue;
                if (anything_at(tx, ty) >= 0)
                    continue;
                {
                    int terr = whose_territory(faction_id, tx, ty, 0, 0);
                    if (terr < 0) continue;
                    if (terr == faction_id) continue;
                    if (!has_treaty(faction_id, terr, DTREATY_VENDETTA))
                        continue;
                }
                {
                    // As at 0x56F522: `[ebx+eax+K]` twice (0x578CDB, 0x578CE5).
                    home_base = region_at(tx, ty);
                    if (PlayersData[faction_id].region_total_bases[home_base]
                        && PlayersData[faction_id].region_base_plan[home_base] != PLAN_DEFENSIVE
                        && !triad)
                        continue;
                }
                if ((map_loc(x, y)->bit & BIT_BASE_RADIUS) && (map_loc(x, y)->bit & (BombardableImprovements | BIT_ROAD))) {
                    if (nearby.remote_own) {
                        log_say("Auto sending DESTROY2 message", veh_id, tx, ty);
                        message_data(0x2413, veh_id, tx, ty, 0, 0);
                        NetDaemonNet.await_exec(1);
                        return 1;
                    }
                    log_say("Enemy doing ARTY DESTROY 2", veh_id, tx, ty);
                    action_destroy(veh_id, 0, tx, ty);
                    return 1;
                }
            }
        }
    }
    Vehs[veh_id].move_to_ai_type = 'x';
apply_best_dir:
    // One join: the image's 0x578B29 entry is only the paths that already hold the vehicle
    // offset in esi skipping its reload.
    if (move_choice.best_dir < 0) {
drop_move_order:
        Vehs[veh_id].state &= ~VSTATE_HAS_FACING;
        Vehs[veh_id].order = ORDER_NONE;
        goto finish_orders;
    }
    tx = xrange(x + VehMoveDeltaX[move_choice.best_dir]);
    ty = y + VehMoveDeltaY[move_choice.best_dir];
    Vehs[veh_id].order = ORDER_AI_MOVE_TO;
    Vehs[veh_id].waypoint_x[0] = tx;
    Vehs[veh_id].waypoint_y[0] = ty;
    goto finish_orders;
finish_orders:
    if (Vehs[veh_id].order < 0x18)
        Vehs[veh_id].state &= ~VSTATE_HAS_FACING;
    if (!Vehs[veh_id].order || Vehs[veh_id].order == ORDER_HOLD) {
        if (triad == 2 && home_dist && !(map_loc(x, y)->bit & BIT_AIRBASE)) {
            action_home(veh_id, 0);
        } else {
            Vehs[veh_id].order =
                (((1 << faction_id) & GameDataStateStorage.fields_.lock_masks_.human_mask_)
                 && !(Vehs[veh_id].state & VSTATE_AUTOMATED)) ? 0 : 2;
            veh_skip(veh_id);
        }
    }
    if (Vehs[veh_id].order == ORDER_MOVE_TO && Vehs[veh_id].waypoint_x[0] == x
        && Vehs[veh_id].waypoint_y[0] == y) {
        Vehs[veh_id].order = ORDER_NONE;
        veh_skip(veh_id);
    }
    if ((Vehs[veh_id].order == ORDER_MOVE_TO || Vehs[veh_id].order == ORDER_AI_MOVE_TO)
        && (plan == PLAN_TERRAFORMING || plan == PLAN_COLONIZATION)) {
        // Mac twin (2000): one dir flag; a threatening neighbour clears it,
        // and a cleared dir drops the order at the shared exit.
        int dir = Paths.move(veh_id, (Vehs[veh_id].order & 0x40) ? -1 : Vehs[veh_id].faction_id);
        if (dir >= 0) {
            tx = xrange(x + VehMoveDeltaX[dir]);
            ty = y + VehMoveDeltaY[dir];
            if (base_who(tx, ty) < 0) {
                // The image keeps this counter in the dead veh_id parameter slot.
                for (neighbor_dir = 0; neighbor_dir < 8; neighbor_dir++) {
                    neighbor_x = xrange(tx + VehMoveDeltaX[neighbor_dir]);
                    neighbor_y = ty + VehMoveDeltaY[neighbor_dir];
                    if (!on_map(neighbor_x, neighbor_y))
                        continue;
                    if (is_ocean(neighbor_x, neighbor_y) != is_ocean(tx, ty))
                        continue;
                    if (cursor_dist(neighbor_x, neighbor_y, x, y) <= 1)
                        continue;
                    other_id = stack_fix(veh_at(neighbor_x, neighbor_y));
                    if (other_id < 0 || Vehs[other_id].faction_id == faction_id
                        || !has_treaty(faction_id, Vehs[other_id].faction_id, DTREATY_VENDETTA))
                        continue;
                    if (Weapon[VehPrototypes[Vehs[other_id].proto_id].weapon_id].offense_rating
                        || stack_check(other_id, STACK_DEFENDERS, -1, -1, -1)) {
                        dir = -1;
                        break;
                    }
                }
            }
        }
        if (dir < 0) {
            Vehs[veh_id].order = ORDER_NONE;
        }
    }
    return 0;
}

// ---------------------------------------------------------------------------
// THE ENEMY AI MOVE DRIVER (0x00579240 / 0x00579510), homed 2026-09-06 in
// general.cpp and moved beside enemy_move, its translation unit, 2026-11-07.
//
// enemy_turn sweeps the vehicle table ten times, once per priority band, and
// hands each of the faction's vehicles to enemy_veh; enemy_veh drives one
// vehicle's move and reports whether the turn moved on.
// ---------------------------------------------------------------------------

// RECOVERY_LITERAL: v1 0x0068EAFC 0x0068EB0F $SG64638 0x00579240
// RECOVERY_LITERAL: v1 0x0068EB10 0x0068EB25 $SG64645 0x00579240
// RECOVERY_LITERAL: v1 0x0068EB28 0x0068EB36 $SG64648 0x00579240
// ORIGINAL: 0x00579240 ?enemy_veh@@YAHH@Z 0x00579240-0x005794C8 BYTE_EXACT
// LEVER (2026-11-07, enemy TU): byte-exact once (1) the faction is an int
//        local passed through two identity switches before zoc_any - the
//        image's two jump tables at 0x5794C8/0x5794E8 are exactly what VC6
//        emits for `switch (f) { case 0: f = 0; break; ... case 7: f = 7; }`
//        written twice; (2) the moves test is `!veh_moves(veh_id)`, the
//        clamped 0..999 inline; (3) the local-turn branch and the AI branch
//        are an if/else falling into one `return 0`; (4) the action and state
//        logs share one 8-byte buffer.
// TRIED: `Veh *veh = &Vehs[veh_id]` - the image never materialises the array
//        base, it folds 0x9528xx into every access displacement and keeps only
//        `unit_id * sizeof(Veh)` live in edi; a pointer local puts the base in
//        the register and the field offset in the displacement instead, so
//        every member access disagrees. The array spelling `Vehs[unit_id].f`
//        is what is here.
// TRIED: reassigning the parameter (the image reuses [ebp+8] for the
//        local-faction flag, so it must have done) - no change, still 4/208
//        with the same push/mov order, so the readable named local stays.
// LEVER: not reproduced - the image's two jump tables on the faction id are
//        32 instructions that both map 0..7 onto themselves (identity, so no
//        source computes anything) and this body has nothing where they are.
//        Everything else is register placement: image `mov ebx,[ebp+8]` /
//        ours `push esi; push edi; mov edi,[ebp+8]`, and the base-fold above.
int __cdecl enemy_veh(int veh_id) {
    int faction_id = Vehs[veh_id].faction_id;
    BOOL is_local_turn;
    if (faction_id == ConsoleGlobal.faction_id_ && IsMultiplayerNet != 0) {
        is_local_turn = true;
    } else {
        is_local_turn = false;
    }

    if (IsMultiplayerNet != 0) {
        NetDaemonNet.action_mode_ = 3;
    }

    do_all_non_input();

    // Two identity switches on the faction, as the image's two jump tables
    // at 0x005794C8 and 0x005794E8 have them. Nothing is computed.
    switch (faction_id) {
    case 0: faction_id = 0; break;
    case 1: faction_id = 1; break;
    case 2: faction_id = 2; break;
    case 3: faction_id = 3; break;
    case 4: faction_id = 4; break;
    case 5: faction_id = 5; break;
    case 6: faction_id = 6; break;
    case 7: faction_id = 7; break;
    }
    switch (faction_id) {
    case 0: faction_id = 0; break;
    case 1: faction_id = 1; break;
    case 2: faction_id = 2; break;
    case 3: faction_id = 3; break;
    case 4: faction_id = 4; break;
    case 5: faction_id = 5; break;
    case 6: faction_id = 6; break;
    case 7: faction_id = 7; break;
    }

    if (Vehs[veh_id].moves_expended == 0
            || Vehs[veh_id].order != ORDER_MOVE_TO
            || VehPrototypes[Vehs[veh_id].proto_id].plan == PLAN_NAVAL_TRANSPORT
            || (Vehs[veh_id].state & VSTATE_EXPLORE)
            || zoc_any(Vehs[veh_id].x, Vehs[veh_id].y, faction_id) != 0) {

    if (enemy_move(veh_id) != 0) {
        return 1;
    }

    if (!veh_moves(veh_id)) {
        if (IsMultiplayerNet != 0) {
            log_say("Enemy Vehicle DONE", veh_id, 0, 0);
        }
        if (is_local_turn) {
            synch_veh(veh_id);
            NetDaemonNet.await_synch();
            NetDaemonNet.unlock_veh();
        }
        return 1;
    }

    }
    if (is_local_turn) {
        synch_veh(veh_id);
        NetDaemonNet.await_synch();
        if (NetDaemonNet.action(veh_id, 1) != 0) {
            return 1;
        }
    } else {
        char message[8];
        if (IsMultiplayerNet != 0) {
            clear(message);
            say_num(message, veh_id);
            log_say("Enemy Vehicle ACTION", message, Vehs[veh_id].order,
                    Vehs[veh_id].waypoint_x[0], Vehs[veh_id].waypoint_y[0]);
        }

        if (action(veh_id) == 0) {
            veh_skip(veh_id);
        }

        if (IsMultiplayerNet != 0) {
            message[0] = Vehs[veh_id].move_to_ai_type;
            message[1] = 0;
            log_say("Enemy Vehicle", message, veh_id, Vehs[veh_id].x,
                    Vehs[veh_id].y);
        }
    }

    return 0;
}

// ORIGINAL: 0x00579510 ?enemy_turn@@YAHH@Z 0x00579510-0x00579769 BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned 0x00579643-0x00579687 routes priorities7..9 around the DROP_POD, plan4 and unk_1==0x15 filters used by priorities0..6; priority8 alone then requires plan7 and nonzero faction at0x0057968A-0x005796A5.", "Original rejected priority8 paths jump0x005795A7 to decrement the vehicle index and pointer; the for-loop increment clause preserves this tail for continue as well as ordinary completion."], "reason": "Preserve original enemy-turn early-band filters, late-band bypass and common descending-vehicle tail."}
// symbol    ?enemy_turn@@YAXH@Z
// LEVER: void, not the catalogue's int - the body's only `ret` leaves eax
//        holding whatever the last address calculation left there
//        (`faction_id * 0x20CC`, from the PlayersData store), not a return
//        value. See the same recast on 0x00579510's archived transcription.
// TRIED: `bool matched` locals - the image has no such variable. Each band
//        ends in two bare jumps (one to the matched point 0x579648, one to the
//        next-vehicle tail), with no setcc and no store, so a `matched`
//        local costs a `setne al; test al,al` pair the image does not have.
//        Faithful source here would be goto-per-band, which this pass did not
//        spend the budget on: the body is 12/184 on register placement alone.
// TRIED: `Veh *veh` across the sweep - the image keeps exactly one such
//        pointer (esi, `sub esi,0x34`), this tree spills a second to
//        [ebp-0xc], so the frame is 0xc against the image's 8.
// LEVER (2026-11-07, enemy TU): 0.77 -> 0.854 with `continue` per band (no
//        `matched`), Vehs[veh_id] instead of a pointer, `!veh_moves(veh_id)`
//        for the moves test, and turns_spent declared before the
//        `veh_id >= 0` test, which gives the image's registers (veh_id ebx,
//        priority and turns_spent in the frame).
// LEVER (2026-11-10): the move loop is `while (1)` with the sentry test as
//        its first break; `while (order != SENTRY)` rotates the test to the
//        bottom and `for (;;)` does not lay the tail out after band 1.
void __cdecl enemy_turn(int faction_id) {
    for (int priority = 0; priority < 10; priority++) {
        for (int veh_id = GameDataStateStorage.fields_.vehicle_current_count_ - 1;
                veh_id >= 0; veh_id--) {
            if (veh_id >= GameDataStateStorage.fields_.vehicle_current_count_
                    || Vehs[veh_id].faction_id != faction_id) {
                continue;
            }
            if (priority == 0) {
                if (!can_arty(Vehs[veh_id].proto_id, 1)) {
                    continue;
                }
            } else if (priority == 1) {
                if (VehPrototypes[Vehs[veh_id].proto_id].plan != PLAN_DEFENSIVE) {
                    if (VehPrototypes[Vehs[veh_id].proto_id].plan != PLAN_NAVAL_TRANSPORT
                            || !stack_check(veh_id, STACK_TRIAD, TRIAD_LAND, -1, -1)) {
                        continue;
                    }
                }
            } else if (priority == 2) {
                if (get_triad(veh_id)
                        != priority
                        || VehPrototypes[Vehs[veh_id].proto_id].plan == PLAN_AIR_SUPERIORITY) {
                    continue;
                }
            } else if (priority == 3) {
                if (VehPrototypes[Vehs[veh_id].proto_id].plan != PLAN_COMBAT) {
                    continue;
                }
            } else if (priority == 4) {
                if (Vehs[veh_id].dmg_incurred) {
                    continue;
                }
            }
            if (priority < 7) {
                if (has_abil(Vehs[veh_id].proto_id, ABL_DROP_POD)
                        || VehPrototypes[Vehs[veh_id].proto_id].plan == PLAN_AIR_SUPERIORITY
                        || VehPrototypes[Vehs[veh_id].proto_id].category == 0x15) {
                    continue;
                }
            }
            if (priority == 8
                    && (VehPrototypes[Vehs[veh_id].proto_id].plan != PLAN_NAVAL_TRANSPORT || !faction_id)) {
                continue;
            }
            int turns_spent = 0;
            if (veh_id >= 0) {
                while (1) {
                    if (Vehs[veh_id].order == ORDER_SENTRY_BOARD) {
                        break;
                    }
                    if ((priority != 8 || turns_spent != 0) && !veh_moves(veh_id)) {
                        break;
                    }
                    const int veh_count_before = GameDataStateStorage.fields_.vehicle_current_count_;
                    if (enemy_veh(veh_id) != 0
                            || veh_count_before != GameDataStateStorage.fields_.vehicle_current_count_) {
                        break;
                    }
                    if (Vehs[veh_id].order != ORDER_MOVE_TO
                            && get_triad(veh_id) != TRIAD_AIR) {
                        turns_spent++;
                    }
                    turns_spent++;
                    if (turns_spent > 0x20) {
                        veh_skip(veh_id);
                    }
                }
            }
        }
    }

    PlayersData[faction_id].flags &= ~PFLAG_TERRITORY_COMPLAINT;
}

/*
Purpose: Calculate a random value within the provided bounds. The unused 2nd parameter was possibly 
         meant to have the random value append to it.
// ORIGINAL: 0x00579770 ?rnd@@YAHHPAD@Z 0x00579770-0x00579790 BYTE_EXACT
// LEVER: ternary flipped to a guard-clause `if (bounds - 1 <= 0) return 0;`
//        then fall through to `return rand() % bounds;` - the image jumps
//        TO the rand() work and falls through to the early return.
// symbol    ?rnd@@YAIHPAD@Z
// size      32 bytes
// prototype int (__cdecl ?rnd@@YAHHPAD@Z)(int seed, int8*)
// callers   2   call targets   1
// kind      game
// flags     frame;sp_ready;purged_ok
// calls     0x0064601D
Return Value: Bounded random value
Status: Complete
*/
// body libs/jackal/crt_random.h
// BODY IN crt_random.h, as `MEASURED inline`.

/*
Purpose: Calculate the distance between two x coordinates with handling for round maps.
// ORIGINAL: 0x00579790 ?x_dist@@YAHHH@Z 0x00579790-0x005797C7 BYTE_EXACT
// body      game/map.h
// size      55 bytes
// prototype 
// callers   1   call targets   1
// kind      game
// flags     frame;hidden;sp_ready;purged_ok
// calls     0x00644F3A
Return Value: Distance
Status: Complete
*/
// BODY IN map.h, as `MEASURED inline`: the image writes it out at
// some call sites and calls it at others, and a .cpp definition is only ever
// one of those. The marker stays here because that is where the catalogue
// reads it.
// LEVER: `!(MapIsFlat & 1)`, not `!MapIsFlat` - same idiom as xrange
//        (0x0048BEE0) - took the best flag set (/O2 /Oi- /Gy /GR- /Oy- /GX)
//        from 14/21 to 16/21 (still 0.923 similar - the raw count moved, the
//        rounded ratio didn't).
// TRIED: remaining gap (best flag set, 18 instructions here vs the
//            image's 21) is a trailing `mov ecx, eax` the image emits right
//            before `pop ebp; ret` that this tree's `return dist;` never
//            produces - same register-caching family as vector_dist
//            (0x005A5910)'s note on this same function. Not chased further.
// LEVER (2026-11-07): the round-map arm as a ternary,
//        `return dist > (int)MapLongitude ? MapLongitudeBounds - dist : dist;`
//        inside `if (!(MapIsFlat & 1))`, gives the trailing `mov ecx, eax`
//        and is byte-exact; it also made scan_airdrop_threats exact and no x_dist
//        caller in the 17 files that use it lost a match.

// ORIGINAL: 0x005797D0 ?site_at@@YAHHHH@Z 0x005797D0-0x00579832 FILE BYTE_EXACT
// TRIED: single combined expression and explicit temp reads of the first two parameters both match 44 of 46 mnemonics at 98 of 98 bytes; VC6 interleaves the push/mov prologue differently (push, push, mov, mov instead) - register scheduling, not logic
// working copy - scaffold materialised by --work
// size      98 bytes
// prototype 
// callers   1   call targets   2
// kind      game
// flags     frame;sp_ready;purged_ok
// calls     0x00591B50 0x005C4FD0
// body game/map.h
// BODY IN map.h, as `MEASURED inline`.

/*
Purpose: Check whether a faction can see the specified tile.
// ORIGINAL: 0x00579840 ?is_known@@YAHHHH@Z 0x00579840-0x00579896 BYTE_EXACT
// size      86 bytes
// prototype int (__cdecl ?is_known@@YAHHHH@Z)(int xCoord, int yCoord, int factionID)
// callers   1   call targets   0
// kind      game
// flags     frame;hidden;sp_ready;purged_ok
// calls     (none)
// TRIED: 16 of 30 at the best flag set (/O2 /Gy /GR- /Oy- /GX), 32
//            compiled instructions against the image's 30. The two extra are
//            `push ebx`/`pop ebx`: the image computes `1 << faction_id` AFTER
//            the tile-index `lea` chain, when edx is dead, and reuses ecx for
//            map_tiles() (`mov edx, 1; shl edx, cl; mov ecx, [0x94a30c];
//            test byte ptr [ecx + eax*4 + 4], dl`); VC6 here hoists the shift
//            ahead of that chain, where eax/ecx/edx are all live, so the mask
//            lands in a callee-saved register and costs the save/restore.
// TRIED: nothing moves that scheduling decision. Measured, all 16 of 30
//            and all 32 instructions: a `mask`/`vis`/`tile`/`flags` local, a
//            `(unsigned char)` cast on either operand, `!!(...)`, an explicit
//            `!= 0`, extra parentheses, and swapping the `&` operands
//            (`(1 << faction_id) & ...->visibility`).
// TRIED: splitting the `||` is WORSE, not better - the mirror of
//            map_write/map_read. A guard clause (`if (A) return true; return
//            B;`) scores 0 of 30, and so does the ternary form; the image
//            shares one `mov eax, 1; pop ebp; ret` tail between both tests
//            and falls through to `xor eax, eax` only once.
// TRIED: the equivalent bit test `(map_loc(x, y)->visibility >>
//            faction_id) & 1` scores HIGHER, 25 of 30 with the instruction
//            count matching at 30, because `shr al, cl; test al, 1` needs no
//            second register - but it emits a shift of the VALUE where the
//            image shifts the MASK, so it trades one divergence for another
//            and still reaches no tier. Left as the image's own mask test.
Return Value: Is tile visible/known to faction? true/false
Status: Complete
*/
// body game/map.h
// BODY IN map.h, as `MEASURED inline`.

/*
Purpose: If a base exists, get the owner of the specified tile.
// ORIGINAL: 0x005798A0 ?base_who@@YAHHH@Z 0x005798A0-0x005798D8 BYTE_EXACT
// body      game/map.h
// size      56 bytes
// prototype 
// callers   2   call targets   0
// kind      game
// flags     frame;hidden;sp_ready;purged_ok
// calls     (none)
Return Value: Owner (faction id) or -1
Status: Complete
*/
// BODY IN map.h, as `MEASURED inline`: six bodies call it where the image
// calls nothing - `call_diff` names it - and 0x005798A0 is a real body.

/*
Purpose: If a base or unit exists, get the owner of the specified tile.
// ORIGINAL: 0x005798E0 ?anything_at@@YAHHH@Z 0x005798E0-0x00579918 BYTE_EXACT
// body      game/map.h
// size      56 bytes
// prototype int (__cdecl ?anything_at@@YAHHH@Z)(int xCoord, int yCoord)
// callers   1   call targets   0
// kind      game
// flags     frame;hidden;sp_ready;purged_ok
// calls     (none)
Return Value: Owner (faction id) or -1
Status: Complete
*/
// BODY IN map.h, as `MEASURED inline`: world_alt_set and action_fungal inline
// it, and 0x005798E0 is a real body.

/*
Purpose: Get the unit on the top of the stack.
// ORIGINAL: 0x00579920 ?veh_top@@YAHH@Z 0x00579920-0x0057995A BYTE_EXACT
// body game/veh.h
// LEVER: the climb rereads Vehs[top].prev_veh_id_stack in a while loop (no
//   short induction local); that spelling also matches the inlined copies in
//   stack_fix and spot_loc.
// size      58 bytes
// prototype int (__cdecl ?veh_top@@YAHH@Z)(int vehID)
// callers   2   call targets   0
// kind      game
// flags     frame;hidden;sp_ready;purged_ok
// calls     (none)
Return Value: Unit id if found, otherwise -1
Status: Complete
*/
// BODY IN veh.h, as `MEASURED inline`: the image expands it in spot_stack,
// spot_loc and stack_fix (stack.cpp), veh_at and veh_promote
// (veh_queries.cpp) and other TUs, and calls this copy only from enemy_move
// and spot_all. The marker stays here because that is where the catalogue
// reads it.

/*
Purpose: Get the current moves left for the specified unit.
// ORIGINAL: 0x00579960 ?veh_moves@@YAHH@Z 0x00579960-0x00579998 BYTE_EXACT
// body      game/veh.h
// size      56 bytes
// prototype int (__cdecl ?veh_moves@@YAHH@Z)(int vehID)
// callers   1   call targets   1
// kind      game
// flags     frame;sp_ready;purged_ok
// calls     0x005C1540
Return Value: Remaining moves
Status: Complete
*/
// BODY IN veh.h, as `MEASURED inline`: the image writes it out at
// some call sites and calls it at others, and a .cpp definition is only ever
// one of those. The marker stays here because that is where the catalogue
// reads it.

/*
Purpose: Get the specified unit's reactor power value from its prototype.
// ORIGINAL: 0x005799A0 ?proto_power@@YAHH@Z 0x005799A0-0x005799F9 BYTE_EXACT
// body      game/veh.h
// LEVER: neither of its two callers (best_defender 0x5044D0, action_home
//        0x4CBAA0) has it in their `calls` list - both inline it - but this
//        tree defined it as a plain (non-`inline`) function, so under /Ob1
//        (the default for every flag set but /Ob0) it was never a candidate
//        and both callers paid a real call the image does not make. `MEASURED
//        inline` keeps this address's own BYTE_EXACT claim measurable
//        (the /Ob0 flag sets still force it real for that purpose).
// size      89 bytes
// prototype int (__cdecl ?proto_power@@YAHH@Z)(int vehID)
// callers   1   call targets   0
// kind      game
// flags     frame;sp_ready;purged_ok
// calls     (none)
Return Value: Power
Status: Complete
*/
// BODY IN veh.h, as `MEASURED inline`: the image writes it out at
// some call sites and calls it at others, and a .cpp definition is only ever
// one of those. The marker stays here because that is where the catalogue
// reads it.

/*
Purpose: Determine if base is a port.
// ORIGINAL: 0x00579A00 ?is_port@@YAHHH@Z 0x00579A00-0x00579A30 BYTE_EXACT
// size      48 bytes
// prototype int (__cdecl ?is_port@@YAHHH@Z)(int baseID, int isBaseRadius)
// callers   2   call targets   1
// kind      game
// flags     frame;sp_ready;purged_ok
// calls     0x004E49D0
Return Value: Is base a port? true/false
Status: Complete
*/
// body game/map.h
// BODY IN map.h, as `MEASURED inline`.
