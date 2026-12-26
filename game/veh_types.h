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
#include <stdio.h>
#include <stddef.h>
#include <string.h>
#include "time.h"

// veh.cpp searches the prototype history stored in terran.cpp. The
// integer predicate return matches the original full-EAX caller protocol.
int __cdecl is_bunged(int faction_id, int chassis_id, int weapon_id,
                       int armor_id, int ability_flags, int reactor_id);
void __cdecl clear_bunglist(int faction_id);
void __cdecl proto_bung_put(int faction_id, int proto_id);
// The faction prototype-design list. 0x0094B558, eight factions x 64 entries x
// 8 bytes - one entry is VehPrototype's ability_flags dword followed by its
// chassis/weapon/armor/reactor bytes, which is exactly the 8 bytes
// 0x0057DF30 copies in. clear_bunglist (0x0057DF00) fills a faction's 64 with
// -1 then 0xFF, which is why the comparison bytes sit at +4..+7 and the dword
// at +0. game_data transfers the whole table inline (0x005A7C54..0x005A7CC9).
struct ProtoBung {
    uint32_t ability_flags;
    uint8_t chassis_id;
    uint8_t weapon_id;
    uint8_t armor_id;
    uint8_t reactor_id;
};
extern ProtoBung BungList[8][64];
extern uint32_t VehTerraformStingLatch;
// Source-owned drowned-base announcement state used by planet strikes.
extern int TerraformDrownedBaseId;
int __cdecl shoot(int attacker_faction, int defender_faction, int x, int y);
int __cdecl planet_busting(int vehicle_id, int x, int y);
// Prototype naming, retirement, and pruning are source-owned in veh.cpp;
// these cdecl declarations close the DesignWin editor call paths.
void __cdecl name_proto(char *name, int prototype, int faction, int chassis,
                       int weapon, int armor, int abilities, int reactor);
int __cdecl propose_proto(int faction_id, int chassis, int weapon, int armor,
                          int abilities, int reactor, int design_category,
                          char *name);
void __cdecl retire_proto(int prototype_id, int faction_id);
void __cdecl prune_protos(int faction_id, int prototype_id, int options);
void __cdecl action_give(int vehicle_id, int faction_id);
void __cdecl action_oblit(int veh_id, int base_id);
void __cdecl action_tectonic(int vehicle_id, int x, int y);
void __cdecl action_fungal(int vehicle_id, int x, int y);
int __cdecl shoot_it(int attacker_faction, int defender_faction,
                     int x, int y, int fungal_attack);
int __cdecl veh_init(int prototype, int faction, int x, int y);
int __cdecl veh_find(int x, int y, int faction, int exclude);
// Automatic prototype chooser, implemented in veh.cpp.
void __cdecl consider_designs(int faction_id);

struct VOX_Vect;
struct VOX_Matrix;
class Caviar;
class Buffer;

extern VOX_Vect VehicleFacetNormals[4][7][7][7][7];
extern VOX_Vect VehDrawCameraOrientation;
extern VOX_Vect VehLightDirMap;
extern VOX_Vect VehGunDeltaMount;
extern VOX_Vect VehPodShift;
extern VOX_Vect VehicleHovercraftGunOffset;
extern VOX_Vect VehicleLightsHoverOffset;
extern VOX_Vect VehInfantryOffset;
extern int VehDrawAnimationStep;
void __cdecl vehdraw_construct_vehicle(int veh_id, Caviar *renderer);
void __cdecl vehdraw_construct_vehicle(int faction_id, int chassis, int weapon,
                                      int armor, int reactor, uint32_t abilities,
                                      Caviar *renderer);
void __cdecl vehdraw_construct_abil(uint32_t abilities, Caviar *renderer, int faction_id);
void __cdecl vehdraw_construct_chassis(int faction_id, int chassis, int weapon,
                                      int armor, int reactor, Caviar *renderer);
void __cdecl vehdraw_construct_weapon(int faction_id, int chassis, int weapon, Caviar *renderer);
void __cdecl vehdraw_construct_armor(int faction_id, int chassis, int weapon,
                                    int armor, int transparent, Caviar *renderer);
