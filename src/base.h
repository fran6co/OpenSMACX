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
void __cdecl action_staple(int base_id);

#include "general.h"  // bitmask, which has_fac below calls

class Buffer;

 /*
  * Base related objects, variables and functions.
  */
enum FacilityId {
    FAC_HEADQUARTERS = 1,
    FAC_CHILDREN_CRECHE = 2,
    FAC_RECYCLING_TANKS = 3,
    FAC_PERIMETER_DEFENSE = 4,
    FAC_TACHYON_FIELD = 5,
    FAC_RECREATION_COMMONS = 6,
    FAC_ENERGY_BANK = 7,
    FAC_NETWORK_NODE = 8,
    FAC_BIOLOGY_LAB = 9,
    FAC_SKUNKWORKS = 10,
    FAC_HOLOGRAM_THEATRE = 11,
    FAC_PARADISE_GARDEN = 12,
    FAC_TREE_FARM = 13,
    FAC_HYBRID_FOREST = 14,
    FAC_FUSION_LAB = 15,
    FAC_QUANTUM_LAB = 16,
    FAC_RESEARCH_HOSPITAL = 17,
    FAC_NANOHOSPITAL = 18,
    FAC_ROBOTIC_ASSEMBLY_PLANT = 19,
    FAC_NANOREPLICATOR = 20,
    FAC_QUANTUM_CONVERTER = 21,
    FAC_GENEJACK_FACTORY = 22,
    FAC_PUNISHMENT_SPHERE = 23,
    FAC_HAB_COMPLEX = 24,
    FAC_HABITATION_DOME = 25,
    FAC_PRESSURE_DOME = 26,
    FAC_COMMAND_CENTER = 27,
    FAC_NAVAL_YARD = 28,
    FAC_AEROSPACE_COMPLEX = 29,
    FAC_BIOENHANCEMENT_CENTER = 30,
    FAC_CENTAURI_PRESERVE = 31,
    FAC_TEMPLE_OF_PLANET = 32,
    FAC_PSI_GATE = 33,
    FAC_COVERT_OPS_CENTER = 34,
    FAC_BROOD_PIT = 35,
    FAC_AQUAFARM = 36,
    FAC_SUBSEA_TRUNKLINE = 37,
    FAC_THERMOCLINE_TRANSDUCER = 38,
    FAC_FLECHETTE_DEFENSE_SYS = 39,
    FAC_SUBSPACE_GENERATOR = 40,
    FAC_GEOSYNC_SURVEY_POD = 41,
    FAC_EMPTY_FACILITY_42 = 42,
    FAC_EMPTY_FACILITY_43 = 43,
    FAC_EMPTY_FACILITY_44 = 44,
    FAC_EMPTY_FACILITY_45 = 45,
    FAC_EMPTY_FACILITY_46 = 46,
    FAC_EMPTY_FACILITY_47 = 47,
    FAC_EMPTY_FACILITY_48 = 48,
    FAC_EMPTY_FACILITY_49 = 49,
    FAC_EMPTY_FACILITY_50 = 50,
    FAC_EMPTY_FACILITY_51 = 51,
    FAC_EMPTY_FACILITY_52 = 52,
    FAC_EMPTY_FACILITY_53 = 53,
    FAC_EMPTY_FACILITY_54 = 54,
    FAC_EMPTY_FACILITY_55 = 55,
    FAC_EMPTY_FACILITY_56 = 56,
    FAC_EMPTY_FACILITY_57 = 57,
    FAC_EMPTY_FACILITY_58 = 58,
    FAC_EMPTY_FACILITY_59 = 59,
    FAC_EMPTY_FACILITY_60 = 60,
    FAC_EMPTY_FACILITY_61 = 61,
    FAC_EMPTY_FACILITY_62 = 62,
    FAC_EMPTY_FACILITY_63 = 63,
    FAC_EMPTY_FACILITY_64 = 64,
    FAC_SKY_HYDRO_LAB = 65,
    FAC_NESSUS_MINING_STATION = 66,
    FAC_ORBITAL_POWER_TRANS = 67,
    FAC_ORBITAL_DEFENSE_POD = 68,
    FAC_STOCKPILE_ENERGY = 69,
    FAC_HUMAN_GENOME_PROJ = 70,
    FAC_COMMAND_NEXUS = 71,
    FAC_WEATHER_PARADIGM = 72,
    FAC_MERCHANT_EXCHANGE = 73,
    FAC_EMPATH_GUILD = 74,
    FAC_CITIZENS_DEFENSE_FORCE = 75,
    FAC_VIRTUAL_WORLD = 76,
    FAC_PLANETARY_TRANS_SYS = 77,
    FAC_XENOEMPATHY_DOME = 78,
    FAC_NEURAL_AMPLIFIER = 79,
    FAC_MARITIME_CONTROL_CENTER = 80,
    FAC_PLANETARY_DATALINKS = 81,
    FAC_SUPERCOLLIDER = 82,
    FAC_ASCETIC_VIRTUES = 83,
    FAC_LONGEVITY_VACCINE = 84,
    FAC_HUNTER_SEEKER_ALGO = 85,
    FAC_PHOLUS_MUTAGEN = 86,
    FAC_CYBORG_FACTORY = 87,
    FAC_THEORY_OF_EVERYTHING = 88,
    FAC_DREAM_TWISTER = 89,
    FAC_UNIVERSAL_TRANSLATOR = 90,
    FAC_NETWORK_BACKBONE = 91,
    FAC_NANO_FACTORY = 92,
    FAC_LIVING_REFINERY = 93,
    FAC_CLONING_VATS = 94,
    FAC_SELF_AWARE_COLONY = 95,
    FAC_CLINICAL_IMMORTALITY = 96,
    FAC_SPACE_ELEVATOR = 97,
    FAC_SINGULARITY_INDUCTOR = 98,
    FAC_BULK_MATTER_TRANSMITTER = 99,
    FAC_TELEPATHIC_MATRIX = 100,
    FAC_VOICE_OF_PLANET = 101,
    FAC_ASCENT_TO_TRANSCENDENCE = 102,
    FAC_MANIFOLD_HARMONICS = 103,
    FAC_NETHACK_TERMINUS = 104,
    FAC_CLOUDBASE_ACADEMY = 105,
    FAC_PLANETARY_ENERGY_GRID = 106,
    FAC_EMPTY_SP_38 = 107,
    FAC_EMPTY_SP_39 = 108,
    FAC_EMPTY_SP_40 = 109,
    FAC_EMPTY_SP_41 = 110,
    FAC_EMPTY_SP_42 = 111,
    FAC_EMPTY_SP_43 = 112,
    FAC_EMPTY_SP_44 = 113,
    FAC_EMPTY_SP_45 = 114,
    FAC_EMPTY_SP_46 = 115,
    FAC_EMPTY_SP_47 = 116,
    FAC_EMPTY_SP_48 = 117,
    FAC_EMPTY_SP_49 = 118,
    FAC_EMPTY_SP_50 = 119,
    FAC_EMPTY_SP_51 = 120,
    FAC_EMPTY_SP_52 = 121,
    FAC_EMPTY_SP_53 = 122,
    FAC_EMPTY_SP_54 = 123,
    FAC_EMPTY_SP_55 = 124,
    FAC_EMPTY_SP_56 = 125,
    FAC_EMPTY_SP_57 = 126,
    FAC_EMPTY_SP_58 = 127,
    FAC_EMPTY_SP_59 = 128,
    FAC_EMPTY_SP_60 = 129,
    FAC_EMPTY_SP_61 = 130,
    FAC_EMPTY_SP_62 = 131,
    FAC_EMPTY_SP_63 = 132,
    FAC_EMPTY_SP_64 = 133,
};

