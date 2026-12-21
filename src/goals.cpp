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
Purpose: Add the specific goal to the faction's goals for the specified tile. Optional base param.
// ORIGINAL: 0x00579A30 ?add_goal@@YAXHHHHHH@Z 0x00579A30-0x00579B64 BYTE_EXACT
// LEVER: declaring `priority_search`/`goal_id` before the first loop (matching
//        their eventual use right after it, not right before the second loop)
//        moved 5/104 -> 11/104 agreeing. TRIED: rewriting the `Goal&`
//        aliases as direct PlayersData[faction_id].goals[i].field accesses
//        made it worse (1/104) - the reference form is closer to the image.
//        Remaining gap: the image needs only ebx/esi/edi as callee-saved
//        registers and reuses the (dead, post-use) faction_id parameter slot
//        at [ebp+8] as a spill for priority_search; this tree's compile still
//        pushes an extra ecx for a fourth save. Not chased further.
//        TRIED: `PlayerData *p = &PlayersData[faction_id];` before both
//        loops - ties at 11/104, no change either way.
//        TRIED: a `Goal *goals` pointer hoisted out of EITHER loop (or
//        both) and WALKED with `++` in the for-loop increment instead of
//        `Goal &goals = ...[i]` - the lever that took at_site to BYTE_EXACT
//        and del_site 61/95 -> 68/95. Here it does not help: walking loop 1
//        alone drops to 10/104, walking loop 2 alone or both ties the
//        committed 11/104. This function's ceiling is the register-pressure
//        gap described above, not the address-computation form.
// size      308 bytes
// prototype void (__cdecl ?add_goal@@YAXHHHHHH@Z)(int factionID, int type, int priority, int xCoord, int yCoord, int baseID)
// callers   12   call targets   0
// kind      game
// flags     frame;sp_ready;purged_ok
// calls     (none)
Return Value: n/a
Status:  Complete
*/
void __cdecl add_goal(int faction_id, int type, int priority, int x, int y, int base_id) {
    if (!on_map(x, y)) {
        return;
    }
    for (int i = 0; i < MaxGoalsNum; i++) {
        if (PlayersData[faction_id].goals[i].x == x && PlayersData[faction_id].goals[i].y == y
            && PlayersData[faction_id].goals[i].type == type) {
            PlayersData[faction_id].goals[i].priority = static_cast<int16_t>(
                PlayersData[faction_id].goals[i].priority > priority
                    ? PlayersData[faction_id].goals[i].priority : priority);
            return;
        }
    }
    int priority_search = 0;
    int goal_id = -1;
    for (i = 0; i < MaxGoalsNum; i++) {
        Goal &goals = PlayersData[faction_id].goals[i];
        const int16_t type_cmp = goals.type;
        if (type_cmp < 0 || goals.priority < priority) {
            int cmp = type_cmp < 0 ? 1000 : 0;
            if (!cmp) {
                cmp = goals.priority > 0 ? 20 - goals.priority : goals.priority + 100;
            }
            if (cmp > priority_search) {
                priority_search = cmp;
                goal_id = i;
            }
        }
    }
    if (goal_id >= 0) {
        PlayersData[faction_id].goals[goal_id].x = x;
        PlayersData[faction_id].goals[goal_id].y = y;
        PlayersData[faction_id].goals[goal_id].type = (int16_t)type;
        PlayersData[faction_id].goals[goal_id].priority = (int16_t)priority;
        PlayersData[faction_id].goals[goal_id].base_id = base_id;
    }
}

/*
Purpose: Add the specific site to the faction's site goals for the specified tile.
// ORIGINAL: 0x00579B70 ?add_site@@YAXHHHHH@Z 0x00579B70-0x00579CB5 BYTE_EXACT
// TRIED: hoisting priority_search/site_id before the first loop (the lever
//            that helped add_goal) made this WORSE (7/116, two spilled locals
//            instead of one); reverted. Separate loop counters (i for the
//            first loop, j for the second) instead of reusing `i` made no
//            difference. Image reserves exactly one stack slot (`push ecx` ->
//            [ebp-4], site_id) and keeps priority_search live only in a
//            register across the second loop; this tree's compile reserves
//            two (`sub esp,8`). Plateaus at 17/116 agreeing.
//            `PlayerData *p = &PlayersData[faction_id];` before both loops
//            also worse (16/116).
// TRIED: a `Goal *sites` pointer hoisted out of loop 1, loop 2, or both,
//            WALKED with `++` in the for-loop increment instead of
//            `Goal &sites = ...[i]` - the lever that took at_site to
//            BYTE_EXACT and del_site 61/95 -> 68/95. Here every combination
//            ties or loses (17/116 unchanged, or 16/116 walking loop 1).
//            Same register-pressure ceiling as add_goal, not an addressing
//            form this function is short on.
// size      325 bytes
// prototype void (__cdecl ?add_site@@YAXHHHHH@Z)(int factionID, int type, int priority, int xCoord, int yCoord)
// callers   4   call targets   2
// kind      game
// flags     frame;sp_ready;purged_ok
// calls     0x00538F30 0x00579A30
Return Value: n/a
Status: Complete
*/

// WORKAROUND(decl): console.cpp owns this object (0x00939FF0); no shared header declares it yet.
extern char ConsoleEmptyText[];

void __cdecl add_site(int faction_id, int type, int priority, int x, int y) {
    if ((x ^ y) & 1 && GameDataStateStorage.fields_.game_state_ & STATE_DEBUG_MODE) {
        danger("Bad SITE", ConsoleEmptyText, x, y, type);
    }
    for (int i = 0; i < MaxSitesNum; i++) {
        if (PlayersData[faction_id].sites[i].x == x && PlayersData[faction_id].sites[i].y == y
            && PlayersData[faction_id].sites[i].type == type) {
            PlayersData[faction_id].sites[i].priority = static_cast<int16_t>(
                PlayersData[faction_id].sites[i].priority > priority
                    ? PlayersData[faction_id].sites[i].priority : priority);
            return;
        }
    }
    int priority_search = 0;
    int site_id = -1;
    for (i = 0; i < MaxSitesNum; i++) {
        Goal &sites = PlayersData[faction_id].sites[i];
        const int16_t type_cmp = sites.type;
        if (type_cmp < 0 || sites.priority < priority) {
            int cmp = type_cmp < 0 ? 1000 : 0;
            if (!cmp) {
                cmp = 20 - sites.priority;
            }
            if (cmp > priority_search) {
                priority_search = cmp;
                site_id = i;
            }
        }
    }
    if (site_id >= 0) {
        PlayersData[faction_id].sites[site_id].x = x;
        PlayersData[faction_id].sites[site_id].y = y;
        PlayersData[faction_id].sites[site_id].type = (int16_t)type;
        PlayersData[faction_id].sites[site_id].priority = (int16_t)priority;
        add_goal(faction_id, PlayersData[faction_id].sites[site_id].type,
                 PlayersData[faction_id].sites[site_id].priority,
                 PlayersData[faction_id].sites[site_id].x,
                 PlayersData[faction_id].sites[site_id].y, -1);
    }
}

/*
Purpose: Check if a goal exists at the tile for the specified faction and type.
// ORIGINAL: 0x00579CC0 ?at_goal@@YAHHHHH@Z 0x00579CC0-0x00579D16 BYTE_EXACT
// LEVER: WALK the pointer, do not index it. `for (int i = 0; i < MaxGoalsNum; i++, goals++)` with `goals->x` reaches 40 of 40 - BYTE_EXACT. The hoisted-but-INDEXED form (`goals[i]`) plateaus at 17/40, and the TRIED this replaces called that remaining gap "a different but equivalent strength reduction". It was not equivalent and it was not a gap: it was this lever, unapplied.
// NOTE: found by the adversarial verifier on at_site (0x00579D20) 2026-08-22,
//        which cited this body as precedent for the walked form while this
//        body was still indexed - so the citation named a lever that recovers
//        its own precedent outright. Checking a claim's PROSE, not just its
//        tier, is what surfaced a free BYTE_EXACT.
// size      86 bytes
// prototype int (__cdecl ?at_goal@@YAHHHHH@Z)(int factionID, int type, int xCoord, int yCoord)
// callers   5   call targets   0
// kind      game
// flags     frame;hidden;sp_ready;purged_ok
// calls     (none)
Return Value: Does the specific goal exist for the faction at tile? true/false
Status: Complete
*/
BOOL __cdecl at_goal(int faction_id, int type, int x, int y) {
    Goal *goals = PlayersData[faction_id].goals;
    for (int i = 0; i < MaxGoalsNum; i++, goals++) {
        if (goals->x == x && goals->y == y && goals->type == type) {
            return true;
        }
    }
    return false;
}

/*
Purpose: Check if a site exists at the tile for the specified faction and type.
// ORIGINAL: 0x00579D20 ?at_site@@YAHHHHH@Z 0x00579D20-0x00579D76 BYTE_EXACT
// LEVER: a `Goal *sites` pointer hoisted out of the loop, WALKED with `sites++` in the for-loop's increment (NOT "matching at_goal's own lever" - at_goal was still INDEXED when this was written, and this same form recovered it outright; see 0x00579CC0) - the earlier TRIED note below tried the pointer only INDEXED (`sites[i]`), which keeps the same 17/40-raw/worse-similarity shape as the `Goal&` reference form; incrementing the pointer itself instead of re-scaling `i` each iteration is what the image does. BYTE_EXACT 40/40.
// size      86 bytes
// prototype int (__cdecl ?at_site@@YAHHHHH@Z)(int factionID, int type, int xCoord, int yCoord)
// callers   2   call targets   0
// kind      game
// flags     frame;sp_ready;purged_ok
// calls     (none)
Return Value: Does specific site exist for faction at tile? true/false
Status: Complete
*/
BOOL __cdecl at_site(int faction_id, int type, int x, int y) {
    Goal *sites = PlayersData[faction_id].sites;
    for (int i = 0; i < MaxSitesNum; i++, sites++) {
        if (sites->x == x && sites->y == y && sites->type == type) {
            return true;
        }
    }
    return false;
}

