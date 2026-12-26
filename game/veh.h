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
#pragma once
#include "veh_types.h"

// Original sprite-picker item hooks, owned by veh.cpp.
int __cdecl veh_sprite_click(int veh_id);
int __cdecl veh_sprite_double_click(int veh_id);
int __cdecl can_convoy(int x, int y);
int __cdecl abil_cond(int ability_id, int chassis_id, int weapon_id,
                      int armor_id);
// THE EIGHT COMPASS DELTAS, indexed by the direction argument the cursor-key
// and move-order paths pass: veh.cpp defines both runs, and Console::move_cursor
// adds VehMoveDeltaX[direction] to the cursor's own x (and the Y twin to its y)
// before wrapping. The Alt twins are the same eight steps rotated one place and
// are what the mirrored map orientation uses.
// The ninth entry is the centre, sampled by vehdraw_scoot_start.
extern const int VehMoveDeltaX[9];  // 0x0066EF50
extern const int VehMoveDeltaY[9];  // 0x0066EF74
extern RulesChassis Chassis[ChassisStorageCount];  // 0x0094A330, 0x90 stride
// Exactly fills to SocialCategories (0x0094B000): 26 * 0x10 = 0x1A0.
extern RulesWeapon Weapon[MaxWeaponNum];  // 0x0094AE60, 0x10 stride
// Exactly fills to Technology (0x0094F358): 14 * 0x10 = 0xE0.
extern RulesArmor Armor[MaxArmorNum];  // 0x0094F278, 0x10 stride
// Exactly fills to Vehs (0x00952828): 4 * 0xC = 0x30.
extern RulesReactor Reactor[MaxReactorNum];  // 0x009527F8, 0xC stride
extern RulesAbility Ability[MaxAbilityNum];  // 0x009AB538, 0x1C stride
// Exactly fills to PlansFullName (0x00952360): 7 * 8 = 0x38.
extern RulesMorale Morale[MaxMoraleNum];  // 0x00952328, 8 stride
extern RulesCombatMode DefenseModes[MaxDefenseModeNum];  // 0x00946A00
extern RulesCombatMode OffenseModes[MaxOffenseModeNum];  // 0x00946178
extern RulesOrder Order[MaxOrderNum];  // 0x0096C878, 0xC stride
extern LPSTR PlansShortName[MaxPlanNum];  // 0x00945FE0
extern LPSTR PlansFullName[MaxPlanNum];  // 0x00952360
extern LPSTR Triad[MaxTriadNum];  // 0x0094F1A8

extern int LiftedVehID;
extern int LiftedVehXCoord;
extern int LiftedVehYCoord;
extern BOOL VehBitError;
extern int VehBattleInitialMorale[2];  // 0x00912420
extern int VehMoraleModifierCount;
// Battle related globals
// battle_init clears four consecutive signed words at 0x00915614.
// add_bat and battle_report index the first two by side. The last two
// gate redraws during planet busting and timer callbacks during boom
// (BattleTimerHold in time.h).
static const int BattlePlanetBusting = 2;
static const int BattleStateWordCount = 4;
static const int BattleSideCount = 2;
static const int BattleModifierSlots = 4;
static const int BattleModifierCount = BattleSideCount * BattleModifierSlots;
static const int BattleLabelCapacity = 80;
extern int BattleStateWords[BattleStateWordCount];
// 2 types x 4 modifier slots (add_bat's `type * 4 + offset`), ends 0x00915610.
extern int BattleModifierAmounts[BattleModifierCount];  // 0x009155F0
// Eight inline character rows, not string pointers: add_bat copies into
// 90F554 + (type * 4 + offset) * 80; battle_report reads the same row address.
extern char CombatBonusLabels[BattleModifierCount][BattleLabelCapacity];  // 0x0090F554
extern LPSTR BattleTerrainLabel;

// The original symbols are ?say_morale@@YAXPADHH@Z and
// ?say_morale@@YAXHH@Z; veh.cpp defines these signed-ID overloads.
void __cdecl say_morale(LPSTR morale_output, int veh_id, int faction_id_vs_native);
void __cdecl say_morale(int veh_id, int faction_id_vs_native);
int __cdecl drop_range(int faction_id);
// `int` throughout, per the catalogue: the original exports this as
// `?defense_value@@YAHHHHHH@Z` - all `H`, no `I`.
int __cdecl defense_value(int faction_id, int x, int y, int veh_id_def,
                                    int veh_id_atk);
