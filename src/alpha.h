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
#include "faction.h"
#include "strings.h"  // StringTable, which label_get below inlines
#include "jackal/graphics_language.h"

// The game's own absolute value is a header MACRO (the CRT abs() is a
// separate thing: without /Oi it is `call _abs`, as in cursor_dist). Evidence:
// - the image's branchy |x| re-derives the operand in the negative arm:
//   find_font 0x005882F0 and its ten config_popups expansions compute
//   `size - candidate`, is_sensor 0x005BF010 `Bases[base_id].y - y` although
//   `dist_y` holds the positive difference; an inline function body evaluates
//   its argument once and breaks both (find_font 0 -> 21 rows, measured);
// - the Mac build (CodeWarrior) shows the same `cmpwi 0; blt; mr; b; neg`
//   expansion at 262 sites in 45 functions with no out-of-line helper, and
//   expands it again inside arms that already tested the sign (base_hurry,
//   base_making, StatusWin::on_right_click, BaseWin::add_queue), which only a
//   macro or helper call written at those sites produces;
// - four units carried private copies (SOCIAL_ABS/SOCIAL_MAGNITUDE in
//   socwin.cpp, EXPENSE_ABS in basewin.cpp, SPLIT_ABS in console.cpp); this
//   `>= 0` polarity keeps every one of their sites and every converted
//   `< 0 ? -x : x` site byte-identical (the `< 0` polarity breaks
//   draw_social, draw_info and Console::on_nc_left_down).
// WORKAROUND(decl): the name is ours; a macro leaves no name in either build.
#define ABS(x) ((x) >= 0 ? (x) : -(x))

 /*
  * Parsing alpha/x.txt, 'Alpha Centauri.ini' and labels.txt
  */
enum RulesResourceinfoId {
    RSCINFO_OCEAN_SQ = 0,
    RSCINFO_BASE_SQ = 1,
    RSCINFO_BONUS_SQ = 2,
    RSCINFO_FOREST_SQ = 3,
    RSCINFO_RECYCLING_TANKS = 4,
    RSCINFO_IMPROVED_LAND = 5,
    RSCINFO_IMPROVED_SEA = 6,
    RSCINFO_MONOLITH = 7,
    RSCINFO_BOREHOLE_SQ = 8,
};

enum GameBaseWarningsBitfield {
    WARN_STOP_NEW_FAC_BUILT = 0x1,
    WARN_STOP_NON_COMBAT_VEH_BUILT = 0x2,
    WARN_STOP_PROTOTYPE_COMPLETE = 0x4,
    WARN_STOP_DRONE_RIOTS = 0x8,
    WARN_STOP_DRONE_RIOTS_END = 0x10,
    WARN_STOP_GOLDEN_AGE = 0x20,
    WARN_STOP_GOLDEN_AGE_END = 0x40,
    WARN_STOP_NUTRIENT_SHORTAGE = 0x80,
    WARN_STOP_UNK_100 = 0x100, // no text, not visible in PrefWin; set with default warning
    WARN_STOP_BUILD_OUT_OF_DATE = 0x200,
    WARN_STOP_COMBAT_VEH_BUILT = 0x400,
    WARN_STOP_POP_LIMIT_REACHED = 0x800,
    WARN_STOP_DELAY_IN_TRANSCEND = 0x1000,
    WARN_STOP_BUILT_VIA_GOV_QUEUE = 0x2000,
    WARN_STOP_STARVATION = 0x4000,
    WARN_STOP_MINERAL_SHORTAGE = 0x8000,
    WARN_STOP_ENERGY_SHORTAGE = 0x10000,
    WARN_STOP_RANDOM_EVENT = 0x20000,
};