void __cdecl vehdraw_construct_reactor(int faction_id, int chassis, int weapon,
                                      int reactor, uint32_t abilities, Caviar *renderer);
void __cdecl vehdraw_setup();
extern int VehicleTurnIndex;
int __cdecl vehdraw_turn_start(int veh_id, int direction, int speed, int flags);
void __cdecl vehdraw_turn(Buffer *buffer, int x, int y, int frame, int zoom);
void __cdecl vehdraw_scoot_start(int veh_id, int direction, int steps, int flags);
void __cdecl vehdraw_scoot(Buffer *buffer, int x, int y, int frame, int zoom);
void __cdecl vehdraw_draw(Buffer *buffer, int veh_id, int x, int y, int flags,
                          int zoom, int terrain);
extern int VehDrawPositionX;
extern int VehDrawPositionY;
extern int VehDrawPositionVehicle;
extern int VehDrawScootFacing;
extern int VehicleScootSteps;
extern VOX_Vect VehicleDrawMovementInitialNormal;
extern VOX_Vect VehicleMoveMidNormal;
extern VOX_Vect VehicleMovementInitialNormalStep;
extern VOX_Vect VehDrawScootSecondIncrement;
void __cdecl compute_camera(VOX_Vect *normal, VOX_Matrix *matrix);
void __cdecl vehdraw_compute_facet_normals();
extern int VehDrawSuppressedVehicle;
// Original689F28/2C selection scratch words; semantic roles are provisional.
extern int BattleDrawAttacker;
extern int BattleDrawDefender;
int __cdecl pick_top_veh(int veh_id);
int __cdecl veh_draw(Buffer *buffer, int veh_id, int screen_x, int screen_y,
                     int zoom, int flags, int frame);
void __cdecl vehdraw_unk1(Buffer *buffer, int vehicle_id, int x, int y,
                         unsigned int flags, int scale_numerator,
                         int scale_denominator, int terrain);
void __cdecl veh_scoot(int veh_id, int tile_x, int tile_y, int direction, int flags);
extern int FastUnitAnim;
int __cdecl boom(int x, int y, int flags);
extern int CombatEffectLevel;  // producer 0x00500B60, original cell 0x0090F7D4

 /*
  * Vehicle/unit related objects, variables and functions.
  */
enum VehMorale {
    MORALE_VERY_GREEN = 0,
    MORALE_GREEN = 1,
    MORALE_DISCIPLINED = 2,
    MORALE_HARDENED = 3,
    MORALE_VETERAN = 4,
    MORALE_COMMANDO = 5,
    MORALE_ELITE = 6,
};

enum VehBasic {
    BSC_COLONY_POD = 0,
    BSC_FORMERS = 1,
    BSC_SCOUT_PATROL = 2,
    BSC_TRANSPORT_FOIL = 3,
    BSC_SEA_FORMERS = 4,
    BSC_SUPPLY_CRAWLER = 5,
    BSC_PROBE_TEAM = 6,
    BSC_ALIEN_ARTIFACT = 7,
    BSC_MIND_WORMS = 8,
    BSC_ISLE_OF_THE_DEEP = 9,
    BSC_LOCUSTS_OF_CHIRON = 10,
    BSC_UNITY_ROVER = 11,
    BSC_UNITY_SCOUT_CHOPPER = 12,
    BSC_UNITY_FOIL = 13,
    BSC_SEALURK = 14,
    BSC_SPORE_LAUNCHER = 15,
    BSC_BATTLE_OGRE_MK1 = 16,
    BSC_BATTLE_OGRE_MK2 = 17,
    BSC_BATTLE_OGRE_MK3 = 18,
    BSC_FUNGAL_TOWER = 19,
    BSC_UNITY_MINING_LASER = 20,
    BSC_SEA_ESCAPE_POD = 21,
    BSC_UNITY_GUNSHIP = 22,
};

enum VehTriad {
    TRIAD_LAND = 0,
    TRIAD_SEA = 1,
    TRIAD_AIR = 2,
};