int __cdecl morale_alien(int veh_id, int faction_id_vs_native);
void __cdecl do_fungal_towers();
// ?psi_factor@@YAHHHHH@Z - the faction id is `int`, as the definition has it.
int __cdecl psi_factor(int combat_ratio, int faction_id, BOOL is_attack,
                                 BOOL is_fungal_twr);
// `int` throughout, per the catalogue: the original exports these as
// `?get_basic_offense@@YAHHHHHH@Z` and `?get_basic_defense@@YAHHHHH@Z`, all
// `H`. The `uint32_t` parameters here decorated to `I` and made each of these
// a second overload alongside the catalogued definition in veh.cpp, which is
// what the C2666 ambiguities at every call site were.
int __cdecl get_basic_offense(int veh_id_atk, int veh_id_def,
                                        int psi_combat_type, BOOL is_bombard, BOOL unk_tgl);
int __cdecl get_basic_defense(int veh_id_def, int veh_id_atk,
                                        int psi_combat_type, BOOL is_bombard);
void __cdecl add_bat(int type, int modifier, LPCSTR display_str);
int __cdecl battle_compute(int veh_id_atk, int veh_id_def, int *offense_out, 
                                      int *defense_out, int combat_type);
int __cdecl best_defender(int veh_id_def, int veh_id_atk, BOOL check_artillery);
void __cdecl invasions(int base_id);
void __cdecl set_course(int veh_id, char type, int x, int y);
BOOL __cdecl want_monolith(int veh_id);
int __cdecl arm_strat(int armor_id, int faction_id);
int __cdecl weap_strat(int weapon_id, int faction_id);
int __cdecl weap_val(int proto_id, int faction_id);
int __cdecl arm_val(int armor_id, int faction_id);
int __cdecl armor_val(int proto_id, int faction_id);
int __cdecl transport_val(int chassis_id, int ability, int reactor_id);
void __cdecl say_offense(LPSTR stat, int proto_id);
void __cdecl say_defense(LPSTR stat, int proto_id);
void __cdecl say_stats_3(LPSTR stat, int proto_id);
// Header inline: say_stats_3(int) expands in place; only battle_fight's
// late reports call the copy at 0x0050B9A0 (battle's unit-end inlines).
extern char StringTemp[1032];   // 0x009B86A0, strings.h
inline void __cdecl say_stats_3(int proto_id) {   // 0050B9A0
    say_stats_3(StringTemp, proto_id);
}
void __cdecl say_stats_2(LPSTR stat, int proto_id);
void __cdecl say_stats(LPSTR stat, int proto_id, LPSTR custom_spacer);
int __cdecl best_reactor(int faction_id);
int __cdecl pick_chassis(int faction_id, int triad_chk, int speed_chk);
int __cdecl weapon_budget(int faction_id, int condition, BOOL check_mode);
int __cdecl armor_budget(int faction_id, int max_cost);
// ?hex_cost@@YAHHHHHHHH@Z - eight H. The coordinates are int.
int __cdecl hex_cost(int proto_id, int faction_id, int x_src, int y_src,
                               int x_dst, int y_dst, BOOL toggle);
// `int` throughout, matching the definition in game/veh.cpp. The earlier
// unsigned-parameter spelling named an undefined overload; it was corrected
// when inline base_cost made this declaration visible to additional callers.
int __cdecl proto_cost(int chassis_id, int weapon_id, int armor_id,
                            int ability, int reactor_id);
// `int` throughout: the definition in game/veh.cpp already is, and the
// catalogue exports ?make_proto@@YAXHHHHHH@Z - all H, no I.
void __cdecl make_proto(int proto_id, int chassis_id, int weapon_id,
                                  int armor_id, int ability, int reactor_id);
