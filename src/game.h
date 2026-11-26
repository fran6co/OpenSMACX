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

#include "console.h"  // not_my_turn reads the current Console faction.
#include <stdio.h>
#include "base.h"  // supplies the contiguous game_data state owner

class MultiWin;
class MainInterface;
class BattleWin;
class Console;
class MultiDebug;
class MessageWin;
class Datalink;
class Net;
class Win;
class GraphicWin;

int __cdecl game_data_plain_transfer(FILE *file, void *buffer, unsigned int byte_count, int write_mode);

// Original save/load daemon entry points, implemented in game.cpp.
int __cdecl save_daemon(char *save_path);
int __cdecl load_daemon(const char *save_path, int linearize_contours);
 /*
  * Game related objects, variables and functions.
  */
enum GameStateBitfield { // used by GameState
    STATE_GAME_DONE = 0x1, // inferred (H11): set with EndgameExitReason by the council victory paths
    STATE_UNK_2 = 0x2,
    STATE_UNK_4 = 0x4,
    STATE_ENDGAME_PRESENTED = 0x8, // inferred (H13): end_of_game sets it after the credits, score and replay; faction_upkeep and popups resume while it is set after STATE_GAME_DONE
    STATE_IS_SCENARIO = 0x10,
    STATE_SCENARIO_CHEATED_FLAG = 0x20,
    STATE_SCENARIO_EDITOR = 0x40,
    STATE_OMNISCIENT_VIEW = 0x80,
    STATE_UNK_100 = 0x100, // set or unset in Path::continents
    STATE_UNK_200 = 0x200,
    STATE_UNK_400 = 0x400,
    STATE_UNK_800 = 0x800, // time expired? MP related? NOBONUSATEND
    STATE_DEBUG_MODE = 0x1000,
    STATE_VICTORY_CONQUER = 0x2000,
    STATE_DISPLAYED_COUNCIL_AVAIL_MSG = 0x4000, // set when #COUNCILOPEN is displayed to show once
    STATE_SCN_VICT_TERRITORY_COUNT_OBJ = 0x8000,
    STATE_COUNCIL_HAS_CONVENED = 0x10000, // set 1st time Planetary Council is convened
    STATE_VOLCANO_ERUPTED = 0x20000, // #VOLCANO, tied to Planet ecology; can only be triggered once
    STATE_SCN_VICT_ALL_ARTIFACTS_OBJ_UNIT = 0x40000,
    STATE_SCN_VICT_HIGHEST_AC_SCORE_WINS = 0x80000,
    STATE_PERIHELION_ACTIVE = 0x100000,
    STATE_VICTORY_DIPLOMATIC = 0x200000,
    STATE_VICTORY_ECONOMIC = 0x400000,
    STATE_RAND_FAC_LEADER_PERSONALITIES = 0x800000,
    STATE_RAND_FAC_LEADER_SOCIAL_AGENDA = 0x1000000,
    STATE_SCN_VICT_TERRAIN_ENH_COUNT_OBJ = 0x2000000,
    STATE_SCN_VICT_BASE_FACIL_COUNT_OBJ = 0x4000000,
    STATE_EDITOR_ONLY_MODE = 0x8000000,
    STATE_UNK_10000000 = 0x10000000,
    STATE_SCN_VICT_POPULATION_COUNT_OBJ = 0x20000000,
    STATE_SCN_VICT_TECH_COUNT_OBJ = 0x40000000,
    STATE_SCN_VICT_CREDITS_COUNT_OBJ = 0x80000000,
};

