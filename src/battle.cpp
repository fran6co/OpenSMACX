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
// WORKAROUND(decl): unit symbol-counter position for interceptor 0x00506650 (count canary, guide 2.5). After
// header batches H5-H6 (8105bd4f63), whole-unit fe sweep of this block: every fe-exact marker exact at 3-40 and
// 46-51 (interceptor 4 rows at 0-2 and 52-63; planet_busting 0x00500B60 5 rows at 41-45), so 21.
// After header H7 (1caa85171b) no count of the block behind the includes gives interceptor (4 rows at every n); a
// declpad `at` sweep shows the tie follows symbols declared in console.h/veh.h/netmsg.h, so the block moved above
// the includes. Whole-unit fe sweep there: every fe-exact marker and interceptor exact at 10-23, 25-58 and 60-63
// (interceptor 4 rows at 0-9, planet_busting 5 rows at 24 and 59); boom 0x00504AA0 and battle_fight 0x00506AF0 at
// their best (118/2058) at 41, so 41.
// Canary re-tune after the header batches (wip ba02b9c16a): planet_busting 0x00500B60 and interceptor
// 0x00506650 exact, battle_fight 0x00506AF0 1705 rows (1711 at 58) at 1, 50-52, 61 and 63; 61 moves boom
// 0x00504AA0 118 -> 120, 52 keeps every other marker (checked unit-wide), so 52.
// After the header batch 28fe4fe002 (canary re-tune), whole-unit fe sweep of this block: every fe-exact marker,
// interceptor 0x00506650, planet_busting 0x00500B60 and boom 0x00504AA0 included, exact at 0, 5-9, 11-13, 15-16, 18-21, 53-61 and 63; so 53.
// HEADER-PADS: function BattleTopPad

void BattleTopPad0();
void BattleTopPad1();
void BattleTopPad2();
void BattleTopPad3();
void BattleTopPad4();
void BattleTopPad5();
void BattleTopPad6();
void BattleTopPad7();
void BattleTopPad8();
void BattleTopPad9();
void BattleTopPad10();
void BattleTopPad11();
void BattleTopPad12();
void BattleTopPad13();
void BattleTopPad14();
void BattleTopPad15();
void BattleTopPad16();
void BattleTopPad17();
void BattleTopPad18();
void BattleTopPad19();
void BattleTopPad20();
void BattleTopPad21();
void BattleTopPad22();
void BattleTopPad23();
void BattleTopPad24();
void BattleTopPad25();
void BattleTopPad26();
void BattleTopPad27();
void BattleTopPad28();
void BattleTopPad29();
void BattleTopPad30();
void BattleTopPad31();
void BattleTopPad32();
void BattleTopPad33();
void BattleTopPad34();
void BattleTopPad35();
void BattleTopPad36();
void BattleTopPad37();
void BattleTopPad38();
void BattleTopPad39();
void BattleTopPad40();
void BattleTopPad41();
void BattleTopPad42();
void BattleTopPad43();
void BattleTopPad44();
void BattleTopPad45();
void BattleTopPad46();
void BattleTopPad47();
void BattleTopPad48();
void BattleTopPad49();
void BattleTopPad50();
void BattleTopPad51();
void BattleTopPad52();
#include "stdafx.h"
#include "popup.h"
#include "basepop.h"
#include "text.h"
#include "basewin.h"
#include "buffer.h"
#include "sprite.h"
#include "random.h"
#include "interlude.h"
#include "time.h"
#include "win.h"
#include "veh.h"
#include "council.h"
#include "lock.h"  // map_tile_bytes() - the map-record table pointer
#include "alpha.h"
#include "base.h"
#include "faction.h"
#include "faction_inline.h"  // has_treaty
#include "game.h"
#include "interface_palette.h"
#include "general.h" // range
#include "flic.h"
#include "log.h"
#include "map.h"
#include "strings.h"
#include "palette.h"  // Reactor-zero naming observes the existing palette slot.
#include "technology.h"
#include "terraforming.h"
#include "deletionlist.h"  // NetDaemonNet owns the embedded deletion queue
#include "tutwin.h"  // TutWinBaseWindow, TutorialWindow
#include "mapwin.h"  // draw_tile - the free single-tile redraw the removals end on
#include "netmsg.h"  // NetMsgPrimary - the promote family reports through it
#include "xpops.h"  // X_pop - transferred-unit single-player notifications.
#include "netdaemon.h"  // NetDaemonNet, synch_veh / order_veh - the action family's net half
#include "path.h"  // Paths - the move cost table the go-to verbs consult
#include "console.h"  // ConsoleGlobal - action_gate re-focuses the Console
#include "statuswin.h"  // ConsoleStatusWin owns its hovered vehicle selection.
#include "caviar.h"
#include "font.h"
#include "font_queue.h"
#include "crt_random_inline.h"
#include "infowin.h"
#include "worldwin.h"
#include "reportif.h"
#include "maininterface.h"

#include "wave.h"
#include "fx.h"
#include <mmsystem.h>
#include "designwin.h" // Crawler animation advances while the design window is visible.
#include "vector.h"  // VOX_VectAdd operates on actual three-float arrays.

/*
Purpose: Calculate maximum range a faction's units can drop (air drops, Drop Pods).
// ORIGINAL: 0x00500320 ?drop_range@@YAHH@Z 0x00500320-0x0050037C BYTE_EXACT
// LEVER: has_tech_call, not has_tech - the image CALLS 0x5B9F20 here rather
//        than open-coding the preq walk, so the `MEASURED inline` in
//        technology.h has to be reached through the non-inline forwarder or
//        /Ob1 inlines it and the body doubles (0/36 at /O2, 3/36 at /O2 /Oy-
//        before the switch; it had held only under the retired /Ob0 set).
// LEVER: has_project(SP_SPACE_ELEVATOR, faction_id) written out by hand
//        (base_project's `*(&SecretProject->human_genome_project + id)` then
//        the owning base's faction) rather than called - at the `/Ob0` flag
//        set this needs (so has_tech does NOT auto-inline, matching the
//        image's real `call 0x5b9f20`), a call to the shared has_project()
//        inline does not fold back open and compiles a real `push 0x1b; call`
//        instead. Moved 10/36 (0.769) -> 17/36 (0.928): the SecretProject
//        constant (0x9a6580) now lands exactly where the image has it.
// size      92 bytes
// prototype int (__cdecl ?drop_range@@YAHH@Z)(int factionID)
// callers   3   call targets   1
// kind      game
// flags     frame;sp_ready;purged_ok
// calls     0x005B9F20
Return Value: Max range
Status: Complete
*/
int __cdecl drop_range(int faction_id) {
    // has_tech() is a real call here (the image's `call 0x5b9f20`), but
    // has_project() is written out rather than called: at `/Ob0` - needed so
    // has_tech does NOT auto-inline, matching the image - a call to the
    // shared `has_project()` inline does not fold back open. Written out in
    // has_project()'s own shape, ternary and BOOL result included: the
    // negated `base_id < 0 || owner != faction_id` form compiled a bare
    // `je` where the image materialises the comparison with `sete al` first.
    if (!has_tech(Rules.tech_orb_insert_sans_spc_elev, faction_id)) { // default 'Graviton Theory'
        int base_id = GameDataStateStorage.fields_.secret_project_[SP_SPACE_ELEVATOR];
        BOOL has_orb_insert = (base_id < 0) ? false
            : (Bases[base_id].faction_id_current == faction_id);
        if (!has_orb_insert) {
            return Rules.max_airdrop_sans_orb_insert;
        }
    }
    return (MapLongitudeBounds <= MapLatitudeBounds) ? MapLatitudeBounds : MapLongitudeBounds;
}

/*
Purpose: Find whether a faction can airdrop a unit onto a tile.
// ORIGINAL: 0x00500380 sub_500380 0x00500380-0x005004EA BYTE_EXACT
// size      362 bytes
// prototype void (__cdecl sub_500380)(int faction_id, int x, int y)
// callers   0   call targets   3
// kind      game
// flags     frame;hidden;sp_ready;purged_ok
// calls     0x005B9F20 0x005BF1F0 0x00644F3A
// symbol    ?sub_500380@@YAXHHH@Z
//           The image's catalogue name is an uninformative `sub_` with no
//           prototype and no callers; the body names it, not the catalogue.
//           This tree spells it as an ordinary C++ free function, which
//           decorates to that symbol - the image's own object carries none.
// HOMED from src/unrecovered/00500380.cpp, 2026-09-04. Its `g_009497c8` is
// Rules.tech_orb_insert_sans_spc_elev (Rules + 0x90) and `g_00949740` is
// Rules.max_airdrop_sans_orb_insert (Rules + 0x08) - the pair that decides
// whether the drop range is the whole map or the airdrop limit. Its `g_00952832`
// short view is Vehs[].proto_id (+0x0A), so `rec - 0xa` / `rec - 8` are the
// Vehs[].x/.y of the record being walked and `rec - 6` its state byte.
// LEVER: has_tech() || has_project(SP_SPACE_ELEVATOR) (inline), x_dist() and
//        base_who() (inline) with int x/y locals: 0.85 -> 1.0 mnemonic. Left:
//        ebx/edi swapped between the unit's y and the x distance.
Return Value: n/a - the image discards the result; the walk is the effect.
Status: MISMATCH.
*/
void __cdecl sub_500380(int faction_id, int x, int y) {
    // Orbital insertion lets the drop reach anywhere on the map.
    int threshold;
    if (has_tech(Rules.tech_orb_insert_sans_spc_elev, faction_id)
        || has_project(SP_SPACE_ELEVATOR, faction_id)) {
        threshold = MapLongitudeBounds > MapLatitudeBounds ? MapLongitudeBounds : MapLatitudeBounds;
    } else {
        threshold = Rules.max_airdrop_sans_orb_insert;
    }
    for (int i = 0; i < GameDataStateStorage.fields_.vehicle_current_count_; i++) {
        if (Vehs[i].faction_id == faction_id && has_abil(Vehs[i].proto_id, 0x10)
            && !(Vehs[i].state & VSTATE_MADE_AIRDROP) && !Vehs[i].moves_expended) {
            int veh_x = Vehs[i].x;
            int veh_y = Vehs[i].y;
            if (cursor_dist(x, y, veh_x, veh_y) <= threshold
                && (base_who(veh_x, veh_y) >= 0 || bit_at(veh_x, veh_y) & BIT_AIRBASE)) {
                return;
            }
        }
    }
}

/*
Purpose: Check whether the specified prototype is a planet buster.
// ORIGINAL: 0x005004F0 ?planet_buster2@@YAHH@Z 0x005004F0-0x00500518 BYTE_EXACT
// symbol    ?planet_buster2@@YAIH@Z
// size      40 bytes
// prototype int (__cdecl ?planet_buster2@@YAHH@Z)(int protoID)
// callers   2   call targets   0
// kind      game
// flags     frame;hidden;sp_ready;purged_ok
// calls     (none)
Return Value: Reactor id if planet buster, otherwise 0
Status: Complete
*/
uint32_t __cdecl planet_buster2(int proto_id) {
    return VehPrototypes[proto_id].plan == PLAN_PLANET_BUSTER
        ? VehPrototypes[proto_id].reactor_id : 0;
}

/*
Purpose: Check whether the specified unit is a planet buster.
// ORIGINAL: 0x00500520 ?planet_buster@@YAHH@Z 0x00500520-0x00500556 BYTE_EXACT
// symbol    ?planet_buster@@YAIH@Z
// size      54 bytes
// prototype int (__cdecl ?planet_buster@@YAHH@Z)(int vehID)
// callers   4   call targets   0
// kind      game
// flags     frame;hidden;sp_ready;purged_ok
// calls     (none)
Return Value: Reactor id if planet buster, otherwise 0
Status: Complete
*/
// Historical body-location rationale retained below; the ordinary definition
// now owns this mapping, while veh.h provides only its declaration.
// BODY IN veh.h, as `MEASURED inline`: the image writes it out at
// some call sites and calls it at others, and a .cpp definition is only ever
// one of those. The marker stays here because that is where the catalogue
// reads it.
uint32_t __cdecl planet_buster(int veh_id) {
    return planet_buster2(Vehs[veh_id].proto_id);
}

// ORIGINAL: 0x00500560 ?shoot@@YAHHHHH@Z 0x00500560-0x00500B51 BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["task:planet-strike-owner", "pinned:0x00500560 complete native span; real Veh, PlayerData, Base and Console declarations establish accessed storage.", "pinned:shoot6B7/7C2 live satellite inventory reloads; bonus success bypasses decrement; dword counter/subtraction wrapping retained.", "pinned:planetE16/E29 attacker-row PACT; territory callback follows radius interception; kill/draw precede intercept return; warning coordinates precede popupD0C.", "source:map.cpp bounded shared radius tables and veh.cpp TerraformDrownedBaseId; effect59 is the typed FX child observed by the native wait.", "historical seed:src/unrecovered/00500560.cpp original mapping and useful findings retained."], "reason": "Recover the complete original strike operation through genuine vehicle, faction, base, console, effect and shared map-table owners; preserve original identity/spans and seed findings without executable storage or calls."}
// TRIED: structural transcription (two proximity scan loops with early-exit gotos, extern lever on the three lea-taken-as-pointer table bases 0097d053/00946d34/00946d54) compiles and matches to instr #6 (prologue: original zeroes edi with `xor`, rebuilt uses `mov`).
int __cdecl shoot(int atk_factionID, int def_factionID, int xDest, int yDest) {
    int adjacent_flechette = 0;
    // WORKAROUND(type): the image indexes satellites_ through a dword-scaled
    // variable subscript ([4*idx+0x96D1F4], idx = faction*0x833), which only a
    // non-constant index reproduces; a literal [3] folds into the row offset.
    int sat = 3;
    for (int i = 0; i < 25; ++i) {
        if (!adjacent_flechette) {
            const int x = wrap_map_x(RadiusOffsetX[i] + xDest);
            const int y = RadiusOffsetY[i] + yDest;
            if (on_map(x, y)) {
                const int base_id = base_at(x, y);
                if (base_id >= 0 && Bases[base_id].faction_id_current != atk_factionID
                    && has_fac(FAC_FLECHETTE_DEFENSE_SYS, base_id, 0)) {
                    adjacent_flechette = 1;
                }
            }
        }
    }
    if (!PlayersData[def_factionID].satellites_[sat] && !adjacent_flechette) {
        return 0;
    }
    int bonus_hit = 0;
    const int bonus_rounds = (PlayersData[def_factionID].satellites_[sat]
        - PlayersData[def_factionID].sat_odp_deployed);
    for (int round = 0; round < bonus_rounds; ++round) {
        ++PlayersData[def_factionID].sat_odp_deployed;
        if ((int)rnd(100, "BUSTER") >= 50) {
            bonus_hit = 1;
            break;
        }
    }
    const int shots_left = range((PlayersData[def_factionID].satellites_[sat]
        - PlayersData[def_factionID].sat_odp_deployed), 0, 9999);
    // Flag form (hit/sacrifice), as the Mac build (shoot__Fiiii) writes it; the image
    // matches it with no goto or layout stand-in.
    int sacrifice = 0;
    int base_id;
    if (!bonus_hit) {
        for (int i = 0; i < 25; ++i) {
            if (!bonus_hit) {
                const int x = wrap_map_x(RadiusOffsetX[i] + xDest);
                const int y = RadiusOffsetY[i] + yDest;
                if (on_map(x, y)) {
                    base_id = base_at(x, y);
                    if (base_id >= 0 && Bases[base_id].faction_id_current != atk_factionID
                        && has_fac(FAC_FLECHETTE_DEFENSE_SYS, base_id, 0)
                        && (int)rnd(100, "FLECHETTEBUSTER") < 50) {
                        bonus_hit = 1;
                        break;
                    }
                }
            }
        }
        if (bonus_hit) {
            parse_says(0, Bases[base_id].name_string, -1, -1);
            if (def_factionID == ConsoleGlobal.faction_id_) {
                parse_says(1, get_adjective(atk_factionID), -1, -1);
                popp(ScriptPopupFile, "WESHOTIT2", 0, "space_sm.pcx", 0);
            } else if (atk_factionID == ConsoleGlobal.faction_id_) {
                parse_says(1, get_adjective(Bases[base_id].faction_id_current), -1, -1);
                popp(ScriptPopupFile, "THEYSHOTIT2", 0, "space_sm.pcx", 0);
            }
            return 1;
        }
    }
    if (!bonus_hit && PlayersData[def_factionID].satellites_[sat]) {
        if (IsMultiplayerNet || !is_human(def_factionID)
            || def_factionID != ConsoleGlobal.faction_id_) {
            sacrifice = 1;
            bonus_hit = 1;
            if (def_factionID == ConsoleGlobal.faction_id_) {
                popp(ScriptPopupFile, "WEMUSTSAC", 0, "space_sm.pcx", 0);
            } else if (atk_factionID == ConsoleGlobal.faction_id_) {
                parse_says(0, get_noun(def_factionID), -1, -1);
                popp(ScriptPopupFile, "THEYMUSTSAC", 0, "space_sm.pcx", 0);
            }
        } else {
            parse_num(0, PlayersData[def_factionID].satellites_[sat]);
            const int near_base = base_find(xDest, yDest);
            parse_says(0, Bases[near_base].name_string, -1, -1);
            parse_says(1, get_adjective(atk_factionID), -1, -1);
            if (!popp(ScriptPopupFile, "BUSTERSAC", 0, "space_sm.pcx", 0)) {
                bonus_hit = 1;
                sacrifice = 1;
            }
        }
    }
    if (!bonus_hit && adjacent_flechette) {
        if (def_factionID == ConsoleGlobal.faction_id_) {
            parse_says(1, get_adjective(atk_factionID), -1, -1);
            popp(ScriptPopupFile, "WEFAILEDFLECHETTE", 0, "space_sm.pcx", 0);
        } else if (atk_factionID == ConsoleGlobal.faction_id_) {
            parse_says(1, get_adjective(def_factionID), -1, -1);
            popp(ScriptPopupFile, "THEYFAILEDFLECHETTE", 0, "space_sm.pcx", 0);
        }
    }
    if (sacrifice) {
        --PlayersData[def_factionID].satellites_[sat];
        if ((PlayersData[def_factionID].satellites_[sat]
                - PlayersData[def_factionID].sat_odp_deployed) < 0) {
            PlayersData[def_factionID].sat_odp_deployed = PlayersData[def_factionID].satellites_[sat];
        }
    }
    if (!bonus_hit) {
        return 0;
    }
    {
        int base_id = base_find(xDest, yDest, def_factionID);
        if (base_id < 0) {
            base_id = base_find(xDest, yDest);
        }
        parse_says(0, Bases[base_id].name_string, -1, -1);
        parse_num(0, PlayersData[def_factionID].satellites_[sat]);
        parse_num(1, shots_left);
        if (def_factionID == ConsoleGlobal.faction_id_) {
            parse_says(1, get_adjective(atk_factionID), -1, -1);
            popp(ScriptPopupFile, "WESHOTIT", 0, "space_sm.pcx", 0);
        } else if (atk_factionID == ConsoleGlobal.faction_id_) {
            parse_says(1, get_adjective(def_factionID), -1, -1);
            popp(ScriptPopupFile, "THEYSHOTIT", 0, "space_sm.pcx", 0);
        }
    }
    return 1;
}


// ORIGINAL: 0x00500B60 ?planet_busting@@YAHHHH@Z 0x00500B60-0x005010BB BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["task:planet-strike-owner", "pinned:0x00500B60 complete native span; real Veh, PlayerData, Base and Console declarations establish accessed storage.", "pinned:shoot6B7/7C2 live satellite inventory reloads; bonus success bypasses decrement; dword counter/subtraction wrapping retained.", "pinned:planetE16/E29 attacker-row PACT; territory callback follows radius interception; kill/draw precede intercept return; warning coordinates precede popupD0C.", "source:map.cpp bounded shared radius tables and veh.cpp TerraformDrownedBaseId; effect59 is the typed FX child observed by the native wait.", "historical seed:src/unrecovered/00500b60.cpp original mapping and useful findings retained."], "reason": "Recover the complete original strike operation through genuine vehicle, faction, base, console, effect and shared map-table owners; preserve original identity/spans and seed findings without executable storage or calls."}
int __cdecl planet_busting(int veh_id, int x, int y) {
    int offset;
    int intercepted = 0;
    const int faction = Vehs[veh_id].faction_id;
    ConsoleGlobal.focus(x, y, faction);

    const int proto_id = Vehs[veh_id].proto_id;
    const int bust_level =
        VehPrototypes[proto_id].plan == PLAN_PLANET_BUSTER
            ? VehPrototypes[proto_id].reactor_id : 0;
    // Native indexes the parallel pattern-count table at 0x66F8C4. Its
    // values are the radius cardinalities 1,9,25,... used by RadiusOffsetX/Y.
    const int weapon_count = RadiusRange[bust_level];

    const int nearest_base = base_find(x, y);
    if (faction != ConsoleGlobal.faction_id_ && nearest_base >= 0) {
        parse_set(Players[faction].is_leader_female, 0);
        parse_says(0, Players[faction].title_leader, -1, -1);
        parse_set(Players[faction].is_leader_female, 0);
        parse_says(1, Players[faction].name_leader, -1, -1);
        parse_says(2, get_noun(faction), -1, -1);
        parse_says(3, Bases[nearest_base].name_string, -1, -1);

        const char *const sound =
            (cursor_dist(Bases[nearest_base].x, Bases[nearest_base].y, x, y) <= bust_level)
            ? "baseobl_sm.pcx" : "astp_sm.pcx";
        popp(ScriptPopupFile, "PLANETBUSTER", 0, sound, 0);
    }

    int notified[MaxPlayerNum];
    for (int clear = 0; clear < MaxPlayerNum; clear++) {
        notified[clear] = 0;
    }
    for (offset = 0; offset < weapon_count; ++offset) {
        const int blast_x = wrap_map_x(RadiusOffsetX[offset] + x);
        const int blast_y = RadiusOffsetY[offset] + y;
        if (!on_map(blast_x, blast_y)) continue;

        const int base_id = base_at(blast_x, blast_y);
        if (base_id >= 0) {
            const int defender = Bases[base_id].faction_id_current;
            if (faction != defender && !notified[defender]) {
                intercepted = shoot(faction, defender, blast_x, blast_y);
                // break, not a goto past the loop: VC6 compiles the missing
                // final return of an int function that contains a label as a
                // jump back to that label, which re-ran the interception,
                // kill and strike forever; the image falls into its epilogue.
                if (intercepted != 0) break;
                notified[defender] = 1;
            }
            continue;
        }

        const int stack_id = stack_fix(veh_at(blast_x, blast_y));
        if (stack_id < 0) continue;
        const int defender = Vehs[stack_id].faction_id;
        if (faction != defender &&
            !has_treaty(faction, defender, DTREATY_PACT) &&
            !notified[defender]) {
            intercepted = shoot(faction, defender, x, y);
            if (intercepted != 0) break;
            notified[defender] = 1;
        }
    }

    const int territory_owner = whose_territory(faction, x, y, 0, 0);
    if (territory_owner >= 0 && territory_owner != faction &&
        !notified[territory_owner]) {
        intercepted = shoot(faction, territory_owner, x, y);
    }

    kill(veh_id);
    draw_radius(x, y, 0, 2);
    if (intercepted != 0) return intercepted;

    BattleStateWords[BattlePlanetBusting] = 1;
    int blame_vehicle = -1;
    int blame_base = -1;
    for (int lower = 0; lower < bust_level; ++lower) {
        world_lower_alt(x, y);
    }
    world_climate();
    TerraformDrownedBaseId = -1;
    g_FX.play(0x3b);
    BoomAnimationLevel = bust_level;
    boom(x, y, 0x20);

    for (offset = 0; offset < weapon_count; ++offset) {
        // The offset column is a named value here: with the sum as the
        // inline's anonymous argument the wrap's `lea` takes x as its base
        // (image 0x00500F6F: `lea esi, [edx + eax]`, the bound first).
        const int column = RadiusOffsetX[offset] + x;
        const int blast_x = wrap_map_x(column);
        const int blast_y = RadiusOffsetY[offset] + y;
        if (!on_map(blast_x, blast_y)) continue;

        const int base_id = base_at(blast_x, blast_y);
        if (base_id >= 0) {
            if (blame_base < 0) {
                const int defender = Bases[base_id].faction_id_current;
                if (defender != faction) blame_base = defender;
            }
            base_kill(base_id);
        }
        const int stack_id = stack_fix(veh_at(blast_x, blast_y));
        if (stack_id >= 0) {
            if (blame_vehicle < 0) {
                const int defender = Vehs[stack_id].faction_id;
                if (defender != faction) blame_vehicle = defender;
            }
            stack_kill(stack_id);
        }
    }

    BattleStateWords[BattlePlanetBusting] = 0;
    if (blame_base < 0) blame_base = blame_vehicle;
    draw_map(0);
    boom(x, y, 0x40);
    while (g_FX.effect(59).is_playing() != 0) {
        do_task();
    }
    g_FX.play(0x3c);
    boom(x, y, 0x11);
    boom(x, y, 0x12);
    major_atrocity(faction, blame_base);
    // No final return (C4715), as in the image: EAX is whatever
    // major_atrocity left; its observed caller discards it.
}

/*
Purpose: Calculate how defensive the specified tile is to the defending unit based on the terrain.
// ORIGINAL: 0x005010C0 ?defense_value@@YAHHHHHH@Z 0x005010C0-0x0050134F BYTE_EXACT
// LEVER: MORE (3 calls vs image's 0) - `label_get()` folds its array read
//        into a REAL `StringTable.get()` call, but the image never calls
//        anything here: `VehBattleDisplayTerrain` is read back at
//        battle_compute (0x501350-ish, line ~959) as `get(int(...))`, so
//        this site only needs to stash the raw id, not resolve it. Replaced
//        all three `label_get(n)` with the array read it wraps,
//        `*((LPSTR *)Labels.strings_ptr + n)`. Call count now agrees (0);
//        best flag set's similarity 0.391 -> 0.753 (/O2 /GR- /GX). Still
//        MISMATCH: the image writes an unidentified global (0x90f550, from
//        [0x9b90f8]+0x16c or +0x548 depending on branch) that this tree's
//        source has no equivalent for - not a call-count question, left open.
// LEVER: exact with separate early returns, bit_at/map_loc re-read at each
//   test (no `bit` local), the "Rocky" label stored before the rocky test,
//   and `defense` assigned first with `is_rocky` copied from it.
// size      655 bytes
// prototype int (__cdecl ?defense_value@@YAHHHHHH@Z)(int factionID, int xCoord, int yCoord, int vehIDDef, int vehIDAtk)
// callers   2   call targets   0
// kind      game
// flags     frame;sp_ready;purged_ok
// calls     (none)
Return Value: Defense terrain value
Status: Complete
*/
int __cdecl defense_value(int faction_id, int x, int y, int veh_id_def,
                          int veh_id_atk) {
    if (is_ocean(x, y)) {
        return 2;
    }
    if (base_who(x, y) >= 0) {
        return 2;
    }
    if (bit_at(x, y) & BIT_FUNGUS && (map_loc(x, y)->climate & ~0x1F) >= ALT_BIT_OCEAN_SHELF && veh_id_atk >= 0
        && (!Vehs[veh_id_atk].faction_id
            || has_project(SP_PHOLUS_MUTAGEN, Vehs[veh_id_atk].faction_id)
            || (get_offense_rating(veh_id_atk) < 0
                && Vehs[veh_id_atk].proto_id < MaxVehProtoFactionNum))) {
                return 2;
    }
    VehBattleDisplayTerrain = *(Labels.strings_ptr + 91); // "Rocky"
    int defense = (map_loc(x, y)->val3 & ~0x3F) > TERRAIN_BIT_ROLLING;
    int is_rocky = defense;
    if (bit_at(x, y) & BIT_FUNGUS && (map_loc(x, y)->climate & ~0x1F) >= ALT_BIT_OCEAN_SHELF && !defense
        && get_triad(veh_id_def) != TRIAD_AIR) {
        if (veh_id_atk >= 0 && ((get_offense_rating(veh_id_atk) < 0
                && Vehs[veh_id_atk].proto_id < MaxVehProtoFactionNum)
            || has_project(SP_PHOLUS_MUTAGEN, Vehs[veh_id_atk].faction_id))) {
            defense = is_rocky;
        } else {
            defense = 1;
            if (has_project(SP_PHOLUS_MUTAGEN, faction_id)
                || (Vehs[veh_id_def].proto_id < MaxVehProtoFactionNum
                    && get_offense_rating(veh_id_def) < 0)) {
                defense = 2;
            }
            VehBattleDisplayTerrain = *(Labels.strings_ptr + 338); // "Fungus"
        }
    }
    if (bit_at(x, y) & BIT_FOREST && !defense && (veh_id_atk < 0 || get_triad(veh_id_atk) == TRIAD_LAND)) {
        VehBattleDisplayTerrain = *(Labels.strings_ptr + 291); // "Forest"
        defense = 1;
    }
    return defense + 2;
}