int __cdecl get_plan(int faction_id, int plan);
void __cdecl spot_tile(int x, int y, int faction_id);
void __cdecl spot_base(int base_id, int faction_id);
void __cdecl spot_stack(int veh_id, int faction_id);
// stack.cpp owns this; orders and terraforming_actions call it. Declared
// here it also restores the declaration count that removing the invented
// veh_game_data_bunglist changed (ReportIF::on_iface_button_clicked 0x004A6330
// flips a register tie on that count).
void __cdecl unspot_stack(int veh_id);
void __cdecl spot_loc(int x, int y, int faction_id);
BOOL __cdecl want_to_wake(int faction_id, int veh_id, int spotted_veh_id);
void __cdecl wake_stack(int veh_id);
void __cdecl stack_put(int veh_id, int x, int y);
void __cdecl stack_sort(int veh_id);
void __cdecl stack_sort_2(int veh_id);
int __cdecl stack_fix(int veh_id);
int __cdecl stack_veh(int veh_id, int mode);
int __cdecl stack_check(int veh_id, int type, int cond1, int cond2, int cond3);
BOOL __cdecl veh_avail(int proto_id, int faction_id, int base_id);
BOOL __cdecl wants_prototype(int proto_id, int faction_id);
int __cdecl veh_at(int x, int y);
int __cdecl veh_ready(int veh_id);
BOOL __cdecl has_abil(int proto_id, int ability_id);
int __cdecl veh_lift(int veh_id);
int __cdecl veh_drop(int veh_id, int x, int y);
void __cdecl action_arty(int veh_id, int x, int y);
void __cdecl action_destroy(int veh_id, int bits, int x, int y);
void __cdecl action_destruct(int veh_id);
int __cdecl battle_fight(int veh_id, int direction, int target_x, int target_y,
                        int source_mode, int allow_interceptor, int *odds_out);
int __cdecl battle_fight(int veh_id, int direction, int mode,
                        int allow_interceptor, int *odds_out);
void __cdecl veh_demote(int veh_id);
void __cdecl veh_promote(int veh_id);
void __cdecl veh_clear(int veh_id, int proto_id, int faction_id);
BOOL __cdecl can_arty(int proto_id, BOOL sea_triad_retn);
// ?morale_veh@@YAHHHH@Z - returns int and takes int, as the definition does.
int __cdecl morale_veh(int veh_id, BOOL check_drone_riot,
                                 int faction_id_vs_native);
int __cdecl offense_proto(int proto_id, int veh_id_def, BOOL is_bombard);
int __cdecl armor_proto(int proto_id, int veh_id_atk, BOOL is_bombard);
int __cdecl speed_proto(int proto_id);
int __cdecl valid_patrol(int veh_id, int x, int y);
int __cdecl speed(int veh_id, BOOL skip_morale);
int __cdecl veh_cargo(int veh_id);
// Mapped standalone operation; defined in vehicle_orders.cpp.
void __cdecl sleep(int veh_id);
// Mapped prototype-cost operation; defined outside veh.cpp to retain the
// observed direct call from veh_cost.
int __cdecl base_cost(int proto_id);
int __cdecl prototype_factor(int proto_id);
int __cdecl veh_cost(int proto_id, int base_id, BOOL *has_proto_cost);
BOOL __cdecl veh_jail(int veh_id);
int __cdecl veh_wake(int veh_id);
int __cdecl veh_selectable(int veh_id);
int __cdecl action_home(int veh_id, int flags);
void __cdecl add_abil(int *ability_flags, int ability, int faction_id);
void __cdecl action_go_to(int veh_id);
void __cdecl action_road_to(int veh_id);
int __cdecl action_terraform(int veh_id, int order, int flags);
void __cdecl say_loc(char *text, int x, int y, int want_name,
                               int trailer_mode, int want_coords);
int __cdecl compute_odds(int odds, int faction_id, int veh_id_atk, int veh_id_def,
                                  int base_id);
int __cdecl alien_base(int veh_id, int x, int y);

// Defined in battle.cpp (0x005004F0, in the battle band): a plain function
// that battle.cpp's own callers expand and base.cpp/base_build.cpp call.
uint32_t __cdecl planet_buster2(int proto_id);

uint32_t __cdecl planet_buster(int veh_id);

// Both 0x00501D32 and 0x00501DB6 clear all four words, including
// the two flags. VC6 unrolls this loop into the four original stores.
void __cdecl battle_init();