enum GameRulesBitfield { // used by GameRules
    RULES_DO_OR_DIE = 0x1,
    RULES_VICTORY_CONQUEST = 0x2,// allow 'Total War'
    RULES_VICTORY_ECONOMIC = 0x4, // allow 'Mine, All Mine'
    RULES_VICTORY_DIPLOMATIC = 0x8, // allow 'Peace in Our Time'
    RULES_LOOK_FIRST = 0x10,
    RULES_TECH_STAGNATION = 0x20,
    RULES_INTENSE_RIVALRY = 0x40,
    RULES_TIME_WARP = 0x80,
    RULES_NO_UNITY_SURVEY = 0x100,
    RULES_BLIND_RESEARCH = 0x200,
    RULES_IRONMAN = 0x400,
    RULES_VICTORY_TRANSCENDENCE = 0x800, // allow 'Higher Goal'
    RULES_VICTORY_COOPERATIVE = 0x1000, // allow 'One For All'
    RULES_NO_UNITY_SCATTERING = 0x2000,
    RULES_SPOILS_OF_WAR = 0x4000,
    RULES_BELL_CURVE = 0x8000,
    RULES_SCN_UNITY_PODS_NO_RESOURCES = 0x10000,
    RULES_SCN_UNITY_PODS_NO_MONOLITHS = 0x20000,
    RULES_SCN_UNITY_PODS_NO_ARTIFACTS = 0x40000,
    RULES_SCN_VICT_SOLO_MISSION = 0x80000,
    RULES_SCN_FORCE_PLAYER_PLAY_CURRENT_FACT = 0x100000,
    RULES_SCN_NO_NATIVE_LIFE = 0x200000,
    RULES_SCN_NO_COLONY_PODS = 0x400000,
    RULES_SCN_NO_TERRAFORMING = 0x800000,
    RULES_SCN_FORCE_CURRENT_DIFF_LEVEL = 0x1000000,
    RULES_SCN_NO_TECH_TRADING = 0x2000000,
    RULES_SCN_NO_TECH_ADVANCES = 0x4000000,
    RULES_SCN_VICT_OBJ_UNITS_REACH_FRIEND_OBJ_BASE = 0x8000000,
    RULES_SCN_VICT_OBJ_UNITS_REACH_FRIEND_HQ_BASE = 0x10000000,
    RULES_SCN_VICT_ALL_BASE_COUNT_OBJ = 0x20000000,
    RULES_SCN_VICT_SP_COUNT_OBJ = 0x40000000,
    RULES_SCN_NO_BUILDING_SP = 0x80000000,
};

enum GameDifficultyLevel {
    DLVL_CITIZEN = 0,
    DLVL_SPECIALIST = 1,
    DLVL_TALENT = 2,
    DLVL_LIBRARIAN = 3,
    DLVL_THINKER = 4,
    DLVL_TRANSCEND = 5,
};

// SMACX mode (true); SMAC mode (false). AN OBJECT, not a `BOOL *` to a
// fixed address: 0x009A6488 is above the end of stored `.data`, so its
// initial value is zero either way and the pointer form only bought an
// extra load. WinMain's `mov dword ptr [0x9a6488], 1` is a direct store.
extern BOOL ExpansionEnabled;
// Founding476B70 establishes record0 at94CA08; secrets476DA0 uses record2
// at94CA78. Reset476B30 clears each achieved word (+10), not each year.
// Word meanings depend on the monument type: +4/+8 are repeat years for
// secrets, +8 is the counterpart faction for victory/defeat records, and
// +14 is a first-achiever flag in secrets. Keep those names provisional.
struct MonumentRecord {
    int year_;
    int word_4_;
    int word_8_;
    int owner_faction_;
    int achieved_;
    int word_14_;
    uint8_t opaque_[0x20];
};
struct MonumentFaction {
    MonumentRecord records_[21];
    int latest_type_;
    uint8_t opaque_tail_prefix_[0x10];
    // RECOVERY_MEMBER: v1 MonumentFaction founding_base_name_ 0x4AC 0x00476B70
    char founding_base_name_[24];
    // RECOVERY_MEMBER: v1 MonumentFaction facility_base_name_ 0x4C4 0x00476FE0
    char facility_base_name_[24];
    // RECOVERY_MEMBER: v1 MonumentFaction conquered_base_name_ 0x4DC 0x00477320
    char conquered_base_name_[24];
};
static_assert(sizeof(MonumentRecord) == 0x38, "monument record stride");
static_assert(sizeof(MonumentFaction) == 0x4F4, "monument faction stride");
extern MonumentFaction FactionMonuments[8];
void __cdecl mon_secrets_of_tech(int faction_id);
void __cdecl mon_colony_founded(int faction_id, char *base_name);
void __cdecl mon_facility_built(int faction_id, char *base_name);
void __cdecl mon_conquer_base(int faction_id, char *base_name);
void __cdecl mon_tech_discovered(int faction_id, int tech_id);
void __cdecl mon_secret_project(int faction_id, int project_id);
void __cdecl mon_built_preserve(int faction_id);
void __cdecl mon_prototype_built(int faction_id);
void __cdecl mon_naval_unit_built(int faction_id);
void __cdecl mon_air_unit_built(int faction_id);
void __cdecl mon_native_life_bred(int faction_id);
void __cdecl mon_first_in_space(int faction_id);
void __cdecl mon_winning_unify(int faction_id, int counterpart);
void __cdecl mon_winning_trans(int faction_id, int counterpart);
void __cdecl mon_killed_faction(int faction_id, int counterpart);