/*
Purpose: Wipe all goals for the specified faction then recreate any active site related goals.
// ORIGINAL: 0x00579D80 ?wipe_goals@@YAXH@Z 0x00579D80-0x00579DFC BYTE_EXACT
// size      124 bytes
// prototype void (__cdecl ?wipe_goals@@YAXH@Z)(int factionID)
// callers   1   call targets   1
// kind      game
// flags     frame;sp_ready;purged_ok
// calls     0x00579A30
Return Value: n/a
Status: Complete
*/
void __cdecl wipe_goals(int faction_id) {
    for (int i = 0; i < MaxGoalsNum; i++) {
        Goal &goals = PlayersData[faction_id].goals[i];
        int16_t priority = goals.priority;
        if (priority < 0) {
            goals.type = AI_GOAL_UNUSED;
        } else {
            goals.priority = -priority;
        }
    }
    for (i = 0; i < MaxSitesNum; i++) {
        Goal &sites = PlayersData[faction_id].sites[i];
        int16_t type = sites.type;
        if (type >= 0) {
            add_goal(faction_id, type, sites.priority, sites.x, sites.y, -1);
        }
    }
}

/*
Purpose: Initialize all goals for the specified faction.
// ORIGINAL: 0x00579E00 ?init_goals@@YAXH@Z 0x00579E00-0x00579E66 BYTE_EXACT
// LEVER: a `Goal &` local anchored the loop pointer at the wrong field;
//        direct PlayersData[...].goals[i] indexing anchors at priority.
// size      102 bytes
// prototype void (__cdecl ?init_goals@@YAXH@Z)(int factionID)
// callers   1   call targets   0
// kind      game
// flags     frame;hidden;sp_ready;purged_ok
// calls     (none)
Return Value: n/a
Status: Complete
*/
void __cdecl init_goals(int faction_id) {
    for (int i = 0; i < MaxGoalsNum; i++) {
        // y BEFORE x: `store_order 0x00579E00` shows the image writing @+8
        // before @+4 in both loops.
        PlayersData[faction_id].goals[i].type = -1;
        PlayersData[faction_id].goals[i].priority = 0;
        PlayersData[faction_id].goals[i].y = 0;
        PlayersData[faction_id].goals[i].x = 0;
        PlayersData[faction_id].goals[i].base_id = 0;
    }
    for (i = 0; i < MaxSitesNum; i++) {
        PlayersData[faction_id].sites[i].type = -1;
        PlayersData[faction_id].sites[i].priority = 0;
        PlayersData[faction_id].sites[i].y = 0;
        PlayersData[faction_id].sites[i].x = 0;
        PlayersData[faction_id].sites[i].base_id = 0;
    }
}



/*
Purpose: Delete sites of the specified type within proximity of the tile along with related goals.
// ORIGINAL: 0x00579E70 ?del_site@@YAXHHHHH@Z 0x00579E70-0x00579F73 BYTE_EXACT
// LEVER: the image never calls vector_dist - `calls 0x00644F3A` is abs() alone,
//        called 4 times. vector_dist(x,y,sites.x,sites.y) is fully open-coded
//        as x_dist(x,sites.x) [inline, one abs inside] then abs(y-sites.y),
//        then the 2-arg vector_dist body re-abs's both (redundant but what the
//        image does) and runs the largest/smallest formula. Writing that out
//        instead of calling vector_dist() moved 9/95 -> 36/95 agreeing.
// LEVER: both `Goal&` aliases (outer `sites`, inner `goal_compare`) replaced
//        with a `Goal *` pointer HOISTED out of its loop and WALKED with the
//        for-loop's own `++` (same lever that took at_site to BYTE_EXACT) -
//        the earlier TRIED below only tried a plain array INDEX before
//        the reference, not an incrementing pointer; the increment is what
//        resolves the `lea` vs `add`/offset-by-4 choice it names. 61/95 ->
//        68/95 agreeing. TRIED: walking the inner `goal_compare` loop
//        alone, keeping the outer `sites` as a `Goal&` - ties at 61/95, no
//        change; the outer loop's own address form is what has to move.
// TRIED: testing sites.type==type via a plain array index before
//        taking the Goal& reference - no change (see the LEVER above for
//        what the remaining `lea` vs `add`/offset-by-4 choice actually was).
//        TRIED: `PlayerData *p = &PlayersData[faction_id];` in place of
//        the two PlayersData[faction_id] subscripts - dropped to 33/95.
// size      259 bytes
// prototype void (__cdecl ?del_site@@YAXHHHHH@Z)(int factionID, int type, int xCoord, int yCoord, int proximity)
// callers   5   call targets   1
// kind      game
// flags     frame;hidden;sp_ready;purged_ok
// calls     0x00644F3A
Return Value: n/a
Status: Complete
*/
void __cdecl del_site(int faction_id, int type, int x, int y, int proximity) {
    Goal *sites = PlayersData[faction_id].sites;
    for (int i = 0; i < MaxSitesNum; i++, sites++) {
        if (sites->type == type) {
            if (vector_dist(x, y, sites->x, sites->y) <= proximity) {
                sites->type = AI_GOAL_UNUSED;
                sites->priority = 0;
                Goal *goal_compare = PlayersData[faction_id].goals;
                for (int j = 0; j < MaxGoalsNum; j++, goal_compare++) {
                    if (goal_compare->x == sites->x && goal_compare->y == sites->y &&
                        goal_compare->type == type) {
                        goal_compare->type = AI_GOAL_UNUSED;
                    }
                }
            }
        }
    }
}


int __cdecl popp(const char *title, const char *label, int channel,
                 const char *picture, int(__cdecl *callback)());

extern void __cdecl spot_all(int veh_id, int mode);  // WORKAROUND(decl): unit-counter residue for goody_box

extern int __cdecl goody_box(int veh_id, int goody_id);  // WORKAROUND(decl): unit-counter residue for goody_box


/*
Purpose: Determine whether the specified unit is eligible for a monolith morale upgrade.
// ORIGINAL: 0x00579F80 ?want_monolith@@YAHH@Z 0x00579F80-0x00579FE6 BYTE_EXACT
// size      102 bytes
// prototype int (__cdecl ?want_monolith@@YAHH@Z)(int vehID)
// callers   2   call targets   1
// kind      game
// flags     frame;sp_ready;purged_ok
// calls     0x005C0E40
Return Value: Is unit eligible for a monolith morale upgrade? true/false
Status: Complete
*/
BOOL __cdecl want_monolith(int veh_id) {
    if (!(Vehs[veh_id].state & VSTATE_MONOLITH_UPGRADED)
        && morale_veh(veh_id, true, 0) < MORALE_ELITE && Vehs[veh_id].morale < MORALE_ELITE
        && get_offense_rating(veh_id)) {
        return true;
    }
    return false;
}


/*
Purpose: Add the special sites visible from a tile's eight neighbours.
// ORIGINAL: 0x00579FF0 sub_579ff0 0x00579FF0-0x0057A042 BYTE_EXACT
// size      82 bytes
// prototype void (__cdecl sub_579ff0)(int xCoord, int yCoord)
// callers   0   call targets   1
// kind      game
// flags     frame;hidden;sp_ready;purged_ok
// calls     0x00579B70
// symbol    ?veh_site_scan@@YAXHH@Z
//           The image's catalogue name is an uninformative `sub_`; this tree
//           names what the body does. Renames update this fact, not the bytes.
// HOMED from src/recovered/00579ff0.cpp, 2026-09-04. The archive's raw
// `base + 0xc + offset * 4` is the map tile's Map::visible[offset]: +0x0C is
// visible[0] (the landmark word), +0x0C + i * 4 for i in 1..7 the factions, and 0x2000
// is the special-site bit. `11 ints` is the 0x2C tile stride spelled as a
// multiply.
Return Value: n/a
Status: BYTE_EXACT.
*/

void __cdecl veh_site_scan(int x, int y) {
    const int half = x >> 1;
    for (int i = 1; i < 8; i++) {
        const Map *tile = map_loc(x, y);
        if (tile->visible[i] & 0x2000) {
            add_site(i, 0, 2, x, y);
        }
    }
}