enum GamePreferencesBitfield {  // was `: uint32_t`; C++11, and the compiler picks unsigned anyway for 0x80000000
    PREF_BSC_PAUSE_END_TURN = 0x1,
    PREF_BSC_AUTOSAVE_EACH_TURN = 0x2,
    PREF_BSC_DONT_QUICK_MOVE_ENEMY_VEH = 0x4, // flag set when unchecked
    PREF_ADV_FAST_BATTLE_RESOLUTION = 0x8,
    PREF_UNK_10 = 0x10, // no text, not visible in PrefWin; set with default preferences
    PREF_BSC_TUTORIAL_MSGS = 0x20,
    //
    PREF_AV_MAP_ANIMATIONS = 0x80,
    PREF_MAP_SHOW_GRID = 0x100,
    PREF_MAP_SHOW_BASE_GRID = 0x200,
    PREF_AV_VOLUME_SFX_TOGGLE = 0x400,
    PREF_AV_SOUND_EFFECTS = 0x400, // not displayed
    PREF_AV_VOLUME_MUSIC_TOGGLE = 0x800,
    PREF_AV_BACKGROUND_MUSIC = 0x800, // not displayed
    PREF_BSC_MOUSE_EDGE_SCROLL_VIEW = 0x1000,
    //
    PREF_BSC_AUTO_DESIGN_VEH = 0x4000,
    PREF_BSC_DONT_QUICK_MOVE_ALLY_VEH = 0x8000, // flag set when unchecked
    PREF_AUTO_AIR_VEH_RET_HOME_FUEL_RNG = 0x10000,
    PREF_AUTO_FORMER_RAISE_LWR_TERRAIN = 0x20000,
    PREF_AV_INTERLUDES_DISABLED = 0x40000, // flag set when unchecked
    PREF_ADV_NO_CENTER_VEH_ORDERS = 0x80000,
    PREF_AUTO_END_MOVE_SPOT_VEH_PACT = 0x100000,
    PREF_AUTO_END_MOVE_SPOT_VEH_TREATY = 0x200000,
    PREF_AUTO_END_MOVE_SPOT_VEH_TRUCE = 0x400000,
    PREF_AUTO_END_MOVE_SPOT_VEH_WAR = 0x800000,
    PREF_AUTO_FORMER_PLANT_FORESTS = 0x1000000,
    PREF_AUTO_FORMER_BUILD_ADV = 0x2000000, // condensers, boreholes, etc.
    //
    PREF_AV_SLIDING_WINDOWS = 0x8000000,
    PREF_AV_SECRET_PROJECT_MOVIES = 0x10000000,
    PREF_ADV_RADIO_BTN_NOT_SEL_SING_CLK = 0x20000000, // flag set when unchecked
    PREF_AUTO_DONT_END_MOVE_DIFF_TRIAD = 0x40000000,
    PREF_AUTO_WAKE_VEH_TRANS_REACH_LAND = 0x80000000,
};

enum GameMorePreferencesBitfield {
    MPREF_MAP_SHOW_FOG_WAR = 0x1,
    //
    MPREF_ADV_ZOOM_BASE_NO_RECENTER_MAP = 0x4,
    MPREF_AUTO_FORMER_REMOVE_FUNGUS = 0x8,
    MPREF_ADV_PAUSE_AFTER_BATTLES = 0x10,
    MPREF_AUTO_FORMER_BUILD_SENSORS = 0x20,
    MPREF_ADV_QUICK_MOVE_VEH_ORDERS = 0x40,
    MPREF_ADV_QUICK_MOVE_ALL_VEH = 0x80,
    MPREF_ADV_RIGHT_CLICK_POPS_UP_MENU = 0x100,
    MPREF_AV_WHOLE_VEH_BLINKS = 0x200,
    MPREF_ADV_DETAIL_RIGHT_CLICK_MENUS = 0x400,
    MPREF_AUTO_ALWAYS_INSPECT_MONOLITH = 0x800,
    MPREF_MAP_SHOW_PROD_WITH_BASE_NAMES = 0x1000,
    MPREF_MAP_SHOW_BASE_NAMES = 0x2000,
    MPREF_AV_VOLUME_VOICE_TOGGLE = 0x4000,
    MPREF_AV_VOICEOVER_TECH_FAC = 0x4000, // not displayed
    MPREF_ADV_CONFIRM_ODDS_BF_ATTACKING = 0x8000,
    MPREF_MAP_SHOW_FLAT_TERRAIN = 0x10000,
    MPREF_AV_VOICEOVER_STOP_CLOSE_POPUP = 0x20000,
    MPREF_ADV_CLICK_VEH_CANCELS_ORDERS = 0x40000,
    MPREF_AV_SLIDING_SCROLLBARS = 0x80000,
    MPREF_BSC_AUTO_PRUNE_OBS_VEH = 0x100000,
    MPREF_ADV_DETAIL_MAIN_MENUS = 0x200000,
    MPREF_AUTO_FORMER_CANT_BUILD_ROADS = 0x400000, // or tubes; flag set when unchecked
    MPREF_MAP_SHOW_GRID_OCEAN_SQ = 0x800000,
    MPREF_AV_MONUMENTS_DISABLED = 0x1000000, // flag set when unchecked
    MPREF_MAP_HIDE_ACTIVE_VEH_GOTO_PATH = 0x2000000, // flag set when unchecked
    //
    //
    //
    //
    //
    //
};