enum  SecretProjectId {
    SP_HUMAN_GENOME_PROJ = 0,
    SP_COMMAND_NEXUS = 1,
    SP_WEATHER_PARADIGM = 2,
    SP_MERCHANT_EXCHANGE = 3,
    SP_EMPATH_GUILD = 4,
    SP_CITIZENS_DEFENSE_FORCE = 5,
    SP_VIRTUAL_WORLD = 6,
    SP_PLANETARY_TRANS_SYS = 7,
    SP_XENOEMPATYH_DOME = 8,
    SP_NEURAL_AMPLIFIER = 9,
    SP_MARITIME_CONTROL_CENTER = 10,
    SP_PLANETARY_DATALINKS = 11,
    SP_SUPERCOLLIDER = 12,
    SP_ASCETIC_VIRTUES = 13,
    SP_LONGEVITY_VACCINE = 14,
    SP_HUNTER_SEEKER_ALGO = 15,
    SP_PHOLUS_MUTAGEN = 16,
    SP_CYBORG_FACTORY = 17,
    SP_THEORY_OF_EVERYTHING = 18,
    SP_DREAM_TWISTER = 19,
    SP_UNIVERSAL_TRANSLATOR = 20,
    SP_NETWORK_BACKBONE = 21,
    SP_NANO_FACTORY = 22,
    SP_LIVING_REFINERY = 23,
    SP_CLONING_VATS = 24,
    SP_SELF_AWARE_COLONY = 25,
    SP_CLINICAL_IMMORTALITY = 26,
    SP_SPACE_ELEVATOR = 27,
    SP_SINGULARITY_INDUCTOR = 28,
    SP_BULK_MATTER_TRANSMITTER = 29,
    SP_TELEPATHIC_MATRIX = 30,
    SP_VOICE_OF_PLANET = 31,
    SP_ASCENT_TO_TRANSCENDENCE = 32,
    SP_MANIFOLD_HARMONICS = 33,
    SP_NETHACK_TERMINUS = 34,
    SP_CLOUDBASE_ACADEMY = 35,
    SP_PLANETARY_ENERGY_GRID = 36,
    SP_EMPTY_38 = 37,
    SP_EMPTY_39 = 38,
    SP_EMPTY_40 = 39,
    SP_EMPTY_41 = 40,
    SP_EMPTY_42 = 41,
    SP_EMPTY_43 = 42,
    SP_EMPTY_44 = 43,
    SP_EMPTY_45 = 44,
    SP_EMPTY_46 = 45,
    SP_EMPTY_47 = 46,
    SP_EMPTY_48 = 47,
    SP_EMPTY_49 = 48,
    SP_EMPTY_50 = 49,
    SP_EMPTY_51 = 50,
    SP_EMPTY_52 = 51,
    SP_EMPTY_53 = 52,
    SP_EMPTY_54 = 53,
    SP_EMPTY_55 = 54,
    SP_EMPTY_56 = 55,
    SP_EMPTY_57 = 56,
    SP_EMPTY_58 = 57,
    SP_EMPTY_59 = 58,
    SP_EMPTY_60 = 59,
    SP_EMPTY_61 = 60,
    SP_EMPTY_62 = 61,
    SP_EMPTY_63 = 62,
    SP_EMPTY_64 = 63,
};