enum VehAbilitiesBitfield {
    ABL_SUPER_TERRAFORMER = 0x1,
    ABL_DEEP_RADAR = 0x2,
    ABL_CLOAKED = 0x4,
    ABL_AMPHIBIOUS = 0x8,
    ABL_DROP_POD = 0x10,
    ABL_AIR_SUPERIORITY = 0x20,
    ABL_DEEP_PRESSURE_HULL = 0x40,
    ABL_CARRIER = 0x80,
    ABL_AAA = 0x100,
    ABL_COMM_JAMMER = 0x200,
    ABL_ANTIGRAV_STRUTS = 0x400,
    ABL_EMPATHIC = 0x800,
    ABL_POLY_ENCRYPTION = 0x1000,
    ABL_FUNGICIDAL = 0x2000,
    ABL_TRAINED = 0x4000,
    ABL_ARTILLERY = 0x8000,
    ABL_CLEAN_REACTOR = 0x10000,
    ABL_BLINK_DISPLACER = 0x20000,
    ABL_TRANCE = 0x40000,
    ABL_HEAVY_TRANSPORT = 0x80000,
    ABL_NERVE_GAS = 0x100000,
    ABL_REPAIR = 0x200000,
    ABL_POLICE_2X = 0x400000,
    ABL_SLOW = 0x800000,
    ABL_SOPORIFIC_GAS = 0x1000000,
    ABL_DISSOCIATIVE_WAVE = 0x2000000,
    ABL_MARINE_DETACHMENT = 0x4000000,
    ABL_FUEL_NANOCELLS = 0x8000000,
    ABL_ALGO_ENHANCEMENT = 0x10000000,
};

enum VehAbilityFlagBitfield {
    AFLAG_ALLOWED_LAND_UNIT = 0x1,
    AFLAG_ALLOWED_SEA_UNIT = 0x2,
    AFLAG_ALLOWED_AIR_UNIT = 0x4,
    AFLAG_ALLOWED_COMBAT_UNIT = 0x8,
    AFLAG_ALLOWED_TERRAFORM_UNIT = 0x10,
    AFLAG_ALLOWED_NONCOMBAT_UNIT = 0x20,
    AFLAG_NOT_ALLOWED_PROBE_TEAM = 0x40,
    AFLAG_NOT_ALLOWED_PSI_UNIT = 0x80,
    AFLAG_TRANSPORT_ONLY_UNIT = 0x100,
    AFLAG_NOT_ALLOWED_FAST_UNIT = 0x200,
    AFLAG_COST_INC_LAND_UNIT = 0x400,
    AFLAG_ONLY_PROBE_TEAM = 0x800,
};

enum VehPrototypeFlagBitfield {
    PROTO_ACTIVE = 0x1, // if this bit is zero, prototype has been retired
    PROTO_CUSTOM_NAME_SET = 0x2,
    PROTO_TYPED_COMPLETE = 0x4,
    // Both are set by mention_prototypes (0x0053A230) and read by
    // scan_prototypes (0x0053A4A0), which will not offer up a prototype that
    // already carries the bit its treaty state cares about. 0x10 goes onto
    // every prototype of the speaking faction once it has mentioned any of
    // them; 0x20 goes onto the one mentioned to a pact partner.
    PROTO_UNK_10 = 0x10,
    PROTO_UNK_20 = 0x20,
};