int __cdecl abil_index(int ability_id);

inline int __cdecl veh_top(int veh_id) {
    int top_veh_id = veh_id;
    if (veh_id < 0) {
        return -1;
    }
    while (Vehs[top_veh_id].prev_veh_id_stack >= 0) {
        top_veh_id = Vehs[top_veh_id].prev_veh_id_stack;
    }
    return top_veh_id;
}

inline int __cdecl veh_moves(int veh_id) {
    return range(speed(veh_id, false) - Vehs[veh_id].moves_expended, 0, 999);
}

// WORKAROUND(decl): the image walks a stack to its top in two loop shapes.
// best_defender, stack_fix, spot_loc, action_airdrop and action_give keep
// veh_top's while form (the slot reloaded through an int); value_of_base
// (0x0054CB50) and veh_pick (0x0048D175..0x0048D1A6) walk an int16_t link
// instead. Measured 2026-11-20: this shape everywhere loses the five above,
// in these two it makes both exact. The original's second spelling (a
// written-out loop or another helper) and its name are unknown.
inline int __cdecl veh_stack_top(int veh_id) {
    int top_veh_id = veh_id;
    if (veh_id < 0) {
        return -1;
    }
    for (int16_t i = Vehs[top_veh_id].prev_veh_id_stack; i >= 0; i = Vehs[i].prev_veh_id_stack) {
        top_veh_id = i;
    }
    return top_veh_id;
}

inline void __cdecl veh_put(int veh_id, int x, int y) {
    veh_drop(veh_lift(veh_id), x, y);
}

void __cdecl go_to(int veh_id, char type, int x, int y);
static_assert(offsetof(Veh, waypoint_x) == 0x14, "Waypoint X offset");
static_assert(offsetof(Veh, waypoint_y) == 0x1C, "Waypoint Y offset");

void __cdecl veh_skip(int veh_id);

int __cdecl veh_fake(int proto_id, int faction_id);

// BODY HERE (was a plain, non-`inline` function in veh.cpp): neither of its
// two callers (best_defender, action_home) has it in their `calls` list -
// both inline it - and a plain function is never an /Ob1 inline candidate.
// The `// ORIGINAL:` marker stays in veh.cpp.
// One return expression: the guard-clause body (same copy 0x005799A0) is one
// /Ob2 cost class dearer, and with veh_who's two returns enemy_move then
// runs out of budget one site before the image does (0x56CA61).
// The inline level and its name are original: Mac `reactor_power__Fi`
// (44 bytes: range(reactor, 1, 100) * 10) is called from Mac proto_power,
// whose body (artifact plan 0xC ? 1 : reactor_power(reactor)) is this one.
// Every out-of-line range(reactor, 1, 100) in the image copies the zero-extended reactor byte
// before the push (13 of 13 sites: battle_fight x8, enemy_move 0x56B7B8 and
// 0x56B80C, interceptor 0x5067B7, battle_report 0x4221B9, draw_active
// 0x4B5A17: `xor r,r; mov rl,[reactor]; mov eax,r; push eax`), the shape of an
// int parameter passed on; proto_power's copy 0x005799A0 stays byte-exact.
inline int __cdecl reactor_power(int reactor) {
    return range(reactor, 1, 100) * 10;
}

inline int __cdecl proto_power(int veh_id) {
    return VehPrototypes[Vehs[veh_id].proto_id].plan == PLAN_ALIEN_ARTIFACT ? 1
        : reactor_power(VehPrototypes[Vehs[veh_id].proto_id].reactor_id);
}

// Current hit points (0x005A59E0). BODY HERE: probe calls it, and
// StatusWin::draw_active (0x004B59CA) and battle_fight (32 sites) expand it.
// Written on proto_power, the copy 0x005A59E0 stays byte-exact (the reactor
// copy comes from reactor_power) and battle_fight's former invented
// veh_cur_hp, the same expression, is this function.
// The `// ORIGINAL:` marker stays in veh.cpp.
inline int __cdecl veh_health(int veh_id) {
    return range(proto_power(veh_id) - Vehs[veh_id].dmg_incurred, 0, 9999);
}