struct Label {
    LPSTR *strings_ptr;
    int count;
};

struct RulesResourceinfo {
    int nutrients;
    int minerals;
    int energy;
    int unused;
};

struct RulesTimeControl {
    LPSTR name;
    int turn;
    int base;
    int unit;
    int event;
    int extra;
    int refresh;
    int accumulated;
};

struct RulesResource {
    LPSTR name_singular;
    LPSTR name_plural;
};

struct RulesEnergy {
    LPSTR abbrev;
    LPSTR name;
};

struct RulesBasic { // Alpha(x).txt
    // #RULES: Movement rate along roads
    // Original bounds: 1 to 100
    // Default value: 3
    int move_rate_roads;

    // #RULES: Nutrient intake requirement for citizens
    // Original bounds: 0 to 100
    // Default value: 2
    int nutrient_req_citizen;

    // #RULES: Max airdrop range w/o orbital insertion
    // Original bounds: 1 to 500
    // Default value: 8
    int max_airdrop_sans_orb_insert;

    // #RULES: Max artillery range (larger will break multiplayer)
    // Original bounds: 1 to 8
    // Default value: 2
    int artillery_max_rng;

    // #RULES: Numerator for artillery fire damage
    // Original bounds: 1 to 1000
    // Default value: 3
    int artillery_dmg_num;

    // #RULES: Denominator for artillery fire damage
    // Original bounds: 1 to 1000
    // Default value: 2
    int artillery_dmg_denom;

    // #RULES: Nutrient cost multiplier
    // Original bounds: 1 to 100
    // Default value: 10
    int nutrient_cost_multi;

    // #RULES: Minerals cost multiplier
    // Original bounds: 1 to 100
    // Default value: 10
    int mineral_cost_multi;

    // #RULES: Technology discovery rate as a percentage of standard
    // Original bounds: 0 to 1000
    // Default value: 100
    int tech_discovery_rate_pct_std;

    // #RULES: Limits mineral increase for mine without road in square
    // Original bounds: 0 to 100
    // Default value: 1
    int limit_mineral_mine_sans_road;

    // #RULES: Nutrient effect in mine square (0 or -1)
    // Original bounds: 0 or -1
    // Default value: -1
    int tgl_nutrient_effect_with_mine;

    // #RULES: Minimum base size to support specialists
    // Original bounds: 0 to 100
    // Default value: 5
    int min_base_size_specialists;

    // #RULES: Drones induced by Genejack factory
    // Original bounds: 0 to 100
    // Default value: 1
    int drones_genejack_factory;

    // #RULES: Population limit w/o hab complex
    // Original bounds: 1 to 100
    // Default value: 7
    int pop_limit_sans_hab_complex;

    // #RULES: Population limit w/o hab dome
    // Original bounds: 1 to 100
    // Default value: 14
    int pop_limit_sans_hab_dome;

    // #RULES: Technology to improve fungus squares
    // Default value: CentPsi (63)
    int tech_improve_fungus_sqr;

    // #RULES: Technology to ease fungus movement
    // Default value: CentPsi (63)
    int tech_ease_fungus_movement;

    // #RULES: Technology to build roads in fungus
    // Default value: CentEmp (58)
    int tech_build_roads_fungus;

    // #RULES: Technology to allow 2 special abilities for a unit
    // Default value: Neural (52)
    int tech_two_spec_abilities;

    // #RULES: Technology to allow 3 nutrients in a square
    // Default value: Gene (49)
    int tech_three_nutrients_sqr;

    // #RULES: Technology to allow 3 minerals in a square
    // Default value: EcoEng (60)
    int tech_three_minerals_sqr;

    // #RULES: Technology to allow 3 energy in a square
    // Default value: EnvEcon (59)
    int tech_three_energy_sqr;

    // #RULES: Extra percentage cost of prototype LAND unit
    // Original bounds: 0 to 500
    // Default value: 50
    int extra_pct_cost_proto_land;

    // #RULES: Extra percentage cost of prototype SEA unit
    // Original bounds: 0 to 500
    // Default value: 50
    int extra_pct_cost_proto_sea;

    // #RULES: Extra percentage cost of prototype AIR unit
    // Original bounds: 0 to 500
    // Default value: 50
    int extra_pct_cost_proto_air;

    // #RULES: Psi combat offense-to-defense ratio (unit defending) Numerator
    // Original bounds: 1 to 1000
    // Default value: 3 (LAND)
    // Default value: 1 (SEA/AIR)
    int psi_combat_ratio_atk[3]; // LAND, SEA, AIR