enum VehOrders {
    ORDER_NONE = 0,              //  -
    ORDER_SENTRY_BOARD = 1,      // (L)
    ORDER_HOLD = 2,              // (H); Hold (set 1st waypoint (-1, 0)), Hold 10 (-1, 10), On Alert
    ORDER_CONVOY = 3,            // (O)
    ORDER_FARM = 4,              // (f)
    ORDER_SOIL_ENRICHER = 5,     // (f)
    ORDER_MINE = 6,              // (M)
    ORDER_SOLAR_COLLECTOR = 7,   // (S)
    ORDER_PLANT_FOREST = 8,      // (F)
    ORDER_ROAD = 9,              // (R)
    ORDER_MAGTUBE = 10,          // (R)
    ORDER_BUNKER = 11,           // (K)
    ORDER_AIRBASE = 12,          // (.)
    ORDER_SENSOR_ARRAY = 13,     // (O)
    ORDER_REMOVE_FUNGUS = 14,    // (F)
    ORDER_PLANT_FUNGUS = 15,     // (F)
    ORDER_CONDENSER = 16,        // (N)
    ORDER_ECHELON_MIRROR = 17,   // (E)
    ORDER_THERMAL_BOREHOLE = 18, // (B)
    ORDER_DRILL_AQUIFIER = 19,   // (Q)
    ORDER_TERRAFORM_UP = 20,     // (])
    ORDER_TERRAFORM_DOWN = 21,   // ([)
    ORDER_TERRAFORM_LEVEL = 22,  // (_)
    ORDER_PLACE_MONOLITH = 23,   // (?)
    ORDER_MOVE_TO = 24,          // (G); Move unit to here, Go to Base, Group go to, Patrol
    ORDER_MOVE = 25,             // (>); Only used in a few places, seems to be buggy mechanic
    ORDER_EXPLORE = 26,          // (/); not set via shortcut, AI related?
    ORDER_ROAD_TO = 27,          // (r)
    ORDER_MAGTUBE_TO = 28,       // (t)
    // 29                        // max value for normal orders, seems to be unused
    ORDER_AI_MOVE_TO = 88,       //  - ; ORDER_MOVE_TO (0x18) | 0x40 > 0x58 ? only used by AI funcs
};

enum VehOrdersAutoType {
    ORDERA_TERRA_AUTO_FULL = 0,
    ORDERA_TERRA_AUTO_ROAD = 1,
    ORDERA_TERRA_AUTO_MAGTUBE = 2,
    ORDERA_TERRA_AUTOIMPROVE_BASE = 3,
    ORDERA_TERRA_FARM_SOLAR_ROAD = 4,
    ORDERA_TERRA_FARM_MINE_ROAD = 5, // displayed incorrectly as 'Mine+Solar+Road' (labels.txt:L411)
    ORDERA_TERRA_AUTO_FUNGUS_REM = 6,
    ORDERA_TERRA_AUTOMATIC_SENSOR = 7,
    // 8 unused?
    // 9 unused?
    ORDERA_BOMBING_RUN = 10, // air units only
    ORDERA_ON_ALERT = 11,
    ORDERA_AUTOMATE_AIR_DEFENSE = 12,
};

enum VehFlagsBitfield {
    // repair_phase (00526030) ages these two one unit in four each turn: bit 2 is cleared if it
    // is set, otherwise bit 1 is, so the pair is a two-step countdown rather than two independent
    // flags. What it counts down to is not recovered.
    VFLAG_UNK_1 = 0x1,
    VFLAG_UNK_2 = 0x2,
    VFLAG_PROBE_PACT_OPERATIONS = 0x4,
    VFLAG_IS_OBJECTIVE = 0x20,
    VFLAG_LURKER = 0x40,
    VFLAG_START_RAND_LOCATION = 0x80,
    VFLAG_START_RAND_MONOLITH = 0x100,
    VFLAG_START_RAND_FUNGUS = 0x200,
    VFLAG_INVISIBLE = 0x400,
    VFLAG_UNK_1000 = 0x1000, // cleared for every one of a faction's units by repair_phase
};