enum BaseStateBitfield {
    BSTATE_UNK_1 = 0x1,
    BSTATE_DRONE_RIOTS_ACTIVE = 0x2,
    BSTATE_GOLDEN_AGE_ACTIVE = 0x4,
    BSTATE_COMBAT_LOSS_LAST_TURN = 0x8, // Reset on upkeep
    BSTATE_UNK_10 = 0x10,
    BSTATE_UNK_20 = 0x20,
    BSTATE_RESEARCH_DATA_STOLEN = 0x40,
    BSTATE_UNK_80 = 0x80,
    BSTATE_UNK_100 = 0x100,
    BSTATE_FACILITY_SCRAPPED = 0x200, // Only one facility can be scrapped/recycled per turn
    BSTATE_ARTIFACT_LINKED = 0x400, // Alien Artifact linked to Network Node
    BSTATE_ARTIFACT_ALREADY_LINKED = 0x800, // Only show already linked alert once
    // Inferred (H11): the base's terraform needs, set from its energy/mineral
    // need and nutrient surplus (base.cpp) and read by the AI former picks
    // (solar collector, mine, farm) in enemy.cpp.
    BSTATE_TERRA_WANT_ENERGY = 0x1000,
    BSTATE_TERRA_WANT_MINERALS = 0x2000,
    BSTATE_TERRA_WANT_NUTRIENTS = 0x4000,
    BSTATE_UNK_8000 = 0x8000,
    BSTATE_UNK_10000 = 0x10000,
    BSTATE_GENETIC_PLAGUE_INTRO = 0x20000,
    BSTATE_ASSISTANT_KILLER_HOME = 0x40000, // Veh home base (or closest) of Assistant worm killer
    BSTATE_UNK_80000 = 0x80000,
    BSTATE_UNK_100000 = 0x100000,
    BSTATE_UNK_200000 = 0x200000,
    BSTATE_ENERGY_RESERVES_DRAINED = 0x400000,
    BSTATE_PRODUCTION_DONE = 0x800000,
    BSTATE_UNK_1000000 = 0x1000000,
    BSTATE_UNK_2000000 = 0x2000000,
    BSTATE_UNK_4000000 = 0x4000000,
    BSTATE_UNK_8000000 = 0x8000000,
    BSTATE_NET_LOCKED = 0x10000000,
    BSTATE_PSI_GATE_USED = 0x20000000,
    BSTATE_PRODUCTION_HURRIED = 0x40000000,
    BSTATE_UNK_8000000000 = 0x80000000,
};

enum BaseEventBitfield {
    BEVENT_UNK_100 = 0x100,
    BEVENT_BUMPER = 0x200,
    BEVENT_FAMINE = 0x400,
    BEVENT_INDUSTRY = 0x800,
    BEVENT_BUST = 0x1000,
    BEVENT_HEAT_WAVE = 0x2000,
    BEVENT_CLOUD_COVER = 0x4000,
    BEVENT_OBJECTIVE = 0x8000,
};

enum GovernorBaseBitfield {
    GOV_MANAGES_PRODUCTION = 0x1,
    // 0x2
    // 0x4
    // 0x8
    // 0x10
    GOV_MAY_HURRY_PRODUCTION = 0x20,
    GOV_MANAGES_CITIZENS_SPECS = 0x40, // incl. drone riots
    GOV_NEW_VEH_FULLY_AUTO = 0x80,
    // 0x100
    GOV_MAY_PROD_LAND_COMBAT = 0x200,
    GOV_MAY_PROD_NAVAL_COMBAT = 0x400,
    GOV_MAY_PROD_AIR_COMBAT = 0x800,
    GOV_MAY_PROD_LAND_DEFENS = 0x1000,
    GOV_MAY_PROD_AIR_DEFENS = 0x2000,
    // 0x4000 ; Naval defense?
    GOV_MAY_PROD_TERRAFORMS = 0x8000,
    GOV_MAY_PROD_FACILITIES = 0x10000,
    GOV_MAY_PROD_COLONY_POD = 0x20000,
    GOV_MAY_PROD_SP = 0x40000,
    GOV_MAY_PROD_PROTOTYPE = 0x80000,
    GOV_MAY_PROD_PROBES = 0x100000,
    GOV_MULTI_PRIORITIES = 0x200000, // or no priorities
    GOV_MAY_PROD_EXPLR_VEH = 0x400000, // scout/exploration units
    GOV_MAY_PROD_TRANSPORT = 0x800000,
    GOV_PRIORITY_EXPLORE = 0x1000000,
    GOV_PRIORITY_DISCOVER = 0x2000000,
    GOV_PRIORITY_BUILD = 0x4000000,
    GOV_PRIORITY_CONQUER = 0x8000000,
    // 0x10000000
    // 0x20000000
    GOV_UNK_40000000 = 0x40000000,
    GOV_ACTIVE = 0x80000000,
};

enum CitizenSpecialists {
    CITIZEN_TECHNICIAN = 0,
    CITIZEN_DOCTOR = 1,
    CITIZEN_LIBRARIAN = 2,
    CITIZEN_ENGINEER = 3,
    CITIZEN_EMPATH = 4,
    CITIZEN_THINKER = 5,
    CITIZEN_TRANSCEND = 6,
};

const int ProductionQueueSize = 10;