// Each pairwise offer cell has per-side counts/states and the two eight-entry
// offer payload arrays; native 0x441250 clears only the first four words.
struct OfferResetCell {
    int count_[2];       // 0x00, 0x04
    int state_[2];       // 0x08, 0x0C
    int type_[2][8];     // 0x10
    int value_[2][8];    // 0x50
};
static_assert(sizeof(OfferResetCell) == 0x90, "offer cell stride");
extern OfferResetCell OfferResetCells[8][8];
extern int TamperGameId;
extern int TamperStartDate;
extern int TamperSaveSerial;
extern int TamperDialogFaction[8];
extern int TamperDialogValue[8];
// Field names inferred (H11) from control.cpp's match/record against the
// PBEM tamper state init.cpp seeds: a game id (timeGetTime + MapRandSeed), the
// packed start date, the turn, the local faction and the PBEM save serial.
struct TamperRecord {
    int game_id_;
    int start_date_;
    int turn_;
    int faction_;
    int count_;
    int save_serial_;
};
extern TamperRecord TamperRegistryRecords[50];
extern int TamperRegistryCursor;
void __cdecl clear_monuments();
void __cdecl clear_all_offers();
void __cdecl clear_offer_pair(int faction_a, int faction_b);
void __cdecl clear_tamper();
void __cdecl clear_tamper_registry();
// Eight faction combat-summary counters serialized independently of messages.
extern int FactionTurnCombatWins[8];
extern int FactionTurnCombatLosses[8];
extern int GameDataPlayerCountSnapshot;
void __cdecl clear_all_player_messages();
void __cdecl clear_player_messages(int faction);
int __cdecl display_player_messages(int faction);

// Exact retained wire intervals; opaque names assert no gameplay semantics.
// One native game_data owner at 0x0094B4C0; the 0x98-byte access does not
// establish the original enclosing allocation bound. Former globals remain
// navigable here with their old offsets and source-owner provenance.
struct ScenarioSaveState {
    int objective_req_victory;  // former ObjectiveReqVictory global, src/game.cpp, 0x0094B4C0; no separate object marker
    int objectives_sudden_death_victory;  // former ObjectivesSuddenDeathVictory global, src/game.cpp, 0x0094B4C4; no separate object marker
    int objective_achieve_points;  // former ObjectiveAchievePts global, src/game.cpp, 0x0094B4C8; no separate object marker
    uint32_t victory_achieve_bonus_points;  // former VictoryAchieveBonusPts global, src/game.cpp, 0x0094B4CC; no separate object marker
    int starting_mission_year;  // former StartingMissionYear global, src/game.cpp, 0x0094B4D0; no separate object marker
    int ending_mission_year;  // former EndingMissionYear global, src/game.cpp, 0x0094B4D4; no separate object marker
    // Inferred (H13): no image instruction addresses 0x0094B4D8..0x0094B557.
    uint8_t reserved_tail[0x80];  // old ?GameWireOpaque_94B4D8@@3PAEA start 0x0094B4D8, former src/game.cpp, parent member +0x18
};
extern ScenarioSaveState ScenarioSave;
// `int`: great_beelzebub compares it with `<= 1000` and the image's
// branch is `jle`, the signed test.