enum VehStateBitfield {
    VSTATE_IN_TRANSPORT = 0x1,
    VSTATE_UNK_2 = 0x2,
    VSTATE_FOUGHT_THIS_TURN = 0x4, // inferred (H11): set on combatants in battle; repair skips them
    VSTATE_ATTACKED_IN_FIELD = 0x8, // inferred (H13): battle_fight sets it on a defender hit outside a base; repair_phase clears it at a base, bunker or airbase
    VSTATE_REQUIRES_SUPPORT = 0x10,
    VSTATE_MADE_AIRDROP = 0x20,
    VSTATE_UNK_40 = 0x40,
    VSTATE_DESIGNATE_DEFENDER = 0x80,
    VSTATE_MONOLITH_UPGRADED = 0x100,
    VSTATE_AUTOMATED = 0x200, // inferred (H13): set by base_production for governor GOV_NEW_VEH_FULLY_AUTO units and by ReportIf automate; veh_wake/BaseWin::production clear it
    VSTATE_UNK_400 = 0x400,
    VSTATE_UNK_800 = 0x800,
    VSTATE_UNK_1000 = 0x1000,
    VSTATE_UNK_2000 = 0x2000,
    VSTATE_EXPLORE = 0x4000,
    VSTATE_UNK_8000 = 0x8000,
    VSTATE_HAS_FACING = 0x10000, // inferred (H13): set when a move stores Veh::facing; Path::move passes facing to find only while set
    // Inferred (H11): the AI's attack assignment (veh_queries.cpp, rnd tag
    // "MARAUDER"): a free raider, or a unit sent at the faction's x/y_target;
    // both bits once the target is gone.
    VSTATE_MARAUDER = 0x20000,
    VSTATE_TARGET_ASSIGNED = 0x40000,
    VSTATE_USED_NERVE_GAS = 0x80000, // set/reset on attacking Veh after each attack
    VSTATE_UNK_100000 = 0x100000,
    VSTATE_PACIFISM_DRONE = 0x200000,
    VSTATE_PACIFISM_FREE_SKIP = 0x400000,
    VSTATE_ASSISTANT_WORM = 0x800000, // Int: Brood Trainer; Human player's 1st spawned Mind Worm
    VSTATE_PATROL = 0x1000000, // inferred (H13): action_patrol sets it with VSTATE_AUTOMATED (0x1000200); Path::move drops both when the route fails
    VSTATE_UNK_2000000 = 0x2000000,
    VSTATE_CRAWLING = 0x4000000, // more than just crawling, terraforming also?
    VSTATE_UNK_8000000 = 0x8000000,
    VSTATE_UNK_10000000 = 0x10000000,
    VSTATE_UNK_20000000 = 0x20000000,
    VSTATE_UNK_40000000 = 0x40000000,
    VSTATE_UNK_80000000 = 0x80000000,
};

enum VehWeaponMode {
    WPN_MODE_PROJECTILE = 0,
    WPN_MODE_ENERGY = 1,
    WPN_MODE_MISSILE = 2,
    WPN_MODE_TRANSPORT = 7,
    WPN_MODE_COLONIST = 8,
    WPN_MODE_TERRAFORMER = 9,
    WPN_MODE_CONVOY = 10,
    WPN_MODE_INFOWAR = 11,
    WPN_MODE_ARTIFACT = 12,
};

enum VehPlan {
    PLAN_OFFENSIVE = 0,
    PLAN_COMBAT = 1,
    PLAN_DEFENSIVE = 2,
    PLAN_RECONNAISANCE = 3,
    PLAN_AIR_SUPERIORITY = 4,
    PLAN_PLANET_BUSTER = 5,
    PLAN_NAVAL_SUPERIORITY = 6,
    PLAN_NAVAL_TRANSPORT = 7,
    PLAN_COLONIZATION = 8,
    PLAN_TERRAFORMING = 9,
    PLAN_SUPPLY_CONVOY = 10,
    PLAN_INFO_WARFARE = 11,
    PLAN_ALIEN_ARTIFACT = 12,
    PLAN_TECTONIC_MISSILE = 13,
    PLAN_FUNGAL_MISSILE = 14,
};