struct Base {
    // farm_compute loads these through BaseCurrent at 0x004E68BE..004E68CA.
    // RECOVERY_MEMBER: v1 Base x 0x0 0x004E68B0
    int16_t x;
    // RECOVERY_MEMBER: v1 Base y 0x2 0x004E68B0
    int16_t y;
    // RECOVERY_MEMBER: v1 Base faction_id_current 0x4 0x004E68B0
    uint8_t faction_id_current;
    uint8_t faction_id_former;
    // RECOVERY_MEMBER: v1 Base population_size 0x6 0x004E80B0
    int8_t population_size;
    // RECOVERY_MEMBER: v1 Base assimilation_turns_left 0x7 0x004EA540
    uint8_t assimilation_turns_left;
    // RECOVERY_MEMBER: v1 Base nerve_staple_turns_left 0x8 0x004EA540
    uint8_t nerve_staple_turns_left;
    // Inferred (H11): assemble_passengers sets 2, enemy_strategy counts it
    // down each turn; while nonzero the AI treats the base as a passenger
    // staging point (enemy_move, base_build).
    uint8_t assembly_turns;
    uint8_t visibility; // faction bitfield of those who can see base (mapped: dim/bright)
    uint8_t faction_pop_size_intel[8]; // last know population size for each faction
    char name_string[25];
    // Inferred (H11): the raise-land candidate tile base_terraform records
    // (8 tiles west, shore to two levels up, else -1); enemy_strategy turns it
    // into an AI_GOAL_LANDING_SITE goal against the base.
    int16_t landing_x;
    int16_t landing_y;
    // RECOVERY_MEMBER: v1 Base state 0x30 0x004E80B0
    uint32_t state; // see base_state_bitfield
    uint32_t event; // see base_event_bitfield
    // RECOVERY_MEMBER: v1 Base governor 0x38 0x004E80B0
    uint32_t governor; // see governor_base_bitfield
    int nutrients_accumulated;
    int minerals_accumulated;
    int production_id_last;
    // RECOVERY_MEMBER: v1 Base eco_damage 0x48 0x004E80B0
    int eco_damage;
    int queue_size;
    // RECOVERY_MEMBER: v1 Base queue_production_id 0x50 0x004E80B0
    int queue_production_id[ProductionQueueSize]; // items in the production queue
    // Original 0x004E6C7A tests neighboring bases' worked-square bits here.
    // RECOVERY_MEMBER: v1 Base resource_sqr_radius 0x78 0x004E68B0
    int resource_sqr_radius; // worked tiles
    // RECOVERY_MEMBER: v1 Base specialist_total 0x7C 0x004E80B0
    int specialist_total;
    // RECOVERY_MEMBER: v1 Base specialist_auto_count 0x80 0x004E80B0
    // Name inferred (H11) from this use. Allocation scratch count: initially the existing non-psych specialists,
    // then the slots assigned by the weighted specialist search. Those new
    // slots may have psych bonuses too; this is not a permanent non-psych total.
    int specialist_auto_count;
    /*
    * Specialist types for the first 16 (see citizen_specialists, 4 bits per specialist)
    * Stored from left to right in base view, with left most represented by lower bits of spec
    * Specialists after 16th in base are auto assigned based on best_specialist()
    * Isn't correct when specialist_total is 0, not reset? Or Governor actively controlling specs?
    */
    // RECOVERY_MEMBER: v1 Base spec 0x84 0x004E80B0
    int spec[2]; // specialist types
    // RECOVERY_MEMBER: v1 Base facilities_built 0x8C 0x004E80B0
    uint8_t facilities_built[12];
    int mineral_surplus_final;
    int minerals_accumulated_2; // original minerals before retooling?
    // 0xA0..0xFF are six parallel int[4] arrays: the Mac byteflip_base
    // flips them in one four-pass loop and game_data's old-save import copies
    // them in one k < 4 loop (0x005A8061).
    int unk_6[4]; // unused?
    // Original base_yield copies four dwords C0..CC to B0..BC at stride 4.
    // Its radius siblings index C0+4*pass for pass 0..3.
    // RECOVERY_MEMBER: v1 Base intake_1 0xB0 0x004E80B0
    int intake_1[4];
    // RECOVERY_MEMBER: v1 Base intake_2 0xC0 0x004E80B0
    int intake_2[4];
    // Indexed by ResourceType (RSC_PSI is the unused fourth slot).
    int surplus[4];
    int inefficiency[4];
    int consumption[4];
    // The energy allocation: [0] economy, [1] psych, [2] labs, [3] unknown.
    // game_data's import copies four (0x005A80A0); base_energy adds the
    // specialist bonus[k] for k < 3. The array name is an interpretation.
    // RECOVERY_MEMBER: v1 Base energy_total_ 0x100 0x004EA540
    int energy_total_[4];
    // Three route words: land/sea/air destinations. base_init clears them
    // with one counted fill (dword +0x110, word +0x114), the save import and
    // the route loops walk exactly three, and +0x116 is alignment padding.
    // The click handler indexes the array directly and can write index 3
    // (the padding word) for an unexpected nonnegative dialog result.
    enum AutoForwardSlot {
        AutoForwardLand = 0,
        AutoForwardSea = 1,
        AutoForwardAir = 2,
        AutoForwardPadding = 3,
        AutoForwardSlotCount = 3
    };
    // RECOVERY_MEMBER: v1 Base auto_forward_slots 0x110 0x0046D5D0
    int16_t auto_forward_slots[AutoForwardSlotCount];
    // RECOVERY_MEMBER: v1 Base talent_total 0x118 0x004EA540
    int talent_total;
    // RECOVERY_MEMBER: v1 Base drone_total 0x11C 0x004EA540
    int drone_total;
    // RECOVERY_MEMBER: v1 Base super_drone_total 0x120 0x004EA540
    int super_drone_total;
    // Four counters: base_init clears 0x124..0x133 with one zero register
    // (0x004E4E20..0x004E4E3A) and game_data's import copies four
    // (0x005A810F). [0] random-event turns, [1] nerve-staple count,
    // [2] only cleared by base_init, [3] read by base_reset (0x004E5FE0).
    // The array name is an interpretation.
    // RECOVERY_MEMBER: v1 Base counters_ 0x124 0x004E4B80
    int counters_[4];
};

static_assert(sizeof(Base) == 0x134, "Base layout must match terranx.exe");  // yitzi 0x134

struct RulesFacility {
    LPSTR name;
    LPSTR effect;
    uint32_t pad;
    int cost;
    uint32_t maint;
    int preq_tech;
    int free_tech;
    int sp_ai_fight;
    int sp_ai_growth;
    int sp_ai_tech;
    int sp_ai_wealth;
    int sp_ai_power;
};

static_assert(sizeof(RulesFacility) == 0x30,  // yitzi 0x30
              "RulesFacility layout must match the original executable");

struct RulesCitizen {
    LPSTR singular_name;
    LPSTR plural_name;
    // RECOVERY_MEMBER: v1 RulesCitizen preq_tech 0x8 0x004E80B0
    int preq_tech;
    // RECOVERY_MEMBER: v1 RulesCitizen obsol_tech 0xC 0x004E80B0
    int obsol_tech;
    // Economy, psych and labs bonuses. The image fills them in a dec/jne loop
    // (0x00587E30), copies them in a three-step loop (0x00533EB8) and indexes
    // them beside Base's economy/psych/labs totals.
    // RECOVERY_MEMBER: v1 RulesCitizen bonus 0x10 0x004E80B0
    int bonus[3];
};