// ORIGINAL: 0x0057A050 ?monolith@@YAXH@Z 0x0057A050-0x0057A659 BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["git:b34e6d99635022d29b9b9831a6b0c37bd11d9692:src/unrecovered/0057a050.cpp", "pinned:terranx_original.exe:01901cbf7196b0c5d0df9540a029520f5df8fd9a6b343deef8b5663872805fcf", "recovery/tasks/game-logic-seed-owner-coverage.json; complete typed owner migration, preserve original spans and seed lessons. Literal content provenance does not assert original allocation or game acceptance."], "reason": "Native monolith lifecycle: exclude prototype IDs16-18, use Veh.state monolith-upgraded bit0x100 and per-faction Map.bit_visible rows. Preserve live console/prototype reads after callbacks and clamp stored morale to6 independently of morale helper output."}
// TRIED: faithful port of Ghidra's structure using real Veh field offsets (x/y/state/proto_id/faction_id/dmg_incurred/order/waypoint/morale from src/veh.h) as typed globals; matches through instr #10 (address calc). Diverges at #11: original re-reads proto_id with plain 16-bit `mov ax` at the first use and a separate `movsx` at each later use, never caching the sign-extended value; my single `short sVar1` local gets sign-extended once at declaration instead. Not chased further.
void __cdecl monolith(int veh_id) {
    const int faction = Vehs[veh_id].faction_id;
    const int x = Vehs[veh_id].x;
    const int y = Vehs[veh_id].y;
    int value;
    if (Vehs[veh_id].proto_id == 0x10 || Vehs[veh_id].proto_id == 0x11
        || Vehs[veh_id].proto_id == 0x12) {
        return;
    }
    if (faction == ConsoleGlobal.faction_id_ && !IsMultiplayerNet) {
        if (Vehs[veh_id].order == 0x18 && Vehs[veh_id].waypoint_x[0] == x
            && Vehs[veh_id].waypoint_y[0] == y) {
            Vehs[veh_id].order = 0;
        }
        if (Vehs[veh_id].order) {
            return;
        }
    }
    if (!get_offense_rating(veh_id)) {
        if (Vehs[veh_id].dmg_incurred) {
            Vehs[veh_id].dmg_incurred = 0;
            veh_skip(veh_id);
            draw_tile(x, y, 2);
            if (faction == ConsoleGlobal.faction_id_) {
                veh_battle_msg("MONOLITHHEAL", "monolith_sm.pcx");
                goto flag_redraw;
            }
        } else if (!(Vehs[veh_id].state & VSTATE_MONOLITH_UPGRADED)) {
            Vehs[veh_id].state |= VSTATE_MONOLITH_UPGRADED;
            if (faction == ConsoleGlobal.faction_id_
                && !(GameDataStateStorage.fields_.game_more_preferences_ & 0x800u)
                && !IsMultiplayerNet) {
                NetMsg::pop("SEEMONOLITH", "monolith_sm.pcx");
                goto flag_redraw;
            }
        }
        return;
    }
    int i;
    for (i = 1; i < MaxPlayerNum; i++) {
        del_site(i, 0, x, y, 0);
    }
    if (is_human(faction)) {
        if (IsMultiplayerNet || GameDataStateStorage.fields_.game_more_preferences_ & 0x800u) {
            value = 1;
        } else {
            g_FX.play(6);
            value = popp(ScriptPopupFile, "MONOLITH", 0, "monolith_sm.pcx", 0);
            g_FX.stop(6);
            if (value == 2) {
                GameDataStateStorage.fields_.game_more_preferences_ |= 0x800u;
                prefs_save(0);
            }
        }
        if (!value) {
            for (int site_id = 1; site_id < MaxPlayerNum; site_id++) {
                if (map_loc(x, y)->visible[site_id] & 0x2000u) {
                    add_site(site_id, 0, 2, x, y);
                }
            }
            return;
        }
    } else if (!want_monolith(veh_id)) {
        if (Vehs[veh_id].dmg_incurred) {
            Vehs[veh_id].dmg_incurred = 0;
            veh_skip(veh_id);
            draw_tile(x, y, 2);
        }
        for (int site_id = 1; site_id < MaxPlayerNum; site_id++) {
            if (map_loc(x, y)->visible[site_id] & 0x2000u) {
                add_site(site_id, 0, 2, x, y);
            }
        }
        return;
    }
    if (Vehs[veh_id].dmg_incurred) {
        Vehs[veh_id].dmg_incurred = 0;
        veh_skip(veh_id);
        draw_tile(x, y, 2);
        if (Vehs[veh_id].state & VSTATE_MONOLITH_UPGRADED || morale_veh(veh_id, 1, 0) >= 6) {
            if (faction == ConsoleGlobal.faction_id_) {
                if (GameDataStateStorage.fields_.game_more_preferences_ & 0x800u) {
                    veh_battle_msg("MONOLITHHEAL", "monolith_sm.pcx");
                } else {
                    NetMsg::pop("MONOLITHHEAL", "monolith_sm.pcx");
                }
                goto flag_redraw;
            }
            return;
        }
    }
    if (Vehs[veh_id].state & VSTATE_MONOLITH_UPGRADED || morale_veh(veh_id, 1, 0) >= 6) {
        if (faction == ConsoleGlobal.faction_id_) {
            if (GameDataStateStorage.fields_.game_more_preferences_ & 0x800u) {
                veh_battle_msg("MONOLITHNO", "monolith_sm.pcx");
            } else {
                NetMsg::pop("MONOLITHNO", "monolith_sm.pcx");
            }
        }
    } else {
        value = rnd(32, "GOODY1");
        if (!(map_loc(x, y)->bit & 0x02000000u) || GameDataStateStorage.fields_.turn_current_num_ < 100) {
            value = 1;
            bit_set(x, y, 0x02000000, 1);
        }
        Vehs[veh_id].state |= VSTATE_MONOLITH_UPGRADED;
        Vehs[veh_id].morale = static_cast<uint8_t>(range(Vehs[veh_id].morale + 1, 0, 6));
        veh_skip(veh_id);
        StringTemp[0] = '\0';
        say_morale(veh_id, 0);
        parse_says(0, StringTemp, -1, -1);
        CharLowerA(ParseStrBuffer[0].str);
        if (!value) {
            bit_set(x, y, 0x2000, 0);
            synch_bit(x, y, faction);
        } else {
            veh_site_scan(x, y);
        }
        draw_tile(x, y, 2);
        if (faction == ConsoleGlobal.faction_id_) {
            g_FX.play(0x22);
            StringTemp[0] = '\0';
            strcat(StringTemp, "MONOLITH");
            char decimal[0x50];
            _itoa(value != 0, decimal, 10);
            strcat(StringTemp, decimal);
            if (GameDataStateStorage.fields_.game_more_preferences_ & 0x800u) {
                veh_battle_msg(StringTemp, "monolith_sm.pcx");
            } else {
                NetMsg::pop(StringTemp, "monolith_sm.pcx");
            }
        // The image cross-jumps every `game_state_ |= 4` tail into this last copy; the Mac
        // keeps per-arm stores (MATCHING_GUIDE "Shared tail-merge target").
        flag_redraw:
            GameDataStateStorage.fields_.game_state_ |= 4u;
        }
    }
}





// RECOVERY_ASSOCIATED: v1 switch_targets 0x0057A660 0x0057CDE8 0x0057CE30 0x0057A9BF
// RECOVERY_ASSOCIATED: v1 switch_targets 0x0057A660 0x0057CE30 0x0057CE40 0x0057C451
// RECOVERY_ASSOCIATED: v1 switch_targets 0x0057A660 0x0057CE40 0x0057CE50 0x0057C531
// WORKAROUND(decl): goody_box's case 11 region read (0x0057C358, the cached MapTiles
// load before `mov eax, edx`) follows the unit symbol counter (BACKEND 21/22): with the
// role variables below, pads 6-9, 14, 15, 27, 39, 45 or 59 give the image order (16 -> 12;
// w2v r148, FE_SLIM=0). With the named vehicle offset in goody_box (id2 r75) pads
// 0, 1, 8, 15, 18, 40, 43, 49 or 54 give it (FE_SLIM=0, 12 -> 2 rows).
// CANARY-PADS: function GoodyBoxDeclFnPad