    // #RULES: Psi combat offense-to-defense ratio (unit defending) Denominator
    // Original bounds: 1 to 1000
    // Default value: 2 (LAND)
    // Default value: 1 (SEA/AIR)
    int psi_combat_ratio_def[3]; // LAND, SEA, AIR

    // #RULES: Players' starting energy reserves
    // Original bounds: 0 to 1000
    // Default value: 10
    int player_start_energy_reserve;

    // #RULES: Combat % -> intrinsic base defense
    // Original bounds: -100 to 1000
    // Default value: 25
    int combat_pct_base_def;

    // #RULES: Combat % -> attacking along road
    // Original bounds: -100 to 1000
    // Default value: 0
    int combat_pct_atk_road;

    // #RULES: Combat % -> for attacking from higher elevation
    // Original bounds: -100 to 1000
    // Default value: 0
    int combat_pct_atk_higher_elev;

    // #RULES: Combat penalty % -> attacking from lower elevation
    // Original bounds: -100 to 1000
    // Default value: 0
    int combat_pen_pct_atk_lwr_elev;

    // #RULES: Technology to allow orbital insertion w/o Space Elevator
    // Default value: Gravity (21)
    int tech_orb_insert_sans_spc_elev;

    // #RULES: Minimum # of turns between councils
    // Original bounds: 0 to 1000
    // Default value: 20
    int min_turns_councils;

    // #RULES: Minerals for harvesting forest
    // Original bounds: 0 to 100
    // Default value: 5
    int minerals_harvesting_forest;

    // #RULES: Territory: max distance from base
    // Original bounds: 0 to 100
    // Default value: 8
    int territory_max_dist_base;

    // #RULES: Turns to corner Global Energy Market
    // Original bounds: 1 to 100
    // Default value: 20
    int turns_corner_gbl_energy_mrkt;

    // #RULES: Technology for +1 mining platform bonus
    // Default value: EcoEng2 (62)
    int tech_mining_platform_bonus;

    // #RULES: Technology for economic victory
    // Default value: PlaEcon (61)
    int tech_economic_victory;

    // #RULES: Combat penalty % -> attack after airdrop
    // Original bounds: -100 to 1000
    // Default value: 50
    int combat_pen_pct_atk_airdrop;

    // #RULES: Combat % -> Fanatic attack bonus
    // Original bounds: -100 to 1000
    // Default value: 25
    int combat_pct_fanatic_atk_bonus;

    // #RULES: Combat % -> Land based guns vs. ship artillery bonus
    // Original bounds: -100 to 1000
    // Default value: 50
    int combat_pct_land_gun_vs_ship_art;

    // #RULES: Combat % -> Artillery bonus per level of altitude
    // Original bounds: -100 to 1000
    // Default value: 25
    int combat_pct_art_bonus_lvl_alt;

    // #RULES: Combat % -> Mobile unit in open ground
    // Original bounds: -100 to 1000
    // Default value: 25
    int combat_pct_mobile_open_ground;

    // #RULES: Combat % -> Defend vs. mobile in rough
    // Original bounds: -100 to 1000
    // Default value: 0
    int combat_pct_def_vs_mobile_rough;

    // #RULES: Combat % -> Trance bonus defending vs. psi
    // Original bounds: -100 to 1000
    // Default value: 50
    int combat_pct_trance_def_vs_psi;

    // #RULES: Combat % -> Empath Song bonus attacking vs. psi
    // Original bounds: -100 to 1000
    // Default value: 50
    int combat_pct_emp_song_atk_vs_psi;

    // #RULES: Combat % -> Infantry vs. Base
    // Original bounds: -100 to 1000
    // Default value: 25
    int combat_pct_infantry_vs_base;

    // #RULES: Combat penalty % -> Air superiority unit vs. ground unit
    // Original bounds: -100 to 1000
    // Default value: 50
    int combat_pen_pct_air_supr_vs_grnd;

    // #RULES: Combat % -> Air superiority unit vs. air unit
    // Original bounds: -100 to 1000
    // Default value: 100
    int combat_pct_air_supr_vs_air;

    // #RULES: Combat penalty % -> Non-combat unit defending vs. combat unit
    // Original bounds: -100 to 1000
    // Default value: 50
    int combat_pen_pct_non_cbt_def_vs_cbt;

    // #RULES: Combat % -> Comm Jammer unit defending vs. mobile unit
    // Original bounds: -100 to 1000
    // Default value: 50
    int combat_pct_com_jam_def_vs_mobl;