struct BaseSecretProject {
    // Historical original scalar-member interpretations remain live obligations.
    // Primitive-array element/accessor migration is not supported by the layout
    // binding API; these lines are not observations of current scalar storage.
    // RECOVERY_MEMBER: v1 BaseSecretProject empath_guild 0x10 0x0055BC00
    // RECOVERY_MEMBER: v1 BaseSecretProject network_backbone 0x54 0x004AF310
    // RECOVERY_MEMBER: v1 BaseSecretProject cloning_vats 0x60 0x004AF310
    // RECOVERY_MEMBER: v1 BaseSecretProject self_aware_colony 0x64 0x00445130
    // RECOVERY_MEMBER: v1 BaseSecretProject space_elevator 0x6C 0x004E80B0
    // RECOVERY_MEMBER: v1 BaseSecretProject cloudbase_academy 0x8C 0x004E80B0
    int project_base[64];
    int &operator[](int project) { return project_base[project]; }
    const int &operator[](int project) const { return project_base[project]; }
    int &human_genome_project() { return project_base[0]; }
    const int &human_genome_project() const { return project_base[0]; }
    int &command_nexus() { return project_base[1]; }
    const int &command_nexus() const { return project_base[1]; }
    int &weather_paradigm() { return project_base[2]; }
    const int &weather_paradigm() const { return project_base[2]; }
    int &merchant_exchange() { return project_base[3]; }
    const int &merchant_exchange() const { return project_base[3]; }
    int &empath_guild() { return project_base[4]; }
    const int &empath_guild() const { return project_base[4]; }
    int &citizens_defense_force() { return project_base[5]; }
    const int &citizens_defense_force() const { return project_base[5]; }
    int &virtual_world() { return project_base[6]; }
    const int &virtual_world() const { return project_base[6]; }
    int &planetary_transit_system() { return project_base[7]; }
    const int &planetary_transit_system() const { return project_base[7]; }
    int &xenoempathy_dome() { return project_base[8]; }
    const int &xenoempathy_dome() const { return project_base[8]; }
    int &neural_amplifier() { return project_base[9]; }
    const int &neural_amplifier() const { return project_base[9]; }
    int &maritime_control_center() { return project_base[10]; }
    const int &maritime_control_center() const { return project_base[10]; }
    int &planetary_datalinks() { return project_base[11]; }
    const int &planetary_datalinks() const { return project_base[11]; }
    int &supercollider() { return project_base[12]; }
    const int &supercollider() const { return project_base[12]; }
    int &ascetic_virtues() { return project_base[13]; }
    const int &ascetic_virtues() const { return project_base[13]; }
    int &longevity_vaccine() { return project_base[14]; }
    const int &longevity_vaccine() const { return project_base[14]; }
    int &hunter_seeker_algorithm() { return project_base[15]; }
    const int &hunter_seeker_algorithm() const { return project_base[15]; }
    int &pholus_mutagen() { return project_base[16]; }
    const int &pholus_mutagen() const { return project_base[16]; }
    int &cyborg_factory() { return project_base[17]; }
    const int &cyborg_factory() const { return project_base[17]; }
    int &theory_of_everything() { return project_base[18]; }
    const int &theory_of_everything() const { return project_base[18]; }
    int &dream_twister() { return project_base[19]; }
    const int &dream_twister() const { return project_base[19]; }
    int &universal_translator() { return project_base[20]; }
    const int &universal_translator() const { return project_base[20]; }
    int &network_backbone() { return project_base[21]; }
    const int &network_backbone() const { return project_base[21]; }
    int &nano_factory() { return project_base[22]; }
    const int &nano_factory() const { return project_base[22]; }
    int &living_refinery() { return project_base[23]; }
    const int &living_refinery() const { return project_base[23]; }
    int &cloning_vats() { return project_base[24]; }
    const int &cloning_vats() const { return project_base[24]; }
    int &self_aware_colony() { return project_base[25]; }
    const int &self_aware_colony() const { return project_base[25]; }
    int &clinical_immortality() { return project_base[26]; }
    const int &clinical_immortality() const { return project_base[26]; }
    int &space_elevator() { return project_base[27]; }
    const int &space_elevator() const { return project_base[27]; }
    int &singularity_inductor() { return project_base[28]; }
    const int &singularity_inductor() const { return project_base[28]; }
    int &bulk_matter_transmitter() { return project_base[29]; }
    const int &bulk_matter_transmitter() const { return project_base[29]; }
    int &telepathic_matrix() { return project_base[30]; }
    const int &telepathic_matrix() const { return project_base[30]; }
    int &voice_of_planet() { return project_base[31]; }
    const int &voice_of_planet() const { return project_base[31]; }
    int &ascent_to_transcendence() { return project_base[32]; }
    const int &ascent_to_transcendence() const { return project_base[32]; }
    int &manifold_harmonics() { return project_base[33]; }
    const int &manifold_harmonics() const { return project_base[33]; }
    int &nethack_terminus() { return project_base[34]; }
    const int &nethack_terminus() const { return project_base[34]; }
    int &cloudbase_academy() { return project_base[35]; }
    const int &cloudbase_academy() const { return project_base[35]; }
    int &planetary_energy_grid() { return project_base[36]; }
    const int &planetary_energy_grid() const { return project_base[36]; }
    int &user_defined_38() { return project_base[37]; }
    const int &user_defined_38() const { return project_base[37]; }
    int &user_defined_39() { return project_base[38]; }
    const int &user_defined_39() const { return project_base[38]; }
    int &user_defined_40() { return project_base[39]; }
    const int &user_defined_40() const { return project_base[39]; }
    int &user_defined_41() { return project_base[40]; }
    const int &user_defined_41() const { return project_base[40]; }
    int &user_defined_42() { return project_base[41]; }
    const int &user_defined_42() const { return project_base[41]; }
    int &user_defined_43() { return project_base[42]; }
    const int &user_defined_43() const { return project_base[42]; }
    int &user_defined_44() { return project_base[43]; }
    const int &user_defined_44() const { return project_base[43]; }
    int &user_defined_45() { return project_base[44]; }
    const int &user_defined_45() const { return project_base[44]; }
    int &user_defined_46() { return project_base[45]; }
    const int &user_defined_46() const { return project_base[45]; }
    int &user_defined_47() { return project_base[46]; }
    const int &user_defined_47() const { return project_base[46]; }
    int &user_defined_48() { return project_base[47]; }
    const int &user_defined_48() const { return project_base[47]; }
    int &user_defined_49() { return project_base[48]; }
    const int &user_defined_49() const { return project_base[48]; }
    int &user_defined_50() { return project_base[49]; }
    const int &user_defined_50() const { return project_base[49]; }
    int &user_defined_51() { return project_base[50]; }
    const int &user_defined_51() const { return project_base[50]; }
    int &user_defined_52() { return project_base[51]; }
    const int &user_defined_52() const { return project_base[51]; }
    int &user_defined_53() { return project_base[52]; }
    const int &user_defined_53() const { return project_base[52]; }
    int &user_defined_54() { return project_base[53]; }
    const int &user_defined_54() const { return project_base[53]; }
    int &user_defined_55() { return project_base[54]; }
    const int &user_defined_55() const { return project_base[54]; }
    int &user_defined_56() { return project_base[55]; }
    const int &user_defined_56() const { return project_base[55]; }
    int &user_defined_57() { return project_base[56]; }
    const int &user_defined_57() const { return project_base[56]; }
    int &user_defined_58() { return project_base[57]; }
    const int &user_defined_58() const { return project_base[57]; }
    int &user_defined_59() { return project_base[58]; }
    const int &user_defined_59() const { return project_base[58]; }
    int &user_defined_60() { return project_base[59]; }
    const int &user_defined_60() const { return project_base[59]; }
    int &user_defined_61() { return project_base[60]; }
    const int &user_defined_61() const { return project_base[60]; }
    int &user_defined_62() { return project_base[61]; }
    const int &user_defined_62() const { return project_base[61]; }
    int &user_defined_63() { return project_base[62]; }
    const int &user_defined_63() const { return project_base[62]; }
    int &user_defined_64() { return project_base[63]; }
    const int &user_defined_64() const { return project_base[63]; }
};