// goody_box's string literals are unpooled `$SG` copies in this TU, numbered in source
// order; each binding below names the image copy whose bytes equal the literal text
// (terminator included) at the corresponding use in the pinned span.
// RECOVERY_LITERAL: v1 0x0068EC74 0x0068EC82 $SG61907 0x0057A660
// RECOVERY_LITERAL: v1 0x0068EC84 0x0068EC92 $SG61908 0x0057A660
// RECOVERY_LITERAL: v1 0x0068EC94 0x0068ECA1 $SG61909 0x0057A660
// RECOVERY_LITERAL: v1 0x0068ECA4 0x0068ECB2 $SG61922 0x0057A660
// RECOVERY_LITERAL: v1 0x0068ECB4 0x0068ECBF $SG61923 0x0057A660
// RECOVERY_LITERAL: v1 0x0068ECC0 0x0068ECCE $SG61936 0x0057A660
// RECOVERY_LITERAL: v1 0x0068ECD0 0x0068ECDB $SG61937 0x0057A660
// RECOVERY_LITERAL: v1 0x0068ECDC 0x0068ECE6 $SG61938 0x0057A660
// RECOVERY_LITERAL: v1 0x0068ECFC 0x0068ED09 $SG61959 0x0057A660
// RECOVERY_LITERAL: v1 0x0068ED0C 0x0068ED17 $SG61960 0x0057A660
// RECOVERY_LITERAL: v1 0x0068ED18 0x0068ED22 $SG61962 0x0057A660
// RECOVERY_LITERAL: v1 0x0068ED40 0x0068ED4D $SG61998 0x0057A660
// RECOVERY_LITERAL: v1 0x0068ED50 0x0068ED5A $SG61999 0x0057A660
// RECOVERY_LITERAL: v1 0x0068ED5C 0x0068ED66 $SG62000 0x0057A660
// RECOVERY_LITERAL: v1 0x0068ED68 0x0068ED75 $SG62029 0x0057A660
// RECOVERY_LITERAL: v1 0x0068ED78 0x0068ED83 $SG62030 0x0057A660
// RECOVERY_LITERAL: v1 0x0068ED84 0x0068ED91 $SG62032 0x0057A660
// RECOVERY_LITERAL: v1 0x0068ED94 0x0068ED9F $SG62033 0x0057A660
// RECOVERY_LITERAL: v1 0x0068EDA0 0x0068EDAF $SG62060 0x0057A660
// RECOVERY_LITERAL: v1 0x0068EDB0 0x0068EDBE $SG62061 0x0057A660
// RECOVERY_LITERAL: v1 0x0068EDC0 0x0068EDCF $SG62063 0x0057A660
// RECOVERY_LITERAL: v1 0x0068EDD0 0x0068EDDE $SG62064 0x0057A660
// RECOVERY_LITERAL: v1 0x0068EDF0 0x0068EDFC $SG62077 0x0057A660
// RECOVERY_LITERAL: v1 0x0068EDFC 0x0068EE08 $SG62078 0x0057A660
// RECOVERY_LITERAL: v1 0x0068EE24 0x0068EE30 $SG62143 0x0057A660
// RECOVERY_LITERAL: v1 0x0068EE30 0x0068EE38 $SG62144 0x0057A660
// RECOVERY_LITERAL: v1 0x0068EE38 0x0068EE44 $SG62146 0x0057A660
// RECOVERY_LITERAL: v1 0x0068EE44 0x0068EE4C $SG62147 0x0057A660
// RECOVERY_LITERAL: v1 0x0068EE4C 0x0068EE5A $SG62150 0x0057A660
// RECOVERY_LITERAL: v1 0x0068EE5C 0x0068EE65 $SG62151 0x0057A660
// RECOVERY_LITERAL: v1 0x0068EE68 0x0068EE76 $SG62153 0x0057A660
// RECOVERY_LITERAL: v1 0x0068EE78 0x0068EE81 $SG62154 0x0057A660
// RECOVERY_LITERAL: v1 0x0068EE9C 0x0068EEAA $SG62164 0x0057A660
// RECOVERY_LITERAL: v1 0x0068EEAC 0x0068EEB6 $SG62165 0x0057A660
// RECOVERY_LITERAL: v1 0x0068EEB8 0x0068EEC6 $SG62167 0x0057A660
// RECOVERY_LITERAL: v1 0x0068EEC8 0x0068EED2 $SG62168 0x0057A660
// RECOVERY_LITERAL: v1 0x0068EEE0 0x0068EEEA $SG62200 0x0057A660
// RECOVERY_LITERAL: v1 0x0068EEEC 0x0068EEEE $SG62202 0x0057A660
// RECOVERY_LITERAL: v1 0x0068EEF0 0x0068EEFE $SG62204 0x0057A660
// RECOVERY_LITERAL: v1 0x0068EF00 0x0068EF0E $SG62206 0x0057A660
// RECOVERY_LITERAL: v1 0x0068EF2C 0x0068EF38 $SG62250 0x0057A660
// RECOVERY_LITERAL: v1 0x0068EF38 0x0068EF42 $SG62251 0x0057A660
// RECOVERY_LITERAL: v1 0x0068EF44 0x0068EF51 $SG62257 0x0057A660
// RECOVERY_LITERAL: v1 0x0068EF54 0x0068EF60 $SG62258 0x0057A660
// RECOVERY_LITERAL: v1 0x0068EF60 0x0068EF6D $SG62260 0x0057A660
// RECOVERY_LITERAL: v1 0x0068EF70 0x0068EF7A $SG62261 0x0057A660
// RECOVERY_LITERAL: v1 0x0068EF7C 0x0068EF8A $SG62263 0x0057A660
// RECOVERY_LITERAL: v1 0x0068EF8C 0x0068EF96 $SG62264 0x0057A660
// RECOVERY_LITERAL: v1 0x0068EF98 0x0068EFA6 $SG62266 0x0057A660
// RECOVERY_LITERAL: v1 0x0068EFA8 0x0068EFB3 $SG62267 0x0057A660
// RECOVERY_LITERAL: v1 0x0068EFCC 0x0068EFD8 $SG62313 0x0057A660
// RECOVERY_LITERAL: v1 0x0068EFD8 0x0068EFE8 $SG62314 0x0057A660
// RECOVERY_LITERAL: v1 0x0068EFE8 0x0068EFF2 $SG62315 0x0057A660
// RECOVERY_LITERAL: v1 0x0068EFF4 0x0068EFFF $SG62316 0x0057A660
// RECOVERY_LITERAL: v1 0x0068F000 0x0068F00C $SG62318 0x0057A660
// RECOVERY_LITERAL: v1 0x0068F00C 0x0068F01C $SG62319 0x0057A660
// RECOVERY_LITERAL: v1 0x0068F01C 0x0068F026 $SG62320 0x0057A660
// RECOVERY_LITERAL: v1 0x0068F028 0x0068F033 $SG62321 0x0057A660
// RECOVERY_LITERAL: v1 0x0068F03C 0x0068F049 $SG62355 0x0057A660
// RECOVERY_LITERAL: v1 0x0068F04C 0x0068F057 $SG62356 0x0057A660
// RECOVERY_LITERAL: v1 0x0068F058 0x0068F067 $SG62359 0x0057A660
// RECOVERY_LITERAL: v1 0x0068F068 0x0068F074 $SG62360 0x0057A660
// RECOVERY_LITERAL: v1 0x0068F074 0x0068F082 $SG62375 0x0057A660
// RECOVERY_LITERAL: v1 0x0068F084 0x0068F092 $SG62376 0x0057A660
// ORIGINAL: 0x0057A660 ?goody_box@@YAHHH@Z 0x0057A660-0x0057CDE6 BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["task:goody-box-owner", "pinned:57A660..57CDE6 whole dispatcher; original two-int ABI, unused second parameter and seed findings preserved.", "pinned:A8D2 live vehicle x/y retry reload; spawned vehicle prototype/chassis triad read after veh_init; separate event9 and cases12..17 radius paths.", "pinned:B4D8..B874 relocation stack_veh/stack_put/render/focus/spot_all order;CC16..CDE6 retry/resource/overflow gates;A9A1 GameRules reload.", "source:existing Veh/PlayerData/Base/Map/technology declarations and bounded shared radius arrays; map-window public draw_tile_fixup APIs own original render calls.", "historical seed:src/unrecovered/0057a660.cpp mapping and parsed dispatch findings retained."], "reason": "Recover the complete original pod outcome dispatcher through source-owned vehicle, faction, base, technology and map state; retain original identity/spans and historical seed findings, without executable calls or raw storage aliases."}
// Rewritten from the image 2026-11-08 (0.86 full-text): the redirect cases continue a real
// dispatch loop, which is what makes VC6 lay their checks out before the case bodies.
// Cases `break` to the one shared `return 0` after the switch (the image's 15 exits all land in
// the copy after case 5's sea pop, MATCHING_GUIDE 3.7 "Shared return host"); only the
// artifact and retry exits are their own `return 0`, as their private epilogue copies show.
int __cdecl goody_box(int veh_id, int type) {
    // WORKAROUND(decl): the vehicle offset is a named local, numbered at entry rather than
    // as a late CSE temporary; its re-split pieces then take the image's ids and the five
    // `kind = N` re-entry blocks reload it after faction_id (0x0057AA0E ..., idorder r75).
    const int veh_off = veh_id * (int)sizeof(Veh);
#define GOODY_VEH (*(Veh *)((char *)Vehs + veh_off))
    int retry = 0;
    int x = GOODY_VEH.x;
    int y = GOODY_VEH.y;
    const int faction_id = GOODY_VEH.faction_id;
    const int is_sea = is_ocean(x, y);
    if (do_unity_crash(x, y, faction_id)) {
        return 0;
    }
    const int is_local = faction_id == ConsoleGlobal.faction_id_;
    PlayersData[faction_id].goody_opened++;
    if (IsMultiplayerNet) {
        my_srand(MapRandSeed + PlayersData[faction_id].goody_opened * 37);
    }
    if (GameDataStateStorage.fields_.turn_current_num_
            >= PlayersData[faction_id].soc_effect_pending.values_[SocialEffect::RESEARCH] * -5
        && !(GameDataStateStorage.fields_.game_rules_ & 0x4000000)) {
        PlayersData[faction_id].tech_accumulated++;
    }
    int forced = 0;
    int kind;
    // Function-scope roles shared across the cases: the image keeps several
    // of our former block-scoped roles in one slot each (packrev groups at
    // -0x20 and -0x34; fe 178 -> 128, slot rows 85 -> 46). Which roles share
    // a variable follows the image's frame packing (slotpack need, w2v r148):
    // `found` also counts the pods' spawns, `pick` also holds the own-base
    // distance (it must interfere with `kind` to open the image's -0x2C slot),
    // and `i` counts artifacts before it walks the data techs (its count puts it
    // ahead of `roots`). The four uses of the old shared `value` are separate
    // locals: a 12-count variable cannot open the image's last slot -0x34.
    int i;      // artifact count, data tech walk
    int k;      // loop counters and the teleport attempt count
    int found;  // forest changed count, spawn count, clone any-flag
    int pick;   // forest kind pick, own-base distance
    const int base_id = base_find(x, y);
    Map *tile = map_loc(x, y);
    const int region = tile->region;
    const uint32_t bits = tile->bit;
    if (bits & 0xC000000
        && (!PlayersData[faction_id].current_num_bases
            || (base_id >= 0 && Bases[base_id].faction_id_current == faction_id))) {
        // forced first: 0x0057A7F8 stores it before kind (equal-height stores
        // issue in tuple order; vc6sched).
        forced = 1;
        kind = (bits & 0x4000000) ? 9 : 10;
        bit_set(x, y, 0xC000000, 0);
    } else if (BaseFindDist <= 2 && base_id >= 0
               && Bases[base_id].faction_id_current != faction_id) {
        kind = 16;
        retry = 1;
    } else if ((!(bits & 0x20) || (tile->climate & ~0x1F) < 0x40) && !is_sea) {
        int odds = (BaseFindDist > 12 && PlayersData[faction_id].region_total_bases[region])
            ? 20 : 40;
        if ((VehPrototypes[GOODY_VEH.proto_id].plan == 9
             && (BaseFindDist < 12 || GameDataStateStorage.fields_.turn_current_num_ < 40))
            || VehPrototypes[GOODY_VEH.proto_id].plan == 8) {
            odds += 10;
        }
        kind = rnd(odds, "GOODY2");
    } else {
reroll:
        x = GOODY_VEH.x;
        y = GOODY_VEH.y;
        kind = rnd(14, "GOODY3");
        if (!retry) {
            retry = 1;
        } else if (retry > 2) {
            return 0;
        } else if (retry == 2) {
            retry = 3;
        }
        if ((!y || y == MapLatitudeBounds - 1) && !rnd(3, "GOODY4")) {
            kind = 12;
        }
        if (!rnd(100, "GOODYARTEXP")) {
            kind = 18;
        }
    }

    for (;;) {
    if (VehPrototypes[GOODY_VEH.proto_id].plan == 12 && !rnd(3, "GOODY5")
        && !(GOODY_VEH.flags & 0x20)) {
        kind = 9999;
    }
    switch (kind) {
    case 0: {
        const int roll = bounded_crt_random(is_sea + 3);
        const int amount = (GameDataStateStorage.fields_.turn_current_num_ < (is_sea ? 100 : 50)
            ? 25 : 50) * (roll + 1);
        PlayersData[faction_id].energy_reserves += amount;
        if (is_local) {
            parse_num(0, amount);
            g_FX.play(0x16);
            NetMsg::pop(is_sea ? "GOODYHYDROGEN" : "GOODYURANIUM",
                        is_sea ? 0 : "supply_sm.pcx");
            g_FX.fade(0x16);
            ConsoleInfoWin.on_redraw();
        }
        break;
    }
    case 1: {
        if (is_sea) goto reroll;
        if (bit_at(x, y) & 0x80) goto reroll;
        for (int i = 0; i < 9; i++) {
            const int tx = wrap_map_x(x + RadiusOffsetX[i]);
            const int ty = y + RadiusOffsetY[i];
            if (on_map(tx, ty) && (bit_at(tx, ty) & 0x80 || is_ocean(tx, ty))) {
                goto reroll;
            }
        }
        if (is_local) {
            g_FX.play(0x26);
            veh_battle_msg("GOODYRIVER", "supply_sm.pcx");
        }
        bit_set(x, y, 0x100, 1);
        world_climate();
        draw_map(1);
        break;
    }
    case 2:
        if (is_sea || (map_loc(x, y)->climate & ~0x1F) >= 0xA0) {
            for (int i = 0; i < 121; i++) {
                const int tx = wrap_map_x(x + RadiusOffsetX[i]);
                const int ty = y + RadiusOffsetY[i];
                if (on_map(tx, ty)
                    && (!is_sea || (is_ocean(tx, ty)
                                    && region_at(x, y) == region_at(tx, ty)))) {
                    spot_loc(tx, ty, faction_id);
                }
            }
            if (is_local) {
                g_FX.play(0x16);
                veh_battle_msg(is_sea ? "GOODYSONAR" : "GOODYVIEW", "supply_sm.pcx");
                g_FX.fade(0x16);
                draw_map(1);
            }
            break;
        }
        if (GameDataStateStorage.fields_.turn_current_num_ >= 50) goto reroll;
        kind = 8;
        continue;
    case 3: {
        if (GameDataStateStorage.fields_.game_rules_ & 0x1000000
            && GameDataStateStorage.fields_.diff_level_current_ <= 1) {
            goto reroll;
        }
        if ((map_loc(x, y)->climate & ~0x1F) > 0x80) goto reroll;
        if (PlayersData[faction_id].current_num_bases < 2) goto reroll;
        if (is_sea) goto reroll;
        if (IsMultiplayerNet) goto reroll;
        if (rnd(PlayersData[faction_id].goody_quakes * 2 + 2, "GAHOODY1")) goto reroll;
        PlayersData[faction_id].goody_quakes++;
        g_FX.play(8);
        world_raise_alt(x, y);
        world_raise_alt(x, y);
        for (int i = 0; i < 25; i++) {
            const int tx = wrap_map_x(x + RadiusOffsetX[i]);
            const int ty = y + RadiusOffsetY[i];
            if (on_map(tx, ty)) {
                if (bit_at(tx, ty) & 4 && !rnd(3, "GOODY6")) {
                    bit_set(tx, ty, 4, 0);
                    synch_bit(tx, ty, faction_id);
                }
                if (i < 9) {
                    rocky_set(tx, ty, minerals_at(tx, ty));
                }
            }
        }
        world_climate();
        draw_map(1);
        if (is_local) {
            NetMsg::pop("GOODYQUAKE", "quake_sm.pcx");
            if (tut_check(0x800)) {
                TutorialWindow.tut_map("TERRAFORM", x, y, -1, 0, 0, -1, -1);
            }
        }
        break;
    }
    case 4: {
        if (!is_sea && GameDataStateStorage.fields_.game_state_ & 0x100000) {
            kind = 7;
            continue;
        }
        if (IsMultiplayerNet) goto reroll;
        if (VehPrototypes[GOODY_VEH.proto_id].plan == 12) goto reroll;
        if (GameDataStateStorage.fields_.game_rules_ & 0x1000000
            && GameDataStateStorage.fields_.diff_level_current_ <= 1) {
            goto reroll;
        }
        if (GameDataStateStorage.fields_.turn_current_num_ < 25
            || (GameDataStateStorage.fields_.turn_current_num_ < 50
                && GameDataStateStorage.fields_.diff_level_current_ < 2)) {
            kind = 8;
            continue;
        }
        k = 0;
        const int region = region_at(x, y);
        int radius;
        if (Chassis[VehPrototypes[GOODY_VEH.proto_id].chassis_id].triad == TRIAD_LAND
            && VehPrototypes[GOODY_VEH.proto_id].plan != 8) {
            radius = (VehPrototypes[GOODY_VEH.proto_id].plan != 9 ? 16 : 0) + 8;
        } else {
            if (!rnd(2, "GAHOODY2")) goto reroll;
            radius = 8;
        }
        int tx;
        int ty;
        for (;;) {
            const int rx = rnd(MapLongitudeBounds, "GOODY7");
            tx = rx;
            ty = rnd(MapLatitudeBounds, "GOODY8");
            if (rx & 1) {
                tx = rx - 1;
            }
            if (ty & 1) {
                tx++;
            }
            if (++k >= 1000) break;
            if (is_ocean(tx, ty) == is_sea && region_at(tx, ty) == region
                && anything_at(tx, ty) < 0 && !zoc_any(tx, ty, faction_id)
                && !(PlayersData[faction_id].flags & 0x200)
                && !(map_loc(tx, ty)->visibility & (1 << faction_id))
                && cursor_dist(x, y, tx, ty) > 4 && cursor_dist(x, y, tx, ty) <= radius) {
                break;
            }
        }
        if (k >= 1000) goto reroll;
        if (is_local) {
            NetMsg::pop(is_sea ? "GOODYWAVE" : "GOODYGATE",
                        is_sea ? 0 : "stars_sm.pcx");
        }
        GOODY_VEH.moves_expended = 0;
        GOODY_VEH.order = 0;
        GOODY_VEH.state &= 0xFCFFFDFF;
        stack_put(stack_veh(veh_id, 1), tx, ty);
        if (GOODY_VEH.faction_id == ConsoleGlobal.faction_id_) {
            draw_tile_fixup(x, y, has_abil(GOODY_VEH.proto_id, ABL_DEEP_RADAR), 2);
        } else {
            draw_tile(x, y, 2);
        }
        if (is_local) {
            ConsoleGlobal.focus(tx, ty, faction_id);
            WorldClimateWorldWin.redraw();
        }
        spot_all(veh_id, 1);
        break;
    }
    case 5: {
        if (GameDataStateStorage.fields_.game_state_ & 0x100000 && !is_sea) {
            kind = 7;
            continue;
        }
        const int base_id = base_find(x, y, faction_id);
        if (!IsMultiplayerNet && base_id >= 0) {
            const int item = Bases[base_id].queue_production_id[0];
            if (item > -70) {
                int cost;
                if (item >= 0) {
                    if (VehPrototypes[item].plan == 8 && Bases[base_id].population_size == 1) {
                        goto reroll;
                    }
                    cost = veh_cost(item, base_id, 0);
                    parse_says(0, VehPrototypes[item].veh_name, -1, -1);
                } else {
                    const int facility_id = -item;
                    cost = Facility[facility_id].cost;
                    parse_say(0, Facility[facility_id].name, -1, -1);
                }
                const int minerals = cost_factor(faction_id, 1, -1) * cost;
                if (Bases[base_id].minerals_accumulated < minerals * 3 / 4) {
                    Bases[base_id].minerals_accumulated = minerals;
                    if (is_local) {
                        parse_says(1, Bases[base_id].name_string, -1, -1);
                        if (is_sea) {
                            NetMsg::pop("GOODYBUILD", "indbm_sm.pcx");
                        } else {
                            NetMsg::pop("GOODYBUILD", "indbm_sm.pcx");
                        }
                        break;
                    } else {
                        break;
                    }
                }
            }
        }
        if (is_sea) goto reroll;
        if (GameDataStateStorage.fields_.game_rules_ & 0x40000) goto reroll;
        i = PlayersData[faction_id].proto_id_active[7];
        for (int b = 0; b < GameDataStateStorage.fields_.base_current_count_; b++) {
            if (Bases[b].faction_id_current == faction_id && Bases[b].state & 0x400) {
                i++;
            }
        }
        if (i >= PlayersData[faction_id].current_num_bases
            && !(GameDataStateStorage.fields_.game_state_ & 0x40000)) {
            goto reroll;
        }
    }
    case 6: {
        if (GameDataStateStorage.fields_.game_rules_ & 0x40000) goto reroll;
        if (retry > 1 && kind == 6) {
            kind = 5;
            continue;
        }
        if (is_sea && stack_check(veh_id, 8, -1, -1, -1) <= 0) goto reroll;
        if (IsMultiplayerNet && !(GameDataStateStorage.fields_.game_state_ & 0x40000)) {
            // A local copy, not is_human(): the mask's zero-extension must not get its value
            // number here, or case 10's `!is_human(other)` (0x0057BEF4) sorts its operands the
            // other way. This loop and case 18's reuse the function-scope `i`; sharing `1 << i`
            // orders case 18's alive test (0x0057CAED). VC6 operand sort, BACKEND g11 r91.
            const uint8_t human_mask = GameDataStateStorage.fields_.lock_masks_.human_mask_;
            for (i = 1; i < MaxPlayerNum; i++) {
                if (i != faction_id && (human_mask & (1 << i))
                    && PlayersData[faction_id].goody_artifacts > PlayersData[i].goody_artifacts) {
                    goto reroll;
                }
            }
        }
        PlayersData[faction_id].goody_artifacts++;
        if (VehPrototypes[GOODY_VEH.proto_id].plan == 12) goto reroll;
        const int artifact_id = veh_init(BSC_ALIEN_ARTIFACT, faction_id, x, y);
        if (artifact_id < 0) {
            return 0;
        }
        veh_skip(artifact_id);
        draw_tile(x, y, 2);
        if (is_local) {
            if (is_sea) {
                NetMsg::pop("GOODYARTIFACT", "art_dis_sm.pcx");
            } else {
                NetMsg::pop("GOODYARTIFACT", "art_dis_sm.pcx");
            }
            g_FX.fade(0x1B);
        }
        break;
    }
    case 7: {
        if (GameDataStateStorage.fields_.game_rules_ & 0x200000) goto reroll;
        if (GameDataStateStorage.fields_.game_rules_ & 0x1000000
            && GameDataStateStorage.fields_.diff_level_current_ <= 1) {
            goto reroll;
        }
        if (retry > 1) goto reroll;
        if (is_sea) {
            kind = 8;
            continue;
        }
        base_find(x, y);
        if (BaseFindDist < 3) goto reroll;
        if (IsMultiplayerNet && faction_id == GameDataStateStorage.fields_.bottom_human_faction_
            && !rnd(2, "GOODYWIMPOUT")) {
            goto reroll;
        }
        int tower = 0;
        int spawn_ok = 0;
        if (rand() % 2 && ExpansionEnabled) {
            spawn_ok = 1;
        }
        if (is_local) {
            g_FX.play(9);
            NetMsg::pop("GOODYFUNGUS", "fung_sm.pcx");
        }
        site_radius(x, y, 0);
        for (int i = 0; i < 9; i++) {
            const int tx = wrap_map_x(x + RadiusOffsetX[i]);
            const int ty = y + RadiusOffsetY[i];
            if (on_map(tx, ty) && (map_loc(tx, ty)->climate & ~0x1F) >= 0x40) {
                bit_set(tx, ty, 0x20, 1);
                bit_set(tx, ty, 0x28805C, 0);
                synch_bit(tx, ty, faction_id);
                if (!tower && spawn_ok == 1 && rand() % 2 && anything_at(tx, ty) + 1 == 0
                    && ExpansionEnabled && !is_ocean(tx, ty)) {
                    veh_init(BSC_FUNGAL_TOWER, 0, tx, ty);
                    spawn_ok = 0;
                    tower = 1;
                }
                draw_tile(tx, ty, 2);
            }
        }
        break;
    }
    case 8:
        // Label-block placement (MATCHING_GUIDE 3.7): the rules test claims the
        // reroll jump only through the else arm.
        if (!(GameDataStateStorage.fields_.game_rules_ & 0x20000)) {
            if (bonus_at(x, y, 0)) goto reroll;
        } else goto reroll;
        if (is_sea) goto reroll;
        site_radius(x, y, 0);
        bit_set(x, y, 0x2000, 1);
        bit_set(x, y, 0x20, 0);
        synch_bit(x, y, faction_id);
        draw_tiles(x, y, 2);
        monolith(veh_id);
        break;
    case 9: {
        if (GameDataStateStorage.fields_.net_turn_flags_ & 1) goto reroll;
        if (GameDataStateStorage.fields_.game_tech_achieved_[TECH_ORBITAL]) goto reroll;
        if (is_sea && stack_check(veh_id, 8, -1, -1, -1) <= 0) goto reroll;
        int unit_id = BSC_UNITY_ROVER;
        if (GameDataStateStorage.fields_.game_tech_achieved_[TECH_FOSSIL] && !rnd(3, "GOODYCHOPPER")
            && !PlayersData[faction_id].proto_id_active[BSC_UNITY_SCOUT_CHOPPER]) {
            base_find(x, y, faction_id);
            if (BaseFindDist <= speed_proto(BSC_UNITY_SCOUT_CHOPPER) * 3) {
                unit_id = BSC_UNITY_SCOUT_CHOPPER;
            }
        }
        int odds = PlayersData[faction_id].proto_id_active[BSC_UNITY_FOIL] + 3;
        if (Continents[region_at(x, y)].tile_count <= 50) {
            odds--;
        }
        if (PlayersData[faction_id].proto_id_active[BSC_UNITY_FOIL] < 2
            && !rnd(odds, "GOODYFOIL")) {
            if (!is_sea) {
                for (int i = 0; i < 8; i++) {
                    const int tx = wrap_map_x(x + VehMoveDeltaX[i]);
                    const int ty = y + VehMoveDeltaY[i];
                    if (on_map(tx, ty) && is_ocean(tx, ty)
                        && Continents[region_at(tx, ty)].tile_count >= 80) {
                        x = tx;
                        y = ty;
                        unit_id = BSC_UNITY_FOIL;
                        break;
                    }
                }
            } else {
                unit_id = BSC_UNITY_FOIL;
            }
        }
        if (PlayersData[faction_id].proto_id_active[unit_id]
            && (PlayersData[faction_id].proto_id_active[BSC_UNITY_ROVER]
                    + PlayersData[faction_id].proto_id_active[BSC_UNITY_SCOUT_CHOPPER]
                    + PlayersData[faction_id].proto_id_active[BSC_UNITY_FOIL]
                    > (PlayersData[faction_id].current_num_bases + 1) / 2
                || PlayersData[faction_id].proto_id_active[unit_id] > 1)) {
            kind = rand() % 2 + 12;
            x = GOODY_VEH.x;
            y = GOODY_VEH.y;
            continue;
        }
        int level = 0;
        if (unit_id == BSC_UNITY_ROVER && !(rand() % 5) && ExpansionEnabled) {
            for (int i = 1; i < MaxPlayerNum; i++) {
                if (has_tech(82, i) && level < 1) {
                    level = 1;
                }
                if (has_tech(83, i)) {
                    level = 2;
                }
            }
            unit_id = BSC_BATTLE_OGRE_MK1;
            if (level > 0) {
                unit_id = BSC_BATTLE_OGRE_MK2;
            }
            if (level > 1) {
                unit_id = BSC_BATTLE_OGRE_MK3;
            }
        }
        const int spawn_id = veh_init(unit_id, faction_id, x, y);
        if (spawn_id < 0) goto reroll;
        if (forced || GameDataStateStorage.fields_.turn_current_num_ < 50) {
            Vehs[spawn_id].home_base_id = -1;
        }
        Vehs[spawn_id].morale = 2;
        if (unit_id == BSC_BATTLE_OGRE_MK1) {
            Vehs[spawn_id].morale = 2;
        } else if (unit_id == BSC_BATTLE_OGRE_MK2) {
            Vehs[spawn_id].morale = 4;
        } else if (unit_id == BSC_BATTLE_OGRE_MK3) {
            Vehs[spawn_id].morale = 6;
        }
        if (is_sea && Chassis[VehPrototypes[Vehs[spawn_id].proto_id].chassis_id].triad == TRIAD_LAND) {
            sleep(spawn_id);
        }
        if (is_local) {
            parse_says(0, VehPrototypes[unit_id].veh_name, -1, -1);
            if (unit_id == BSC_BATTLE_OGRE_MK1 || unit_id == BSC_BATTLE_OGRE_MK2 || unit_id == BSC_BATTLE_OGRE_MK3) {
                if (is_sea) {
                    veh_battle_msg("OGREPOD", "ogre_sm.pcx");
                } else {
                    NetMsg::pop("OGREPOD", "ogre_sm.pcx");
                }
            } else if (is_sea) {
                veh_battle_msg("GOODYPOD", "supply_sm.pcx");
            } else {
                NetMsg::pop("GOODYPOD", "supply_sm.pcx");
            }
        }
        break;
    }
    case 10: {
        if (GameDataStateStorage.fields_.net_turn_flags_ & 2) goto reroll;
        if (!rnd(4, "GOODYCOMM")) {
            const int other = rnd(7, "GOODYCOMM2") + 1;
            if (other != faction_id
                && !(PlayersData[faction_id].diplo_treaties[other] & DTREATY_COMMLINK)
                && is_alive(other) && !is_human(other) && is_human(faction_id)
                && !(Players[other].rule_flags & RFLAG_ALIEN)) {
                treaty_on(faction_id, other, DTREATY_COMMLINK);
                if (is_local) {
                    parse_set(Players[other].is_leader_female, 0);
                    parse_says(0, Players[other].title_leader, -1, -1);
                    parse_set(Players[other].is_leader_female, 0);
                    parse_says(1, Players[other].name_leader, -1, -1);
                    parse_set(Players[other].noun_gender, Players[other].is_noun_plural);
                    parse_says(2, Players[other].noun_faction, -1, -1);
                    if (is_sea) {
                        veh_battle_msg("GOODYCOMM", "supply_sm.pcx");
                    } else {
                        NetMsg::pop("GOODYCOMM", "supply_sm.pcx");
                    }
                }
                break;
            }
        }
        if (GameDataStateStorage.fields_.game_rules_ & 0x4000000) goto reroll;
        if (IsMultiplayerNet && !forced) {
            for (int i = 1; i < MaxPlayerNum; i++) {
                if (i != faction_id && is_human(i)
                    && PlayersData[faction_id].goody_techs > PlayersData[i].goody_techs + 1
                    && (PlayersData[faction_id].ranking > PlayersData[i].ranking
                        || PlayersData[faction_id].tech_ranking > PlayersData[i].tech_ranking)) {
                    goto reroll;
                }
            }
        }
        const int start = rnd(89, "GOODYDATA");
        int tech_id;
        for (i = 0; i < 89; i++) {
            tech_id = (start + i) % 89;
            if (has_tech(tech_id, faction_id)) continue;
            if (!tech_avail(tech_id, faction_id)) continue;
            if (tech_is_preq(tech_id, TECH_BRAIN, 9999)
                && !GameDataStateStorage.fields_.game_tech_achieved_[TECH_BRAIN]) {
                continue;
            }
            // The roots count is its own variable: the image homes it at -0x24 (0x0057C0FA..0x0057C13F),
            // apart from the forest pick at -0x2C (0x0057C2A9..0x0057C525).
            int roots = 0;
            for (int j = 0; j < 2; j++) {
                const int preq = (&Technology[tech_id].preq_tech_1)[j];
                if ((&Technology[tech_id].preq_tech_1)[j] == -1) {
                    roots++;
                }
                if (preq >= 0 && Technology[preq].preq_tech_1 == -1
                    && Technology[preq].preq_tech_2 == -1) {
                    roots++;
                    break;
                }
            }
            if (roots >= 2) break;
        }
        if (i >= 89) goto reroll;
        if (tech_id == 78 || tech_id == 79 || tech_id == 81 || tech_id == 82 || tech_id == 83) {
            goto reroll;
        }
        if (!forced) {
            PlayersData[faction_id].goody_techs++;
        }
        if (is_local) {
            StringTemp[0] = '\0';
            strcat(StringTemp, "GOODYDATA");
            if (IsMultiplayerNet) {
                strcat(StringTemp, "1");
                parse_say(0, Technology[tech_id].name, -1, -1);
            }
            if (is_sea) {
                veh_battle_msg(StringTemp, "supply_sm.pcx");
            } else {
                NetMsg::pop(StringTemp, "supply_sm.pcx");
            }
        } else {
            tech_achieved(faction_id, tech_id, 0, 0);
            if (forced) {
                PlayersData[faction_id].tech_ranking--;
            }
            break;
        }
        tech_achieved(faction_id, tech_id, 0, 0);
        if (forced) {
            PlayersData[faction_id].tech_ranking--;
        }
        break;
    }
    case 11: {
        if (bad_reg(region_at(x, y))) goto reroll;
        if (!is_sea && (map_loc(x, y)->val3 & ~0x3F) > 0x40) goto reroll;
        if ((map_loc(x, y)->climate & ~0x1F) < 0x40) {
            kind = 12;
            continue;
        }
        if (!is_sea) {
            base_find(x, y);
            if (BaseFindDist < 3) goto reroll;
            pick = rnd(4, "GAHOODY3");
        } else {
            pick = 0;
        }
        site_radius(x, y, 0);
        found = 0;
        for (k = 0; k < 9; k++) {
            if (k && !rnd(3 - (pick > 1), "GOODYFOREST2")) continue;
            const int tx = wrap_map_x(x + RadiusOffsetX[k]);
            const int ty = y + RadiusOffsetY[k];
            if (!on_map(tx, ty)) continue;
            if (k && bit_at(tx, ty) & 0x100000) continue;
            if (!is_sea) {
                if (is_ocean(tx, ty)) continue;
                const int rocky = map_loc(tx, ty)->val3 & ~0x3F;
                if (rocky > 0x40 && pick < 2) continue;
                if (!rocky && pick == 2) continue;
            } else {
                const int altitude = map_loc(tx, ty)->climate & ~0x1F;
                if (altitude >= 0x60) continue;
                if (altitude < 0x40) {
                    if (k) continue;
                    alt_set_both(tx, ty, 2);
                }
            }
            bit_set(tx, ty, 0x288070, 0);
            if (is_sea) {
                bit_set(tx, ty, 0x8000, 1);
            } else {
                switch (pick) {
                case 0:
                    bit_set(tx, ty, 0x200000, 1);
                    bit_set(tx, ty, 0x8050, 0);
                    break;
                case 1:
                    bit_set(tx, ty, 0x8000, 1);
                    bit_set(tx, ty, 0x200000, 0);
                    break;
                case 2:
                    bit_set(tx, ty, 0x14, 1);
                    bit_set(tx, ty, 0x200040, 0);
                    break;
                case 3:
                    bit_set(tx, ty, 0x40, 1);
                    bit_set(tx, ty, 0x200010, 0);
                    break;
                }
            }
            synch_bit(tx, ty, faction_id);
            draw_tile(tx, ty, 2);
            found++;
        }
        if (!found) goto reroll;
        if (is_local) {
            if (is_sea) {
                NetMsg::pop("GOODYKELP", "kelp_sm.pcx");
                break;
            }
            switch (pick) {
            case 0:
                NetMsg::pop("GOODYFOREST", "forgr_sm.pcx");
                break;
            case 1:
                NetMsg::pop("GOODYFARM", "forgr_sm.pcx");
                break;
            case 2:
                NetMsg::pop("GOODYMINE", "supply_sm.pcx");
                break;
            case 3:
                NetMsg::pop("GOODYSOLAR", "supply_sm.pcx");
                break;
            }
        }
        break;
    }
    case 12:
    case 13:
    case 14:
    case 15:
    case 16:
    case 17: {
        int spore = 0;
        if (GameDataStateStorage.fields_.game_rules_ & 0x200000) goto reroll;
        if (GameDataStateStorage.fields_.game_rules_ & 0x1000000
            && GameDataStateStorage.fields_.diff_level_current_ <= 1) {
            goto reroll;
        }
        base_find(x, y, faction_id);
        pick = BaseFindDist;
        base_find(x, y);
        if (BaseFindDist <= 1) goto reroll;
        if (kind > 13) {
            const int terrain = (bit_at(x, y) & 0x20
                                 && (map_loc(x, y)->climate & ~0x1F) >= 0x40) ? 2 : 4;
            if ((GameDataStateStorage.fields_.game_state_ & 0x100000 ? 2 : 1) * pick
                < (kind - 13) * terrain + (4 - MapNativeLifeForms) * 2) {
                goto reroll;
            }
        }
        if (IsMultiplayerNet && faction_id == GameDataStateStorage.fields_.bottom_human_faction_
            && !rnd(2, "GOODYWIMPOUT2")) {
            goto reroll;
        }
        if (is_sea) {
            if (kind > static_cast<int>(GameDataStateStorage.fields_.game_state_ >> 20 & 1) + 12) goto reroll;
            GOODY_VEH.moves_expended += Rules.move_rate_roads;
        }
        found = 0;
        // Mac twin shape (goody_box 0x1045F8..0x104868): every failed spawn
        // continues to the step, and both arms share one stop test that
        // starts with is_sea (fe 120 -> 89).
        for (k = 0; k < 8; k += found ? range(5 - PlayersData[faction_id].current_num_bases / 2, 1, 4) : 1) {
            const int dir = (GameDataStateStorage.fields_.turn_current_num_ + k) % 8;
            const int tx = wrap_map_x(x + VehMoveDeltaX[dir]);
            const int ty = y + VehMoveDeltaY[dir];
            if (!on_map(tx, ty) || is_ocean(tx, ty) != is_sea || anything_at(tx, ty) >= 0) {
                continue;
            }
            if (is_sea) {
                const int isle_id = veh_init(BSC_ISLE_OF_THE_DEEP, 0, tx, ty);
                if (isle_id < 0) {
                    continue;
                }
                found++;
                Vehs[isle_id].visibility |= map_loc(tx, ty)->visibility;
                int count = rnd(2, "GOODY10") + 1;
                if (count >= veh_cargo(isle_id)) {
                    count = veh_cargo(isle_id);
                }
                for (; count > 0; count--) {
                    if (!(rand() % 5) && ExpansionEnabled) {
                        veh_init(BSC_SPORE_LAUNCHER, 0, tx, ty);
                        spore = 1;
                    } else {
                        veh_init(BSC_MIND_WORMS, 0, tx, ty);
                    }
                }
            } else {
                base_find(tx, ty);
                if (BaseFindDist <= 1) {
                    continue;
                }
                int worm_id;
                if (!(rand() % 5) && ExpansionEnabled) {
                    worm_id = veh_init(BSC_SPORE_LAUNCHER, 0, tx, ty);
                    spore = 1;
                } else {
                    worm_id = veh_init(BSC_MIND_WORMS, 0, tx, ty);
                }
                if (worm_id < 0) {
                    continue;
                }
                found++;
                Vehs[worm_id].visibility |= map_loc(tx, ty)->visibility;
                draw_tile(tx, ty, 2);
            }
            if (is_sea || kind > (GameDataStateStorage.fields_.game_state_ & 0x100000 ? 13 : 12)
                || GameDataStateStorage.fields_.turn_current_num_ < 15
                || BaseFindDist <= 3) {
                break;
            }
        }
        if (!found) goto reroll;
        if (is_local) {
            g_FX.play(0x11);
            if (spore) {
                NetMsg::pop(is_sea ? "GOODYISLE" : "GOODYWORMS",
                            is_sea ? "isle_sm.pcx" : "sporlnch_sm.pcx");
            } else {
                NetMsg::pop(is_sea ? "GOODYISLE" : "GOODYWORMS",
                            is_sea ? "isle_sm.pcx" : "mindworm_sm.pcx");
            }
            g_FX.fade(0x11);
        }
        break;
    }
    case 18: {
        if (is_sea) {
            if (rnd(4, "GOODY11")) goto reroll;
        } else if (!Weapon[VehPrototypes[GOODY_VEH.proto_id].weapon_id].offense_rating) {
            goto reroll;
        }
        if (VehPrototypes[GOODY_VEH.proto_id].plan == 12) goto reroll;
        if (IsMultiplayerNet) {
            found = 0;
            for (i = 1; i < MaxPlayerNum; i++) {
                if (GameDataStateStorage.fields_.lock_masks_.alive_mask_ & (1 << i) && is_human(i) && i != faction_id) {
                    if (is_sea) {
                        if (PlayersData[i].naval_census_packed >= PlayersData[faction_id].naval_census_packed) {
                            found = 1;
                        }
                    } else if (PlayersData[i].total_mil_veh >= PlayersData[faction_id].total_mil_veh) {
                        found = 1;
                    }
                    if (PlayersData[i].total_mil_veh < PlayersData[faction_id].total_mil_veh / 2) {
                        goto reroll;
                    }
                }
            }
            if (!found) goto reroll;
        }
        const int clone_id = veh_init(GOODY_VEH.proto_id, faction_id, x, y);
        if (clone_id < 0) goto reroll;
        Vehs[clone_id].home_base_id = -1;
        Vehs[clone_id].morale = GOODY_VEH.morale;
        Vehs[clone_id].dmg_incurred = GOODY_VEH.dmg_incurred;
        parse_says(0, VehPrototypes[GOODY_VEH.proto_id].veh_name, -1, -1);
        if (is_local) {
            NetMsg::pop("GOODYCLONE", "clone_sm.pcx");
        }
        break;
    }
    case 9999:
        if (is_local) {
            veh_battle_msg(is_sea ? "GOODYWHIRLPOOL" : "GOODYVANISH", 0);
        }
        kill(veh_id);
        return 1;
    default: {
        if (retry > 1) {
            return 0;
        }
        if (is_sea && (map_loc(x, y)->climate & ~0x1F) < 0x40) goto reroll;
        if (bit_at(x, y) & 0x20 && (map_loc(x, y)->climate & ~0x1F) >= 0x40) goto reroll;
        if (y <= 1) goto reroll;
        if (y >= MapLatitudeBounds - 2) goto reroll;
        if (GameDataStateStorage.fields_.game_rules_ & 0x10000) goto reroll;
        bit_set(x, y, 0x400, 1);
        const int resource = bonus_at(x, y, 0);
        site_radius(x, y, 0);
        if (is_local && resource) {
            if (resource == 1) {
                wave_it(0x28);
            } else if (resource == 2) {
                wave_it(0x2A);
            } else if (resource == 3) {
                ambience(0xD2);
                wave_it(0x29);
            }
            parse_say(0, Labels.strings_ptr[91 + resource], -1, -1);
            veh_battle_msg("GOODYRESOURCE", "supply_sm.pcx");
        }
        draw_tile(x, y, 2);
        if (rnd(3, "GAHOODY4") && !retry) {
            retry = 2;
            goto reroll;
        }
        break;
    }
    }
    return 0;
    }
}
#undef GOODY_VEH