    // #RULES: Combat % -> Bonus vs. ships caught in port
    // Original bounds: -100 to 1000
    // Default value: 100
    int combat_pct_bonus_vs_ship_port;

    // #RULES: Combat % -> AAA bonus vs. air units
    // Original bounds: -100 to 1000
    // Default value: 100
    int combat_pct_aaa_bonus_vs_air;

    // #RULES: Combat % -> Defend in range of friendly Sensor
    // Original bounds: -100 to 1000
    // Default value: 25
    int combat_pct_def_range_sensor;

    // #RULES: Combat % -> Psi attack bonus/penalty per +PLANET
    // Original bounds: -100 to 1000
    // Default value: 10
    int combat_pct_psi_atk_bonus_planet;

    // #RULES: Retool strictness
    // (0 = Always Free, 1 = Free in Category, 2 = Free if Project, 3 = Never Free)
    // Original bounds: 0 to 2; permitting 3 is a post-recovery improvement.
    // Default value: 2
    int retool_strictness;

    // #RULES: Retool percent penalty for production change
    // Original bounds: 0 to 100
    // Default value: 50
    int retool_pct_pen_prod_chg;

    // #RULES: Retool exemption (first X minerals not affected by penalty)
    // Original bounds: 0 to 1000
    // Default value: 10
    int retool_exemption;

    // #RULES: If non-zero, probe teams can steal technologies
    // Original bounds: -1 to 1; retain the signed value in storage.
    // Default value: 1
    BOOL tgl_probe_can_steal_tech;

    // #RULES: If non-zero, humans can always contact each other in net games
    // Original bounds: -1 to 1; retain the signed value in storage.
    // Default value: 1
    BOOL tgl_human_always_contact_net;

    // #RULES: If non-zero, humans can always contact each other in hotseat/email games
    // Original bounds: -1 to 1; retain the signed value in storage.
    // Default value: 1
    BOOL tgl_humans_always_contact_pbem;

    // #RULES: Maximum % damage inflicted by arty versus units in base/bunker
    // Original bounds: 10 to 100
    // Default value: 50
    int max_pct_dmg_art_vs_unit_base_bnkr;

    // #RULES: Maximum % damage inflicted by arty versus units in open
    // Original bounds: 10 to 100
    // Default value: 99
    int max_pct_dmg_art_vs_units_open;

    // #RULES: Maximum % damage inflicted by arty versus units in sea
    // Original bounds: 10 to 100
    // Default value: 100
    int max_pct_dmg_art_vs_units_sea;

    // #RULES: Numerator for freq of global warming (1,2 would be "half" normal warming).
    // Original bounds: 0 to 1000
    // Default value: 1
    int freq_global_warming_num;

    // #RULES: Denominator for freq of global warming (1,2 would be "half" normal warming).
    // Original bounds: 1 to 1000
    // Default value: 1
    int freq_global_warming_denom;

    // #RULES: Normal starting year
    // Original bounds: 0 to 999999
    // Default value: 2100
    int normal_starting_year;

    // #RULES: Normal ending year for lowest 3 difficulty levels
    // Original bounds: 0 to 999999
    // Default value: 2600
    int normal_end_year_low_three_diff;

    // #RULES: Normal ending year for highest 3 difficulty levels
    // Original bounds: 0 to 999999
    // Default value: 2500
    int normal_end_year_high_three_diff;

    // #RULES: If non-zero, obliterating a base counts as an atrocity
    // Original bounds: -1 to 1; retain the signed value in storage.
    // Default value: 1
    BOOL tgl_oblit_base_atrocity;

    // Alphax.txt #RULES: Size of base for subspace generator
    // Original bounds: 1 to 999
    // Default value: 10
    int size_base_subspace_gen;

    // Alphax.txt #RULES: Number of subspace generators needed
    // Original bounds: 1 to 999
    // Default value: 6
    int subspace_generators_needed;
};

// Observed 0x949730..0x94986C transfer window: two signed counters followed
// by the basic rules. This source owner does not name an original class or
// establish the extent of any enclosing native allocation.
struct RulesStorageWindow {
    int tech_valid_count_;
    int tech_commerce_count_;
    RulesBasic rules_;
};

static_assert(offsetof(RulesStorageWindow, tech_valid_count_) == 0 &&
              offsetof(RulesStorageWindow, tech_commerce_count_) == 4 &&
              offsetof(RulesStorageWindow, rules_) == 8 &&
              sizeof(RulesStorageWindow) == 0x13C,
              "counter/basic-rules window must retain its observed native layout");