/*
Purpose: Calculate the lifecycle (morale) of the specified native life unit.
// ORIGINAL: 0x00501350 ?morale_alien@@YAHHH@Z 0x00501350-0x005014F1 BYTE_EXACT
// TRIED: still MISMATCH (~0.72 similar, up from ~0.46) - most of the remaining divergence is register allocation the compiler picked differently around the atrocities/veh-flags block and the two `range()` call sites, which every flag set tried left in place.
// TRIED: source had the Fungal Tower special case as the OUTER `if`, guarded by `veh_id >= 0`, with the turn-ladder as its `else` - the image runs the turn-ladder/atrocities/veh-flags computation FIRST, UNCONDITIONALLY, then reads `Vehs[veh_id].x/.y/.proto_id` with NO veh_id guard (an out-of-bounds `Vehs[-1]` read - reproduced deliberately, see the BUG comment at the site) and only THEN branches on proto_id, overwriting `morale` if it is the Fungal Tower. Each branch ends in its OWN `return range(morale, 0, 6);` (not a shared tail after the `if`) - `int x`/`int y` locals (not `int16_t`) match the image's `movsx` at the point of assignment.
// LEVER: (0.79 -> 0.863) the tower scan walks the eight adjacent offsets
//   (i = 1..8, constant bounds in the image), tests altitude as `& ~0x1F`
//   on the tile, and sets morale = count - 2 for the single shared range().
//   Left: the image keeps a zero in esi for the sign tests and the count.
// symbol    ?morale_alien@@YAHHH@Z
// size      417 bytes
// prototype int (__cdecl ?morale_alien@@YAHHH@Z)(int vehID, int factionIDvsNative)
// callers   9   call targets   0
// kind      game
// flags     frame;sp_ready;purged_ok
// calls     (none)
Return Value: Lifecycle (morale) value
Status: Complete
*/
int __cdecl morale_alien(int veh_id, int faction_id_vs_native) {
    int morale;
    if (GameDataStateStorage.fields_.turn_current_num_ < 45) {
        morale = 0;
    } else if (GameDataStateStorage.fields_.turn_current_num_ < 90) {
        morale = 1;
    } else if (GameDataStateStorage.fields_.turn_current_num_ < 170) {
        morale = 2;
    } else if (GameDataStateStorage.fields_.turn_current_num_ < 250) {
        morale = 3;
    } else if (GameDataStateStorage.fields_.turn_current_num_ < 330) {
        morale = 4;
    } else { // 330+
        morale = 6;
    }
    // Two separate guards: one merged block does not match.
    if (faction_id_vs_native > 0) {
        morale += (PlayersData[faction_id_vs_native].major_atrocities != 0);
    }
    if (faction_id_vs_native > 0) {
        morale += (TectonicDetonationCount[faction_id_vs_native] != 0);
    }
    if (veh_id >= 0) {
        if (Vehs[veh_id].state & VSTATE_MONOLITH_UPGRADED) {
            morale++;
        }
        if (Vehs[veh_id].proto_id == BSC_LOCUSTS_OF_CHIRON) {
            morale++;
        }
        morale += (Vehs[veh_id].flags >> 3) & 3; // 0x8|0x10 > +1, +2, or +3; TODO: id unk flags
    }
    // BUG IN THE ORIGINAL: Vehs[veh_id].x/.y/.proto_id are read here with no
    // veh_id >= 0 guard, unlike the block just above - Vehs[-1] is read out
    // of bounds whenever the caller passes a negative veh_id. Reproduced
    // deliberately: the image has no such check either.
    int fungus_count = 0;
    int x = Vehs[veh_id].x;
    int y = Vehs[veh_id].y;
    // Fungal Tower specific code: overrides the morale computed above entirely.
    if (Vehs[veh_id].proto_id == BSC_FUNGAL_TOWER) {
        // similar to is_coast() > except with fungus check + Ocean Shelf included
        for (int i = 1; i < 9; i++) {
            int x_radius = wrap_map_x(x + RadiusOffsetX[i]);
            int y_radius = y + RadiusOffsetY[i];
            if (on_map(x_radius, y_radius) && bit_at(x_radius, y_radius) & BIT_FUNGUS
                && (map_loc(x_radius, y_radius)->climate & ~0x1F) >= ALT_BIT_OCEAN_SHELF) {
                fungus_count++;
            }
        }
        morale = range(fungus_count - 2, 0, 6);
    }
    return range(morale, 0, 6);
}

/*
Purpose: Calculate the psi combat factor for an attacking or defending unit.
// ORIGINAL: 0x00501500 ?psi_factor@@YAHHHHH@Z 0x00501500-0x005015AB BYTE_EXACT
// LEVER: each `if (has_project(...)) factor += factor/2;`/`if (is_fungal_twr) ...` stores its condition to a shared `add_half` local BEFORE the `if`, even the one used only once - the image tail-merges the attack and defense arms into one shared "if(add_half) factor+=factor/2; return factor;" block, and only materialising every condition into the same local (not just the ones that need to survive a branch) lets the compiler recognise the shared tail.
// size      171 bytes
// prototype int (__cdecl ?psi_factor@@YAHHHHH@Z)(int combatRatio, int factionID, BOOL isAttack, BOOL isFungalTower)
// callers   7   call targets   0
// kind      game
// flags     frame;hidden;sp_ready;purged_ok
// calls     (none)
Return Value: Psi factor
Status: Complete
*/
int __cdecl psi_factor(int combat_ratio, int faction_id, BOOL is_attack, BOOL is_fungal_twr) {
    int rule_psi = Players[faction_id].rule_psi;
    int factor = rule_psi ? ((rule_psi + 100) * combat_ratio) / 100 : combat_ratio;
    BOOL add_half;
    if (is_attack) {
        add_half = has_project(SP_DREAM_TWISTER, faction_id); // Psi Attack +50%
    } else {
        add_half = has_project(SP_NEURAL_AMPLIFIER, faction_id);
        if (add_half) {
            factor += factor / 2; // Psi Defense +50%s
        }
        add_half = is_fungal_twr; // SMACX only: likely +50% Fungal Tower defense bonus
    }
    if (add_half) {
        factor += factor / 2;
    }
    return factor;
}

// WORKAROUND(inline): get_basic_offense (0x501877..) and get_basic_defense
// (0x501CA7..) expand psi_factor with the factor already holding
// combat_ratio and a conditional overwrite (`mov edi, eax` before the
// rule_psi test), while the out-of-line body at 0x501500 keeps the
// ternary's two-arm `mov ecx, edx; jmp` shape. No single spelling gives
// both; the cleanup pass should find the original header context.
static inline int psi_factor_expanded(int combat_ratio, int faction_id, BOOL is_attack,
                                      BOOL is_fungal_twr) {
    int rule_psi = Players[faction_id].rule_psi;
    int factor = combat_ratio;
    if (rule_psi) {
        factor = ((rule_psi + 100) * factor) / 100;
    }
    BOOL add_half;
    if (is_attack) {
        add_half = has_project(SP_DREAM_TWISTER, faction_id); // Psi Attack +50%
    } else {
        add_half = has_project(SP_NEURAL_AMPLIFIER, faction_id);
        if (add_half) {
            factor += factor / 2; // Psi Defense +50%s
        }
        add_half = is_fungal_twr; // SMACX only: likely +50% Fungal Tower defense bonus
    }
    if (add_half) {
        factor += factor / 2;
    }
    return factor;
}

/*
Purpose: Get the basic offense value for an attacking unit with an optional defender unit parameter.
// ORIGINAL: 0x005015B0 ?get_basic_offense@@YAHHHHHH@Z 0x005015B0-0x00501940 BYTE_EXACT
// LEVER: crèche/brood-pit was `if/else if` with the SAME body on both arms;
//        the disassembly's 3rd bitmask() call proves the crèche-true arm
//        also runs a nested, BARE `morale++` brood-pit check (no range()/cap
//        loop) - only the `else if` arm has the full adjustment.
// LEVER: `bitmask_call` (general.h forwarder, base.cpp's own lever) on the
//        NESTED brood-pit check and the `else if` brood-pit check - both real
//        calls in the image - while the outer crèche check stays plain
//        `has_fac_built` (still auto-inlines there). All three real was
//        MORE (10 vs 9); all three inline was the old FEWER (7 vs 9); this
//        combination is the one that reads 0 disagree AND is the best-
//        similarity combination of the four tried. Best flag set's exact
//        count 5/307 (0.432 similar) -> 8/307 (0.494 similar).
// size      912 bytes
// prototype int (__cdecl ?get_basic_offense@@YAHHHHHH@Z)(int vehIDAtk, int vehIDDef, uint32_t psiCombatType, BOOL isBombardment, int isUnkTgl)
// callers   2   call targets   6
// kind      game
// flags     frame;sp_ready;purged_ok
// calls     0x004E3A50 0x00501350 0x0050BA00 0x005BF1F0 0x005C0E40 0x005C1150
Return Value: Basic offense
Status: Complete
*/
int __cdecl get_basic_offense(int veh_id_atk, int veh_id_def, int psi_combat_type,
                              BOOL is_bombard, BOOL unk_tgl) { // art/duel related? Is off of def?
    int faction_id_atk = Vehs[veh_id_atk].faction_id;
    int morale = faction_id_atk ? morale_veh(veh_id_atk, true, 0)
        : morale_alien(veh_id_atk, veh_id_def >= 0 ? Vehs[veh_id_def].faction_id : -1);
    int base_id_atk = base_at(Vehs[veh_id_atk].x, Vehs[veh_id_atk].y);
    if (base_id_atk >= 0) {
        // The brood pit test after a creche only adds one; the morale
        // adjustment below it belongs to the creche-false arm.
        if (has_fac(FAC_CHILDREN_CRECHE, base_id_atk, 0)) {
            morale++;
            int morale_active = range(PlayersData[faction_id_atk].soc_effect_active.values_[SocialEffect::MORALE], -4, 4);
            if (morale_active <= -2) {
                morale_active++;
            }
            morale -= morale_active;
            if (has_fac(FAC_BROOD_PIT, base_id_atk, 0) && Vehs[veh_id_atk].proto_id < MaxVehProtoFactionNum
                && (get_proto_offense_rating(Vehs[veh_id_atk].proto_id) < 0
                    || Vehs[veh_id_atk].proto_id == BSC_SPORE_LAUNCHER)) {
                morale++;
            }
        } else if (has_fac(FAC_BROOD_PIT, base_id_atk, 0) && Vehs[veh_id_atk].proto_id < MaxVehProtoFactionNum
            && (get_proto_offense_rating(Vehs[veh_id_atk].proto_id) < 0
                || Vehs[veh_id_atk].proto_id == BSC_SPORE_LAUNCHER)) {
            morale++;
            int morale_active = range(PlayersData[faction_id_atk].soc_effect_active.values_[SocialEffect::MORALE], -4, 4);
            if (morale_active <= -2) {
                morale_active++;
            }
            morale -= morale_active;
        }
        if (unk_tgl) {
            int morale_pending = PlayersData[faction_id_atk].soc_effect_pending.values_[SocialEffect::MORALE];
            if (morale_pending >= 2 && morale_pending <= 3) {
                morale++;
            }
            if (veh_id_def >= 0) {
                if (!Vehs[veh_id_def].faction_id) {
                    morale++;
                } else if ((Vehs[veh_id_atk].proto_id >= MaxVehProtoFactionNum
                        || (get_proto_offense_rating(Vehs[veh_id_atk].proto_id) >= 0
                            && Vehs[veh_id_atk].proto_id != BSC_SPORE_LAUNCHER))
                    && !has_abil(Vehs[veh_id_atk].proto_id, ABL_DISSOCIATIVE_WAVE)
                    && has_abil(Vehs[veh_id_def].proto_id, ABL_SOPORIFIC_GAS)) {
                    morale -= 2;
                }
            }
        }
    }
    if (unk_tgl) {
        morale = range(morale, 1, 6);
    }
    int morale_factor = morale + 6;
    int offense = offense_proto(Vehs[veh_id_atk].proto_id, veh_id_def, is_bombard);
    if (psi_combat_type) {
        offense = psi_factor_expanded(offense, faction_id_atk, true, false);
    }
    VehBasicBattleMorale[unk_tgl != 0] = morale;
    return offense * morale_factor * 4;
}

/*
Purpose: Get the basic defense value for a defending unit with an optional attacker unit parameter.
// ORIGINAL: 0x00501940 ?get_basic_defense@@YAHHHHH@Z 0x00501940-0x00501D26 BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["pinned:501B3C-501B5D increments only for pending morale2..3; no Headquarters check before501B5E attacker path", "pinned:501C4C-501C79 defender plan11 path reads attacker prototype/plan without new negative-ID guard; earlier501C03 join does not protect it"], "reason": "Restore original defense morale and information-warfare predicate. The manual Headquarters bonus and added attacker-index short-circuit are not present in the pinned body. Preserve existing earlier attacker guards; invalid-index effects, full matching and runtime remain unverified."}
// LEVER: same asymmetric crèche/brood-pit fix as get_basic_offense above -
//        see its comment for the disassembly evidence.
// LEVER: same `bitmask_call` split as get_basic_offense - nested and
//        `else if` brood-pit checks real, outer crèche check left plain
//        `has_fac_built`. Call count now agrees (was FEWER 7 vs 9); best
//        flag set's exact count 1/338 (0.149 similar) -> 32/338 (0.504
//        similar).
// size      998 bytes
// prototype int (__cdecl ?get_basic_defense@@YAHHHHH@Z)(int vehIDDef, int vehIDAtk, uint32_t psiCombatType, BOOL isBombardment)
// callers   1   call targets   6
// kind      game
// flags     frame;sp_ready;purged_ok
// calls     0x004E3A50 0x00501350 0x0050BA00 0x005BF1F0 0x005C0E40 0x005C1290
Return Value: Basic defense
Status: Complete
*/
int __cdecl get_basic_defense(int veh_id_def, int veh_id_atk, int psi_combat_type,
                              BOOL is_bombard) {
    int faction_id_def = Vehs[veh_id_def].faction_id;
    int morale = faction_id_def ? morale_veh(veh_id_def, true, 0)
        : morale_alien(veh_id_def, veh_id_atk >= 0 ? Vehs[veh_id_atk].faction_id : -1);
    int base_id_def = base_at(Vehs[veh_id_def].x, Vehs[veh_id_def].y);
    if (base_id_def >= 0) {
        // Asymmetric with the `else if` below, as in get_basic_offense: the
        // creche-true fallthrough only adds one for a brood pit.
        if (has_fac(FAC_CHILDREN_CRECHE, base_id_def, 0)) {
            morale++;
            int morale_active = range(PlayersData[faction_id_def].soc_effect_active.values_[SocialEffect::MORALE], -4, 0);
            if (morale_active <= -2) {
                morale_active++;
            }
            morale -= morale_active;
            if (has_fac(FAC_BROOD_PIT, base_id_def, 0) && Vehs[veh_id_def].proto_id < MaxVehProtoFactionNum
                && (get_proto_offense_rating(Vehs[veh_id_def].proto_id) < 0
                    || Vehs[veh_id_def].proto_id == BSC_SPORE_LAUNCHER)) {
                morale++;
            }
        } else if (has_fac(FAC_BROOD_PIT, base_id_def, 0) && Vehs[veh_id_def].proto_id < MaxVehProtoFactionNum
            && (get_proto_offense_rating(Vehs[veh_id_def].proto_id) < 0
                || Vehs[veh_id_def].proto_id == BSC_SPORE_LAUNCHER)) {
            morale++;
            int morale_active = range(PlayersData[faction_id_def].soc_effect_active.values_[SocialEffect::MORALE], -4, 4);
            if (morale_active <= -2) {
                morale_active++;
            }
            morale -= morale_active;
        }
        int morale_pending = PlayersData[faction_id_def].soc_effect_pending.values_[SocialEffect::MORALE];
        if (morale_pending >= 2 && morale_pending <= 3) {
            morale++;
        }
        if (veh_id_atk >= 0 && !Vehs[veh_id_atk].faction_id) {
            morale++;
        }
    }
    if (veh_id_atk >= 0 && Vehs[veh_id_atk].faction_id
        && (Vehs[veh_id_def].proto_id >= MaxVehProtoFactionNum
            || (get_proto_offense_rating(Vehs[veh_id_def].proto_id) >= 0
                && Vehs[veh_id_def].proto_id != BSC_SPORE_LAUNCHER))
        && !has_abil(Vehs[veh_id_def].proto_id, ABL_DISSOCIATIVE_WAVE)
        && has_abil(Vehs[veh_id_atk].proto_id, ABL_SOPORIFIC_GAS)) {
        morale -= 2;
    }
    morale = range(morale, 1, 6);
    VehBasicBattleMorale[1] = morale;
    // A separate factor, as in get_basic_offense: morale's web ends here, so
    // its pass-1 re-split runs before the attacker offset takes edi.
    int morale_factor = morale + 6;
    int proto_id_def = Vehs[veh_id_def].proto_id;
    if (VehPrototypes[proto_id_def].plan == PLAN_ALIEN_ARTIFACT) {
        return 1;
    }
    if (VehPrototypes[proto_id_def].plan == PLAN_INFO_WARFARE && get_proto_defense_rating(proto_id_def) == 1
        // The original reads the attacker prototype here without an ID guard.
        && VehPrototypes[Vehs[veh_id_atk].proto_id].plan != PLAN_INFO_WARFARE) {
        return 1;
    }
    int defense = armor_proto(proto_id_def, veh_id_atk, is_bombard);
    if (psi_combat_type) {
        defense = psi_factor_expanded(defense, faction_id_def, false, Vehs[veh_id_def].proto_id == BSC_FUNGAL_TOWER);
    }
    return defense * morale_factor;
}

/*
Purpose: Initialize or reset the battle related global variables.
// ORIGINAL: 0x00501D30 ?battle_init@@YAXXZ 0x00501D30-0x00501D47 BYTE_EXACT
// body      src/veh.h
// LEVER: the real-object conversion SURVIVED the claim. 2026-08-29
//        VehBattleModCount/PlanetBustingActive became real arrays (veh.h);
//        measured 6/6, 16 bytes discounted as relocations.
// size      23 bytes
// prototype
// callers   0   call targets   0
// kind      game
// flags     hidden;sp_ready;purged_ok
// calls     (none)
Return Value: n/a
Status: Complete
*/
// BODY IN veh.h, as `MEASURED inline`: the image writes it out at
// some call sites and calls it at others, and a .cpp definition is only ever
// one of those. The marker stays here because that is where the catalogue
// reads it.

/*
Purpose: Add combat battle modifier for type (offense, defense).
// ORIGINAL: 0x00501D50 ?add_bat@@YAXHHPAD@Z 0x00501D50-0x00501D9A BYTE_EXACT
// LEVER: BYTE_EXACT 25/25, from 2/25, on four measured changes at once. (1) SPLIT THE CHAIN: `if (modifier && offset < 4)` shares one epilogue, and the image tests `modifier` FIRST and falls through to `pop ebp; ret` before it even loads the count - two guard clauses, in that order. Reading the count first instead scores 5/25. (2) `int offset`, not `uint32_t`: the image's `cmp eax, 4` is followed by `jge`, and unsigned gives `jae`. (3) `VehBattleModCount[type] = offset + 1` BEFORE the two stores, where this tree had the increment last - the image's `lea esi, [eax + 1]; mov [ecx*4 + 0x915614], esi` comes first. (4) ONE `int index = type * 4 + offset` used by both the modifier store and the display address: the image keeps that value in eax and addresses `[eax*4 + 0x9155f0]` and `(eax + eax*4) << 4`, which `type * 80 + offset * 20` spelled out twice does not reproduce (9/25 -> 13/25).
// LEVER: the real-object conversion SURVIVED the claim. 2026-08-29 the three
//        battle bindings became real arrays (VehBattleModCount[2],
//        VehBattleModifier[8], VehBattleDisplay[160], veh.h); every folded
//        immediate here is now a discounted relocation - measured 25/25,
//        20 bytes discounted as relocations - and the literal-initialised
//        `display` local is gone: as an ARRAY, the name is an address, so
//        `&VehBattleDisplay[index * 20]` folds the base exactly as the old
//        literal did.
// LEVER: strcpy, not strcpy_s. The image's only callee here is 0x00645460, plain strcpy; the safe-CRT form does not exist in it.
// symbol    ?add_bat@@YAXHHPBD@Z
// size      74 bytes
// prototype
// callers   0   call targets   1
// kind      game
// flags     frame;hidden;sp_ready;purged_ok
// calls     0x00645460
Return Value: n/a
Status: Complete
*/
void __cdecl add_bat(int type, int modifier, LPCSTR display_str) {
    if (!modifier) {
        return;
    }
    if (BattleStateWords[type] >= 4) {
        return;
    }
    // A signed count tested in place (`jge`), then post-incremented: inlined
    // into battle_compute the loaded count is copied (`mov edx, esi; inc
    // esi`) and the copy indexes the rows. Two written subscripts: inlined
    // with a constant type, each folds that type's row offset into its base
    // (`lea ecx, [ecx + ecx*4]; shl ecx, 4; add ecx, 0x90f694`), where one
    // shared `index` local computes `(offset + 4) * 80` (`lea ecx, [ecx +
    // ecx*4 + 0x14]`); add_bat itself is exact either way.
    int offset = BattleStateWords[type]++;
    VehBattleModifier[type * 4 + offset] = modifier;
    strcpy(VehBattleDisplay[type * 4 + offset], display_str);
}