#include "game_data_state_window.h"


static const int MaxBaseNum = 512;
static const int MaxFacilityNum = 134; // 0 slot unused
static const int MaxSecretProjectNum = 64;
static const int FacilitySPStart = 70; // Special Project start offset
static const int FacilityRepStart = 65; // Sky Hydro Lab; Nessus Mining Stat; OPT; ODP; Stockpile Eng
static const int MaxCitizenNum = 10;
static const int MaxSpecialistNum = 7;
static const int SP_Unbuilt = -1;
static const int SP_Destroyed = -2;

// Real storage in the image (.bss, filled by read_rules()/read_basic_rules()),
// defined in init.cpp.
extern RulesFacility Facility[MaxFacilityNum];      // 0x009A4B68
extern RulesCitizen Citizen[MaxCitizenNum];         // 0x00946020
extern Base Bases[MaxBaseNum];                      // 0x0097D040
extern int BaseIDCurrentSelected;
extern int BaseFindDist;
extern Base *BaseCurrent;
extern int CurrentFactionEnergyReserves;
extern int BaseComputedID;
extern uint32_t BaseUpkeepStage;
extern uint32_t BaseCurrentConvoyFrom[4]; // resources convoyed from base
extern uint32_t BaseCurrentConvoyTo[4]; // resources convoyed/extracted to base
// Entries correspond to other-faction slots 1..7. base_energy publishes both
// sides of each commerce exchange; BaseWin::draw_commerce reads them.
extern int BaseCommerceReceipts[7];
extern int BaseCommercePartnerReceipts[7];
extern int BaseCurrentGrowthRate;
extern int BaseCurrentVehPacifismCount;
extern int BaseCurrentForcesSupported; // Forces Supported by Base
extern int BaseCurrentForcesMaintCost; // Minerals expended for Forces Supported maintenance
extern uint32_t BaseCurrentForcesMaintCount; // Forces past the free allowance; never read back
extern int TileYieldRestricted; // resource a square lost to the per-square restriction
extern uint32_t FarmStatus[25]; // per-position status; final four positions excluded
extern uint32_t FarmUnavailableMask; // nonzero status among the first 21 positions
extern int BasePopulationUnassigned; // remaining worker/specialist allocation count
extern int BaseNutrientAdequate; // allocation-path result, retained on successful reuse
extern int BasePsychTalents[5]; // social, spending, facilities, police, suppression
extern int BasePsychDrones[5];
extern int BasePsychSuperDrones[5];
extern int BaseSquareEnergy; // energy_yield's publication for a base square
extern int FactionUpkeepActive; // provisional (H13): set during faction_upkeep; selects the bit above

void __cdecl farm_compute();
void __cdecl say_base(LPSTR base_str, int base_id);
int __cdecl base_at(int x, int y);
void __cdecl base_draw(Buffer *target, int base_id, int pixel_x, int pixel_y,
                       int style, int flags);
int __cdecl base_find(int x, int y);
// ?base_find@@YAHHHH@Z - three H.
int __cdecl base_find(int x, int y, int faction_id);
int __cdecl base_find(int x, int y, int faction_id, int region, int faction_id_2,
                                int faction_id_3);