extern RulesStorageWindow RulesStorage;
#define TechValidCount (RulesStorage.tech_valid_count_)
#define TechCommerceCount (RulesStorage.tech_commerce_count_)
#define Rules (RulesStorage.rules_)

struct RulesWorldbuilder { // Alpha(x).txt
    // #WORLDBUILDER: Seeded land size of a standard world
    // Original bounds: 50 to 4000
    // Default value: 384
    int land_base;

    // #WORLDBUILDER: Additional land from LAND selection: x0, x1, x2
    // Original bounds: 0 to 2000
    // Default value: 256
    int land_mod;

    // #WORLDBUILDER: Base size of a land mass seed
    // Original bounds: 5 to 1000
    // Default value: 12
    int continent_base;

    // #WORLDBUILDER: Increased size from LAND selection: x0, x1, x2
    // Original bounds: 5 to 1000
    // Default value: 24
    int continent_mod;

    // #WORLDBUILDER: Base # of extra hills
    // Original bounds: 0 to 100
    // Default value: 1
    int hills_base;

    // #WORLDBUILDER: Additional hills from TIDAL selection: x0, x1, x2
    // Original bounds: 0 to 100
    // Default value: 2
    int hills_mod;

    // #WORLDBUILDER: Basic plateau size
    // Original bounds: 0 to 500
    // Default value: 4
    int plateau_base;

    // #WORLDBUILDER: Plateau modifier based on LAND selection: x0, x1, x2
    // Original bounds: 0 to 500
    // Default value: 8
    int plateau_mod;

    // #WORLDBUILDER: Basic # of rivers
    // Original bounds: 0 to 100
    // Default value: 8
    int rivers_base;

    // #WORLDBUILDER: Additional rivers based on RAIN selection
    // Original bounds: 0 to 100
    // Default value: 12
    int rivers_rain_mod;

    // #WORLDBUILDER: Latitude DIVISOR for temperature based on HEAT;
    // Smaller # increases effect of HEAT selection
    // Original bounds: 1 to 64
    // Default value: 14
    int solar_energy;

    // #WORLDBUILDER: Latitude DIVISOR for thermal banding; Smaller # widens hot bands
    // Original bounds: 1 to 64
    // Default value: 14
    int thermal_band;

    // #WORLDBUILDER: Latitude DIVISOR for thermal deviance; Smaller # increases randomness
    // Original bounds: 1 to 64
    // Default value: 8
    int thermal_deviance;

    // #WORLDBUILDER: Latitude DIVISOR for global warming;
    // Smaller # increases effect of warming
    // Original bounds: 1 to 64
    // Default value: 8
    int global_warming;

    // #WORLDBUILDER: Magnitude of sea level changes from ice cap melting/freezing
    // Original bounds: 1 to 100
    // Default value: 5
    int sea_level_rises;

    // #WORLDBUILDER: Size of cloud mass trapped by peaks
    // Original bounds: 0 to 20
    // Default value: 5
    int cloudmass_peaks;

    // #WORLDBUILDER: Size of cloud mass trapped by hills
    // Original bounds: 0 to 20
    // Default value: 3
    int cloudmass_hills;

    // #WORLDBUILDER: Multiplier for rainfall belts
    // Original bounds: 0 to 8
    // Default value: 1
    int rainfall_coeff;

    // #WORLDBUILDER: Encourages fractal to grow deep water
    // Original bounds: -100 to 100
    // Default value: 15
    int deep_water;

    // #WORLDBUILDER: Encourages fractal to grow shelf
    // Original bounds: -100 to 100
    // Default value: 10
    int shelf;

    // #WORLDBUILDER: Encourages highland plains
    // Original bounds: -100 to 100
    // Default value: 15
    int plains;

    // #WORLDBUILDER: Encourages wider beaches
    // Original bounds: -100 to 100
    // Default value: 10
    int beach;

    // #WORLDBUILDER: Encourages hills x TIDAL selection
    // Original bounds: 0 to 100
    // Default value: 10
    int hills;

    // #WORLDBUILDER: Encourages peaks
    // Original bounds: -100 to 100
    // Default value: 25
    int peaks;

    // #WORLDBUILDER: Fungus coefficient based on LIFE selection
    // Original bounds: 0 to 5
    // Default value: 1
    int fungus;

    // #WORLDBUILDER: Continent size ratios #1..#5
    // Original bounds: n/a. Defaults: 3, 6, 12, 18, 24.
    // Original 0x00585DDD..0x00585DF2 walks signed DWORDs at +0x64..+0x74.
    int cont_size_ratio[5];