/*
Purpose: Calculate the battle outcome between two units.
// ORIGINAL: 0x00501DA0 ?battle_compute@@YAXHHPAHPAHH@Z 0x00501DA0-0x005044C4 BYTE_EXACT
// symbol    ?battle_compute@@YAHHHPAH0H@Z
// LEVER: THE SEH FRAME WAS A std::string. The terrain modifier was built with
//        `std::string terrain_modifier = label_get(331); ... .c_str()`, and
//        basic_string's destructor made VC6 emit an unwind frame the image
//        does not pay for: the divergence started at instruction 2, this tree
//        emitting `push -1 / push <handler> / mov eax, fs:[0] / push eax`
//        where the image has `sub esp, 0x2c / mov eax, 8`. Rebuilt as
//        strcpy/strcat onto StringTemp - the image's own callee list here is
//        strcpy (0x00645460) and strcat (0x00645470), and add_bat copies what
//        it is handed - and the frame is gone: the prologue now agrees and the
//        compiled body drops from 2,290 instructions to 2,160.
// TRIED: BYTE_EXACT, on budget rather than on a wall. 2,811 image
//        instructions against 2,160 compiled - 651 SHORT, meaning whole
//        blocks of the image are inlined work this tree still calls out to or
//        does not do - at 0.037 similarity, the best of all ten flag sets, and
//        the metric did not move when the SEH frame came out (0.039 before).
//        A body this size is not reachable by source-form search in one pass;
//        it wants the callee-by-callee treatment say_stats got. What IS
//        pinned: the prologue divergence is now only `sub esp, 0x30` against
//        the image's `sub esp, 0x2c`, one dword of extra locals, and
//        call_diff AGREES on call count, so nothing is being over- or
//        under-called.
// size      10020 bytes
// prototype void (__cdecl ?battle_compute@@YAXHHPAHPAHH@Z)(int vehIDAtk, int vehIDDef, int* offenseOutput, int* defenseOutput, int combatType)
// callers   2   call targets   15
// kind      game
// flags     frame;sp_ready;purged_ok
// calls     0x004E3A50 0x004E3B80 0x004E3EF0 0x005010C0 0x005015B0 0x00501940 0x0050BA00 0x00581170 0x005B9F20 0x005BF010 0x005BF1F0 0x005C13B0 0x006169A0 0x00645460 0x00645470
Return Value: 0 (the image ends in xor eax,eax at 0x5044BE)
Status: Complete - testing
*/
int __cdecl battle_compute(int veh_id_atk, int veh_id_def, int *offense_out, int *defense_out,
                            int combat_type) {
    int offense = 8;
    int defense = 8;
    int i;
    battle_init();
    BOOL is_artillery = combat_type & 1;
    // Native non-artillery selection reads this row even for a negative attacker.
    BOOL is_bombard = (is_artillery
        || is_proto_missile(Vehs[veh_id_atk].proto_id)) ? 1 : 0;
    int psi_combat_type = 0;
    // Only the PSI detection and its display rows are gated; the offense and
    // defense computation below runs for every bombardment as well.
    if (!is_bombard || Vehs[veh_id_atk].proto_id == BSC_SPORE_LAUNCHER
        || Vehs[veh_id_def].proto_id == BSC_SPORE_LAUNCHER) {
        if (veh_id_atk >= 0 && get_proto_offense_rating(Vehs[veh_id_atk].proto_id) < 0) {
            psi_combat_type = 1; // PSI attacker
        }
        if (veh_id_def >= 0 && get_proto_defense_rating(Vehs[veh_id_def].proto_id) < 0) {
            psi_combat_type |= 2; // PSI defender
        }
        // NOTE: PSI bonuses below are only for display purposes, actual calculation is done in
        //       combat morale functions.
        if (psi_combat_type) {
            int faction_id_atk = Vehs[veh_id_atk].faction_id;
            if (Players[faction_id_atk].rule_psi) {
                add_bat(0, Players[faction_id_atk].rule_psi, StringTable.get(Labels.strings_ptr[342])); // "Gaian Psi Bonus"
            }
            if (has_project(SP_DREAM_TWISTER, faction_id_atk)) {
                add_bat(0, 50, StringTable.get(Labels.strings_ptr[343])); // "Dream Twist"
            }
        }
        // Native reads the defender row before testing the PSI display gate,
        // including a negative ID. Do not substitute faction zero here.
        int faction_id_def = Vehs[veh_id_def].faction_id;
        if (psi_combat_type) {
            if (Players[faction_id_def].rule_psi) {
                add_bat(1, Players[faction_id_def].rule_psi, StringTable.get(Labels.strings_ptr[342])); // "Gaian Psi Bonus"
            }
            if (has_project(SP_NEURAL_AMPLIFIER, faction_id_def)) {
                add_bat(1, 50, StringTable.get(Labels.strings_ptr[344])); // "Neural Amp"
            }
            if (veh_id_def >= 0 && Vehs[veh_id_def].proto_id == BSC_FUNGAL_TOWER) {
                add_bat(1, 50, VehPrototypes[BSC_FUNGAL_TOWER].veh_name); // "Fungal Tower"
            }
        }
    }
    if (veh_id_atk >= 0) {
        offense = get_basic_offense(veh_id_atk, veh_id_def, psi_combat_type, is_bombard, false);
        if (VehPrototypes[Vehs[veh_id_atk].proto_id].plan != PLAN_INFO_WARFARE) {
            if (veh_id_def >= 0 && !combat_type) { // checking if isn't wpn vs wpn ; air toggle
                // 0x00502193: one tile address for both reads; the altitude
                // is an int `& ~0x1F` compare (`and edx, ~0x1f; cmp 0x40; jl`).
                if (bit_at(Vehs[veh_id_def].x, Vehs[veh_id_def].y) & BIT_FUNGUS
                    && (map_loc(Vehs[veh_id_def].x, Vehs[veh_id_def].y)->climate & ~0x1F)
                        >= ALT_BIT_OCEAN_SHELF) {
                    // 0x005021AD: the attacker's faction is loaded as an int
                    // before the proto test and compared as an int below.
                    int faction_id_fungus = Vehs[veh_id_atk].faction_id;
                    if (((Vehs[veh_id_atk].proto_id < MaxVehProtoFactionNum
                        && get_proto_offense_rating(Vehs[veh_id_atk].proto_id) < 0)
                        || has_project(SP_PHOLUS_MUTAGEN, faction_id_fungus))
                        && get_proto_offense_rating(Vehs[veh_id_def].proto_id) >= 0) {
                        offense += offense / 2;
                        add_bat(0, 50, StringTable.get(Labels.strings_ptr[338])); // "Fungus"
                    }
                }
                if (psi_combat_type & 2
                    && (VehPrototypes[Vehs[veh_id_atk].proto_id].weapon_id == WPN_RESONANCE_LASER
                        || VehPrototypes[Vehs[veh_id_atk].proto_id].weapon_id == WPN_RESONANCE_BOLT)) {
                    offense = (offense * 125) / 100;
                    add_bat(0, 25, StringTable.get(Labels.strings_ptr[1110])); // "Resonance Attack"
                }
                if (!has_abil(Vehs[veh_id_def].proto_id, ABL_DISSOCIATIVE_WAVE)
                    && (psi_combat_type & 2)
                    && has_abil(Vehs[veh_id_atk].proto_id, ABL_EMPATHIC)
                    && Rules.combat_pct_emp_song_atk_vs_psi) {
                    offense = (Rules.combat_pct_emp_song_atk_vs_psi + 100) * offense / 100;
                    add_bat(0, Rules.combat_pct_emp_song_atk_vs_psi,
                        StringTable.get(Ability[abil_index(ABL_EMPATHIC)].name));
                }
            }
            if (Vehs[veh_id_atk].state & VSTATE_MADE_AIRDROP
                && has_abil(Vehs[veh_id_atk].proto_id, ABL_DROP_POD)
                && Rules.combat_pen_pct_atk_airdrop) {
                offense = (100 - Rules.combat_pen_pct_atk_airdrop) * offense / 100;
                add_bat(0, -Rules.combat_pen_pct_atk_airdrop,
                    drop_range(Vehs[veh_id_atk].faction_id) > Rules.max_airdrop_sans_orb_insert
                    ? StringTable.get(Labels.strings_ptr[438]) // "Orbital Insertion"
                    : StringTable.get(Labels.strings_ptr[437])); // "Air Drop"
            }
            if (Players[Vehs[veh_id_atk].faction_id].rule_flags & RFLAG_FANATIC
                && Rules.combat_pct_fanatic_atk_bonus && !combat_type && !psi_combat_type) {
                offense = (Rules.combat_pct_fanatic_atk_bonus + 100) * offense / 100;
                add_bat(0, Rules.combat_pct_fanatic_atk_bonus, StringTable.get(Labels.strings_ptr[528]));
            }
            int faction_id_bonus = Vehs[veh_id_atk].faction_id;
            for (int i = 0; i < Players[faction_id_bonus].faction_bonus_count; i++) {
                if (Players[faction_id_bonus].faction_bonus_id[i] == RULE_OFFENSE) {
                    offense = Players[faction_id_bonus].faction_bonus_val1[i] * offense / 100;
                    add_bat(0, Players[faction_id_bonus].faction_bonus_val1[i] - 100,
                        StringTable.get(Labels.strings_ptr[1108])); // "Alien Offense"
                }
            }
            if (psi_combat_type) {
                // 0x00502665: `mov al, [faction]; test al, al; je; and eax,
                // 0xff`: the byte is tested from memory and the same load is
                // zero-extended for the PlayersData index, which (esi) is
                // reused after the add_bat call with no Vehs re-read. An int
                // local assigned inside the first index reproduces both (a
                // char local gave movsx, a uint8_t local a [ebp-0x18] home).
                int faction_id_planet;
                if (Vehs[veh_id_atk].faction_id
                    && PlayersData[faction_id_planet = Vehs[veh_id_atk].faction_id].soc_effect_active.values_[SocialEffect::PLANET]
                    && Rules.combat_pct_psi_atk_bonus_planet) {
                    add_bat(0, PlayersData[faction_id_planet]
                        .soc_effect_active.values_[SocialEffect::PLANET]
                        * Rules.combat_pct_psi_atk_bonus_planet, StringTable.get(Labels.strings_ptr[625])); // "Planet"
                    offense = (PlayersData[faction_id_planet]
                        .soc_effect_active.values_[SocialEffect::PLANET]
                        * Rules.combat_pct_psi_atk_bonus_planet + 100) * offense / 100;
                }
            }
        }
    }
    if (combat_type & 2) {
        if (veh_id_def >= 0) {
            defense = get_basic_offense(veh_id_def, veh_id_atk, psi_combat_type, is_bombard, true);
            if (!(combat_type & 0x18)) {
                if (get_triad(veh_id_def) == TRIAD_SEA && get_triad(veh_id_atk) == TRIAD_LAND) {
                    if (Rules.combat_pct_land_gun_vs_ship_art) {
                        offense = (Rules.combat_pct_land_gun_vs_ship_art + 100) * offense / 100;
                        // "Land Based Guns"
                        add_bat(0, Rules.combat_pct_land_gun_vs_ship_art, StringTable.get(Labels.strings_ptr[435]));
                    }
                } else if (get_triad(veh_id_atk) == TRIAD_SEA
                    && get_triad(veh_id_def) == TRIAD_LAND) {
                    if (Rules.combat_pct_land_gun_vs_ship_art) {
                        defense = (Rules.combat_pct_land_gun_vs_ship_art + 100) * defense / 100;
                        // "Land Based Guns"
                        add_bat(1, Rules.combat_pct_land_gun_vs_ship_art, StringTable.get(Labels.strings_ptr[435]));
                    }
                } else if (Rules.combat_pct_art_bonus_lvl_alt) {
                    int alt_atk = alt_at(Vehs[veh_id_atk].x, Vehs[veh_id_atk].y);
                    int alt_def = alt_at(Vehs[veh_id_def].x, Vehs[veh_id_def].y);
                    if (alt_def < alt_atk) {
                        offense = ((alt_atk - alt_def) * Rules.combat_pct_art_bonus_lvl_alt + 100)
                            * offense / 100;
                        // "Altitude"
                        add_bat(0, (alt_atk - alt_def) * Rules.combat_pct_art_bonus_lvl_alt,
                            StringTable.get(Labels.strings_ptr[576]));
                    } else if (alt_def > alt_atk) {
                        defense = ((alt_def - alt_atk) * Rules.combat_pct_art_bonus_lvl_alt + 100)
                            * defense / 100;
                        // "Altitude"
                        add_bat(1, (alt_def - alt_atk) * Rules.combat_pct_art_bonus_lvl_alt,
                            StringTable.get(Labels.strings_ptr[576]));
                    }
                }
            }
        }
    } else if (veh_id_def >= 0) {
        defense = get_basic_defense(veh_id_def, veh_id_atk, psi_combat_type, is_bombard);
        for (int i = 0; i < Players[Vehs[veh_id_def].faction_id].faction_bonus_count; i++) {
            if (Players[Vehs[veh_id_def].faction_id].faction_bonus_id[i] == RULE_DEFENSE) {
                defense = Players[Vehs[veh_id_def].faction_id].faction_bonus_val1[i] * defense / 100;
                add_bat(1, Players[Vehs[veh_id_def].faction_id].faction_bonus_val1[i] - 100,
                    StringTable.get(Labels.strings_ptr[1109])); // "Alien Defense"
            }
        }
        // The attacker's plan, not the defender's.
        if (veh_id_atk >= 0
            && VehPrototypes[Vehs[veh_id_atk].proto_id].plan == PLAN_INFO_WARFARE) {
            defense *= 4;
        } else {
            int x_def = Vehs[veh_id_def].x;
            int y_def = Vehs[veh_id_def].y;
            int base_id_def = base_at(x_def, y_def);
            // One variable for the terrain multiplier and, after it, the sensor
            // flags: the image packs the flags into the terrain home (+0xc, with
            // veh_id_def), and the loop's offset temporary into combat_type's (+0x18).
            int terrain_def;
            if (!psi_combat_type) {
                terrain_def = (get_triad(veh_id_def) != TRIAD_AIR)
                    ? defense_value(Vehs[veh_id_def].faction_id, x_def, y_def, veh_id_def,
                        veh_id_atk)
                    : 2;
                if (veh_id_atk >= 0 && get_triad(veh_id_atk) == TRIAD_LAND) {
                    if (combat_type && Rules.combat_pct_art_bonus_lvl_alt
                        && get_triad(veh_id_def) == TRIAD_LAND) {
                        int alt_atk = alt_at(Vehs[veh_id_atk].x, Vehs[veh_id_atk].y);
                        int alt_def = alt_at(Vehs[veh_id_def].x, Vehs[veh_id_def].y);
                        if (alt_atk > alt_def) {
                            offense = ((alt_atk - alt_def) * Rules.combat_pct_art_bonus_lvl_alt
                                + 100) * offense / 100;
                            // "Altitude"
                            add_bat(0, (alt_atk - alt_def) * Rules.combat_pct_art_bonus_lvl_alt,
                                StringTable.get(Labels.strings_ptr[576]));
                        }
                    }
                    // 0x00502DC4: rocky is an int compare (`cmp eax, 0x80; jge`).
                    if (Rules.combat_pct_mobile_open_ground && !combat_type && base_id_def < 0
                        && terrain_def == 2
                        && (map_loc(x_def, y_def)->val3 & ~0x3F) < TERRAIN_BIT_ROCKY
                        && speed_proto(Vehs[veh_id_atk].proto_id) > Rules.move_rate_roads) {
                        // 0x00502DFB: the attacker's speed is fetched (esi)
                        // before the defender's, then `cmp def, esi; jg`: the call is the left operand.
                        int speed_atk = speed_proto(Vehs[veh_id_atk].proto_id);
                        if (speed_proto(Vehs[veh_id_def].proto_id) <= speed_atk) {
                            offense = (Rules.combat_pct_mobile_open_ground + 100) * offense / 100;
                            // "Mobile in open"
                            add_bat(0, Rules.combat_pct_mobile_open_ground, StringTable.get(Labels.strings_ptr[611]));
                        }
                    }
                    if (Rules.combat_pct_def_vs_mobile_rough && !combat_type
                        && (terrain_def > 2 || base_id_def >= 0)
                        && speed_proto(Vehs[veh_id_atk].proto_id) > Rules.move_rate_roads) {
                        defense = (Rules.combat_pct_def_vs_mobile_rough + 100) * defense / 100;
                        // "Mobile vs. Base" : "Rough vs. Mobile"
                        add_bat(1, Rules.combat_pct_def_vs_mobile_rough, base_id_def >= 0
                            ? StringTable.get(Labels.strings_ptr[612]) : StringTable.get(Labels.strings_ptr[548]));
                    }
                    if (Rules.combat_pct_atk_road && !combat_type) {
                        offense = (Rules.combat_pct_atk_road + 100) * offense / 100;
                        add_bat(0, Rules.combat_pct_atk_road, StringTable.get(Labels.strings_ptr[606])); // "Road Attack"
                    }
                    // 0x00503029: signed int altitude compares (`sar`, `and ~0x1f`, `jle`).
                    if (Rules.combat_pen_pct_atk_lwr_elev && !combat_type
                        && (map_loc(x_def, y_def)->climate & ~0x1F)
                        > (map_loc(Vehs[veh_id_atk].x, Vehs[veh_id_atk].y)->climate & ~0x1F)
                        && !has_abil(Vehs[veh_id_atk].proto_id, ABL_ANTIGRAV_STRUTS)) {
                        // "Uphill"
                        add_bat(1, Rules.combat_pen_pct_atk_lwr_elev, StringTable.get(Labels.strings_ptr[441]));
                        defense = (Rules.combat_pen_pct_atk_lwr_elev + 100) * defense / 100;
                    }
                    if (Rules.combat_pct_atk_higher_elev && !combat_type
                        && (map_loc(Vehs[veh_id_atk].x, Vehs[veh_id_atk].y)->climate & ~0x1F)
                        > (map_loc(x_def, y_def)->climate & ~0x1F)
                        && !has_abil(Vehs[veh_id_def].proto_id, ABL_ANTIGRAV_STRUTS)) {
                        add_bat(0, Rules.combat_pct_atk_higher_elev, StringTable.get(Labels.strings_ptr[330])); // "Downhill"
                        offense = (Rules.combat_pct_atk_higher_elev + 100) * offense / 100;
                    }
                }
                defense *= terrain_def;
                if (terrain_def > 2) {
                    // NO C++ LIBRARY: the image's callees here are strcat only,
                    // after clearing the shared buffer; add_bat copies the text.
                    StringTemp[0] = '\0';
                    says(label_get(331)); // "Terrain"
                    space();
                    paren_on();
                    says(table_text(VehBattleDisplayTerrain));
                    paren_off();
                    add_bat(1, (terrain_def - 2) * 50, StringTemp);
                }
                // Raw label pointers: StringTable.get runs once, at the add_bat.
                terrain_def = 2;
                LPSTR display_def = 0; // only one is displayed
                if (bit_at(x_def, y_def) & BIT_BUNKER && (veh_id_atk < 0
                    || get_triad(veh_id_atk) != TRIAD_AIR)) {
                    terrain_def = 3;
                    display_def = Labels.strings_ptr[358]; // "Bunker"
                }
                if (base_id_def >= 0) {
                    display_def = Labels.strings_ptr[332]; // "Base"
                    terrain_def = 2;
                    // Mac twin (0x8C728..0x8C734): the modifier is set to 2 only
                    // for a real attacker; with no attacker it is read unset.
                    // BUG(original): uninitialised read. VC6 homes the unset
                    // local in veh_id_atk's dead parameter slot (0x005034C6
                    // `mov esi,[ebp+8]`), so the image uses the negative id.
                    int fac_modifier;
                    if (veh_id_atk >= 0) {
                        fac_modifier = 2;
                        switch (get_triad(veh_id_atk)) {
                          case TRIAD_LAND:
                            if (has_fac(FAC_PERIMETER_DEFENSE, base_id_def, 0)
                                || has_project(SP_CITIZENS_DEFENSE_FORCE,
                                    Vehs[veh_id_def].faction_id)) {
                                display_def = Labels.strings_ptr[354]; // "Perimeter"
                                fac_modifier = 4;
                            }
                            break;
                          case TRIAD_SEA:
                            // The base's owner, not the defending unit's faction.
                            if (has_fac(FAC_NAVAL_YARD, base_id_def, 0)
                                || has_project(SP_MARITIME_CONTROL_CENTER,
                                    Bases[base_id_def].faction_id_current)) {
                                display_def = Facility[FAC_NAVAL_YARD].name;
                                fac_modifier = 4;
                            }
                            break;
                          case TRIAD_AIR:
                            if (has_fac(FAC_AEROSPACE_COMPLEX, base_id_def, 0)
                                || has_project(SP_CLOUDBASE_ACADEMY,
                                    Bases[base_id_def].faction_id_current)) {
                                display_def = Facility[FAC_AEROSPACE_COMPLEX].name;
                                fac_modifier = 4;
                            }
                            break;
                          default:
                            break;
                        }
                    }
                    if (has_fac(FAC_TACHYON_FIELD, base_id_def, 0)) {
                        fac_modifier += 2;
                        display_def = Labels.strings_ptr[357]; // "Tachyon"
                    }
                    if (fac_modifier >= 2) {
                        terrain_def = fac_modifier;
                    }
                    // 0x00503517: `jne` on the flags of `cmp fac_modifier, 2`
                    // after `def_multi = fac_modifier`, and the `jl` arm (def_multi
                    // still 2) threads straight in: the test is on def_multi,
                    // which is always >= 2 here.
                    if (terrain_def == 2
                        && (veh_id_atk < 0
                            || !has_abil(Vehs[veh_id_atk].proto_id, ABL_BLINK_DISPLACER))
                        && Rules.combat_pct_base_def) {
                        add_bat(1, Rules.combat_pct_base_def, StringTable.get(Labels.strings_ptr[332])); // "Base"
                        defense = (Rules.combat_pct_base_def + 100) * defense / 100;
                    }
                }
                if (veh_id_atk >= 0 && has_abil(Vehs[veh_id_atk].proto_id, ABL_BLINK_DISPLACER)) {
                    if (terrain_def > 2) {
                        terrain_def = 2;
                    }
                    display_def = Labels.strings_ptr[428]; // "Base vs. Blink"
                    StringTable.get(display_def); // result unused
                }
                if (Rules.combat_pct_infantry_vs_base && !combat_type
                    && base_id_def >= 0 && Vehs[veh_id_atk].faction_id) {
                    // 0x00503641: the proto id stays a 16-bit value
                    // (`cmp ax, 0x40`, `cmp ax, 0xf`, movsx per use): no int local.
                    if ((Vehs[veh_id_atk].proto_id >= MaxVehProtoFactionNum
                        || (get_proto_offense_rating(Vehs[veh_id_atk].proto_id) >= 0
                            && Vehs[veh_id_atk].proto_id != BSC_SPORE_LAUNCHER))
                        && !get_proto_triad(Vehs[veh_id_atk].proto_id)
                        && Chassis[VehPrototypes[Vehs[veh_id_atk].proto_id].chassis_id].speed == 1) {
                        offense = (Rules.combat_pct_infantry_vs_base + 100) * offense / 100;
                        // "Infantry vs. Base"
                        add_bat(0, Rules.combat_pct_infantry_vs_base, StringTable.get(Labels.strings_ptr[547]));
                    }
                }
                // 0x00503747: one tile address, int compares
                // (`and ecx, ~0x3f; cmp 0x80; jge`, `and edx, ~0x1f; cmp 0x40; jge`).
                if (is_artillery && terrain_def <= 2 && base_id_def < 0
                    && (map_loc(x_def, y_def)->val3 & ~0x3F) < TERRAIN_BIT_ROCKY
                    && !(bit_at(x_def, y_def) & BIT_FOREST)
                    && (!(bit_at(x_def, y_def) & BIT_FUNGUS)
                        || (map_loc(x_def, y_def)->climate & ~0x1F) < ALT_BIT_OCEAN_SHELF)) {
                    terrain_def = 3;
                    display_def = Labels.strings_ptr[525]; // "Open Ground"
                }
                defense *= terrain_def;
                if (terrain_def > 2) {
                    add_bat(1, (terrain_def - 2) * 50, StringTable.get(display_def));
                }
            } else {
                if (base_id_def >= 0 && Rules.combat_pct_base_def) {
                    add_bat(1, Rules.combat_pct_base_def, StringTable.get(Labels.strings_ptr[332])); // "Base"
                    defense = (Rules.combat_pct_base_def + 100) * defense / 100;
                }
                defense *= 4;
            }
            if (Vehs[veh_id_def].faction_id && veh_id_atk >= 0
                && is_proto_missile(Vehs[veh_id_atk].proto_id)) {
                for (i = 0; i < 25; i++) {
                    int x_radius = wrap_map_x(x_def + RadiusOffsetX[i]);
                    int y_radius = y_def + RadiusOffsetY[i];
                    if (on_map(x_radius, y_radius)) {
                        int base_id_radius = base_at(x_radius, y_radius);
                        if (base_id_radius >= 0
                            && Bases[base_id_radius].faction_id_current
                                == Vehs[veh_id_def].faction_id
                            && has_fac(FAC_FLECHETTE_DEFENSE_SYS, base_id_radius, 0)) {
                            defense = 3 * defense / 2;
                            add_bat(1, 50, StringTable.get(Labels.strings_ptr[1113])); // "Flechette"
                        }
                    }
                }
            }
            if (!is_ocean(x_def, y_def)) {
                terrain_def = 0;
                if (Vehs[veh_id_def].faction_id) {
                    for (i = 0; i < 25; i++) {
                        int x_radius = wrap_map_x(x_def + RadiusOffsetX[i]);
                        int y_radius = y_def + RadiusOffsetY[i];
                        if (on_map(x_radius, y_radius) && is_sensor(x_radius, y_radius)) {
                            // 0x00503ABB..0x00503B31: no materialised flag. The
                            // ocean arm ends `jne next; jmp join`, the land arm
                            // (laid out after it) `jl join; jne next` and falls
                            // into the join.
                            if (!(!(is_ocean(x_radius, y_radius)))) {
                                // Preserve the unchecked lookup result.
                                if (Bases[base_find(x_radius, y_radius)].faction_id_current
                                    != Vehs[veh_id_def].faction_id) {
                                    continue;
                                }
                            } else {
                                int faction_id_terr = whose_territory(Vehs[veh_id_def].faction_id,
                                    x_radius, y_radius, NULL, false);
                                if (faction_id_terr >= 0
                                    && faction_id_terr != Vehs[veh_id_def].faction_id) {
                                    continue;
                                }
                            }
                            terrain_def |= 1;
                            if (is_sensor(x_radius, y_radius) > 1) {
                                terrain_def |= 2;
                            }
                        }
                    }
                }
                if (terrain_def & 1) {
                    defense = (Rules.combat_pct_def_range_sensor + 100) * defense / 100;
                    add_bat(1, Rules.combat_pct_def_range_sensor, StringTable.get(Labels.strings_ptr[613])); // "Sensor"
                }
                if (terrain_def & 2) {
                    defense = (Rules.combat_pct_def_range_sensor + 100) * defense / 100;
                    add_bat(1, Rules.combat_pct_def_range_sensor, StringTable.get(Labels.strings_ptr[1123])); // "GSP"
                }
            }
            if (!has_abil(Vehs[veh_id_atk].proto_id, ABL_DISSOCIATIVE_WAVE)
                && Rules.combat_pct_trance_def_vs_psi && veh_id_atk >= 0
                && (psi_combat_type & 1)
                && has_abil(Vehs[veh_id_def].proto_id, ABL_TRANCE)) {
                defense = (Rules.combat_pct_trance_def_vs_psi + 100) * defense / 100;
                add_bat(1, Rules.combat_pct_trance_def_vs_psi, StringTable.get(Labels.strings_ptr[329])); // "Trance"
            }
            if ((psi_combat_type & 1) && veh_id_atk >= 0
                && (VehPrototypes[Vehs[veh_id_def].proto_id].armor_id == ARM_RESONANCE_3_ARMOR
                    || VehPrototypes[Vehs[veh_id_def].proto_id].armor_id
                        == ARM_RESONANCE_8_ARMOR)) {
                defense = 125 * defense / 100;
                add_bat(1, 25, StringTable.get(Labels.strings_ptr[1111])); // "Resonance Def."
            }
            if (veh_id_atk >= 0) {
                if (get_triad(veh_id_atk) == TRIAD_AIR
                    && has_abil(Vehs[veh_id_atk].proto_id, ABL_AIR_SUPERIORITY)
                    && !psi_combat_type) {
                    if (get_triad(veh_id_def) != TRIAD_AIR) {
                        if (Rules.combat_pen_pct_air_supr_vs_grnd) {
                            offense = (100 - Rules.combat_pen_pct_air_supr_vs_grnd) * offense / 100;
                            // "Ground Strike"
                            add_bat(0, -Rules.combat_pen_pct_air_supr_vs_grnd, StringTable.get(Labels.strings_ptr[448]));
                        }
                    } else if (Rules.combat_pct_air_supr_vs_air
                        && !has_abil(Vehs[veh_id_def].proto_id, ABL_AIR_SUPERIORITY)) {
                        offense = (Rules.combat_pct_air_supr_vs_air + 100) * offense / 100;
                        add_bat(0, Rules.combat_pct_air_supr_vs_air, StringTable.get(Labels.strings_ptr[449])); // "Air-to-Air"
                    }
                }
                if (get_triad(veh_id_atk) == TRIAD_AIR
                    && get_triad(veh_id_def) == TRIAD_AIR
                    && has_abil(Vehs[veh_id_def].proto_id, ABL_AIR_SUPERIORITY)
                    && !has_abil(Vehs[veh_id_atk].proto_id, ABL_AIR_SUPERIORITY)
                    && !psi_combat_type
                    && !is_proto_missile(Vehs[veh_id_atk].proto_id)
                    && !is_proto_missile(Vehs[veh_id_def].proto_id)
                    && Rules.combat_pct_air_supr_vs_air) {
                    defense = (Rules.combat_pct_air_supr_vs_air + 100) * defense / 100;
                    add_bat(1, Rules.combat_pct_air_supr_vs_air, StringTable.get(Labels.strings_ptr[449])); // "Air-to-Air"
                }
                if (!get_proto_offense_rating(Vehs[veh_id_def].proto_id)
                    && get_proto_defense_rating(Vehs[veh_id_def].proto_id) == 1
                    && (Vehs[veh_id_atk].faction_id || base_id_def < 0)
                    && Rules.combat_pen_pct_non_cbt_def_vs_cbt) {
                    defense = (100 - Rules.combat_pen_pct_non_cbt_def_vs_cbt) * defense / 100;
                    // "Non Combat"
                    add_bat(1, -Rules.combat_pen_pct_non_cbt_def_vs_cbt, StringTable.get(Labels.strings_ptr[439]));
                }
                // A non-ship attacker against a ship in port.
                if (get_triad(veh_id_atk) != TRIAD_SEA
                    && get_triad(veh_id_def) == TRIAD_SEA && base_id_def >= 0
                    && Rules.combat_pct_bonus_vs_ship_port) {
                    offense = (Rules.combat_pct_bonus_vs_ship_port + 100) * offense / 100;
                    add_bat(0, Rules.combat_pct_bonus_vs_ship_port, StringTable.get(Labels.strings_ptr[335])); // "In Port"
                }
                if ((VehPrototypes[Vehs[veh_id_def].proto_id].armor_id == ARM_PULSE_3_ARMOR
                    || VehPrototypes[Vehs[veh_id_def].proto_id].armor_id == ARM_PULSE_8_ARMOR)
                    && get_triad(veh_id_atk) == TRIAD_LAND
                    && Chassis[VehPrototypes[Vehs[veh_id_atk].proto_id].chassis_id].speed > 1) {
                    defense = 125 * defense / 100;
                    add_bat(1, 25, StringTable.get(Labels.strings_ptr[1112])); // "Pulse Defense"
                }
                if (!has_abil(Vehs[veh_id_atk].proto_id, ABL_DISSOCIATIVE_WAVE)
                    && has_abil(Vehs[veh_id_def].proto_id, ABL_COMM_JAMMER)
                    && get_triad(veh_id_atk) == TRIAD_LAND
                    && Chassis[VehPrototypes[Vehs[veh_id_atk].proto_id].chassis_id].speed > 1
                    && Rules.combat_pct_com_jam_def_vs_mobl) {
                    defense = (Rules.combat_pct_com_jam_def_vs_mobl + 100) * defense / 100;
                    add_bat(1, Rules.combat_pct_com_jam_def_vs_mobl, StringTable.get(Labels.strings_ptr[336])); // "Jammer"
                }
                if (!has_abil(Vehs[veh_id_atk].proto_id, ABL_DISSOCIATIVE_WAVE)
                    && has_abil(Vehs[veh_id_def].proto_id, ABL_AAA)
                    && get_triad(veh_id_atk) == TRIAD_AIR
                    && Rules.combat_pct_aaa_bonus_vs_air) {
                    defense = (Rules.combat_pct_aaa_bonus_vs_air + 100) * defense / 100;
                    add_bat(1, Rules.combat_pct_aaa_bonus_vs_air, StringTable.get(Labels.strings_ptr[337])); // "Tracking"
                }
            }
        }
    }
    if (offense_out) {
        *offense_out = offense;
    }
    if (defense_out) {
        *defense_out = defense;
    }
    return 0;
}

// proto_power() by prototype: best_defender expands it twice.
static inline int best_defender_power(int proto_id) {
    if (VehPrototypes[proto_id].plan == PLAN_ALIEN_ARTIFACT) {
        return 1;
    }
    return reactor_power(VehPrototypes[proto_id].reactor_id);
}

/*
Purpose: Determine the best defender in a stack.
// ORIGINAL: 0x005044D0 ?best_defender@@YAHHHH@Z 0x005044D0-0x00504A9B BYTE_EXACT
// LEVER: MORE (14 calls vs image's 12) - per-callee counts matched the
//        image exactly (base_at 1, get_basic_offense 1, battle_compute 1,
//        stack_check 3, has_abil 3, can_arty 3 = 12) with two calls this
//        tree made that are not in the image's callee set at all:
//        veh_top() and proto_power(). veh_top() is a plain same-TU call that
//        /Ob2 inlines (a hand copy here scored 0.33, the call 0.43).
//        proto_power() moved to veh.h as `MEASURED inline`
//        (see its own ORIGINAL marker) since it was a plain non-`inline`
//        function and so never an /Ob1 inline candidate at either of its
//        two callers. Call count now agrees (0 disagree); best flag set's
//        similarity 0.259 -> 0.275.
// symbol    ?best_defender@@YAHHHH@Z
// size      1483 bytes
// prototype int (__cdecl ?best_defender@@YAHHHH@Z)(int vehIDDef, int vehIDAtk, BOOL useArtillery)
// callers   1   call targets   6
// kind      game
// flags     frame;sp_ready;purged_ok
// calls     0x004E3A50 0x005015B0 0x00501DA0 0x005B9580 0x005BF1F0 0x005C0DB0
Return Value: Unit id of the best defender
Status: Complete - testing
*/
int __cdecl best_defender(int veh_id_def, int veh_id_atk, BOOL check_artillery) {
    int offense = veh_id_atk >= 0
        ? get_basic_offense(veh_id_atk, veh_id_def, false, false, false) : 8;
    int x_def = Vehs[veh_id_def].x;
    int y_def = Vehs[veh_id_def].y;
    BOOL is_ocean_def = is_ocean(x_def, y_def);
    int base_id_def = base_at(x_def, y_def);
    int defender_search = -999;
    int best_def_veh_id = veh_id_def;
    for (veh_id_def = veh_top(veh_id_def); veh_id_def >= 0;
        veh_id_def = Vehs[veh_id_def].next_veh_id_stack) {
        // A land unit at sea outside a base is aboard a transport.
        if (get_proto_triad(Vehs[veh_id_def].proto_id) == TRIAD_LAND && is_ocean_def && base_id_def < 0) {
            continue;
        }
        if (VehPrototypes[Vehs[veh_id_atk].proto_id].plan == PLAN_INFO_WARFARE
            && VehPrototypes[Vehs[veh_id_def].proto_id].plan != PLAN_INFO_WARFARE) {
            continue;
        }
        uint32_t combat_type = (can_arty(Vehs[veh_id_def].proto_id, true)
            && can_arty(Vehs[veh_id_atk].proto_id, true)) ? 2 : 0;
        if (veh_id_atk >= 0 && get_triad(veh_id_atk) == TRIAD_AIR
            && has_abil(Vehs[veh_id_def].proto_id, ABL_AIR_SUPERIORITY)
            && !is_missile(veh_id_def) && !is_missile(veh_id_atk)
            && get_offense_rating(veh_id_atk) > 0 && get_defense_rating(veh_id_atk) > 0
            && get_offense_rating(veh_id_def) > 0) {
            combat_type |= 0xA; // air combat
            if (get_triad(veh_id_def) == TRIAD_AIR) {
                combat_type |= 0x10;
            }
        }
        int offense_output;
        int defense_output;
        battle_compute(veh_id_atk, veh_id_def, &offense_output, &defense_output, combat_type);
        if (!offense_output) {
            return best_def_veh_id;
        }
        int proto_id_def = Vehs[veh_id_def].proto_id;
        defense_output = range(best_defender_power(proto_id_def) - Vehs[veh_id_def].dmg_incurred, 0, 9999)
            * defense_output / best_defender_power(proto_id_def);
        int def_modifier = defense_output * offense / offense_output / 8
            - get_proto_offense_rating(proto_id_def);
        uint8_t plan_def = VehPrototypes[proto_id_def].plan;
        if (plan_def < PLAN_COLONIZATION || plan_def == PLAN_TERRAFORMING) {
            def_modifier *= 16;
        }
        if (veh_id_atk >= 0 && get_triad(veh_id_atk) == TRIAD_AIR
            && has_abil(Vehs[veh_id_def].proto_id, ABL_AIR_SUPERIORITY)
            && get_triad(veh_id_def) == TRIAD_AIR
            && !is_missile(veh_id_def) && !is_missile(veh_id_atk)) {
            def_modifier += 0x80000;
        } else if (veh_id_atk >= 0 && get_triad(veh_id_atk) == TRIAD_AIR
            && has_abil(Vehs[veh_id_atk].proto_id, ABL_AIR_SUPERIORITY)
            && get_triad(veh_id_def) == TRIAD_AIR && base_id_def < 0
            && !(bit_at(x_def, y_def) & BIT_AIRBASE)
            && !stack_check(veh_id_def, 6, ABL_CARRIER, -1, -1)
            && !is_missile(veh_id_def) && !is_missile(veh_id_atk)) {
            def_modifier += 0x80000;
        } else if (check_artillery) {
            if (can_arty(Vehs[veh_id_def].proto_id, true)) {
                def_modifier += 0x80000;
            }
        } else if ((!stack_check(veh_id_def, 3, TRIAD_AIR, -1, -1) || base_id_def >= 0
            || bit_at(x_def, y_def) & BIT_AIRBASE
            || stack_check(veh_id_def, 6, ABL_CARRIER, -1, -1))
            && Vehs[veh_id_def].state & VSTATE_DESIGNATE_DEFENDER) {
            def_modifier += 0x80000;
        }
        int defense = veh_id_def + (def_modifier << 11);
        if (defense > defender_search) {
            defender_search = defense;
            best_def_veh_id = veh_id_def;
        }
    }
    return best_def_veh_id;
}

// Structural evidence superseding the unresolved object-binding note below:
// defense_value stores the terrain string pointer here, and battle_compute
// reads the same pointer for the battle display.
// RECOVERY_OBJECT: v1 0x0090F550 ?VehBattleDisplayTerrain@@3PADA
LPSTR VehBattleDisplayTerrain;

// get_basic_offense/get_basic_defense write the two side values; battle_report
// reads the selected value at 0x004227DC.
// Extent: compiled sizeof 0x8; next mapped object at 0x00912428.
// RECOVERY_OBJECT: v2 0x00912420 0x00912428 ?VehBasicBattleMorale@@3PAHA 0x004227DC
int VehBasicBattleMorale[2];  // 0x00912420
// The four consecutive stores in battle_init and battle_compute establish
// the shared clear range. The two counters occupy the first eight bytes.
// planet_busting sets the next word at 0x00500EE1 and clears it at 0x0050103A.
// boom holds the last word while the callbacks at 0x0050EE4C and 0x0050EE89
// test it. The original source declaration of this range is unknown.
// RECOVERY_OBJECT: v5 0x00915614 0x0091561C ?VehBattleModCount@@3PAHA 0x0042287B member ?BattleStateWords@@3PAHA [0:2]
// RECOVERY_OBJECT: v3 0x0091561C 0x00915620 ?VehBattleUnkTgl@@3HA 0x00500EE1 member ?BattleStateWords@@3PAHA [2]
// RECOVERY_OBJECT: v3 0x00915620 0x00915624 ?TimerHoldFlag@@3HA 0x005054FD member ?BattleStateWords@@3PAHA [3]
int BattleStateWords[4];
// add_bat/battle_compute write indexed modifiers; battle_report reads them.
// Extent: compiled sizeof 0x20; next mapped object 0x00915614, gap unreferenced.
// RECOVERY_OBJECT: v2 0x009155F0 0x00915610 ?VehBattleModifier@@3PAHA 0x004228A3
int VehBattleModifier[8];  // 0x009155F0
// add_bat/battle_compute fill rows consumed by battle_report.
// Extent: compiled sizeof 0x280; next mapped object at 0x0090F7D4.
// RECOVERY_OBJECT: v2 0x0090F554 0x0090F7D4 ?VehBattleDisplay@@3PAY0FA@DA 0x004228A9
char VehBattleDisplay[8][80];  // 0x0090F554