extern int TectonicDetonationCount[8];  // 0x00946138, logical faction slots
extern int IfaceScreenHeight;
extern int IfaceScreenWidth;
// load_interface samples ten colours from iface.pcx into one int[10] table at
// 0x0068A5A0 (its walk ends `cmp reg, 0x68a5c8; jl`). Owned by
// icons.cpp; the names below are its elements.
extern int IfaceColorTable[10];
// WORKAROUND(decl): the other former per-cell declarations stay declared but
// unreferenced (the macros below shadow them), here and in messagewin.h and
// diplowin.h. VC6 code generation in includers depends on the number of
// declared extern variables: dropping them flips action_give (0x004CEDE0),
// and adding the table on top of them flips base_production (0x004F07E0).
extern int PopupThemeButtonColor;
extern int PopupThemeTextShadow;
extern int PopupThemeSurfaceColor;
extern int PopupThemeBevelUpper;
extern int PopupThemeBevelLower;
#define PopupThemeWindowColor  (IfaceColorTable[0])  // 0x0068A5A0
#define PopupThemeButtonColor  (IfaceColorTable[2])  // 0x0068A5A8
#define PopupThemeTextShadow   (IfaceColorTable[3])  // 0x0068A5AC
#define PopupThemeSurfaceColor (IfaceColorTable[6])  // 0x0068A5B8
#define PopupThemeBevelUpper   (IfaceColorTable[7])  // 0x0068A5BC
#define PopupThemeBevelLower   (IfaceColorTable[8])  // 0x0068A5C0
extern int NetLocalTurnDone;  // 0x0093A954, lock admission gate
extern BOOL IsMultiplayerNet;
extern BOOL IsMultiplayerPBEM;

// Net turn control. Bit 4 of the flag byte is set while the net game hands the
// turn around; the faction dword then names whose turn it currently is, and is
// compared against the local faction at 0x00939284. `net_control_turn` and
// `Console::use_time_bonus` read the same pair the same way.
//
// DWORD, not the byte the bit lives in: control_game (game.cpp) clears the
// slot with a whole `mov dword ptr [0x9a681c], esi` each pass of the main
// loop, and `& 0x10` on a dword still narrows to the image's
// `test byte ptr [0x9a681c], 0x10` in not_my_turn.
extern int NextTurnReady;
extern int NetUpkeepPhase;


void __cdecl reset_territory();
void __cdecl planetfall(int faction_id);
void __cdecl clear_scenario();
void __cdecl say_year(LPSTR output);
void __cdecl repair_phase(int faction_id);

// The game's main loop, called once from WinMain between Jackal bring-up and
// teardown. Everything the player ever sees happens inside this call.
void __cdecl control_game();

// Turn-flow state control_game owns. Addresses in comments; definitions in
// game.cpp.
//
// GameRestartQueued is raised by the net handlers (0x00514B30 sets it from the
// closed-net path, 0x00514D30 from its sibling) and consumed once per pass of
// the main loop, which reloads and sets up a game when it sees it.
extern int GameRestartQueued;  // 0x0093A948
// The flag the turn loop watches: Console::on_sys_close raises it, control_turn
// and net_control_turn raise and clear it, and the main loop clears it before
// each turn and again at the same four-store sequence it opens with. Formerly
// bound raw, as console.h's ConsoleExitTurnLoop and scenario.cpp's
// ExitTurnLoopAddress; both now reach this global by name.
extern int ExitTurnLoop;  // 0x009B2068
extern int EndgameExitReason;