uint32_t  __cdecl best_specialist();
// Specialist type of slot i of the selected base: packed nibbles for the
// first sixteen, best_specialist() past them. The Mac build (2000-05-03) has
// it out of line as get_specialist(int) (.get_specialist__Fi, emitted after
// BaseWin::pop_click, its only non-inlined use) and expands it in base_yield,
// base_doctors, psych_row, farm_click, draw_pop, on_mouse_move,
// on_iface_mouse_move and ReportWin::draw_ops; the Windows image has no
// out-of-line copy (every best_specialist call lies inside those hosts).
// The body reuses `i` for the nibble shift (w3 r99): an inline parameter
// that is written cannot share the caller's argument web, so a caller whose
// index stays live gets the image's copies (draw_pop `add eax, ecx; mov ecx,
// eax`, pop_click `mov eax, esi; mov ecx, esi`), and ReportWin::draw_ops's
// shift no longer competes with BaseCurrent for ecx. Measured over every
// expanding host: draw_ops and draw_pop exact, pop_click 174 -> 70, the five
// exact hosts unchanged; `(i & 7) * 4` written in place, a `shift` or `word`
// local alone, `>>= 3` on i, unsigned/short parameters and a Base* parameter
// do not give it.
inline int __cdecl get_specialist(int i) {
    if (i >= 16) return best_specialist();
    int word = i >> 3;
    i = (i & 7) * 4;
    return (BaseCurrent->spec[word] >> i) & 15;
}
// Store counterpart of get_specialist: writes the specialist type of slot i
// of the selected base into its packed nibble; slots past the sixteen stored
// ones are dropped. Name provisional (the Mac build expands every store and
// keeps no out-of-line copy). Shared by base_yield, base_energy, base_doctors
// (base.cpp), farm_click and pop_click (basewin.cpp); its expansion spends
// /Ob2 budget at each host (pop_click needs it: w4 r76-r77).
inline void __cdecl set_specialist(int i, int type) {
    if (i < 16) {
        int word = i >> 3;
        BaseCurrent->spec[word] &= ~(0xF << ((i & 7) * 4));
        BaseCurrent->spec[word] |= type << ((i & 7) * 4);
    }
}
void __cdecl name_base(int faction_id, LPSTR name_out, BOOL is_final,
                                 BOOL is_sea_base);
void __cdecl base_mark(int base_id);
int __cdecl cost_factor(int faction_id, int rsc_type, int base_id);
int __cdecl base_making(int production_id, int base_id);
int __cdecl base_lose_minerals(int base_id, int UNUSED(production_id) production_id);
void __cdecl set_fac(int facility_id, int base_id, BOOL set);
BOOL __cdecl has_fac_announced(uint32_t faction_id, uint32_t facility_id);
void __cdecl set_fac_announced(uint32_t faction_id, uint32_t facility_id, BOOL set);
void __cdecl base_first(int base_id);
int __cdecl base_init(int faction_id, int x, int y);
void __cdecl base_kill(int base_id);
int __cdecl morale_mod(int base_id, int faction_id, int triad);
int __cdecl worm_mod(int base_id, int faction_id);
int __cdecl crop_yield(int faction_id, int base_id, int x, int y,
                                 BOOL assume_improved);
// ?resource_yield@@YAHHHHHH@Z - the three-terrain-yield dispatcher; RSC_PSI
// (3) falls through to clearing TileYieldRestricted.
int __cdecl resource_yield(int rsc_type, int faction_id, int base_id, int x,
                           int y);
int __cdecl mine_yield(int faction_id, int base_id, int x, int y,
                                 BOOL assume_improved);
int __cdecl energy_yield(int faction_id, int base_id, int x, int y,
                                   BOOL assume_improved);
int __cdecl base_upkeep(int base_id);
void __cdecl base_drones();
void __cdecl drone_riot();
void __cdecl base_support();
void __cdecl base_yield();
void __cdecl base_nutrient();
void __cdecl base_minerals();
void __cdecl base_energy();
void __cdecl base_compute(int force);
int __cdecl base_claimed(int x, int y, int site1_free, int site2_free,
                         int site3_free, int site4_free);
int __cdecl base_build(int base_id, int *out_secondary, int *out_tertiary, int *out_score); // 0x004F81A0
void __cdecl base_change(int base_id, int production_id); // 0x004E5A60
void __cdecl base_reset(int base_id, int force);  // 0x004E5FE0
void __cdecl base_doctors();                     // 0x004F5F30
int __cdecl black_market(int energy);
void __cdecl base_psych();
int __cdecl base_rank(int faction_id, int rank_position);
int __cdecl population_limit(int base_id);
int __cdecl pop_goal(int base_id);
BOOL __cdecl base_queue(int base_id);
void __cdecl base_energy_costs();
int __cdecl fac_maint(int facility_id, int faction_id);
void __cdecl base_maint();
void __cdecl make_base_unique(int base_id);
// The pinned body at 0x500290 materializes 0/1 in full EAX; its mapped callers
// consume EAX (including arithmetic). Preserve the observed 0/1 result.
// The historical `YA_N` label is not independent proof of the source type.
// Keep this overload inline: other original call sites inline it, while the
// selected-base body at 0x500290 is directly called from base_build.
int __cdecl attack_from(int base_id_to_atk, int faction_id);
// The prototype-upgrade family: do_upgrade drives the queue, upgrade_cost
// prices one upgrade, upgrade_prototypes runs a faction's whole table and
// upgrade_any_prototypes gates it on the preferences bit.
void __cdecl do_upgrade(int base_id, int faction_id, int proto_id);
int __cdecl upgrade_cost(int faction_id, int proto_id_init, int proto_id_upg);
void __cdecl upgrade_prototypes(int faction_id, int proto_id);
// Four native arguments: faction, destination prototype, source prototype,
// and prompt policy. The five H tokens include the int return type.
int __cdecl upgrade_prototype(int faction_id, int proto_id_new, int proto_id_old,
                              int set_flag);
int __cdecl base_growth();
void __cdecl base_production();
extern int BaseProductionZoomRequested;
extern int BaseProductionUnitCreationDisabled;
void __cdecl upgrade_any_prototypes(int faction_id);
int __cdecl value_of_base(int base_id, int faction_id_req, int faction_id_res,
                         int overmatch_deg, BOOL tgl);