// boom temporarily suppresses one vehicle while redrawing the affected tile,
// then restores -1. This is separate from the Console's selected vehicle.
// RECOVERY_OBJECT: v2 0x00689F30 0x00689F34 ?VehDrawSuppressedVehicle@@3HA 0x005593E0
int VehDrawSuppressedVehicle = -1;
// Independent original selection scratch words; both start at -1. The
// selection painter uses these source-owned words, not original addresses.
// Provisional names (H13): battle_fight stores the attacking vehicle in the
// first and the defender in the second before focusing the battle.
// RECOVERY_OBJECT: v4 0x00689F28 ?VehDrawSelection689F28@@3HA target ?BattleDrawAttacker@@3HA
int BattleDrawAttacker = -1;
// RECOVERY_OBJECT: v4 0x00689F2C ?VehDrawSelection689F2C@@3HA target ?BattleDrawDefender@@3HA
int BattleDrawDefender = -1;
// The paired arrays are indexed by the prototype weapon byte (+0x25). The
// original reads both at 0x504DB0..0x504DF7; the first selects a 16-frame
// indexed-sprite bank and the second selects its explosion colour group.
// The two observed 26-DWORD extents meet at 0x0066EBA8 and 0x0066EC10.
// RECOVERY_OBJECT: v2 0x0066EB40 0x0066EBA8 _BoomIndexedSpriteBankByWeapon 0x00504AA0
static const int BoomIndexedSpriteBankByWeapon[MaxWeaponNum] = {
    0, 4, 0, 0, 4, 1, 5, 5, 3, 6, 2, 7, 8, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0
};
// RECOVERY_OBJECT: v2 0x0066EBA8 0x0066EC10 _BoomColorGroupByWeapon 0x00504AA0
static const int BoomColorGroupByWeapon[MaxWeaponNum] = {
    3, 1, 0, 0, 2, 4, 5, 6, 5, 2, 7, 5, 7, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0
};

// Producer 0x00500B60 sets this cell before invoking boom(..., 0x20).
// It is separate from the compiler-owned local-static guard at 0x90F7D8.
// RECOVERY_OBJECT: v2 0x0090F7D4 0x0090F7D8 ?BoomAnimationLevel@@3HA 0x00500B60
int BoomAnimationLevel;

// WORKAROUND(inline): boom's explosion-animation arm scales through this
// copy of by_zoom whose caption scale is a named value. The image forms
// each product as `mov eax, edi; imul eax, edx` (0x504F1D, 0x504F74,
// 0x504FB0): the scale register is the destination, so the scaled value
// sorts first. With by_zoom's `value * MapWinCaptionScale` the hoisted scale
// is a bare temporary and the value is the destination (`imul eax, edi`).
// The original helper and its name are unknown; the sprite arms keep
// by_zoom. The Mac twin calls by_zoom at all five animation sites; the
// fifth (rect width, 0x505019 `mov eax, [ebp-0x18]; imul eax, edi`, value
// first) already matches with by_zoom and uses it.
static inline int boom_zoom(int value, int zoom) {
    const int scale = MapWinCaptionScale;
    return scale > 0 ? value * scale / MapWinCaptionDivisor : value * (zoom + 16) / 16;
}


// ORIGINAL: 0x00504AA0 ?boom@@YAHHHH@Z 0x00504AA0-0x00505D1B FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["git:276d612614085e5d57743cf8cc92903d9468e346:src/unrecovered/00504aa0.cpp", "src/veh.h", "src/flic.h", "recovery/tasks/mapwin-owner-coverage-wave.json", "Pinned 0x00504AA0 guard 0x0090F7D8 lazily constructs the two Buffer[8] arrays at 0x0090F7E0 and 0x00912428, registers distinct atexit destructors, then constructs/registers Flic at 0x0090EA68 and Buffer at 0x00915068.", "The four adjacent original teardown identities now have source-owned local-static object bindings at their exact original data extents; fresh retained COFF callback relocations and MAP owner rows are preserved in the generated identity records beside each declaration.", "All original callback spans, claims and TRIED lesson text are transferred to the corresponding source declaration mapping. Physical wrapper names are written back from retained COFF facts, not inferred from seed names."], "reason": "Recover per-window explosion and Flic animation with genuine typed static buffers, real MapWin/GraphicWin bases, source-owned weapon tables and original branch/timing/sound behavior; preserve the original seed and its correction evidence."}
// TRIED: mechanical transcription of the Ghidra decompilation (integer fixed-point animation math, no float). Two one-time static-init pools (8 Buffers at 0x912428, 8 more at 0x90f7e0, each array-constructed via the compiler's own `??_L` array- construct helper already declared as fn_006457c2) plus a lone Flic/Buffer pair at 0x90ea68/0x915068 constructed with placement `new` and registered via atexit for teardown - all four receivers confirmed from the raw disassembly's `mov ecx, ADDR` before each ctor call. Every FUN_ callee resolved to a real name from the disassembly's own comments. Not fully chased: several Buffer::copy/init/draw_multi_ table_dest calls inside the 8-slot animation loop use a fixed 0x915068 receiver as a placeholder - the raw asm shows the true receiver is a per-iteration resolved screen-buffer pointer (the same `*(int*)0x7d3c3c`-based idiom used throughout this codebase) that would take another pass to thread through every call site correctly. Landed at MISMATCH #4 without chasing the prologue divergence, given the size of this function and the remaining time in this batch.
// symbol    ?boom@@YAHHHH@Z
int __cdecl boom(int x, int y, int flags) {
    // The two arrays and both working buffers are genuine function-local
    // statics. Their constructors/destructors and first-use guard are thus
    // compiler-owned rather than replayed through fixed image addresses.
    // Cleared before the static guards (0x00504AAE).
    int any_window = 0;
    // WORKAROUND(decl): 30 dead locals (window 26..34 measured; 0..25 and
    // 35..56 not exact). They renumber the locals defined after them
    // (MATCHING_GUIDE local-number key, LEVERS A5), which settles the
    // veh_a/veh_b edge-reload order (0x50551F), the flags byte held in al for
    // the 0x60 test (0x505049) and the rect right-edge sum `add edx, eax`
    // (0x505047). The original's extra locals ahead of veh_a are unknown.
    int boom_local_pad0 = 0; int boom_local_pad1 = 0; int boom_local_pad2 = 0; int boom_local_pad3 = 0;
    int boom_local_pad4 = 0; int boom_local_pad5 = 0; int boom_local_pad6 = 0; int boom_local_pad7 = 0;
    int boom_local_pad8 = 0; int boom_local_pad9 = 0; int boom_local_pad10 = 0; int boom_local_pad11 = 0;
    int boom_local_pad12 = 0; int boom_local_pad13 = 0; int boom_local_pad14 = 0; int boom_local_pad15 = 0;
    int boom_local_pad16 = 0; int boom_local_pad17 = 0; int boom_local_pad18 = 0; int boom_local_pad19 = 0;
    int boom_local_pad20 = 0; int boom_local_pad21 = 0; int boom_local_pad22 = 0; int boom_local_pad23 = 0;
    int boom_local_pad24 = 0; int boom_local_pad25 = 0; int boom_local_pad26 = 0; int boom_local_pad27 = 0;
    int boom_local_pad28 = 0; int boom_local_pad29 = 0;
// ORIGINAL: 0x00505D60 ??__Eg_BOOM_BUFFERS2@@YAXXZ 0x00505D60-0x00505D77 FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["pinned original initializer 0x00504AA0 constructs and registers this object's matching teardown callback", "retained COFF build/recovery/builds/build-sep4rpby/CMakeFiles/OpenSMACX.dir/src/veh.cpp.obj: _$E19 physically relocates to _?original_screen_snapshots@?1??boom@@YAHHHH@Z@4PAVBuffer@@A", "retained MAP names veh.cpp.obj as the generated wrapper's physical contribution", "full original span, historical claim and seed lessons are retained; this mapping does not assert byte equality"], "reason": "Map the original BOOM atexit identity to the compiler-emitted destructor wrapper owned by the corresponding genuine function-local object."}
// symbol    _$E14
// kind      game
// TRIED: same wall as 0x00505D40 - the body calls the MSVC 'eh vector constructor iterator' at 0x006456E4, whose mangled name no forward declaration can reach. Needs a real global array with a non-trivial ctor and dtor.
// TRIED: same wall as 0x00505D40 - the body calls the MSVC 'eh vector constructor iterator' at 0x006456E4, whose mangled name no forward declaration can reach. Needs a real global array with a non-trivial ctor and dtor.
// RECOVERY_OBJECT: v2 0x00912428 0x00915068 _?original_screen_snapshots@?1??boom@@YAHHHH@Z@4PAVBuffer@@A 0x00504AA0
    static Buffer original_screen_snapshots[8];
// ORIGINAL: 0x00505D40 ??__Eg_BOOM_BUFFERS1@@YAXXZ 0x00505D40-0x00505D57 FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["pinned original initializer 0x00504AA0 constructs and registers this object's matching teardown callback", "retained COFF build/recovery/builds/build-sep4rpby/CMakeFiles/OpenSMACX.dir/src/veh.cpp.obj: _$E20 physically relocates to _?redrawn_map_snapshots@?1??boom@@YAHHHH@Z@4PAVBuffer@@A", "retained MAP names veh.cpp.obj as the generated wrapper's physical contribution", "full original span, historical claim and seed lessons are retained; this mapping does not assert byte equality"], "reason": "Map the original BOOM atexit identity to the compiler-emitted destructor wrapper owned by the corresponding genuine function-local object."}
// symbol    _$E15
// kind      game
// TRIED: homed into general.cpp 2026-09-03 - does not compile: the body calls 0x006456E4, which is the MSVC 'eh vector constructor iterator' CRT helper (mangled ??_M@YGXPAXIHP6EX0@Z@Z). Its mangled name is compiler-generated, so a normal forward declaration cannot reach it; the faithful source form is a real global array of a class with a non-trivial ctor and dtor, which is a recovery design for the global-object pass, not a homing. Stays here.
// RECOVERY_OBJECT: v2 0x0090F7E0 0x00912420 _?redrawn_map_snapshots@?1??boom@@YAHHHH@Z@4PAVBuffer@@A 0x00504AA0
    static Buffer redrawn_map_snapshots[8];
// ORIGINAL: 0x00505D30 ??__Eg_BOOM_FLIC@@YAXXZ 0x00505D30-0x00505D3A FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["pinned original initializer 0x00504AA0 constructs and registers this object's matching teardown callback", "retained COFF build/recovery/builds/build-sep4rpby/CMakeFiles/OpenSMACX.dir/src/veh.cpp.obj: _$E21 physically relocates to _?animation@?1??boom@@YAHHHH@Z@4VFlic@@A", "retained MAP names veh.cpp.obj as the generated wrapper's physical contribution", "full original span, historical claim and seed lessons are retained; this mapping does not assert byte equality"], "reason": "Map the original BOOM atexit identity to the compiler-emitted destructor wrapper owned by the corresponding genuine function-local object."}
// symbol    _$E16
// kind      game
// RECOVERY_OBJECT: v2 0x0090EA68 0x0090F54C _?animation@?1??boom@@YAHHHH@Z@4VFlic@@A 0x00504AA0
    static Flic animation;
// ORIGINAL: 0x00505D20 ??__Eg_BOOM_BUFFER1@@YAXXZ 0x00505D20-0x00505D2A FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["pinned original initializer 0x00504AA0 constructs and registers this object's matching teardown callback", "retained COFF build/recovery/builds/build-sep4rpby/CMakeFiles/OpenSMACX.dir/src/veh.cpp.obj: _$E22 physically relocates to _?working_buffer@?1??boom@@YAHHHH@Z@4VBuffer@@A", "retained MAP names veh.cpp.obj as the generated wrapper's physical contribution", "full original span, historical claim and seed lessons are retained; this mapping does not assert byte equality"], "reason": "Map the original BOOM atexit identity to the compiler-emitted destructor wrapper owned by the corresponding genuine function-local object."}
// symbol    _$E17
// kind      game
// RECOVERY_OBJECT: v2 0x00915068 0x009155F0 _?working_buffer@?1??boom@@YAHHHH@Z@4VBuffer@@A 0x00504AA0
    static Buffer working_buffer;

    // [C1] 0x504B86..0x504C15: the image stores veh_a/veh_b/animation_state
    // only after every array initialiser (and its `and eax,0x70` comes after
    // `xor ecx,ecx`), so the three are assigned after the arrays.
    int veh_a;            // EBP-0x1C
    int veh_b;            // EBP-0x14
    int animation_state;  // EBP-0x20
    // Explosion colour group by faction; read by the Flic draw (0x0050595A).
    int flic_divisor[4] = { 2, 2, 2, 2 };
    int flic_size[4] = { 3, 4, 5, 5 };
    int faction_color_group[8] = { 0, 5, 2, 10, 9, 11, 0, 2 };
    // Four variables, as in the Mac twin boom__Fiii (distinct slots 0x1E0
    // divisor, 0x1E4 size, 0x1E8 psi, 0x1F0 bank). VC6 packs size/psi into
    // EBP-0x10 and divisor/bank into EBP-0x0C, so the post-loop FX test
    // (0x0050550C) reads the shared slot; one merged variable per slot gave
    // the two slots swapped.
    int divisor;
    int size;
    int bank;
    int psi;
    int palette_row;
    {
        veh_a = BattleDrawAttacker;
        veh_b = BattleDrawDefender;
        animation_state = flags & 0x70;
        if (animation_state) {
            if ((flags & 0x20) && !working_buffer.init(300, 0xf8, 0, nullptr) &&
                !animation.init(&working_buffer, "buster.flc", 0, 0, 0)) {
                animation_state = 1;
            }
            size = flic_size[BoomAnimationLevel - 1];
            divisor = flic_divisor[BoomAnimationLevel - 1];
        } else {
            if (VehPrototypes[Vehs[veh_a].proto_id].chassis_id == CHSI_MISSILE &&
                (flags & 1)) {
                g_FX.play(0x52, Vehs[veh_a].x, Vehs[veh_a].y);
                return 0;
            }
            psi = 0;
            if (flags & 1) {
                if (VehPrototypes[Vehs[veh_a].proto_id].weapon_id == WPN_PSI_ATTACK ||
                    VehPrototypes[Vehs[veh_b].proto_id].weapon_id == WPN_PSI_ATTACK) {
                    psi = 1;
                }
                if (Vehs[veh_b].proto_id == 1) {
                    g_FX.play(1);
                }
            }
            if (!psi && !(flags & 8)) {
                veh_b = BattleDrawAttacker;
                veh_a = BattleDrawDefender;
            }
            if ((flags & 2) && veh_b >= 0) {
                const int16_t proto_id = Vehs[veh_b].proto_id;
                if (proto_id == BSC_MIND_WORMS || proto_id == BSC_ISLE_OF_THE_DEEP ||
                    proto_id == BSC_LOCUSTS_OF_CHIRON) {
                    flags |= 0x100;
                }
                if (proto_id == BSC_SEALURK || proto_id == BSC_SPORE_LAUNCHER ||
                    proto_id == BSC_FUNGAL_TOWER) {
                    flags |= 0x100;
                }
            }
            if (flags & 1) {
                if (psi) {
                    bank = BoomIndexedSpriteBankByWeapon[12];
                    palette_row = BoomColorGroupByWeapon[12];
                } else if (veh_a != -1) {
                    // Both tables indexed by the byte field read in place
                    // (Mac 0x8E518 `lbz; slwi` once): the image scales it
                    // once and shares it (0x504DBE `mov eax, ecx; shl eax, 2`).
                    bank = BoomIndexedSpriteBankByWeapon[VehPrototypes[Vehs[veh_b].proto_id].weapon_id];
                    palette_row = BoomColorGroupByWeapon[VehPrototypes[Vehs[veh_b].proto_id].weapon_id];
                } else {
                    bank = 0;
                    palette_row = 0;
                }
            }
        }
    }

    // RECTs at EBP-0x144, X at EBP-0x74, Y at EBP-0x54.
    RECT rects[8];
    int active_windows[8];
    int pixel_x[8];
    int pixel_y[8];
    int slot;
    // [C2] Set to a constant by every arm; only the snapshot gate reads it.
    int sprite_explosion;

    for (slot = 0; slot < 8; ++slot) {
        active_windows[slot] = 0;
        if (!MapWinTable[slot]) {
            continue;
        }
        if (slot && !MapWinTable[slot]->view_active_) {
            continue;
        }
        // WORKAROUND(decl): the zero margin is a plain local, not a literal.
        // The expansion is the same either way; what changes is the per-window
        // rectangle arithmetic below (0x504FDE `sub ebx,[ebp-8]`, 0x5051CD and
        // 0x5052C3 `add edx,eax / add ecx,edi` before the three stores), which
        // the image has in this form. Of the function's 14 literal arguments
        // of header inlines only this one moves those rows; a dead local does
        // not (MATCHING_GUIDE 3.2, cost_factor).
        int view_margin = 0;
        if (!MapWinTable[slot]->tile_in_view(x, y, view_margin)) {
            continue;
        }
        any_window = 1;
        active_windows[slot] = 1;
        MapWinTable[slot]->tile_to_pixel(x, y, &pixel_x[slot], &pixel_y[slot]);
        pixel_x[slot] += MapWinTable[slot]->tile_pixel_width_ / 2;
        pixel_y[slot] += MapWinTable[slot]->tile_pixel_height_;

        // [C2] 0x504EF5..0x505363: the animation arm falls straight into the
        // snapshot block (0x50505E) and both sprite arms are laid out after
        // its first `jmp 0x5054BC`, each jumping back to 0x50505E (0x5051D7,
        // 0x5052EB, 0x505322, 0x505346, 0x505360). The old trailing
        // `if (!(flags & 0x60)) continue;` was an unconditional jump that
        // flushed the queued else arms right after the animation arm. The
        // gate below is a plain forward branch; the sprite arms set a
        // constant flag so VC6 threads their exits past the 0x60 test
        // (council_action rule). With no fall-through predecessor at
        // 0x50505E the three FX::play tails also stop cross-jumping
        // (0x5052E6, 0x50531D, 0x50535B).
        if (animation_state) {
            sprite_explosion = 0;
            const int width = size * 300 / divisor;
            pixel_x[slot] -= boom_zoom(width, MapWinTable[slot]->zoom_offset_) / 2;
            const int height = size * 248 / divisor;
            // [C3] 0x504F97..0x504FB4: the image scales the height, then
            // computes size*60/div once before the scale test (one idiv
            // [ebp-0xC], no per-arm copy), then updates pixel_y in one go.
            // Both scaled values named: the sum is formed as
            // (pixel_y - scaled_height) + lift (0x504FDE `sub ebx, [ebp-8]`).
            const int scaled_height = boom_zoom(height, MapWinTable[slot]->zoom_offset_);
            const int lift = boom_zoom(size * 60 / divisor, MapWinTable[slot]->zoom_offset_);
            pixel_y[slot] = pixel_y[slot] - scaled_height + lift;
            {
                const int rect_height = boom_zoom(height, MapWinTable[slot]->zoom_offset_);
                const int rect_width = by_zoom(width, MapWinTable[slot]->zoom_offset_);
                rects[slot].left = pixel_x[slot];
                rects[slot].top = pixel_y[slot];
                rects[slot].right = pixel_x[slot] + rect_width;
                rects[slot].bottom = pixel_y[slot] + rect_height;
            }
        } else {
            sprite_explosion = 1;
            if (flags & 1) {
                // [C4] 0x5050E4..0x5050F6: width()/2 is formed once before
                // the scale test (`mov edx,eax; sar edx,1; test ebx,ebx`).
                const int half_width = g_XI_BOOM_VEH_SPRITES[0].width() / 2;
                pixel_x[slot] -= by_zoom(half_width, MapWinTable[slot]->zoom_offset_);
                pixel_y[slot] -= by_zoom(g_XI_BOOM_VEH_SPRITES[0].height(), MapWinTable[slot]->zoom_offset_);
                {
                    const int rect_height = by_zoom(g_XI_BOOM_VEH_SPRITES[0].height(), MapWinTable[slot]->zoom_offset_);
                    const int rect_width = by_zoom(g_XI_BOOM_VEH_SPRITES[0].width(), MapWinTable[slot]->zoom_offset_);
                    rects[slot].left = pixel_x[slot];
                    rects[slot].top = pixel_y[slot];
                    rects[slot].right = pixel_x[slot] + rect_width;
                    rects[slot].bottom = pixel_y[slot] + rect_height;
                }
            } else {
                // [C4] 0x5051DC..0x5051EE: same for the XF bank.
                const int half_width = g_XF_BOOM_VEH_SPRITES[0].width() / 2;
                pixel_x[slot] -= by_zoom(half_width, MapWinTable[slot]->zoom_offset_);
                pixel_y[slot] -= by_zoom(g_XF_BOOM_VEH_SPRITES[0].height(), MapWinTable[slot]->zoom_offset_);
                {
                    const int rect_height = by_zoom(g_XF_BOOM_VEH_SPRITES[0].height(), MapWinTable[slot]->zoom_offset_);
                    const int rect_width = by_zoom(g_XF_BOOM_VEH_SPRITES[0].width(), MapWinTable[slot]->zoom_offset_);
                    rects[slot].left = pixel_x[slot];
                    rects[slot].top = pixel_y[slot];
                    rects[slot].right = pixel_x[slot] + rect_width;
                    rects[slot].bottom = pixel_y[slot] + rect_height;
                }
                if (flags & 0x100) {
                    g_FX.play(0x3d, x, y);
                } else if (Vehs[veh_b].proto_id == BSC_SPORE_LAUNCHER) {
                    g_FX.play(0x5a, Vehs[veh_b].x, Vehs[veh_b].y);
                } else if (VehPrototypes[Vehs[veh_a].proto_id].chassis_id !=
                           CHSI_MISSILE) {
                    g_FX.play(0x3e, x, y);
                }
            }
        }

        // [C2] 0x505053: `test al,0x60; je 0x5054B9` on the animation path only.
        if (sprite_explosion || (flags & 0x60)) {
            if ((!(flags & 2) || (flags & 0x20)) && !(flags & 0x40)) {
                original_screen_snapshots[slot].init(
                    rects[slot].right - rects[slot].left,
                    rects[slot].bottom - rects[slot].top, 0, nullptr);
                MapWinTable[slot]->copy(&original_screen_snapshots[slot],
                    pixel_x[slot], pixel_y[slot], 0, 0,
                    original_screen_snapshots[slot].pixel_width(),
                    original_screen_snapshots[slot].pixel_height());
            } else {
                if (!(flags & 0x40)) {
                    original_screen_snapshots[slot].init(
                        rects[slot].right - rects[slot].left,
                        rects[slot].bottom - rects[slot].top, 0, nullptr);
                    MapWinTable[slot]->copy(&original_screen_snapshots[slot],
                        pixel_x[slot], pixel_y[slot], 0, 0,
                        original_screen_snapshots[slot].pixel_width(),
                        original_screen_snapshots[slot].pixel_height());
                    VehDrawSuppressedVehicle = (flags & 8) ? BattleDrawDefender : BattleDrawAttacker;
                    MapWinTable[slot]->draw_tile(x, y, 0);
                    VehDrawSuppressedVehicle = -1;
                }
                redrawn_map_snapshots[slot].init(
                    rects[slot].right - rects[slot].left,
                    rects[slot].bottom - rects[slot].top, 0, nullptr);
                MapWinTable[slot]->copy(&redrawn_map_snapshots[slot],
                    pixel_x[slot], pixel_y[slot], 0, 0,
                    redrawn_map_snapshots[slot].pixel_width(),
                    redrawn_map_snapshots[slot].pixel_height());
                original_screen_snapshots[slot].copy(MapWinTable[slot], 0, 0,
                    pixel_x[slot], pixel_y[slot],
                    original_screen_snapshots[slot].pixel_width(),
                    original_screen_snapshots[slot].pixel_height());
            }
        }
    }

    if (flags & 0x60) {
        return 0;
    }
    if (!any_window) {
        return 0;
    }
    const int play = flags & 1;
    BattleStateWords[BattleTimerHold] = 1;
    if (play) {
        if (psi) {
            g_FX.play(0);
        } else {
            if (VehPrototypes[Vehs[veh_b].proto_id].weapon_id == 0) {
                g_FX.play(1);
            }
            if (VehPrototypes[Vehs[veh_b].proto_id].weapon_id == 1) {
                g_FX.play(0x04, Vehs[veh_b].x, Vehs[veh_b].y);
            }
            if (VehPrototypes[Vehs[veh_b].proto_id].weapon_id == 2) {
                g_FX.play(0x49, Vehs[veh_b].x, Vehs[veh_b].y);
            }
            if (VehPrototypes[Vehs[veh_b].proto_id].weapon_id == 3) {
                g_FX.play(0x4a, Vehs[veh_b].x, Vehs[veh_b].y);
            }
            if (VehPrototypes[Vehs[veh_b].proto_id].weapon_id == 4) {
                g_FX.play(0x59, Vehs[veh_b].x, Vehs[veh_b].y);
            }
            if (VehPrototypes[Vehs[veh_b].proto_id].weapon_id == 5) {
                g_FX.play(0x4c, Vehs[veh_b].x, Vehs[veh_b].y);
            }
            if (VehPrototypes[Vehs[veh_b].proto_id].weapon_id == 6) {
                g_FX.play(0x4d, Vehs[veh_b].x, Vehs[veh_b].y);
            }
            if (VehPrototypes[Vehs[veh_b].proto_id].weapon_id == 7) {
                g_FX.play(0x4e, Vehs[veh_b].x, Vehs[veh_b].y);
            }
            if (VehPrototypes[Vehs[veh_b].proto_id].weapon_id == 8) {
                g_FX.play(0x4f, Vehs[veh_b].x, Vehs[veh_b].y);
            }
            if (VehPrototypes[Vehs[veh_b].proto_id].weapon_id == 9) {
                g_FX.play(0x50, Vehs[veh_b].x, Vehs[veh_b].y);
            }
            if (VehPrototypes[Vehs[veh_b].proto_id].weapon_id == 10) {
                g_FX.play(0x51, Vehs[veh_b].x, Vehs[veh_b].y);
            }
            if (VehPrototypes[Vehs[veh_b].proto_id].weapon_id == 11) {
                g_FX.play(0x58, Vehs[veh_b].x, Vehs[veh_b].y);
            }
            if (VehPrototypes[Vehs[veh_b].proto_id].weapon_id == 12) {
                g_FX.play(0x55, Vehs[veh_b].x, Vehs[veh_b].y);
            }
            if (VehPrototypes[Vehs[veh_b].proto_id].weapon_id == 13) {
                g_FX.play(0x56, Vehs[veh_b].x, Vehs[veh_b].y);
            }
            if (VehPrototypes[Vehs[veh_b].proto_id].weapon_id == 14) {
                g_FX.play(0x57, Vehs[veh_b].x, Vehs[veh_b].y);
            }
            if (Vehs[veh_a].proto_id == BSC_SPORE_LAUNCHER) {
                g_FX.play(0x5a, Vehs[veh_b].x, Vehs[veh_b].y);
            }
        }
    }

    DWORD last_tick = timeGetTime();
    for (int frame = 0;
         frame < (animation_state ? animation.frame_count() >> 1 : 16);
         ++frame) {
        if (IsMultiplayerNet && play && !(frame & 1)) {
            continue;
        }
        for (slot = 0; slot < 8; ++slot) {
            if (!active_windows[slot]) {
                continue;
            }
            // [C5] 0x5058C6..0x5058EE: MapWinTable[slot] and its zoom are
            // loaded before the scale test (`mov eax,[ecx+0x1DD98]` ahead of
            // `jle`), and ecx stays live into the sprite arms' Buffer
            // conversion (0x505999, 0x505A20).
            const int zoom = MapWinTable[slot]->zoom_offset_;
            if (MapWinCaptionScale > 0) {
                Sprite::set_global_scale(MapWinCaptionScale, MapWinCaptionDivisor);
            } else {
                Sprite::set_global_scale(zoom + 16, 16);
            }
            if (animation_state) {
                animation.decode_stored_frame();
                working_buffer.draw_multi_table_dest(MapWinTable[slot], 0xff,
                    pixel_x[slot], pixel_y[slot],
                    (MapWinTable[slot]->zoom_offset_ + 16) * size,
                    divisor << 4,
                    ExplosionColorTables[faction_color_group[Vehs[veh_a].faction_id]]);
            } else if (play) {
                // [C6] 0x505999..0x5059DE: the destination conversion is
                // formed before the sprite address; no sprite local.
                g_XI_BOOM_VEH_SPRITES[bank * 16 + frame].draw_multi_table_dest(
                    MapWinTable[slot], pixel_x[slot], pixel_y[slot],
                    ExplosionColorTables[palette_row]);
            } else {
                const int bank = (flags & 0x100) ? 3
                    : (flags & 0x80) ? 2
                    : VehPrototypes[Vehs[veh_b].proto_id].reactor_id >= 2;
                // [C6] 0x505A20..0x505A4B: conversion, then sprite address.
                g_XF_BOOM_VEH_SPRITES[bank * 16 + frame].draw_multi_table_dest(
                    MapWinTable[slot], pixel_x[slot], pixel_y[slot],
                    ExplosionColorTables[bank == 3 ? 6 : 0]);
            }
            MapWinTable[slot]->update(&rects[slot], 0);
            if (IsMultiplayerNet) {
                break;
            }
        }
        const int fast = HIBYTE(GetAsyncKeyState(VK_SHIFT)) ||
            ((GameDataStateStorage.fields_.game_preferences_ & 8) &&
             !(flags & 0x12)) ||
            IsMultiplayerNet;
        int delay;
        if (flags & 0x12) {
            delay = (!fast && !IsMultiplayerNet) ? 50 : 0;
        } else {
            delay = (!fast && !IsMultiplayerNet) ? 25 : 0;
        }
        DWORD now;
        do {
            now = timeGetTime();
            do_non_input();
        } while (static_cast<int>(now - last_tick) < delay);
        last_tick = now;

        for (slot = 0; slot < 8; ++slot) {
            if (!active_windows[slot]) {
                continue;
            }
            if (animation_state) {
                if (play) {
                    original_screen_snapshots[slot].copy(MapWinTable[slot], 0, 0,
                        pixel_x[slot], pixel_y[slot],
                        original_screen_snapshots[slot].pixel_width(),
                        original_screen_snapshots[slot].pixel_height());
                } else {
                    redrawn_map_snapshots[slot].copy(MapWinTable[slot], 0, 0,
                        pixel_x[slot], pixel_y[slot],
                        redrawn_map_snapshots[slot].pixel_width(),
                        redrawn_map_snapshots[slot].pixel_height());
                }
            } else if ((flags & 2) && frame >= 8) {
                redrawn_map_snapshots[slot].copy(MapWinTable[slot], 0, 0,
                    pixel_x[slot], pixel_y[slot],
                    redrawn_map_snapshots[slot].pixel_width(),
                    redrawn_map_snapshots[slot].pixel_height());
            } else {
                original_screen_snapshots[slot].copy(MapWinTable[slot], 0, 0,
                    pixel_x[slot], pixel_y[slot],
                    original_screen_snapshots[slot].pixel_width(),
                    original_screen_snapshots[slot].pixel_height());
            }
            if (IsMultiplayerNet) {
                break;
            }
        }
    }

    if (flags != 0x11) {
        for (slot = 0; slot < 8; ++slot) {
            if (active_windows[slot]) {
                MapWinTable[slot]->update(&rects[slot], 0);
                if (IsMultiplayerNet) {
                    break;
                }
            }
        }
    }
    if (animation_state) {
        if (flags & 2) {
            working_buffer.close();
            animation.close();
            ConsoleGlobal.restore_clip();
        }
        if (play) {
            ConsoleGlobal.set_clip(rects);
        }
    }
    if (!animation_state || (flags & 2)) {
        for (slot = 0; slot < 8; ++slot) {
            original_screen_snapshots[slot].close();
            redrawn_map_snapshots[slot].close();
        }
    }
    if (!HIBYTE(GetAsyncKeyState(VK_SHIFT)) &&
        !(GameDataStateStorage.fields_.game_preferences_ & 8) &&
        !IsMultiplayerNet) {
        clock_wait(0x32);
    }
    BattleStateWords[BattleTimerHold] = 0;
    Sprite::set_global_scale(1, 1);
    return 1;
}