enum VehWeapon {
    WPN_HAND_WEAPONS = 0,
    WPN_LASER = 1,
    WPN_PARTICLE_IMPACTOR = 2,
    WPN_GATLING_LASER = 3,
    WPN_MISSILE_LAUNCHER = 4,
    WPN_CHAOS_GUN = 5,
    WPN_FUSION_LASER = 6,
    WPN_TACHYON_BOLT = 7,
    WPN_PLASMA_SHARD = 8,
    WPN_QUANTUM_LASER = 9,
    WPN_GRAVITON_GUN = 10,
    WPN_SINGULARITY_LASER = 11,
    WPN_RESONANCE_LASER = 12,
    WPN_RESONANCE_BOLT = 13,
    WPN_STRING_DISRUPTOR = 14,
    WPN_PSI_ATTACK = 15,
    WPN_PLANET_BUSTER = 16,
    WPN_COLONY_MODULE = 17,
    WPN_TERRAFORMING_UNIT = 18,
    WPN_TROOP_TRANSPORT = 19,
    WPN_SUPPLY_TRANSPORT = 20,
    WPN_PROBE_TEAM = 21,
    WPN_ALIEN_ARTIFACT = 22,
    WPN_CONVENTIONAL_PAYLOAD = 23,
    WPN_TECTONIC_PAYLOAD = 24,
    WPN_FUNGAL_PAYLOAD = 25,
};

enum VehArmor {
    ARM_NO_ARMOR = 0,
    ARM_SYNTHMETAL_ARMOR = 1,
    ARM_PLASMA_STEEL_ARMOR = 2,
    ARM_SILKSTEEL_ARMOR = 3,
    ARM_PHOTON_WALL = 4,
    ARM_PROBABILITY_SHEATH = 5,
    ARM_NEUTRONIUM_ARMOR = 6,
    ARM_ANTIMATTER_PLATE = 7,
    ARM_STASIS_GENERATOR = 8,
    ARM_PSI_DEFENSE = 9,
    ARM_PULSE_3_ARMOR = 10,
    ARM_RESONANCE_3_ARMOR = 11,
    ARM_PULSE_8_ARMOR = 12,
    ARM_RESONANCE_8_ARMOR = 13,
};

enum VehChassis {
    CHSI_INFANTRY = 0,
    CHSI_SPEEDER = 1,
    CHSI_HOVERTANK = 2,
    CHSI_FOIL = 3,
    CHSI_CRUISER = 4,
    CHSI_NEEDLEJET = 5,
    CHSI_COPTER = 6,
    CHSI_GRAVSHIP = 7,
    CHSI_MISSILE = 8,
};

enum VehReactor {
    RECT_FISSION = 1,
    RECT_FUSION = 2,
    RECT_QUANTUM = 3,
    RECT_SINGULARITY = 4,
};

struct RulesChassis {
    LPSTR offsv_1_name;
    LPSTR offsv_2_name;
    LPSTR offsv_lrg_name;
    LPSTR defsv_1_name;
    LPSTR defsv_2_name;
    LPSTR defsv_lrg_name;
    uint32_t offsv_1_gender;
    uint32_t offsv_2_gender;
    uint32_t offsv_lrg_gender;
    uint32_t defsv_1_gender;
    uint32_t defsv_2_gender;
    uint32_t defsv_lrg_gender;
    BOOL offsv_1_plural;
    BOOL offsv_2_plural;
    BOOL offsv_lrg_plural;
    BOOL defsv_1_plural;
    BOOL defsv_2_plural;
    BOOL defsv_lrg_plural;
    uint8_t speed;
    uint8_t triad;
    uint8_t range;
    uint8_t cargo;
    uint8_t cost; // TODO: expand to uint32_t in future
    uint8_t missile; // treated as boolean
    uint8_t sprite_flag_x_off[8];
    uint8_t sprite_flag_y_off[8];
    uint8_t sprite_unk1_x_off[8];
    uint8_t sprite_unk1_y_off[8];
    uint8_t sprite_unk2_x_off[8];
    uint8_t sprite_unk2_y_off[8];
    uint8_t sprite_unk3_x_off[8];
    uint8_t sprite_unk3_y_off[8];
    int16_t preq_tech;
};

// THE STRIDE THE IMAGE INDEXES `Chassis` (0x0094A330) BY, read off 497
// call sites by tools/derive_array_strides.py - e.g. 0x0040B87A, 0x0040DAD3. That
// number is a measurement of the binary; `sizeof` below is the compiler's
// arithmetic over the members declared above. The two were computed from
// different things and agree, which is what the assertion records.
static_assert(sizeof(RulesChassis) == 0x90,
              "RulesChassis layout must match the original executable");