    // #WORLDBUILDER: Higher # increases island count
    // Original bounds: 1 to 500
    // Default value: 36
    int islands;
};
static_assert(offsetof(RulesWorldbuilder, cont_size_ratio) == 0x64 &&
              offsetof(RulesWorldbuilder, islands) == 0x78 &&
              sizeof(RulesWorldbuilder) == 0x7C, "native world-builder transfer layout");

struct AlphaIniPref {
    uint32_t preferences;
    uint32_t more_preferences;
    uint32_t announce;
    uint32_t rules;
    uint32_t semaphore;
    uint32_t time_controls;
    uint32_t customize;
    uint32_t custom_world[7];
};

struct DefaultPref {
    int difficulty;
    int faction_id;
    uint32_t pad; // unused
    uint32_t map_type;
    uint32_t top_menu;
};

static const int NoneValue = -1;
static const int DisabledValue = -2;

static const int MaxResourceInfoNum = 9;
static const int MaxTimeControlNum = 6;
static const int MaxCompassNum = 8;
static const int MaxResourceNum = 4;
static const int MaxEnergyNum = 3;
static const int MaxDiffNum = 6;
// Parsed difficulty labels consumed by the FameWin score-detail painter.
// init.cpp remains their sole owner and parser-population site.
extern LPSTR Difficulty[MaxDiffNum];

extern LPCSTR AlphaxFileID;
// WORKAROUND(decl): the SCRIPT file name is ScriptPopupFile (0x00691B0C,
// game.h); this declaration has no definition and no user, but removing it
// shifts includers' counters (custom_planet 0.978 -> 0.926).
extern LPCSTR ScriptTxtID;
// THE RULES OBJECTS ARE REAL STORAGE, not typed pointers into the image.
// In the shipped binary each address below is zero-initialised data
// (image_data.py: past the bytes the file carries) that read_rules() and
// read_basic_rules() fill from ALPHAX.TXT/SCRIPT.TXT. Defined in init.cpp.
extern Label Labels;  // 0x009B90F8; storage and lifecycle owned by strings.cpp
extern RulesResourceinfo ResourceInfo[MaxResourceInfoNum];  // 0x00945F50
extern RulesTimeControl TimeControl[MaxTimeControlNum];     // 0x0094F1B8
extern RulesResource Resource[MaxResourceNum];              // 0x00946158
extern RulesEnergy Energy[MaxEnergyNum];                    // 0x0094A318
extern RulesWorldbuilder WorldBuilder;                      // 0x009502A8
extern AlphaIniPref AlphaIniPrefs;                          // 0x0094B464
extern DefaultPref DefaultPrefs;                            // 0x0094B350
extern PlayerData PlayersData[MaxPlayerNum];               // 0x0096C9E0

int __cdecl tech_name(LPSTR name);
int __cdecl chas_name(LPSTR name);
int __cdecl weap_name(LPSTR name);
int __cdecl arm_name(LPSTR name);
BOOL __cdecl read_basic_rules();
BOOL __cdecl read_tech();
void __cdecl read_faction(int player_id);
void __cdecl read_faction(Player *player, int toggle);
BOOL __cdecl read_factions();
void __cdecl noun_item(int *gender, int *plurality);
BOOL __cdecl read_units();
BOOL __cdecl read_rules(BOOL tgl_all_rules);
LPSTR __cdecl prefs_get(LPCSTR key_name, LPCSTR default_value, BOOL use_default);
uint32_t __cdecl default_prefs();
uint32_t __cdecl default_prefs2();
uint32_t __cdecl default_rules();
int __cdecl prefs_get(LPCSTR key_name, int default_value, BOOL use_default);
void __cdecl prefs_fac_load();
void __cdecl prefs_load(BOOL use_default);
void __cdecl prefs_put(LPCSTR key_name, LPCSTR value);
void __cdecl prefs_put(LPCSTR key_name, int value, BOOL tgl_binary);
void __cdecl prefs_save(BOOL save_factions);
void __cdecl prefs_use();
BOOL __cdecl labels_init();
// Alpha owns Compass storage and populates it from #COMPASS.
// say_orders indexes this parsed eight-direction table by waypoint direction.
extern LPSTR Compass[MaxCompassNum];
// Typed view over Compass's existing #COMPASS parsing and eight-entry
// lifetime. Each parsed LPSTR is passed directly to the table range check.
inline LPSTR __cdecl compass_name(int direction) {
    return StringTable.get(Compass[direction]);
}