/*
Purpose: Determine whether a faction is able to jump up the tech tree for the specified tech.
// ORIGINAL: 0x0057CE50 ?valid_tech_leap@@YAHHH@Z 0x0057CE50-0x0057CF9E BYTE_EXACT
// size      334 bytes
// prototype int (__cdecl ?valid_tech_leap@@YAHHH@Z)(int techID, int factionID)
// callers   1   call targets   2
// kind      game
// flags     frame;sp_ready;purged_ok
// calls     0x0057F0B0 0x005B9F20
Return Value: Is a tech leap possible? true/false
Status: Complete
*/
// TRIED: has_tech_call() (technology.h) exists for exactly this - a real
// out-of-line has_tech() the way best_specialist (base.cpp) needs one - but
// that idiom only works CROSS-TU. has_tech's `MEASURED inline` body lives in
// technology.h, included at the top of THIS file, so it is visible to every
// function below it uniformly; there is no position in tech.cpp where
// valid_tech_leap could sit "before" it the way tech_avail's own marker
// describes (that split predates has_tech's move into the header and no
// longer holds - tech_avail measures MISMATCH here too, not BYTE_EXACT).
// `#pragma inline_depth(0)` around this function has NO effect (measured):
// it limits the RECURSION depth of nested inline expansion, not whether a
// direct, first-level call to an explicitly `inline` function expands, and
// neither does `/Ob0` on this flag set. has_tech_call still reads correctly
// here even though it does not yet reproduce the image's real `call
// 0x5b9f20` at these 4 sites - fixing it needs has_tech's definition moved
// out of the header, which has ~108 other call sites across the tree and is
// out of scope for this body.
//   (STALE: has_tech_call DOES reproduce the image's four `call 0x5b9f20`
//   now - call_diff agrees on every call this body makes.)
// LEVER: the nine failure paths share one out-of-line `return false` because
//   they are `||`-combined conditions (pattern: `if (a || b) return 0;`), not
//   separate guards or a goto; the two `return true;` sites then stay inline.
// LEVER: indexed loops, not pointer locals - `Reactor[i].preq_tech`,
//   `Weapon[i].preq_tech`, `Weapon[i].offense_rating`. The image strength-
//   reduces each into a field pointer and keeps the weapon counter alive
//   (`shl esi, 4; movsx ecx, byte ptr [esi + 0x94ae68]`) only because the
//   body indexes the array again; a `RulesWeapon *weapon` local read the
//   field off the pointer and lost the call/shl/add/movsx order.
BOOL __cdecl valid_tech_leap(int tech_id, int faction_id) {
    if (Technology[tech_id].preq_tech_1 >= 0
        && (!has_tech(Technology[Technology[tech_id].preq_tech_1].preq_tech_1, faction_id)
            || !has_tech(Technology[Technology[tech_id].preq_tech_1].preq_tech_2, faction_id))) {
        return false; // missing a prerequisite of the 1st prerequisite
    }
    if (Technology[tech_id].preq_tech_2 >= 0
        && (!has_tech(Technology[Technology[tech_id].preq_tech_2].preq_tech_1, faction_id)
            || !has_tech(Technology[Technology[tech_id].preq_tech_2].preq_tech_2, faction_id))) {
        return false; // missing a prerequisite of the 2nd prerequisite
    }
    if (Technology[tech_id].preq_tech_1 <= TechDisabled
        || Technology[tech_id].preq_tech_2 <= TechDisabled) {
        return false; // disabled
    }
    for (int i = 0; i < MaxReactorNum; i++) {
        if (tech_id == Reactor[i].preq_tech) {
            return false; // leap not possible for reactor tech
        }
    }
    for (int j = 0; j < MaxWeaponNum; j++) {
        if (Weapon[j].preq_tech == tech_id) { // may end early if 2 weapons have the same preq
            // `ranking` is compared signed in the image (`jg`).
            if (PlayersData[faction_id].ranking > 2 // lowest two ranking factions
                || Weapon[j].offense_rating > weapon_budget(faction_id, 99, false) + 2) {
                return false;
            }
            return true;
        }
    }
    return true;
}

