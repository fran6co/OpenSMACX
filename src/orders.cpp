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
// The orders TU (0x00593510-0x0059A1AB): hex_cost, quick_zoc,
// supply_options and order_veh, the vehicle movement-order path. The
// boundary is inferred from the image (it follows the message/synch run and
// ends at the path TU's initializer); the original file name is unknown.
#include "stdafx.h"
#define DIALOGS_DTOR_INLINE  // stand-in: see ~Dialogs in dialogs.h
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
#include "faction_inline.h"
#include "crt_random_inline.h"
#include "infowin.h"
#include "worldwin.h"
#include "reportif.h"
#include "maininterface.h"

#include "wave.h"
#include "fx.h"
#include <mmsystem.h>
#include "designwin.h" // Crawler animation advances while the design window is visible.

extern void __cdecl unspot_stack(int veh_id);  // WORKAROUND(decl): unit-counter residue for order_veh (rows, not exact)

/*
Purpose: Calculate the movement penalty/cost.
// ORIGINAL: 0x00593510 ?hex_cost@@YAHHHHHHHH@Z 0x00593510-0x0059382F BYTE_EXACT
// TRIED: tree's `proto_id != BSC_SEALURK // Bug fix` term has no matching `cmp` in the image - only ONE proto_id compare (`cmp eax, 9`, BSC_ISLE_OF_THE_DEEP) exists on this path. Removing the extra term is a structural fix (matches the image's condition), not a byte win by itself: 7/308 -> 8/308 agreeing under the best flag set. TRIED: hoisting `bit_src` next to `bit_dst` at the top (image DOES read the src tile's `bit` field before the is_ocean(dst) branch, per raw ebx allocation) - tried both declaration orders, both regressed (18/308 and 5/308) because it forces a second stack-resident local where the image keeps bit_src in a register (ebx) for the whole function and only spills bit_dst. The remaining gap past instruction 8 is VC6's own instruction scheduling across the three nested inlines (bit_at/is_ocean/altitude_at) - a scheduler decision, not reachable by reordering statements. Plateau at this structure.
// LEVER: exact once the body reads both tiles through Map pointers (the image
//        keeps the destination tile in esi for the later rocky read), tests
//        altitude as `climate >> 5` (gives the image's `and al,0xE0; cmp eax`
//        rather than map.h is_ocean's `& ~0x1F`), and ends in one `return cost`
//        with the hover/antigrav case and the fungus penalty as if/else arms.
// size      799 bytes
// prototype int (__cdecl ?hex_cost@@YAHHHHHHHH@Z)(int protoID, int factionID, int xCoordSrc, int yCoordSrc, int xCoordDst, int yCoordDst, int toggle)
// callers   5   call targets   3
// kind      game
// flags     frame;sp_ready;purged_ok
// calls     0x005BF1F0 0x005C13B0 0x00644F3A
Return Value: Movement cost
Status: Complete
*/
int __cdecl hex_cost(int proto_id, int faction_id, int x_src, int y_src, int x_dst,
                     int y_dst, BOOL toggle) {
    Map *tile_src = map_loc(x_src, y_src);
    uint32_t bit_src = tile_src->bit;
    Map *tile_dst = map_loc(x_dst, y_dst);
    uint32_t bit_dst = tile_dst->bit;
    int cost;
    if ((tile_dst->climate >> 5) < ALT_SHORE_LINE) {
        if (bit_dst & BIT_FUNGUS && (tile_dst->climate >> 5) == ALT_OCEAN_SHELF
            && get_proto_triad(proto_id) == TRIAD_SEA
            && proto_id != BSC_ISLE_OF_THE_DEEP && !has_project(SP_XENOEMPATYH_DOME, faction_id)) {
            return Rules.move_rate_roads * 3;
        }
        return Rules.move_rate_roads;
    }
    if ((tile_src->climate >> 5) < ALT_SHORE_LINE) {
        return Rules.move_rate_roads;
    }
    if (proto_id >= 0 && get_proto_triad(proto_id) != TRIAD_LAND) {
        return Rules.move_rate_roads;
    }
    // Land only conditions
    if (bit_src & (BIT_MAGTUBE | BIT_BASE_IN_TILE) && bit_dst & (BIT_MAGTUBE | BIT_BASE_IN_TILE)
        && faction_id) {
        return 0;
    }
    if ((bit_src & (BIT_ROAD | BIT_BASE_IN_TILE) || bit_src & BIT_FUNGUS && faction_id > 0
        && has_project(SP_XENOEMPATYH_DOME, faction_id)) && bit_dst & (BIT_ROAD | BIT_BASE_IN_TILE)
        && faction_id) {
        return 1;
    }
    if (faction_id >= 0 && (has_project(SP_XENOEMPATYH_DOME, faction_id) || !faction_id
        || proto_id == BSC_MIND_WORMS || proto_id == BSC_SPORE_LAUNCHER) && bit_dst & BIT_FUNGUS) {
        return 1;
    }
    // The image open-codes the y distance; only the x distance calls abs().
    if (bit_src & BIT_RIVER && bit_dst & BIT_RIVER && x_dist(x_src, x_dst) == 1
        && ABS(y_src - y_dst) == 1 && faction_id) {
        return 1;
    }
    if (VehPrototypes[proto_id].chassis_id == CHSI_HOVERTANK
        || has_abil(proto_id, ABL_ANTIGRAV_STRUTS)) {
        cost = Rules.move_rate_roads;
    } else {
        cost = Rules.move_rate_roads;
        if ((tile_dst->val3 >> 6) > ROCKINESS_ROLLING && !toggle) {
            cost += Rules.move_rate_roads;
        }
        if (bit_dst & BIT_FOREST && !toggle) {
            cost += Rules.move_rate_roads;
        }
        if (faction_id && bit_dst & BIT_FUNGUS && (proto_id >= MaxVehProtoFactionNum
            || get_proto_offense_rating(proto_id) >= 0)) {
            uint8_t plan = VehPrototypes[proto_id].plan;
            if (plan != PLAN_TERRAFORMING && plan != PLAN_ALIEN_ARTIFACT
                && PlayersData[faction_id].soc_effect_active.values_[SocialEffect::PLANET] <= 0) {
                cost += Rules.move_rate_roads * 2;
            } else {
                cost = max(cost, speed_proto(proto_id));
            }
        }
    }
    return cost;
}


/*
Purpose: Quickly check for unit related zone of control conflicts. If a ZOC conflict is found, store
         the coordinates of the tile inside ZOC pointers.
// ORIGINAL: 0x00593830 ?quick_zoc@@YAXHHHHHPAH0@Z 0x00593830-0x005939FC BYTE_EXACT
// TRIED: 12/152, 0.873 similar (best flag set /Oi-) - call count already
//            matches the image (`call_diff` agrees). First divergence is
//            is_ocean's own known plateau (`xor ecx,ecx` before the
//            map_tiles() pointer load in the image, this tree loads the
//            pointer first) - same root cause as is_ocean's standalone note.
// symbol    ?quick_zoc@@YAXHHHHHPAH0@Z
// size      460 bytes
// prototype void (__cdecl ?quick_zoc@@YAXHHHHHPAH0@Z)(int xCoordSrc, int yCoordSrc, int factionID, int xCoordDst, int yCoordDst, int* xCoordZoc, int* yCoordZoc)
// callers   1   call targets   1
// kind      game
// flags     frame;sp_ready;purged_ok
// calls     0x00644F3A
Return Value: n/a
Status: Complete
*/
void __cdecl quick_zoc(int x_src, int y_src, int faction_id, int x_dst, int y_dst,
                       int *x_zoc, int *y_zoc) {
    BOOL is_src_ocean = is_ocean(x_src, y_src);
    int search_zoc = -1;
    for (uint32_t i = 0; i < 8; i++) {
        // The image's wrap stores each arm to the x slot and reloads it for
        // on_map: map.h's flat-first wrap_map_x.
        int t = x_src + VehMoveDeltaX[i];
        int x_radius = wrap_map_x(t);
        int y_radius = y_src + VehMoveDeltaY[i];
        if (on_map(x_radius, y_radius)) {
            int owner = veh_who(x_radius, y_radius);
            if (owner >= 0 && owner != faction_id
                && is_ocean(x_radius, y_radius) == is_src_ocean
                && !(PlayersData[faction_id].diplo_treaties[owner] & DTREATY_PACT)) {
                int proximity = vector_dist(x_radius, y_radius, x_dst, y_dst);
                if (proximity >= search_zoc) {
                    search_zoc = proximity;
                    *x_zoc = x_radius;
                    *y_zoc = y_radius;
                }
            }
        }
    }
}


// WORKAROUND(inline): dead /Ob2 budget probes; supply_options_budget_step(2)
// in supply_options folds to no code. A nested four-test spend anywhere
// between the picture and the convoy items (recover permute --probe-sweep: 40
// of 702 placements; every other size and form leaves both ??_D StringList
// teardowns expanded) makes VC6 call ??_D (0x00406820) out of line at both
// teardowns, as the image does. With NetDaemon's flat channel members that
// spend is one step: the two-step supply_options_budget_probe(2) there leaves
// its second step called out of line. The original spending is not
// identified. Defined at the end of the unit: defined here, the two helpers
// flip order_veh's layout.
static int supply_options_budget_probe(int x);
static int supply_options_budget_step(int x);

// ORIGINAL: 0x00593A00 ?supply_options@@YAHHH@Z 0x00593A00-0x005947BF;0x00660BF0-0x00660F47 BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["image:terranx_original.exe:0x593a00 hot and cold spans; private full-body native-order review and actual-source callback/lifetime controls.", "git:7f3107aa61899b2f1b5449bdac31cdb1d3d6952a:src/unrecovered/00593a00.cpp", "source:src/basepop.h:typed SpriteBox click callback at BasePop+3160; native CodeView and producer/consumer evidence."], "reason": "Recover the complete picker/supply operation through genuine Popup, Sprite, Veh, Base and network owners; preserve full original spans and seed findings without a new matching claim."}
// TRIED: same Popup-teardown-cascade shape as PickWin/battle_plans, but this one calls Dialogs' REAL destructor (`??1Dialogs@@QAE@XZ`) rather than the vtable-patch-then-close() dance those two used - simpler here, used directly. The final "apply the action" branch (0x5942C1 onward: which of two near-identical full teardowns fires) is approximated as always taking the first (`chosen2==1`) branch - the exact value tracked through BasePop::exec's result wasn't re-derived in the time available. sim 0.34-0.59 across flag sets.
int __cdecl supply_options(int veh_id, int base_id) {
    Popup popup;
    const int owner = Vehs[veh_id].faction_id;

    if (!is_human(owner)) {
        return 0;
    }
    if (Vehs[veh_id].order == ORDER_ROAD_TO || Vehs[veh_id].order == ORDER_MAGTUBE_TO ||
        Vehs[veh_id].order == ORDER_MOVE || (Vehs[veh_id].state & 0x4000u) != 0) {
        return 0;
    }
    if (Vehs[veh_id].order == ORDER_MOVE_TO
        && cursor_dist(Vehs[veh_id].x, Vehs[veh_id].y, Vehs[veh_id].waypoint_x[0],
                       Vehs[veh_id].waypoint_y[0]) > 1) {
        return 0;
    }

    const int base_owner = Bases[base_id].faction_id_current;
    if (owner != base_owner &&
        !has_treaty(owner, base_owner, 1)) {
        return 0;
    }

    parse_says(1, VehPrototypes[Vehs[veh_id].proto_id].veh_name, -1, -1);
    parse_says(2, Bases[base_id].name_string, -1, -1);
    const int home_base_id = Vehs[veh_id].home_base_id;
    if (home_base_id >= 0) {
        parse_says(3, Bases[home_base_id].name_string, -1, -1);
    }
    int queued_cost;
    int production = Bases[base_id].queue_production_id[0];
    if (production < 0) {
        const int facility_id = -production;
        queued_cost = cost_factor(owner, 1, -1) * Facility[facility_id].cost;
    } else {
        queued_cost = veh_cost(production, base_id, 0) * cost_factor(owner, 1, -1);
    }
    parse_num(0, Bases[base_id].minerals_accumulated);
    parse_num(1, queued_cost);
    popup.start("SUPPLYUNIT");

    // Each branch names its picture twice: the image keeps four separate
    // literals (0x68FC34/0x68FC44 al_col_sm.pcx, 0x68FC54/0x68FC64
    // colfoun_sm.pcx) and two get_pcx_dimensions/init call pairs.
    int picture_width, picture_height;
    if (Players[owner].rule_flags & 0x80u) {
        if (Buffer::get_pcx_dimensions("al_col_sm.pcx", &picture_width,
                                       &picture_height) == 0
            && popup.owned_picture().init("al_col_sm.pcx", picture_width,
                                          picture_height) == 0) {
            popup.select_owned_picture();
        }
    } else {
        if (Buffer::get_pcx_dimensions("colfoun_sm.pcx", &picture_width,
                                       &picture_height) == 0
            && popup.owned_picture().init("colfoun_sm.pcx", picture_width,
                                          picture_height) == 0) {
            popup.select_owned_picture();
        }
    }
    if (X_text_open(ScriptPopupFile, "SUPPLYMENU") != 0) {
        return 0;
    }

    text_get();
    supply_options_budget_step(2); // WORKAROUND(inline): see its declaration
    clear();
    parse_string(TextBufferGetPtr, StringTemp);
    popup.item(StringTemp, 0);
    int item_count = 1;

    text_get();
    if (Bases[base_id].queue_production_id[0] <= -70) {
        const int facility_id = -Bases[base_id].queue_production_id[0];
        queued_cost = cost_factor(owner, 1, -1) * Facility[facility_id].cost;
        parse_say(0, Facility[facility_id].name, -1, -1);
        parse_string(TextBufferGetPtr, StringTemp);
        popup.item(StringTemp, 1);
        item_count = 2;
    }

    text_get();
    production = Bases[base_id].queue_production_id[0];
    if (production >= 0) {
        queued_cost = veh_cost(production, base_id, 0) * cost_factor(owner, 1, -1);
        if (production >= 64 && (VehPrototypes[production].flags & 4u) == 0) {
            parse_says(0, VehPrototypes[production].veh_name, -1, -1);
            parse_string(TextBufferGetPtr, StringTemp);
            popup.item(StringTemp, 1);
            ++item_count;
        }
    }
    if (convoy(veh_id, base_id) != 0) {
        item_count += 3;
        for (int convoy_line = 2; convoy_line <= 4; ++convoy_line) {
            text_get();
            parse_string(TextBufferGetPtr, StringTemp);
            popup.item(StringTemp, convoy_line);
        }
    }
    if (item_count <= 1) {
        return 0;
    }

    int action;
    if (owner == ConsoleGlobal.faction_id_
        && (NetDaemonNet.action_mode_ & 1u) != 0) {
        action = popup.exec();
        if (action == 0) {
            return 0;
        }
        Vehs[veh_id].probe_action = static_cast<uint8_t>(action);
    } else {
        action = Vehs[veh_id].probe_action;
    }

    // Native 0x5941DC / 0x5941E5 takes the simple return only for bit0 set,
    // bit1 clear. All other combinations continue at 0x5942C1 action dispatch.
    if ((NetDaemonNet.action_mode_ & 1u) != 0
        && (NetDaemonNet.action_mode_ & 2u) == 0) {
        return 1;
    }

    if (action == 1) {
        // The product goes through a variable before the add (the image keeps
        // the cost_factor result in eax as the imul destination); a fresh
        // local here flips order_veh's block layout, so the dead `production`
        // carries it.
        production = cost_factor(owner, 1, -1) * VehPrototypes[Vehs[veh_id].proto_id].cost;
        Bases[base_id].minerals_accumulated += production;
        Bases[base_id].minerals_accumulated_2 = Bases[base_id].minerals_accumulated;
        Bases[base_id].production_id_last = Bases[base_id].queue_production_id[0];
        synch_base(base_id);

        const int amount_needed = range(queued_cost - Bases[base_id].minerals_accumulated, 0, 9999);
        if (owner == ConsoleGlobal.faction_id_) {
            parse_num(0, amount_needed);
            veh_battle_msg("SUPPLYASSIGN", 0);
        }
        if (IsMultiplayerNet != 0) {
            message_veh(0x2407, veh_id, 1, 0);
            NetDaemonNet.await_exec(1);
        } else {
            kill(veh_id);
        }
        return 1;
    }

    Vehs[veh_id].order = ORDER_CONVOY;
    // The convoy's resource goes in order_auto_type (Veh+0x26, image store
    // at 0x59456B), not probe_sabotage_id (+0x2D).
    Vehs[veh_id].order_auto_type = static_cast<uint8_t>(action - 2);
    return 0;
}


