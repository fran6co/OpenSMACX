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
#include "faction.h"
#include "game.h"
#include "alpha.h"
#include "map.h"
#include "veh.h"
#include "technology.h"

// The loader-zero game tables run from TurnUpkeepPhase through Might.
// The rules parser walks to the end of Might at the first palette.
// VC6 emits constructed objects before explicitly zeroed aggregates within
// one object file. Keep this data together before terran.cpp in link order.
// The storage order is observed. The original source boundary is unknown.

// net_upkeep5290D0/5292BD publish phases1/2; tech_advance5BE580 and
// tech_research5BEB3A read this distinct shared dword. Original virtual-tail
// storage is loader-zero; fresh compiler objects establish one int owner.
// RECOVERY_OBJECT: v2 0x00945F48 0x00945F4C ?TurnUpkeepPhase@@3HA 0x005BE940
int TurnUpkeepPhase = 0;

// Sync opcode 0x84 transfers 0x90 bytes at 0x533273, ending at PlansShortName.
// RECOVERY_OBJECT: v2 0x00945F50 0x00945FE0 ?ResourceInfo@@3PAURulesResourceinfo@@A 0x00533A6A
RulesResourceinfo ResourceInfo[MaxResourceInfoNum] = {0}; // 0x00945F50
// RECOVERY_OBJECT: v1 0x00945FE0 ?PlansShortName@@3PAPADA
LPSTR PlansShortName[MaxPlanNum] = {0};  // 0x00945FE0
// RECOVERY_OBJECT: v2 0x00946020 0x00946138 ?Citizen@@3PAURulesCitizen@@A 0x005873C0
RulesCitizen Citizen[MaxCitizenNum] = {0};                // 0x00946020
// Logical faction0..7 indexing is independently observed; original
// containing allocation bounds are not asserted.
// RECOVERY_OBJECT: v2 0x00946138 0x00946158 ?TectonicDetonationCount@@3PAHA 0x005B1243
int TectonicDetonationCount[8] = {0};
// Convoy 004D907E/004D90EF and the rules parser independently identify this
// existing resource-table start; lifetime remains open.
// Bound: the loader fills 4 x 8-byte records from +4 to `cmp esi, 0x94617c` (0x00587D75).
// RECOVERY_OBJECT: v2 0x00946158 0x00946178 ?Resource@@3PAURulesResource@@A 0x00587D75
RulesResource Resource[MaxResourceNum] = {0};             // 0x00946158
// RECOVERY_OBJECT: v1 0x00946178 ?OffenseModes@@3PAURulesCombatMode@@A
RulesCombatMode OffenseModes[MaxOffenseModeNum] = {0};  // 0x00946178
// RECOVERY_OBJECT: v1 0x009461A8 ?BonusName@@3PAURulesBonusName@@A
RulesBonusName BonusName[MaxBonusNameNum] = {0};                  // 0x009461A8
// RECOVERY_OBJECT: v1 0x00946580 ?SocialEffects@@3PAURulesSocialEffect@@A
RulesSocialEffect SocialEffects[MaxSocialEffectNum] = {0};        // 0x00946580
// RECOVERY_OBJECT: v2 0x009469F8 0x009469FC ?ReplayEventBytes@@3HA 0x005ADE80
int ReplayEventBytes = 0;
// RECOVERY_OBJECT: v1 0x009469FC ?PopupModalActive@@3HA
int PopupModalActive = 0;  // 0x009469FC
// RECOVERY_OBJECT: v1 0x00946A00 ?DefenseModes@@3PAURulesCombatMode@@A
RulesCombatMode DefenseModes[MaxDefenseModeNum] = {0};  // 0x00946A00
// setup_text operand field for Repute[] at 0x00457067 (8 pointers, ends at Players).
// RECOVERY_OBJECT: v2 0x00946A30 0x00946A50 ?Repute@@3PAPADA 0x00456300
LPSTR Repute[MaxReputeNum] = {0};                                 // 0x00946A30
// read_faction(int) (0x00586050) computes its Player* argument as
// `lea ecx, [eax*4 + 0x946A50]` (stride 1436); faction.h repeats the base
// beside its extern declaration.
// Bound: 8 x 0x59C records; loops end at `cmp esi, 0x949730` (0x00424A96), RulesStorage's start.
// RECOVERY_OBJECT: v2 0x00946A50 0x00949730 ?Players@@3PAUPlayer@@A 0x00424A96
Player Players[MaxPlayerNum] = {0};                               // 0x00946A50
// NetDaemon::synch sizes opcode 0x81, this whole window, as 0x13C bytes
// (`mov esi, 0x13c` at 0x00533226; `mov esi, 0x949730` at 0x00533A5C).
// RECOVERY_OBJECT: v2 0x00949730 0x0094986C ?RulesStorage@@3URulesStorageWindow@@A 0x00533226
// RECOVERY_OBJECT: v3 0x00949738 ?Rules@@3URulesBasic@@A member ?RulesStorage@@3URulesStorageWindow@@A rules_
// RECOVERY_OBJECT: v3 0x00949730 ?TechValidCount@@3HA member ?RulesStorage@@3URulesStorageWindow@@A tech_valid_count_
// RECOVERY_OBJECT: v3 0x00949734 ?TechCommerceCount@@3HA member ?RulesStorage@@3URulesStorageWindow@@A tech_commerce_count_
RulesStorageWindow RulesStorage = {0};
// Metadata scalars formerly lived here; landmarks_ and file_path_ formerly
// lived in init.cpp. All had static zero initialization. Their exact native
// address/offset relationship is now declared in map.h in one real allocation.
// MapLongitude (68FAF0) remains an independently initialized row-stride object.
// map_read/map_write transfer this writable zero-fill window as 0xAA4 bytes.
// This records the observed serialized region, not a claim about original type,
// complete allocation, or lifetime.
// RECOVERY_OBJECT: v2 0x00949870 0x0094A314 ?MapStorage@@3UMapStorageWindow@@A 0x005910B0
// RECOVERY_OBJECT: v3 0x0094A30C ?MapTiles@@3PAUMap@@A member ?MapStorage@@3UMapStorageWindow@@A tiles_
// RECOVERY_OBJECT: v3 0x0094A310 ?MapAbstractTiles@@3PAEA member ?MapStorage@@3UMapStorageWindow@@A abstract_tiles_
// RECOVERY_OBJECT: v3 0x00949870 ?MapLongitudeBounds@@3HA member ?MapStorage@@3UMapStorageWindow@@A metadata_.longitude_bounds_
// RECOVERY_OBJECT: v3 0x00949874 ?MapLatitudeBounds@@3HA member ?MapStorage@@3UMapStorageWindow@@A metadata_.latitude_bounds_
// RECOVERY_OBJECT: v3 0x00949884 ?MapArea@@3IA member ?MapStorage@@3UMapStorageWindow@@A metadata_.area_
// RECOVERY_OBJECT: v3 0x0094988C ?MapIsFlat@@3HA member ?MapStorage@@3UMapStorageWindow@@A metadata_.is_flat_
MapStorageWindow MapStorage = {0};
// setup_text operand fields for Energy[0..2] at 0x0045664C/0x004567A0/0x0045683A (3 x 8 bytes, ends at Chassis).
// RECOVERY_OBJECT: v2 0x0094A318 0x0094A330 ?Energy@@3PAURulesEnergy@@A 0x00456300
RulesEnergy Energy[MaxEnergyNum] = {0};                   // 0x0094A318
// The rules loader fills entries0..8; original load_vehicles45446C..4546B4
// additionally populates sprite metrics in entries9..18 at the same0x90 stride.
// The full table ends at Natural's independent start0x0094ADE0.
// RECOVERY_OBJECT: v2 0x0094A330 0x0094ADE0 ?Chassis@@3PAURulesChassis@@A 0x00454270
RulesChassis Chassis[ChassisStorageCount] = {0};  // 0x0094A330
// The original loader at 0x5881AB starts at 0x94ADE4 and fills name/name_short
// at offsets -4/0 with stride8. Terrain consumers read those same pointer slots.
// Lifetime remains open.
// Bound: 16 x 8-byte records; loop ends at `cmp esi, 0x94ae60` (0x004E155B), Weapon's start.
// RECOVERY_OBJECT: v2 0x0094ADE0 0x0094AE60 ?Natural@@3PAURulesNatural@@A 0x004E155B
RulesNatural Natural[MaxNaturalNum] = {0};                        // 0x0094ADE0
// Bound: 26 x 0x10 records; loop ends at `cmp esi, 0x94b000` (0x0044BE13), SocialCategories' start.
// RECOVERY_OBJECT: v2 0x0094AE60 0x0094B000 ?Weapon@@3PAURulesWeapon@@A 0x0044BE13
RulesWeapon Weapon[MaxWeaponNum] = {0};  // 0x0094AE60
// THE FACTION/MAP RULES STORAGE (faction.h / map.h) - real zero-initialised
// objects; the image's copies are uninitialised .data the rules walkers fill.
// Original say_society at 0x00590A21 reads the category-row start at stride 0xD4; no full layout/extent claim.
// RECOVERY_OBJECT: v2 0x0094B000 0x0094B350 ?SocialCategories@@3PAURulesSocialCategory@@A 0x005338D5
RulesSocialCategory SocialCategories[MaxSocialCatNum] = {0};      // 0x0094B000
// The menu defaults and INI settings form a single record. The original
// prefs_load stores top_menu at +0x10 and preferences at +0x114. Its
// custom_world loop stops at the end of the record (0x0059E4D9).
// RECOVERY_OBJECT: v2 0x0094B350 0x0094B49C ?DefaultPrefs@@3UDefaultPref@@A 0x0059DE8E
// RECOVERY_OBJECT: v3 0x0094B464 0x0094B49C ?AlphaIniPrefs@@3UAlphaIniPref@@A 0x0047D4A4 member ?DefaultPrefs@@3UDefaultPref@@A ini
DefaultPref DefaultPrefs = {0};
// RECOVERY_OBJECT: v2 0x0094B4A0 0x0094B4C0 ?Mandate@@3PAURulesMandate@@A 0x005873C0
RulesMandate Mandate[MaxMandateNum] = {0};                // 0x0094B4A0
// 0x009A6494
// 0x009A6498
// 0x009A649C
// 0x009A64C0
// 0x009A64C4
// 0x009A64D4
// setup_game clears this independent DWORD after BaseCurrentCount. No
// additional semantic use is established; it is not part of the base count.
// Historical object identity moved to GameDataStateStorage; see the transport manifest.