// The shared cover window hidden by go_reset and shown/painted by the main
// loop is ConsoleGlobal.cover_window_ (0x00937118 = Console +0x21A68).
// Where control_turn / net_control_turn are in their phase; the main loop
// reads it to size the desktop before the turn runs, and scenario.cpp gates
// the end-turn path on it. Formerly scenario.cpp's raw ControlTurnPhaseAddress.
extern int ControlTurnPhase;  // 0x009B2070
// Research/upkeep phase: distinct from the UI/control-turn phase above.
extern int TurnUpkeepPhase;  // 0x00945F48
// control_game reads this pinned NUL-terminated source string. Only one byte
// is established; the complete original capacity and any indirect producer
// remain unknown.
extern char SaveGameFileName[1];  // 0x0093AA0C lower-bound view
// The working copy filefind_set_alternate runs on. Same unknown bound.
extern char SaveNameBuffer[256];
extern char ScenarioSaveNameBuffer[256];  // 0x009B2178

// The multiplayer window, 0x007FD648 in the image - a REAL OBJECT defined in
// game.cpp, not the `GraphicWin *const MultiWindow` binding that named
// terranx.exe data. Its class is MultiWin (the artifacts 0050ef10, 0045d170
// and 0045ca40 reach it as one; time.cpp's turn timer calls its draw), so
// the object carries that type; desktop_close and game_reload reach the
// GraphicWin at its front the way the image does, by address. Defined in
// game.cpp.
extern MultiWin MultiWindow;  // 0x007FD648

// The main loop's callees, shared by recovered source owners and explicitly
// unfinished dependencies. Source mappings and bodies define current status;
// these declarations express the application interfaces, not recovery claims.
int __cdecl system_init();
int __cdecl game_init(int mode, int reload);
int __cdecl game_reload(int mode, int reload);
void __cdecl setup_game(int reload);
int __cdecl top_menu(int mode);
int __cdecl desktop_init(int fresh);
int __cdecl multiplayer_init(int a1);
int __cdecl end_of_game(int check_victory);
void __cdecl control_turn();
void __cdecl net_control_turn();
void __cdecl desktop_close();
void __cdecl close_opening();
void __cdecl game_close(int mode);
void __cdecl system_close();

// system_init and game_init's own callees. Everything here is still an
// original body reached through a pending_bodies.cpp forwarder, so the two
// boot bodies emit the image's `call rel32`. Arities are the mangled names'
// and the call sites'.
//
// The five `...Init` shapes are MEMBER functions - `MainInterface::init`,
// `BattleWin::init`, `Console::init`, `MessageWin::init` and `Datalink::init`
// - spelled here as free functions with the receiver as their first
// `__fastcall` parameter, which is the one spelling that puts the receiver in
// `ecx` and keeps the image's `mov ecx, imm32; call rel32` pair. The member
// declarations belong in maininterface.h / battlewin.h / console.h /
// messagewin.h / datalink.h, none of which this batch owns; when they land,
// delete the shape here and call the member directly. MultiDebug::init was
// the first to go this way (multidebug.h, this batch).
void __cdecl load_sprites();                       // ?load_sprites@@YAXXZ
void __cdecl load_fixed_sprites();                 // ?load_fixed_sprites@@YAXXZ
// Populates shared panel styles and their existing sprite/mask assets.
// The original load_interface caller remains a separate startup dependency.
void __cdecl load_box_sprites();
// Complete terrain atlas extraction and shared rainfall/coast palette.
void __cdecl load_terrain();
void __cdecl load_vehicles();
void __cdecl load_flags();
extern unsigned char TerrainCoastPalette[12];
void __cdecl textcolor_init();                     // ?textcolor_init@@YAXXZ
// The fixed-art load itself. Six of the seven are still original bodies
// reached through pending_bodies.cpp forwarders - declared nowhere before
// load_fixed_sprites landed, so the forwarders came with it. The seventh,
// load_deswin_sprites is a local Buffer lifetime helper beside the fixed-art loader.
// Arities are the mangled names'.
void __cdecl load_palette();                       // ?load_palette@@YAXXZ
void __cdecl load_misc();                          // ?load_misc@@YAXXZ
void __cdecl load_interface(int mode);             // ?load_interface@@YAXH@Z
extern unsigned char VoxelRowColorTables[24][256];
void __cdecl load_voxels();                        // ?load_voxels@@YAXXZ
void __cdecl load_cursors();
void __cdecl load_icons();
void __cdecl load_deswin_sprites();                // 0x00455E50, game.cpp
void __cdecl colortables_init();                   // ?colortables_init@@YAXXZ
int __cdecl compare_palettes();
void __cdecl load_cycling();                       // ?load_cycling@@YAXXZ
extern int OceanDetailShade[80];
void __cdecl config_popups();                      // ?config_popups@@YAXXZ
void __cdecl bung_momma();                         // ?bung_momma@@YAXXZ