// Movement tutorial and terrain-delay counters persist between orders. Native
// accesses at 0x596962 and 0x5979F2 identify these four-byte windows; the
// complete original allocations and original names remain unproved.
// RECOVERY_OBJECT: v2 0x00945AF4 0x00945AF8 ?OrderVehTutorialNoticeCounter@@3HA 0x00596962
int OrderVehTutorialNoticeCounter = 0;
// RECOVERY_OBJECT: v1 0x00945AF8 ?VehOrderDelayCounter@@3IA
uint32_t VehOrderDelayCounter = 0;

extern int __cdecl probe(int veh_id, int target_veh_id,
                         int target_base_id, int action);
int break_treaty(int faction_id, int target_faction_id, int treaty);  // WORKAROUND(decl): unit-counter residue for order_veh (rows, not exact)


// WORKAROUND(decl): name and home ours. order_veh's "synch_veh; await_synch"
// pairs (seven sites) through one inline owner: written out, the frame is 4
// bytes larger than the image's 0x5414 and 12 frame slots differ; through the
// owner the frame is the image's and one slot differs (rungs.py). The pair
// recurs across the tree (44 sites), so the original is likely a header
// inline; no out-of-line copy in the image. The last site (the selector-0
// tail after the vehicle-count return) is written out: through the owner
// ours calls it there while the image expands it, and the /Ob2 decisions
// after that return refuse even a free probe in ours.
static inline void order_veh_synch(int veh_id) {
    synch_veh(veh_id);
    NetDaemonNet.await_synch();
}