// INLINE: the image has no get_proto_triad - it open-codes what this names.
inline uint8_t __cdecl get_proto_triad(uint32_t proto_id) {
    return Chassis[VehPrototypes[proto_id].chassis_id].triad;
}

// INLINE: the image has no get_triad - it open-codes what this names.
// Written on the fields directly, not through get_proto_triad: the
// forwarding layer was ours and pushed every read one /Ob2 level deeper
// (MATCHING_GUIDE 2.1 "Depth before position"; battle_fight's call multiset).
inline uint8_t __cdecl get_triad(int veh_id) {
    return Chassis[VehPrototypes[Vehs[veh_id].proto_id].chassis_id].triad;
}

// INLINE: the image has no get_proto_offense_rating - it open-codes what this names.
inline int8_t __cdecl get_proto_offense_rating(uint32_t proto_id) {
    return Weapon[VehPrototypes[proto_id].weapon_id].offense_rating;
}

// Orbital attack resolution, original entry 0x004CF480.
void __cdecl action_sat_attack(int attacker, int target, int type, int base_id);

// INLINE: the image has no get_offense_rating - it open-codes what this names.
// Written on the fields directly, not through get_proto_offense_rating: the
// forwarding layer was ours and pushed every read one /Ob2 level deeper
// (MATCHING_GUIDE 2.1 "Depth before position"; battle_fight's call multiset).
inline int8_t __cdecl get_offense_rating(uint32_t veh_id) {
    return Weapon[VehPrototypes[Vehs[veh_id].proto_id].weapon_id].offense_rating;
}

// INLINE: the image has no get_proto_defense_rating - it open-codes what this names.
inline int8_t __cdecl get_proto_defense_rating(uint32_t proto_id) {
    return Armor[VehPrototypes[proto_id].armor_id].defense_rating;
}

// INLINE: the image has no get_defense_rating - it open-codes what this names.
// Written on the fields directly, not through get_proto_defense_rating: the
// forwarding layer was ours and pushed every read one /Ob2 level deeper
// (MATCHING_GUIDE 2.1 "Depth before position"; battle_fight's call multiset).
inline int8_t __cdecl get_defense_rating(uint32_t veh_id) {
    return Armor[VehPrototypes[Vehs[veh_id].proto_id].armor_id].defense_rating;
}

// INLINE: the image has no is_proto_missile - it open-codes what this names.
inline BOOL __cdecl is_proto_missile(uint32_t proto_id) {
    return Chassis[VehPrototypes[proto_id].chassis_id].missile;
}

// INLINE: the image has no is_missile - it open-codes what this names.
// Written on the fields directly, not through is_proto_missile: the
// forwarding layer was ours and pushed every read one /Ob2 level deeper
// (MATCHING_GUIDE 2.1 "Depth before position"; battle_fight's call multiset).
inline BOOL __cdecl is_missile(uint32_t veh_id) {
    return Chassis[VehPrototypes[Vehs[veh_id].proto_id].chassis_id].missile;
}

// Explicitly unfinished link-continuity bodies in veh.cpp, not recovered effects.
void __cdecl spot_all(int veh_id, int toggle);
int __cdecl goody_box(int veh_id, int type);

// Existing original5B9510 implementation removes the stack containing this vehicle.
void __cdecl stack_kill(int vehicle_id);

// Vehicle removal and artifact study are real veh.cpp owners.
void __cdecl veh_kill(int veh_id);
int __cdecl study_artifact(int veh_id);

// Native vehicle lifecycle/selection owners recovered in veh.cpp.
void __cdecl kill(int vehicle_id);
void __cdecl assemble_passengers(int base_id, int mode, int priority);
int __cdecl interceptor(int faction_id, int opposing_faction, int target_x, int target_y);

// Source-owned monolith repair and morale-upgrade interaction.
void __cdecl monolith(int vehicle_id);

#include "veh_stack.h"

// Existing source-owned APIs used by enemy movement.
int __cdecl air_power(int vehicle_id, int faction_base_distance, int movement_zone, int *current_x, int *current_y);
int __cdecl enemy_planet_buster(int vehicle_id);
void __cdecl action_gate(int vehicle_id, int base_id);
int __cdecl alien_move(int vehicle_id);