struct RulesWeapon {
    LPSTR name;
    LPSTR name_short;
    int8_t offense_rating;
    int8_t icon;
    uint8_t mode;
    uint8_t cost;
    int16_t preq_tech;
    int16_t padding;
};

// THE ARRAY EXACTLY FILLS THE SPACE BETWEEN ITS BASE AND THE NEXT NAMED
// GLOBAL, which is what makes this a measurement and not a restatement.
// `Weapon` sits at 0x0094AE60 and `SocialCategories` at 0x0094B000, a gap of
// 0x1A0. 26 elements of 0x10 is 0x1A0 - exactly that,
// with nothing left over. A wrong element size would either overflow the
// neighbour or leave a hole, and the element count is the tree's own
// (the [26] in game/veh.cpp).
//
// This is the SINGLETON-AND-ARRAY case that tools/derive_array_strides.py
// cannot reach: it reads a stride off an index computation, and code that
// walks these tables with a pointer never computes one.
static_assert(sizeof(RulesWeapon) == 0x10,
              "RulesWeapon layout must match the original executable");


struct RulesArmor {
    LPSTR name;
    LPSTR name_short;
    int8_t defense_rating;
    uint8_t mode;
    uint8_t cost;
    uint8_t padding1;
    int16_t preq_tech;
    int16_t padding2;
};

// THE ARRAY EXACTLY FILLS THE SPACE BETWEEN ITS BASE AND THE NEXT NAMED
// GLOBAL, which is what makes this a measurement and not a restatement.
// `Armor` sits at 0x0094F278 and `Technology` at 0x0094F358, a gap of
// 0xE0. 14 elements of 0x10 is 0xE0 - exactly that,
// with nothing left over. A wrong element size would either overflow the
// neighbour or leave a hole, and the element count is the tree's own
// (the [14] in game/veh.cpp).
//
// This is the SINGLETON-AND-ARRAY case that tools/derive_array_strides.py
// cannot reach: it reads a stride off an index computation, and code that
// walks these tables with a pointer never computes one.
static_assert(sizeof(RulesArmor) == 0x10,
              "RulesArmor layout must match the original executable");


struct Veh {
    int16_t x;
    int16_t y;
    uint32_t state; // see VehStateBitfield
    int16_t flags; // see VehFlagsBitfield
    int16_t proto_id;
    uint16_t unk_1; // seems to only be set by veh_clear()
    uint8_t faction_id;
    uint8_t year_end_lurking;
    uint8_t dmg_incurred; // damaged taken
    int8_t order; // see VehOrders
    uint8_t waypoint_count;
    uint8_t patrol_current_point;
    int16_t waypoint_x[4]; // [0] duals as transport veh id if unit is sentry/board
    int16_t waypoint_y[4];
    uint8_t morale;
    uint8_t terraforming_turns;
    uint8_t order_auto_type; // see VehOrdersAutoType
    uint8_t visibility; // faction bitfield of who can currently see Veh excluding owner
    uint8_t moves_expended; // stored as road moves (x3)
    // Turn setup reads the old facing and stores the new eight-way direction.
    // RECOVERY_MEMBER: v1 Veh facing 0x29 0x004BF8D0
    int8_t facing;
    // Inferred (H11): move-stall counter. The move loop (orders.cpp) adds 1
    // per stalled step (8 when reversing), asks KEEPMOVING at 0x20 and skips
    // the unit at 24; veh_clear and order changes reset it.
    uint8_t move_stall_count;
    uint8_t move_to_ai_type; // shown as status icon with debug mode active
    // 000 00 000 : framed faction : secondary options : primary action id (0-7)
    // secondary options: THOUGHTMENU, ADVVIRUS, DECIPHER, SUBVERTMENU
    // 000 0 0000 : framed faction : n/a : probe action id (8) ; Freeing Captured Leaders only
    uint8_t probe_action; // see above and ProbePrimaryAction, last action taken by probe team
    int8_t probe_sabotage_id;  // for targeted sabotage: production: 0, abort: 99, or facility id
    int16_t home_base_id;
    int16_t next_veh_id_stack;
    int16_t prev_veh_id_stack;
};