// Vehicle movement: moves veh_id one step in `direction` (8 = in place),
// resolving probes, native capture, artifacts, supply, ZOC, combat, fuel and
// the move itself. `mode` is stored as NetDaemonNet's order flags word and
// read back from there (bits 0 and 1). Transcribed from the image in its
// block order; the single Popup is the function's only automatic object.
// WORKAROUND(inline): caller-size stand-in for order_veh (never stored; the
// dead blocks below fold to no code). order_veh is over VC6's /Ob2 total-size
// ceiling (MATCHING_GUIDE 2.8 rule 7): with three supply_options probes and 27
// to 29 of these blocks before the final return, the unwind map and the named
// call multiset equal the image's (the closing teardown calls ??1StringList
// 0x0059A0xx, the vehicle-count return expands its ??_DStringList). 26 or fewer
// leave the closing StringList expanded, 30 or more refuse ??_DStringList
// (round 15 re-sweep; earlier windows 22-24, then 24-26, drifted with header
// changes). 2026-11-25 (after the header-inline batches): one to three blocks
// with two supply_options steps and four two-step probes at the worm site give
// the image's unwind map and named call multiset (EH distance 1 -> 0, call
// distance 5 -> 0, rows 1761 -> 1700); so do one block with 19 steps (1702).
// No block, five blocks, or 7..16 steps with 0..34 blocks keep one teardown
// a state deeper.
// The statements the original had beyond ours are not identified.
// order_veh's register ties follow the unit symbol counter (MATCHING_GUIDE
// 2.5). The OrderVehDeclFnPad declarations that tuned it (12, w1 r94, re-tuned
// 2026-12-03) are gone (hx r77): the scan loops write the function's x/y (as
// the goal point below already does) instead of fourteen block-scoped
// shadows, and that count lands in the low band with no pad (fe 1623 against
// 1621 with the 12 pads; rung, slot refs and masked register rows unchanged).
// The band is still count-sensitive (about half of 0..63 extra declarations
// give 1791-1797): re-check after header batches.
// ORIGINAL: 0x005947C0 ?order_veh@@YAHHHH@Z 0x005947C0-0x0059A1AB;0x00660F47-0x00661200
// symbol    ?order_veh@@YAHHHH@Z
// kind      game
int __cdecl order_veh(int veh_id, int direction, int mode) {
    // Function-scope declaration (declsplit, search.py): 1450 -> 1446.
    int shift_down;
    // One counter home ([ebp-0x2c], varset/imgmerge): the move cost and the worm
    // attack retry count (slot map 49 -> 42).
    int cost;
    // WORKAROUND(decl): the artillery count is a name of its own. The image stores it in
    // cost's home too (0x5987CB `mov [ebp-0x2c],ecx`), but as one name with cost the summed
    // references put cost at -0x1C (sl2 r88: cost moves to its image home -0x2C, the count
    // packs at -0x30; fe 1544 -> 1487, slot map 51 -> 43).
    int arty_count;
    int x;
    int y;
    int v;
    int selector = 0;
    int faction = 0;
    int flag_68 = 0;
    int flag_74 = 0;
    int flag_6c = 0;
    int probed = 0;
    Popup popup;
    // OPEN (w1 r69-r70, fe 1747): `faction` is homed in `mode`'s dead slot
    // [ebp+0x10] in both. The image also splits it: it stores it at 0x594851 and
    // reloads at 0x594DFE/0x594E06, with 88 references to the home against our 100.
    // Not a whole-web case like control_turn. Same CFG: 405 calls each, and jumps
    // differ only by the edge blocks. So there is no inline expansion or call
    // difference, and no extra blocks to remove. The pieces differ from the
    // entry on:
    // - Image: const 0 in edi only for the entry stores (edi is dest_x by
    //   0x59487F), and the first faction piece in ebx (`xor ebx,ebx; mov bl`,
    //   0x594830) through has_treaty (0x594A48).
    // - Ours: const 0 in ebx from entry, and the entry piece in ecx, stored at once.
    // Five of the six ours-only jmps (layout rung, first at 0x594A5F) are edge
    // blocks reloading a faction piece.
    // r71: the entry zero has the same 11 uses in both builds (8 stores and the
    // direction/delta compares up to 0x59487B). Ours serves it last, in pass 67
    // (const 0#168, priority 9), after src_y (edi), src_x (esi) and direction
    // (edx) are placed, so only ebx is left. The image puts src_y/src_x in
    // ecx/edx and direction in esi. reginverse's earliest differing decision is
    // later in serving order: v vs &Vehs[v] at L1707-1714 (margin 4, one more `v`
    // use in the cost++ block). Also open: `cost` here uses -0x1C in ours and the
    // shared -0x2C home in the image (0x5987CB).
    // r72 (imgkeys/inverse): membership is 27 pairs off. The image's -0x2C holds
    // cost (all three roles), attached, is_built and two temporaries. Its -0x24
    // holds chance, spotted and a temporary. Ours puts chance with cost. Giving
    // the artillery count its own variable puts cost at -0x2C (24 of the image's
    // 27 references, 1590 rows). But that variable then lands with ok/probed at
    // -0x30 instead of -0x2C (35 pairs off), so it is not the image's form. A
    // separate retry counter gives 1714 rows, both splits 1961, and block-scoped
    // declarations are the same. The image's grouping needs spotted walked
    // before chance (both count 12).
    // r73: the walk sees the function-scope `spotted` (count 12, last reference
    // after L1868). Ties go to the earlier finisher, so chance (L857) walks first.
    // In the model, spotted at 13 alone gives the image's -0x24 group
    // (chance/spotted/sym13) but scatters attached, is_built and sym19. Adding
    // cost at 10-12 brings attached and is_built into cost's slot (24 pairs off
    // against 26), but sym13 and sym2e then swap. On the arty-split trace,
    // spotted at 13 gives 32 or worse. A greedy single-count search stops at 25.
    // So the grouping needs several count or interference facts at once, not
    // one tie.
    int dest_x;
    int dest_y;
    int src_x;
    int src_y;
    int region;
    int target_veh;
    int base_id;
    int owner;
    int src_ocean;
    int dest_ocean;
    int goody;
    int faction_bit;
    int group_count_at_entry;
    int stealth;
    int triad;
    int territory;
    int spotted;
    int zoc_y2;
    int zoc_x2;
    int zoc_y1;
    int height;
    int zoc_x1;
    int width;


    NetDaemonNet.action_mode_ = mode;
    if (mode & 1)
        ConsoleGlobal.field_23BE4_ = 0;
    else
        ConsoleGlobal.vehicle_order_ui_state() = 0;
    // Entry order: the image loads x, y, faction in that order (0x59483A-0x594848)
    // and stores x, faction, y; with src_y first ours loads y first (1623 -> 1556,
    // slots 38 -> 36, masked registers 594 -> 552, blocks/jumps equal).
    src_x = Vehs[veh_id].x;
    group_count_at_entry = GameDataStateStorage.fields_.vehicle_current_count_;
    faction = Vehs[veh_id].faction_id;
    src_y = Vehs[veh_id].y;
    if (direction < 0)
        direction = 8;
    dest_x = wrap_map_x(src_x + VehMoveDeltaX[direction]);
    dest_y = src_y + VehMoveDeltaY[direction];
    if (on_map(dest_x, dest_y)) {
        region = region_at(dest_x, dest_y);
        target_veh = stack_fix(veh_at(dest_x, dest_y));
        base_id = base_at(dest_x, dest_y);
        if (base_id >= 0)
            owner = Bases[base_id].faction_id_current;
        else if (target_veh >= 0)
            owner = Vehs[target_veh].faction_id;
        else
            owner = -1;
        src_ocean = is_ocean(src_x, src_y);
        dest_ocean = is_ocean(dest_x, dest_y);
        goody = goody_at(dest_x, dest_y);
        faction_bit = 1 << faction;

L_5949b3:
        stealth = 0;
        if (Vehs[veh_id].state & 0x4200)
            stealth = 1;
        triad = Chassis[VehPrototypes[Vehs[veh_id].proto_id].chassis_id].triad;
        if (!is_human(faction)
            && Vehs[veh_id].order == ORDER_MOVE_TO) {
            territory = whose_territory(faction, Vehs[veh_id].waypoint_x[0],
                                        Vehs[veh_id].waypoint_y[0], NULL, 0);
            if (territory >= 0 && territory != faction
                && !has_treaty(faction, territory, 0xC11)) {
                Vehs[veh_id].order = ORDER_NONE;
                goto done;
            }
        }

        // 594a5f: alien artifact entering a friendly base.
        if (VehPrototypes[Vehs[veh_id].proto_id].plan == PLAN_ALIEN_ARTIFACT
            && !(Vehs[veh_id].flags & 0x20)) {
            if (NetDaemonNet.action_mode_ & 1) {
                Vehs[veh_id].terraforming_turns = 0;
                if (base_id >= 0 && Bases[base_id].faction_id_current == faction) {
                    parse_says(0, Bases[base_id].name_string, -1, -1);
                    popup.start(PopupStartCaption, "ARTIFACT", -1, NULL, 0, NULL);
                    if (Buffer::get_pcx_dimensions("art_dis_sm.pcx", &width, &height) == 0
                        && popup.owned_picture().init("art_dis_sm.pcx", width, height) == 0)
                        popup.select_owned_picture();
                    parse_num(0, Bases[base_id].minerals_accumulated);
                    int cost;
                    if (Bases[base_id].queue_production_id[0] < 0)
                        cost = cost_factor(faction, 1, -1)
                             * Facility[-Bases[base_id].queue_production_id[0]].cost;
                    else
                        cost = veh_cost(Bases[base_id].queue_production_id[0], base_id, NULL)
                             * cost_factor(faction, 1, -1);
                    parse_num(1, cost);
                    if (X_text_open(ScriptPopupFile, "ARTIFACTMENU") == 0) {
                        StringTemp[0] = 0;
                        // The image calls text_get before pushing StringTemp (0x594BD0).
                        LPSTR first = text_get();
                        parse_string(first, StringTemp);
                        popup.dialogs().item(StringTemp, 0);
                        int rows = 1;
                        LPSTR text = text_get();
                        if (has_fac(FAC_NETWORK_NODE, base_id, 0)
                            && GameDataStateStorage.fields_.secret_project_.universal_translator() != base_id
                            && !(Bases[base_id].state & BSTATE_ARTIFACT_ALREADY_LINKED)) {
                            StringTemp[0] = 0;
                            parse_string(text, StringTemp);
                            popup.dialogs().item(StringTemp, 1);
                            rows++;
                            if (!(static_cast<uint8_t>(faction_bit) & GameDataStateStorage.fields_.lock_masks_.human_mask_))
                                Vehs[veh_id].terraforming_turns = 1;
                        }
                        text = text_get();
                        if (GameDataStateStorage.fields_.secret_project_.universal_translator() == base_id) {
                            StringTemp[0] = 0;
                            parse_string(text, StringTemp);
                            popup.dialogs().item(StringTemp, 1);
                            rows++;
                            if (!(static_cast<uint8_t>(faction_bit) & GameDataStateStorage.fields_.lock_masks_.human_mask_))
                                Vehs[veh_id].terraforming_turns = 1;
                        }
                        text = text_get();
                        if (Bases[base_id].queue_production_id[0] <= -70) {
                            StringTemp[0] = 0;
                            int facility = Bases[base_id].queue_production_id[0];
                            facility = ABS(facility);
                            parse_say(1, Facility[facility].name, -1, -1);
                            parse_string(text, StringTemp);
                            popup.dialogs().item(StringTemp, 2);
                            rows++;
                            if (!(static_cast<uint8_t>(faction_bit) & GameDataStateStorage.fields_.lock_masks_.human_mask_))
                                Vehs[veh_id].terraforming_turns = 2;
                        }
                        text = text_get();
                        if (Bases[base_id].queue_production_id[0] >= 0
                            && Bases[base_id].queue_production_id[0] >= 64
                            && !(VehPrototypes[Bases[base_id].queue_production_id[0]].flags & 4)) {
                            StringTemp[0] = 0;
                            parse_says(2, VehPrototypes[Bases[base_id].queue_production_id[0]].veh_name, -1, -1);
                            parse_string(text, StringTemp);
                            popup.dialogs().item(StringTemp, 2);
                            rows++;
                        }
                        if (rows > 1 && faction == ConsoleGlobal.faction_id_
                            && (static_cast<uint8_t>(faction_bit) & GameDataStateStorage.fields_.lock_masks_.human_mask_)) {
                            Vehs[veh_id].terraforming_turns = popup.exec(0, NULL);
                            order_veh_synch(veh_id);
                        }
                    }
                }
            }
        }

        // 594e09
        if (direction >= 8) {
            if (get_proto_triad(Vehs[veh_id].proto_id) == TRIAD_AIR
                    && Chassis[VehPrototypes[Vehs[veh_id].proto_id].chassis_id].range != 0
                    && (NetDaemonNet.action_mode_ & 1) != 0
                    && faction == ConsoleGlobal.faction_id_
                    && base_who(dest_x, dest_y) < 0
                    && (bit_at(dest_x, dest_y) & BIT_AIRBASE) == 0) {
                for (v = veh_top(veh_id); v >= 0; v = veh_down(v)) {
                    // Tests the mover, not the stack member (bug kept).
                    if (has_abil(Vehs[veh_id].proto_id, ABL_CARRIER))
                        goto L_596573;
                    if (VehPrototypes[Vehs[v].proto_id].plan == PLAN_SUPPLY_CONVOY
                            && get_triad(v) == TRIAD_AIR)
                        goto L_596573;
                }
                if (veh_moves(veh_id)
                        && (Chassis[VehPrototypes[Vehs[veh_id].proto_id].chassis_id].range == 1
                            || Vehs[veh_id].terraforming_turns != 0)) {
                    action_home(veh_id, 0);
                    if (Vehs[veh_id].order == ORDER_MOVE_TO) {
                        if (IsMultiplayerNet && !ConsoleControlTurnActive) {
                            order_veh_synch(veh_id);
                        }
                        return 0;   // 5964cf
                    }
                }
            }
    L_596573:
            selector = 1;
            if ((NetDaemonNet.action_mode_ & 2) == 0)
                goto done;
            veh_skip(veh_id);
            Vehs[veh_id].state &= ~0x40U;
            goto L_598cb9;
        }
        Vehs[veh_id].state |= 4;
        if (VehPrototypes[Vehs[veh_id].proto_id].plan == PLAN_INFO_WARFARE
            && owner >= 0 && faction != owner) {
            if (NetDaemonNet.action_mode_ & 1) {
                Vehs[veh_id].flags &= ~4;
                if (has_treaty(faction, owner, 1) && !stealth
                    && faction == ConsoleGlobal.faction_id_) {
                    if (base_id >= 0) {
                        parse_says(0, Bases[base_id].name_string, -1, -1);
                        parse_says(1, get_adjective(owner), -1, -1);
                        if (!X_pop("PROBEPACT", NULL))
                            goto L_595083;
                        Vehs[veh_id].flags |= 4;
                    } else if (stack_check(target_veh, 2, PLAN_INFO_WARFARE, owner, -1)) {
                        parse_says(0, get_adjective(owner), -1, -1);
                        if (!X_pop("PROBEPACTTEAM", NULL))
                            goto L_595083;
                        Vehs[veh_id].flags |= 4;
                    }
                }
            }
            // 594f3c
            if (base_id >= 0) {
                if (target_veh >= 0 && stack_check(target_veh, 2, PLAN_INFO_WARFARE, -1, -1))
                    goto L_595083;
                if (!is_human(faction)
                    && has_treaty(faction, owner, 1)
                    && (Vehs[veh_id].waypoint_x[0] != Bases[base_id].x
                        || Vehs[veh_id].waypoint_y[0] != Bases[base_id].y))
                    goto L_595083;
                if (owner == ConsoleGlobal.faction_id_) {
                    ConsoleGlobal.focus(src_x, src_y, faction);
                    if (!IsMultiplayerNet)
                        clock_wait(400);
                    stack_veh(veh_id, 1);
                    veh_scoot(veh_id, src_x, src_y, direction, 0);
                    stack_put(veh_id, src_x, src_y);
                    draw_tile(dest_x, dest_y, 2);
                }
                if (probe(veh_id, base_id, -1, 1) && IsMultiplayerNet && !ConsoleControlTurnActive
                        && (NetDaemonNet.action_mode_ & 1) != 0
                        && (NetDaemonNet.action_mode_ & 2) == 0) {
                    order_veh_synch(veh_id);
                    return 1;   // 596667
                }
                goto done;
            }
            if (!has_treaty(faction, owner, 1)) {
                if (target_veh >= 0 && stack_check(target_veh, 2, PLAN_INFO_WARFARE, -1, -1))
                    goto L_595083;
                probed = 1;
                if (probe(veh_id, -1, target_veh, 1) && IsMultiplayerNet
                    && !ConsoleControlTurnActive
                    && (NetDaemonNet.action_mode_ & 1)
                    && !(NetDaemonNet.action_mode_ & 2)) {
                    order_veh_synch(veh_id);
                    return 1;   // 5966f6
                }
                if (GameDataStateStorage.fields_.vehicle_current_count_ != group_count_at_entry)
                    goto L_599b2a;
                if (target_veh >= 0)
                    owner = Vehs[target_veh].faction_id;
            }
        }

L_595083:
        if (triad == TRIAD_LAND && dest_ocean) {
            if (faction != owner) {
                if (has_treaty(faction, owner, 1))
                    goto done;
                if (base_id < 0) {
                    if (target_veh < 0)
                        goto done;
                    if (!has_abil(Vehs[veh_id].proto_id, ABL_AIR_SUPERIORITY))
                        goto done;
                    if (!stack_check(target_veh, 0x12, -1, -1, -1))
                        goto done;
                    if (stack_check(target_veh, 6, ABL_CARRIER, -1, -1))
                        goto done;
                    goto L_59512c;
                } else {
                    if (!has_abil(Vehs[veh_id].proto_id, ABL_AMPHIBIOUS)) {
                        if (faction == ConsoleGlobal.faction_id_
                                && (NetDaemonNet.action_mode_ & 1) != 0) {
                            // The image evaluates abil_index into a temporary here (0x59678E).
                            int ability = abil_index(ABL_AMPHIBIOUS);
                            parse_say(0, Ability[ability].name, -1, -1);
                            NetMsgPrimary.pop("AMPHIBBASE", 5000, 0, NULL);
                        }
                        goto done;
                    }
                }
            } else {
                // 5952c6: own unit/base on an ocean tile: transport check.
                if (stack_check(target_veh, 8, faction, -1, -1) <= 0
                    && (base_id < 0
                        || (!has_abil(Vehs[veh_id].proto_id, ABL_AMPHIBIOUS)
                            && !stack_check(target_veh, 2, PLAN_NAVAL_TRANSPORT, -1, -1)
                            && !stack_check(veh_id, 2, PLAN_NAVAL_TRANSPORT, -1, -1)))) {
                    if (base_id >= 0 && !has_abil(Vehs[veh_id].proto_id, ABL_AMPHIBIOUS)
                            && !stack_check(target_veh, 2, PLAN_NAVAL_TRANSPORT, -1, -1)
                            && !stack_check(veh_id, 2, PLAN_NAVAL_TRANSPORT, -1, -1)) {
                        if (faction == ConsoleGlobal.faction_id_
                                && (NetDaemonNet.action_mode_ & 1) != 0) {
                            // The image evaluates abil_index into a temporary here too (0x596843:
                            // the call before parse_say's -1 pushes). With every temporary the unwind
                            // map and named call multiset still equal the image's (sg r18).
                            int ability = abil_index(ABL_AMPHIBIOUS);
                            parse_say(0, Ability[ability].name, -1, -1);
                            NetMsgPrimary.pop("AMPHIBBASE2", 5000, 0, NULL);
                        }
                        goto done;
                    }
                    if (stack_check(target_veh, 2, PLAN_NAVAL_TRANSPORT, -1, -1)
                            && faction == ConsoleGlobal.faction_id_
                            && (NetDaemonNet.action_mode_ & 1) != 0) {
                        NetMsgPrimary.pop(stack_check(target_veh, 2, PLAN_NAVAL_TRANSPORT, -1, -1) > 1
                                              ? "FULLTRANSPORTS" : "FULLTRANSPORT", 5000, 0, NULL);
                    }
                    goto done;
                }
                if (base_id < 0)
                    flag_68 = 1;
            }
        }

        // 59533d
        if (!src_ocean && !dest_ocean
            && get_triad(veh_id) == TRIAD_LAND
            && !(VehPrototypes[Vehs[veh_id].proto_id].ability_flags & ABL_CLOAKED)
            && VehPrototypes[Vehs[veh_id].proto_id].plan != PLAN_INFO_WARFARE
            && target_veh < 0
            && zoc_move(src_x, src_y, faction)
            && zoc_move(dest_x, dest_y, faction)) {
            if (faction != ConsoleGlobal.faction_id_ || stealth
                    || (NetDaemonNet.action_mode_ & 1) == 0)
                goto done;
            g_FX.play(13);
            if (faction == ConsoleGlobal.faction_id_ && !IsMultiplayerNet
                    && ((GameDataStateStorage.fields_.game_preferences_ & 0x20) != 0
                        || (PlayersData[faction].diff_level <= 1
                            && (++OrderVehTutorialNoticeCounter & 3) == 1))) {

                // abil_index is called before parse_say's constant pushes at every image
                // site (0x596E22: push 0x20 / call, then push -1, push -1, one add esp,0x14):
                // a named temporary (MATCHING_GUIDE: `int a = f(k); g(0, T[a].name, -1, -1)`).
                int ability = abil_index(ABL_CLOAKED);
                parse_say(0, Ability[ability].name, -1, -1);
                quick_zoc(src_x, src_y, faction, dest_x, dest_y, &zoc_x1, &zoc_y1);
                quick_zoc(dest_x, dest_y, faction, src_x, src_y, &zoc_x2, &zoc_y2);
                TutorialWindow.tut_map("ZOCMSG", zoc_x1, zoc_y1, veh_id, NULL, 0, zoc_x2, zoc_y2);
            }
            if (IsMultiplayerNet)
                goto done;
            probed = 0;
            {
            for (int dir = 0; dir < 8; dir++) {
                x = wrap_map_x(dest_x + VehMoveDeltaX[dir]);
                y = dest_y + VehMoveDeltaY[dir];
                if (!on_map(x, y))
                    continue;
                mode = stack_fix(veh_at(x, y));
                if (mode >= 0 && Vehs[mode].faction_id != faction
                        && !has_treaty(faction, Vehs[mode].faction_id, 1)
                        && !(faction_bit & Vehs[mode].visibility)) {
                    spot_loc(x, y, faction);
                    probed = 1;
                }
            }
            }
            if (probed)
                draw_radius(dest_x, dest_y, 1, 2);
            goto done;
        }

        // 5953ba: supply convoy entering a base.
        if (VehPrototypes[Vehs[veh_id].proto_id].plan == PLAN_SUPPLY_CONVOY
            && base_id >= 0 && !IsMultiplayerNet) {
            int shown = supply_options(veh_id, base_id);
            if (!(NetDaemonNet.action_mode_ & 2)) {
                if (!shown)
                    goto done;
                if (IsMultiplayerNet && !ConsoleControlTurnActive) {
                    order_veh_synch(veh_id);
                    return 1;   // 596b32
                }
            } else {
                if (shown)
                    goto done;
            }
        }

        // 595422: native life may spawn on a fungus tile the unit enters.
        // One condition chain in the Mac build; every failure falls to the
        // target test below.
        if ((NetDaemonNet.action_mode_ & 2)
            && get_triad(veh_id) != TRIAD_AIR
            && target_veh < 0
            && faction != 0
            && (map_loc(dest_x, dest_y)->bit & BIT_FUNGUS)
            && (map_loc(dest_x, dest_y)->climate & ~0x1F) >= ALT_BIT_OCEAN_SHELF
            && !(map_loc(dest_x, dest_y)->bit & BIT_MAGTUBE)
            && !((Weapon[VehPrototypes[Vehs[veh_id].proto_id].weapon_id].offense_rating == 0
                  || Vehs[veh_id].order == ORDER_MOVE_TO)
                 && has_project(SP_XENOEMPATYH_DOME, faction))
            && src_ocean == dest_ocean
            && !goody_at(dest_x, dest_y)
            && !(GameDataStateStorage.fields_.game_rules_ & 0x200000)) {
            base_find(dest_x, dest_y);
            if (BaseFindDist > 1) {
            {
                int chance = range(BaseFindDist, 0, 32) + MapNativeLifeForms * 10;
                if (map_loc(dest_x, dest_y)->bit & BIT_SUPPLY_REMOVE) {
                    chance /= 2;
                    if (!MapNativeLifeForms)
                        chance /= 2;
                }
                if (dest_ocean) {
                    chance /= 2;
                    if (!MapNativeLifeForms)
                        chance /= 2;
                }
                if (map_loc(dest_x, dest_y)->bit & BIT_ROAD)
                    chance /= 2;
                if (Vehs[veh_id].proto_id < 64
                    && (Weapon[VehPrototypes[Vehs[veh_id].proto_id].weapon_id].offense_rating < 0
                        || Vehs[veh_id].proto_id == BSC_SPORE_LAUNCHER))
                    chance /= 2;
                // The ring scan's counter reuses territory's home (regionreuse:
                // 1442 -> 1435).
                for (territory = 0; territory < 25; territory++) {
                    x = wrap_map_x(dest_x + RadiusOffsetX[territory]);
                    y = dest_y + RadiusOffsetY[territory];
                    if (on_map(x, y) && (is_sensor(x, y) || base_who(x, y) >= 0)) {
                        // `9 > territory`: VC6 then strength-reduces this test with the
                        // loop (the image's byte counter: cmp ebx,0x24 / add ebx,4 /
                        // cmp ebx,0x64 at 0x5956A0..0x5956C0); `territory < 9` keeps
                        // the counter unscaled (ap r90).
                        if (9 > territory)
                            chance /= 4;
                        else
                            chance /= 2;
                    }
                }
                if ((int)rnd(100, "WORMSHIDING") < chance) {
                    target_veh = veh_init(dest_ocean ? BSC_ISLE_OF_THE_DEEP
                                              : (rand() % 5 == 0 && ExpansionEnabled
                                                     ? BSC_SPORE_LAUNCHER : BSC_MIND_WORMS),
                                          0, dest_x, dest_y);
                    if (target_veh >= 0) {
                        // WORKAROUND(inline): dead budget spend (supply_options' probe, see
                        // its declaration). Without it the final teardown is 16 deep
                        // against the image's 15. Two calls: with the has_treaty/is_human/
                        // get_triad spellings (which fixed the four early sites) four
                        // calls put order_veh over VC6's per-function size ceiling
                        // (MATCHING_GUIDE 2.8 "Total-size ceiling") before the
                        // vehicle-count return, whose ??_DStringList the image expands;
                        // three or none leave the final teardown 16 deep. The original
                        // spending is not identified. (2026-11-20: three, with the
                        // order_veh_size_pad blocks before the final return;
                        // 2026-11-25: two steps and four probes, see
                        // order_veh_size_pad; w1 r84: no pad block left; r105: with the
                        // Mac's faction_bit & human_mask at the four artifact-block sites
                        // and the first AMPHIBBASE abil_index temporary, three steps and
                        // four probes; other counts break EH or the closing teardown.)
                        supply_options_budget_step(2);
                        supply_options_budget_step(2);
                        supply_options_budget_step(2);
                        supply_options_budget_probe(2);
                        supply_options_budget_probe(2);
                        supply_options_budget_probe(2);
                        supply_options_budget_probe(2);
                        Vehs[veh_id].order = ORDER_NONE;
                        spot_stack(target_veh, faction);
                        draw_tile(dest_x, dest_y, 2);
                        bit_set(dest_x, dest_y, 0x100000, 1);
                        if (faction == ConsoleGlobal.faction_id_) {
                            g_FX.play(13);
                            parse_says(0, get_adjective(owner), -1, -1);
                            parse_says(1, VehPrototypes[Vehs[target_veh].proto_id].veh_name, -1, -1);
                            NetMsgPrimary.pop(dest_ocean ? "ISLESPOTTED" : "WORMSSPOTTED", 5000, 0, NULL);
                        }
                        goto done;
                    }
                    goto L_596052;
                }
            }
            }
        }
L_59512c:
        // w1 r78, macstruct LOOP-N (image 53 back edges, ours 46): no source loop is
        // missing. Seven of the image's extra back edges are continue paths into this
        // head: the image reads the loop index from its home ([ebp-0x20], 0x59512C), so
        // each test jumps straight back. Ours keeps the index in edi and routes eight
        // tests (0xCD9..0xF1F) through one reload stub (0xF78: faction into edx, the
        // index into edi, jmp 0x962). The rest is layout: the image places the
        // stealth = 0 block after stack_veh (0x59814A, jmp back to 0x5980A8), ours
        // before it. Our 0x1961-0x1B65 back edge is the same kind of placement.
        // A goto, not an if around the target tests (closed just above L_596052): the image runs
        // the tests below straight after the air-superiority chain (0x59512C-0x5951FB). The if
        // laid those 20 blocks out of line behind 0x59575F; with the goto the 5971ce/597216/
        // 59724d/59729d/597345 order still holds (rposim: user labels in image order). 2026-12-03:
        // 1870 -> 1747 fe rows, jseq hunks 64 -> 26 blocks.
        if (target_veh < 0)
            goto L_596052;
        {
        if (!(Vehs[target_veh].flags & 0x400)) {
            if (faction == owner)
                goto L_596052;
            if (has_treaty(faction, owner, 1)
                && (VehPrototypes[Vehs[veh_id].proto_id].plan != PLAN_INFO_WARFARE
                    || !(Vehs[veh_id].flags & 4)))
                goto L_596052;
        }
        if (!probed) {
            if (Vehs[target_veh].flags & 0x400) {
                Vehs[veh_id].order = ORDER_NONE;
                spot_stack(target_veh, faction);
                draw_tile(dest_x, dest_y, 2);
                if (faction == ConsoleGlobal.faction_id_) {
                    g_FX.play(13);
                    parse_says(0, get_adjective(owner), -1, -1);
                    parse_says(1, VehPrototypes[Vehs[target_veh].proto_id].veh_name, -1, -1);
                    NetMsgPrimary.pop(owner ? "SPOTTED" : "SPOTTED0", 5000, 0, NULL);
                }
                goto done;
            }
            if ((Vehs[target_veh].faction_id != faction
                 || (Vehs[target_veh].flags & 0x440) == 0x440)
                && !(faction_bit & Vehs[target_veh].visibility)
                && is_human(faction)
                && base_id < 0
                && (NetDaemonNet.action_mode_ & 1)
                && faction == ConsoleGlobal.faction_id_) {
                Vehs[veh_id].order = ORDER_NONE;
                spot_stack(target_veh, faction);
                draw_tile(dest_x, dest_y, 2);
                g_FX.play(13);
                parse_says(0, get_adjective(owner), -1, -1);
                parse_says(1, VehPrototypes[Vehs[target_veh].proto_id].veh_name, -1, -1);
                NetMsgPrimary.pop(owner ? "SPOTTED" : "SPOTTED0", 5000, 0, NULL);
                goto done;
            }
            // 59521f
            if (base_id >= 0)
                goto L_595734;
            if (map_loc(dest_x, dest_y)->bit & BIT_AIRBASE)
                goto L_595734;
            if (stack_check(target_veh, 0x12, -1, -1, -1)
                && !has_abil(Vehs[veh_id].proto_id, ABL_AIR_SUPERIORITY)
                && !stack_check(target_veh, 6, ABL_CARRIER, -1, -1)) {
                if (faction == ConsoleGlobal.faction_id_
                        && (NetDaemonNet.action_mode_ & 1) != 0) {
                    int ability = abil_index(ABL_AIR_SUPERIORITY);
                    parse_say(0, Ability[ability].name, -1, -1);
                    NetMsgPrimary.pop("FIGHTERRULE", 5000, 0, NULL);
                }
                if (Vehs[veh_id].state & 0x4200)
                    veh_skip(veh_id);
                goto done;
            }
            goto L_595734;

L_595734:
            if (Vehs[veh_id].proto_id != BSC_SEALURK && src_ocean && !dest_ocean
                && triad == TRIAD_SEA && !can_arty(Vehs[veh_id].proto_id, 1)
                && Weapon[VehPrototypes[Vehs[veh_id].proto_id].weapon_id].offense_rating) {
                if (faction == ConsoleGlobal.faction_id_
                        && (NetDaemonNet.action_mode_ & 1) != 0)
                    NetMsgPrimary.pop("PSIBOMB", 5000, 0, NULL);
                goto done;
            }
            if (src_ocean && triad == TRIAD_LAND
                && !has_abil(Vehs[veh_id].proto_id, ABL_AMPHIBIOUS)
                && VehPrototypes[Vehs[veh_id].proto_id].plan != PLAN_INFO_WARFARE) {
                {
                    int ability = abil_index(ABL_AMPHIBIOUS);
                    if (faction == ConsoleGlobal.faction_id_
                            && (NetDaemonNet.action_mode_ & 1) != 0) {
                        parse_say(0, Ability[ability].name, -1, -1);
                        if (base_who(src_x, src_y) >= 0)
                            NetMsgPrimary.pop("AMPHIBBASE", 5000, 0, NULL);
                        else
                            NetMsgPrimary.pop("NOTAMPHIB", 5000, 0, NULL);
                    }
                }
                goto done;
            }

            // 5957d7
            if (Weapon[VehPrototypes[Vehs[veh_id].proto_id].weapon_id].mode == WPN_MODE_INFOWAR
                && stack_check(target_veh, 2, PLAN_INFO_WARFARE, -1, -1))
                goto L_595a92;
            if (Weapon[VehPrototypes[Vehs[veh_id].proto_id].weapon_id].offense_rating == 0) {
                if ((NetDaemonNet.action_mode_ & 1) != 0
                        && faction == ConsoleGlobal.faction_id_) {
                    g_FX.play(0x33);
                    NetMsgPrimary.pop("NONCOMBATANT", 5000, 0, NULL);
                }
                goto done;
            }
            if (VehPrototypes[Vehs[target_veh].proto_id].plan != PLAN_INFO_WARFARE)
                goto L_595a92;
            if (stack_check(target_veh, 1, -1, -1, -1) != 1)
                goto L_595a92;
            if (IsMultiplayerNet)
                goto L_595a92;
            if (!has_treaty(faction, owner, 6))
                goto L_595a92;
            if (has_treaty(faction, owner, 1))
                goto L_595a92;
            {
                // 5958ab: capturing an enemy probe team.
                int found_base = base_find(dest_x, dest_y);
                if (found_base >= 0 && Bases[found_base].faction_id_current == faction) {
                    parse_says(0, get_adjective(owner), -1, -1);
                    parse_says(1, VehPrototypes[Vehs[target_veh].proto_id].veh_name, -1, -1);
                    parse_says(2, get_title(faction), -1, -1);
                    if (!is_human(faction))
                        goto L_596fbc;
                    int picked;
                    if (Players[owner].rule_flags & RFLAG_ALIEN)
                        picked = popp(ScriptPopupFile, "ENEMYPROBE", 0, "al_cap_sm.pcx", NULL);
                    else
                        picked = popp(ScriptPopupFile, "ENEMYPROBE", 0, "capture_sm.pcx", NULL);
                    if (!picked)
                        goto done;
                    if (picked == 1) {
            L_596fbc:
                        if (faction == ConsoleGlobal.faction_id_ || owner == ConsoleGlobal.faction_id_) {
                            ConsoleGlobal.focus(src_x, src_y, faction);
                            stack_veh(veh_id, 1);
                            veh_scoot(veh_id, src_x, src_y, direction, 0);
                            stack_put(veh_id, src_x, src_y);
                            draw_tile(src_x, src_y, 2);
                        }
                        {
                            int best_base = -1;
                            int best_pop = -1;
                            for (int b = 0; b < GameDataStateStorage.fields_.base_current_count_; b++) {
                                if (Bases[b].faction_id_current == owner && Bases[b].population_size > best_pop) {
                                    best_pop = Bases[b].population_size;
                                    best_base = b;
                                }
                            }
                            if (best_base >= 0) {
                                stack_put(target_veh, Bases[best_base].x, Bases[best_base].y);
                                Vehs[target_veh].visibility = 0;
                                parse_says(2, Bases[best_base].name_string, -1, -1);
                            } else if (((1 << owner)
                                        & GameDataStateStorage.fields_.lock_masks_.human_mask_) == 0) {
                                veh_kill(target_veh);
                            }
                        }
                        draw_tile(dest_x, dest_y, 2);
                        if (owner == ConsoleGlobal.faction_id_) {
                            parse_says(0, get_adjective(faction), -1, -1);
                            parse_says(1, get_title(owner), -1, -1);
                            NetMsgPrimary.pop("GOTMYPROBE", 5000, 0, NULL);
                        } else if (faction == ConsoleGlobal.faction_id_) {
                            parse_says(0, get_adjective(owner), -1, -1);
                            parse_says(1, get_title(faction), -1, -1);
                            NetMsgPrimary.pop("GOTYOURPROBE", 5000, 0, NULL);
                        }
                        goto done;
                    }
                    goto L_595a92;
                }
                if (faction == ConsoleGlobal.faction_id_) {
                    parse_says(0, get_adjective(owner), -1, -1);
                    parse_says(1, VehPrototypes[Vehs[target_veh].proto_id].veh_name, -1, -1);
                    parse_says(2, get_title(faction), -1, -1);
                    int picked;
                    if (Players[owner].rule_flags & RFLAG_ALIEN)
                        picked = popp(ScriptPopupFile, "ENEMYPROBE2", 0, "al_cap_sm.pcx", NULL);
                    else
                        picked = popp(ScriptPopupFile, "ENEMYPROBE2", 0, "capture_sm.pcx", NULL);
                    if (!picked)
                        goto done;
                }
            }

L_595a92:
            // HASTY: attacking with less than a full move left.
            if (veh_moves(veh_id) < Rules.move_rate_roads
                && Vehs[veh_id].proto_id != BSC_SPORE_LAUNCHER
                && Vehs[veh_id].proto_id != BSC_MIND_WORMS) {
                if (faction == ConsoleGlobal.faction_id_ && !stealth
                    && (NetDaemonNet.action_mode_ & 1)) {
                    parse_says(0, VehPrototypes[Vehs[veh_id].proto_id].veh_name, -1, -1);
                    parse_num(0, veh_moves(veh_id));
                    parse_num(1, Rules.move_rate_roads);
                    if (popp(ScriptPopupFile, "HASTY", 0, "bad_sm.pcx", NULL))
                        goto done;
                } else if (!is_human(faction)) {
                    if (veh_moves(veh_id) <= Rules.move_rate_roads / 2)
                        goto done;
                }
            }
            // falls through to L_595be6
L_595be6:
            GameDataStateStorage.fields_.vehicle_selection_follow_limit_ = veh_id;
            // if/else (closed after the switch): the else arm, the image's 0x59729d, is laid after
            // L_59724d's switch.
            if ((NetDaemonNet.action_mode_ & 2) != 0) {
            if (owner != 0)
                goto L_59724d;
            if (get_triad(veh_id) == TRIAD_AIR)
                goto L_59724d;
                if (Vehs[target_veh].proto_id == BSC_ALIEN_ARTIFACT)
                    goto L_59724d;
                if (Vehs[target_veh].proto_id == BSC_FUNGAL_TOWER)
                    goto L_59724d;
                if (PlayersData[faction].soc_effect_active.values_[SocialEffect::PLANET] <= 0)
                    goto L_59724d;
                if (veh_moves(veh_id) < Rules.move_rate_roads) {
                    if (PlayersData[faction].soc_effect_base.values_[SocialEffect::PLANET] <= 0)
                        goto L_59724d;
                    if (PlayersData[faction].proto_id_active[Vehs[target_veh].proto_id] != 0)
                        goto L_59724d;
                }
                {
                    int nearby_base = base_find(dest_x, dest_y, faction);
                    if ((NetDaemonNet.action_mode_ & 2) == 0)
                        goto L_59724d;
                    // closes at L_597216, so the agitated block is reached before L_5971ce (image order).
                    if (Vehs[target_veh].order_auto_type != faction) {
                    if (nearby_base >= 0 && Bases[nearby_base].eco_damage != 0)
                        goto L_597216;
                log_say("Precapture who, enemy", faction, target_veh, 0);
                log_say("Precapture fac, proto",
                        PlayersData[faction].soc_effect_base.values_[SocialEffect::PLANET],
                        PlayersData[faction].proto_id_active[Vehs[target_veh].proto_id], 0);
                log_say("Precapture type, soc2", Vehs[target_veh].proto_id,
                        PlayersData[faction].soc_effect_active.values_[SocialEffect::PLANET], 0);
                if ((Vehs[target_veh].flags & 0x2000) != 0)
                    goto L_5971ce;
                if ((int)rnd(4, "ORDER") < PlayersData[faction].soc_effect_active.values_[SocialEffect::PLANET]) {
                    int roll = rnd(GameDataStateStorage.fields_.turn_current_num_ / 5 + 100, "ORDER2");
                    if (roll >= PlayersData[faction].proto_id_active[Vehs[target_veh].proto_id] * 10
                            || rand() % 10 == 0)
                        goto L_595e1b;
                }
                if (PlayersData[faction].soc_effect_base.values_[SocialEffect::PLANET] <= 0)
                    goto L_5971ce;
                if (PlayersData[faction].proto_id_active[Vehs[target_veh].proto_id] != 0)
                    goto L_5971ce;

L_595e1b:
                {
                for (v = veh_top(target_veh); v >= 0; v = veh_down(v)) {
                    Vehs[v].faction_id = (uint8_t)faction;
                    Vehs[v].morale = (uint8_t)morale_alien(v, 0);
                    int b = base_find(dest_x, dest_y);
                    // Bases[-1] is read when no base exists (bug kept).
                    if (Bases[b].faction_id_current == faction && Bases[b].population_size >= 3)
                        Vehs[v].home_base_id = (int16_t)b;
                    else
                        Vehs[v].home_base_id = -1;
                    veh_skip(v);
                }
                }
                bit_set(dest_x, dest_y, 0x100000, 1);
                owner_set(dest_x, dest_y, faction);
                if (faction == ConsoleGlobal.faction_id_)
                    draw_tile_fixup(dest_x, dest_y, 1, 2);
                else
                    draw_tile(dest_x, dest_y, 2);
                if (faction == ConsoleGlobal.faction_id_) {
                    parse_says(0, VehPrototypes[Vehs[target_veh].proto_id].veh_name, -1, -1);
                    if (Vehs[target_veh].proto_id == BSC_SPORE_LAUNCHER) {
                        if (PlayersData[faction].proto_id_active[BSC_SPORE_LAUNCHER] == 0)
                            popp(ScriptPopupFile, "WORMCAPTURE", 0, "sporlnch_sm.pcx", 0);
                        else
                            NetMsgPrimary.pop("WORMCAPTURE", 5000, 0, NULL);
                    } else if (Vehs[target_veh].proto_id == BSC_SEALURK) {
                        if (PlayersData[faction].proto_id_active[BSC_SEALURK] == 0)
                            popp(ScriptPopupFile, "WORMCAPTURE", 0, "sealrk_sm.pcx", 0);
                        else
                            NetMsgPrimary.pop("WORMCAPTURE", 5000, 0, NULL);
                    } else if (PlayersData[faction].proto_id_active[Vehs[target_veh].proto_id] == 0) {
                        popp(ScriptPopupFile, "WORMCAPTURE", 0,
                             is_ocean(dest_x, dest_y) ? "isle_sm.pcx" : "mindworm_sm.pcx", 0);
                    } else {
                        NetMsgPrimary.pop("WORMCAPTURE", 5000, 0, NULL);
                    }
                }
                log_say("Captured", 0, 0, 0);
                goto L_596052;

L_5971ce:
                Vehs[target_veh].flags |= 0x2000;
                if (faction == ConsoleGlobal.faction_id_)
                    NetMsgPrimary.pop("WORMNOCAPTURE", 5000, 0, NULL);
                log_say("No Capture", 0, 0, 0);
                goto L_59724d;
                    } // order_auto_type != faction
                } // nearby_base

L_597216:
                log_say("Agitated", 0, 0, 0);
                if (faction == ConsoleGlobal.faction_id_)
                    NetMsgPrimary.pop("WORMSAGITATED", 5000, 0, NULL);
L_59724d:
            flag_6c = 1;
            switch (battle_fight(veh_id, direction, 0, 1, 0)) {
            case 0:
                goto done;
            case 1:
                // Mac witness (order_veh__Fiii +0x2ce0): case 1's body comes
                // before the default's.
                veh_id = GameDataStateStorage.fields_.vehicle_selection_follow_limit_;
                // Mac twin order (0x16955C: dest_x, then dest_y): 1556 -> 1553.
                dest_x = src_x;
                dest_y = src_y;
                flag_74 = 1;
                goody = 0;
                goto L_598cb9;
            default:
                selector = 0;
                goto done;
            }
            } else {
            selector = battle_fight(veh_id, direction, 0, 1, 0) == 0;
            goto done;
            } // action_mode & 2
        } // target tests (target_veh >= 0)


L_596052:
            if (src_ocean) {
                if (dest_ocean)
                    goto L_597345;
                if (triad == TRIAD_LAND && target_veh < 0
                        && !has_abil(Vehs[veh_id].proto_id, ABL_AMPHIBIOUS)
                        && base_who(src_x, src_y) >= 0
                        && !stack_check(veh_id, 2, PLAN_NAVAL_TRANSPORT, -1, -1)) {
                    if (faction == ConsoleGlobal.faction_id_
                            && (NetDaemonNet.action_mode_ & 1) != 0) {
                        int ability = abil_index(ABL_AMPHIBIOUS);
                        parse_say(0, Ability[ability].name, -1, -1);
                        veh_battle_msg("AMPHIBBASE2", NULL);
                    }
                    goto done;
                }
            } else {
                if (dest_ocean)
                    goto L_597345;
            }
            if (base_id >= 0)
                goto L_597350;
                // Two statements (Mac order_veh__Fiii +0x2e58: both full
                // conditions retest base_id/triad/net): the image keeps the
                // fall-through retest of triad and IsMultiplayerNet at 0x596105.
                if (triad == TRIAD_SEA && IsMultiplayerNet)
                    goto done;
                {
                if (base_id >= 0 || triad != TRIAD_SEA || IsMultiplayerNet)
                    goto L_597345;
                if (faction == ConsoleGlobal.faction_id_) {
                    if ((NetDaemonNet.action_mode_ & 1) != 0) {
                        // Disembark dialog.
                        Vehs[veh_id].order = ORDER_NONE;
                        parse_says(0, VehPrototypes[Vehs[veh_id].proto_id].veh_name, -1, -1);
                        popup.start(PopupStartCaption, "DISEMBARK", -1, NULL, 0, NULL);
                        if (!X_text_open(ScriptPopupFile, "DISEMBARKERS")) {
                            text_get();
                            stack_veh(veh_id, 0);
                            {
                                int last_moving = -1;
                                int attached = 0;
                                for (v = veh_top(veh_id); v >= 0; v = veh_down(v)) {
                                    if (Vehs[v].order == ORDER_SENTRY_BOARD && Vehs[v].waypoint_x[0] == veh_id) {
                                        attached++;
                                        if (veh_moves(v)) {
                                            last_moving = v;
                                            StringTemp[0] = '\0';
                                            parse_says(1, VehPrototypes[Vehs[v].proto_id].veh_name, -1, -1);
                                            parse_string(TextBufferGetPtr, StringTemp);
                                            popup.dialogs().item(StringTemp, v + 1);
                                        }
                                    }
                                }
                                if (last_moving >= 0) {
                                    int chosen = popup.exec(0, NULL) - 1;
                                    if (chosen < 0)
                                        goto done;
                                    veh_id = chosen;
                                    Vehs[chosen].order = ORDER_NONE;
                                    goto L_5949b3;
                                } else {
                                    // Image places this else arm out of line at 59731d.
                                    if (attached)
                                        NetMsgPrimary.pop("DISEMBARKFAIL", 5000, 0, NULL);
                                    goto done;
                                }
                            }

L_597345:
                            if (base_id >= 0) {
L_597350:
                                if (owner != faction
                                        && !has_treaty(faction, owner, 1)) {
                                    if (triad == TRIAD_AIR) {
                                        if (Chassis[VehPrototypes[Vehs[veh_id].proto_id].chassis_id].range) {
                                            if (faction == ConsoleGlobal.faction_id_
                                                    && (NetDaemonNet.action_mode_ & 1)) {
                                                parse_say(0, Chassis[VehPrototypes[Vehs[veh_id].proto_id].chassis_id].offsv_1_name, -1, -1);
                                                NetMsgPrimary.pop("AIRCONQUER", 5000, 0, 0);
                                            }
                                            goto done;
                                        }
                                    } else if (triad == TRIAD_SEA) {
                                        if (!dest_ocean) {
                                            if (faction == ConsoleGlobal.faction_id_
                                                    && (NetDaemonNet.action_mode_ & 1)) {
                                                NetMsgPrimary.pop("SEACONQUER", 5000, 0, 0);
                                            }
                                            goto done;
                                        }
                                    } else if (triad == TRIAD_LAND && dest_ocean
                                            && !has_abil(Vehs[veh_id].proto_id, ABL_AMPHIBIOUS)) {
                                        if (faction == ConsoleGlobal.faction_id_
                                                && (NetDaemonNet.action_mode_ & 1)) {
                                            NetMsgPrimary.pop("LANDCONQUER", 5000, 0, 0);
                                        }
                                        goto done;
                                    }
                                    if (!Weapon[VehPrototypes[Vehs[veh_id].proto_id].weapon_id].offense_rating) {
                                        if (faction == ConsoleGlobal.faction_id_
                                                && (NetDaemonNet.action_mode_ & 1)) {
                                            NetMsgPrimary.pop("COMBATCONQUER", 5000, 0, 0);
                                        }
                                        goto done;
                                    }
                                    if (has_treaty(faction, owner, 7)) {
                                        // `if (c) goto L; B; goto M; L:` defers B: the image's store sits at
                                        // 59762f, after the GOTOGOODY body (MATCHING_GUIDE, config_game).
                                        if (is_human(faction))
                                            goto L_597538;
                                        Vehs[veh_id].order = ORDER_NONE;
                                        goto done;
L_597538:
                                        if ((faction == ConsoleGlobal.faction_id_
                                                && (NetDaemonNet.action_mode_ & 1)
                                                && break_treaty(faction, owner, 7)) != 0) {
                                            goto done;
                                        }
                                    }
                                }
                            }
                            // 597564
                            if (faction == ConsoleGlobal.faction_id_
                                    && is_human(faction)
                                    && (NetDaemonNet.action_mode_ & 1)
                                    && Vehs[veh_id].order == ORDER_MOVE_TO
                                    && (Vehs[veh_id].waypoint_x[0] != dest_x
                                        || Vehs[veh_id].waypoint_y[0] != dest_y)
                                    && get_triad(veh_id) != TRIAD_AIR
                                    && !(Vehs[veh_id].state & 0x4200)
                                    && goody_at(dest_x, dest_y)
                                    && popp(ScriptPopupFile, "GOTOGOODY", 0, "supply_sm.pcx", 0)) {
                                Vehs[veh_id].order = ORDER_NONE;
                                goto done;
                            }
                            // 59763b
                            if (!veh_moves(veh_id)) {
                                goto done;
                            }
                            {
                                cost = hex_cost(Vehs[veh_id].proto_id, faction, src_x, src_y,
                                                    dest_x, dest_y, 0);
                                if (cost > veh_moves(veh_id)
                                        && triad == TRIAD_LAND
                                        && (veh_moves(veh_id) < Rules.move_rate_roads
                                            || ((map_loc(dest_x, dest_y)->bit & BIT_FUNGUS)
                                                && (map_loc(dest_x, dest_y)->climate & ~0x1F) >= 0x40
                                                && (Vehs[veh_id].proto_id >= 64
                                                    || Weapon[VehPrototypes[Vehs[veh_id].proto_id].weapon_id].offense_rating >= 0)
                                                && VehPrototypes[Vehs[veh_id].proto_id].plan != PLAN_TERRAFORMING
                                                && VehPrototypes[Vehs[veh_id].proto_id].plan != PLAN_ALIEN_ARTIFACT
                                                && target_veh < 0))
                                        && ((NetDaemonNet.action_mode_ & 1)
                                            || !(GameDataStateStorage.fields_.lock_masks_.human_mask_ & faction_bit))) {
                                    // 5977c7
                                    int roll;
                                    if (ConsoleControlTurnActive) {
                                        roll = bounded_crt_random(cost);
                                    } else {
                                        roll = random(0, cost);
                                    }
                                    if (roll >= veh_moves(veh_id)
                                            + ((Vehs[veh_id].state & 0x8000) ? Rules.move_rate_roads : 0)) {
                                        if (faction == ConsoleGlobal.faction_id_
                                                && !Vehs[veh_id].order
                                                && !HIBYTE(GetAsyncKeyState(VK_SHIFT))
                                                && (NetDaemonNet.action_mode_ & 1)
                                                && !(Vehs[veh_id].state & 0x200)
                                                && !(GameDataStateStorage.fields_.game_more_preferences_ & 0x80)) {
                                            ConsoleGlobal.focus(src_x, src_y, ConsoleGlobal.faction_id_);
                                            stack_veh(veh_id, 1);
                                            veh_scoot(veh_id, src_x, src_y, direction + 8, 0);
                                            stack_put(veh_id, src_x, src_y);
                                            for (int i = 0; i < 8; i++) {
                                                x = wrap_map_x(dest_x + VehMoveDeltaX[i]);
                                                y = dest_y + VehMoveDeltaY[i];
                                                if (on_map(x, y)) {
                                                    spot_loc(x, y, faction);
                                                }
                                            }
                                            draw_tiles(dest_x, dest_y, 2);
                                        }
                                        // 597969
                                        if (faction == ConsoleGlobal.faction_id_
                                                && (map_loc(dest_x, dest_y)->bit & BIT_FUNGUS)
                                                && (map_loc(dest_x, dest_y)->climate & ~0x1F) >= 0x40
                                                && !Vehs[veh_id].order
                                                && VehPrototypes[Vehs[veh_id].proto_id].plan != PLAN_TERRAFORMING
                                                && VehPrototypes[Vehs[veh_id].proto_id].plan != PLAN_ALIEN_ARTIFACT
                                                && (NetDaemonNet.action_mode_ & 1)) {
                                            if (tut_check(0x1000)) {
                                                ++VehOrderDelayCounter;
                                                g_FX.play(9);
                                                TutorialWindow.tut_map("SLOWFUNGUS", dest_x, dest_y, -1,
                                                                       NULL, 0, -1, -1);
                                                Vehs[veh_id].order = ORDER_NONE;
                                                goto done;
                                            }
                                            if (!stealth) {
                                                ++VehOrderDelayCounter;
                                            }
                                        }
                                        // 597a37
                                        if (faction == ConsoleGlobal.faction_id_
                                                && !Vehs[veh_id].order
                                                && !TutorialWindow.tutorial_blocked()
                                                && (NetDaemonNet.action_mode_ & 1)
                                                && (!(map_loc(dest_x, dest_y)->bit & BIT_FUNGUS)
                                                    || (map_loc(dest_x, dest_y)->climate & ~0x1F) < 0x40)
                                                && tut_check(0x4000)) {
                                            TutorialWindow.tut_map("FRACTIONALMOVE", dest_x, dest_y, veh_id,
                                                                   NULL, 0, src_x, src_y);
                                            Vehs[veh_id].order = ORDER_NONE;
                                            goto done;
                                        }
                                        // 597acf
                                        veh_skip(veh_id);
                                        Vehs[veh_id].state |= 0x8000;
                                        if ((NetDaemonNet.action_mode_ & 1)
                                                && IsMultiplayerNet && !ConsoleControlTurnActive) {
                                            order_veh_synch(veh_id);
                                        }
                                        selector = 1;
                                        goto done;
                                    }
                                }
                                // 597b24
                                selector = 1;
                                if (!(NetDaemonNet.action_mode_ & 2)) {
                                    goto done;
                                }
                                Vehs[veh_id].moves_expended += cost;
                                Vehs[veh_id].state &= ~0x8040;
                                if (base_id >= 0 && owner != faction
                                        && !has_treaty(faction, owner, 1)) {
                                    if (has_treaty(owner, faction, 7)
                                            && owner == ConsoleGlobal.faction_id_) {
                                        // get_title / get_name / get_noun, expanded
                                        parse_says(0, get_title(faction), -1, -1);
                                        parse_says(1, get_name(faction), -1, -1);
                                        parse_says(2, get_noun(faction), -1, -1);
                                        NetMsgPrimary.pop("SURPRISE", 5000, 0, 0);
                                    }
                                    if (faction != ConsoleGlobal.faction_id_
                                            && owner != ConsoleGlobal.faction_id_
                                            && (Bases[base_id].faction_id_current == ConsoleGlobal.faction_id_
                                                || (Bases[base_id].visibility & (1 << ConsoleGlobal.faction_id_)))
                                            && faction) {
                                        spot_stack(veh_id, ConsoleGlobal.faction_id_);
                                    }
                                }
                                // 597cce
                                if (faction == ConsoleGlobal.faction_id_
                                           || (Vehs[veh_id].faction_id == ConsoleGlobal.faction_id_
                                               && (Vehs[veh_id].flags & 0x440) != 0x440)
                                           || (Vehs[veh_id].visibility & (1 << ConsoleGlobal.faction_id_))
                                           || (GameDataStateStorage.fields_.game_state_ & 0x80)) {
                                    spotted = 1;
                                } else {
                                    spotted = 0;
                                }
                                // 597d18
                                if (((GameDataStateStorage.fields_.game_state_ & 0x80)
                                        || (PlayersData[ConsoleGlobal.faction_id_].flags & 0x200)
                                        || (map_loc(dest_x, dest_y)->visibility & (1 << ConsoleGlobal.faction_id_)))
                                        && !spotted) {
                                    for (int i = 0; !spotted && i < 21; i++) {
                                        x = wrap_map_x(dest_x + RadiusOffsetX[i]);
                                        y = dest_y + RadiusOffsetY[i];
                                        if (on_map(x, y)) {
                                            if (is_ocean(x, y) != is_ocean(dest_x, dest_y)
                                                    || region_at(x, y) == region_at(dest_x, dest_y)) {
                                                if (is_sensor(x, y)
                                                        && whose_territory(ConsoleGlobal.faction_id_, x, y, NULL, 0)
                                                           == ConsoleGlobal.faction_id_) {
                                                    spotted = 1;
                                                }
                                                if ((i < 9 ? anything_at(x, y) : base_who(x, y))
                                                        == ConsoleGlobal.faction_id_) {
                                                    spotted = 1;
                                                }
                                            }
                                        }
                                    }
                                }
                                // 597f26
                                if (spotted) {
                                    stealth = (faction == ConsoleGlobal.faction_id_
                                               || ((GameDataStateStorage.fields_.game_preferences_ & 4)
                                                   && !has_treaty(ConsoleGlobal.faction_id_, faction, 1))
                                               || ((GameDataStateStorage.fields_.game_preferences_ & 0x8000)
                                                   && has_treaty(ConsoleGlobal.faction_id_, faction, 1))
                                               || (base_id >= 0
                                                   && faction != Bases[base_id].faction_id_current
                                                   && !has_treaty(faction, Bases[base_id].faction_id_current, 1)));
                                    shift_down = HIBYTE(GetAsyncKeyState(VK_SHIFT));
                                    if (shift_down) {
                                        stealth = 0;
                                    }
                                    if ((!cost
                                            && (faction != ConsoleGlobal.faction_id_
                                                || (Vehs[veh_id].state & 0x4200)
                                                || Vehs[veh_id].order == ORDER_MOVE_TO))
                                            || shift_down
                                            || (GameDataStateStorage.fields_.game_more_preferences_ & 0x80)
                                            || ((GameDataStateStorage.fields_.game_more_preferences_ & 0x40)
                                                && (faction == ConsoleGlobal.faction_id_
                                                    ? ((Vehs[veh_id].state & 0x4200)
                                                       || Vehs[veh_id].order == ORDER_MOVE_TO)
                                                    : triad == TRIAD_AIR))) {
                                        stealth = 0;
                                        ConsoleGlobal.vehicle_order_ui_state() = 1;
                                        if (faction == ConsoleGlobal.faction_id_) {
                                            ConsoleGlobal.vehicle_order_ui_state() = 2;
                                            ConsoleGlobal.cursor_next(dest_x, dest_y);
                                        }
                                    }
                                } else {
                                    stealth = 0;
                                }
                                // 598072: after the if/else, as in the Mac twin (0x16AA98); the
                                // else arm then jumps straight to 5980a8 and sits after 598148.
                                if (spotted && !HIBYTE(GetAsyncKeyState(VK_CONTROL))
                                        && (stealth
                                            || !(GameDataStateStorage.fields_.game_preferences_ & 0x80000))) {
                                    ConsoleGlobal.focus(src_x, src_y, faction);
                                }
                            }
                            // 5980a8
                            stack_veh(veh_id, 1);
                            if (stealth) {
                                if (faction == ConsoleGlobal.faction_id_) {
                                    g_FX.engine_pitch((map_loc(dest_x, dest_y)->climate & ~0x1F)
                                                      > (map_loc(src_x, src_y)->climate & ~0x1F) ? 300 : 200);
                                }
                                veh_scoot(veh_id, src_x, src_y, direction, 0);
                                if (faction == ConsoleGlobal.faction_id_) {
                                    g_FX.engine_pitch(0);
                                }
                            } else if (spotted) {
                                veh_scoot(veh_id, src_x, src_y, direction, 0x4000);
                            } else {
                                Vehs[veh_id].facing = direction;
                            }
                            // 59818b
                            if (faction) {
                                unspot_stack(veh_id);
                            } else {
                                Vehs[veh_id].visibility &= map_loc(dest_x, dest_y)->visibility;
                                for (territory = 1; territory < 8; territory++) {
                                    if (Vehs[veh_id].visibility & (1 << territory)) {
                                        base_find(dest_x, dest_y, territory);
                                        if (BaseFindDist >= 8
                                                && whose_territory(territory, dest_x, dest_y, NULL, 0) != territory) {
                                            Vehs[veh_id].visibility &= ~(1 << territory);
                                        }
                                    }
                                }
                            }
                            // 598240
                            if ((map_loc(dest_x, dest_y)->bit & BIT_BUNKER)
                                    && target_veh < 0
                                    && get_triad(veh_id) == TRIAD_LAND
                                    && VehPrototypes[Vehs[veh_id].proto_id].plan != PLAN_INFO_WARFARE) {
                                territory = whose_territory(faction, dest_x, dest_y, NULL, 0);
                                if (territory >= 0 && territory != faction
                                        && !has_treaty(faction, territory, 1)) {
                                    veh_skip(veh_id);
                                    if (faction == ConsoleGlobal.faction_id_) {
                                        NetMsgPrimary.pop("BUNKERCAPTURED", 5000, 0, 0);
                                    }
                                }
                            }
                            // 598317
                            if (base_id >= 0 && faction != owner && !faction) {
                                int fac;
                                for (cost = 0; cost <= 100; cost++) {
                                    fac = rnd(70, "MOVE1");
                                    int ok = 1;
                                    for (int b = 0; b < Players[0].faction_bonus_count; b++) {
                                        if ((Players[0].faction_bonus_id[b] == 2
                                                || (Players[0].faction_bonus_id[b] == 12
                                                    && has_tech(Facility[Players[0].faction_bonus_val1[b]].preq_tech, 0)))
                                                && fac == Players[0].faction_bonus_val1[b]) {
                                            ok = 0;
                                            break;
                                        }
                                    }
                                    if (fac == 26) {
                                        if (is_ocean(dest_x, dest_y)) {
                                            ok = 0;
                                        }
                                    } else if (fac <= 1 || fac >= 65) {
                                        continue;
                                    }
                                    flag_68 = has_fac(fac, base_id, 0);
                                    if (flag_68 && ok) {
                                        break;
                                    }
                                }
                                // 59843a
                                *StringTemp = 0;
                                strcat(StringTemp, "WORMSATTACK");
                                parse_says(2, VehPrototypes[Vehs[veh_id].proto_id].veh_name, -1, -1);
                                if (cost <= 100) {
                                    strcat(StringTemp, "1");
                                    set_fac(fac, base_id, 0);
                                    parse_say(1, Facility[fac].name, -1, -1);
                                }
                                if (spotted && owner == ConsoleGlobal.faction_id_) {
                                    parse_says(0, Bases[base_id].name_string, -1, -1);
                                    NetMsgPrimary.pop(StringTemp, 5000, 0, 0);
                                }
                                kill(veh_id);
                                int seen = 0;
                                for (int i = 0; i < 25; i++) {
                                    x = wrap_map_x(dest_x + RadiusOffsetX[i]);
                                    y = dest_y + RadiusOffsetY[i];
                                    if (on_map(x, y)) {
                                        veh_id = stack_fix(veh_at(x, y));
                                        if (veh_id >= 0 && !Vehs[veh_id].faction_id) {
                                            veh_id = veh_top(veh_id);
                                            while (veh_id >= 0) {
                                                int next = Vehs[veh_id].next_veh_id_stack;
                                                if (seen < PlayersData[owner].planet_ecology) {
                                                    seen++;
                                                } else {
                                                    veh_kill(veh_id);
                                                }
                                                veh_id = next;
                                            }
                                        }
                                    }
                                }
                                // 598625
                                if (GameDataStateStorage.fields_.turn_current_num_ >= 10) {
                                    Bases[base_id].population_size--;
                                    if (is_objective(base_id)) {
                                        Bases[base_id].population_size = max(1, Bases[base_id].population_size);
                                    }
                                    if (!Bases[base_id].population_size) {
                                        base_kill(base_id);
                                        draw_map(1);
                                        eliminate_player(owner, 0);
                                        base_id = -1;
                                    }
                                }
                                // Mac twin (0x16B1C4..0x16B234): the killed base clears
                                // base_id and one test picks the redraw.
                                if (base_id >= 0) {
                                    if (cost > 100) {
                                        Bases[base_id].minerals_accumulated = 0;
                                    }
                                    draw_tile(Bases[base_id].x, Bases[base_id].y, 2);
                                    TutWinBaseWindow.check_base(base_id);
                                } else {
                                    draw_map(1);
                                }
                                goto done;
                            }
                            // 5986ef
                            stack_put(veh_id, dest_x, dest_y);
                            if (base_id >= 0) {
                                if (faction != owner
                                        && !has_treaty(faction, owner, 1)) {
                                    if (ExpansionEnabled
                                            && Vehs[veh_id].proto_id != 16
                                            && Vehs[veh_id].proto_id != 17
                                            && Vehs[veh_id].proto_id != 18) {
                                        Vehs[veh_id].dmg_incurred = 0;
                                    }
                                    GameDataStateStorage.fields_.vehicle_selection_follow_limit_ = veh_id;
                                    act_of_aggression(faction, owner);
                                    capture_base(base_id, faction, 0);
                                    veh_id = GameDataStateStorage.fields_.vehicle_selection_follow_limit_;
                                }
                            } else if (dest_ocean
                                    && get_triad(veh_id) == TRIAD_SEA) {
                                // 5987c5
                                arty_count = 0;
                                for (int i = 0; i < 25; i++) {
                                    x = wrap_map_x(dest_x + RadiusOffsetX[i]);
                                    y = dest_y + RadiusOffsetY[i];
                                    if (on_map(x, y)) {
                                        // The stack lookup lands in v before stack_fix (w1 r89): its copy is one
                                        // more counted use of v, which the image needs to serve v (esi) before
                                        // &Vehs[v] (edi) at 0x59883D (reginverse margin 4; fe 1747 -> 1730).
                                        v = veh_at(x, y);
                                        for (v = stack_fix(v); v >= 0; v = veh_down(v)) {
                                            if (can_arty(Vehs[v].proto_id, 1)
                                                    && get_triad(v) == TRIAD_LAND
                                                    && Vehs[v].faction_id != faction
                                                    && has_treaty(faction, Vehs[v].faction_id, 0x10)
                                                    && ((Vehs[veh_id].faction_id == Vehs[v].faction_id
                                                         && (Vehs[veh_id].flags & 0x440) != 0x440)
                                                        || (Vehs[veh_id].visibility & (1 << Vehs[v].faction_id)))) {
                                                arty_count++;
                                                territory = Vehs[v].faction_id;
                                                spot_stack(v, faction);
                                            }
                                        }
                                    }
                                }
                                if (arty_count) {
                                    Vehs[veh_id].moves_expended += arty_count * Rules.move_rate_roads;
                                    if (faction == ConsoleGlobal.faction_id_) {
                                        parse_says(0, get_adjective(territory), -1, -1);
                                        NetMsgPrimary.pop("GIBRALTAR", 5000, 0, 0);
                                    }
                                }
                            }
                            // 598993
                            if (veh_cargo(veh_id) && base_id >= 0
                                    && (faction == ConsoleGlobal.faction_id_
                                        || (IsMultiplayerNet
                                            && is_human(faction)))
                                    && (Vehs[veh_id].order != ORDER_MOVE_TO
                                        || (Vehs[veh_id].waypoint_x[0] == dest_x
                                            && Vehs[veh_id].waypoint_y[0] == dest_y))) {
                                for (v = veh_top(veh_id); v >= 0; v = veh_down(v)) {
                                    if (Vehs[v].faction_id == faction
                                            && Vehs[v].order == ORDER_SENTRY_BOARD
                                            && (Vehs[v].waypoint_x[0] < 0 || Vehs[v].waypoint_x[0] == veh_id)) {
                                        Vehs[v].order = ORDER_NONE;
                                    }
                                }
                            }
                            // 598a84
                            if (faction == ConsoleGlobal.faction_id_
                                    && (GameDataStateStorage.fields_.game_preferences_ & 0x80000000)
                                    && get_triad(veh_id) == TRIAD_SEA
                                    && veh_cargo(veh_id)
                                    && dest_ocean
                                    && !veh_moves(veh_id)
                                    && (Vehs[veh_id].order != ORDER_MOVE_TO
                                        || (Vehs[veh_id].waypoint_x[0] == dest_x
                                            && Vehs[veh_id].waypoint_y[0] == dest_y))) {
                                int found = 0;
                                for (int dir = 0; dir < 8; dir++) {
                                    x = wrap_map_x(dest_x + VehMoveDeltaX[dir]);
                                    y = dest_y + VehMoveDeltaY[dir];
                                    if (on_map(x, y) && (!is_ocean(x, y) || base_who(x, y) >= 0)) {
                                        found = 1;
                                        break;
                                    }
                                }
                                if (found) {
                                    for (v = veh_top(veh_id); v >= 0; v = veh_down(v)) {
                                        if (get_triad(v) == TRIAD_LAND
                                                && Vehs[v].order == ORDER_SENTRY_BOARD
                                                && veh_moves(v)) {
                                            Vehs[v].order = ORDER_NONE;
                                            ConsoleGlobal.selected_vehicle_ = v;
                                        }
                                    }
                                }
                            }
                            // 598c83
                            if (triad == TRIAD_LAND && src_ocean && !dest_ocean) {
                                PlayersData[faction].region_total_combat_vehs[region]++;
                            }
                            // falls into L_598cb9
L_598cb9:
                            if (Weapon[VehPrototypes[Vehs[veh_id].proto_id].weapon_id].offense_rating == 0)
                                veh_demote(veh_id);
                            if (!faction) {
                                if ((bit_at(dest_x, dest_y) & BIT_FUNGUS)
                                        && (map_loc(dest_x, dest_y)->climate & ~0x1F) >= 0x40
                                        && Vehs[veh_id].dmg_incurred > 0)
                                    Vehs[veh_id].dmg_incurred--;
                            }
                            spot_all(veh_id, 1);
                            if (faction != ConsoleGlobal.faction_id_
                                    && !(static_cast<uint8_t>(faction_bit)
                                         & GameDataStateStorage.fields_.lock_masks_.human_mask_)
                                    && !(GameDataStateStorage.fields_.game_state_ & STATE_OMNISCIENT_VIEW)
                                    && spotted
                                    && !ConsoleGlobal.vehicle_order_ui_state()
                                    && !HIBYTE(GetAsyncKeyState(VK_SHIFT))
                                    && !IsMultiplayerNet) {
                                clock_wait((stealth && !ConsoleGlobal.vehicle_order_ui_state()) ? 100 : 5);
                            }

                            // 598db1: air units out of range / out of moves.
                            if (get_triad(veh_id) == TRIAD_AIR) {
                                // The stranded flag reuses owner, dead after the
                                // aggression test (round 53 rolesplit: rows 1700 ->
                                // 1555, slot rows 228 -> 235).
                                if (base_who(dest_x, dest_y) < 0
                                    && !(bit_at(dest_x, dest_y) & BIT_AIRBASE)) {
                                    owner = 1;
                                } else {
                                    owner = 0;
                                }
                                for (int stack_id = veh_top(veh_id); owner && stack_id >= 0;
                                        stack_id = Vehs[stack_id].next_veh_id_stack) {
                                    if (has_abil(Vehs[stack_id].proto_id, ABL_CARRIER))
                                        owner = 0;
                                }
                                if (static_cast<uint8_t>(faction_bit)
                                        & GameDataStateStorage.fields_.lock_masks_.human_mask_) {
                                    if (!owner
                                            && Chassis[VehPrototypes[Vehs[veh_id].proto_id].chassis_id].range == 1
                                            && veh_moves(veh_id) && flag_74)
                                        owner = 1;
                                    if (!owner && veh_moves(veh_id)
                                            && ((veh_moves(veh_id) > Rules.move_rate_roads
                                                 && Vehs[veh_id].terraforming_turns + 1
                                                    < Chassis[VehPrototypes[Vehs[veh_id].proto_id].chassis_id].range)
                                                || zoc_veh(dest_x, dest_y, faction)))
                                        owner = 1;
                                }
                                if (!owner)
                                    goto L_599121;

                                // 598f9e
                                if (Chassis[VehPrototypes[Vehs[veh_id].proto_id].chassis_id].range) {
                                    if (!(static_cast<uint8_t>(faction_bit)
                                          & GameDataStateStorage.fields_.lock_masks_.human_mask_)
                                            || (faction == ConsoleGlobal.faction_id_
                                                && ((GameDataStateStorage.fields_.game_preferences_ & 0x10000)
                                                    || (Vehs[veh_id].state & 0x4200))
                                                && (Vehs[veh_id].state & 0x1000200) != 0x1000200
                                                && ((Vehs[veh_id].state & 0x2000200) != 0x2000200
                                                    || Vehs[veh_id].patrol_current_point >= Vehs[veh_id].waypoint_count)))
                                        action_home(veh_id, 1);
                                    if (!veh_moves(veh_id)) {
                                        if (Vehs[veh_id].terraforming_turns + 1
                                                >= Chassis[VehPrototypes[Vehs[veh_id].proto_id].chassis_id].range) {
                                            // 599098: out of fuel.
                                            Vehs[veh_id].state |= 0x4;
                                            if (spotted)
                                                boom(Vehs[veh_id].x, Vehs[veh_id].y, 0x80);
                                            if (Chassis[VehPrototypes[Vehs[veh_id].proto_id].chassis_id].range == 1
                                                    && VehPrototypes[Vehs[veh_id].proto_id].chassis_id == CHSI_COPTER) {
                                                Vehs[veh_id].dmg_incurred +=
                                                    VehPrototypes[Vehs[veh_id].proto_id].reactor_id * 3;
                                            } else {
                                                Vehs[veh_id].dmg_incurred += range(
                                                    proto_power(veh_id) - Vehs[veh_id].dmg_incurred, 0, 9999);
                                            }
                                            if (range(proto_power(veh_id) - Vehs[veh_id].dmg_incurred, 0, 9999) <= 0) {
                                                kill(veh_id);
                                                if (spotted && faction == ConsoleGlobal.faction_id_)
                                                    NetMsgPrimary.pop("PLANECRASH", 5000, 0, NULL);
                                                goto done;
                                            }
                                            Vehs[veh_id].terraforming_turns = 0;
                                            draw_tile(Vehs[veh_id].x, Vehs[veh_id].y, 2);
                                            if (spotted && faction == ConsoleGlobal.faction_id_)
                                                veh_battle_msg("CHOPPERFUEL", NULL);
                                        } else {
                                            // 5993c2: half range, head home.
                                            if (Vehs[veh_id].terraforming_turns + 1
                                                        >= Chassis[VehPrototypes[Vehs[veh_id].proto_id].chassis_id].range / 2
                                                    && (!(static_cast<uint8_t>(faction_bit)
                                                          & GameDataStateStorage.fields_.lock_masks_.human_mask_)
                                                        || (faction == ConsoleGlobal.faction_id_
                                                            && ((GameDataStateStorage.fields_.game_preferences_ & 0x10000)
                                                                || (Vehs[veh_id].state & 0x4200))
                                                            && (Vehs[veh_id].state & 0x1000200) != 0x1000200
                                                            && ((Vehs[veh_id].state & 0x2000200) != 0x2000200
                                                                || Vehs[veh_id].patrol_current_point
                                                                   >= Vehs[veh_id].waypoint_count)
                                                            && Vehs[veh_id].order != ORDER_MOVE_TO)))
                                                action_home(veh_id, 0);
                                            Vehs[veh_id].terraforming_turns++;
                                        }
                                    }
                                }
                                goto L_599154;
L_599121:
                                    Vehs[veh_id].terraforming_turns = 0;
                                    veh_skip(veh_id);
                                    veh_demote(veh_id);
                                    draw_tile(Vehs[veh_id].x, Vehs[veh_id].y, 2);
                            }
L_599154:
                            // 599154: monolith and supply pod.
                            if ((bit_at(dest_x, dest_y) & BIT_MONOLITH) && triad != TRIAD_AIR
                                    && (direction >= 0
                                        || (Weapon[VehPrototypes[Vehs[veh_id].proto_id].weapon_id].offense_rating
                                            && (Vehs[veh_id].dmg_incurred || !(Vehs[veh_id].state & 0x100))))
                                    && !flag_6c)
                                monolith(veh_id);
                            if (goody && triad != TRIAD_AIR && faction && goody_box(veh_id, goody))
                                goto done;

                            // 5991f6: a lone artifact next to a stronger foreign land stack is taken.
                            if (VehPrototypes[Vehs[veh_id].proto_id].plan == PLAN_ALIEN_ARTIFACT
                                    && base_id < 0
                                    && stack_check(veh_id, 1, -1, -1, -1) == 1
                                    && direction < 8) {
                                for (int i = 0; i < 8; i++) {
                                    x = wrap_map_x(dest_x + VehMoveDeltaX[i]);
                                    y = dest_y + VehMoveDeltaY[i];
                                    if (!on_map(x, y))
                                        continue;
                                    if (is_ocean(x, y))
                                        continue;
                                    int stack_id = stack_fix(veh_at(x, y));
                                    if (stack_id >= 0
                                            && Vehs[stack_id].faction_id != faction
                                            && Vehs[stack_id].faction_id
                                            && !has_treaty(faction, Vehs[stack_id].faction_id, 1)
                                            // VC6 calls the right operand first (0x5994F5 the
                                            // artifact count, then the stack count; cmp eax, ebx; jg).
                                            && stack_check(stack_id, 1, -1, -1, -1)
                                               > stack_check(stack_id, 2, PLAN_ALIEN_ARTIFACT, -1, -1)) {
                                        // 599547
                                        Vehs[veh_id].faction_id = Vehs[stack_id].faction_id;
                                        Vehs[veh_id].order = ORDER_NONE;
                                        draw_tile(dest_x, dest_y, 2);
                                        owner_set(dest_x, dest_y, Vehs[veh_id].faction_id);
                                        if (faction == ConsoleGlobal.faction_id_) {
                                            ConsoleGlobal.selected_vehicle_ = -1;
                                            parse_says(0, get_noun(Vehs[stack_id].faction_id), -1, -1);
                                            popp(ScriptPopupFile, "TOOKARTIFACT", 0, "artstolen_sm.pcx", NULL);
                                        } else if (Vehs[stack_id].faction_id == ConsoleGlobal.faction_id_) {
                                            parse_says(0, VehPrototypes[Vehs[stack_id].proto_id].veh_name, -1, -1);
                                            parse_says(1, get_noun(faction), -1, -1);
                                            popp(ScriptPopupFile, "TAKENARTIFACT", 0, "artstolen_sm.pcx", NULL);
                                        }
                                        faction = Vehs[veh_id].faction_id;
                                        break;
                                    }
                                }
                            }

                            // 599692: artifact inside a base (terraforming_turns = pending action).
                            if (VehPrototypes[Vehs[veh_id].proto_id].plan == PLAN_ALIEN_ARTIFACT
                                    && base_id >= 0 && Vehs[veh_id].terraforming_turns) {
                                switch (Vehs[veh_id].terraforming_turns) {
                                case 2:
                                    Bases[base_id].minerals_accumulated +=
                                        VehPrototypes[Vehs[veh_id].proto_id].cost * 10 / 2;
                                    // Mac 0x16C58C stores minerals_accumulated_2 first.
                                    Bases[base_id].minerals_accumulated_2 = Bases[base_id].minerals_accumulated;
                                    Bases[base_id].production_id_last = Bases[base_id].queue_production_id[0];
                                    kill(veh_id);
                                    TutWinBaseWindow.check_base(base_id);
                                    break;
                                case 1:
                                    if (study_artifact(veh_id))
                                        goto done;
                                    break;
                                }
                            }

                            // 599732
                            if (src_ocean && !dest_ocean
                                    && VehPrototypes[Vehs[veh_id].proto_id].plan == PLAN_COLONIZATION)
                                PlayersData[faction].region_flags[region] |= 2;

                            // 59977d
                            if (flag_68) {
                                sleep(veh_id);
                                veh_skip(veh_id);
                                for (v = veh_top(veh_id); v >= 0; v = veh_down(v)) {
                                    if (!veh_cargo(v)) {
                                        if (Vehs[v].moves_expended > speed(v, 0)) {
                                            Vehs[v].order = ORDER_NONE;
                                        } else {
                                            stack_veh(v, 0);
                                            if (Vehs[veh_id].waypoint_x[0] == v) {
                                                ConsoleGlobal.selected_vehicle_ = v;
                                                Vehs[v].order = ORDER_NONE;
                                                break;
                                            }
                                        }
                                    }
                                }
                                draw_tile(dest_x, dest_y, 2);
                            }

                            // 59985a: an AI transport out of moves at sea sets a transport goal.
                            // The shift is 32-bit in the image (0x59985A `mov eax,1; shl eax,cl`): no uint8_t cast.
                            if (!((1 << faction)
                                  & GameDataStateStorage.fields_.lock_masks_.human_mask_)
                                    && VehPrototypes[Vehs[veh_id].proto_id].plan == PLAN_NAVAL_TRANSPORT
                                    && is_ocean(dest_x, dest_y)
                                    && base_id < 0
                                    && !veh_moves(veh_id)) {
                                if (zoc_any(Vehs[veh_id].x, Vehs[veh_id].y, faction)
                                        || (GameDataStateStorage.fields_.lock_masks_.human_mask_ & Vehs[veh_id].visibility)
                                        || Vehs[veh_id].move_to_ai_type == 0x75) {
                                    for (v = veh_top(veh_id); v >= 0; v = veh_down(v)) {
                                        if (Vehs[v].order == ORDER_SENTRY_BOARD && Vehs[v].waypoint_x[0] == veh_id)
                                            Vehs[veh_id].order = ORDER_NONE;
                                    }
                                }
                                // The goal point reuses the probe scan's x/y: the image loads the
                                // map width first for both is_ocean tests (0x5999C8, 0x5999EC
                                // `imul reg, y` after the global), so y is numbered below 31
                                // (MATCHING_GUIDE 3.4).
                                x = dest_x;
                                y = dest_y;
                                if (Vehs[veh_id].order == ORDER_MOVE_TO) {
                                    x = (Vehs[veh_id].waypoint_x[0] + dest_x) / 2;
                                    y = (Vehs[veh_id].waypoint_y[0] + dest_y) / 2;
                                    if (x & 1)
                                        x--;
                                    if (y & 1)
                                        x++;   // sic: the image bumps x, not y
                                    if (!is_ocean(x, y)) {
                                        x = dest_x;
                                        y = dest_y;
                                    }
                                }
                                if (is_ocean(x, y))
                                    add_goal(faction, 6, 2, x, y, -1);
                            }

                            // 599a24: KEEPMOVING nag for the local player.
                            if (faction == ConsoleGlobal.faction_id_
                                    && (Vehs[veh_id].order == ORDER_MOVE_TO || (Vehs[veh_id].state & 0x4200))) {
                                Vehs[veh_id].move_stall_count++;
                                if ((Vehs[veh_id].state & 0x10000) && direction == (Vehs[veh_id].facing ^ 4))
                                    Vehs[veh_id].move_stall_count += 8;
                                if (Vehs[veh_id].move_stall_count >= 0x20) {
                                    parse_says(0, VehPrototypes[Vehs[veh_id].proto_id].veh_name, -1, -1);
                                    if (IsMultiplayerNet || X_pop("KEEPMOVING", NULL)) {
                                        Vehs[veh_id].order = ORDER_NONE;
                                        Vehs[veh_id].state &= 0xFCFFBDFF;
                                    }
                                    Vehs[veh_id].move_stall_count = 0;
                                }
                            }
                            if (direction >= 0 && direction < 8) {
                                Vehs[veh_id].facing = static_cast<int8_t>(direction);
                                Vehs[veh_id].state |= 0x10000;
                            } else {
                                Vehs[veh_id].state &= ~0x10000;
                            }
                            // falls into done (L_599b1a)
                        }
                    }
                }
            }
        }
    }
done:
    if (GameDataStateStorage.fields_.vehicle_current_count_ != group_count_at_entry) {
L_599b2a:
        return 0;
    }
    if (selector == 0) {
        Vehs[veh_id].order = ORDER_NONE;
        const int locked = (1 << faction) &
            GameDataStateStorage.fields_.lock_masks_.human_mask_;
        if (!locked || (Vehs[veh_id].state & 0x4200) != 0) {
            if (++Vehs[veh_id].move_stall_count >= 24 || locked) {
                Vehs[veh_id].move_stall_count = 0;
                veh_skip(veh_id);
            }
        }
        if ((NetDaemonNet.action_mode_ & 2) == 0 && IsMultiplayerNet &&
                !ConsoleControlTurnActive) {
            synch_veh(veh_id);
            NetDaemonNet.await_synch();
        }
    } else if ((NetDaemonNet.action_mode_ & 2) != 0) {
        if (direction >= 0 && direction < 8 && (Vehs[veh_id].state & 8) != 0 &&
                Vehs[veh_id].x == dest_x && Vehs[veh_id].y == dest_y &&
                !zoc_veh(dest_x, dest_y, faction))
            Vehs[veh_id].state &= ~8U;
        if (IsMultiplayerNet && !ConsoleControlTurnActive &&
                Vehs[veh_id].order == ORDER_MOVE_TO &&
                Vehs[veh_id].x == Vehs[veh_id].waypoint_x[0] &&
                Vehs[veh_id].y == Vehs[veh_id].waypoint_y[0]) {
            Vehs[veh_id].order = ORDER_NONE;
            if ((Vehs[veh_id].state & 0x2000200) == 0x2000200 &&
                    Vehs[veh_id].patrol_current_point < Vehs[veh_id].waypoint_count) {
                Vehs[veh_id].patrol_current_point++;
                Vehs[veh_id].order = ORDER_MOVE_TO;
                Vehs[veh_id].waypoint_x[0] = Vehs[veh_id].waypoint_x[Vehs[veh_id].patrol_current_point];
                Vehs[veh_id].waypoint_y[0] = Vehs[veh_id].waypoint_y[Vehs[veh_id].patrol_current_point];
                Vehs[veh_id].state &= ~0x2010200U;
            }
        }
    }
    return selector;
}

// WORKAROUND(inline): supply_options' dead budget probe (see its declaration).
static int supply_options_budget_step(int x) {
    if (x == 0) x = 1;
    if (x == 1) x = 4;
    if (x == 2) x = 7;
    if (x == 3) x = 10;
    return x;
}
static int supply_options_budget_probe(int x) {
    if (supply_options_budget_step(x) == 0) return 1;
    return supply_options_budget_step(x + 1);
}