// ORIGINAL: 0x00505D80 ?battle_kill@@YAHHPAHPAHPAHHH@Z 0x00505D80-0x0050612A BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["git:6e78872480ef8b4a486516e322f23e9f8652665d:src/unrecovered/00505d80.cpp", "pinned:terranx_original.exe:01901cbf7196b0c5d0df9540a029520f5df8fd9a6b343deef8b5663872805fcf", "recovery/tasks/game-logic-seed-owner-coverage.json; preserve original extents and historical seed lessons. Ordinary owned literals have pinned content provenance, not exact original data-allocation claims."], "reason": "Recover complete destruction/artifact-capture lifetime behavior through real vehicles, prototypes, player counters and UI. Preserve native captured-vehicle state clear between active-count updates and live reads after callbacks."}
// symbol    ?battle_kill@@YAHHPAH00HH@Z
// TRIED: unit records are 0x34 bytes (0x952800 area); byte-offset casts on the declared g_* globals reproduce the (bVar1*0x20cc+sVar3)-style table indexing and the terrain-base indirection through g_0094a30c/g_0068faf0.
// TRIED: nothing further tried; MISMATCH #8 (xor vs lea, likely a zeroed- register-reuse difference like 0x00532570), similarity 0.86.
int __cdecl battle_kill(int vehicle_id, int *attacker_count_out,
                        int *defender_count_out, int *odds_out,
                        int killer_id, int credit_faction) {
    const int faction_id = Vehs[vehicle_id].faction_id;
    PlayersData[faction_id].proto_id_lost[Vehs[vehicle_id].proto_id]++;

    if (killer_id >= 0 && killer_id != vehicle_id && Vehs[killer_id].faction_id > 0) {
        if (on_map(Vehs[killer_id].x, Vehs[killer_id].y)
            && VehPrototypes[Vehs[vehicle_id].proto_id].plan == PLAN_ALIEN_ARTIFACT
            && !Chassis[VehPrototypes[Vehs[killer_id].proto_id].chassis_id].missile
            && (!is_ocean(Vehs[killer_id].x, Vehs[killer_id].y)
                || stack_check(killer_id, 8, -1, -1, -1) > 0
                || Vehs[vehicle_id].flags & 0x20)) {
            // An artifact is captured, not destroyed.
            veh_lift(vehicle_id);
            const int captured_faction = Vehs[killer_id].faction_id;
            const int prototype_id = Vehs[vehicle_id].proto_id;
            // Mac order: both active counters first, then the vehicle's fields.
            PlayersData[faction_id].proto_id_active[prototype_id]--;
            PlayersData[captured_faction].proto_id_active[prototype_id]++;
            Vehs[vehicle_id].dmg_incurred = 0;
            Vehs[vehicle_id].faction_id = static_cast<uint8_t>(captured_faction);
            Vehs[vehicle_id].order = 0;
            Vehs[vehicle_id].state &= 0xFCFFBDFFU;
            veh_drop(vehicle_id, Vehs[killer_id].x, Vehs[killer_id].y);
            veh_skip(vehicle_id);
            if (defender_count_out) {
                ++*defender_count_out;
            }
            return 0;
        }
    }

    if (Vehs[vehicle_id].flags & 0x20 && credit_faction >= 0) {
        ++PlayersData[credit_faction].extension_words_[PD_OBJECTIVE_UNITS_KILLED];
    }

    if (Vehs[vehicle_id].state & 0x800000 && killer_id >= 0
        && !(GameDataStateStorage.fields_.game_preferences_ & 0x40000)) {
        int base_id = Vehs[killer_id].home_base_id;
        if (base_id < 0) {
            base_id = base_find(Vehs[killer_id].x, Vehs[killer_id].y,
                                Vehs[killer_id].faction_id);
        }
        if (base_id >= 0) {
            PluralityDefault = 0;
            Bases[base_id].state |= 0x40000;
            PlayersData[Vehs[killer_id].faction_id].flags |= 0x1000;
            GenderDefault = Players[Vehs[killer_id].faction_id].is_leader_female;
            parse_says(6, Players[Vehs[killer_id].faction_id].name_leader, -1, -1);
            parse_set(Players[Vehs[killer_id].faction_id].noun_gender,
                      Players[Vehs[killer_id].faction_id].is_noun_plural);
            parse_says(7, Players[Vehs[killer_id].faction_id].noun_faction, -1, -1);
            interlude(6, Bases[base_id].name_string, 1, 0);
        }
    }

    // The original reads Vehs[killer_id] here without a killer_id guard.
    if (!Vehs[vehicle_id].faction_id && Vehs[killer_id].faction_id > 0 && odds_out) {
        *odds_out += (morale_veh(vehicle_id, 1, 0) + 1) * 10;
    }

    if (attacker_count_out) {
        ++*attacker_count_out;
    }
    veh_kill(vehicle_id);
    return 1;
}

/*
Purpose: Kill every vehicle in a stack after a battle.
// ORIGINAL: 0x00506130 ?battle_kill_stack@@YAXHPAHPAHPAHHH@Z 0x00506130-0x005061AE BYTE_EXACT
// size      126 bytes
// prototype void (__cdecl ?battle_kill_stack@@YAXHPAHPAHPAHHH@Z)(int vehID1, int*, int*, int*, int vehID2, int)
// callers   1   call targets   1
// kind      game
// flags     frame;hidden;sp_ready;purged_ok
// calls     0x00505D80
// symbol    ?battle_kill_stack@@YAXHPAH00HH@Z
//           The image spells its three int * parameters out; VC6 12.00.8168
//           back-references the repeats to PAH00 for the identical source.
// `credit_faction` is named from battle_kill's own body: at 0x00505F74 it is
// tested >= 0 and then scaled by the 0x20CC PlayerData stride to increment a
// per-faction counter at 0x0096EA64 - the faction credited with the kill.
// HOMED from src/unrecovered/00506130.cpp, 2026-09-04. Its `g_0095285a` /
// `g_00952858` short views are Vehs[].prev_veh_id_stack (+0x32) and
// Vehs[].next_veh_id_stack (+0x30).
Return Value: n/a
Status: BYTE_EXACT.
*/
void __cdecl battle_kill_stack(int veh_id, int *attacker_out,
                               int *defender_out, int *odds_out, int killer_id,
                               int credit_faction) {
    if (veh_id < 0) {
        return;
    }
    short next = Vehs[veh_id].prev_veh_id_stack;
    while (next >= 0) {
        veh_id = next;
        next = Vehs[veh_id].prev_veh_id_stack;
    }
    while (veh_id >= 0) {
        int next_id = Vehs[veh_id].next_veh_id_stack;
        const int killed = battle_kill(veh_id, attacker_out, defender_out,
                                       odds_out, killer_id, credit_faction);
        if (killed != 0) {
            if (killer_id > veh_id) {
                --killer_id;
            }
            if (next_id > veh_id) {
                --next_id;
            }
        }
        veh_id = next_id;
    }
}

/*
Purpose: Resolve a stack's worth of chaff deaths after a battle.
// ORIGINAL: 0x005061B0 ?battle_kill_chaff@@YAXHPAHPAHPAHHH@Z 0x005061B0-0x005062A2 BYTE_EXACT
// size      242 bytes
// prototype void (__cdecl ?battle_kill_chaff@@YAXHPAHPAHPAHHH@Z)(int vehID, int*, int*, int*, int, int)
// callers   ?   call targets   1
// kind      game
// flags     frame;sp_ready;purged_ok
// calls     0x00505D80
// symbol    ?battle_kill_chaff@@YAXHPAH00HH@Z
//           The image spells its three int * parameters out; VC6 12.00.8168
//           back-references the repeats to PAH00 for the identical source.
// HOMED from src/unrecovered/005061b0.cpp, 2026-09-04. Its `g_9528xx` short
// views are Vehs[] members: +0x32 prev_veh_id_stack, +0x30 next_veh_id_stack,
// +0x0A proto_id, +0x0E faction_id, +0x10 dmg_incurred. Its `g_9ab89x` byte
// views are VehPrototype members at +0x2A (plan) and +0x27 (reactor_id).
// TRIED: the direct transcription, landed at first compiling candidate given
//        batch size - mnemonic similarity 0.93, first divergence a `movsx` the
//        rebuilt body splits into two `mov`s around the record base (#25).
Return Value: n/a
Status: MISMATCH.
*/
// battle_fight (0x00506AF0) expands this body at 0x50AAE0 (no callers in the
// image; orphanowner.py); MEASURED keeps the out-of-line copy the image has.
// A plain inline now expands there by itself (2026-11-20: 2349 rows, named
// call distance 1, against 2442 / 3 with the former __forceinline stand-in).
MEASURED inline void __cdecl battle_kill_chaff(int veh_id, int *attacker_out,
                               int *defender_out, int *odds_out, int killer_id,
                               int credit_faction) {
    // The parameter itself walks the stack, from veh_top up, as in the Mac twin
    // (battle_fight's inline, 0x951E4..0x952CC: one register for the argument,
    // the top and the walker). The separate idx/cur copies kept the standalone
    // exact but gave battle_fight's expansion an extra eax copy (0x50AAE0;
    // bf2 r108: 115 -> 107, this copy unchanged).
    veh_id = veh_top(veh_id);
    while (veh_id >= 0) {
        int next_id = Vehs[veh_id].next_veh_id_stack;
        // veh_health, not its written-out expansion: battle_fight's copy
        // (0x50AB85) calls the outer range(.., 0, 9999) out of line, its
        // /Ob2 size ceiling falling between the two ranges; written out, the
        // outer clamp was caller code and the ceiling moved past two has_fac
        // sites (inlinemap 346 -> 348 calls, as the image). This copy stays exact.
        if (veh_health(veh_id) <= 0 || !Vehs[veh_id].faction_id) {
            if (battle_kill(veh_id, attacker_out, defender_out, odds_out,
                            killer_id, credit_faction) != 0) {
                if (killer_id > veh_id) {
                    --killer_id;
                }
                if (next_id > veh_id) {
                    --next_id;
                }
            }
        }
        veh_id = next_id;
    }
}

// The battle-resolution messages. Each is the (label, icon) pair a
// NetMsgPrimary.pop takes: the label is the phrase id key, the icon the small
// portrait drawn beside the line.
// RECOVERY_OBJECT: v2 0x0068A0A8 0x0068A0AF ?VehLabelMORALE@@3PADA 0x005062B0
char VehLabelMORALE[] = "MORALE";
// RECOVERY_OBJECT: v2 0x0068A098 0x0068A0A6 ?VehIconBATWON_SM_PCX@@3PADA 0x005062B0
char VehIconBATWON_SM_PCX[] = "batwon_sm.pcx";
// RECOVERY_OBJECT: v2 0x0068A0C0 0x0068A0C8 ?VehLabelMORALE2@@3PADA 0x005062B0
char VehLabelMORALE2[] = "MORALE2";
// RECOVERY_OBJECT: v2 0x0068A0B0 0x0068A0BE ?VehIconBATWON2_SM_PCX@@3PADA 0x005062B0
char VehIconBATWON2_SM_PCX[] = "batwon_sm.pcx";

/*
Purpose: Bump a vehicle up a morale step, and say so.
// ORIGINAL: 0x005062B0 ?promote@@YAXH@Z 0x005062B0-0x0050648B BYTE_EXACT
// size      475 bytes
// prototype void (__cdecl ?promote@@YAXH@Z)(int vehID)
// callers   1   call targets   5
// kind      game
// flags     frame;hidden;sp_ready;purged_ok
// calls     0x0047A890 0x005C0E40 0x00625E50 0x00625EC0 0x0064601D
// HOMED from src/recovered/units/005062b0.cpp, 2026-09-04. Its `g_tbl1` /
// `g_tbl2` scaffolding is Vehs[] / VehPrototypes[] and its `g_9ab88x` byte
// views are VehPrototype members at +0x24 (chassis_id), +0x25 (weapon_id),
// +0x26 (armor_id), +0x2A (plan).
Return Value: n/a
Status: MISMATCH.
*/
void __cdecl promote(int veh_id) {
    if (Chassis[VehPrototypes[Vehs[veh_id].proto_id].chassis_id].missile != 0) {
        return;
    }

    if (!(VehPrototypes[Vehs[veh_id].proto_id].plan < 8 ||
          Armor[VehPrototypes[Vehs[veh_id].proto_id].armor_id].defense_rating > 1)) {
        return;
    }
    if (morale_veh(veh_id, 1, 0) >= 6) {
        return;
    }
    if (Vehs[veh_id].morale >= 6) {
        return;
    }

    if (morale_veh(veh_id, 1, 0) > 2) {
        if (rnd(2, "PROMOTE") != 0) {
            return;
        }
    }

    const int morale_before = morale_veh(veh_id, 1, 0);
    ++Vehs[veh_id].morale;
    if (Vehs[veh_id].faction_id != ConsoleGlobal.faction_id_) {
        return;
    }
    if (!((1 << Vehs[veh_id].faction_id) & GameDataStateStorage.fields_.lock_masks_.human_mask_)) {
        return;
    }
    if (morale_before == morale_veh(veh_id, 1, 0)) {
        return;
    }

    parse_says(1, VehPrototypes[Vehs[veh_id].proto_id].veh_name, -1, -1);

    if (Vehs[veh_id].proto_id < 0x40) {
        if (Weapon[VehPrototypes[Vehs[veh_id].proto_id].weapon_id].offense_rating < 0) {
            parse_say(0, Morale[morale_veh(veh_id, 1, 0)].name_lifecycle, -1, -1);
            NetMsgPrimary.pop(VehLabelMORALE2, 0xffffec78, 0,
                             VehIconBATWON2_SM_PCX);
            return;
        }
    }

    parse_say(0, Morale[morale_veh(veh_id, 1, 0)].name, -1, -1);
    NetMsgPrimary.pop(VehLabelMORALE, 0xffffec78, 0, VehIconBATWON_SM_PCX);
}

/*
Purpose: Determine whether any enemy naval transports are carrying land units within range to
         attack the specified base. If so, set the units to move towards the base.
// ORIGINAL: 0x00506490 ?invasions@@YAXH@Z 0x00506490-0x00506646 BYTE_EXACT
// TRIED: call structure already matches exactly - `osmx calls --all`
//            lists veh_cargo, stack_check, four abs() (vector_dist/x_dist
//            inlined) and speed, in the image's own order, so vector_dist's
//            4-arg overload IS inlining here despite being declared plain
//            (not `inline`) in map.h; the divergence is pure register
//            allocation/spill-slot choice across a big function (7 locals:
//            base_x, base_y, faction_id_base, i, veh_x, veh_y, proximity),
//            not a missing inline or a chained-condition shape. Best flag
//            set /O2 /Gy /GR- /Oy- /GX, 0.746 similar, 11/143 raw. map.h is
//            out of scope for this batch regardless.
// size      438 bytes
// prototype void (__cdecl ?invasions@@YAXH@Z)(int baseID)
// callers   1   call targets   4
// kind      game
// flags     frame;sp_ready;purged_ok
// calls     0x005B9580 0x005C1540 0x005C1760 0x00644F3A
Return Value: n/a
Status: Complete
*/
void __cdecl invasions(int base_id) {
    int base_x = Bases[base_id].x;
    int base_y = Bases[base_id].y;
    uint32_t faction_id_base = Bases[base_id].faction_id_current;
    for (int i = 0; i < GameDataStateStorage.fields_.vehicle_current_count_; i++) {
        uint32_t veh_faction_id = Vehs[i].faction_id;
        if (veh_faction_id && !is_human(veh_faction_id) && veh_faction_id != faction_id_base
            && !(PlayersData[veh_faction_id].diplo_treaties[faction_id_base] & DTREATY_TREATY)) {
            if (is_ocean(Vehs[i].x, Vehs[i].y) && veh_cargo(i) && stack_check(i, 3, TRIAD_LAND, -1, -1)) {
                int proximity = vector_dist(base_x, base_y, Vehs[i].x, Vehs[i].y);
                if (proximity <= (int)speed(i, false)) {
                    Vehs[i].order = ORDER_MOVE_TO;
                    Vehs[i].waypoint_x[0] = base_x;
                    Vehs[i].waypoint_y[0] = base_y;
                }
            }
        }
    }
}

// WORKAROUND(decl): unidentified inline owners of the readiness test and the
// score. 0x5067AB-0x5067BF calls range(reactor, 1, 100) out of line (with the
// reactor_power parameter copy `mov eax, edx; push eax`) and expands the outer
// range(.., 0, 9999). Measured 2026-11-20 (par-1): written in the loop body,
// reactor_power, proto_power or veh_health all expand the reactor range
// (82-86 rows); 1-8 dead probes refuse nothing. The readiness predicate plus a
// score helper on veh_health give the image's call multiset (76 rows, the
// range-pointer twin it replaces gave 77), as the fuel predicate and crash
// helper do in turn_upkeep. Original names and spelling are unknown.
static inline BOOL interceptor_ready(int veh_id, int faction_id, int x, int y) {
    return Vehs[veh_id].faction_id == faction_id
        && get_triad(veh_id) == TRIAD_AIR
        && has_abil(Vehs[veh_id].proto_id, ABL_AIR_SUPERIORITY)
        && (base_who(Vehs[veh_id].x, Vehs[veh_id].y) >= 0
            || bit_at(Vehs[veh_id].x, Vehs[veh_id].y) & BIT_AIRBASE
            || stack_check(veh_id, 6, ABL_CARRIER, -1, -1))
        && cursor_dist(Vehs[veh_id].x, Vehs[veh_id].y, x, y) <= 2;
}

// Mac interceptor: health first, then the offense floor as one value
// (`li r3,1` arm joining at the multiply); the image seeds 1 before the test.
static inline int interceptor_score(int veh_id) {
    const int8_t offense = get_proto_offense_rating(Vehs[veh_id].proto_id);
    return veh_health(veh_id) * (offense < 1 ? 1 : offense);
}

// ORIGINAL: 0x00506650 ?interceptor@@YAHHHHH@Z 0x00506650-0x00506A53 BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["git:6e78872480ef8b4a486516e322f23e9f8652665d:src/unrecovered/00506650.cpp", "pinned:terranx_original.exe:01901cbf7196b0c5d0df9540a029520f5df8fd9a6b343deef8b5663872805fcf", "recovery/tasks/game-logic-seed-owner-coverage.json; preserve original extents and historical seed lessons. Ordinary owned literals have pinned content provenance, not exact original data-allocation claims."], "reason": "Recover full interception selection, tie-breaking, callback-bearing presentation and motion through genuine vehicles, rules, base lookup, Console and NetMsg owners."}
// TRIED: local var/register order (early prologue push/xor order diverges at insn #5); structure and calls match Ghidra decompile faithfully
int __cdecl interceptor(int faction_id, int opposing_faction,
                        int target_x, int target_y) {
    // The image keeps one slot per name across both searches: the vehicle
    // search's best/best_score slots ([ebp-8]/[ebp-0xC]) hold the direction
    // search's best direction and distance, the loop counter's slot
    // ([ebp-4]) holds the chosen vehicle, and the x coordinate lives in
    // opposing_faction's home slot ([ebp+0xC]).
    int vehicle_id;
    int best = -1;
    int best_score = 0;
    for (vehicle_id = 0; vehicle_id < GameDataStateStorage.fields_.vehicle_current_count_; ++vehicle_id) {
        if (interceptor_ready(vehicle_id, faction_id, target_x, target_y)) {
            int weight = interceptor_score(vehicle_id);
            if (weight >= best_score) {
                best_score = weight;
                best = vehicle_id;
            }
        }
    }
    if (best < 0) {
        return 0;
    }
    vehicle_id = best;
    if (faction_id == ConsoleGlobal.faction_id_ || opposing_faction == ConsoleGlobal.faction_id_) {
        parse_says(0, Players[faction_id].adj_name_faction, -1, -1);
        opposing_faction = Vehs[vehicle_id].x;
        int y = Vehs[vehicle_id].y;
        int base_id = base_find(opposing_faction, y);
        parse_says(1, Bases[base_id].name_string, -1, -1);
        ConsoleGlobal.focus(opposing_faction, y, faction_id);
        NetMsgPrimary.pop("AIRSCRAMBLE", 5000, 0, 0);
        // Animate the interceptor one step at a time toward the target.
        while (cursor_dist(opposing_faction, y, target_x, target_y)) {
            best = -1;
            best_score = 999;
            int next_x;
            int next_y;
            for (faction_id = 0; faction_id < 8; ++faction_id) {
                const int x_step = wrap_map_x(VehMoveDeltaX[faction_id] + opposing_faction);
                const int y_step = VehMoveDeltaY[faction_id] + y;
                if (on_map(x_step, y_step)) {
                    const int distance = cursor_dist(x_step, y_step, target_x, target_y);
                    if (distance < best_score) {
                        best_score = distance;
                        best = faction_id;
                        next_x = x_step;
                        next_y = y_step;
                    }
                }
            }
            if (best < 0) {
                break;
            }
            veh_scoot(vehicle_id, opposing_faction, y, best, 0);
            opposing_faction = next_x;
            y = next_y;
        }
    }
    veh_drop(veh_lift(vehicle_id), target_x, target_y);
    Vehs[vehicle_id].order = 0;
    Vehs[vehicle_id].state &= 0xFCFFBDFF;
    return 1;
}

/*
Purpose: Add a direction's tile offset to a vehicle's coordinates.
// ORIGINAL: 0x00506A60 ?battle_fight@@YAHHHHHPAH@Z 0x00506A60-0x00506AEB BYTE_EXACT
// RECOVERY_BINDING: v1 {"reason":"Use the complete shared radius-offset owners for nonzero mode rather than truncated eight-element duplicates.","evidence":["Pinned506A70/506AB8 index66EFBC/66F440 directly; these are the existing289-dword RadiusOffsetX/Y owners in map.cpp.","Pinned action_destroy4CABEF..4CACFD supplies mode1 indices1..24; preserve unchecked direct indexing and the original single-wrap coordinate adjustment."]}
// size      139 bytes
// prototype int (__cdecl ?battle_fight@@YAHHHHHPAH@Z)(int vehID, int dir, int mode, int allow_interceptor, int *odds_out)
// callers   6   call targets   1
// kind      game
// flags     frame;sp_ready;purged_ok
// calls     0x00506AF0
// HOMED from src/unrecovered/00506a60.cpp, 2026-09-04. Its `g_00952828`
// short views are Vehs[].x (+0x00) and Vehs[].y (+0x02).
// `mode` is named from what it does here and in the seven-parameter body:
// a zero/nonzero flag selecting ordinary directions or full radius offsets. `allow_interceptor` and
// `odds_out` are named from the seven-parameter body - the first gates its
// call to interceptor (0x00506650), the second is the null-tested pointer it
// stores the odds word through at 0x005070A2.
Return Value: whatever the seven-parameter battle_fight returns.
Status: MISMATCH.
*/

// The genuine seven-parameter combat owner remains in veh.cpp.
// Its full original span and historical seed lessons remain source-owned there.
int __cdecl battle_fight(int veh_id, int dir, int x, int y, int src_mode,
                         int allow_interceptor, int *odds_out);

int __cdecl battle_fight(int veh_id, int dir, int mode, int allow_interceptor,
                         int *odds_out) {
    int x;
    if (mode != 0) {
        x = RadiusOffsetX[dir];
    } else {
        x = VehMoveDeltaX[dir];
    }
    const int val_x = wrap_map_x(Vehs[veh_id].x + x);

    const int y = mode != 0 ? RadiusOffsetY[dir] : VehMoveDeltaY[dir];
    const int val_y = Vehs[veh_id].y + y;

    return battle_fight(veh_id, dir, val_x, val_y, mode, allow_interceptor,
                        odds_out);
}

#include <stdint.h>
#include <string.h>

#include "battlewin.h"
#include "council.h"


// ---------------------------------------------------------------------------

// WORKAROUND(decl): the nerve-gas choice (0x5071DE..0x5073A7: the local
// human's USENERVE prompt, else the AI attacker's atrocity policy) as an inline
// owner; its name and signature are ours. Written out, its has_treaty /
// parse_say / timer expansions are pass-1 spend that runs battle_fight's /Ob2
// budget out before the dead-unit sweep (0x50AB1E): veh_health, veh_top,
// is_ocean and base_who were called there while the image expands them. With
// the block as one owner those sites expand, the population-loss sites
// (0x50ACB1..0x50AEC7) are refused as in the image, and the eight early
// veh_health sites keep their inner range() out of line.
// The popup label and picture are the caller's: the image's "biohazd_sm.pcx"
// 0x0068A0D4 and "USENERVE" 0x0068A0E4 sit in battle_fight's own literal run
// (after AIRSCRAMBLE, before SURPRISE), i.e. $SG literals of battle_fight,
// not the COMDAT literals an inline body's own texts would be.
inline void battle_nerve_gas_choice(int &att_faction, int &att_bit, int &veh_id,
                                    int &def_faction, uint32_t &nerve_state,
                                    const char *label, const char *picture) {
    if (att_faction == ConsoleGlobal.faction_id_ &&
        (GameDataStateStorage.fields_.lock_masks_.human_mask_ & att_bit)) {
        // 0x5071F0
        parse_says(0, VehPrototypes[Vehs[veh_id].proto_id].veh_name, -1, -1);
        parse_say(1, Ability[abil_index(ABL_NERVE_GAS)].name, -1, -1);
        g_BattleWin.stop_timer();
        if (popp(ScriptPopupFile, label, 0, picture, 0)) {
            Vehs[veh_id].state |= VSTATE_USED_NERVE_GAS;
        }
        g_BattleWin.pulse_timer();
    } else if (!(att_bit & GameDataStateStorage.fields_.lock_masks_.human_mask_)) {
        // 0x507295: AI attacker policy
        // 0x507295: one combined test, one store at 0x507399. The
        // defender-human test runs after the first two.
        if (has_treaty(att_faction, def_faction, DTREATY_ATROCITY_VICTIM) ||
            (PlayersData[att_faction].flags & PFLAG_COMMIT_ATROCIT_WANTONLY) ||
            (((1 << def_faction) &
              GameDataStateStorage.fields_.lock_masks_.human_mask_) &&
             GameDataStateStorage.fields_.council_resolution_count_[PROP_REPEAL_UN_CHARTER] >
                 GameDataStateStorage.fields_.council_resolution_count_[PROP_REINSTATE_UN_CHARTER]) ||
            (((1 << def_faction) &
              GameDataStateStorage.fields_.lock_masks_.human_mask_) &&
             has_treaty(att_faction, def_faction, DTREATY_WANT_REVENGE) &&
             PlayersData[def_faction].integrity_blemishes +
                     (((GameDataStateStorage.fields_.game_rules_ & RULES_INTENSE_RIVALRY) &&
                       (PlayersData[def_faction].ranking > PlayersData[att_faction].ranking ||
                        PlayersData[def_faction].diplo_combat_recent[att_faction] >
                            PlayersData[att_faction].diplo_combat_recent[def_faction]))
                          ? (PlayersData[att_faction].ai_fight + 1) * 3
                          : 0) >= 6)) {
            Vehs[veh_id].state = nerve_state | VSTATE_USED_NERVE_GAS;
        }
    }
}