static_assert(sizeof(Veh) == 0x34,  // yitzi 0x34
              "Veh layout must match the original executable");

struct VehPrototype {
    char veh_name[32];
    uint32_t ability_flags;
    uint8_t chassis_id;
    uint8_t weapon_id;
    uint8_t armor_id;
    uint8_t reactor_id;
    uint8_t carry_capacity;
    uint8_t cost;
    uint8_t plan;
    // Inferred (H11): the AI design class make_proto stores beside plan
    // (1 attack, 2 defend, 3 balanced, 4/5 fast, 10 scout, 13/14/22/23
    // missiles, 0x20 + weapon mode for non-combat); BaseWin groups by it.
    uint8_t category;
    uint8_t obsolete_factions; // faction bitfield of those who marked this prototype obsolete
    int8_t combat_factions; // faction bitfield for those that have seen it in combat (atk/def)
    int8_t icon_offset;
    int8_t padding; // unused
    int16_t flags; // see veh_prototype_flag_bitfield
    int16_t preq_tech; // only set for predefined alpha/x.txt units
};

static_assert(sizeof(VehPrototype) == 0x34,  // yitzi 0x34
              "VehPrototype layout must match the original executable");

struct RulesReactor {
    LPSTR name;
    LPSTR name_short;
    int16_t preq_tech;
    uint16_t power; // Bug fix: this value isn't originally set
};

struct RulesAbility {
    LPSTR name;
    LPSTR description;
    LPSTR abbreviation;
    int cost_factor;
    int unk_1; // only referenced in NetDaemon::synch
    uint32_t flags;
    int16_t preq_tech;
    uint16_t padding;
};

struct RulesMorale {
    LPSTR name;
    LPSTR name_lifecycle;
};

struct RulesCombatMode {
    LPSTR name;
    LPSTR hyphened;
    LPSTR abbrev;
    LPSTR letter;
};

struct RulesOrder {
    // Land is element 0 and sea is element 1: the image indexes the pair by
    // (land == 0) at 0x004316F8 and fills it in a dec/jne loop (0x00587507).
    LPSTR order[2];
    LPSTR letter;
};

static const int MaxChassisNum = 9;
// The physical rules bank has nineteen records; only nine are ordinary chassis.
static const int ChassisStorageCount = 19;
static const int MaxWeaponNum = 26;
static const int MaxArmorNum = 14;
static const int MaxVehProtoNum = 512;
static const int MaxVehProtoFactionNum = 64; // Limit per faction + max predefined from alpha/x.txt
static const int MaxReactorNum = 4;
static const int MaxAbilityNum = 29;
static const int MaxMoraleNum = 7;
static const int MaxDefenseModeNum = 3;
static const int MaxOffenseModeNum = 3;
static const int MaxOrderNum = 30;
static const int MaxPlanNum = 15;
static const int MaxTriadNum = 3;

// ===== MANAGED GLOBALS - real objects, defined in veh.cpp =====
// In the shipped image these tables live at the fixed data addresses in the
// comments. `image_data.py` reads every base as ZERO at run time - they all
// sit past the file-backed end of .data - and the alpha.txt / x.txt loaders
// fill them. Each was a `T *const Name = (T *)0xADDRESS` binding, which read
// and wrote the image's addresses directly: unmapped memory in this build.
// The real objects carry the public names now; `Name[i].field` compiles to
// the same displaced addressing, the immediate discounted as a relocation.
extern VehPrototype VehPrototypes[MaxVehProtoNum];  // 0x009AB868, 0x34 stride
// 2049 slots: veh_fake() clears the fake id 2048, and Order (0x0096C878)
// bounds the table - 2049 * 0x34 ends at 0x0096C85C, the largest slot count
// that fits before it.
extern Veh Vehs[2049];  // 0x00952828, 0x34 stride