int __cdecl garrison_check(int base_id);
// ?get_rating@@YAHHH@Z - a faction's score weight from its difficulty level.
int __cdecl get_rating(int faction_id, int arg2);
int __cdecl defensive_check(int base_id);
int __cdecl vulnerable(int faction_id, int x, int y);
BOOL __cdecl is_objective(int base_id);
int __cdecl num_objectives(int faction_id, BOOL count_pact_factions);
BOOL __cdecl transcending(int faction_id);
BOOL __cdecl redundant(int facility_id, int faction_id);
// ?facility_avail@@YAHHHHH@Z - the definition already takes int.
BOOL __cdecl facility_avail(int facility_id, int faction_id, int base_id,
                                      int queue_count);
int __cdecl suggest_plan(int faction_id, int faction_id_2);

void __cdecl set_base(int base_id);

MEASURED inline int __cdecl base_project(int project_id) {
    return GameDataStateStorage.fields_.secret_project_.project_base[project_id];
}

MEASURED inline BOOL __cdecl has_project(int project_id, int faction_id) {
    // WORKAROUND(inline): calling base_project() here makes base_minerals
    // (0x004E9CB0) exact but flips allocate_energy's (0x005267B0) PlayersData
    // load-order ties; the operator[] read keeps both TUs' claims.
    int base_id = GameDataStateStorage.fields_.secret_project_[project_id];
    if (base_id < 0) {
        return false;
    }
    return Bases[base_id].faction_id_current == faction_id;
}

// Header inline, one level: 0x00421670 calls bitmask directly, and the image
// has no two-argument has_fac_built body anywhere, so no caller ever expands
// has_fac while calling an inner layer (the nested form did: base_growth,
// probe and production_vehicle_morale called an out-of-line has_fac_built).
// Callers write has_fac(id, base_id, 0) out at most sites (is_built stays a
// materialized variable, `neg/sbb/neg; test eax`) and the COMDAT copy at
// 0x00421670 serves the rest.
// The queue walk sits in the `else` arm of the built test (w1 r86). The Mac
// twin's has_fac__Fiii (0x182E4) is this body without the old `queued`
// stand-in temporary: a materialised is_built, the two early returns and a
// loop against a hoisted -facility_id. The plain flat body is cheaper than
// the original for /Ob2 and expands too many sites (base_build, probe and
// facility_avail lose calls). The `else` arm costs what `queued` did: tree-wide
// it loses no fe-exact function (5,463), and only probe needs a re-tune (one
// probe_frame_budget_probe fewer).
MEASURED inline BOOL __cdecl has_fac(int facility_id, int base_id, int queue_count) {
    if (facility_id >= FacilityRepStart) {
        return false;
    }
    int i;
    int mask;
    bitmask(facility_id, &i, &mask);
    BOOL is_built = (Bases[base_id].facilities_built[i] & mask) != 0;
    if (is_built || queue_count == 0) {
        return is_built;
    } else {
        // BUG IN THE ORIGINAL: no upper bound on queue_count (queue_production_id
        // holds 10 entries); reproduced deliberately.
        for (i = 0; i < queue_count; i++) {
            if (Bases[base_id].queue_production_id[i] == -facility_id) {
                return true;
            }
        }
        return false;
    }
}

// has_fac on the selected base (0x00500290). A header inline like range and
// has_project: base_build expands it at its first seven sites and calls it at
// the sixteen after its pass-1 budget runs out (from 0x4FC6xx on, the same
// point where its range sites turn into calls), so the copy sits right after
// base_build; every other unit expands it. Its has_fac is then a nested
// (pass-2) site: base_minerals and base_psych call 0x00421670 at their early
// sites and expand it at the late ones (MATCHING_GUIDE 2.8).
MEASURED inline int __cdecl has_fac_built(int facility_id) {
    return has_fac(facility_id, BaseIDCurrentSelected, 0);
}

// HISTORICAL BODY PLACEMENT: breed_mod was in base.h as `MEASURED inline`; worm_mod
// (base.cpp) is the caller that needs it folded in place - the image writes
// breed_mod's whole body out there rather than calling 0x004E65C0.
// HISTORICAL LEVER: breed_mod's OWN standalone body (0x004E65C0) calls bitmask() FOUR
// times, directly, with LITERAL facility ids (push 0x1f/0x20/9/0x1e) - the
// has_fac(FAC_X, base_id, 0) wrapper is never called there, where worm_mod's
// inlined copy of this same source DOES keep has_fac() as four real calls
// to 0x00421670 (its own marker note). Since has_fac(facility_id, base_id, 0)
// is exactly has_fac_built(facility_id, base_id) when facility_id is a
// compile-time constant below FacilityRepStart and queue_count is the
// literal 0, spelling the CENTAURI_PRESERVE/TEMPLE_OF_PLANET/BIOLOGY_LAB/
// BIOENHANCEMENT_CENTER checks with has_fac_built_call() (general.h
// bitmask_call, forcing the real E8) here fixes breed_mod's call count
// (0 -> 4 real bitmask calls, matching call_diff) and moves its best
// similarity to 0.749. TRADE-OFF, measured: since breed_mod is a SINGLE
// shared inline body, this same edit reaches worm_mod's inlined copy too -
// its best similarity drops 0.826 -> 0.706 (worm_mod is 0x004E6740, not in
// this pass's list and not a recorded match, so this is not a tracked
// regression, but a future pass on worm_mod needs to know the source of
// its drop is here, not there).
// Current source has neither adapter: the `has_fac_built_call` and two-argument
// `has_fac_built` spellings named above were recovery inventions (the image
// has no such body); those sites are has_fac(id, base_id, 0).
MEASURED int __cdecl breed_mod(int base_id, int faction_id);

void __cdecl compute_score(int faction, int *total, int *items, int recursive);
// Unfinished implementation in base.cpp; retained original seed owns behavior.
void __cdecl capture_base(int base_id, int faction_id, int mode);
void __cdecl base_terraform(int force);
void __cdecl bases_reset(int region_id, int faction_id, int skip_occupied);
int __cdecl base_connect(int priority);

BOOL __cdecl ascending(int faction_id);

void __cdecl base_check_support();
void __cdecl base_research();

void __cdecl base_hurry();

void __cdecl base_ecology();