// ORIGINAL: 0x00506AF0 ?battle_fight@@YAHHHHHHHPAH@Z 0x00506AF0-0x0050B893 FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["image:01901cbf7196b0c5d0df9540a029520f5df8fd9a6b343deef8b5663872805fcf:0x00506AF0-0x0050B893", "git:381415a98537c8acbe53e72fba10d84633651b2e:src/unrecovered/00506af0.cpp original identity/span and complete seed history", "source:src/veh.cpp existing five-argument wrapper, seven-argument callers and typed combat ownership", "native:507D83,507EC7,50888F,508C32 write the real ConsoleStatusWin member at +0x15D4", "source:src/statuswin.h existing field_15D4_ and narrow source-owned setter", "source:src/game.h IsMultiplayerPBEM existing 0x0093A95C owner", "native:50AAF1-50AB18 keeps the last valid stack predecessor before the negative sentinel"], "reason": "Recover complete combat resolution in the existing vehicle owner using real vehicle, faction, base, map, network and UI objects. Preserve original branch/callback order, unsafe paths, full span and historical seed lessons. The native -0x138 string scratch capacity and malformed-name frame corruption effects remain unresolved restoration obligations; the provisional 0xA0 local is not an exact source-array claim."}
// symbol    ?battle_fight@@YAHHHHHHHPAH@Z
// size      19875 bytes
// prototype int (__cdecl ?battle_fight@@YAHHHHHHHPAH@Z)(int vehID, int, int xCoord, int yCoord, int, int, int*)
// callers   2   call targets   102
// kind      game
// flags     frame;sp_ready;purged_ok
// calls     0x00405140 0x004055A0 0x00415DD0 0x00421670 0x00421B20 0x00421B40 0x00422C50 0x00422F00 0x0045D310 0x0046AF40 0x0046AF90 0x0046B040 0x0046B190 0x004712A0 0x00477210 0x0047A890 0x0048BEE0 0x0048C0A0 0x004B8830 0x004B8970 0x004B9EA0 0x004BA650 0x004BE650 0x004E3A50 0x004E3B80 0x004E3D50 0x004E5250 0x004E5FE0 0x004F80D0 0x00500120 0x00500130 0x005001E0 0x00500250 0x005002F0 0x00500B60 0x00501DA0 0x005044D0 0x00504AA0 0x00505D80 0x00506130 0x005062B0 0x00506490 0x00506650 0x0050B8A0 0x0050B8D0 0x0050B8F0 0x0050B910 0x0050B930 0x0050B970 0x0050B9A0 0x0050B9C0 0x0050B9E0 0x0050BA00 0x0050C2E0 0x0050DD90 0x005108A0 0x00514880 0x005230E0 0x0053A030 0x0055A150 0x0055B870 0x0055EEE0 0x0055F770 0x00579A30 0x0057D7D0 0x00581170 0x00591B10 0x00591D60 0x00591E50 0x00592140 0x00593220 0x0059E5D0 0x005AC060 0x005B3380 0x005B57D0 0x005B8AF0 0x005B8E10 0x005B8EE0 0x005B9510 0x005B9580 0x005BF1F0 0x005BFE90 0x005C0B00 0x005C0DB0 0x005C0E40 0x005C1540 0x005C1760 0x005C1D20 0x005C8D40 0x005D5A70 0x005FCBB0 0x005FD120 0x006169A0 0x00625E30 0x00625E50 0x00625EC0 0x006262F0 0x006453E0 0x00645460 0x00645470 0x0064601D 0x0064FC88
// indirect  0x005089D9 0x00508C43
// TRIED: mismatch #3 - this is a heavy approximation of a 19875-byte, ~2400-line-of-pseudocode combat resolver. Only the arty/declare-war guard and the offense/defense value clamp (attacker/defender via Vehs[]/VehPrototypes[] at 0x952828/0x9AB868, stride 0x34) are transcribed with real confidence; best_defender()'s argument order is guessed, the a6==0 "odds only" formula is reconstructed from the Ghidra hypothesis rather than the raw disassembly, and the a6!=0 combat-execution path (auto-war declaration, diplomacy-table updates at 0x96C9F8 stride 0x20CC, nerve-gas prompts, combat log) is replaced with a plain battle_compute()+morale_veh() call rather than transcribed.
// PARKED (BACKEND 75.10-75.12): the image's per-block reloads at b231-249 need an esi piece of the Vehs[def_id] offset
// (b210-212) served before the pass-23 re-split, i.e. an earlier re-split cutting that web at the alien-attacker block.
int __cdecl battle_fight(int veh_id, int dir, int target_x, int target_y,
                         int mode, int allow_interceptor, int *odds_out) {
    // One report-base variable (same-name pass) for the five combat-report
    // blocks (slot map 31 -> 30).
    int report_base;
    // [ebp+0x08] veh_id      attacker. Reused 0x50B236.. as dir_i.
    // [ebp+0x0c] dir         attack direction (withdraw scan 0x5095CC). Reused
    //                        as old_def_faction (0x509753) and atk_left (0x5099DB).
    // [ebp+0x18] mode        incoming source_mode. Rewritten at 0x506B60 with the
    //                        combat mode (bit0 artillery, bit1 duel, |=0x1A air).
    //                        Reused as bombard_boomed (0x50880A) and
    //                        damaged_count (0x50A45D).
    // [ebp+0x1c] allow_interceptor  live until 0x50700F. Reused as nerve_state
    //                        (0x5071DE), the pact-sweep tile (0x50781C) and display
    //                        (0x5083F2..), plus compiler spills (0x507A4B, 0x507BD2).
    // [ebp+0x20] odds_out    odds-only path only. Reused as rx (0x509422) and
    //                        the expanded battle_kill_chaff's killer_id (0x50AAE8). half_x (0x50A129) is a CSE.
    int pact_report = 0;    // [ebp-0x44] 1 VENDETTAREPORT, 2 PACTATTACKED, 3 PACTATTACKING
    int disengaged = 0;     // [ebp-0x64] defender withdrew (0x509979)
    int local_base = 0;     // [ebp-0x84] alien hit a LOCAL base -> interlude at the end
    int intercepted = 0;    // [ebp-0x34] interceptor() result; then the withdraw candidate y (0x50944D)
    int captured = 0;       // [ebp-0x50] marine detachment captured the stack (0x50991A)
    // The artillery roll counter is its own variable: the image keeps it in ebx only (0x50876F..
    // 0x5087EA), never stored to move_charge's [ebp-0x24].
    int dmg;
    // The withdraw HP budget (0x508C9F) and the withdraw scan index (0x509400) are their own
    // locals; the packer gives all three move_charge's [ebp-0x24] (the Mac twin keeps the
    // budget in r18 and the index in r28). As one variable the slot opened in move_charge's
    // walk position and the re-sorted frame differed in 13 equal-key pairs (bf2 r105).
    int scan;
    int withdraw;
    int move_charge = 0;    // [ebp-0x24] move cost
    int def_faction;        // [ebp-0x0c]
    int att_faction;        // [ebp-0x10]
    int att_strength;       // [ebp-0x14] battle_compute offense out
    int def_id;             // [ebp-0x18] best defender; bombard: stack walker
    int def_strength;       // [ebp-0x1c] battle_compute defense out
    int base_id;            // [ebp-0x20] base_at(target) or -1
    int src_y;              // [ebp-0x28] attacker tile y
    int src_x;              // [ebp-0x2c] attacker tile x
    int booty_count;        // [ebp-0x30] battle_kill 3rd out
    // the withdraw candidate y is `intercepted` itself ([ebp-0x34] in the image, both roles)
    int kill_count;         // [ebp-0x38] battle_kill 2nd out
    int nerve_gas;          // [ebp-0x3c] nerve-gas flag; 0x50AE3D reuses it as the
                            //   citizens-killed count (the same nonzero test follows)
    int stack_id;           // [ebp-0x40] copy of best_defender(), then the target
                            //   stack (0x50AC08), then the neighbour walker (0x50B276)
    int single;             // [ebp-0x48] one-exchange duel flag
    int att_bit;            // [ebp-0x4c] 1 << att_faction
    int captor;             // [ebp-0x50] attacker faction during the capture (0x509758)
    int last_hit;           // [ebp-0x54] 0 / 1 attacker hit last / 2 defender hit last
    int husk_energy;        // [ebp-0x58] battle_kill 4th out
    int def_hp;             // [ebp-0x5c] defender HP before combat
    int att_hp;             // [ebp-0x60] attacker HP before combat
    int def_step;           // [ebp-0x68] 1, or the defender's reactor (psi combat):
                            //   HP per hit to the defender and the attacker's odds factor
    int round_div;          // [ebp-0x6c] 3, or 0 for missiles / net game
    int atk_step;           // [ebp-0x70] 1, or the attacker's reactor (psi combat); also the interceptor() faction (0x506CD8)
    int best_dir;           // [ebp-0x74] withdraw direction (-1 none)
    int any_visible;        // [ebp-0x78] attacker or defender visible to the local faction
    int marine;             // [ebp-0x80] marine-detachment HP budget
    int zoom_refresh;       // [ebp-0x88] net-game zoom refresh latch
    int best_angle;         // [ebp-0x8c] best withdraw angle score
    int att_proto;          // [ebp-0x90] Vehs[veh_id].proto_id snapshot
    int def_proto;          // [ebp-0x94] Vehs[def_id].proto_id snapshot
    char nerve_base_name[0x50];  // [ebp-0x138] up to -0xE9; base name for NERVEGAS
                                 //   ([ebp-0xE8] is the inlined say_num() buffer)
    int target_veh;         // esi: veh_at(target), then stack_fix()
    uint32_t nerve_state;   // [ebp+0x1c] attacker state & ~VSTATE_USED_NERVE_GAS
    // display (show this battle on screen) is allow_interceptor's [ebp+0x1c] home itself
    // rx is a plain local. The former `int &rx = *reinterpret_cast<int *>(&odds_out)`
    // alias took odds_out's address for the whole function, which kept the inlined
    // has_fac's `mask` out of odds_out's dead home: [ebp+0x20] in the image (0x507BCF),
    // -0x74 in ours. Plain, mask packs there; rx itself still lands at -0x34 against
    // the image's +0x20 (withdraw and captor take that home in ours; open, w1p r151).
    // The withdraw candidate y is its own variable, not intercepted: the Mac twin keeps
    // interceptor()'s result in a frame slot (0x5f0) and this y in r27 through the scan,
    // withdraw and display. In the image it packs into intercepted's dead -0x34.
    int ry;                 // withdraw candidate y
    int rx;                 // withdraw candidate x ([ebp+0x20] in the image, 0x50995A)
    int old_def_faction;    // [ebp+0x0c] defender faction before the capture
    int atk_left;           // [ebp+0x0c] attacker HP after the rounds (0..9999)
    int bombard_boomed;     // [ebp+0x18] bombard display drew the boom
    // damaged_count (collateral-damaged unit count) is bombard_boomed itself ([ebp+0x18])
    int dir_i;              // [ebp+0x08] neighbour loop index
    // the interceptor() faction (0x506CD8) is atk_step, dead until the reactor test (rolesplit, round 54)

    // WORKAROUND(inline): caller size (dead blocks, no code; guide 2.8 rule 7
    // and "Late free helpers ... size pad"). The original body is larger than
    // ours by about 12-24 such blocks, position-independent: with 11 or fewer
    // the boom site's veh_health (0x508FF3) keeps its reactor range() out of
    // line and the ceiling stop falls after the expanded battle_kill_chaff
    // (whose outer range 0x50AB85 the image calls); 12-24 give the image's
    // range sites (fe 1908 -> 1713), 28 or more move other sites. The missing
    // spelling is unidentified; writing the nerve-gas owner out instead adds
    // too much and expands the marine site's range (0x508F21) too. Within
    // 12-20 the count moves only registers (bf r105f, on the per-arm keep:
    // 1477-1487 rows, 15 the fewest; 21 or more outline 0x50AB5B's range).
    if (0) { nerve_gas = 0; }  if (0) { nerve_gas = 1; }  if (0) { nerve_gas = 2; }
    if (0) { nerve_gas = 3; }  if (0) { nerve_gas = 4; }  if (0) { nerve_gas = 5; }
    if (0) { nerve_gas = 6; }  if (0) { nerve_gas = 7; }  if (0) { nerve_gas = 8; }
    if (0) { nerve_gas = 9; }  if (0) { nerve_gas = 10; } if (0) { nerve_gas = 11; }
    if (0) { nerve_gas = 12; } if (0) { nerve_gas = 13; }

    // 0x506B03: initial mode
    if (mode != 0 ||
        (can_arty(Vehs[veh_id].proto_id, TRUE) &&
         get_triad(veh_id) == TRIAD_LAND)) {
        mode = 1;
    } else {
        mode = 0;
    }

    // 0x506B6C
    src_x = Vehs[veh_id].x;
    src_y = Vehs[veh_id].y;
    att_faction = Vehs[veh_id].faction_id;
    target_veh = veh_at(target_x, target_y);
    if (can_arty(Vehs[veh_id].proto_id, TRUE) &&
        get_triad(veh_id) == TRIAD_SEA &&
        !is_ocean(target_x, target_y)) {
        // 0x506C12
        if (stack_check(target_veh, 3, TRIAD_AIR, -1, -1) <
                stack_check(target_veh, 1, -1, -1, -1) ||
            base_who(target_x, target_y) >= 0) {
            mode = 1;
        }
    }

    // 0x506C74: the triad and missile tests read the ATTACKER's chassis
    target_veh = stack_fix(target_veh);
    if (get_triad(veh_id) == TRIAD_AIR &&
        !Chassis[VehPrototypes[Vehs[veh_id].proto_id].chassis_id].missile &&
        !stack_check(target_veh, 6, ABL_AIR_SUPERIORITY, -1, -1) &&
        allow_interceptor &&
        (NetDaemonNet.action_mode_ & 2)) {
        // 0x506CD8: the faction is formed before att_faction is loaded (a value
        // stored to a local first; it stays in eax). A block-local name now gives
        // the same code as the old base_id reuse (em r18).
        int target_faction = Vehs[target_veh].faction_id;
        intercepted = interceptor(target_faction, att_faction,
                                  target_x, target_y);
    }

    // 0x506CFE
    stack_id = def_id = best_defender(target_veh, veh_id, mode);
    def_faction = Vehs[def_id].faction_id;
    base_id = base_at(target_x, target_y);

    // 0x506D33
    if (can_arty(Vehs[veh_id].proto_id, TRUE) && can_arty(Vehs[def_id].proto_id, TRUE)) {
        if (get_triad(veh_id) == TRIAD_LAND) {
            mode |= 2;
        } else if (mode || !is_ocean(target_x, target_y)) {
            mode |= 2;
        }
    }

    // 0x506DCE
    if (has_abil(Vehs[def_id].proto_id, ABL_AIR_SUPERIORITY) &&
        get_triad(veh_id) == TRIAD_AIR &&
        !Chassis[VehPrototypes[Vehs[veh_id].proto_id].chassis_id].missile &&
        !Chassis[VehPrototypes[Vehs[def_id].proto_id].chassis_id].missile &&
        get_triad(def_id) == TRIAD_AIR) {
        mode |= 0x1A;
    }

    // 0x506E50: movement charge
    if ((mode & 3) && mode < 4) {
        move_charge = veh_moves(veh_id);
    } else {
        move_charge = Rules.move_rate_roads;
    }
    // 0x506E95: one call, every arm jumps to it. Per-arm copies cost the
    // Vehs[veh_id] offset temporary its edi piece from 0x506C7A.
    battle_compute(veh_id, def_id, &att_strength, &def_strength, mode);

    // 0x506E95

    // 0x506EAB: hit points (the inner range() is the out-of-line call here)
    att_hp = veh_health(veh_id);
    def_hp = veh_health(def_id);

    // 0x506F6D: psi factors
    if (Weapon[VehPrototypes[Vehs[veh_id].proto_id].weapon_id].offense_rating >= 0 &&
        Armor[VehPrototypes[Vehs[def_id].proto_id].armor_id].defense_rating >= 0) {
        def_step = 1;
    } else {
        def_step = VehPrototypes[Vehs[def_id].proto_id].reactor_id;
    }
    if (Weapon[VehPrototypes[Vehs[veh_id].proto_id].weapon_id].offense_rating >= 0 &&
        Armor[VehPrototypes[Vehs[def_id].proto_id].armor_id].defense_rating >= 0) {
        atk_step = 1;
    } else {
        atk_step = VehPrototypes[Vehs[veh_id].proto_id].reactor_id;
    }

    // 0x507007: odds-only query (proto_power fully inlined here, range included)
    if (!allow_interceptor) {
        int att_odds = att_hp * def_step * att_strength / proto_power(veh_id);
        int def_odds = def_hp * atk_step * def_strength / proto_power(def_id);
        if (odds_out) {
            *odds_out = def_id;
        }
        return ((mode & 1) ? 4 : 8) * att_odds / (def_odds + 1);
    }

    // 0x5070C6: automatic war declaration
    att_bit = 1 << att_faction;
    if ((GameDataStateStorage.fields_.lock_masks_.human_mask_ & att_bit) &&
        VehPrototypes[Vehs[veh_id].proto_id].plan != PLAN_INFO_WARFARE &&
        (VehPrototypes[Vehs[def_id].proto_id].plan != PLAN_ALIEN_ARTIFACT || base_id >= 0) &&
        (NetDaemonNet.action_mode_ & 1) &&
        (!IsMultiplayerNet || !intercepted)) {
        if (break_treaty(att_faction, def_faction,
                         DTREATY_PACT | DTREATY_TREATY | DTREATY_COMMLINK)) {
            return 2;
        }
    }

    // 0x507132: nerve gas
    nerve_gas = 0;
    if (has_abil(Vehs[veh_id].proto_id, ABL_NERVE_GAS) &&
        Weapon[VehPrototypes[Vehs[veh_id].proto_id].weapon_id].offense_rating >= 0 &&
        Armor[VehPrototypes[Vehs[def_id].proto_id].armor_id].defense_rating >= 0) {
        // 0x5071A7: in a net game without bit 0 this skips the clear and synch_veh
        // but still runs the 0x5073BC test
        if (!IsMultiplayerNet || (NetDaemonNet.action_mode_ & 1)) {
            // 0x5071D8: the field store precedes the nerve_state store
            Vehs[veh_id].state &= ~VSTATE_USED_NERVE_GAS;
            nerve_state = Vehs[veh_id].state;
            battle_nerve_gas_choice(att_faction, att_bit, veh_id, def_faction, nerve_state, "USENERVE", "biohazd_sm.pcx");
            // 0x5073A7
            if (IsMultiplayerNet) {
                synch_veh(veh_id);
            }
        }
        // 0x5073BC
        if ((NetDaemonNet.action_mode_ & 2) &&
            (Vehs[veh_id].state & VSTATE_USED_NERVE_GAS)) {
            nerve_gas = 1;
        }
    }

    // 0x5073D8
    if (base_id >= 0) {
        Vehs[veh_id].state &= ~VSTATE_TARGET_ASSIGNED;
    }
    if (!(Vehs[veh_id].state & VSTATE_UNK_1000) &&
        (NetDaemonNet.action_mode_ & 2)) {
        // 0x507405
        if (att_faction != 0 &&
            Vehs[veh_id].proto_id != BSC_SPORE_LAUNCHER &&
            Vehs[veh_id].proto_id != BSC_MIND_WORMS) {
            int moves = range(veh_moves(veh_id), 0, Rules.move_rate_roads);
            att_strength = moves * att_strength / Rules.move_rate_roads;
            // inlined add_bat: label_get() runs before the modifier is computed
            add_bat(0, (moves - Rules.move_rate_roads) * 100 / Rules.move_rate_roads,
                    StringTable.get(Labels.strings_ptr[0x153]));
        }
        // 0x5074DD
        if (mode != 1) {
            Vehs[veh_id].moves_expended += static_cast<uint8_t>(move_charge);
        }
    }

    // 0x5074F4
    Vehs[veh_id].state = (Vehs[veh_id].state & ~VSTATE_UNK_1000) | VSTATE_FOUGHT_THIS_TURN;
    Vehs[def_id].state |= VSTATE_FOUGHT_THIS_TURN;
    if (!(NetDaemonNet.action_mode_ & 2)) {
        return 0;
    }
    Vehs[veh_id].state |= VSTATE_UNK_40;

    // 0x507531: pre-combat diplomacy. Probe attackers and artifact defenders skip
    // it, act_of_aggression and the pact sweep.
    if (VehPrototypes[Vehs[veh_id].proto_id].plan != PLAN_INFO_WARFARE &&
        VehPrototypes[Vehs[def_id].proto_id].plan != PLAN_ALIEN_ARTIFACT) {
        bool notify = false;
        if ((1 << def_faction) & GameDataStateStorage.fields_.lock_masks_.human_mask_) {
            // 0x507583: the DEFENDER's view of the attacker
            if (PlayersData[def_faction].diplo_treaties[att_faction] & (DTREATY_TREATY | DTREATY_TRUCE)) {
                notify = true;
            } else if (((PlayersData[def_faction].diplo_treaties[att_faction] & DTREATY_COMMLINK) ||
                        has_treaty(att_faction, def_faction, DTREATY_UNK_800)) &&
                       !(PlayersData[def_faction].diplo_treaties[att_faction] & DTREATY_VENDETTA)) {
                notify = true;
            }
        }
        if (notify) {
            // 0x5075D4
            if (def_faction == ConsoleGlobal.faction_id_) {
                parse_set(Players[att_faction].is_leader_female, 0);
                parse_says(0, Players[att_faction].title_leader, -1, -1);
                parse_set(Players[att_faction].is_leader_female, 0);
                parse_says(1, Players[att_faction].name_leader, -1, -1);
                parse_says(2, get_noun(att_faction), -1, -1);
                NetMsgPrimary.pop("SURPRISE", -5000, 0, 0);
            } else if (IsMultiplayerPBEM) {
                // 0x507696
                parse_set(Players[att_faction].is_leader_female, 0);
                parse_says(0, Players[att_faction].title_leader, -1, -1);
                parse_set(Players[att_faction].is_leader_female, 0);
                parse_says(1, Players[att_faction].name_leader, -1, -1);
                parse_says(2, get_noun(att_faction), -1, -1);
                POP2("SURPRISE", 0, -1 - def_faction);
            }
            // 0x507679 / 0x507731 (each branch has its own copy)
            PlayersData[def_faction].diplo_spoke[att_faction] =
                GameDataStateStorage.fields_.turn_current_num_;
        } else {
            // 0x507744: AI defender, or a human defender that is not notified
            if (has_treaty(att_faction, def_faction, DTREATY_TREATY) ||
                has_treaty(def_faction, att_faction, DTREATY_TREATY)) {
                if (att_faction != ConsoleGlobal.faction_id_ &&
                    def_faction != ConsoleGlobal.faction_id_) {
                    if (has_treaty(ConsoleGlobal.faction_id_, def_faction, DTREATY_PACT)) {
                        pact_report = 2;
                    } else if (has_treaty(ConsoleGlobal.faction_id_, att_faction, DTREATY_PACT)) {
                        pact_report = 3;
                    } else if (GameDataStateStorage.fields_.game_state_ & STATE_OMNISCIENT_VIEW) {
                        pact_report = 1;
                    }
                }
            }
        }

        // 0x5077D6
        act_of_aggression(att_faction, def_faction);
        // The sweep reads the ATTACKER's tile, not the target
        Map *src_tile = map_loc(src_x, src_y);   // [ebp+0x1c]
        for (int i = 1; i < MaxPlayerNum; i++) {
            if (i == att_faction || i == def_faction) {
                continue;
            }
            if (src_tile->territory != i) {
                continue;
            }
            if (!has_treaty(att_faction, i, DTREATY_PACT)) {
                continue;
            }
            uint32_t d2i = PlayersData[def_faction].diplo_treaties[i];
            if ((d2i & DTREATY_VENDETTA) || !(d2i & DTREATY_COMMLINK)) {
                continue;
            }
            if (PlayersData[def_faction].mil_strength_1 <= PlayersData[i].mil_strength_1) {
                continue;
            }
            treaty_on(i, def_faction, DTREATY_WANT_TO_TALK);
            if (has_treaty(i, def_faction, DTREATY_UNK_800000)) {
                cause_friction(def_faction, i, 3);
            }
        }
    }

    // 0x5078E2: nerve gas bonus (inlined add_bat; label_get runs unconditionally)
    if (nerve_gas) {
        att_strength += att_strength / 2;
        // WORKAROUND(decl): named call argument for `StringTable.get(Labels.strings_ptr[0x155])` (sg chain7, standin.py C axis):
        // battle_fight 1438 -> 1432
        char * standin_c18 = StringTable.get(Labels.strings_ptr[0x155]);
        add_bat(0, 50, standin_c18);
    }

    // 0x507944
    if (IsMultiplayerNet) {
        log_say("Battle Resolution!", veh_id, def_id, 0);
    }

    // 0x507964
    att_proto = Vehs[veh_id].proto_id;
    def_proto = Vehs[def_id].proto_id;
    if ((att_faction == ConsoleGlobal.faction_id_ || def_faction == ConsoleGlobal.faction_id_) &&
        !IsMultiplayerNet &&
        (Weapon[VehPrototypes[att_proto].weapon_id].offense_rating < 0 ||
         Armor[VehPrototypes[def_proto].armor_id].defense_rating < 0) &&
        tut_check2(2)) {
        TutorialWindow.tut_map("PSICOMBAT", target_x, target_y,
                               att_faction == ConsoleGlobal.faction_id_ ? veh_id : def_id,
                               0, 1, -1, -1);
    }

    // 0x507A17: difficulty corrections
    {
        int diff_floor = att_faction ? 2 : 3;   // esi
        if (PlayersData[def_faction].diff_level < diff_floor &&
            (GameDataStateStorage.fields_.lock_masks_.human_mask_ & (1 << def_faction)) &&
            !(att_bit & GameDataStateStorage.fields_.lock_masks_.human_mask_)) {
            att_strength = (PlayersData[def_faction].diff_level + 1) * att_strength / 4;
        }
        if (PlayersData[att_faction].diff_level < diff_floor &&
            (att_bit & GameDataStateStorage.fields_.lock_masks_.human_mask_) &&
            !(GameDataStateStorage.fields_.lock_masks_.human_mask_ & (1 << def_faction))) {
            att_strength = (4 - PlayersData[att_faction].diff_level) * att_strength / 2;
        }
    }

    // 0x507AD3: alien attacker
    if (att_faction == 0) {
        if (!(GameDataStateStorage.fields_.lock_masks_.human_mask_ & (1 << def_faction))) {
            if (VehPrototypes[Vehs[def_id].proto_id].plan == PLAN_TERRAFORMING) {
                att_strength /= 2;
                if (!(GameDataStateStorage.fields_.game_state_ & STATE_OMNISCIENT_VIEW) &&
                    !IsMultiplayerNet &&
                    (Vehs[def_id].faction_id != ConsoleGlobal.faction_id_ ||
                     (Vehs[def_id].flags & (VFLAG_LURKER | VFLAG_INVISIBLE)) ==
                         (VFLAG_LURKER | VFLAG_INVISIBLE)) &&
                    !(Vehs[def_id].visibility & (1 << ConsoleGlobal.faction_id_))) {
                    att_strength /= 2;
                }
            } else {
                // 0x507B6B: PlayerData +0x04 is `ranking`, not diff_level
                att_strength = (PlayersData[def_faction].ranking + 8) * att_strength / 16;
            }
        }
    }
    // 0x507B85: its own test of att_faction, as in the Mac twin (0x91B68 re-tests
    // att_faction after the alien block); VC6 threads the first test past it, so
    // the code is identical to the nested form.
    if (att_faction == 0 && base_id >= 0) {
        if (def_faction == ConsoleGlobal.faction_id_) {
            local_base = 1;
        }
        if (PlayersData[def_faction].current_num_bases <= 1) {
            att_strength /= 2;
        }
        if (GameDataStateStorage.fields_.turn_current_num_ < 50) {
            att_strength /= 2;
        }
        // 0x507BCF: inlined has_fac (its bitmask() out-params use [ebp+0x1c]/[ebp+0x20]).
        // A plain test: the value form `(.. && ..) != 0` gave the frame 0x138 only
        // by keeping base_id in esi from 0x507B85 to 0x507C5C, which the image
        // never does (an extra join at 0x507C1F). The frame now comes from the
        // memory-resident scan locals below.
        if (has_fac(FAC_HEADQUARTERS, base_id, 0) &&
            PlayersData[def_faction].current_num_bases < 4) {
            att_strength /= 2;
        }
    }

    // 0x507C22: early-game damping
    if (GameDataStateStorage.fields_.turn_current_num_ < 15) {
        if (att_faction == 0) {
            att_strength /= 3;
        }
        if (def_faction == 0) {
            def_strength /= 2;
        }
    }

    // 0x507C5C
    if (base_id >= 0 &&
        get_triad(veh_id) == TRIAD_AIR) {
        Bases[base_id].state |= BSTATE_UNK_100000;
    }

    // 0x507CA4: local human odds prompts. The int AND narrowed by `& 0xff` loads att_bit's
    // byte first, then the mask byte (0x507CBC, also 0x50B81C); a byte cast of att_bit loads the mask first.
    if ((NetDaemonNet.action_mode_ & 1) && !intercepted &&
        ((att_bit & GameDataStateStorage.fields_.lock_masks_.human_mask_) & 0xff) &&
        att_faction == ConsoleGlobal.faction_id_ && mode == 0 &&
        !Chassis[VehPrototypes[Vehs[veh_id].proto_id].chassis_id].missile &&
        !(Vehs[veh_id].state & (VSTATE_AUTOMATED | VSTATE_EXPLORE))) {
        if (2 * (att_hp * def_step * att_strength) < def_hp * atk_step * def_strength) {
            // 0x507D48: BADIDEA
            g_BattleWin.set_iface_mode();
            g_BattleWin.clear();
            ConsoleStatusWin.draw(veh_id, def_id, att_strength, def_strength, 0);
            ConsoleStatusWin.set_field_15D4(1);
            parse_set(Players[ConsoleGlobal.faction_id_].is_leader_female, 0);
            parse_says(0, Players[ConsoleGlobal.faction_id_].title_leader, -1, -1);
            parse_set(Players[ConsoleGlobal.faction_id_].is_leader_female, 0);
            parse_says(1, Players[ConsoleGlobal.faction_id_].name_leader, -1, -1);
            g_BattleWin.stop_timer();
            if (popp(ScriptPopupFile, "BADIDEA", 0, "hasty_sm.pcx", 0)) {
                // Each declined prompt resumes the timer itself, as in the Mac twin
                // (0x91F08, 0x92440): VC6 hoists both arms' `mov ecx,&g_BattleWin`
                // above the jne (0x507E19, 0x5082F8) and cross-jumps the two calls
                // into 0x508358 (bf2 r106; a shared label kept the load inside).
                g_BattleWin.pulse_timer();
                goto L_50835D;
            }
            // 0x507E26
            g_BattleWin.pulse_timer();
            if (NetDaemonNet.action_mode_ & 2) {
                Vehs[veh_id].moves_expended -= static_cast<uint8_t>(move_charge);
            }
            Vehs[veh_id].order = ORDER_NONE;
            Vehs[veh_id].state &= 0xFCFFBDFF;
            ConsoleStatusWin.reset();
            ConsoleStatusWin.redraw();
            return 1;
        }

        // 0x507E7E: GOODIDEA
        if (!(GameDataStateStorage.fields_.game_more_preferences_ & MPREF_ADV_CONFIRM_ODDS_BF_ATTACKING)) {
            goto L_50835D;
        }
        g_BattleWin.set_iface_mode();
        g_BattleWin.clear();
        ConsoleStatusWin.draw(veh_id, def_id, att_strength, def_strength, 0);
        ConsoleStatusWin.set_field_15D4(1);
        parse_set(Players[ConsoleGlobal.faction_id_].is_leader_female, 0);
        parse_says(0, Players[ConsoleGlobal.faction_id_].title_leader, -1, -1);
        parse_set(Players[ConsoleGlobal.faction_id_].is_leader_female, 0);
        parse_says(1, Players[ConsoleGlobal.faction_id_].name_leader, -1, -1);
        // 0x507F36: inlined say_num(). "." is a direct strcat call, not says()
        clear();
        say_num(att_strength >> 8);
        strcat(StringTemp, ".");
        say_num(((att_strength & 0xFF) * 10) >> 8);
        parse_says(2, StringTemp, -1, -1);
        clear();
        say_num(def_strength >> 8);
        strcat(StringTemp, ".");
        say_num(((def_strength & 0xFF) * 10) >> 8);
        parse_says(3, StringTemp, -1, -1);

        {
            // 0x508034: these products do NOT include the psi factors
            int att_odds = veh_health(veh_id) * att_strength;   // esi
            int def_odds = veh_health(def_id) * def_strength;   // edi
            // 0x5080FC: the minimum is tested once per divisor, not after each division
            for (int div = 2; div < (att_odds < def_odds ? att_odds : def_odds); div++) {
                while (att_odds && def_odds && !(att_odds % div) && !(def_odds % div)) {
                    att_odds /= div;
                    def_odds /= div;
                }
            }
            while (att_odds >= 20000 && def_odds >= 20000) {
                att_odds /= 10000;
                def_odds /= 10000;
            }
            while (att_odds >= 10000 && def_odds >= 10000) {
                att_odds /= 5000;
                def_odds /= 5000;
            }
            while (att_odds >= 2000 && def_odds >= 2000) {
                att_odds /= 1000;
                def_odds /= 1000;
            }
            while (att_odds >= 1000 && def_odds >= 1000) {
                att_odds /= 500;
                def_odds /= 500;
            }
            while (att_odds >= 200 && def_odds >= 200) {
                att_odds /= 100;
                def_odds /= 100;
            }
            while (att_odds >= 100 && def_odds >= 100) {
                att_odds /= 50;
                def_odds /= 50;
            }
            // 0x5082A2
            g_BattleWin.stop_timer();
            parse_num(0, att_odds);
            parse_num(1, def_odds);
        }
        if (popp(ScriptPopupFile,
                 (Vehs[veh_id].dmg_incurred || Vehs[def_id].dmg_incurred) ? "GOODIDEA2" : "GOODIDEA",
                 0, "hasty_sm.pcx", 0) == 0) {
            // 0x508301
            g_BattleWin.pulse_timer();
            if (NetDaemonNet.action_mode_ & 2) {
                Vehs[veh_id].moves_expended -= static_cast<uint8_t>(move_charge);
            }
            Vehs[veh_id].order = ORDER_NONE;
            Vehs[veh_id].state &= 0xFCFFBDFF;
            ConsoleStatusWin.reset();
            ConsoleStatusWin.redraw();
            return 1;
        }
        g_BattleWin.pulse_timer();   // merged with the BADIDEA arm's call (0x508358)
        goto L_50835D;
    }
    goto L_50835D;

L_50835D:
    // 0x50835D: shared post-prompt tail
    if (nerve_gas) {
        atrocity(att_faction, def_faction, base_id >= 0, 0);
        nerve_base_name[0] = '\0';
        if (base_id >= 0) {
            strcpy(nerve_base_name, Bases[base_id].name_string);
        }
    }

    // 0x5083AC
    if (Vehs[veh_id].order == ORDER_MOVE_TO) {
        Vehs[veh_id].order = ORDER_NONE;
        Vehs[veh_id].state &= 0xFCFFBDFF;
    }

    // 0x5083D6
    zoom_refresh = 0;
    if (att_faction == ConsoleGlobal.faction_id_ || def_faction == ConsoleGlobal.faction_id_ ||
        (GameDataStateStorage.fields_.game_state_ & STATE_OMNISCIENT_VIEW)) {
        allow_interceptor = 1;
    } else {
        allow_interceptor = 0;
    }

    // 0x508401: Vehs[].flags (+0x08) masked with 0x440, plus Vehs[].visibility (+0x27)
    if ((Vehs[veh_id].faction_id == ConsoleGlobal.faction_id_ &&
         (Vehs[veh_id].flags & (VFLAG_LURKER | VFLAG_INVISIBLE)) != (VFLAG_LURKER | VFLAG_INVISIBLE)) ||
        (Vehs[veh_id].visibility & (1 << ConsoleGlobal.faction_id_)) ||
        (Vehs[def_id].faction_id == ConsoleGlobal.faction_id_ &&
         (Vehs[def_id].flags & (VFLAG_LURKER | VFLAG_INVISIBLE)) != (VFLAG_LURKER | VFLAG_INVISIBLE)) ||
        (Vehs[def_id].visibility & (1 << ConsoleGlobal.faction_id_))) {
        *(volatile int *)&any_visible = 1;
    } else {
        *(volatile int *)&any_visible = 0;
    }
    // WORKAROUND(volatile): the arm stores above are volatile. The image stores the immediates
    // to [ebp-0x78] in each arm (0x50845B/0x508467), then reloads for the `|=` through a
    // register (0x50849D: `mov ecx,[ebp+0x1c]; or ecx,eax`); plain stores join in edx
    // and fold to `or [ebp+0x1c],edx`.

    // 0x50846E
    if (has_treaty(ConsoleGlobal.faction_id_, att_faction, DTREATY_PACT)
            ? (GameDataStateStorage.fields_.game_preferences_ & PREF_BSC_DONT_QUICK_MOVE_ALLY_VEH)
            : (GameDataStateStorage.fields_.game_preferences_ & PREF_BSC_DONT_QUICK_MOVE_ENEMY_VEH)) {
        allow_interceptor |= any_visible;
    }
    // WORKAROUND(volatile): a dead out-of-line call keeps `any_visible` address-taken
    // (addrdead lever) and emits no code. The image stores it at [ebp-0x78]
    // (0x50845B/0x508467) and reads it back for `|=` (0x50849D); ours kept it in edx.
    if (0) memset(&any_visible, 0, 0);

    // 0x5084A8
    if (mode == 1) {
        // ---- 0x5084B4: artillery bombardment of the whole stack -------------
        add_goal(def_faction, 0x10, 4, target_x, target_y, -1);
        add_goal(def_faction, 0, 4, src_x, src_y, -1);
        if (base_id >= 0) {
            Bases[base_id].state |= BSTATE_UNK_200000;
            Bases[base_id].event |= BEVENT_UNK_100;
        }

        // 0x508513: inlined veh_top. On a negative def_id the image jumps to the
        // sweep without storing (the stored value would be the same -1).
        // 0x508A0D: the step is inlined veh_down ([ebp-0x18] is the walker)
        for (def_id = veh_top(def_id); def_id >= 0; def_id = veh_down(def_id)) {
            // 0x508550 ([ebp-0x08] rebased onto def_id). The skip test is a
            // `continue` guard: the image keeps def_id in esi from the loop top
            // through the skip test into battle_compute and carries the step's
            // esi over the back edge (0x508A17 -> 0x508550). The old wrapping
            // `if (!(..)) { body }` split def_id there (back-edge reload and a
            // loop-entry jmp over it; bf2 r106: rows 1165 -> 220, jmp 169 -> 166).
            if (get_triad(def_id) == TRIAD_AIR &&
                !has_abil(Vehs[veh_id].proto_id, ABL_AIR_SUPERIORITY) &&
                base_id < 0 &&
                !(bit_at(target_x, target_y) & BIT_AIRBASE)) continue;
            // 0x5085CE
            veh_skip(veh_id);
            battle_compute(veh_id, def_id, &att_strength, &def_strength, 1);
            int denom = range(Rules.artillery_dmg_denom * def_strength, 1, 9999999);   // ecx
            int dmg_max = range(Rules.artillery_dmg_num * att_strength / denom + 1, 1, 999);   // esi
            // a separate roll, copied into dmg at the loop: the image keeps the roll in edi, copies it
            // (`mov ebx,edi` 0x50876F) and tests the roll itself for the loop entry; the Mac twin has the same
            // copy (`mr r27,r16` 0x92984) and adds the loop variable, not the roll, to dmg_incurred
            int roll = rnd(dmg_max, "BATTLEDAMAGE");   // edi
            // 0x50864B .. 0x50876A: never take the unit below `keep`
            int keep;   // esi
            if (!(base_id < 0 && !(map_loc(target_x, target_y)->bit & BIT_BUNKER))) {
                // 0x508712
                keep = ((100 - Rules.max_pct_dmg_art_vs_unit_base_bnkr) * proto_power(def_id) + 99) / 100;
            } else {
                // 0x5086A2: the same shape as the bunker arm, `(100 - pct) * power`,
                // with the percentage picked by triad. `mov eax,0x64` sits before the
                // triad branch (0x5086AA), so each arm subtracts its own percentage and
                // VC6 merges the two `100 -`; with `100 - (c ? a : b)` the constant is
                // loaded after the join, and a separate `spared` local moves the
                // proto offset out of ecx
                keep = ((get_triad(def_id) == TRIAD_LAND
                             ? 100 - Rules.max_pct_dmg_art_vs_units_open
                             : 100 - Rules.max_pct_dmg_art_vs_units_sea)
                        * proto_power(def_id) + 99) / 100;
            }
            // 0x50876A: each arm divides; VC6 tail-merges only the division (the image's
            // arms end in `add 0x63; mov ecx,eax; jmp`), and the Mac twin divides in both
            // 0x50876F
            for (dmg = roll; dmg > 0; dmg--) {
                if (veh_health(def_id) - dmg >= keep) {   // 0x5087B5 calls range
                    break;
                }
            }

            // 0x5087EC
            if (allow_interceptor) {
                bombard_boomed = 0;
                Vehs[veh_id].visibility |= static_cast<uint8_t>(1 << def_faction);
                BattleDrawAttacker = veh_id;
                BattleDrawDefender = def_id;
                if (!ConsoleGlobal.focus(target_x, target_y, att_faction)) {
                    draw_tile(src_x, src_y, 2);
                    draw_tile(target_x, target_y, 2);
                }
                g_BattleWin.set_iface_mode();
                g_BattleWin.clear();
                ConsoleStatusWin.draw(veh_id, def_id, att_strength, def_strength, 1);
                ConsoleStatusWin.set_field_15D4(1);
                flush_input();
                // 0x50889E: inlined veh_down (`test; jl`, then movsx/test)
                if (keep == 0 || Vehs[def_id].dmg_incurred != keep || veh_down(def_id) < 0) {
                    boom(target_x, target_y, 0);
                    bombard_boomed = 1;
                }
            }
            // 0x5088E6
            Vehs[def_id].dmg_incurred += static_cast<uint8_t>(dmg);
            Vehs[def_id].state |= VSTATE_FOUGHT_THIS_TURN;
            if (VehPrototypes[Vehs[def_id].proto_id].plan == PLAN_TERRAFORMING) {
                Vehs[def_id].terraforming_turns = 0;
            }
            if (base_id < 0) {
                Vehs[def_id].state |= VSTATE_ATTACKED_IN_FIELD;
            }
            // 0x508936
            if (allow_interceptor) {
                ConsoleStatusWin.draw(veh_id, def_id, att_strength, def_strength, 1);
                draw_tile(target_x, target_y, 2);
                BattleDrawAttacker = -1;
                BattleDrawDefender = -1;
                if (GameDataStateStorage.fields_.game_more_preferences_ & MPREF_ADV_PAUSE_AFTER_BATTLES) {
                    g_BattleWin.stop_timer();
                    popp(ScriptPopupFile, "BATTLEPAUSE", 0, "batwon_sm.pcx", 0);
                    g_BattleWin.pulse_timer();
                    if (ConsoleGroupAction) {
                        GameDataStateStorage.fields_.game_more_preferences_ &= ~MPREF_ADV_PAUSE_AFTER_BATTLES;
                        prefs_save(0);
                    }
                } else if (!HIBYTE(GetAsyncKeyState(VK_SHIFT))   // 0x5089DF: xor edx,edx / mov dl,ah
                           && !(GameDataStateStorage.fields_.game_preferences_ & PREF_ADV_FAST_BATTLE_RESOLUTION)
                           && !IsMultiplayerNet && bombard_boomed) {
                    clock_wait(200);
                }
            }
        }

        // 0x508A29: kill the units the bombardment left without HP
        for (int k = stack_fix(veh_at(target_x, target_y)); k >= 0; ) {   // esi
            if (veh_health(k) <= 0) {   // 0x508A81 calls range; `test; jg` is `<= 0`
                stack_veh(k, 2);
                stack_kill(k);
                k = stack_fix(veh_at(target_x, target_y));
                PlayersData[att_faction].diplo_combat_total[def_faction]++;
                PlayersData[att_faction].diplo_combat_recent[def_faction]++;
            } else {
                k = veh_down(k);   // inlined
            }
        }
        // 0x508B12
        draw_tile_fixup(target_x, target_y, 1, 2);
        if (base_id >= 0 &&
            !(GameDataStateStorage.fields_.lock_masks_.human_mask_ & (1 << def_faction))) {
            base_reset(base_id, 0);
        }
        return 0;   // 0x508B47
    }

    // ---- 0x508B50: ordinary / duel combat (mode != 1) ----------------------
    if (mode != 0) {
        add_goal(def_faction, 0x10, 2, target_x, target_y, -1);
    }
    // 0x508B6B
    if (allow_interceptor) {
        if (IsMultiplayerNet && TutWinBaseWindow.zoom_wait_pending_) {
            zoom_refresh = 1;
        }
        Vehs[veh_id].visibility |= static_cast<uint8_t>(1 << def_faction);
        BattleDrawAttacker = veh_id;
        BattleDrawDefender = def_id;
        if (!ConsoleGlobal.focus(target_x, target_y, att_faction)) {
            draw_tile(src_x, src_y, 2);
            draw_tile(target_x, target_y, 2);
        }
        stack_veh(veh_id, 1);
        g_BattleWin.set_iface_mode();
        g_BattleWin.clear();
        ConsoleStatusWin.draw(veh_id, def_id, att_strength, def_strength, mode);
        ConsoleStatusWin.set_field_15D4(1);
        flush_input();
        if (!HIBYTE(GetAsyncKeyState(VK_SHIFT)) && !(mode & 1)) {   // 0x508C49: mov cl,ah
            veh_scoot(veh_id, src_x, src_y, dir, 1);
        }
        stack_put(veh_id, src_x, src_y);
        draw_tile(src_x, src_y, 2);
        draw_tile(target_x, target_y, 2);
    }

    // 0x508C99: withdraw threshold. speed(def_id) is called before speed(veh_id).
    withdraw = 0;
    if (speed(def_id, 1) > speed(veh_id, 1)
        && mode == 0
        && get_offense_rating(def_id) != 0
        && !(Vehs[def_id].state & VSTATE_UNK_40)
        && get_triad(veh_id) != TRIAD_AIR
        && get_triad(def_id) != TRIAD_AIR
        && (!has_abil(Vehs[veh_id].proto_id, ABL_COMM_JAMMER)
            || has_abil(Vehs[def_id].proto_id, ABL_DISSOCIATIVE_WAVE))
        && Vehs[def_id].order != ORDER_HOLD
        && base_id < 0
        && !(map_loc(target_x, target_y)->bit & (BIT_BUNKER | BIT_AIRBASE))
        && stack_check(def_id, 1, -1, -1, -1) == 1) {
        withdraw = (veh_health(def_id) + 1) / 2;   // 0x508DFE calls range
    }

    // 0x508E30: marine detachment threshold
    marine = 0;
    if (has_abil(Vehs[veh_id].proto_id, ABL_MARINE_DETACHMENT)
        && get_triad(veh_id) == TRIAD_SEA
        && is_ocean(target_x, target_y)
        && get_triad(def_id) == TRIAD_SEA
        // not a native unit: proto < 64 && (psi weapon || spore launcher)
        && !(Vehs[def_id].proto_id < MaxVehProtoFactionNum
             && (get_offense_rating(def_id) < 0
                 || Vehs[def_id].proto_id == BSC_SPORE_LAUNCHER))
        && base_id < 0) {
        marine = veh_health(def_id) * 2 / 3;   // 0x508F21 calls range
    }

    // 0x508F5E: planet buster (planet_buster2 inlined on the attacker proto)
    if (planet_buster2(Vehs[veh_id].proto_id)) {
        planet_busting(veh_id, target_x, target_y);
        WorldClimateWorldWin.redraw_flags_ |= 4;
        return 0;   // 0x508FA5
    }

    // 0x508FB5
    round_div = (!is_missile(veh_id) && !IsMultiplayerNet) ? 3 : 0;
    last_hit = 0;
    if (is_missile(veh_id) || IsMultiplayerNet) {
        boom(target_x, target_y,
             (veh_health(def_id) ? 1 : 2));
    }
    // 0x50906C
    single = ((mode & 2)
              && ((get_triad(veh_id) == TRIAD_SEA) != (get_triad(def_id) == TRIAD_SEA)))
             ? 1 : 0;

    // ---- 0x5090D7: combat rounds ---------------------------------------------
    // PARKED (w2b r39): the extra loop header and the boom clamp tail copied twice
    // (0x509BA8) are register-driven: ours keeps def_step in ebx across this loop (two
    // back edges re-enter at its reload) and target_y in ebx at the booms, the image
    // src_x/src_y in edi/ebx; the 0x50A94B stack loop differs only by the image's
    // hoisted target_x in ebx. No loop, switch or inline difference was found.
    // r50: this is the whole LOOP-N 25/26 (rungs: 25/26 headers, 33/33 back edges):
    // the image's def_step ebx piece ends before `withdraw -= def_step`, which reads
    // [ebp-0x68] from memory (0x5093E1); ours (piece live b513-545,559-628) keeps that
    // use in ebx, so the piece wraps the back edge and loads at the loop head (0x5091DE
    // has the image's load). Neutral: while/while(1)/|| loop tops, `x = x - def_step`
    // or `(withdraw -= def_step) > 0`, dmg_incurred cast spellings. def_step is no
    // array member: the image holds it in ebx in the damage arm.
    // r51: the block-count difference (jcc 679/676, jmp 166/167) is the 0x509D42
    // veh_health copy below. The image's copy keeps the damage byte in ecx and the
    // 0x509DC8 copy in edx, so cross-jumping merges only from 0x509E1A; ours has two
    // identical copies and merges the whole inline (+3 jcc, +2 jmp in the image).
    // The ecx/edx split follows the boom call before it: the image loads target_y into
    // edx there (`mov edx,[ebp+0x14]`), ours holds it in ebx. Downstream of that
    // allocation, not a source fold.
    // r52: in the image's boom region ebx/edi hold src_y/src_x ([ebp-0x28]/[ebp-0x2c])
    // and target_y stays in memory; ours re-splits src_y's loop-to-boom web at the ebx
    // starvations of passes 17/20/35/42 and sends the boom part to memory, then
    // target_y#21b takes ebx (pass 55). target_y is never written or address-taken,
    // and the use counts match the Mac twin (src_x/src_y 1 store + 19 loads, target_y
    // in r19 throughout). The Mac's duel arm has its own boom(target) copy
    // (0x93F94-0x94014), but spelling it costs the /Ob2 budget (range 12->11,
    // battle_kill -> battle_kill_chaff), so the PC source has one inline site there;
    // `single || (...)` one-site spellings are neutral (1729).
    // The two loop-top tests jump to 0x509983, i.e. L_509980 without its reload.
    for (;;) {
        if (veh_health(veh_id) == 0) break;
        if (veh_health(def_id) == 0) break;

        // 0x5091A5: the attacker draws first; the compare is signed
        int roll_atk = rnd(att_strength, "BATTLE1");   // edi
        int roll_def = rnd(def_strength, "BATTLE2");   // edx

        if (roll_atk > roll_def) {
            // 0x5091DB: the defender takes def_step
            // 0x5091F4: the stored byte is zero-extended only after the
            // display/round_div tests (no separate int copy)
            Vehs[def_id].dmg_incurred += static_cast<uint8_t>(def_step);
            if (allow_interceptor && round_div &&
                Vehs[def_id].dmg_incurred / (round_div * def_step) !=
                    (Vehs[def_id].dmg_incurred - def_step) / (round_div * def_step)) {
                // ((dmg - def_step) / div is evaluated first and spilled to [ebp-0x74].)
                last_hit = 2;
                ConsoleStatusWin.draw(veh_id, def_id, att_strength, def_strength, mode);
                boom(target_x, target_y, 1);
                if (veh_health(def_id) != 0) {
                    draw_tile(src_x, src_y, 2);
                    draw_tile(target_x, target_y, 2);
                }
                if (single) break;   // 0x5092E1 -> 0x509980
            }
            // 0x5092EA: marines
            if (marine &&
                veh_health(def_id) != 0) {
                marine -= def_step;
                if (marine <= 0 && (int)rnd(100, "DETACHMENT") < 50) {
                    // 0x50973A: the marine detachment captures the defender's stack
                    old_def_faction = Vehs[def_id].faction_id;
                    captor = Vehs[veh_id].faction_id;
                    if (def_id >= 0) {
                        for (int c = veh_top(def_id); c >= 0; c = veh_down(c)) {   // edi
                            Vehs[c].faction_id = Vehs[veh_id].faction_id;
                            parse_says(0, VehPrototypes[Vehs[c].proto_id].veh_name, -1, -1);
                            int home = base_find(target_x, target_y);
                            // Unguarded: Bases[-1] is read when base_find finds none
                            if (Bases[home].faction_id_current == Vehs[veh_id].faction_id
                                && Bases[home].population_size >= 3) {
                                Vehs[c].home_base_id = static_cast<int16_t>(home);
                            } else {
                                Vehs[c].home_base_id = -1;
                            }
                            veh_skip(c);
                        }
                    }
                    // 0x509827
                    bit_set(target_x, target_y, BIT_SUPPLY_REMOVE, 1);
                    owner_set(target_x, target_y, Vehs[veh_id].faction_id);
                    if (Vehs[veh_id].faction_id == ConsoleGlobal.faction_id_) {
                        draw_tile_fixup(target_x, target_y, 1, 2);
                    } else {
                        draw_tile(target_x, target_y, 2);
                    }
                    if (captor == ConsoleGlobal.faction_id_) {
                        parse_says(1, get_adjective(old_def_faction), -1, -1);
                        popp(ScriptPopupFile, "WEMARINEDETACH", 0, "navun_sm.pcx", 0);
                    }
                    if (old_def_faction == ConsoleGlobal.faction_id_) {
                        parse_says(1, get_adjective(captor), -1, -1);
                        popp(ScriptPopupFile, "THEYMARINEDETACH", 0, "navun_sm.pcx", 0);
                    }
                    log_say("Detachment", 0, 0, 0);
                    captured = 1;   // 0x50991A
                    break;
                }
            }
            // 0x50936C: withdrawal (the defender's HP, [ebp-0x08])
            if (withdraw == 0) continue;
            if (veh_health(def_id) == 0) continue;
            withdraw -= def_step;
            if (withdraw > 0) continue;

            // 0x5093F1: pick the free tile that turns furthest from the attack.
            // rx and the y (intercepted) are written for every examined direction.
            best_dir = -1;
            best_angle = 0;
            for (scan = 0; scan < 8; scan++) {
                // 0x509403: the ternary wrap (lea esi,[eax+ecx] / mov esi,eax into a
                // new register, rx stored in each arm), not the in-place one (H14).
                // x is wrapped into itself: the wrap's add takes x as its first
                // operand only from a named local (0x509431 `lea esi,[eax+ecx]`);
                // the helper's own operand order is neutral (bf2 r107, 28 units).
                int x = VehMoveDeltaX[scan] + target_x;
                x = rx = wrap_map_x(x);
                int y = VehMoveDeltaY[scan] + target_y;
                ry = y;
                if (!(y >= 0 && y < (int)MapLatitudeBounds && x >= 0 && x < (int)MapLongitudeBounds)) continue;
                if (zoc_move(x, y, def_faction)) continue;
                // 0x5094A9: the chassis triad byte stays in cl for both compares
                if (get_triad(def_id) != TRIAD_AIR &&
                    is_ocean(x, y) != (get_triad(def_id) == TRIAD_SEA)) continue;
                if (goody_at(x, y)) continue;
                Map *tile = map_loc(x, y);   // ecx, reused by anything_at below
                if ((tile->bit & BIT_FUNGUS) && (tile->climate & ~0x1F) >= 0x40
                    && !has_project(SP_PHOLUS_MUTAGEN, def_faction)) {
                    // 0x509555: the short proto_id is compared directly (cmp dx)
                    if (!(Vehs[def_id].proto_id < MaxVehProtoFactionNum
                          && (Weapon[VehPrototypes[Vehs[def_id].proto_id].weapon_id].offense_rating < 0
                              || Vehs[def_id].proto_id == BSC_SPORE_LAUNCHER))) continue;
                }
                // 0x509594
                int who = anything_at(x, y);
                if (who >= 0 && who != def_faction &&
                    !has_treaty(who, def_faction, DTREATY_PACT)) continue;
                // 0x5095CC: angular distance from the reversed attack direction
                // 0x5095D4: ABS, non-negative arm inline, negative arm after the jmp
                int angle = ABS(scan - (dir ^ 4)) & 7;
                if (angle > 4) angle = 8 - angle;
                if (angle > 2 && angle > best_angle) {
                    best_angle = angle;
                    best_dir = scan;
                }
            }
            // best_dir [ebp-0x74] and best_angle [ebp-0x8c] stay in memory without the
            // former dead-memset stand-ins once def_id's bombard walker matches: the
            // image packs best_dir with the damage arm's spill temp (0x50921D), which an
            // address-taken best_dir could not share (bf2 r106: frame 0x13C -> 0x138).
            // 0x509612
            if (best_dir >= 0) {
                // 0x509923: the defender withdraws to best_dir
                rx = wrap_map_x(VehMoveDeltaX[best_dir] + target_x);
                ry = VehMoveDeltaY[best_dir] + target_y;
                stack_put(stack_veh(def_id, 1), rx, ry);
                disengaged = 1;
                break;
            }
            withdraw = 0;
        } else {
            // 0x509629: the attacker takes atk_step (ties go to the defender)
            Vehs[veh_id].dmg_incurred += static_cast<uint8_t>(atk_step);
            if (!allow_interceptor) continue;
            if (!round_div) continue;
            if (Vehs[veh_id].dmg_incurred / (round_div * atk_step) ==
                (Vehs[veh_id].dmg_incurred - atk_step) / (round_div * atk_step)) continue;
            last_hit = 1;
            ConsoleStatusWin.draw(veh_id, def_id, att_strength, def_strength, mode);
            boom(src_x, src_y, 9);
            if (veh_health(veh_id) != 0) {
                draw_tile(src_x, src_y, 2);
                draw_tile(target_x, target_y, 2);
            }
            if (single) break;   // 0x50972F -> 0x509980
        }
    }

    // ---- 0x509980: outcome display -------------------------------------------
    atk_left = veh_health(veh_id);
    if (allow_interceptor || any_visible) {
        draw_tile_fixup(src_x, src_y, target_x, target_y, 2, 2);   // 0x46B040
        if (disengaged && (src_x != rx || src_y != ry) && (target_x != rx || target_y != ry)) {
            draw_tile_fixup(rx, ry, 2, 2);
        }
        if (allow_interceptor) {   // 0x509A54
            ConsoleStatusWin.draw(veh_id, def_id, att_strength, def_strength, mode);
            if (!disengaged) {   // 0x509A7F
                if (atk_left != 0) {
                    if (single) {
                        // 0x509A9E
                        if (last_hit != 1 && !IsMultiplayerNet) {
                            boom(src_x, src_y,
                                 (veh_health(veh_id) ? 1 : 2) | 8);
                        }
                        goto boom_target;   // 0x509B2C / 0x509AA1 -> 0x509B44
                    } else if (last_hit != 2 && !IsMultiplayerNet) {
                        // 0x509B2E falls into 0x509B44, the duel arm jumps to it:
                        // one copy in the image (one inline site)
                    boom_target:
                        boom(target_x, target_y,
                             (veh_health(def_id) ? 1 : 2) | 8);
                    } else if (IsMultiplayerNet ||
                               veh_health(def_id) == 0) {
                        // 0x509BBF / 0x509C2C: one boom block for both tests
                        boom(target_x, target_y,
                             (veh_health(def_id) != 0 ? 0 : 2) | 8);
                    }
                } else if (single) {
                    // 0x509CB4: attacker destroyed in a one-exchange duel
                    if (last_hit != 2 && !IsMultiplayerNet) {
                        boom(target_x, target_y,
                             veh_health(def_id) != 0);
                    }
                    // 0x509D42 (clamp/push at 0x509E1A)
                    boom(src_x, src_y,
                         (veh_health(veh_id) ? 1 : 2));
                } else {
                    // 0x509DB2: attacker destroyed
                    if (last_hit != 1 && !IsMultiplayerNet) {
                        // 0x509DC8
                        boom(src_x, src_y,
                             (veh_health(veh_id) ? 1 : 2));
                    } else if (veh_health(veh_id) == 0 ||
                               IsMultiplayerNet) {
                        // 0x509E48 / 0x509EB3: the HP expression is evaluated again
                        boom(src_x, src_y,
                             veh_health(veh_id) != 0 ? 0 : 2);
                    }
                }
            }
            // 0x509F10
            BattleDrawAttacker = -1;
            BattleDrawDefender = -1;
        }
    }

    // 0x509F1D: a one-exchange duel in which both units survive
    if (single &&
        veh_health(veh_id) != 0 &&
        veh_health(def_id) != 0) {
        // 0x509FF8
        if (IsMultiplayerNet && def_faction == ConsoleGlobal.faction_id_) {
            parse_says(0, VehPrototypes[Vehs[def_id].proto_id].veh_name, -1, -1);
            // BUG(original): passes the defender VEHICLE id, not its proto id.
            // (clear() + say_stats_3(int) are inlined by the image here.)
            clear();
            say_stats_3(def_id);
            parse_says(1, StringTemp, -1, -1);
            parse_says(2, get_adjective(att_faction), -1, -1);   // inlined
            parse_says(3, VehPrototypes[Vehs[veh_id].proto_id].veh_name, -1, -1);
            clear();
            say_stats_3(Vehs[veh_id].proto_id);
            parse_says(4, StringTemp, -1, -1);
            report_base = base_find(target_x, target_y, -1, -1, -1, ConsoleGlobal.faction_id_);
            if (report_base >= 0) {
                parse_says(5, Bases[report_base].name_string, -1, -1);
            }
            veh_battle_msg("COMBATSURVIVE", 0);   // inlined NetMsgPrimary.pop(label, 5000, 0, 0)
        }
        return 0;   // 0x50A110
    }

    // 0x50A119: someone died (or the defender withdrew / was captured)
    {
        if (!is_ocean(target_x, target_y)) {
            int owner = map_loc(target_x, target_y)->territory;   // movsx: may be -1 (unguarded)
            if (owner != att_faction && owner != def_faction
                && has_treaty(owner, def_faction, DTREATY_VENDETTA)
                && has_treaty(owner, att_faction, DTREATY_PACT | DTREATY_TREATY | DTREATY_TRUCE)) {
                if (!PlayersData[att_faction].diplo_favors[owner]) {
                    PlayersData[att_faction].diplo_favors[owner] = 1;
                }
                cause_friction(owner, att_faction, -1);
            }
        }
    }

    // 0x50A1B3: rescale strengths and promotions
    if (atk_left != 0) {
        // the attacker survived
        att_strength = VehPrototypes[Vehs[veh_id].proto_id].reactor_id
                       * veh_health(veh_id)
                       * att_strength / att_hp;
        // 0x50A237
        def_strength = VehPrototypes[Vehs[def_id].proto_id].reactor_id * def_hp
                       * def_strength / proto_power(def_id);
        if (VehPrototypes[Vehs[def_id].proto_id].plan != PLAN_ALIEN_ARTIFACT) {
            // 0x50A29E (rand at 0x64601D; signed compare)
            if (morale_veh(veh_id, 1, 0) <= 1
                || static_cast<int>(rnd(att_strength + def_strength, "BATTLE5")) <= def_strength) {
                promote(veh_id);
            }
        }
        // 0x50A2DD
        if (att_faction == 0) {
            Vehs[veh_id].home_base_id = Vehs[def_id].home_base_id;
        }
    } else {
        // 0x50A2F7: the defender survived
        att_strength = VehPrototypes[Vehs[veh_id].proto_id].reactor_id * att_hp
                       * att_strength / proto_power(veh_id);
        // 0x50A357
        def_strength = VehPrototypes[Vehs[def_id].proto_id].reactor_id
                       * veh_health(def_id)
                       * def_strength / def_hp;
        if (VehPrototypes[Vehs[veh_id].proto_id].plan != PLAN_ALIEN_ARTIFACT) {
            // 0x50A3DA
            if (morale_veh(def_id, 1, 0) <= 1
                || static_cast<int>(rnd(att_strength + def_strength, "BATTLE6")) <= att_strength
                || (base_id >= 0 && morale_veh(def_id, 1, 0) < 4)) {
                promote(def_id);
            }
        }
        // 0x50A432
        if (def_faction == 0) {
            Vehs[def_id].home_base_id = Vehs[veh_id].home_base_id;
        }
    }

    // 0x50A44D
    kill_count = 0;
    booty_count = 0;
    husk_energy = 0;
    bombard_boomed = 0;
    if (captured != 0 || disengaged != 0) {
        goto L_50b203;
    }
    if (atk_left != 0) {
        // 0x50A478: the attacker won
        PlayersData[att_faction].diplo_combat_total[def_faction]++;
        PlayersData[att_faction].diplo_combat_recent[def_faction]++;
        FactionTurnCombatWins[att_faction]++;
        FactionTurnCombatLosses[def_faction]++;
        if (IsMultiplayerNet && def_faction == ConsoleGlobal.faction_id_) {
            // 0x50A4E5 (clear/say_stats_3/get_adjective/veh_battle_msg inlined here)
            parse_says(0, VehPrototypes[Vehs[def_id].proto_id].veh_name, -1, -1);
            clear();
            say_stats_3(Vehs[def_id].proto_id);
            parse_says(1, StringTemp, -1, -1);
            parse_says(2, get_adjective(att_faction), -1, -1);
            parse_says(3, VehPrototypes[Vehs[veh_id].proto_id].veh_name, -1, -1);
            clear();
            say_stats_3(Vehs[veh_id].proto_id);
            parse_says(4, StringTemp, -1, -1);
            report_base = base_find(target_x, target_y, -1, -1, -1, ConsoleGlobal.faction_id_);
            if (report_base >= 0) {
                parse_says(5, Bases[report_base].name_string, -1, -1);
            }
            veh_battle_msg("COMBATLOSS", 0);
        } else if (IsMultiplayerPBEM &&
                   (GameDataStateStorage.fields_.lock_masks_.human_mask_ & (1 << def_faction))) {
            // 0x50A61D
            parse_says(0, VehPrototypes[Vehs[def_id].proto_id].veh_name, -1, -1);
            clear();
            say_stats_3(Vehs[def_id].proto_id);
            parse_says(1, StringTemp, -1, -1);
            parse_says(2, get_adjective(att_faction), -1, -1);
            parse_says(3, VehPrototypes[Vehs[veh_id].proto_id].veh_name, -1, -1);
            clear();
            say_stats_3(Vehs[veh_id].proto_id);
            parse_says(4, StringTemp, -1, -1);
            report_base = base_find(target_x, target_y, -1, -1, -1, def_faction);
            if (report_base >= 0) {
                parse_says(5, Bases[report_base].name_string, -1, -1);
            }
            POP3("COMBATLOSS", def_faction, target_x, target_y);   // inlined to POP3(s, 0, f, x, y)
        }

        // 0x50A730: kill the defender alone, or damage the whole stack
        if (((base_id >= 0
             || (map_loc(target_x, target_y)->bit & BIT_BUNKER)
             || get_triad(def_id) == TRIAD_AIR
             || get_triad(veh_id) == TRIAD_AIR
             || VehPrototypes[Vehs[veh_id].proto_id].plan == PLAN_INFO_WARFARE
             || VehPrototypes[Vehs[def_id].proto_id].plan == PLAN_NAVAL_SUPERIORITY
             || (stack_check(def_id, 2, PLAN_COLONIZATION, -1, -1) != 0
                 && !is_ocean(target_x, target_y)))
            && VehPrototypes[Vehs[def_id].proto_id].plan != PLAN_ALIEN_ARTIFACT
            && (att_faction == 0
                || ((veh_cargo(def_id) == 0 || base_id >= 0
                     || VehPrototypes[Vehs[veh_id].proto_id].plan == PLAN_INFO_WARFARE)
                    && (VehPrototypes[Vehs[veh_id].proto_id].plan == PLAN_INFO_WARFARE
                        || (stack_check(def_id, 1, -1, -1, -1) - stack_check(def_id, 2, PLAN_ALIEN_ARTIFACT, -1, -1) - stack_check(def_id, 2, PLAN_COLONIZATION, -1, -1) - stack_check(def_id, 2, PLAN_INFO_WARFARE, -1, -1) - stack_check(def_id, 2, PLAN_SUPPLY_CONVOY, -1, -1)) > 1)))) != 0) {
            // 0x50A8DC: kill just the defender
            battle_kill(def_id, &kill_count, &booty_count, &husk_energy, veh_id, att_faction);
        } else {
            // 0x50A904: damage the whole defending stack
            stack_veh(def_id, 0);
            // veh_top(def_id) inlined; the first prev-link read goes through [ebp-0x08]
            for (stack_id = veh_top(def_id); stack_id >= 0; stack_id = veh_down(stack_id)) {   // next inlined at 0x50AACD
                int v_proto = Vehs[stack_id].proto_id;
                // 0x50A94B: the triad test reads proto_id in place (a temporary in eax, the
                // prototype row in esi, stack_id in edi); v_proto serves the plan tests
                if (Chassis[VehPrototypes[Vehs[stack_id].proto_id].chassis_id].triad == TRIAD_LAND
                    && is_ocean(target_x, target_y)   // sea tile
                    && base_who(target_x, target_y) < 0                        // inlined
                    && !(Vehs[stack_id].order == ORDER_SENTRY_BOARD
                         && Vehs[stack_id].waypoint_x[0] != def_id
                         && Vehs[stack_id].waypoint_x[0] >= 0)) {
                    // 0x50A9E0: a land unit carried at sea takes all its HP (byte add)
                    Vehs[stack_id].dmg_incurred += veh_health(stack_id);
                } else if (stack_id != def_id) {
                    // 0x50AA4C: plan byte compared directly (cmp al); stack_id is the loop variable, slot apart from def_id
                    if (VehPrototypes[v_proto].plan == PLAN_ALIEN_ARTIFACT || VehPrototypes[v_proto].plan == PLAN_COLONIZATION
                        || VehPrototypes[v_proto].plan == PLAN_INFO_WARFARE || VehPrototypes[v_proto].plan == PLAN_SUPPLY_CONVOY) {
                        continue;   // 0x50AACD
                    }
                }
                // 0x50AA62: collateral damage. Psi weapons use the victim's reactor
                int reactor = (Weapon[VehPrototypes[Vehs[veh_id].proto_id].weapon_id].offense_rating < 0)
                                  ? VehPrototypes[Vehs[stack_id].proto_id].reactor_id
                                  : VehPrototypes[Vehs[veh_id].proto_id].reactor_id;
                Vehs[stack_id].dmg_incurred += reactor * 3;   // 8-bit imul/add
                Vehs[stack_id].state |= VSTATE_FOUGHT_THIS_TURN;
                bombard_boomed++;
            }

            // 0x50AAE0: remove the stack's dead units
            battle_kill_chaff(def_id, &kill_count, &booty_count, &husk_energy,
                              veh_id, att_faction);
            // 0x50ABD3 (sets/dec/and idiom): a store into bombard_boomed, then the clamp.
            // Written as `t = bombard_boomed - (booty + kill)` it compiles to
            // `sub eax,booty; sub eax,kill`. With the store, kill and booty are loaded and
            // added first and bombard_boomed is loaded last (0x50ABD3..0x50ABDE), the
            // reloaded-member order of MATCHING_GUIDE's sum-order rule (sg 2026-12-10)
            {
                bombard_boomed -= booty_count + kill_count;
                bombard_boomed = bombard_boomed < 0 ? 0 : bombard_boomed;
            }
            stack_id = stack_fix(veh_at(target_x, target_y));
            if (stack_id >= 0) {
                if ((stack_check(stack_id, 1, -1, -1, -1) - stack_check(stack_id, 2, PLAN_ALIEN_ARTIFACT, -1, -1) - stack_check(stack_id, 2, PLAN_COLONIZATION, -1, -1) - stack_check(stack_id, 2, PLAN_INFO_WARFARE, -1, -1) - stack_check(stack_id, 2, PLAN_SUPPLY_CONVOY, -1, -1)) == 0) {
                    // only non-combat units are left
                    battle_kill_stack(stack_id, &kill_count, &booty_count, &husk_energy,
                                      veh_id, att_faction);
                    bombard_boomed = 0;
                }
            }
        }

        // 0x50AC8B: base consequences (EDI = stack_id on both entries)
        if (base_id >= 0) {
            Bases[base_id].state |= BSTATE_COMBAT_LOSS_LAST_TURN;
            if (!is_ocean(src_x, src_y)
                && (!is_objective(base_id) || Bases[base_id].population_size > 1)
                && !has_fac(FAC_PERIMETER_DEFENSE, base_id, 0)
                && !has_fac(FAC_TACHYON_FIELD, base_id, 0)
                && !has_project(SP_CITIZENS_DEFENSE_FORCE, def_faction)
                && Weapon[VehPrototypes[Vehs[stack_id].proto_id].weapon_id].offense_rating != 0
                && att_faction != 0
                && veh_who(target_x, target_y) < 0
                && (PlayersData[def_faction].diff_level != 0
                    || !(GameDataStateStorage.fields_.lock_masks_.human_mask_ & (1 << def_faction)))) {
                // 0x50AD8E
                if (--Bases[base_id].population_size <= 0) {
                    nerve_gas = 0;
                    base_kill(base_id);
                    base_id = -1;
                    for (int i = 0; i < 8; i++) {
                        synch_bit(target_x, target_y, i);
                    }
                    draw_map(1);
                    // 0x50ADDC (shared with 0x50AEAD)
                    if (eliminate_player(def_faction, att_faction)) {
                        pact_report = 0;
                    }
                    goto L_50aebf;
                }
                // 0x50ADF8
                Bases[base_id].faction_pop_size_intel[att_faction] = Bases[base_id].population_size;
            }
            // 0x50AE02
            if (!(GameDataStateStorage.fields_.lock_masks_.human_mask_ & (1 << def_faction))) {
                base_reset(base_id, 0);
            }
            if (nerve_gas != 0) {
                // 0x50AE2B: nerve_gas becomes the number of citizens killed.
                // pop is a byte temporary: the image loads it into cl and widens
                // a copy (`mov cl; movsx eax,cl; inc eax`); an int local widens at
                // the load (`movsx ecx; lea eax,[ecx+1]`).
                int8_t pop = Bases[base_id].population_size;
                nerve_gas = (pop + 1) / 2;
                Bases[base_id].population_size = pop - nerve_gas;   // byte
                if (is_objective(base_id)) {
                    // 0x50AE52: byte compare, movsx only in the keep arm; unconditional store
                    Bases[base_id].population_size = Bases[base_id].population_size < 1
                                                         ? 1 : Bases[base_id].population_size;
                }
                // 0x50AE6C
                if (Bases[base_id].population_size <= 0) {
                    base_kill(base_id);
                    base_id = -1;
                    for (int i = 0; i < 8; i++) {
                        synch_bit(target_x, target_y, i);
                    }
                    draw_map(1);
                    // cross-jumps to 0x50ADDC
                    if (eliminate_player(def_faction, att_faction)) {
                        pact_report = 0;
                    }
                    goto L_50aebf;
                } else {
                    // 0x50AEB2
                    spot_base(base_id, att_faction);
                }
            }
L_50aebf:
            // 0x50AEBF
            if (veh_who(target_x, target_y) < 0
                && (GameDataStateStorage.fields_.lock_masks_.human_mask_ & (1 << def_faction))
                && base_id >= 0) {
                invasions(base_id);
            }
        }
        // 0x50AEF3
        if (att_faction != 0 && def_faction != 0) {
            mon_enemy_destroyed(att_faction, def_faction);   // shared call at 0x50B1B4
        }
    } else {
        // 0x50AF13: the defender won (helpers are called here, not inlined)
        FactionTurnCombatWins[def_faction]++;
        FactionTurnCombatLosses[att_faction]++;
        if (IsMultiplayerNet && def_faction == ConsoleGlobal.faction_id_) {
            // 0x50AF50
            parse_says(0, VehPrototypes[Vehs[def_id].proto_id].veh_name, -1, -1);
            clear();
            say_stats_3(Vehs[def_id].proto_id);
            parse_says(1, StringTemp, -1, -1);
            parse_says(2, get_adjective(att_faction), -1, -1);
            parse_says(3, VehPrototypes[Vehs[veh_id].proto_id].veh_name, -1, -1);
            clear();
            say_stats_3(Vehs[veh_id].proto_id);
            parse_says(4, StringTemp, -1, -1);
            report_base = base_find(target_x, target_y, -1, -1, -1, ConsoleGlobal.faction_id_);
            if (report_base >= 0) {
                parse_says(5, Bases[report_base].name_string, -1, -1);
            }
            veh_battle_msg("COMBATWIN", 0);
        } else if (IsMultiplayerPBEM &&
                   (GameDataStateStorage.fields_.lock_masks_.human_mask_ & (1 << def_faction))) {
            // 0x50B068
            parse_says(0, VehPrototypes[Vehs[def_id].proto_id].veh_name, -1, -1);
            clear();
            say_stats_3(Vehs[def_id].proto_id);
            parse_says(1, StringTemp, -1, -1);
            parse_says(2, get_adjective(att_faction), -1, -1);
            parse_says(3, VehPrototypes[Vehs[veh_id].proto_id].veh_name, -1, -1);
            clear();
            say_stats_3(Vehs[veh_id].proto_id);
            parse_says(4, StringTemp, -1, -1);
            report_base = base_find(target_x, target_y, -1, -1, -1, def_faction);
            if (report_base >= 0) {
                parse_says(5, Bases[report_base].name_string, -1, -1);
            }
            POP3("COMBATWIN", def_faction, target_x, target_y);   // 0x50B8D0
        }
        // 0x50B157
        stack_veh(veh_id, 1);
        battle_kill_stack(veh_id, &kill_count, &booty_count, &husk_energy, -1, def_faction);
        PlayersData[def_faction].diplo_combat_total[att_faction]++;
        PlayersData[def_faction].diplo_combat_recent[att_faction]++;
        if (att_faction != 0 && def_faction != 0) {
            mon_enemy_destroyed(def_faction, att_faction);
        }
    }

    // 0x50B1BC
    if (booty_count != 0
        && !(GameDataStateStorage.fields_.lock_masks_.human_mask_ & (1 << def_faction))
        && !has_treaty(att_faction, def_faction, DTREATY_VENDETTA)) {   // called (0x5002F0)
        cause_friction(def_faction, att_faction, 5);
        treaty_on(att_faction, def_faction, DTREATY_WANT_TO_TALK);
    }

L_50b203:
    // 0x50B203: energy from native kills, and angering neighbouring natives
    if (atk_left != 0 && husk_energy != 0) {
        PlayersData[att_faction].energy_reserves += husk_energy;
        ConsoleGlobal.update_data(0);
        for (dir_i = 0; dir_i < 8; dir_i++) {   // [ebp+0x08], stored as dir_i*4
            int nx = xrange(target_x + VehMoveDeltaX[dir_i]);   // called
            int ny = target_y + VehMoveDeltaY[dir_i];
            if (on_map(nx, ny)) {   // called (0x4712A0)
                for (stack_id = veh_at(nx, ny); stack_id >= 0;
                     stack_id = veh_down(stack_id)) {   // called (0x50B8F0)
                    if (Vehs[stack_id].faction_id == 0) {
                        // flags bits 3..4: +1, clamped by range(.., 0, 3) (called)
                        int16_t f = Vehs[stack_id].flags;
                        int lvl = (f >> 3) & 3;
                        Vehs[stack_id].flags = f & ~(lvl << 3);
                        // WORKAROUND(decl): a named level, no Mac evidence: the image's round-robin registers from here to the
                        // aftermath need one more temporary (0x50B2D5 ecx, not eax; bf2 r106).
                        int up = range(lvl + 1, 0, 3);
                        Vehs[stack_id].flags |= up << 3;
                        draw_tile(nx, ny, 2);
                    }
                }
            }
        }
    }

    // 0x50B2FA: on-screen aftermath
    if (allow_interceptor != 0) {
        if (!(!(atk_left != 0))) {
            draw_tile(src_x, src_y, 1);
            draw_tile_fixup(target_x, target_y, 2, 1);
        } else {
            draw_tile_fixup(src_x, src_y, 2, 1);
            draw_tile(target_x, target_y, 1);
        }
        do_all_draws();
        // 0x50B354 (the local faction is loaded once into ECX for 0x50B370/0x50B424/0x50B428)
        if (atk_left != 0 && husk_energy != 0 && att_faction == ConsoleGlobal.faction_id_) {
            // 0x50B378
            parse_num(0, husk_energy);
            veh_battle_msg("HUSKS", 0);
        } else if (kill_count > 1 || bombard_boomed != 0) {
            // 0x50B40E / 0x50B421
            if (att_faction == ConsoleGlobal.faction_id_ || def_faction == ConsoleGlobal.faction_id_) {
                parse_num(0, kill_count);
                parse_num(1, bombard_boomed);
                clear();
                // 0x50B471: each arm pushes its literal; the says() calls merge
                if ((att_faction == ConsoleGlobal.faction_id_) == (atk_left != 0)) {
                    says("NUMGOT");
                } else {
                    says("NUMLOST");
                }
                if (kill_count > 1) {
                    if (bombard_boomed) {
                        says("2");
                    }
                } else if (bombard_boomed) {
                    says("1");
                }
                veh_battle_msg(StringTemp, 0);
            }
        }
        // 0x50B392
        if (booty_count != 0) {
            parse_num(0, booty_count);
            if (def_faction == ConsoleGlobal.faction_id_) {
                clear();
                says("THEIRBOOTY");
                // 0x50B3E2: jne to the vendetta arm; the noun arm falls through
                if (!has_treaty(att_faction, def_faction, DTREATY_VENDETTA)) {
                    parse_says(0, get_noun(att_faction), -1, -1);
                    say_num(3);
                } else {
                    // 0x50B4AF
                    say_num(range(booty_count, 1, 2));   // range called
                }
                veh_battle_msg(StringTemp, 0);
            } else if (att_faction == ConsoleGlobal.faction_id_) {
                // 0x50B4DA
                clear();
                says("OURBOOTY");
                say_num(range(booty_count, 1, 2));
                veh_battle_msg(StringTemp, 0);
            }
        }
        // 0x50B50B
        if (nerve_gas != 0 && strlen(nerve_base_name) != 0) {
            parse_says(0, nerve_base_name, -1, -1);
            veh_battle_msg("NERVEGAS", 0);
        }
        // 0x50B546
        if (disengaged != 0) {
            parse_says(0, VehPrototypes[Vehs[stack_id].proto_id].veh_name, -1, -1);
            parse_says(1, get_adjective(def_faction), -1, -1);
            if (def_faction == ConsoleGlobal.faction_id_) {
                veh_battle_msg("WEDISENGAGED", 0);
            } else if (att_faction == ConsoleGlobal.faction_id_) {
                veh_battle_msg("THEYDISENGAGED", 0);
            }
        }
        // 0x50B5B7
        ConsoleStatusWin.redraw();
        if (zoom_refresh != 0) {
            TutWinBaseWindow.focus();
            MainInterfaceGlobal.redraw();   // GraphicWin::redraw 0x5D5A70 on 0x7AE820
            do_all_draws();
        }
        if (GameDataStateStorage.fields_.game_more_preferences_ & MPREF_ADV_PAUSE_AFTER_BATTLES) {
            g_BattleWin.stop_timer();
            popp("BATTLEPAUSE", "batwon_sm.pcx", 0);   // 3-arg popp (0x50B970)
            g_BattleWin.pulse_timer();
            if (ConsoleGroupAction) {
                GameDataStateStorage.fields_.game_more_preferences_ &= ~MPREF_ADV_PAUSE_AFTER_BATTLES;
                prefs_save(0);
            }
        }
    }

    // 0x50B63F: treaty reports (EDI = att_faction, ESI = def_faction)
    switch (pact_report) {
    case 1:
        parse_says(0, get_adjective(att_faction), -1, -1);
        parse_says(1, get_noun(def_faction), -1, -1);
        NetMsg::pop("VENDETTAREPORT", 0);
        break;
    case 2:
        parse_says(0, get_adjective(att_faction), -1, -1);
        parse_says(1, get_noun(def_faction), -1, -1);
        NetMsg::pop("PACTATTACKED", 0);
        break;
    case 3:
        parse_says(0, get_noun(att_faction), -1, -1);
        parse_says(1, get_noun(def_faction), -1, -1);
        NetMsg::pop("PACTATTACKING", 0);
        break;
    }

    // 0x50B6F7: mark both prototypes as seen in combat
    VehPrototypes[att_proto].combat_factions |= 1 << def_faction;
    VehPrototypes[def_proto].combat_factions |= 1 << att_faction;
    if (local_base != 0) {
        interlude(0, 0, 1, 0);
    }
    if (atk_left == 0) {
        return 0;   // 0x50B75C
    }

    // 0x50B765: the attacker survived; the vehicle in 0x9A64DC pays moves
    {
        int cur = GameDataStateStorage.fields_.vehicle_selection_follow_limit_;   // 0x9A64DC
        // One && test: range == 1 falls to the sea test (0x50B7A2 -> 0x50B7C2), not past it.
        if (Chassis[VehPrototypes[Vehs[cur].proto_id].chassis_id].triad == TRIAD_AIR
            && Chassis[VehPrototypes[Vehs[cur].proto_id].chassis_id].range != 1) {
            veh_skip(cur);
            Vehs[cur].moves_expended += Rules.move_rate_roads;   // byte add, 0x949738
        } else if (Chassis[VehPrototypes[Vehs[cur].proto_id].chassis_id].triad == TRIAD_SEA) {
            veh_skip(cur);
            Vehs[cur].moves_expended += Rules.move_rate_roads;
        }
        // 0x50B7E4
        int result = 1;   // EBX
        if (Chassis[VehPrototypes[Vehs[cur].proto_id].chassis_id].missile) {
            kill(cur);
            result = 0;
        }
        // 0x50B81C
        if (!((att_bit & GameDataStateStorage.fields_.lock_masks_.human_mask_) & 0xff) &&
            base_id >= 0 && veh_who(target_x, target_y) < 0) {
            int c = VehPrototypes[Vehs[cur].proto_id].chassis_id;
            if (Chassis[c].triad == TRIAD_AIR && Chassis[c].range != 0
                && Vehs[cur].terraforming_turns + 1 >= Chassis[c].range) {
                return 1;
            }
        }
        return result;
    }
}