// set_time_controls publishes its selected seconds multiplied by 1000.
// net_control_turn copies the duration to the distinct live wait accumulator.
// Historical object identity moved to GameDataStateStorage; see the transport manifest.

// game_data transfers 0x98 bytes from 0x0094B4C0 (5A8337); Mandate ends at its
// start and the next referenced storage is 0x0094B558.
// RECOVERY_OBJECT: v2 0x0094B4C0 0x0094B558 ?ScenarioSave@@3UScenarioSaveState@@A 0x005A6AC0
// RECOVERY_OBJECT: v3 0x0094B4D8 0x0094B558 ?GameWireOpaque_94B4D8@@3PAEA 0x005A6AC0 member ?ScenarioSave@@3UScenarioSaveState@@A reserved_tail
ScenarioSaveState ScenarioSave = {0};
// The faction prototype-design list (ProtoBung, declared in veh.h). Eight
// faction histories, 64 records each. Initial loaded storage is zero.
// Native clear57DF00 uses base94B558+5 then stores at -5..+2; the former
// address alias started five bytes too early and corrupted the preceding data.
// RECOVERY_OBJECT: v4 0x0094B558 0x0094C558 _BungList 0x0057DF00 target ?BungList@@3PAY0EA@UProtoBung@@A
ProtoBung BungList[8][64] = {0};
// setup_text operand field for Might+0x38 (its end, 7 x 8 bytes) at 0x00457113; g_PALETTE1 follows.
// RECOVERY_OBJECT: v2 0x0094C558 0x0094C590 ?Might@@3PAURulesMight@@A 0x00456300
RulesMight Might[MaxMightNum] = {0};                              // 0x0094C558