// WORKAROUND(decl): the image loads a string-table offset into eax and sets
// ecx to StringTable before the push (draw_base_names 0x00468162, 0x004681AC,
// 0x004685C5), the shape of an argument passed through an inline rather than
// StringTable.get(expr) written at the call (which pushes from ecx first).
// The original header's name for this wrapper is unknown; label_get and
// compass_name are the same shape. Per site: 85 sites in 21 units take it
// (AlphaMenu::menu_init, AlphaMenu::check, Console::editor_diff and
// make_a_proposal exact with it); the image rejects it at most others.
inline LPSTR table_text(LPSTR offset) {
    return StringTable.get(offset);
}

LPSTR __cdecl label_get(int label_offset);

int __cdecl default_warn();

void __cdecl labels_shutdown();

// Forward declarations from text.h: alpha.h is included before text.h at
// most of its call sites (e.g. init.cpp itself), so tech_item below needs
// these visible without pulling in the whole header.
LPSTR __cdecl text_get();
LPSTR __cdecl text_item();

MEASURED inline int __cdecl tech_item() {
    text_get();
    return tech_name(text_item());
}

MEASURED inline void __cdecl clear_faction(Player *player) {
    player->rule_tech_selected = 0;
    player->rule_morale = 0;
    player->rule_research = 0;
    player->rule_drone = 0;
    player->rule_talent = 0;
    player->rule_energy = 0;
    player->rule_interest = 0;
    player->rule_population = 0;
    // THE LAST FIVE ARE NOT IN DECLARATION ORDER. The image writes 0x508 and
    // 0x50C - rule_flags and faction_bonus_count - before 0x4FC, 0x500 and
    // 0x504, at 0x00586029.
    player->rule_hurry = 100;
    player->rule_techcost = 100;
    player->rule_flags = 0;
    player->faction_bonus_count = 0;
    player->rule_psi = 0;
    player->rule_sharetech = 0;
    player->rule_commerce = 0;
}

// BODY IN alpha.h: "Original Offset: n/a" - a helper the recovery added, not
// a function the image has its own address for. `say_base` (base.cpp) needs
// it to fold to `StringTable.get(...)` the way the image does.
// Measured 2026-11-19 over all 5,574 markers: `inline` and `__forceinline`
// compile identically, with or without the named local. The local is load-
// bearing (the label offset is loaded before ecx is set, as through an LPSTR
// parameter): the plain `return StringTable.get(Labels.strings_ptr[k]);`
// body loses 66 exact functions and gains 4, with EH numbering worse in 15
// functions and call counts worse in 12; a written-out macro is worse still.
// Sites whose image evaluates the label at its own argument position
// (interlude's CARETAKE parse_says) are written out instead.
inline LPSTR __cdecl label_get(int label_offset) {
    LPSTR label_value = Labels.strings_ptr[label_offset];
    return StringTable.get(label_value);
}

// The header's second label reader: a plain one-level inline with no named
// local. Its expansion spends /Ob2 budget like label_get's, but the label
// value is an anonymous temporary that takes the S1 round-robin scratch
// register (label_get's named local takes the lowest free one). The image
// needs both: name_proto 0x0057E040 (two collision suffixes), save_game
// 0x005A9EB0 and DipEdit/custom_my_faction (console_commands.cpp) each need
// the inline level for the budget and the rotated register for the label.
// WORKAROUND(decl): name provisional; the Mac build (CodeWarrior) inlines
// every label reader and keeps no out-of-line copy to name it.
inline LPSTR __cdecl label_text(int label_offset) {
    return StringTable.get(Labels.strings_ptr[label_offset]);
}

// say_label is a header inline like says and space: the image calls it out
// of line only from probe (one site), whose object contributes the copy just
// after probe (0x005A5880, beside space's), and expands it elsewhere.
MEASURED inline void __cdecl say_label(int label_offset) {   // 005A5880
    LPSTR label_value = Labels.strings_ptr[label_offset];
    strcat(StringTemp, StringTable.get(label_value));
}


// WORKAROUND(decl): these two declarations name helpers that no longer exist
// (NetDaemon::synch now does its own rule compaction). Removing them flips
// corner_the_market (0x004E2000) and action_give (0x004CEDE0) from BYTE_EXACT
// to MNEMONIC_ONLY; keep them until the header's original declaration set is
// reconstructed.
namespace NetDaemonSyncRules {
bool copy_rule_wire_chunk(int opcode, size_t offset, unsigned char *chunk,
                          size_t count, bool packet_to_owner,
                          unsigned char *shared_staging);
}