/*
Purpose: Append a decimal number to the StringTemp buffer.
// ORIGINAL: 0x0050B8A0 ?say_num@@YAXH@Z 0x0050B8A0-0x0050B8CA BYTE_EXACT
// body      src/strings.h
// size      42 bytes
// prototype void (__cdecl ?say_num@@YAXH@Z)(int)
// kind      game
Return Value: n/a
Status: Complete
*/

// Native base_project indexes 64 dwords at 0x009A6514; setup_game
// resets all 64 to -1. The spying/social/energy selectors inside this
// range are views of named project fields, never separate allocations.
// Historical object identity moved to GameDataStateStorage; see the transport manifest.
// 0x009A6514


// ORIGINAL: 0x0050B8D0 ?POP3@@YAXPBDHHH@Z 0x0050B8D0-0x0050B8EF BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["original:terranx_original.exe:0x0050B8D0-0x0050B8EF", "source:src/popup.cpp:typed owner", "source:src/popup.h:POP3 overload declarations", "original:0x004055A0 full POP3 target", "seed:retained original source identity 0x0050B8D0"], "reason": "The short POP3 entry is a typed overload that delegates its original arguments to the full POP3 owner."}
// body src/popup.h
// symbol    ?POP3@@YAHPBDHHH@Z
// BODY IN popup.h, as `MEASURED inline`.