// The pinned PE import directory identifies original 0x0066931C as the
// loader-owned USER32 CharUpperA slot. Its initial on-disk word is not
// a callable private-table target; use the declared Windows API.
// RECOVERY_IMPORT: v1 __imp__CharUpperA@4 USER32.dll name:CharUpperA

// A flags dword nothing else in the image touches: system_init is its only
// reader and its only writer, and it clears 0x8C0 - bits 0x40 and 0x800 - out
// of it. Zero-initialised .data, so on the first pass the read and the masked
// write-back are both zero. Named for where it is used; the image gives no
// other clue to what the two bits mean.
extern uint32_t SystemInterfaceFlags;  // 0x00933420

// Shared shadow palette-index remap, filled by colortables_init. MultiDebug
// retains this table pointer; it is not storage for debug text.
extern unsigned char ShadowColorTable[256];  // 0x006F107C
// Independent remap objects written by colortables_init. Extents come from
// its cache copy sizes and bounded row loops, not neighbouring declarations.
extern unsigned char ArmorTransparentColorTables[24][256]; // 0x006EEF7C, 0x1800 bytes
extern unsigned char TerritoryColorTables[8][256];         // 0x006F077C, 0x800 bytes
extern unsigned char ReddishColorTable[256];               // 0x006F0F7C
extern unsigned char RedTintColorTable[256];               // 0x006F117C
extern unsigned char FadeColorTables[8][256];              // 0x006F127C, 0x800 bytes
extern unsigned char BlueTintColorTable[256];              // 0x006F1A7C
extern unsigned char ExplosionColorTables[13][16][256];    // 0x006F1B7C, 0xD000 bytes
extern unsigned char SpotlightColorTable[256];             // 0x006FEB7C
extern unsigned char ConstantColorTables[24][256];         // 0x00788250, 0x1800 bytes
extern unsigned char ArmorTintColorTables[4][24][256];     // 0x00792664, 0x6000 bytes
extern unsigned char BodyTintColorTables[8][24][256];      // 0x0079A7EC, 0xC000 bytes

void __cdecl colortables_init_faction(int faction_id);
void __cdecl load_faction_art(int faction_id);

extern "C" int __cdecl _mkdir(const char *path);

// 0x00403BE0, defined in amovie.cpp (homed from
// src/recovered/units/00403be0.cpp on 2026-08-29).
void __cdecl amovie_project(char *movie);

class GraphicWin;

// 0x00945838. Uninitialised .data. The use-site census names it: get_his_her
// (0x0058FBC0), get_him_her (0x0058FC50) and get_he_she (0x0058FCE0) are the
// only three sites in the image that touch it, and each one strcpy's the
// pronoun it just fetched from StringTable into it and returns its address.
// Declared 256 wide as a bound - nothing in the image says how long it is.
extern char PronounBuffer[256];

// Source-owned opening-window pointer, bound to original945824 in game.cpp.
// SetupWin keeps its own pointer snapshot; this accessor refers to the live
// shared slot for callback-sensitive consumers and lifetime operations.
extern GraphicWin *OpeningWindow;
MEASURED int __cdecl init_opening(const char *filename);

MEASURED BOOL __cdecl not_my_turn();

MEASURED uint32_t __cdecl game_year(int turn);
MEASURED int __cdecl energy_limit(int);

// Original691B0C is the mutable shared script-file pointer cell, initially
// pointing at SCRIPT text691B7C. Consumers read this cell through ScriptPopupFile.
extern char *ScriptPopupFile;