// ORIGINAL: 0x0057CFA0 ?study_artifact@@YAHH@Z 0x0057CFA0-0x0057D1E8 BYTE_EXACT
// RECOVERY_BINDING: v1 {"reason":"Consume the actual vehicle after snapshotting its location/faction, preserve the translator-base bypass and artifact link state, then choose eligible technology through genuine faction/Technology owners. No byte/reference or runtime claim is granted.","evidence":["git:3f579310:src/unrecovered/0057cfa0.cpp","image:01901cbf7196b0c5d0df9540a029520f5df8fd9a6b343deef8b5663872805fcf","recovery/tasks/scenario-artifact-unity-owner-coverage.json","Original full span and native physical COFF emitted symbol ?study_artifact@@YAHH@Z; existing source owns all referenced storage and services."]}
// TRIED: direct pointer-cast field reads/multiply-based offsets instead of the lea-chain scaling; diverges at instr #3 (prologue push/save order)
// Exact: rewritten from the image (direct Vehs/Bases indexing, flags ternary,
// zero-first random roll).
int __cdecl study_artifact(int veh_id) {
    char message[80];
    message[0] = 0;
    int x = Vehs[veh_id].x;
    int y = Vehs[veh_id].y;
    int faction_id = Vehs[veh_id].faction_id;
    strcat(message, "ARTIFACTTECH");
    int base_id = base_at(x, y);
    if (GameDataStateStorage.fields_.secret_project_.universal_translator() != base_id && base_id >= 0
        && Bases[base_id].state & BSTATE_ARTIFACT_LINKED) {
        if (!(Bases[base_id].state & BSTATE_ARTIFACT_ALREADY_LINKED)
            && faction_id == ConsoleGlobal.faction_id_) {
            parse_says(0, Bases[base_id].name_string, -1, -1);
            NetMsgPrimary.pop("ALREADYARTIFACT", -5000, 0, "art_dis_sm.pcx");
            Bases[base_id].state |= BSTATE_ARTIFACT_ALREADY_LINKED;
        }
        return 0;
    }
    veh_kill(veh_id);
    draw_tile(x, y, 2);
    if (faction_id == ConsoleGlobal.faction_id_) {
        g_FX.play(0x23);
        popp(ScriptPopupFile, message, 0, "art_dis_sm.pcx", 0);
    }
    PlayersData[faction_id].flags = (PlayersData[faction_id].flags & 0x10)
        ? PlayersData[faction_id].flags | 0x4 : PlayersData[faction_id].flags | 0x10;
    if (base_id >= 0) {
        Bases[base_id].state |= BSTATE_ARTIFACT_LINKED;
    }
    int best_score = -1;
    int best_tech = -1;
    for (int tech_id = 0; tech_id < MaxTechnologyNum; tech_id++) {
        if (has_tech(tech_id, faction_id) || !tech_avail(tech_id, faction_id)) {
            continue;
        }
        BOOL has_prereq_1 = has_tech(Technology[tech_id].preq_tech_1, faction_id);
        BOOL has_prereq_2 = has_tech(Technology[tech_id].preq_tech_2, faction_id);
        if (!has_prereq_1 && !has_prereq_2) {
            continue;
        }
        int weight = 8;
        if (!has_prereq_1 || !has_prereq_2) {
            if (!valid_tech_leap(tech_id, faction_id)) {
                continue;
            }
            weight = (11 - PlayersData[faction_id].ranking) * 2;
        }
        int roll = rnd(weight, "GOODYARTIFACT2");
        if (roll > best_score) {
            best_score = roll;
            best_tech = tech_id;
        }
    }
    if (best_tech >= 0) {
        tech_achieved(faction_id, best_tech, 0, 0);
    }
    return 1;
}







// The ordinary direction rows are shared by map and vehicle consumers.
// battle_fight uses these when mode is zero; nonzero mode selects the full
// RadiusOffsetX/Y owners in map.cpp, not separate eight-element Alt arrays.
// The pinned bases are 66EF50/66EF74 versus 66EFBC/66F440. action_destroy
// passes radius indices 1..24, so the latter must retain their 289 entries.
// These are file-backed initial values rather than independent BSS storage.
// The ordinary tables also contain the stationary centre at index eight.
// Eight directions followed by the centre, sampled by scoot setup's nine
// iterations. Both complete initial runs are present in original .rdata.
// RECOVERY_OBJECT: v2 0x0066EF50 0x0066EF74 ?VehMoveDeltaX@@3QBHB 0x004BFE00
const int VehMoveDeltaX[9] = {1, 2, 1, 0, -1, -2, -1, 0, 0};

// RECOVERY_OBJECT: v2 0x0066EF74 0x0066EF98 ?VehMoveDeltaY@@3QBHB 0x004BFE00
const int VehMoveDeltaY[9] = {-1, 0, 1, 2, 1, 0, -1, -2, 0};