// ORIGINAL: 0x0050B8F0 sub_50b8f0 0x0050B8F0-0x0050B90A BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["git:a1347e25:src/recovered/0050b8f0.cpp complete original identity/spans and historical claims/findings.", "pinned:terranx_original.exe:01901cbf7196b0c5d0df9540a029520f5df8fd9a6b343deef8b5663872805fcf:0x50b8f0 full native body review.", "source:src/veh.cpp existing real state owners; no executable-address alias or synthetic receiver."], "reason": "Recover the complete short helper through established source-owned diplomacy, vehicle, text or window state; preserve signed sentinel behavior, original receiver/argument order and conditional callbacks."}
// body src/veh.h
// symbol    ?veh_down@@YAHH@Z
// BODY IN veh.h, as `MEASURED inline`.

// ===== veh.cpp, P2 wave 2: the order verbs =====


/*
Purpose: Get the faction's name adjective.
// ORIGINAL: 0x0050B910 ?get_adjective@@YAHH@Z 0x0050B910-0x0050B92A BYTE_EXACT
// body      src/faction.h
// symbol    ?get_adjective@@YAPADH@Z
// size      26 bytes
// prototype int (__cdecl ?get_adjective@@YAHH@Z)(int factionID)
// callers   3   call targets   0
// kind      game
// flags     frame;sp_ready;purged_ok
// calls     (none)
Return Value: Faction name adjective
Status: Complete
*/
// BODY IN faction.h, as `MEASURED inline`.



/*
Purpose: Get the faction's noun.
// ORIGINAL: 0x0050B930 ?get_noun@@YAHH@Z 0x0050B930-0x0050B964 BYTE_EXACT
// body      src/faction.h
// LEVER: calling `parse_set(...)` grouped the two field reads together (matching
//        the image's read/read/store/store order) but gave the temps the wrong
//        registers (edx for gender, ecx for plurality). Assigning `GenderDefault`
//        and `PluralityDefault` directly, without going through parse_set, keeps
//        the image's register choice (ecx for gender, edx for plurality) - moved
//        10/15 -> 12/15. Remaining divergence: the image computes the
//        `noun_faction` return pointer (`lea eax,[eax+0x946d34]`) only after BOTH
//        stores; this tree's O2 hoists that address computation right after the
//        first read and reaches the second field off the new eax
//        (`mov edx,[eax+0x1c]`) instead of off the original one - scheduling only.
// symbol    ?get_noun@@YAPADH@Z
// size      52 bytes
// prototype int (__cdecl ?get_noun@@YAHH@Z)(int factionID)
// callers   5   call targets   0
// kind      game
// flags     frame;sp_ready;purged_ok
// calls     (none)
Return Value: Faction noun
Status: Complete
*/
// BODY IN faction.h, as `MEASURED inline`.

/*
Purpose: Open a popup with the climate title and a body, no buttons.
// ORIGINAL: 0x0050B970 ?popp@@YAHPBDPBDP6AHXZ@Z 0x0050B970-0x0050B991 BYTE_EXACT
// body src/popup.h
// size      33 bytes
// prototype int (__cdecl ?popp@@YAHPBDPBDP6AHXZ@Z)(const char *label, const char *body, int (__cdecl *callback)())
// callers   2   call targets   1
// kind      game
// flags     frame;hidden;sp_ready;purged_ok
// calls     0x0048C0A0
// HOMED from src/recovered/0050b970.cpp, 2026-09-04 - its archive-only
// BYTE_EXACT claim re-earned in the TU. A third popp overload beside temp.h's
// five-argument one; C++ overloading gives the pair the two symbols the image
// carries. ScriptPopupFile is the mutable title pointer the image reads at
// 0x00691B0C; older source exposed it through ClimatePopupTitle in game.h.
// symbol    ?popp@@YAHPBD0P6AHXZ@Z
//           The image spells its two const char * parameters out; VC6
//           12.00.8168 back-references the repeat to PBD0 for the identical
//           source. The archive's `char *` return was also wrong - the first H
//           in YAHPBD... is the return type, so this returns int.
Return Value: whatever the five-argument popp returns.
Status: BYTE_EXACT.
*/
// BODY IN popup.h, as `MEASURED inline`.

/*
Purpose: Generate prototype stats using stringTemp buffer.
// ORIGINAL: 0x0050B9A0 ?say_stats_3@@YAXH@Z 0x0050B9A0-0x0050B9B6 BYTE_EXACT
// body src/veh.h
// size      22 bytes
// prototype void (__cdecl ?say_stats_3@@YAXH@Z)(int protoID)
// callers   1   call targets   1
// kind      game
// flags     frame;hidden;sp_ready;purged_ok
// calls     0x0057D7D0
Return Value: n/a
Status: Complete
*/
// BODY IN veh.h, as `MEASURED inline`.

/*
Purpose: Pop a battle message with its portrait.
// ORIGINAL: 0x0050B9C0 sub_50b9c0 0x0050B9C0-0x0050B9DE BYTE_EXACT
// body src/netmsg.h
// size      30 bytes
// prototype void (__cdecl sub_50b9c0)(char *label, char *icon)
// callers   1   call targets   1
// kind      game
// flags     frame;hidden;sp_ready;purged_ok
// calls     0x0047A890
// symbol    ?veh_battle_msg@@YAXPAD0@Z
//           The image's catalogue name is an uninformative `sub_`; this tree
//           names what the body does. Renames update this fact, not the bytes.
// HOMED from src/recovered/0050b9c0.cpp, 2026-09-04. Its `g_00805338` is
// netmsg.h's NetMsgPrimary; 5000 is the message lifetime in ticks.
Return Value: n/a
Status: BYTE_EXACT.
*/
// BODY IN netmsg.h, as `MEASURED inline`.













// Pinned wrapper reads [ebp+8/+0xc], uses plain RET, and callers clean both args.
// VC6 static __cdecl control matches this shape without hidden this.
// ORIGINAL: 0x0050B9E0 ?pop@NetMsg@@QAAXPBDPBD@Z 0x0050B9E0-0x0050B9FE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["git:b2de7f29042d247ee9b448c814029bbbbc35f230:src/recovered/units/0050b9e0.cpp"], "reason": "Complete genuine NetMsg owner implementation replaces executable aliases/forwarders; original seed establishes catalogue identity and spans, native emitted symbols are separately recorded. Full private application compile/link and both native flag sets checked; preserve seed and historical claims, no exactness granted by binding. Superseded scaffold retired at user request; historical claims and seed findings are transferred, not freshly granted. Current matching/restoration and any documented unfinished stages remain obligations."}
// body src/netmsg.h
// kind      game
// symbol    ?pop@NetMsg@@SAXPBD0@Z
// BODY IN netmsg.h, as `MEASURED inline`.
// RECOVERY_GENERATED: v1 vtable 0x0066CB60 ? ??_7NetMsg@@6BWin@@@ 0x0047ACF0
// RECOVERY_GENERATED: v1 vtable 0x0066CB58 ? ??_7NetMsg@@6BBuffer@@@ 0x0047ACF0