// The faction-pact captions and the "whose turn is it" test the net turn loop
// asks. All three are homed originals, defined in game.cpp.
char *__cdecl get_pact(int faction_id);    // 0x0058F9D0
char *__cdecl get_pacts(int faction_id);   // 0x0058FA20
char *__cdecl get_phrase(int faction_id, int phrase_id);        // 0x0058F810
char *__cdecl get_noun_phrase(int faction_id, int phrase_id);   // 0x0058F8B0
void __cdecl say_special(char *output, char *text, int faction_id);  // 0x0058F610
void __cdecl say_fac_special(char *output, char *text, int faction_id);  // 0x0058F700
void __cdecl balance();  // 0x005B0420
void __cdecl setup_game(int reload);
void __cdecl time_warp();
// current_server is declared in lock.h, the TU whose three call sites reach
// it; the definition is here.

// Observed synchronization window; complete historical allocation unknown.


// Existing application GUID storage, shared with AlphaNet setup.
extern const GUID LobbyAppGuid;

// Shared native945D78 load-request selector, owned in game.cpp.
int __cdecl sub_5a6510(int x, int y);
extern int GameDataLoadRequest;  // 0x00945D78, distinct selector
// Save/load transaction words are shared with game_data and the daemons.
extern int GameDataWriteMode;       // 0x00945D6C
extern int GameDataEncryptedMode;   // 0x00945D74
extern int GameDataLoadStatusWord;  // 0x00945D7C
extern const char *SaveGameFileExtension;  // pointer cell at 0x00691B34
extern const char *ScenarioFileExtension;  // distinct pointer cell at0x00691B38
extern const char *MapFileExtension; //0x00691B3C -> MP at0x00691BF4

// Scenario placement and Unity events are genuine game.cpp owners.
void __cdecl scenario_setup();
int __cdecl do_unity_crash(int x, int y, int faction_id);

// Source-owned native-life and turn-flow routines; random_events remains unfinished.
void __cdecl alien_start();
void __cdecl alien_fauna();
void __cdecl turn_upkeep();
// Original turn-duration calculation over selected time-control rules.
void __cdecl set_time_controls();
void __cdecl random_events(int mode);

// Source-owned end-turn aircraft attrition.
void __cdecl mash_planes();

void __cdecl set_tamper();
void __cdecl check_tamper();

// Source-owned original helper; identity and behavior evidence are in its TU.
void __cdecl diplo(int faction_id, int faction_id_with);

void __cdecl mon_enemy_destroyed(int faction_id, int target_faction);

// Original endgame announcement, with live Console faction reads.
MEASURED void __cdecl ascent();

// Existing game.cpp owner, also called by complete base_build selection.
int __cdecl generators(int faction_id, int *count_out);

// Source-owned new-game/menu family and session lifecycle flag.
extern int GameSessionActive;
int __cdecl map_menu(int quick_start);
int __cdecl size_of_planet(int mode);
int __cdecl config_game(int mode);
int __cdecl change_opening(char *filename);
int __cdecl load_map_daemon(char *filename);
int __cdecl load_map();
int __cdecl save_game(int mode);
void __cdecl yearmotize(char *text);
int __cdecl load_game(int mode, int load_argument);
void __cdecl show_credits();

char *__cdecl get_pacts(int faction_id, int other_id);

// Multiplayer turn family; bodies and original mappings live in game.cpp.
void __cdecl net_upkeep();
void __cdecl net_end_of_turn();
int __cdecl net_upkeep_phase(int phase);
int __cdecl next_player_turn();

char *__cdecl uppercase_text(char *text, int mode);

// Only NUL string starts945D80/84/88 and a9-byte minimum touched window
// are proved. This provisional view is not an original aggregate-type or
// full-capacity claim; larger allocation and indirect aliases remain unknown.
struct SaveNameDefaultStorage {
    char game_data_migration_default_[1];
    char unassigned_1_[3];
    char scenario_equal_default_[1];
    char unassigned_2_[3];
    char save_equal_default_[1];
};
extern SaveNameDefaultStorage SaveNameDefaultStorageGlobal;
// The former UnkBitfield1 (0x0090D91C) is WorldClimateWorldWin.redraw_flags_.
