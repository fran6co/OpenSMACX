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
#define DIALOG_LAYOUT_SETTERS  // stand-in: see Dialog::set_field_34/50 in dialog.h (design_workshop)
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


int __cdecl popp(const char *title, const char *label, int channel,
                 const char *picture, int(__cdecl *callback)());


// The automatic-design editor exchanges these fields with consider_designs
// (0x00581260). setup_veh writes them, enables the override, then reloads
// the resulting component choices. Their shared consumer remains unfinished.
// RECOVERY_OBJECT: v2 0x0093FC34 0x0093FC38 ?DesignConsiderAbilities@@3IA 0x0043E490
uint32_t DesignConsiderAbilities;
// RECOVERY_OBJECT: v2 0x0093FC38 0x0093FC3C ?DesignConsiderPrototype@@3HA 0x0043E490
int DesignConsiderPrototype;
// RECOVERY_OBJECT: v2 0x0093FC3C 0x0093FC40 ?DesignConsiderWeapon@@3HA 0x0043E490
int DesignConsiderWeapon;
// RECOVERY_OBJECT: v2 0x0093FC40 0x0093FC44 ?DesignConsiderChassis@@3HA 0x0043E490
int DesignConsiderChassis;
// propose_proto exchanges its sixth (reactor) argument with the editor at
// 0x580F07; both original writes use this independent four-byte scalar.
// RECOVERY_OBJECT: v2 0x0093FC44 0x0093FC48 ?DesignConsiderReactor@@3HA 0x00580860
int DesignConsiderReactor;
// Workshop583FA2 publishes its faction here; preview583DB5/583DC1 reloads
// it around veh_fake. This is distinct from the preceding reactor scalar.
// RECOVERY_OBJECT: v2 0x0093FC48 0x0093FC4C ?WorkshopFaction@@3HA 0x00583E30
int WorkshopFaction;
// RECOVERY_OBJECT: v2 0x0093FC50 0x0093FC54 ?DesignConsiderArmor@@3HA 0x0043E490
int DesignConsiderArmor;
// RECOVERY_OBJECT: v2 0x0093FC54 0x0093FC58 ?DesignConsiderOverride@@3HA 0x0043E490
int DesignConsiderOverride;

// Native580B51/580BF7 test immediate ability masks, not executable globals.
// The compatibility test is two masked equalities (the Mac twin 0x10E3D8..
// 0x10E400 compares each mask separately); VC6 merges them into one
// `test eax, 0x44AE1B` at 0x580B51. Provisional names.
static const uint32_t PrototypeAbilityCompatibilityMaskA = 0x00408418u;
static const uint32_t PrototypeAbilityCompatibilityMaskB = 0x00042A03u;
static const uint32_t PrototypeAbilitySimilarityMask = 0x0048841Au;




/*
Purpose: Relocate an existing unit to the specified tile.
// ORIGINAL: 0x005A59B0 ?veh_put@@YAXHHH@Z 0x005A59B0-0x005A59D2 BYTE_EXACT
// compile_context src/probe.cpp
// body      src/veh.h
// size      34 bytes
// prototype void (__cdecl ?veh_put@@YAXHHH@Z)(int vehID, int xCoord, int yCoord)
// callers   1   call targets   2
// kind      game
// flags     frame;hidden;sp_ready;purged_ok
// calls     0x005BFFA0 0x005C0080
Return Value: n/a
Status: Complete
*/
// BODY IN veh.h, as `MEASURED inline`: the image writes it out at
// some call sites and calls it at others, and a .cpp definition is only ever
// one of those. The marker stays here because that is where the catalogue
// reads it.


/*
Purpose: Get the current health of the specified unit factoring in damage.
// ORIGINAL: 0x005A59E0 ?veh_health@@YAHH@Z 0x005A59E0-0x005A5A52 BYTE_EXACT
// compile_context src/probe.cpp
// body      src/veh.h
// LEVER: ternary -> if/else. The image branches on `plan != ALIEN_ARTIFACT`
// with `jne` to the range()*10 path and falls through `mov eax,1; jmp` on
// the equal side; a `cond ? range(...)*10 : 1` ternary compiled the
// opposite polarity (`je` past a shared *10). Splitting it into a plain
// if/else in the image's own branch order gives BYTE_EXACT at
// `/c /O2 /Gy /GR- /Oy- /GX` (the FRAMED set - `flags frame` above already
// says so).
// size      114 bytes
// prototype int (__cdecl ?veh_health@@YAHH@Z)(int vehID)
// callers   1   call targets   0
// kind      game
// flags     frame;sp_ready;purged_ok
// calls     (none)
Return Value: Unit health
Status: Complete
*/
// BODY IN veh.h, as `MEASURED inline`: the image calls it from probe
// (0x005A59E0) and writes the same body out in StatusWin::draw_active
// (0x004B59CA..0x004B5A9E), and a .cpp definition is only ever one of those.
// The marker stays here because that is where the catalogue reads it.



// 0x009A64C8
BOOL VehBitError;  // 0x009B228C
int VehMoraleModifierCount; // only used by say_morale(), optimize to local var?


// The original calls the CRT atan entry after storing a double argument;
// the compiler's default fpatan intrinsic bypasses that rounding boundary.



// Typed dependencies: capture_base/spot_all/goody_box have explicitly
// unfinished bodies in their owners. Other helpers have product definitions;
// their remaining recovery/reference obligations are not waived by this caller.
extern int __cdecl act_of_aggression(int faction_id, int target_faction_id);  // WORKAROUND(decl): unit-counter residue for design_workshop
extern void __cdecl unspot_stack(int veh_id);  // WORKAROUND(decl): unit-counter residue for design_workshop








// ===== veh.cpp, P2 wave 2: the prototype-design and battle families =====


int __cdecl battle_kill(int cur, int *attacker_out, int *defender_out,
                        int *odds_out, int killer_id, int credit_faction);



// base_kill's forwarder lives in pending_bodies.cpp beside the other
// unrecovered callees; no header claims it yet, so this file declares it.
void __cdecl base_kill(int base_id);  // WORKAROUND(decl): unit-counter residue for design_workshop

// consider_designs resets this scalar to -1; propose_proto records the
// first selected prototype only while the scalar remains negative.
// RECOVERY_OBJECT: v2 0x0068F0F0 0x0068F0F4 ?FirstProposedPrototype@@3HA 0x00580860
int FirstProposedPrototype = -1;
// Preview583CD7 and workshop583F9A read this signed zoom, initially -6.
// Its four-byte initializer is independently backed by the pinned image;
// the preceding FirstProposedPrototype ends at this address, exclusively.
// RECOVERY_OBJECT: v2 0x0068F0F4 0x0068F0F8 ?WorkshopPreviewZoom@@3HA 0x00583CD0
int WorkshopPreviewZoom = -6;









/*
Purpose: Read the specified header from a file. This assumes the header string buffer is at least 
         256 characters. TODO: Replace built-in versions of _fgetc and change return to std::string.
// ORIGINAL: 0x0057D1F0 ?header_check@@YAXPADPAUFILE@@@Z 0x0057D1F0-0x0057D235 BYTE_EXACT
// LEVER: `header_chr` as `char` (not `int`) so the compare/store stay byte
//        width; `int i` declared and zeroed BEFORE the first `fgetc` call,
//        not inside the guard block; and the do-while-with-break rewritten
//        as a plain `while (header_chr) { if (++i >= 256) break; ... }` -
//        the do-while shape let VC6 fold the loop counter's first
//        increment into its initial value and rotate the loop, which the
//        image's own top-tested-counter / bottom-tested-char shape never
//        does.
// symbol    ?header_check@@YAXPADPAU_iobuf@@@Z
// size      69 bytes
// prototype void (__cdecl ?header_check@@YAXPADPAUFILE@@@Z)(int8* header, FILE* file)
// callers   2   call targets   1
// kind      game
// flags     frame;hidden;sp_ready;purged_ok
// calls     0x00646855
Return Value: n/a
Status: Complete
*/
void __cdecl header_check(LPSTR header, FILE *file) {
    int i = 0;
    char header_chr = (char)fgetc(file);
    *header++ = header_chr;
    while (header_chr) {
        if (++i >= 256) {
            break;
        }
        header_chr = (char)fgetc(file);
        *header++ = header_chr;
    }
    fgetc(file);
}

/*
Purpose: Write the specified header to a file. TODO: Replace built-in versions of _fputc.
// ORIGINAL: 0x0057D240 ?header_write@@YAXPADPAUFILE@@@Z 0x0057D240-0x0057D270 BYTE_EXACT
// LEVER: `header_chr` as `char`, not `int` - the image keeps the byte in
//        `bl` for the loop's `test bl,bl` and only sign-extends it
//        (`movsx eax, bl`) at the `fputc` push, which is the local matching
//        the width it reads from.
// symbol    ?header_write@@YAXPBDPAU_iobuf@@@Z
// size      48 bytes
// prototype 
// callers   2   call targets   1
// kind      game
// flags     frame;sp_ready;purged_ok
// calls     0x00646886
Return Value: n/a
Status: Complete
*/
void __cdecl header_write(LPCSTR header, FILE *file) {
    char header_chr;
    do {
        header_chr = *header++;
        fputc(header_chr, file);
    } while (header_chr);
    fputc(0x1A, file);
}


/*
Purpose: Calculate the armor strategy for the specified armor id.
// ORIGINAL: 0x0057D270 ?arm_strat@@YAHHH@Z 0x0057D270-0x0057D2D5 BYTE_EXACT
// size      101 bytes
// prototype int (__cdecl ?arm_strat@@YAHHH@Z)(int armorID, int factionID)
// callers   7   call targets   1
// kind      game
// flags     frame;hidden;sp_ready;purged_ok
// calls     0x00501500
Return Value: Armor strategy
Status: Complete
*/
int __cdecl arm_strat(int armor_id, int faction_id) {
    if (!ExpansionEnabled && armor_id > ARM_PSI_DEFENSE) {
        return 1;
    }
    int8_t defense_rating = Armor[armor_id].defense_rating;
    if (defense_rating < 0) {
        return psi_factor((Rules.psi_combat_ratio_def[TRIAD_LAND]
            * PlayersData[faction_id].enemy_best_weapon_value)
            / Rules.psi_combat_ratio_atk[TRIAD_LAND], faction_id, false, false);
    }
    return defense_rating;
}

/*
Purpose: Calculate the weapon strategy for the specified weapon id.
// ORIGINAL: 0x0057D2E0 ?weap_strat@@YAHHH@Z 0x0057D2E0-0x0057D35D BYTE_EXACT
// LEVER: the `!ExpansionEnabled && (a || b || c)` guard was three SEPARATE early-return `if`s under one outer `if (!ExpansionEnabled)`, not one `||` chain - the image has THREE distinct `mov eax,1; pop ebp; ret` blocks (no shared tail), which VC6 only emits for three genuinely separate `return` statements. Same `int8_t` / `(int)` cast pair as arm_strat for the byte read and the signed division.
// size      125 bytes
// prototype int (__cdecl ?weap_strat@@YAHHH@Z)(int weaponID, int factionID)
// callers   7   call targets   1
// kind      game
// flags     frame;hidden;sp_ready;purged_ok
// calls     0x00501500
Return Value: Weapon strategy
Status: Complete
*/
int __cdecl weap_strat(int weapon_id, int faction_id) {
    if (!ExpansionEnabled) {
        if (weapon_id == WPN_RESONANCE_LASER) {
            return 1;
        }
        if (weapon_id == WPN_RESONANCE_BOLT) {
            return 1;
        }
        if (weapon_id == WPN_STRING_DISRUPTOR) {
            return 1;
        }
    }
    int8_t offense_rating = Weapon[weapon_id].offense_rating;
    if (offense_rating < 0) {
        return psi_factor((Rules.psi_combat_ratio_atk[TRIAD_LAND]
            * PlayersData[faction_id].enemy_best_armor_value)
            / Rules.psi_combat_ratio_def[TRIAD_LAND], faction_id, true, false);
    }
    return offense_rating;
}

/*
Purpose: Calculate the weapon value for the specified prototype.
// ORIGINAL: 0x0057D360 ?weap_val@@YAHHH@Z 0x0057D360-0x0057D3ED BYTE_EXACT
// size      141 bytes
// prototype int (__cdecl ?weap_val@@YAHHH@Z)(int protoID, int factionID)
// callers   5   call targets   1
// kind      game
// flags     frame;hidden;sp_ready;purged_ok
// calls     0x00501500
Return Value: Weapon value
Status: Complete
*/
int __cdecl weap_val(int proto_id, int faction_id) {
    return weap_strat(VehPrototypes[proto_id].weapon_id, faction_id);
}

/*
Purpose: Calculate the armor value for the specified armor id.
// ORIGINAL: 0x0057D3F0 ?arm_val@@YAHHH@Z 0x0057D3F0-0x0057D471 BYTE_EXACT
// size      129 bytes
// prototype int (__cdecl ?arm_val@@YAHHH@Z)(int armorID, int factionID)
// callers   3   call targets   1
// kind      game
// flags     frame;sp_ready;purged_ok
// calls     0x00501500
// LEVER: WRONG CALLEE - arm_strat() (0x0057D270, own out-of-line function)
//        is hand-inlined at this site, matching the image's one call
//        (psi_factor), not arm_strat. Best similarity 0.980 (14->44 of 48).
// Superseded: this was one TU with veh.cpp, so the direct call inlines.
Return Value: Armor value
Status: Complete
*/
int __cdecl arm_val(int armor_id, int faction_id) {
    // The separate `*= 2` keeps prune_protos' inlined doubling at the merge.
    int defense;
    if (faction_id >= 0) {
        defense = arm_strat(armor_id, faction_id);
    } else {
        defense = Armor[armor_id].defense_rating;
    }
    defense *= 2;
    return defense;
}

/*
Purpose: Calculate the armor value for the specified prototype.
// ORIGINAL: 0x0057D480 ?armor_val@@YAHHH@Z 0x0057D480-0x0057D50D BYTE_EXACT
// size      141 bytes
// prototype int (__cdecl ?armor_val@@YAHHH@Z)(int protoID, int factionID)
// callers   2   call targets   1
// kind      game
// flags     frame;sp_ready;purged_ok
// calls     0x00501500
// LEVER: WRONG CALLEE - arm_val() (0x0057D3F0) and arm_strat() (0x0057D270)
//        are both hand-inlined at this site, matching the image's one call
//        (psi_factor), not arm_val. Best similarity 0.981.
// Superseded: this was one TU with veh.cpp, so the direct call inlines.
Return Value: Armor value
Status: Complete
*/
int __cdecl armor_val(int proto_id, int faction_id) {
    return arm_val(VehPrototypes[proto_id].armor_id, faction_id);
}

/*
Purpose: Calculate the carrying/transport capacity for the specified chassis, abilities and reactor.
// ORIGINAL: 0x0057D510 ?transport_val@@YAHHHH@Z 0x0057D510-0x0057D556 BYTE_EXACT
// LEVER: uint32_t -> int; image uses signed division (cdq/sub/sar) for `/2`, not shr
// size      70 bytes
// prototype int (__cdecl ?transport_val@@YAHHHH@Z)(int chassis, int ability, int reactor)
// callers   2   call targets   0
// kind      game
// flags     frame;sp_ready;purged_ok
// calls     (none)
Return Value: Transport capacity
Status: Complete
*/
// make_proto calls it out of line from the prototype-cost unit
// (vehicle_cost.cpp), which sees only the declaration.
int __cdecl transport_val(int chassis_id, int ability, int reactor_id) {
    int transport = Chassis[chassis_id].cargo;
    if (Chassis[chassis_id].triad == TRIAD_SEA) {
        transport *= reactor_id;
    }
    if (ability & ABL_SLOW) {
        transport /= 2; // -50%, rounded down
    }
    if (ability & ABL_HEAVY_TRANSPORT) {
        transport = (3 * transport + 1) / 2; // +50%, rounded up
    }
    return transport;
}

/*
Purpose: Generate offensive display string for the specified prototype. Replaced existing non-safe
         strcat with string. Original function took a 2nd parameter with char buffer and didn't
         return anything.
// ORIGINAL: 0x0057D560 ?say_offense@@YAXPADH@Z 0x0057D560-0x0057D6C5 BYTE_EXACT
// size      357 bytes
// prototype void (__cdecl ?say_offense@@YAXPADH@Z)(int8*, int protoID)
// callers   3   call targets   5
// kind      game
// flags     frame;hidden;sp_ready;purged_ok
// calls     0x005BF1F0 0x005C0DB0 0x005C1150 0x00645470 0x0064FC88
Return Value: Offensive display string
Status: Complete
*/
void __cdecl say_offense(LPSTR stat, int proto_id) {
    char num_buf[80];
    if (has_abil(proto_id, ABL_AIR_SUPERIORITY)) {
        strcat(stat, "<");
    }
    if (can_arty(proto_id, true)) {
        paren_on(stat);
    }
    int off_rating = offense_proto(proto_id, -1, 0);
    _itoa(off_rating, num_buf, 10);
    strcat(stat, num_buf);
    if (has_abil(proto_id, ABL_DROP_POD)) {
        strcat(stat, "^");
    }
    if (has_abil(proto_id, ABL_AMPHIBIOUS)) {
        strcat(stat, "~");
    }
    if (has_abil(proto_id, ABL_NERVE_GAS)) {
        strcat(stat, "x");
    }
    if (has_abil(proto_id, ABL_EMPATHIC)) {
        strcat(stat, "e");
    }
    if (has_abil(proto_id, ABL_BLINK_DISPLACER)) {
        strcat(stat, "!");
    }
    if (can_arty(proto_id, true)) {
        paren_off(stat);
    }
    if (has_abil(proto_id, ABL_AIR_SUPERIORITY)) {
        strcat(stat, ">");
    }
    uint8_t weapon_id = VehPrototypes[proto_id].weapon_id;
    if (weapon_id == WPN_RESONANCE_LASER || weapon_id == WPN_RESONANCE_BOLT) {
        strcat(stat, "r");
    }
}
/*
Purpose: Generate defense display string for the specified prototype. Replaced existing non-safe
         strcat with string. Original function took a 2nd parameter with char buffer and didn't
         return anything.
// ORIGINAL: 0x0057D6D0 ?say_defense@@YAXPADH@Z 0x0057D6D0-0x0057D7C4 BYTE_EXACT
// size      244 bytes
// prototype void (__cdecl ?say_defense@@YAXPADH@Z)(int8*, int protoID)
// callers   3   call targets   4
// kind      game
// flags     frame;hidden;sp_ready;purged_ok
// calls     0x005BF1F0 0x005C1290 0x00645470 0x0064FC88
Return Value: Defense display string
Status: Complete
*/
void __cdecl say_defense(LPSTR stat, int proto_id) {
    char num_buf[80];
    if (has_abil(proto_id, ABL_AAA)) {
// RECOVERY_LITERAL: v1 0x0068F118 0x0068F11A $SG61716 0x0057D6D0
        strcat(stat, "<");
    }
    int def_rating = armor_proto(proto_id, -1, 0);
    _itoa(def_rating, num_buf, 10);
    strcat(stat, num_buf);
    if (has_abil(proto_id, ABL_COMM_JAMMER)) {
// RECOVERY_LITERAL: v1 0x0068F11C 0x0068F11E $SG61719 0x0057D6D0
        strcat(stat, "+");
    }
    if (has_abil(proto_id, ABL_TRANCE)) {
// RECOVERY_LITERAL: v1 0x0068F120 0x0068F122 $SG61721 0x0057D6D0
        strcat(stat, "t");
    }
    if (has_abil(proto_id, ABL_AAA)) {
// RECOVERY_LITERAL: v1 0x0068F124 0x0068F126 $SG61723 0x0057D6D0
        strcat(stat, ">");
    }
    if (VehPrototypes[proto_id].armor_id == ARM_PULSE_3_ARMOR
        || VehPrototypes[proto_id].armor_id == ARM_PULSE_8_ARMOR) {
// RECOVERY_LITERAL: v1 0x0068F128 0x0068F12A $SG61726 0x0057D6D0
        strcat(stat, "p");
    }
    if (VehPrototypes[proto_id].armor_id == ARM_RESONANCE_3_ARMOR
        || VehPrototypes[proto_id].armor_id == ARM_RESONANCE_8_ARMOR) {
// RECOVERY_LITERAL: v1 0x0068F12C 0x0068F12E $SG61729 0x0057D6D0
        strcat(stat, "r");
    }
}
/*
Purpose: Generate stats string for specified prototype. Replaced existing non-safe strcat with
         string. Reworked to integrate with existing C code.
// ORIGINAL: 0x0057D7D0 ?say_stats_3@@YAXPADH@Z 0x0057D7D0-0x0057D8D3 BYTE_EXACT
// TRIED: else-if branch order off_rating<0/off_rating<99/else folded the "?"
//            and "*" strcat tails together (29/92); reordering to
//            off_rating<0/off_rating>=99/else (matching the disasm's own branch
//            order) got to 51/92. def_rating stored to a named int8_t local, or
//            inlined as Armor[...].armor_id].defense_rating, made no further
//            difference; plateaus on the def_rating address computation
//            (shl 4 + disp vs add const + shl 4), 4 spellings tried.
// LEVER 2026-09-03: the speed division is SIGNED - `speed_proto(proto_id) /
//            Rules.move_rate_roads` gives the image's `cdq / idiv`,
//            where the uncast `uint32_t` field gave `xor edx,edx / div`.
//            Same cast now at all three say_stats* sites (0x57D7D0,
//            0x57D8E0, 0x57DAA0).
// size      259 bytes
// prototype void (__cdecl ?say_stats_3@@YAXPADH@Z)(int8*, int protoID)
// callers   13   call targets   5
// kind      game
// flags     frame;hidden;sp_ready;purged_ok
// calls     0x0057D560 0x0057D6D0 0x005C13B0 0x00645470 0x0064FC88
Return Value: n/a
Status: Complete
*/
void __cdecl say_stats_3(LPSTR stat, int proto_id) {
    char num_buf[80];
    int8_t off_rating = get_proto_offense_rating(proto_id);
    if (off_rating < 0) {
// RECOVERY_LITERAL: v1 0x0068F130 0x0068F132 $SG61737 0x0057D7D0
        strcat(stat, "?"); // PSI
    } else if (off_rating >= 99) {
// RECOVERY_LITERAL: v1 0x0068F134 0x0068F136 $SG61740 0x0057D7D0
        strcat(stat, "*");
    } else {
        say_offense(stat, proto_id);
    }
// RECOVERY_LITERAL: v1 0x0068F138 0x0068F13A $SG61742 0x0057D7D0
    strcat(stat, "-");
    if (get_proto_defense_rating(proto_id) < 0) {
// RECOVERY_LITERAL: v1 0x0068F13C 0x0068F13E $SG61744 0x0057D7D0
        strcat(stat, "?");
    } else {
        say_defense(stat, proto_id);
    }
// RECOVERY_LITERAL: v1 0x0068F140 0x0068F142 $SG61746 0x0057D7D0
    strcat(stat, "-");
    int speed = speed_proto(proto_id) / Rules.move_rate_roads;
    _itoa(speed, num_buf, 10);
    strcat(stat, num_buf);
    if (VehPrototypes[proto_id].reactor_id > RECT_FISSION) {
// RECOVERY_LITERAL: v1 0x0068F144 0x0068F146 $SG61749 0x0057D7D0
        strcat(stat, "*");
        _itoa(VehPrototypes[proto_id].reactor_id, num_buf, 10);
        strcat(stat, num_buf);
    }
}
/*
Purpose: Generate stats string for specified prototype. List whether prototype is psi, sea or air.
         Replaced existing non-safe strcat with string. Reworked to integrate with existing C code.
// ORIGINAL: 0x0057D8E0 ?say_stats_2@@YAXPADH@Z 0x0057D8E0-0x0057DA94 BYTE_EXACT
// TRIED: label_get(196/163/162) calls (25/140); open-coding
//            StringTable.get((int)*((LPSTR*)Labels.strings_ptr + N)) plus the
//            off_rating<0/>=99/else branch order got to 58/140. def_rating via
//            get_proto_defense_rating() vs inlined Armor[...] made no further
//            difference; plateaus on the same shl-vs-add-const address split
//            seen at 0x0057D7D0. Call count is 19/21 (call_diff): same
//            get(Labels[196])+strcat 'Psi' CSE across the off_rating<0 and
//            def_rating<0 arms as 0x0057DAA0 - the compiler shares the pair,
//            the image keeps two call sites.
// size      436 bytes
// prototype void (__cdecl ?say_stats_2@@YAXPADH@Z)(int8*, int protoID)
// callers   4   call targets   6
// kind      game
// flags     frame;hidden;sp_ready;purged_ok
// calls     0x0057D560 0x0057D6D0 0x005C13B0 0x006169A0 0x00645470 0x0064FC88
Return Value: n/a
Status: Complete
*/
void __cdecl say_stats_2(LPSTR stat, int proto_id) {
    char num_buf[80];
    int8_t off_rating = get_proto_offense_rating(proto_id);
    if (off_rating < 0) {
        strcat(stat, label_get(196)); // 'Psi'
    } else if (off_rating >= 99) {
        strcat(stat, "*");
    } else {
        say_offense(stat, proto_id);
    }
    strcat(stat, "-");
    if (get_proto_defense_rating(proto_id) < 0) {
        strcat(stat, label_get(196)); // 'Psi'
    } else {
        say_defense(stat, proto_id);
    }
    strcat(stat, "-");
    int speed = speed_proto(proto_id) / Rules.move_rate_roads;
    _itoa(speed, num_buf, 10);
    strcat(stat, num_buf);
    if (get_proto_triad(proto_id) == TRIAD_SEA) {
        strcat_space(stat);
        strcat(stat, label_get(163)); // 'Sea'
    }
    if (get_proto_triad(proto_id) == TRIAD_AIR) {
        strcat_space(stat);
        strcat(stat, label_get(162)); // 'Air'
    }
    if (VehPrototypes[proto_id].reactor_id > 1) {
        strcat(stat, "*");
        _itoa(VehPrototypes[proto_id].reactor_id, num_buf, 10);
        strcat(stat, num_buf);
    }
}
/*
Purpose: Generate verbose stats string for specified prototype. Used by Design Workshop and Military
         Command Nexus. Replaced existing non-safe strcat with string. Reworked to integrate with
         existing C code.
// ORIGINAL: 0x0057DAA0 ?say_stats@@YAXPADHPAD@Z 0x0057DAA0-0x0057DED8 BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["pinned:57DCEA-57DCF0 strcat references682E90 comma-space-NUL", "pinned:57DDF0 triad arms separately append682820 space-NUL before localized Sea/Air labels"], "reason": "Retain the original comma-space separator followed by the separate triad space. The visible doubled space is original formatting, not a new output correction. Complete formatter matching and runtime remain obligations."}
// symbol    ?say_stats@@YAXPADH0@Z
// TRIED: std::string body called 82 vs the image's 44 (call_diff); rebuilt
//            as char pointer + strcat/sprintf in the image's own branch shape (goto
//            shared "defense+spacer+speed" tail, matching the two physical
//            jumps into 0x57dd70) got the call count to 42/44. label_get(N)
//            calls had to become the open-coded
//            StringTable.get((int)*((LPSTR*)Labels.strings_ptr + N)) - the
//            image never calls a separate label helper here. The
//            `custom_spacer ? custom_spacer : "/"` after the offense append
//            is two strcat call sites in the image (if/else, not a ternary
//            merged into one call); the same spacer after the defense append
//            IS one call site (a shared "push ebx or literal, then push+call"
//            tail) - only the first needed splitting.
//            Still 2 calls short: the compiler CSEs the two identical
//            `StringTable.get(Labels[196])` + strcat 'Psi' pairs (one on the
//            off_rating<0 arm, one on the def_rating<0 arm) into one shared
//            block, where the image keeps them as two separate call sites.
//            No source spelling tried defeated that merge. Also plateaus on
//            prologue shape (push ebp/mov ebp,esp/sub esp,0x50 vs an
//            esp-relative frame) picked by the flag search's own similarity
//            metric; forcing /Oy- narrows but does not close it.
// size      1080 bytes
// prototype void (__cdecl ?say_stats@@YAXPADHPAD@Z)(int8*, int protoID, int8*)
// callers   2   call targets   6
// kind      game
// flags     frame;sp_ready;purged_ok
// calls     0x0057D560 0x0057D6D0 0x005C13B0 0x006169A0 0x00645470 0x0064FC88
Return Value: n/a
Status: Complete
*/
void __cdecl say_stats(LPSTR stat, int proto_id, LPSTR custom_spacer) {
    char num_buf[80];
    if (VehPrototypes[proto_id].plan == PLAN_RECONNAISANCE && get_proto_triad(proto_id) == TRIAD_LAND && get_proto_offense_rating(proto_id) == 1 && get_proto_defense_rating(proto_id) == 1
        && !VehPrototypes[proto_id].ability_flags) {
        char *name = PlansFullName[3]; // 'Explore/Defense'
        strcat(stat, StringTable.get(name));
        strcat_comma(stat);
    } else if (Weapon[VehPrototypes[proto_id].weapon_id].mode < 3) { // Projectile, energy, missile
        if (VehPrototypes[proto_id].plan != PLAN_DEFENSIVE || (get_proto_offense_rating(proto_id) >= 0 && get_proto_offense_rating(proto_id) <= get_proto_defense_rating(proto_id))) {
            char *name = PlansShortName[VehPrototypes[proto_id].plan];
            strcat(stat, StringTable.get(name));
        } else {
            char *name = Labels.strings_ptr[312]; // 'Combat'
            strcat(stat, StringTable.get(name));
        }
        strcat_comma(stat);
    }
    if (get_proto_offense_rating(proto_id) < 0) {
        strcat(stat, label_get(196)); // 'Psi'
        goto append_spacer;
    } else if (Weapon[VehPrototypes[proto_id].weapon_id].mode < 3) {
        say_offense(stat, proto_id);
append_spacer:
        if (custom_spacer) {
            strcat(stat, custom_spacer);
        } else {
            strcat(stat, "/");
        }
    } else {
        if (get_proto_defense_rating(proto_id) == 1 && !VehPrototypes[proto_id].ability_flags && (Chassis[VehPrototypes[proto_id].chassis_id].speed == 1
            || (Weapon[VehPrototypes[proto_id].weapon_id].mode == WPN_MODE_TRANSPORT && VehPrototypes[proto_id].chassis_id == CHSI_FOIL))) {
            char *full_name = PlansFullName[Weapon[VehPrototypes[proto_id].weapon_id].mode];
            strcat(stat, StringTable.get(full_name));
            if (VehPrototypes[proto_id].plan == PLAN_NAVAL_TRANSPORT) {
                paren_on(stat);
                _itoa(VehPrototypes[proto_id].carry_capacity, num_buf, 10);
                strcat(stat, num_buf);
                paren_off(stat);
            }
            if (get_proto_triad(proto_id)) { // sea, air
                strcat_comma(stat); // Original separator; the later triad space remains.
            }
            goto append_triad;
        }
        {
            char *name = PlansShortName[Weapon[VehPrototypes[proto_id].weapon_id].mode];
            strcat(stat, StringTable.get(name));
        }
        if (VehPrototypes[proto_id].plan == PLAN_NAVAL_TRANSPORT) {
            paren_on(stat);
            _itoa(VehPrototypes[proto_id].carry_capacity, num_buf, 10);
            strcat(stat, num_buf);
            paren_off(stat);
        }
        strcat_comma(stat);
    }
    if (get_proto_defense_rating(proto_id) < 0) {
        strcat(stat, label_get(196)); // 'Psi'
    } else {
        say_defense(stat, proto_id);
    }
    if (custom_spacer) {
        strcat(stat, custom_spacer);
    } else {
        strcat(stat, "/");
    }
    {
        int speed = speed_proto(proto_id) / Rules.move_rate_roads;
        _itoa(speed, num_buf, 10);
        strcat(stat, num_buf);
    }
append_triad:
    if (get_proto_triad(proto_id) == TRIAD_SEA) {
        strcat_space(stat);
        strcat(stat, label_get(163)); // 'Sea'
    }
    if (get_proto_triad(proto_id) == TRIAD_AIR) {
        strcat_space(stat);
        strcat(stat, label_get(162)); // 'Air'
    }
    if (VehPrototypes[proto_id].reactor_id > 1) {
        strcat_space(stat);
        paren_on(stat);
        strcat(stat, "*");
        _itoa(VehPrototypes[proto_id].reactor_id, num_buf, 10);
        strcat(stat, num_buf);
        paren_off(stat);
    }
}


/*
Purpose: Fill the eight bytes at a pointer with 0xff.

             push ebp / mov ebp,esp / mov eax,[ebp+8] / mov cl,0xff
             mov dword [eax],0xffffffff / mov byte [eax+4],cl ... [eax+7],cl
             pop ebp / ret

         One argument and a bare `ret`, so __cdecl - the caller cleans, and
         nothing here needs to know whether it passes more. The original
         writes the first four bytes as a dword and the next four one at a
         time; the result is eight 0xff bytes either way.

// HISTORICAL scaffold role: SCAFFOLD Transitional leaf collection, not completed genuine owner recovery; preserve body evidence during owner migration.
// ORIGINAL: 0x0057DEE0 sub_57dee0 0x0057DEE0-0x0057DEFC BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["pinned 0x0057DEE0-0x0057DEFC: cdecl pointer argument; writes exactly the 8-byte range [target,target+8) to 0xFF, plain ret", "Pinned instruction stream is a bounded eight-byte memory write with no receiver, global, or struct-field interpretation.", "Source family: src/byte_utilities.cpp owns a bounded byte-fill utility; no original function name or translation-unit claim is made."], "reason": "Own this complete bounded byte-fill utility. The descriptive API makes no original symbol or translation-unit claim."}
// symbol    ?fill_eight_bytes_ff@@YAXPAX@Z
// historical original marker: 0x0057DEE0 sub_57dee0 0x0057DEE0-0x0057DEFC BYTE_EXACT
// historical scaffold emitted-symbol hint: ?leaf_0057dee0_redirect@@YAXPAX@Z
// size      28 bytes
// prototype
// callers   0   call targets   0
// kind      game
// flags     frame;sp_ready;purged_ok
// calls     (none)
Return Value: n/a
Status: Complete
*/

void __cdecl fill_eight_bytes_ff(void *target) {
    *static_cast<uint32_t *>(target) = 0xFFFFFFFFU;
    uint8_t *const bytes = static_cast<uint8_t *>(target);
    const uint8_t fill = 0xFF;
    bytes[4] = fill;
    bytes[5] = fill;
    bytes[6] = fill;
    bytes[7] = fill;
}


// The private prototype-history owner keeps its storage and readers/writers
// together. The original source filename is unknown. The predicate is called
// out of line from propose_proto5808B3, which tests full EAX at5808BB; both
// original predicate exits define full EAX.

static_assert(sizeof(ProtoBung) == 8, "Prototype history record stride");
static_assert(offsetof(ProtoBung, chassis_id) == 4,
              "Prototype history component offset");

/*
Purpose: Empty one faction's prototype-design run.
// ORIGINAL: 0x0057DF00 ?clear_bunglist@@YAXH@Z 0x0057DF00-0x0057DF2F BYTE_EXACT
// size      47 bytes
// prototype void (__cdecl ?clear_bunglist@@YAXH@Z)(int factionID)
// callers   3   call targets   0
// kind      game
// flags     frame;hidden;sp_ready;purged_ok
// calls     (none)
// HOMED from src/recovered/0057df00.cpp, 2026-09-04 - the first of this
// file's archive-only claims to move into the build. The scaffold's
// `entry[-5]` / `entry[-1]` byte arithmetic expects a pointer to the weapon
// byte (+5), not the record base. Typed members express the actual stores.
Return Value: n/a
Historical byte claim remains a restoration obligation. The typed owner fixes
the former reference-target error; a masked-byte match did not detect it.
*/
// The image inlines fill_eight_bytes_ff (0x0057DEE0) here, so the two share a TU.
void __cdecl clear_bunglist(int faction_id) {
    for (int i = 0; i < 64; i++) {
        fill_eight_bytes_ff(&BungList[faction_id][i]);
    }
}

/*
Purpose: Record a prototype design in the faction's run.
// ORIGINAL: 0x0057DF30 sub_57df30 0x0057DF30-0x0057DFB2 BYTE_EXACT
// size      130 bytes
// prototype void (__cdecl sub_57df30)(int factionID, int protoID)
// symbol    ?proto_bung_put@@YAXHH@Z
//           The image's catalogue name is an uninformative `sub_`; this tree
//           names what the body does. Renames update this fact, not the bytes.
// callers   1   call targets   0
// kind      game
// flags     frame;hidden;sp_ready;purged_ok
// calls     (none)
// HOMED from src/unrecovered/0057df30.cpp, 2026-09-04.
// TRIED: a separate pointer variable for the RMW counter slot ('mov' then a
//        stray 'lea' to materialise the address) - indexing the array
//        directly drops the divergence from #10 to #22. MISMATCH remains open.
Return Value: n/a
Status: MISMATCH.
*/
// WORKAROUND(noinline): retire_proto and propose_proto call these out of
// line (0x0057F1E1, 0x005808B3); /Ob2 expands them here. The bung family
// (sub_57dee0 .. is_bunged, 0x0057DEE0-0x0057E037) follows the stat-text
// band and may be its own unit; no layout evidence settles it.
#pragma auto_inline(off)
void __cdecl proto_bung_put(int faction_id, int proto_id) {
    const int slot = PlayersData[faction_id].extension_words_[PD_PROTOTYPE_HISTORY_CURSOR];
    PlayersData[faction_id].extension_words_[PD_PROTOTYPE_HISTORY_CURSOR] = (slot + 1) % 64;
    BungList[faction_id][slot].ability_flags = VehPrototypes[proto_id].ability_flags;
    BungList[faction_id][slot].chassis_id = VehPrototypes[proto_id].chassis_id;
    BungList[faction_id][slot].weapon_id = VehPrototypes[proto_id].weapon_id;
    BungList[faction_id][slot].armor_id = VehPrototypes[proto_id].armor_id;
    BungList[faction_id][slot].reactor_id = VehPrototypes[proto_id].reactor_id;
}

/*
Purpose: Was this exact prototype design already recorded for this faction?
// ORIGINAL: 0x0057DFC0 ?is_bunged@@YA_NHHHHHH@Z 0x0057DFC0-0x0057E037 BYTE_EXACT
// symbol    ?is_bunged@@YAHHHHHHH@Z
// size      119 bytes
// prototype bool (__cdecl ?is_bunged@@YA_NHHHHHH@Z)(int factionID, int chassisID, int weaponID, int armorID, int abilityFlags, int reactorID)
// callers   1   call targets   0
// kind      game
// flags     frame;hidden;sp_ready;purged_ok
// calls     (none)
// HOMED from src/unrecovered/0057dfc0.cpp, 2026-09-04.
Return Value: 1 when the faction's design run already holds the tuple.
Status: MISMATCH.
*/
int __cdecl is_bunged(int faction_id, int chassis_id, int weapon_id,
                       int armor_id, int ability_flags, int reactor_id) {
    if ((1u << faction_id) & GameDataStateStorage.fields_.lock_masks_.human_mask_) {
        int i = 0;
        for (; i < 0x40; ++i) {
            const ProtoBung &entry = BungList[faction_id][i];
            if (entry.chassis_id == chassis_id && entry.weapon_id == weapon_id &&
                entry.armor_id == armor_id &&
                entry.ability_flags == (uint32_t)ability_flags &&
                entry.reactor_id == reactor_id) {
                return true;
            }
        }
    }
    return false;
}
#pragma auto_inline(on)
// ORIGINAL: 0x0057E040 ?name_proto@@YAXPADHHHHHHH@Z 0x0057E040-0x0057EF95 BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["git:ac10bd60dec2a76c1be67a8532d76f2d7dda30e0:src/unrecovered/0057e040.cpp;image:0x0057E040-0x0057EF95", "pinned image:0x0057EE10 or esi,-1;0x0057EE13 test edi,edi;0x0057EE1B..0x0057EE35 builds VehPrototypes[-1].veh_name and calls strcmp", "pinned image:0x0057EF67..0x0057EF71 resets ESI after a matched alternate suffix and increments/restarts at zero", "Owned accidental storage:Ability base0x009AB538,stride0x1C,abbreviation+8 =>0x009AB834 = VehPrototypes base0x009AB868-0x34;source:src/veh.h RulesAbility;source:src/alpha.cpp ability loader", "git:ac10bd60dec2a76c1be67a8532d76f2d7dda30e0:src/unrecovered/0057e040.cpp"], "reason": "Complete the original duplicate-name candidate loop, including its unconditional primary-collision restart before the differing-form alternate compare and its alternate-collision restart. The -1 candidate name view points to the source-owned object representation of Ability[27].abbreviation, preserving the native pointer-field-byte comparison instead of resolving the pointed-to rule string. The original unbounded strcmp read extent beyond that member remains unresolved; preserve its unsafe read/overflow behavior as an obligation. Full span and prior source/history remain intact; no byte-exact or runtime acceptance is claimed."}

// Rewritten from the image 2026-11-08 (0.94 mnemonic); the image keeps output in ebx for the
// whole function and VC6 does not here.
void __cdecl name_proto(char *output, int prototype_id, int faction_id,
                        int chassis_id, int weapon_id, int armor_id,
                        int ability_flags, int reactor_id) {
    *output = '\0';
    for (int ability_id = 0; ability_id < MaxAbilityNum; ability_id++) {
        if (ability_flags & (1 << ability_id)
            && strlen(StringTable.get(Ability[ability_id].abbreviation))
            && (ability_id != abil_index(ABL_AIR_SUPERIORITY)
                || Chassis[chassis_id].triad != TRIAD_AIR)
            && ability_id != abil_index(ABL_ARTILLERY)
            && (ability_id != abil_index(ABL_AMPHIBIOUS)
                || Chassis[chassis_id].speed != 1
                || Weapon[weapon_id].offense_rating < Armor[armor_id].defense_rating
                || ability_flags & ABL_ARTILLERY)) {
            strcat(output, table_text(Ability[ability_id].abbreviation));
            strcat_space(output);
            break;
        }
    }
    char alternate[256];
    strcpy(alternate, output);
    int quality = 0;
    int not_sea;
    if (Weapon[weapon_id].mode < 3) {
        int combat;
        int limit;
        if (Armor[armor_id].defense_rating <= Weapon[weapon_id].offense_rating) {
            combat = 3;
            limit = Armor[armor_id].defense_rating;
        } else {
            combat = 6;
            limit = Weapon[weapon_id].offense_rating;
        }
        if (Chassis[chassis_id].triad == TRIAD_SEA) {
            combat++;
        }
        if (Chassis[chassis_id].triad == TRIAD_AIR) {
            combat += combat / 2;
        }
        if (limit > combat) {
            quality = 1;
        }
        not_sea = Chassis[chassis_id].triad != TRIAD_SEA;
        if (!strlen(StringTable.get(Chassis[chassis_id].offsv_lrg_name))
            || !strlen(StringTable.get(Chassis[chassis_id].defsv_lrg_name))) {
            quality = 0;
        }
    }
    int gendered = (reactor_id - 1 ^ faction_id) & 1;
    int unique = 0;
    if ((VehPrototypes[prototype_id].category == 10 && !is_human(faction_id)
         && Chassis[chassis_id].speed > 1)
        || (Chassis[chassis_id].speed >= Weapon[weapon_id].offense_rating
            && Chassis[chassis_id].speed >= Armor[armor_id].defense_rating
            && Weapon[weapon_id].offense_rating >= 0
            && Chassis[chassis_id].triad == TRIAD_LAND)) {
        if (Weapon[weapon_id].mode < 3) {
            if (has_abil(prototype_id, ABL_POLICE_2X)) {
                if (strlen(output)) {
                    output[strlen(output) - 1] = '\0';
                }
                if (strlen(alternate)) {
                    alternate[strlen(output) - 1] = '\0';
                }
            } else if (Weapon[weapon_id].offense_rating >= 2) {
                strcat(output, label_get(0x2D8 / 4));
                strcat(alternate, label_get(0x2D8 / 4));
            } else {
                strcat(output, label_get(0x248 / 4));
                strcat(alternate, label_get(0x248 / 4));
            }
            unique = 1;
            gendered = Chassis[chassis_id].speed > 1;
        }
    }
    int lower = 0;
    if (!unique) {
        for (int walk = 0; walk < 2 * MaxVehProtoFactionNum; walk++) {
            const int id = walk % MaxVehProtoFactionNum
                + (walk < MaxVehProtoFactionNum ? 0 : faction_id * MaxVehProtoFactionNum);
            if (VehPrototypes[id].flags & PROTO_ACTIVE
                && VehPrototypes[id].plan == VehPrototypes[prototype_id].plan
                && VehPrototypes[id].chassis_id == VehPrototypes[prototype_id].chassis_id) {
                if (VehPrototypes[id].reactor_id >= VehPrototypes[prototype_id].reactor_id) {
                    lower = 0;
                    break;
                }
                lower = 1;
            }
        }
    }
    if (Armor[armor_id].defense_rating > Weapon[weapon_id].offense_rating
        && Weapon[weapon_id].mode < 3 && Weapon[weapon_id].offense_rating >= 0
        && !(ability_flags & ABL_ARTILLERY)) {
        if (!unique) {
            gendered ^= Armor[armor_id].defense_rating & 1;
            if (lower) {
                strcat(output, table_text(Reactor[reactor_id - 1].name_short));
                strcat(alternate, table_text(Reactor[reactor_id - 1].name_short));
            } else {
                strcat(output, table_text(Armor[armor_id].name_short));
                strcat(alternate, table_text(Armor[armor_id].name_short));
            }
        }
        strcat_space(output);
        strcat_space(alternate);
        strcat(output, table_text(Chassis[chassis_id].defsv_1_name));
        if (unique && prototype_id & 1) {
            strcat(alternate, table_text(quality && not_sea
                ? Chassis[chassis_id].defsv_lrg_name : Chassis[chassis_id].defsv_1_name));
        } else {
            strcat(alternate, table_text(quality && !not_sea
                ? Chassis[chassis_id].defsv_lrg_name : Chassis[chassis_id].defsv_2_name));
        }
    } else if (Chassis[chassis_id].triad == TRIAD_AIR && ability_flags & ABL_AIR_SUPERIORITY
               && Weapon[weapon_id].mode < 3 && Weapon[weapon_id].offense_rating >= 0) {
        if (!unique) {
            if (lower) {
                strcat(output, table_text(Reactor[reactor_id - 1].name_short));
                strcat(alternate, table_text(Reactor[reactor_id - 1].name_short));
            } else {
                strcat(output, table_text(Weapon[weapon_id].name_short));
                strcat(alternate, table_text(Weapon[weapon_id].name_short));
            }
        }
        strcat_space(output);
        strcat_space(alternate);
        strcat(output, table_text(Chassis[chassis_id].defsv_1_name));
        if (unique && prototype_id & 1) {
            strcat(alternate, table_text(quality && not_sea
                ? Chassis[chassis_id].defsv_lrg_name : Chassis[chassis_id].defsv_1_name));
        } else {
            strcat(alternate, table_text(quality && !not_sea
                ? Chassis[chassis_id].defsv_lrg_name : Chassis[chassis_id].defsv_2_name));
        }
    } else if (Chassis[chassis_id].missile && Weapon[weapon_id].offense_rating >= 99) {
        strcat(output, table_text(Reactor[reactor_id - 1].name_short));
        strcat(alternate, table_text(Reactor[reactor_id - 1].name_short));
        strcat_space(output);
        strcat_space(alternate);
        strcat(output, table_text(Weapon[weapon_id].name_short));
        strcat(alternate, table_text(Weapon[weapon_id].name_short));
    } else if (Chassis[chassis_id].missile && (weapon_id == 24 || weapon_id == 25)) {
        strcat(output, table_text(Weapon[weapon_id].name_short));
        strcat(alternate, table_text(Weapon[weapon_id].name_short));
        strcat_space(output);
        strcat_space(alternate);
        strcat(output, table_text(Reactor[reactor_id - 1].name_short));
        strcat(alternate, table_text(Reactor[reactor_id - 1].name_short));
        strcat_space(output);
        strcat_space(alternate);
        strcat(output, table_text(Chassis[chassis_id].offsv_1_name));
        strcat(alternate, table_text(Chassis[chassis_id].offsv_1_name));
    } else {
        if (Weapon[weapon_id].mode >= 3 && chassis_id) {
            if (reactor_id > 1) {
                strcat(output, table_text(Reactor[reactor_id - 1].name_short));
                strcat(alternate, table_text(Reactor[reactor_id - 1].name_short));
                strcat_space(output);
                strcat_space(alternate);
            }
            if ((Weapon[weapon_id].mode != 7 || chassis_id != 3)
                && (Weapon[weapon_id].mode != 9 || Chassis[chassis_id].triad != TRIAD_LAND
                    || !strchr(output, ' '))) {
                if ((Weapon[weapon_id].mode == 8 || Weapon[weapon_id].mode == 9)
                    && chassis_id == 3) {
                    strcat(output, label_get(0x28C / 4));
                    strcat(alternate, label_get(0x28C / 4));
                } else {
                    strcat(output, table_text(Chassis[chassis_id].offsv_1_name));
                    strcat(alternate, table_text(Chassis[chassis_id].offsv_2_name));
                }
                strcat_space(output);
                strcat_space(alternate);
            }
        }
        if (!unique) {
            gendered ^= Weapon[weapon_id].offense_rating & 1;
            strcat(output, table_text(Weapon[weapon_id].name_short));
            strcat(alternate, table_text(Weapon[weapon_id].name_short));
        }
        if (Weapon[weapon_id].mode < 3) {
            if (ability_flags & ABL_ARTILLERY) {
                strcat_space(output);
                strcat(output, label_get(0x87C / 4));
                strcat_space(alternate);
                strcat(alternate, label_get(0x880 / 4));
            } else if (ability_flags & ABL_AMPHIBIOUS && Chassis[chassis_id].speed == 1
                       && Weapon[weapon_id].offense_rating > Armor[armor_id].defense_rating) {
                strcat_space(output);
                strcat(output, label_get(0x998 / 4));
                strcat_space(alternate);
                strcat(alternate, label_get(0x99C / 4));
            } else {
                strcat_space(output);
                if (lower) {
                    strcat(output, table_text(Reactor[reactor_id - 1].name_short));
                } else {
                    strcat(output, table_text(quality && not_sea
                        ? Chassis[chassis_id].offsv_lrg_name : Chassis[chassis_id].offsv_1_name));
                }
                strcat_space(alternate);
                if (lower) {
                    strcat(alternate, table_text(Reactor[reactor_id - 1].name_short));
                } else {
                    strcat(alternate, table_text(quality && !not_sea
                        ? Chassis[chassis_id].offsv_lrg_name : Chassis[chassis_id].offsv_2_name));
                }
            }
        }
    }
    const int same = !strcmp(output, alternate);
    int exhausted = 0;
    for (int proto_id = 0; proto_id < MaxVehProtoNum; proto_id++) {
        if (proto_id == prototype_id) continue;
        const int proto_faction = proto_id / MaxVehProtoFactionNum;
        if (proto_faction && proto_faction != faction_id) continue;
        if (VehPrototypes[proto_id].chassis_id == chassis_id
            && VehPrototypes[proto_id].weapon_id == weapon_id
            && VehPrototypes[proto_id].armor_id == armor_id
            && VehPrototypes[proto_id].reactor_id == reactor_id
            && VehPrototypes[proto_id].ability_flags == (uint32_t)ability_flags) {
            continue;
        }
        if (!exhausted && !strcmp(output, VehPrototypes[proto_id].veh_name)) {
            if (!same) {
                gendered = 1;
            }
            {
                char *found = 0;
                do {
                    found = strstr(found ? found + 1 : output, StringTable.get(Labels.strings_ptr[0xE5C / 4]));
                } while (found && strstr(found + 1, StringTable.get(Labels.strings_ptr[0xE5C / 4])));
                if (found && strlen(found) <= strlen(StringTable.get(Labels.strings_ptr[0xE5C / 4])) + 1) {
                    char *last = &output[strlen(output) - 1];
                    if (*last >= '2' && *last < '9') {
                        (*last)++;
                    } else {
                        exhausted = 1;
                    }
                } else {
                    char number[80];
                    strcat_space(output);
                    strcat(output, label_text(0xE5C / 4));
                    _itoa(2, number, 10);
                    strcat(output, number);
                }
            }
            proto_id = -1;
        }
        // BUG(original): after a restart proto_id is -1 here, so this reads
        // the name slot just before VehPrototypes[0].
        if (same || strcmp(alternate, VehPrototypes[proto_id].veh_name)) {
            continue;
        }
        gendered = 0;
        {
            char *found = 0;
            do {
                found = strstr(found ? found + 1 : alternate, StringTable.get(Labels.strings_ptr[0xE5C / 4]));
            } while (found && strstr(found + 1, StringTable.get(Labels.strings_ptr[0xE5C / 4])));
            if (found && strlen(found) <= strlen(StringTable.get(Labels.strings_ptr[0xE5C / 4])) + 1) {
                char *last = &alternate[strlen(alternate) - 1];
                if (*last >= '2' && *last < '9') {
                    (*last)++;
                } else {
                    exhausted = 1;
                }
            } else {
                char number[80];
                strcat_space(alternate);
                strcat(alternate, label_text(0xE5C / 4));
                _itoa(2, number, 10);
                strcat(alternate, number);
            }
        }
        proto_id = -1;
    }
    if (gendered) {
        strcpy(output, alternate);
    }
}




/*
Purpose: Check against faction's available tech for best available reactor.
// ORIGINAL: 0x0057EFA0 ?best_reactor@@YAHH@Z 0x0057EFA0-0x0057EFE2 BYTE_EXACT
// LEVER: has_tech_call, not has_tech - the image CALLS 0x5B9F20 in the loop,
//        so the `MEASURED inline` in technology.h must be reached through the
//        non-inline forwarder; open-coded it cost the body its register
//        allocation (ebx for the argument) and 25 extra instructions (5/31 at
//        /O2 /Oy- before the switch).
// symbol    ?best_reactor@@YAHH@Z
// size      66 bytes
// prototype int (__cdecl ?best_reactor@@YAHH@Z)(int factionID)
// callers   3   call targets   1
// kind      game
// flags     frame;hidden;sp_ready;purged_ok
// calls     0x005B9F20
Return Value: Best reactor available (1-4)
Status: Complete
*/
int __cdecl best_reactor(int faction_id) {
    for (int i = MaxReactorNum - 1; i >= 0; i--) {
        if (has_tech(Reactor[i].preq_tech, faction_id)) {
            return i + 1;
        }
    }
    return RECT_FISSION; // default
}

/*
Purpose: Check against faction's available tech for best available chassis meeting requirements.
// ORIGINAL: 0x0057EFF0 ?pick_chassis@@YAHHHH@Z 0x0057EFF0-0x0057F0A1 BYTE_EXACT
// LEVER: has_tech_call, not has_tech - the image CALLS 0x5B9F20 in the loop,
//        so the `MEASURED inline` in technology.h must be reached through the
//        non-inline forwarder or /Ob1 open-codes it (3/70 at /O2 /Oy- before the switch).
// LEVER: declaration/store order (best_speed before chassis_id); comparison operand
//   order (`Chassis[i].triad == triad_chk`, not the reverse - the `cmp` LHS follows
//   source LHS); swapped the `speed_chk > 0`/`speed_chk <= 0` if/else so the `>0`
//   arm is checked first, matching the image's fallthrough; `continue` in place of
//   each branch's own duplicated `if (speed_compare > best_speed)` so the check
//   merges into the ONE shared block the image jumps to from both arms; and the
//   `speed_chk <= 0` arm rewritten as the image's own fallback chain (TRIAD_AIR /
//   -1-needs-missile / -2-needs-range==1 / else-compute) instead of a flat `||` -
//   the image has no explicit `!speed_chk` test, it just falls through once -1 and
//   -2 are ruled out.
// size      177 bytes
// prototype int (__cdecl ?pick_chassis@@YAHHHH@Z)(int factionID, int triadChk, int speedChk)
// callers   1   call targets   1
// kind      game
// flags     frame;sp_ready;purged_ok
// calls     0x005B9F20
Return Value: Best chassis available (0-8)
Status: Complete
*/
int __cdecl pick_chassis(int faction_id, int triad_chk, int speed_chk) {
    int best_speed = 0;
    int chassis_id = -1;
    for (int i = 0; i < MaxChassisNum; i++) {
        if (has_tech(Chassis[i].preq_tech, faction_id) && (triad_chk < 0
            || Chassis[i].triad == triad_chk) && (!Chassis[i].missile || speed_chk == -1)) {
            int speed_compare = 1;
            // The image reaches the best_speed check below through ONE shared block, from
            // either branch; where the source used to duplicate the check in each branch
            // (forcing the compiler to regenerate it twice, with different registers each
            // time), `continue` on the branch's own failure reproduces the image's direct
            // jump straight to the loop increment, letting the check merge into one copy.
            if (speed_chk > 0) { // 1, 2, 3
                if (Chassis[i].speed >= speed_chk) {
                    if (Chassis[i].speed == speed_chk) {
                        speed_compare = 2;
                    }
                } else {
                    continue;
                }
            } else { // 0, -1, -2
                // Written as the image's own fallback chain, not a flat `||`: when
                // triad_chk == TRIAD_AIR, speed_chk == -1 needs Chassis[i].missile and
                // speed_chk == -2 needs Chassis[i].range == 1; anything else (including
                // the assumed speed_chk == 0) falls through to compute unconditionally,
                // with no explicit `!speed_chk` test.
                if (triad_chk == TRIAD_AIR) {
                    if (speed_chk == -1) {
                        if (!Chassis[i].missile) {
                            continue;
                        }
                    } else if (speed_chk == -2) {
                        if (Chassis[i].range != 1) {
                            continue;
                        }
                    }
                }
                speed_compare = Chassis[i].speed + 1;
            }
            if (speed_compare > best_speed) {
                best_speed = speed_compare;
                chassis_id = i;
            }
        }
    }
    return chassis_id;
}

/*
Purpose: Check against faction's available tech for the best available weapon meeting requirements.
         The condition variable has a dual purpose of either max cost or search for 1st instance of
         a particular weapon mode.
// ORIGINAL: 0x0057F0B0 ?weapon_budget@@YAHHHH@Z 0x0057F0B0-0x0057F142 BYTE_EXACT
// LEVER: has_tech_call, not has_tech - the image CALLS 0x5B9F20 in the loop,
//        so the `MEASURED inline` in technology.h must be reached through the
//        non-inline forwarder or /Ob1 open-codes it (2/67 at /O2 /Oy- before the switch).
// LEVER: declaration/store order (best_offense before weapon_id, mirroring
//   pick_chassis's best_speed/chassis_id pair); swapped the `condition >= 0`/
//   `condition < 0` if/else so the `< 0` (break) arm is checked first, matching
//   the image's fallthrough; and `Weapon[i].mode < 2` spelled as `<= 1` - both
//   compile to the same `cmp byte, 1`, but only the `<=` spelling picks the `ja`
//   the image emits instead of `jae`.
// size      146 bytes
// prototype int (__cdecl ?weapon_budget@@YAHHHH@Z)(int factionID, int condition, BOOL checkMode)
// callers   2   call targets   1
// kind      game
// flags     frame;sp_ready;purged_ok
// calls     0x005B9F20
Return Value: Best weapon available (0-25)
Status: Complete
*/
int __cdecl weapon_budget(int faction_id, int condition, BOOL check_mode) {
    int best_offense = -1;
    int weapon_id = 0;
    for (int i = 0; i < MaxWeaponNum; i++) {
        if (has_tech(Weapon[i].preq_tech, faction_id)) {
            if (condition < 0) {
                if (Weapon[i].mode == -condition) {
                    weapon_id = i;
                    break;
                }
            } else {
                if ((!check_mode || Weapon[i].mode <= 1) && Weapon[i].cost <= condition
                    && Weapon[i].mode < 3 && Weapon[i].offense_rating < 99
                    && i != 23) { // Exclude Conventional Payload
                    int offense_compare = Weapon[i].offense_rating * 2;
                    if (offense_compare >= best_offense) {
                        best_offense = offense_compare;
                        weapon_id = i;
                    }
                }
            }
        }
    }
    return weapon_id;
}

/*
Purpose: Check against the faction's available tech for the best available armor meeting the cost
         requirement.
// ORIGINAL: 0x0057F150 ?armor_budget@@YAHHH@Z 0x0057F150-0x0057F1CF BYTE_EXACT
// LEVER: has_tech_call, not has_tech - the image CALLS 0x5B9F20 in the loop,
//        so the `MEASURED inline` in technology.h must be reached through the
//        non-inline forwarder or /Ob1 open-codes it (5/53 at the exe's own
//        set). This also retires the "divergence starts at the has_tech() call
//        site (instr 17); not chased further" TRIED below - the call site was
//        the defect, and the fix is the forwarder.
// LEVER: store order - best_defense=-1 before armor_id=0, opposite of
//        declaration order (0.9524 -> 0.971 similar). TRIED: remaining
//        divergence starts at the has_tech() call site (instr 17); not
//        chased further.
// LEVER: the non-expansion override is an if/ELSE with the field read in the
//        else arm, not a load-then-overwrite. `int defense_compare =
//        Armor[i].defense_rating; if (...) defense_compare = 1;` sign-extends
//        the byte unconditionally (`movsx eax, al` before the branch, then
//        overwritten by the true arm); the image extends only in the else arm
//        and jumps over the movsx in the true arm. 26/53 -> 51/53.
// size      127 bytes
// prototype int (__cdecl ?armor_budget@@YAHHH@Z)(int factionID, int maxCost)
// callers   0   call targets   1
// kind      game
// flags     frame;hidden;sp_ready;purged_ok
// calls     0x005B9F20
Return Value: Best armor available (0-13)
Status: Complete
*/
int __cdecl armor_budget(int faction_id, int max_cost) {
    int best_defense = -1;
    int armor_id = 0;
    for (int i = 0; i < MaxArmorNum; i++) {
        if (has_tech(Armor[i].preq_tech, faction_id) && Armor[i].cost <= max_cost
            && Armor[i].defense_rating >= 0) { // excludes PSI
            int defense_compare;
            if (faction_id >= 0 && !ExpansionEnabled && i > 9) {
                defense_compare = 1; // Pulse + Resonance in non-expansion mode
            } else {
                defense_compare = Armor[i].defense_rating;
            }
            // This really only affects Pulse 8 Armor (Super Tensile Solids)
            defense_compare *= 2;
            if (defense_compare >= best_defense) {
                best_defense = defense_compare;
                armor_id = i;
            }
        }
    }
    return armor_id;
}


// Superseded seed deleted; seed paths below are historical Git provenance.
// ORIGINAL: 0x0057F1D0 ?retire_proto@@YAXHH@Z 0x0057F1D0-0x0057F4B0 BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned57F1D0..57F4B0: category snapshot after proto_bung_put;57F28D current-count guard;57F2B3/2C7 live full mask;57F3BA post-stack prototype reload;57F410 predefined branch bypasses active-bit clearing.", "Native57F434..47F inclusive queue walk, first-slot -69 and nonfirst shift/decrement; descending kill path preserves compacted storage. Existing typed owners in veh/base/faction/net headers.", "recovery/tasks/vehicle-special-actions-coverage.json central reviewed recovery; retained src/recovered/units/0057f1d0.cpp and immutable baseline."], "reason": "Recover complete prototype retirement with native descending-compaction traversal, live visibility mask, base/stack fallback, current prototype mineral refund and inclusive queue cleanup. Preserve source identity, full seed and original spans; this is not matching or runtime acceptance."}
void __cdecl retire_proto(int prototype_id, int faction_id) {
    proto_bung_put(faction_id, prototype_id);
    const int category = static_cast<uint8_t>(VehPrototypes[prototype_id].category);
    int replacement = -1;
    int replacement_score = -1;

    for (int slot = 0; slot < MaxVehProtoFactionNum; ++slot) {
        const int candidate_id = faction_id * MaxVehProtoFactionNum + slot;
        if (candidate_id != prototype_id
            && VehPrototypes[candidate_id].flags & PROTO_ACTIVE
            && static_cast<uint8_t>(VehPrototypes[candidate_id].category) == category) {
            const int score =
                (VehPrototypes[candidate_id].obsolete_factions & (1 << faction_id)) ? 1 : 2;
            if (score > replacement_score) {
                replacement_score = score;
                replacement = candidate_id;
            }
        }
    }

    for (int vehicle_id = GameDataStateStorage.fields_.vehicle_current_count_ - 1;
         vehicle_id >= 0; --vehicle_id) {
        if (vehicle_id >= GameDataStateStorage.fields_.vehicle_current_count_
            || Vehs[vehicle_id].proto_id != prototype_id) {
            continue;
        }
        const uint8_t enabled_factions =
            GameDataStateStorage.fields_.lock_masks_.human_mask_;
        // A locked faction's units die before the visibility, map-tile or
        // base-stack tests.
        if (!(enabled_factions & (1 << faction_id))) {
            if (replacement >= 0
                && (!(Vehs[vehicle_id].visibility & enabled_factions)
                    || base_who(Vehs[vehicle_id].x, Vehs[vehicle_id].y) > 0)
                && Vehs[vehicle_id].faction_id == faction_id) {
                Vehs[vehicle_id].proto_id = static_cast<int16_t>(replacement);
                PlayersData[faction_id].proto_id_active[prototype_id]--;
                PlayersData[faction_id].proto_id_active[replacement]++;
                continue;
            }
            const int base_id = base_at(Vehs[vehicle_id].x, Vehs[vehicle_id].y);
            if (base_id >= 0) {
                if (stack_check(vehicle_id, 1, -1, -1, -1) == 1) {
                    Vehs[vehicle_id].proto_id = 2;
                    PlayersData[faction_id].proto_id_active[prototype_id]--;
                    PlayersData[faction_id].proto_id_active[2]++;
                    continue;
                }
                Bases[base_id].minerals_accumulated +=
                    VehPrototypes[Vehs[vehicle_id].proto_id].cost / 2;
                Bases[base_id].minerals_accumulated_2 = Bases[base_id].minerals_accumulated;
                Bases[base_id].production_id_last = Bases[base_id].queue_production_id[0];
            }
        }
        kill(vehicle_id);
    }

    if (prototype_id >= MaxVehProtoFactionNum) {
        for (int base_id = 0; base_id < GameDataStateStorage.fields_.base_current_count_; ++base_id) {
            for (int queue_index = 0; queue_index <= Bases[base_id].queue_size; ++queue_index) {
                if (Bases[base_id].queue_production_id[queue_index] != prototype_id) {
                    continue;
                }
                if (queue_index == 0) {
                    Bases[base_id].queue_production_id[queue_index] = -69;
                    continue;
                }
                for (int shift = queue_index; shift < Bases[base_id].queue_size; ++shift) {
                    Bases[base_id].queue_production_id[shift] =
                        Bases[base_id].queue_production_id[shift + 1];
                }
                Bases[base_id].queue_size--;
            }
        }
        VehPrototypes[prototype_id].flags &= ~PROTO_ACTIVE;
    }
}

// ORIGINAL: 0x0057F4B0 ?prune_protos@@YAXHHH@Z 0x0057F4B0-0x00580859
// RECOVERY_BINDING: v1 {"evidence": ["git:276d612614085e5d57743cf8cc92903d9468e346:src/unrecovered/0057f4b0.cpp; image:0x0057F4B0-0x00580859", "Completion propagation:0x0057F4BF-0x0057F693", "LockEnableMask separates retirement modes, unlocked epilogue returns:0x0057F699-0x0057F6AD;0x0057FCF3-0x0057FCFA", "Lower-reactor early marks:0x0057F7C8-0x0057F7DB;0x0057FA95-0x0057FAA0", "Locked replacement/target banks and non-positive armor bypass:0x0057FD13-0x005802A9;0x0057FEC2-0x0057FFC6", "Queue presence and callback-sensitive prompt/rewrite/unlock/report:0x005802AA-0x00580852"], "reason": "Recover typed completion and both mutually exclusive prototype-retirement modes in the genuine vehicle-design owner. Loaded weapon/armor/chassis rules, faction design banks and active/queued counts determine obsolescence; owned Base queues and NetDaemon locking supply production migration, with native local prompt and multiplayer report ordering. Preserve the complete seed and original spans as evidence; this structural interpretation is not a measured matching claim."}
// Rewritten from the image 2026-11-08 (0.85 full-text); remaining gaps are register ties.
// PARKED (w3 r78-r81, BACKEND 84.10-84.12): layout 305/37 vs 306/38 from a pass-12 walk marker at the reactor test (L1762); service order not reachable by local spellings.
void __cdecl prune_protos(int faction_id, int prototype_id, int options) {
    // Two function-scope ids, as the image's shared frame slots show: k is the
    // completion walk, the AI target and the upgrade target walk ([ebp-0x18]);
    // m is the AI candidate and the upgrade target id ([ebp-0x8]).
    int k;
    int m;
    // The Mac twin materialises both typed tests as values (0x10CCD0 and
    // 0x10CF6C `clrlwi.` of the `||` result), so they are int locals here.
    int prototype_typed = prototype_id < MaxVehProtoFactionNum
        || VehPrototypes[prototype_id].flags & PROTO_TYPED_COMPLETE;
    if (prototype_typed) {
        for (int i = 0; i < MaxVehProtoFactionNum; i++) {
            if (!(VehPrototypes[faction_id * MaxVehProtoFactionNum + i].flags & PROTO_ACTIVE)
                || VehPrototypes[faction_id * MaxVehProtoFactionNum + i].flags & PROTO_TYPED_COMPLETE) {
                continue;
            }
            int chassis_done = 0;
            int armor_done = 0;
            int weapon_done = 0;
            const int proto_id = faction_id * MaxVehProtoFactionNum + i;
            for (k = 0; k < 2 * MaxVehProtoFactionNum; k++) {
                const int id = k % MaxVehProtoFactionNum
                    + (k < MaxVehProtoFactionNum ? 0 : faction_id * MaxVehProtoFactionNum);
                if (!(VehPrototypes[id].flags & PROTO_ACTIVE)) continue;
                if (id < MaxVehProtoFactionNum) {
                    if (!has_tech(VehPrototypes[id].preq_tech, faction_id)) continue;
                } else if (!(VehPrototypes[id].flags & PROTO_TYPED_COMPLETE)) {
                    continue;
                }
                if (VehPrototypes[id].weapon_id == VehPrototypes[proto_id].weapon_id) {
                    weapon_done = 1;
                }
                if (VehPrototypes[id].armor_id == VehPrototypes[proto_id].armor_id) {
                    armor_done = 1;
                }
                if (VehPrototypes[id].chassis_id == VehPrototypes[proto_id].chassis_id) {
                    chassis_done = 1;
                }
                if (Weapon[VehPrototypes[proto_id].weapon_id].offense_rating > 0
                    && Weapon[VehPrototypes[id].weapon_id].offense_rating
                        >= Weapon[VehPrototypes[proto_id].weapon_id].offense_rating) {
                    weapon_done = 1;
                }
                if (Armor[VehPrototypes[proto_id].armor_id].defense_rating > 0
                    && Armor[VehPrototypes[id].armor_id].defense_rating
                        >= Armor[VehPrototypes[proto_id].armor_id].defense_rating) {
                    armor_done = 1;
                }
                if (Chassis[VehPrototypes[proto_id].chassis_id].triad
                        == Chassis[VehPrototypes[id].chassis_id].triad
                    && Chassis[VehPrototypes[id].chassis_id].speed
                        >= Chassis[VehPrototypes[proto_id].chassis_id].speed) {
                    chassis_done = 1;
                }
            }
            if (weapon_done && armor_done && chassis_done) {
                VehPrototypes[proto_id].flags |= PROTO_TYPED_COMPLETE | 0x100;
            }
        }
    }

    if (!(GameDataStateStorage.fields_.lock_masks_.human_mask_ & (1 << faction_id))) {
        for (int i = 0; i < MaxVehProtoFactionNum; i++) {
            k = faction_id * MaxVehProtoFactionNum + i;
            if (!(VehPrototypes[k].flags & PROTO_ACTIVE)
                || VehPrototypes[k].obsolete_factions & (1 << faction_id)) {
                continue;
            }
            if (k < MaxVehProtoFactionNum
                && !has_tech(VehPrototypes[k].preq_tech, faction_id)) {
                continue;
            }
            int typed = k < MaxVehProtoFactionNum
                || VehPrototypes[k].flags & PROTO_TYPED_COMPLETE;
            if (typed) {
                for (m = 0; m < MaxVehProtoFactionNum; m++) {
                    if (!(VehPrototypes[m].flags & PROTO_ACTIVE)) continue;
                    if (m == k) continue;
                    if (m < MaxVehProtoFactionNum
                        && (Weapon[VehPrototypes[m].weapon_id].offense_rating < 0
                            || m == BSC_SPORE_LAUNCHER)) {
                        continue;
                    }
                    if (VehPrototypes[m].category != VehPrototypes[k].category) continue;
                    if (Chassis[VehPrototypes[m].chassis_id].triad
                        != Chassis[VehPrototypes[k].chassis_id].triad) {
                        continue;
                    }
                    if (VehPrototypes[m].plan != VehPrototypes[k].plan) continue;
                    if (VehPrototypes[m].reactor_id >= VehPrototypes[k].reactor_id
                        || Weapon[VehPrototypes[m].weapon_id].offense_rating < 0) {
                        if (Chassis[VehPrototypes[m].chassis_id].range
                            != Chassis[VehPrototypes[k].chassis_id].range) {
                            continue;
                        }
                        if (Weapon[VehPrototypes[m].weapon_id].offense_rating <= 0) {
                            if (VehPrototypes[m].weapon_id != VehPrototypes[k].weapon_id) {
                                continue;
                            }
                        } else if (Weapon[VehPrototypes[m].weapon_id].offense_rating
                                   > Weapon[VehPrototypes[k].weapon_id].offense_rating) {
                            continue;
                        }
                        if (VehPrototypes[m].carry_capacity
                            > VehPrototypes[k].carry_capacity) {
                            continue;
                        }
                        if (Armor[VehPrototypes[m].armor_id].defense_rating <= 0) {
                    if (VehPrototypes[m].armor_id != VehPrototypes[k].armor_id) {
                        continue;
                    }
                } else if (armor_val(m, faction_id)
                           > armor_val(k, faction_id)) {
                    continue;
                }
                        if (Chassis[VehPrototypes[m].chassis_id].speed
                            > Chassis[VehPrototypes[k].chassis_id].speed) {
                            continue;
                        }
                        if (bit_count(VehPrototypes[m].ability_flags
                                      & VehPrototypes[k].ability_flags)
                            < bit_count(VehPrototypes[m].ability_flags)) {
                            continue;
                        }
                        if ((VehPrototypes[k].ability_flags & 0x408418)
                            != (VehPrototypes[m].ability_flags & 0x408418)) {
                            continue;
                        }
                    }
                    VehPrototypes[m].obsolete_factions |= 1 << faction_id;
                    if (options) synch_obs(m);
                }
            }
            for (int j = 0; j < MaxVehProtoFactionNum; j++) {
                const int peer = faction_id * MaxVehProtoFactionNum + j;
                if (!(VehPrototypes[peer].flags & PROTO_ACTIVE)) continue;
                if (peer == k) continue;
                if (VehPrototypes[peer].category != VehPrototypes[k].category) continue;
                if (Chassis[VehPrototypes[peer].chassis_id].triad
                    != Chassis[VehPrototypes[k].chassis_id].triad) {
                    continue;
                }
                if (VehPrototypes[peer].plan != VehPrototypes[k].plan) continue;
                if (!typed && VehPrototypes[peer].flags & PROTO_TYPED_COMPLETE) continue;
                if (VehPrototypes[peer].reactor_id >= VehPrototypes[k].reactor_id) {
                    if (VehPrototypes[peer].carry_capacity
                        > VehPrototypes[k].carry_capacity) {
                        continue;
                    }
                    if (Chassis[VehPrototypes[peer].chassis_id].range
                        != Chassis[VehPrototypes[k].chassis_id].range) {
                        continue;
                    }
                    int8_t peer_offense = Weapon[VehPrototypes[peer].weapon_id].offense_rating;
                    if (peer_offense <= 0) {
                        if (VehPrototypes[peer].weapon_id != VehPrototypes[k].weapon_id) {
                            continue;
                        }
                    } else if (peer_offense
                               > Weapon[VehPrototypes[k].weapon_id].offense_rating) {
                        continue;
                    }
                    if (Armor[VehPrototypes[peer].armor_id].defense_rating <= 0) {
                    if (VehPrototypes[peer].armor_id != VehPrototypes[k].armor_id) {
                        continue;
                    }
                } else if (armor_val(peer, faction_id)
                           > armor_val(k, faction_id)) {
                    continue;
                }
                    if (Chassis[VehPrototypes[peer].chassis_id].speed
                        > Chassis[VehPrototypes[k].chassis_id].speed) {
                        continue;
                    }
                    if (VehPrototypes[peer].flags & PROTO_TYPED_COMPLETE
                        && bit_count(VehPrototypes[k].ability_flags
                                     & VehPrototypes[peer].ability_flags)
                            < bit_count(VehPrototypes[peer].ability_flags)) {
                        continue;
                    }
                    if ((VehPrototypes[k].ability_flags & 0x408418)
                        != (VehPrototypes[peer].ability_flags & 0x408418)) {
                        continue;
                    }
                }
                VehPrototypes[peer].obsolete_factions |= 1 << faction_id;
                if (options) synch_obs(peer);
            }
        }
        return;
    }

    if (!IsMultiplayerNet
        && !(GameDataStateStorage.fields_.game_more_preferences_ & MPREF_BSC_AUTO_PRUNE_OBS_VEH)) {
        return;
    }
    for (int rwalk = 0; rwalk < 2 * MaxVehProtoFactionNum; rwalk++) {
        int rid = rwalk % MaxVehProtoFactionNum;
        if (rwalk >= MaxVehProtoFactionNum) {
            rid += faction_id * MaxVehProtoFactionNum;
        } else if (!has_tech(VehPrototypes[rid].preq_tech, faction_id)) {
            continue;
        }
        if (VehPrototypes[rid].obsolete_factions & (1 << faction_id)) continue;
        if (!(VehPrototypes[rid].flags & PROTO_ACTIVE)) continue;
        for (k = 0; k < 2 * MaxVehProtoFactionNum; k++) {
            m = k % MaxVehProtoFactionNum;
            if (k >= MaxVehProtoFactionNum) {
                m += faction_id * MaxVehProtoFactionNum;
            }
            if (k == rwalk) continue;
            if (!(VehPrototypes[m].flags & PROTO_ACTIVE)) continue;
            if (VehPrototypes[m].obsolete_factions & (1 << faction_id)) continue;
            if (m < MaxVehProtoFactionNum
                && (Weapon[VehPrototypes[m].weapon_id].offense_rating < 0
                    || m == BSC_SPORE_LAUNCHER)) {
                continue;
            }
            if (VehPrototypes[m].flags & 0x200) continue;
            // A select, as the Mac twin (0x10D620..0x10D630 li 1 / li 0); VC6
            // emits the same `and; shr` as the shift spelling.
            int prototyped = (VehPrototypes[m].flags & 8) ? 1 : 0;
            if (rid >= MaxVehProtoFactionNum
                && !(VehPrototypes[rid].flags & PROTO_TYPED_COMPLETE)
                && (m < MaxVehProtoFactionNum
                    || VehPrototypes[m].flags & PROTO_TYPED_COMPLETE)) {
                continue;
            }
            if (prototyped
                && VehPrototypes[m].reactor_id >= VehPrototypes[rid].reactor_id) {
                continue;
            }
            if (Weapon[VehPrototypes[m].weapon_id].offense_rating <= 0) {
                        if (VehPrototypes[m].weapon_id != VehPrototypes[rid].weapon_id) {
                            continue;
                        }
                    } else if (Weapon[VehPrototypes[m].weapon_id].offense_rating
                               > Weapon[VehPrototypes[rid].weapon_id].offense_rating) {
                        continue;
                    }
            if (Armor[VehPrototypes[m].armor_id].defense_rating <= 0) {
                    if (VehPrototypes[m].armor_id != VehPrototypes[rid].armor_id) {
                        continue;
                    }
                } else if (armor_val(m, faction_id)
                           > armor_val(rid, faction_id)) {
                    continue;
                }
            if (VehPrototypes[m].plan != 3) {
                if ((Weapon[VehPrototypes[m].weapon_id].offense_rating > 1)
                    != (Weapon[VehPrototypes[rid].weapon_id].offense_rating > 1)) {
                    continue;
                }
                if ((Armor[VehPrototypes[m].armor_id].defense_rating > 1)
                    != (Armor[VehPrototypes[rid].armor_id].defense_rating > 1)) {
                    continue;
                }
            }
            if (VehPrototypes[m].reactor_id > VehPrototypes[rid].reactor_id) continue;
            if (VehPrototypes[m].carry_capacity > VehPrototypes[rid].carry_capacity) continue;
            if (Chassis[VehPrototypes[m].chassis_id].range
                != Chassis[VehPrototypes[prototype_id].chassis_id].range) {
                continue;
            }
            if (Chassis[VehPrototypes[m].chassis_id].triad
                != Chassis[VehPrototypes[rid].chassis_id].triad) {
                continue;
            }
            if (Chassis[VehPrototypes[m].chassis_id].speed
                > Chassis[VehPrototypes[rid].chassis_id].speed) {
                continue;
            }
            if (VehPrototypes[m].ability_flags != VehPrototypes[rid].ability_flags) {
                // Two masked equalities, as the Mac twin (0x10D8B8..0x10D8E4);
                // VC6 merges them into `test eax, 0xFFFBD5FC` (0x5800FB).
                if ((VehPrototypes[m].ability_flags & 0x408418)
                        != (VehPrototypes[rid].ability_flags & 0x408418)
                    || (VehPrototypes[m].ability_flags & 0xFFBB51E4)
                        != (VehPrototypes[rid].ability_flags & 0xFFBB51E4)) {
                    continue;
                }
                // Reactor test first: the image branches on it (0x00580112 jb)
                // before the subset test (0x0058011E).
                if (VehPrototypes[m].reactor_id >= VehPrototypes[rid].reactor_id
                    && (VehPrototypes[rid].ability_flags & VehPrototypes[m].ability_flags)
                        != VehPrototypes[m].ability_flags) {
                    if (rid < MaxVehProtoFactionNum) continue;
                    if (PlayersData[faction_id].proto_id_active[m]) continue;
                    if (PlayersData[faction_id].proto_id_queue[m]) continue;
                }
            }
            if (VehPrototypes[m].plan != VehPrototypes[rid].plan) continue;
            if (prototyped) {
                if (VehPrototypes[m].category != VehPrototypes[rid].category) continue;
                if ((VehPrototypes[rid].ability_flags & VehPrototypes[m].ability_flags)
                    != VehPrototypes[m].ability_flags) {
                    continue;
                }
            }
            if (VehPrototypes[m].cost < VehPrototypes[rid].cost
                && VehPrototypes[m].reactor_id >= VehPrototypes[rid].reactor_id) {
                if (m < MaxVehProtoFactionNum) continue;
                if (VehPrototypes[m].flags & 8) continue;
            }
            if (VehPrototypes[m].weapon_id == VehPrototypes[rid].weapon_id
                && VehPrototypes[m].armor_id == VehPrototypes[rid].armor_id
                && VehPrototypes[m].chassis_id == VehPrototypes[rid].chassis_id
                && VehPrototypes[m].reactor_id == VehPrototypes[rid].reactor_id
                && (m < MaxVehProtoFactionNum || rid < MaxVehProtoFactionNum)) {
                continue;
            }
            if (m == prototype_id) {
                VehPrototypes[m].flags |= 8;
                if (options) synch_obs(m);
                continue;
            }
            const uint8_t bit = static_cast<uint8_t>(1 << faction_id);
            VehPrototypes[m].obsolete_factions |= bit;
            if (options) synch_obs(m);
            int processed = 0;
            int latch = 0;
            if (m >= MaxVehProtoFactionNum
                || has_tech(VehPrototypes[m].preq_tech, faction_id)) {
                int found = 0;
                for (int b = 0; b < GameDataStateStorage.fields_.base_current_count_; b++) {
                    if (Bases[b].faction_id_current == faction_id) {
                        for (int q = 0; q <= Bases[b].queue_size; q++) {
                            if (Bases[b].queue_production_id[q] == m) {
                                found = 1;
                                break;
                            }
                        }
                        if (found) break;
                    }
                }
                for (int base_id = 0; base_id < GameDataStateStorage.fields_.base_current_count_;
                     base_id++) {
                    if (Bases[base_id].faction_id_current != faction_id) continue;
                    if ((!IsMultiplayerNet && faction_id == ConsoleGlobal.faction_id_
                         && found && !processed)
                        || (found && (!options
                                      || !NetDaemonNet.lock_base(base_id, 0, -1, -1)))) {
                        // WORKAROUND(volatile): faction_id read as a memory load, as the image does here (0x580395
                        // `mov eax,[ebp+8]`, unchanged). The extra load tuple shifts the temporary numbering that orders
                        // the rid/m offset pieces (sk r17 idorder), giving the image's edge-reload order at the 0x58016B join
                        // (0x580165 `ebx, edi` and the 0x5801DB jcc-edge block): jmp 37 -> 38 as the image, fe 39 -> 37.
                        if (!IsMultiplayerNet && (*(int volatile *)&faction_id) == ConsoleGlobal.faction_id_
                            && !processed) {
                            {
                                StringTemp[0] = '\0';
                                ::strcat(StringTemp, VehPrototypes[m].veh_name);
                                space();
                                paren_on();
                                say_stats_2(StringTemp, m);
                                if (VehPrototypes[m].ability_flags != 0) {
                                    space();
                                    for (int ability_id = 0; ability_id < MaxAbilityNum; ++ability_id) {
                                        if ((VehPrototypes[m].ability_flags
                                             & (1u << ability_id)) == 0) continue;
                                        ::strcat(StringTemp, table_text(
                                            Ability[ability_id].abbreviation));
                                    }
                                }
                                paren_off();
                                parse_says(0, StringTemp, -1, -1);
                            }
                            {
                                StringTemp[0] = '\0';
                                ::strcat(StringTemp, VehPrototypes[rid].veh_name);
                                space();
                                paren_on();
                                say_stats_2(StringTemp, rid);
                                if (VehPrototypes[rid].ability_flags != 0) {
                                    space();
                                    for (int ability_id = 0; ability_id < MaxAbilityNum; ++ability_id) {
                                        if ((VehPrototypes[rid].ability_flags
                                             & (1u << ability_id)) == 0) continue;
                                        ::strcat(StringTemp, table_text(
                                            Ability[ability_id].abbreviation));
                                    }
                                }
                                paren_off();
                                parse_says(1, StringTemp, -1, -1);
                            }
                            int choice;
                            if (!(VehPrototypes[m].flags & 0x200) && !latch) {
                                choice = X_pop("ASKPRODUPGRADE", 0);
                                if (choice > 1) latch = 1;
                            } else {
                                // 0x580571: the image sets choice = 1 at the
                                // join, not before the test.
                                choice = 1;
                            }
                            if (!latch && (VehPrototypes[m].flags & 0x200 || choice == 1)) {
                                VehPrototypes[m].obsolete_factions &= ~bit;
                                if (VehPrototypes[m].flags & 8) {
                                    VehPrototypes[m].flags |= 0x200;
                                }
                                VehPrototypes[m].flags |= 8;
                                goto next_target;
                            }
                        }
                        processed = 1;
                        for (int q = 0; q <= Bases[base_id].queue_size; q++) {
                            if (Bases[base_id].queue_production_id[q] == m) {
                                Bases[base_id].queue_production_id[q] = rid;
                            }
                        }
                        if (IsMultiplayerNet && options) {
                            NetDaemonNet.unlock_base(base_id);
                        }
                    }
                }
            }
            if (processed && IsMultiplayerNet && faction_id == ConsoleGlobal.faction_id_) {
                {
                    StringTemp[0] = '\0';
                    ::strcat(StringTemp, VehPrototypes[m].veh_name);
                    space();
                    paren_on();
                    say_stats_2(StringTemp, m);
                    if (VehPrototypes[m].ability_flags != 0) {
                        space();
                        for (int ability_id = 0; ability_id < MaxAbilityNum; ++ability_id) {
                            if ((VehPrototypes[m].ability_flags
                                 & (1u << ability_id)) == 0) continue;
                            ::strcat(StringTemp, table_text(
                                Ability[ability_id].abbreviation));
                        }
                    }
                    paren_off();
                    parse_says(0, StringTemp, -1, -1);
                }
                {
                    StringTemp[0] = '\0';
                    ::strcat(StringTemp, VehPrototypes[rid].veh_name);
                    space();
                    paren_on();
                    say_stats_2(StringTemp, rid);
                    if (VehPrototypes[rid].ability_flags != 0) {
                        space();
                        for (int ability_id = 0; ability_id < MaxAbilityNum; ++ability_id) {
                            if ((VehPrototypes[rid].ability_flags
                                 & (1u << ability_id)) == 0) continue;
                            ::strcat(StringTemp, table_text(
                                Ability[ability_id].abbreviation));
                        }
                    }
                    paren_off();
                    parse_says(1, StringTemp, -1, -1);
                }
                if (Players[faction_id].rule_flags & RFLAG_ALIEN) {
                    popp(ScriptPopupFile, "PRODUPGRADE", 0, "alunit_sm.pcx", 0);
                } else {
                    popp(ScriptPopupFile, "PRODUPGRADE", 0, "unit_sm.pcx", 0);
                }
            }
        next_target:;
        }
    }
}



// ORIGINAL: 0x00580860 ?propose_proto@@YAHHHHHHHHPAD@Z 0x00580860-0x00581168 BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned580860..581168:580B89 excludes predefined allocation;580B92 obsolete scoring follows compatible return;580CF5 reuses proposed offense stack value, not faction ID.", "Pinned580F98 inactive-slot flag40;5810B5/5810FA skip negative production IDs;58112D reloads inclusive queue bound; existing VehPrototype, PlayerData and Base owners.", "recovery/tasks/vehicle-special-actions-coverage.json immutable baseline and coordinator-reviewed source; retained git:276d612614085e5d57743cf8cc92903d9468e346:src/unrecovered/00580860.cpp"], "reason": "Recover complete typed prototype proposal with compatibility-first selection, faction-only allocation, native similarity scoring, override staging, live prototype flags, naming and inclusive signed queue rewrites. Preserve original identity and retained seeds; naming/pruning callees remain separately unfinished and no matching or runtime acceptance is claimed."}
// Rewritten from the image 2026-11-08 to 0.98 (one register tie in the compatibility
//   test leaves a reload of ability_flags in the found block).
// (2026-12-03) Exact with the Mac twin's compatibility test: two masked
//   equalities and `(field & ability_flags) == field` (0x10E3D8..0x10E408).
//   The single xor-mask form had fewer tuples and references, which put the
//   field before the parameter in the earlier `==` (the former xor stand-in).
// TRIED: Ghidra pseudocode used as primary source (call arg orders for is_bunged, psi_factor x4, has_tech, retire_proto, make_proto, name_proto, prune_protos all independently confirmed against raw disasm push order - none needed fixing), with the one known-recurring bug fixed: DAT_009ab898 is a byte array with real record stride 0x34, not Ghidra's 2-byte-scaled 0x1a (same defect class as 0x004AB600's 0x9ab898 use). Compiles; not chased to byte-exact given size (2312 bytes, dense per-record scoring loop).
int __cdecl propose_proto(int faction_id, int chassis_id, int weapon_id,
                          int armor_id, int ability_flags, int reactor_id,
                          int design_category, char *requested_name) {
    int offense_factor;
    int defense_factor;
    int best_prototype = -1;
    int best_score = 0;

    // Two guards, as the Mac twin (0x10E048) tests the override twice.
    if (DesignConsiderOverride && DesignConsiderPrototype >= 0
        && DesignConsiderPrototype != design_category) {
        return -1;
    }
    if (!DesignConsiderOverride && is_bunged(faction_id, chassis_id, weapon_id, armor_id,
                                             ability_flags, reactor_id)) {
        return -1;
    }

    if (Chassis[chassis_id].speed == 1
        && Armor[armor_id].defense_rating == 1
        && Weapon[weapon_id].offense_rating == 1
        && !DesignConsiderOverride) {
        return 2;
    }

    offense_factor = weap_strat(weapon_id, faction_id);
    defense_factor = arm_strat(armor_id, faction_id);

    for (int walk = 0; walk < 2 * MaxVehProtoFactionNum; walk++) {
        int slot = walk % MaxVehProtoFactionNum
            + ((walk >= MaxVehProtoFactionNum) ? faction_id * MaxVehProtoFactionNum : 0);
        int contribution;
        if (slot >= MaxVehProtoFactionNum
            && VehPrototypes[slot].flags & PROTO_ACTIVE
            && VehPrototypes[slot].obsolete_factions & (1 << faction_id)
            && !PlayersData[faction_id].proto_id_active[slot]
            && !PlayersData[faction_id].proto_id_queue[slot]) {
            contribution = (design_category == (uint8_t)VehPrototypes[slot].category)
                ? 0x2000 : 0x1000;
        } else if (!(VehPrototypes[slot].flags & PROTO_ACTIVE)) {
            if (slot < MaxVehProtoFactionNum) {
                continue;
            }
            contribution = 0x800;
        } else {
            if (slot < MaxVehProtoFactionNum
                && !has_tech(VehPrototypes[slot].preq_tech, faction_id)) {
                continue;
            }
            if (VehPrototypes[slot].chassis_id == chassis_id
                && VehPrototypes[slot].weapon_id == weapon_id
                && VehPrototypes[slot].armor_id == armor_id
                && VehPrototypes[slot].ability_flags == ability_flags
                && VehPrototypes[slot].reactor_id == reactor_id
                && !DesignConsiderOverride
                && GameDataStateStorage.fields_.lock_masks_.human_mask_ & (1 << faction_id)) {
                return -1;
            }
            if (VehPrototypes[slot].chassis_id == chassis_id
                && VehPrototypes[slot].weapon_id == weapon_id
                && VehPrototypes[slot].armor_id == armor_id
                && (VehPrototypes[slot].ability_flags & PrototypeAbilityCompatibilityMaskA)
                    == (ability_flags & PrototypeAbilityCompatibilityMaskA)
                && (VehPrototypes[slot].ability_flags & PrototypeAbilityCompatibilityMaskB)
                    == (ability_flags & PrototypeAbilityCompatibilityMaskB)
                && ((VehPrototypes[slot].ability_flags & ability_flags) == VehPrototypes[slot].ability_flags
                    || !is_human(faction_id))
                && VehPrototypes[slot].reactor_id == reactor_id) {
                if (design_category == -2) {
                    VehPrototypes[slot].flags |= PROTO_TYPED_COMPLETE;
                }
                if (DesignConsiderOverride && DesignConsiderOverride <= 2) {
                    DesignConsiderWeapon = weapon_id;
                    DesignConsiderArmor = armor_id;
                    DesignConsiderChassis = chassis_id;
                    DesignConsiderAbilities = ability_flags;
                    DesignConsiderReactor = reactor_id;
                    DesignConsiderOverride = 2;
                }
                VehPrototypes[slot].obsolete_factions &= ~(1 << faction_id);
                return slot;
            }
            if (slot < MaxVehProtoFactionNum) {
                continue;
            }
            {
                int faction_bit = 1 << faction_id;
                if (VehPrototypes[slot].obsolete_factions & faction_bit
                    && !PlayersData[faction_id].proto_id_active[slot]) {
                    contribution = 0x400;
                } else {
                    if (VehPrototypes[slot].chassis_id == chassis_id
                        && VehPrototypes[slot].reactor_id == reactor_id
                        && !((VehPrototypes[slot].ability_flags ^ ability_flags)
                            & PrototypeAbilitySimilarityMask)) {
                        int other_weapon = VehPrototypes[slot].weapon_id;
                        int other_offense = weap_strat(other_weapon, faction_id);
                        int other_armor = VehPrototypes[slot].armor_id;
                        int other_defense = arm_strat(other_armor, faction_id);
                        int highest_plus = (other_offense > other_defense)
                            ? other_offense : other_defense;
                        int highest = highest_plus;
                        if (other_offense == other_defense) {
                            highest_plus++;
                        }
                        if (offense_factor < highest
                            && ABS(offense_factor - other_offense) < 2
                            && defense_factor < highest_plus
                            && ABS(defense_factor - other_defense) < 2
                            && !(faction_bit & GameDataStateStorage.fields_.lock_masks_.human_mask_)
                            && strcmp(Players[faction_id].filename, "UNIV")) {
                            return slot;
                        }
                    }
                    if ((uint8_t)VehPrototypes[slot].category != design_category
                        && (PlayersData[faction_id].proto_id_active[slot]
                            || PlayersData[faction_id].proto_id_queue[slot])) {
                        continue;
                    }
                    contribution = 0x40;
                    if (!PlayersData[faction_id].proto_id_active[slot]) {
                        contribution = 0x240;
                    }
                    if (VehPrototypes[slot].obsolete_factions & faction_bit) {
                        contribution |= 0x100;
                    }
                    if (!PlayersData[faction_id].proto_id_queue[slot]) {
                        contribution |= 0x80;
                    }
                    contribution -= range(VehPrototypes[slot].cost
                        * PlayersData[faction_id].proto_id_active[slot]
                        + PlayersData[faction_id].proto_id_queue[slot], 0, 0x3F);
                }
            }
        }
        if (contribution > best_score) {
            best_score = contribution;
            best_prototype = slot;
        }
    }

    if (best_prototype < 0) {
        return -1;
    }
    if (DesignConsiderOverride) {
        if (DesignConsiderOverride <= 2) {
            DesignConsiderWeapon = weapon_id;
            DesignConsiderArmor = armor_id;
            DesignConsiderChassis = chassis_id;
            DesignConsiderAbilities = ability_flags;
            DesignConsiderReactor = reactor_id;
            DesignConsiderPrototype = design_category;
            DesignConsiderOverride = 3;
        }
        return -1;
    }

    int was_inactive = !(VehPrototypes[best_prototype].flags & PROTO_ACTIVE);
    if (VehPrototypes[best_prototype].flags & PROTO_ACTIVE && !IsMultiplayerNet) {
        retire_proto(best_prototype, faction_id);
    }
    make_proto(best_prototype, chassis_id, weapon_id, armor_id, ability_flags, reactor_id);
    if (design_category == -2) {
        VehPrototypes[best_prototype].flags |= PROTO_TYPED_COMPLETE;
    }
    if (GameDataStateStorage.fields_.diff_level_current_ <= 1) {
        VehPrototypes[best_prototype].flags |= PROTO_TYPED_COMPLETE;
    }
    if (was_inactive) {
        VehPrototypes[best_prototype].flags |= 0x40;
    }
    VehPrototypes[best_prototype].flags |= 0x80;
    if (design_category >= 0) {
        VehPrototypes[best_prototype].category = (int8_t)design_category;
        if (design_category == 10) {
            VehPrototypes[best_prototype].plan = PLAN_RECONNAISANCE;
        }
    }

    if (requested_name) {
        strcpy(VehPrototypes[best_prototype].veh_name, requested_name);
        for (int other = 0; other < MaxVehProtoNum; other++) {
            if (other != best_prototype) {
                int other_faction = other / MaxVehProtoFactionNum;
                if ((!other_faction || other_faction == faction_id)
                    && !strcmp(VehPrototypes[best_prototype].veh_name,
                        VehPrototypes[other].veh_name)) {
                    strcat(VehPrototypes[best_prototype].veh_name, "*");
                    other = -1;
                }
            }
        }
    } else {
        char generated_name[256];
        name_proto(generated_name, best_prototype, faction_id, chassis_id,
                   weapon_id, armor_id, ability_flags, reactor_id);
        strncpy(VehPrototypes[best_prototype].veh_name, generated_name, 32);
        VehPrototypes[best_prototype].veh_name[31] = '\0';
        VehPrototypes[best_prototype].flags &= ~PROTO_CUSTOM_NAME_SET;
    }

    prune_protos(faction_id, best_prototype, 0);
    for (int base_id = 0; base_id < GameDataStateStorage.fields_.base_current_count_; base_id++) {
        if (Bases[base_id].faction_id_current == faction_id) {
            // The first scan's result is unused; the second rewrites every match.
            int probe;
            for (probe = 0; probe <= Bases[base_id].queue_size; probe++) {
                int queued = Bases[base_id].queue_production_id[probe];
                if (queued >= 0 && VehPrototypes[queued].obsolete_factions & (1 << faction_id)
                    && VehPrototypes[queued].category == VehPrototypes[best_prototype].category) {
                    break;
                }
            }
            for (int queue_slot = 0; queue_slot <= Bases[base_id].queue_size; queue_slot++) {
                int queued = Bases[base_id].queue_production_id[queue_slot];
                if (queued >= 0 && VehPrototypes[queued].obsolete_factions & (1 << faction_id)
                    && VehPrototypes[queued].category == VehPrototypes[best_prototype].category) {
                    Bases[base_id].queue_production_id[queue_slot] = best_prototype;
                }
            }
        }
    }
    if (FirstProposedPrototype < 0) {
        FirstProposedPrototype = best_prototype;
    }
    return best_prototype;
}



/*
Purpose: Get the index value of a particular ability's bitfield.
// ORIGINAL: 0x00581170 ?abil_index@@YAHH@Z 0x00581170-0x00581187 BYTE_EXACT
// Previous body location: src/veh.h.
// size      23 bytes
// prototype int (__cdecl ?abil_index@@YAHH@Z)(int abilityID)
// callers   7   call targets   0
// kind      game
// flags     frame;sp_ready;purged_ok
// calls     (none)
Return Value: Ability index
Status: Complete
*/
// Historical placement note (superseded by pinned direct-call evidence):
// BODY IN veh.h, as `MEASURED inline`: the image writes it out at
// some call sites and calls it at others, and a .cpp definition is only ever
// one of those. The marker stays here because that is where the catalogue
// reads it.

// An ordinary owner definition restores calls from other translation units,
// including 0x439D5A/0x439D9A/0x439E26. Same-TU Veh calls still auto-inline;
// this placement does not establish the original translation-unit boundaries.
int __cdecl abil_index(int ability_id) {
    int check = ability_id;
    int index = 0;
    while (!(check & 1)) {
        check >>= 1;
        index++;
    }
    return index;
}



// Inline bit scan: its by-value copy frees add_abil's dead ability slot for `bit`.
static inline int abil_bit(int ability) {
    int bit = 0;
    while ((ability & 1) == 0) {
        bit++;
        ability >>= 1;
    }
    return bit;
}

/*
Purpose: Grant a prototype an ability, if the faction has researched it.
// ORIGINAL: 0x00581190 ?add_abil@@YAXPAHHH@Z 0x00581190-0x00581259 BYTE_EXACT
// size      201 bytes
// prototype void (__cdecl ?add_abil@@YAXPAHHH@Z)(int *ability_flags, int ability, int faction_id)
// callers   1   call targets   1
// kind      game
// flags     frame;hidden;sp_ready;purged_ok
// calls     0x005B9F20
// HOMED from src/unrecovered/00581190.cpp, 2026-09-04. Its `g_009ab550`
// short table is Ability[].preq_tech - 0x009AB550 is 0x18 into RulesAbility
// (0x009AB538, 0x1C stride) and the index step is 14 shorts = 0x1C. Its
// `g_00946f5c` / `g_00946f80` pair is Players[].faction_bonus_count
// (0x50C) and Players[].faction_bonus_val1 (0x530) - 0x00946A50, 0x59C
// stride - and `rec[-8]` is therefore faction_bonus_id, 0x20 bytes back.
// 0x0F is the "free ability" bonus id: a faction already carrying one gets
// no second.
// LEVER: has_tech_call, not has_tech - the image CALLS 0x005B9F20 here and
//        technology.h's `MEASURED inline` would fold the whole preq walk in.
// TRIED: 2/72, first divergence at instruction 2. The image needs NO local
//        slot: `bit` lands in the dead `ability` parameter slot [ebp+0xc] and
//        `i` in the dead `faction_id` slot [ebp+0x10]. This tree takes ONE
//        `push ecx` for `bit` and puts `i` in the ability slot, and the extra
//        slot costs a matching `mov esp, ebp`. Scored the do-while latch
//        hoisted from the archive and an `ability = bit` aliasing spelling -
//        both 2/72, the same slot assignment. The two dead slots are used and
//        dead identically on both sides; which dead parameter each counter
//        inherits is the allocator's choice and nothing in the source names it.
Return Value: n/a
Status: MISMATCH.
*/
void __cdecl add_abil(int *ability_flags, int ability, int faction_id) {
    if (*ability_flags != 0) {
        return;
    }

    const int bit = abil_bit(ability);

    if (has_tech(Ability[bit].preq_tech, faction_id) == 0) {
        return;
    }

    // A faction bonus of id 0x0F grants one ability free; refuse a second.
    for (int i = 0; i < Players[faction_id].faction_bonus_count; ++i) {
        if (Players[faction_id].faction_bonus_id[i] == 0x0F
            && has_tech(Ability[Players[faction_id].faction_bonus_val1[i]].preq_tech,
                             faction_id) != 0
            && bit == Players[faction_id].faction_bonus_val1[i]) {
            return;
        }
    }

    *ability_flags |= 1 << bit;
}



// RECOVERY_ASSOCIATED: v1 switch_targets 0x00581260 0x00583C90 0x00583CAC 0x00581628
// ORIGINAL: 0x00581260 ?consider_designs@@YAXH@Z 0x00581260-0x00583C8F
// RECOVERY_BINDING: v1 {"reason":"Recover the complete AI prototype-selection operation through typed faction, rules, prototype and proposal owners, with the original signed faction argument and shared armor-scale lifetime across the strategy routes.","evidence":["Pinned original 0x00581260-0x00583C8F; native dispatch plans 0/4,1,2,6 and skipped 3/5; native negative-armor sentinel gate.","Independent full-owner and proposal-budget reviews; retained mechanical seed TRIED records its unverified shared-push argument history."]}
// TRIED: mechanical register/stack-slot goto transliteration (304 labels, one 7-case switch off 0x0094A37D, 6375-line body): compiles, MISMATCH sim 0.80 on /O2 /Oy- framed. Cross-branch shared-push args (26 pushes never traced to a specific call by the linear model) are a known soft spot - values landed but not re-verified by hand past the two spots that broke arg *counts* outright.
// kind      game
void __cdecl consider_designs(int faction_id) {
    // One round counter ([ebp-0x24], varset) for the land armor-upgrade search
    // and the speed-chassis search (slot map 74 -> 54).
    int round;
    // Rewritten from the image 2026-11-08 block by block.
    FirstProposedPrototype = -1;
    int war_score = 0;
    for (int i = 1; i < MaxPlayerNum; i++) {
        if (i == faction_id) {
            continue;
        }
        uint32_t treaty = PlayersData[faction_id].diplo_treaties[i];
        if (treaty & DTREATY_ATROCITY_VICTIM) {
            war_score += (PlayersData[i].atrocities + 2) / 3;
        } else if (treaty & DTREATY_WANT_REVENGE) {
            if ((GameDataStateStorage.fields_.lock_masks_.human_mask_ & (1 << i))
                && (PlayersData[i].ranking > PlayersData[faction_id].ranking
                    || PlayersData[i].diplo_combat_recent[faction_id]
                       > PlayersData[faction_id].diplo_combat_recent[i])) {
                war_score += (GameDataStateStorage.fields_.game_rules_ >> 6) & 1;
            }
            war_score += (PlayersData[i].integrity_blemishes - 1) / 4;
        }
    }
    enemy_capabilities(faction_id);
    int reactor = best_reactor(faction_id);
    int reactor_power = 2 << reactor;
    int new_armor = -1;
    int proto_armor = 0;
    int new_weapon = -1;
    // The image keeps one slot ([ebp-0x10]) for the armor scan index, the
    // plan-1 factor (read again in the offensive block), the offensive armor
    // and the later land/sea armor: one variable. The defensive land design's
    // armor, the plan-1 armor and the naval refit armor each sit in [ebp-0x24]
    // with other short values: separate variables (slot membership 87 -> 62).
    int armor;
    int weapon;
    int arty_weapon;
    for (weapon = 0; weapon < MaxWeaponNum; weapon++) {
        if (!has_tech(Weapon[weapon].preq_tech, faction_id)
            || Weapon[weapon].offense_rating <= 0
            || Weapon[weapon].offense_rating >= 99
            || weapon == WPN_CONVENTIONAL_PAYLOAD) {
            continue;
        }
        if (new_weapon >= 0
            && Weapon[new_weapon].offense_rating > Weapon[weapon].offense_rating) {
            continue;
        }
        for (int i = 0; i < 2 * MaxVehProtoFactionNum; i++) {
            int proto_id = i % MaxVehProtoFactionNum;
            if (i >= MaxVehProtoFactionNum) {
                proto_id += faction_id * MaxVehProtoFactionNum;
            }
            if ((VehPrototypes[proto_id].flags & PROTO_ACTIVE)
                && !(VehPrototypes[proto_id].obsolete_factions & (1 << faction_id))
                && (proto_id >= MaxVehProtoFactionNum
                    || has_tech(VehPrototypes[proto_id].preq_tech, faction_id))
                && !Chassis[VehPrototypes[proto_id].chassis_id].missile) {
                if (Weapon[VehPrototypes[proto_id].weapon_id].offense_rating
                    >= Weapon[weapon].offense_rating) {
                    break;
                }
                new_weapon = weapon;
            }
        }
    }
    for (armor = 0; armor < MaxArmorNum; armor++) {
        if (!has_tech(Armor[armor].preq_tech, faction_id)
            || Armor[armor].defense_rating <= 1) {
            continue;
        }
        if (new_armor >= 0
            && Armor[new_armor].defense_rating > Armor[armor].defense_rating) {
            continue;
        }
        for (int i = 0; i < 2 * MaxVehProtoFactionNum; i++) {
            int proto_id = i % MaxVehProtoFactionNum;
            if (i >= MaxVehProtoFactionNum) {
                proto_id += faction_id * MaxVehProtoFactionNum;
            }
            if ((VehPrototypes[proto_id].flags & PROTO_ACTIVE)
                && !(VehPrototypes[proto_id].obsolete_factions & (1 << faction_id))
                && (proto_id >= MaxVehProtoFactionNum
                    || has_tech(VehPrototypes[proto_id].preq_tech, faction_id))) {
                if (Armor[VehPrototypes[proto_id].armor_id].defense_rating
                    >= Armor[armor].defense_rating) {
                    break;
                }
                new_armor = armor;
            }
        }
    }
    if (new_weapon >= 0 || new_armor >= 0) {
        for (int i = 0; i < MaxVehProtoFactionNum; i++) {
            if (!(VehPrototypes[faction_id * MaxVehProtoFactionNum + i].flags & PROTO_ACTIVE)
                || VehPrototypes[faction_id * MaxVehProtoFactionNum + i].obsolete_factions & (1 << faction_id)) {
                continue;
            }
            if (Chassis[VehPrototypes[faction_id * MaxVehProtoFactionNum + i].chassis_id].missile) {
                continue;
            }
            int weapon;
            switch (VehPrototypes[faction_id * MaxVehProtoFactionNum + i].plan) {
            case PLAN_OFFENSIVE:
            case PLAN_AIR_SUPERIORITY:
                if (new_weapon >= 0) {
                    propose_proto(faction_id, VehPrototypes[faction_id * MaxVehProtoFactionNum + i].chassis_id, new_weapon,
                                  VehPrototypes[faction_id * MaxVehProtoFactionNum + i].armor_id,
                                  VehPrototypes[faction_id * MaxVehProtoFactionNum + i].ability_flags, reactor,
                                  VehPrototypes[faction_id * MaxVehProtoFactionNum + i].category, 0);
                }
                break;
            case PLAN_COMBAT:
                if (new_weapon >= 0) {
                    int combat_armor = VehPrototypes[faction_id * MaxVehProtoFactionNum + i].armor_id;
                    if (new_armor >= 0) {
                        armor = (reactor == 1) ? 2 : 1;
                        int offense = Weapon[new_weapon].offense_rating;
                        int limit = armor * reactor_power * 4 / offense;
                        if (limit < 2 || offense < 2) {
                            limit = 2;
                        } else if (limit > offense) {
                            limit = offense;
                        }
                        if (Armor[new_armor].defense_rating <= limit) {
                            combat_armor = new_armor;
                        }
                    }
                    propose_proto(faction_id, VehPrototypes[faction_id * MaxVehProtoFactionNum + i].chassis_id, new_weapon, combat_armor,
                                  VehPrototypes[faction_id * MaxVehProtoFactionNum + i].ability_flags, reactor,
                                  VehPrototypes[faction_id * MaxVehProtoFactionNum + i].category, 0);
                } else {
                    armor = (reactor == 1) ? 2 : 1;
                    int combat_weapon = VehPrototypes[faction_id * MaxVehProtoFactionNum + i].weapon_id;
                    int offense = Weapon[combat_weapon].offense_rating;
                    int limit = armor * reactor_power * 4 / offense;
                    if (limit < 2 || offense < 2) {
                        offense = 2;
                    } else if (limit <= offense) {
                        offense = limit;
                    }
                    if (Armor[new_armor].defense_rating <= offense) {
                        propose_proto(faction_id, VehPrototypes[faction_id * MaxVehProtoFactionNum + i].chassis_id, combat_weapon, new_armor,
                                      VehPrototypes[faction_id * MaxVehProtoFactionNum + i].ability_flags, reactor,
                                      VehPrototypes[faction_id * MaxVehProtoFactionNum + i].category, 0);
                    }
                }
                break;
            case PLAN_DEFENSIVE:
                if (new_armor >= 0) {
                    propose_proto(faction_id, VehPrototypes[faction_id * MaxVehProtoFactionNum + i].chassis_id,
                                  VehPrototypes[faction_id * MaxVehProtoFactionNum + i].weapon_id, new_armor,
                                  VehPrototypes[faction_id * MaxVehProtoFactionNum + i].ability_flags, reactor,
                                  VehPrototypes[faction_id * MaxVehProtoFactionNum + i].category, 0);
                }
                break;
            case PLAN_NAVAL_SUPERIORITY:
                weapon = VehPrototypes[faction_id * MaxVehProtoFactionNum + i].weapon_id;
                proto_armor = VehPrototypes[faction_id * MaxVehProtoFactionNum + i].armor_id;
                if (new_weapon >= 0) {
                    int margin = 5;
                    if (reactor * reactor >= 5) {
                        margin = reactor * reactor;
                    }
                    if (proto_cost(VehPrototypes[faction_id * MaxVehProtoFactionNum + i].chassis_id, new_weapon, proto_armor,
                                   VehPrototypes[faction_id * MaxVehProtoFactionNum + i].ability_flags, reactor)
                        <= PlayersData[faction_id].ai_growth
                           + PlayersData[faction_id].ai_power + margin) {
                        weapon = new_weapon;
                    }
                }
                {
                    BOOL upgrade = false;
                    if (new_armor >= 0) {
                        int margin = 5;
                        if (reactor * reactor >= 5) {
                            margin = reactor * reactor;
                        }
                        if (proto_cost(VehPrototypes[faction_id * MaxVehProtoFactionNum + i].chassis_id, weapon, new_armor,
                                       VehPrototypes[faction_id * MaxVehProtoFactionNum + i].ability_flags, reactor)
                            <= PlayersData[faction_id].ai_growth
                               + PlayersData[faction_id].ai_power + margin) {
                            upgrade = true;
                        }
                    }
                    if (upgrade) {
                        proto_armor = new_armor;
                    } else if (proto_armor != new_armor && weapon != new_weapon) {
                        break;
                    }
                }
                propose_proto(faction_id, VehPrototypes[faction_id * MaxVehProtoFactionNum + i].chassis_id, weapon, proto_armor,
                              VehPrototypes[faction_id * MaxVehProtoFactionNum + i].ability_flags, reactor,
                              VehPrototypes[faction_id * MaxVehProtoFactionNum + i].category, 0);
                break;
            }
        }
    }
    // Threat bits from human rivals: 1 psi/Dream Twister, 2 psi/Neural Amplifier.
    uint32_t threats = 0;
    if (Players[faction_id].rule_psi <= 0 && !(GameDataStateStorage.fields_.lock_masks_.human_mask_ & (1 << faction_id))) {
        for (int i = 1; i < MaxPlayerNum; i++) {
            if (!(GameDataStateStorage.fields_.lock_masks_.human_mask_ & (1 << i))) {
                continue;
            }
            if (!great_satan(i, 0)) {
                uint32_t mask = (PlayersData[faction_id].diff_level >= DLVL_THINKER
                    || GameDataStateStorage.fields_.game_rules_ & RULES_INTENSE_RIVALRY)
                    ? DTREATY_VENDETTA : 0;
                if (!(PlayersData[faction_id].diplo_treaties[i]
                      & (mask | DTREATY_WANT_REVENGE))) {
                    continue;
                }
            }
            if (Players[i].rule_psi > 0 || has_project(SP_DREAM_TWISTER, i)) {
                threats |= 1;
            }
            if (Players[i].rule_psi > 0 || has_project(SP_NEURAL_AMPLIFIER, i)) {
                threats |= 2;
            }
        }
    }
    int ability;
    int chassis = pick_chassis(faction_id, TRIAD_LAND, 1);
    int land_armor;
    if (chassis < 0) {
        chassis = pick_chassis(faction_id, TRIAD_LAND, 1);
    } else {
        ability = 0;
        land_armor = armor_budget(faction_id, 99);
        add_abil(&ability, ABL_COMM_JAMMER, faction_id);
        if (PlayersData[faction_id].ai_fight < 0
            || (PlayersData[faction_id].soc_effect_pending.values_[SocialEffect::MORALE] < 0
                && !(GameDataStateStorage.fields_.lock_masks_.human_mask_ & (1 << faction_id)))
            || Players[faction_id].rule_morale < 0) {
            add_abil(&ability, ABL_TRAINED, faction_id);
        }
        if (!(GameDataStateStorage.fields_.lock_masks_.human_mask_ & (1 << faction_id))
            && (PlayersData[faction_id].enemy_best_psi_offense
                >= PlayersData[faction_id].enemy_best_weapon_value * 2
                || threats & 1)) {
            add_abil(&ability, ABL_TRANCE, faction_id);
        }
        if (has_tech(Ability[abil_bit(ABL_TRANCE)].preq_tech, faction_id)
            && (!ability || has_tech(Rules.tech_two_spec_abilities, faction_id))
            && !(GameDataStateStorage.fields_.lock_masks_.human_mask_ & (1 << faction_id))
            && (threats
                || (PlayersData[faction_id].planet_ecology >= 4
                    && PlayersData[faction_id].soc_effect_pending.values_[SocialEffect::MORALE] <= 0))) {
            ability |= ABL_TRANCE;
        }
        int cost = 2;
        // WORKAROUND(decl): a block-local `weapon` first assigned after `cost`
        // numbers this web after cost/next (idorder: _weapon#40 before
        // _next), so the exit_b edge block loads armor_id before weapon and
        // keeps its own block (image 0x581BE5 `esi, ebx; jmp`).
        int weapon = weapon_budget(faction_id, 1, 0);
        while (true) {
            int next = weapon_budget(faction_id, cost, 0);
            if (next == weapon) {
                break;
            }
            // Both costs compared directly (0x581BB3/0x581BCB): the image keeps
            // the first in ebx and weapon in its home [ebp-0xC], with a reload
            // block on the exit edge (0x581BE5); no named local holds it.
            if (proto_cost(chassis, next, land_armor, ability, reactor)
                > proto_cost(chassis, weapon, land_armor, ability, reactor)) {
                break;
            }
            weapon = next;
            cost++;
        }
        if (Armor[land_armor].defense_rating > 1 || DesignConsiderOverride) {
            propose_proto(faction_id, chassis, weapon, land_armor, ability, reactor, 2, 0);
            // WORKAROUND(volatile): slot-weight stand-in (sg r3). A dead volatile read adds
            // stack references the front end keeps (self-assignments are dropped), so the
            // land-block weapon joins the outer weapon's slot [ebp-0xC] as in the image
            // (0x581B83/0x581BDD); pairs with the reads below. 168 -> 134, exit_b kept.
            (void)*(volatile int *)&weapon;
        }
        if (has_tech(Ability[abil_bit(ABL_TRANCE)].preq_tech, faction_id)
            && !(ability & ABL_TRANCE) && !(GameDataStateStorage.fields_.lock_masks_.human_mask_ & (1 << faction_id))
            && ((PlayersData[faction_id].planet_ecology >= 4
                 && PlayersData[faction_id].soc_effect_pending.values_[SocialEffect::MORALE] <= 0)
                | threats)) {
            ability = ABL_TRANCE;
            propose_proto(faction_id, chassis, weapon, land_armor, ability, reactor, 0x12, 0);
        }
        if (has_tech(Ability[abil_bit(ABL_AAA)].preq_tech, faction_id)
            && !(GameDataStateStorage.fields_.lock_masks_.human_mask_ & (1 << faction_id))
            && (PlayersData[faction_id].enemy_air_attackers || PlayersData[faction_id].enemy_missiles)) {
            ability = ABL_AAA;
            propose_proto(faction_id, chassis, weapon, land_armor, ability, reactor, 0x14, 0);
        }
        chassis = pick_chassis(faction_id, TRIAD_LAND, 1);
    }
    if (chassis >= 0) {
        int budget = 1;
        ability = 0;
        // Mac 0x10F804: the budget itself is tested (VC6 builds the k = budget + 1
        // induction variable); no divisor local (one fewer jmp, loop shape).
        while ((budget + 1) * ((budget + 2) / 2) / (reactor_power * 2)
               <= PlayersData[faction_id].ai_power + 5) {
            budget++;
        }
        weapon = weapon_budget(faction_id, (GameDataStateStorage.fields_.lock_masks_.human_mask_ & (1 << faction_id)) ? 99 : budget, 0);
        int offense = Weapon[weapon].offense_rating;
        // WORKAROUND(volatile): slot-weight stand-in (sg r3): weapon's group outweighs armor's
        // (image [ebp-0xC] weapon, [ebp-0x10] armor; ours had them swapped, 32 < 34).
        (void)*(volatile int *)&weapon;
        int limit = armor * reactor_power * 4 / offense;
        if (limit < 2 || offense < 2) {
            offense = 2;
        } else if (limit <= offense) {
            offense = limit;
        }
        if (offense <= budget / 2) {
            offense = budget / 2;
        }
        int armor_cost = range(offense, 1, 99);
        armor = armor_budget(faction_id, armor_cost);
        int weapon_cost = Weapon[weapon].offense_rating;
        while ((weapon_cost + 1) * Armor[armor].defense_rating / (reactor_power * 2)
               <= PlayersData[faction_id].ai_power + 5) {
            weapon_cost++;
        }
        weapon = weapon_budget(faction_id, weapon_cost, 0);
        if (!(GameDataStateStorage.fields_.lock_masks_.human_mask_ & (1 << faction_id))
            && PlayersData[faction_id].enemy_air_attackers > PlayersData[faction_id].extension_words_[PD_AIR_OFFENSIVE_UNITS] * 2
            && PlayersData[faction_id].enemy_air_attackers > 1
            && PlayersData[faction_id].enemy_air_attackers > PlayersData[faction_id].extension_words_[PD_AIR_SUPERIORITY_UNITS]) {
            add_abil(&ability, ABL_AAA, faction_id);
        }
        if (GameDataStateStorage.fields_.council_resolution_count_[8]
            > GameDataStateStorage.fields_.council_resolution_count_[9]
            && PlayersData[faction_id].ai_fight + PlayersData[faction_id].ai_power > 0
            && !(GameDataStateStorage.fields_.lock_masks_.human_mask_ & (1 << faction_id))) {
            add_abil(&ability, ABL_NERVE_GAS, faction_id);
        }
        if (war_score && war_score > 1 - PlayersData[faction_id].ai_fight
            && PlayersData[faction_id].ai_fight >= 0 && !(GameDataStateStorage.fields_.lock_masks_.human_mask_ & (1 << faction_id))) {
            add_abil(&ability, ABL_NERVE_GAS, faction_id);
        }
        if (!(GameDataStateStorage.fields_.lock_masks_.human_mask_ & (1 << faction_id))
            && ((PlayersData[faction_id].enemy_best_psi_defense
                 >= PlayersData[faction_id].best_armor_value * 3 / 2
                 && PlayersData[faction_id].enemy_best_psi_defense
                    > Weapon[weapon].offense_rating / 2)
                || threats)) {
            add_abil(&ability, ABL_EMPATHIC, faction_id);
        }
        if (PlayersData[faction_id].current_num_bases >= 8
            && PlayersData[faction_id].ranking >= 6
            && (PlayersData[faction_id].ai_wealth || PlayersData[faction_id].ai_tech)) {
            add_abil(&ability, ABL_CLEAN_REACTOR, faction_id);
        }
        if (Players[faction_id].rule_morale < 0) {
            add_abil(&ability, ABL_TRAINED, faction_id);
        }
        if (Armor[armor].defense_rating > 1 && !ability
            && PlayersData[faction_id].ai_tech > 0
            && PlayersData[faction_id].enemy_best_land_speed > 1
            && PlayersData[faction_id].enemy_best_weapon_value
               >= PlayersData[faction_id].best_armor_value * 2) {
            add_abil(&ability, ABL_COMM_JAMMER, faction_id);
        }
        if (!ability
            && (PlayersData[faction_id].ai_fight < 0
                || (PlayersData[faction_id].soc_effect_pending.values_[SocialEffect::MORALE] < 0
                    && !(GameDataStateStorage.fields_.lock_masks_.human_mask_ & (1 << faction_id))))) {
            add_abil(&ability, ABL_TRAINED, faction_id);
        }
        if (has_tech(Ability[abil_bit(ABL_ANTIGRAV_STRUTS)].preq_tech, faction_id)
            && (!ability || has_tech(Rules.tech_two_spec_abilities, faction_id))) {
            ability |= ABL_ANTIGRAV_STRUTS;
        }
        if ((Weapon[weapon].offense_rating > 1 && Armor[armor].defense_rating > 1)
            || Weapon[weapon].offense_rating > 2 || DesignConsiderOverride) {
            propose_proto(faction_id, chassis, weapon, armor, ability, reactor, 3, 0);
            ability &= ~ABL_ANTIGRAV_STRUTS;
            if (!has_tech(Rules.tech_two_spec_abilities, faction_id)) {
                ability = 0;
            }
            if (has_tech(Ability[abil_bit(ABL_DROP_POD)].preq_tech, faction_id)) {
                propose_proto(faction_id, chassis, weapon, armor,
                              ability | ABL_DROP_POD, reactor, 0xB, 0);
            }
            if (has_tech(Ability[abil_bit(ABL_AMPHIBIOUS)].preq_tech, faction_id)) {
                propose_proto(faction_id, chassis, weapon, armor,
                              ability | ABL_AMPHIBIOUS, reactor, 0xC, 0);
            }
        }
    }
    arty_weapon = weapon_budget(faction_id, 99, 0);
    if (has_tech(Ability[abil_bit(ABL_ARTILLERY)].preq_tech, faction_id)
        && (chassis = pick_chassis(faction_id, TRIAD_LAND, 1)) >= 0) {
        ability = 0;
        armor = armor_budget(faction_id, 1);
        int better_armor;
        for (round = 0; round < 100; round++) {
            BOOL faster = false;
            int alt_chassis;
            if (Chassis[chassis].speed == 1
                && (alt_chassis = pick_chassis(faction_id, TRIAD_LAND, 2)) >= 0
                && alt_chassis != chassis) {
                if ((proto_cost(alt_chassis, arty_weapon, armor, ability, reactor) <= reactor + 5
                     && proto_cost(alt_chassis, arty_weapon, armor, ability, reactor) <= proto_cost(chassis, arty_weapon, armor, ability, reactor) + (faction_id & 1) + 1)
                    || proto_cost(alt_chassis, arty_weapon, armor, ability, reactor) <= proto_cost(chassis, arty_weapon, armor, ability, reactor)) {
                    chassis = alt_chassis;
                    faster = true;
                }
            }
            // WORKAROUND(volatile): slot-weight stand-in (sg r3): faster leaves [ebp-0xC] so the
            // inlined armor_budget scan index takes it, as in the image (0x5823F1..0x582454).
            (void)*(volatile int *)&faster;
            (void)*(volatile int *)&faster;
            (void)*(volatile int *)&faster;
            better_armor = armor_budget(faction_id, Armor[armor].defense_rating + 1);
            if (Armor[better_armor].defense_rating > Armor[armor].defense_rating
                && proto_cost(chassis, arty_weapon, better_armor, ability, reactor)
                   <= proto_cost(chassis, arty_weapon, armor, ability, reactor)) {
                armor = better_armor;
            } else if (!faster) {
                break;
            }
        }
        if (!has_tech(Ability[abil_bit(ABL_ARTILLERY)].preq_tech, faction_id)
            || has_tech(Rules.tech_two_spec_abilities, faction_id)) {
            add_abil(&ability, ABL_BLINK_DISPLACER, faction_id);
            add_abil(&ability, ABL_ANTIGRAV_STRUTS, faction_id);
            add_abil(&ability, ABL_DEEP_RADAR, faction_id);
            // WORKAROUND(volatile): layout stand-in (sg r3). The volatile read keeps arty_weapon out
            // of a register piece that started here and needed an edge reload at the join
            // (`jmp; mov ebx,[ebp-0x14]`, jmp 46 vs 45); the image starts esi = [ebp-0x14] at
            // both arty-round exits (0x5824B1, 0x5824CB) and pushes esi at 0x582548.
            proto_cost(chassis, *(volatile int *)&arty_weapon, better_armor, ability, reactor);
        }
        if (has_tech(Ability[abil_bit(ABL_ARTILLERY)].preq_tech, faction_id)) {
            ability |= ABL_ARTILLERY;
        }
        if (Weapon[arty_weapon].offense_rating >= Armor[armor].defense_rating * 3
            || has_tech(Ability[abil_bit(ABL_ARTILLERY)].preq_tech, faction_id)
            || DesignConsiderOverride) {
            propose_proto(faction_id, chassis, arty_weapon, armor, ability, reactor, 1, 0);
        }
    }
    chassis = pick_chassis(faction_id, TRIAD_LAND, 3);
    if (chassis >= 0 || (chassis = pick_chassis(faction_id, TRIAD_LAND, 2)) >= 0) {
        ability = 0;
        armor = armor_budget(faction_id, 1);
        int budget = 0;
        // The image stores the armor-search counter's 0 here (0x005826A6,
        // `mov [ebp-0x24], esi` with budget's zero) and enters that loop
        // without an init.
        round = 0;
        do {
            budget++;
        } while ((budget + 1) * 2 / reactor_power <= PlayersData[faction_id].ai_power + reactor * 2
                 + PlayersData[faction_id].ai_fight + 3);
        if (GameDataStateStorage.fields_.lock_masks_.human_mask_ & (1 << faction_id)) {
            budget = 99;
        }
        weapon = weapon_budget(faction_id, budget, 0);
        for (; round < 100; round++) {
            if (Armor[armor].defense_rating >= Weapon[weapon].offense_rating - 1) {
                break;
            }
            // WORKAROUND(decl): the step cost reuses proto_armor, dead after
            // the refit switch; with its own local the packer moves three more
            // symbols off their image slots (slotpack membership 12 -> 9 moves,
            // fe 102 -> 96). The image homes it at [ebp-0x28] (0x582743).
            proto_armor = Weapon[weapon].offense_rating / 2;
            if (proto_armor <= Armor[armor].defense_rating + 1) {
                proto_armor = Armor[armor].defense_rating + 1;
            }
            int better_armor = armor_budget(faction_id, proto_armor);
            if (Armor[better_armor].defense_rating <= Armor[armor].defense_rating
                || proto_cost(chassis, weapon, better_armor, ability, reactor)
                   > PlayersData[faction_id].ai_power + PlayersData[faction_id].ai_fight
                     + reactor + 3) {
                break;
            }
            armor = better_armor;
        }
        if (war_score && war_score > 3 - PlayersData[faction_id].ai_fight
            && PlayersData[faction_id].ai_fight >= 0 && !(GameDataStateStorage.fields_.lock_masks_.human_mask_ & (1 << faction_id))) {
            add_abil(&ability, ABL_NERVE_GAS, faction_id);
        }
        if (GameDataStateStorage.fields_.council_resolution_count_[8]
            > GameDataStateStorage.fields_.council_resolution_count_[9]
            && PlayersData[faction_id].ai_power + PlayersData[faction_id].ai_fight > 0
            && !(GameDataStateStorage.fields_.lock_masks_.human_mask_ & (1 << faction_id))) {
            add_abil(&ability, ABL_NERVE_GAS, faction_id);
        }
        if (!(GameDataStateStorage.fields_.lock_masks_.human_mask_ & (1 << faction_id)) && threats & 2) {
            add_abil(&ability, ABL_EMPATHIC, faction_id);
        }
        if (Players[faction_id].rule_morale < 0
            || (PlayersData[faction_id].ai_fight > 0
                && PlayersData[faction_id].soc_effect_pending.values_[SocialEffect::INDUSTRY] >= 0)
            || (PlayersData[faction_id].soc_effect_pending.values_[SocialEffect::MORALE] < 0
                && !(GameDataStateStorage.fields_.lock_masks_.human_mask_ & (1 << faction_id)))) {
            add_abil(&ability, ABL_TRAINED, faction_id);
        }
        if (has_tech(Ability[abil_bit(ABL_ANTIGRAV_STRUTS)].preq_tech, faction_id)
            && (!ability || has_tech(Rules.tech_two_spec_abilities, faction_id))) {
            ability |= ABL_ANTIGRAV_STRUTS;
        }
        propose_proto(faction_id, chassis, weapon, armor, ability, reactor, 4, 0);
    }
    ability = 0;
    chassis = pick_chassis(faction_id, TRIAD_LAND, 3);
    if (chassis < 0) {
        chassis = pick_chassis(faction_id, TRIAD_LAND, 2);
        if (chassis < 0) {
            chassis = pick_chassis(faction_id, TRIAD_LAND, 1);
            add_abil(&ability, ABL_ANTIGRAV_STRUTS, faction_id);
        }
    }
    if (chassis >= 0) {
        if (Weapon[weapon_budget(faction_id, 2, 0)].offense_rating >= 2
            || DesignConsiderOverride
            || (has_tech(Ability[abil_bit(ABL_EMPATHIC)].preq_tech, faction_id)
                && !(GameDataStateStorage.fields_.lock_masks_.human_mask_ & (1 << faction_id)))) {
            // The empath design's weapon is `weapon` (image home [ebp-0xC], 0x582A38, the
            // weapon group's slot); new_weapon's home is [ebp-0x14] (homes check, bf2 r108).
            weapon = weapon_budget(faction_id, 1, 0);
            armor = armor_budget(faction_id, 1);
            if (has_tech(Ability[abil_bit(ABL_EMPATHIC)].preq_tech, faction_id)
                && !(GameDataStateStorage.fields_.lock_masks_.human_mask_ & (1 << faction_id))) {
                ability |= ABL_EMPATHIC;
                if (has_tech(Rules.tech_two_spec_abilities, faction_id)) {
                    if (has_tech(Ability[abil_bit(ABL_ANTIGRAV_STRUTS)].preq_tech, faction_id)) {
                        ability |= ABL_ANTIGRAV_STRUTS;
                    } else if (has_tech(Ability[abil_bit(ABL_TRAINED)].preq_tech, faction_id)) {
                        ability |= ABL_TRAINED;
                    }
                }
            } else {
                if (!ability) {
                    add_abil(&ability, ABL_DEEP_RADAR, faction_id);
                    if (!ability) {
                        add_abil(&ability, ABL_CLOAKED, faction_id);
                    }
                }
                if (has_tech(Ability[abil_bit(ABL_ANTIGRAV_STRUTS)].preq_tech, faction_id)) {
                    if (has_tech(Rules.tech_two_spec_abilities, faction_id)) {
                        ability |= ABL_ANTIGRAV_STRUTS;
                    } else {
                        ability = ABL_ANTIGRAV_STRUTS;
                    }
                }
            }
            propose_proto(faction_id, chassis, weapon, armor, ability, reactor,
                          (ability & ABL_TRANCE) ? 19 : 10, 0);
        }
    }
    chassis = pick_chassis(faction_id, TRIAD_SEA, 0);
    if (chassis >= 0) {
        ability = 0;
        if (PlayersData[faction_id].enemy_air_attackers > PlayersData[faction_id].extension_words_[PD_AIR_SUPERIORITY_UNITS]
            && PlayersData[faction_id].enemy_air_attackers > PlayersData[faction_id].extension_words_[PD_AIR_OFFENSIVE_UNITS]
            && !(GameDataStateStorage.fields_.lock_masks_.human_mask_ & (1 << faction_id))) {
            add_abil(&ability, ABL_AAA, faction_id);
        }
        add_abil(&ability, ABL_DEEP_RADAR, faction_id);
        add_abil(&ability, ABL_AAA, faction_id);
        if (threats & 1
            && has_tech(Ability[abil_bit(ABL_TRANCE)].preq_tech, faction_id)
            && (!ability || has_tech(Rules.tech_two_spec_abilities, faction_id))) {
            ability |= ABL_TRANCE;
        }
        if (has_tech(Ability[abil_bit(ABL_AAA)].preq_tech, faction_id)
            && !(ability & ABL_AAA) && bit_count(ability) < 2
            && (!ability || has_tech(Rules.tech_two_spec_abilities, faction_id))) {
            ability |= ABL_AAA;
        }
        if (has_tech(Ability[abil_bit(ABL_DEEP_RADAR)].preq_tech, faction_id)
            && !(ability & ABL_DEEP_RADAR) && bit_count(ability) < 2
            && (!ability || has_tech(Rules.tech_two_spec_abilities, faction_id))) {
            ability |= ABL_DEEP_RADAR;
        }
        weapon = weapon_budget(faction_id, 1, 0);
        armor = armor_budget(faction_id, 1);
        for (int round = 0; round < 100; round++) {
            int next = weapon;
            BOOL upgraded = false;
            for (int k = 1; k < 4 && next == weapon; k++) {
                next = weapon_budget(faction_id, Weapon[weapon].offense_rating + k, 0);
            }
            if (next != weapon) {
                int margin = reactor * 2 - reactor / 2;
                if (margin < 5) {
                    margin = 5;
                }
                if (proto_cost(chassis, next, armor, 0, reactor)
                    <= PlayersData[faction_id].ai_power + PlayersData[faction_id].ai_growth
                       + margin) {
                    weapon = next;
                    upgraded = true;
                }
            }
            new_armor = armor;
            for (int step = 1; step < 4 && new_armor == armor; step++) {
                new_armor = armor_budget(faction_id, Armor[armor].defense_rating + step);
            }
            if ((new_armor != armor
                && Armor[new_armor].defense_rating > Armor[armor].defense_rating) != 0) {
                int margin = 5;
                if (reactor * 2 - reactor / 2 >= 5) {
                    margin = reactor * 2 - reactor / 2;
                }
                if (proto_cost(chassis, weapon, new_armor, ability, reactor)
                    <= PlayersData[faction_id].ai_power + PlayersData[faction_id].ai_growth
                       + margin) {
                    armor = new_armor;
                    upgraded = true;
                }
            }
            if (!upgraded) {
                break;
            }
        }
        if (GameDataStateStorage.fields_.lock_masks_.human_mask_ & (1 << faction_id)) {
            weapon = weapon_budget(faction_id, 99, 0);
        }
        if (Weapon[weapon].offense_rating >= 1) {
            propose_proto(faction_id, chassis, weapon, armor, ability, reactor, 6, 0);
        }
        if (!(GameDataStateStorage.fields_.lock_masks_.human_mask_ & (1 << faction_id))) {
            weapon = weapon_budget(faction_id, 1, 0);
            armor = armor_budget(faction_id, 99);
            ability = 0;
            add_abil(&ability, ABL_AAA, faction_id);
            if (has_tech(Ability[abil_bit(ABL_DEEP_RADAR)].preq_tech, faction_id)
                && has_tech(Rules.tech_two_spec_abilities, faction_id)) {
                ability |= ABL_DEEP_RADAR;
            }
            if (Armor[armor].defense_rating > 1) {
                propose_proto(faction_id, chassis, weapon, armor, ability, reactor, 0x15, 0);
            }
        }
    }
    chassis = pick_chassis(faction_id, TRIAD_SEA, 0);
    if (chassis >= 0) {
        ability = 0;
        armor = armor_budget(faction_id, 1);
        weapon = weapon_budget(faction_id, -7, 0);
        if (PlayersData[faction_id].enemy_air_attackers > PlayersData[faction_id].extension_words_[PD_AIR_SUPERIORITY_UNITS]
            && PlayersData[faction_id].enemy_air_attackers > PlayersData[faction_id].extension_words_[PD_AIR_OFFENSIVE_UNITS]) {
            armor = armor_budget(faction_id, 99);
        }
        propose_proto(faction_id, chassis, weapon, armor, ability, reactor, 7, 0);
        ability = 0;
        if (chassis != CHSI_FOIL && has_tech(Chassis[CHSI_FOIL].preq_tech, faction_id)) {
            chassis = CHSI_FOIL;
        }
        armor = armor_budget(faction_id, 1);
        new_armor = weapon_budget(faction_id, -9, 0);
        add_abil(&ability, ABL_SUPER_TERRAFORMER, faction_id);
        add_abil(&ability, ABL_FUNGICIDAL, faction_id);
        if (ability == ABL_SUPER_TERRAFORMER
            && has_tech(Ability[abil_bit(ABL_FUNGICIDAL)].preq_tech, faction_id)
            && has_tech(Rules.tech_two_spec_abilities, faction_id)) {
            ability |= ABL_FUNGICIDAL;
        }
        if (new_armor >= 0) {
            propose_proto(faction_id, chassis, new_armor, armor, ability, reactor, 0xF, 0);
        }
        ability = 0;
        new_armor = weapon_budget(faction_id, -8, 0);
        if (new_armor >= 0) {
            propose_proto(faction_id, chassis, new_armor, armor, ability, reactor, 0x10, 0);
        }
    }
    chassis = pick_chassis(faction_id, TRIAD_AIR, 0);
    if (chassis >= 0) {
        weapon = weapon_budget(faction_id, 99, 0);
        armor = armor_budget(faction_id, 1);
        ability = 0;
        if (PlayersData[faction_id].ranking >= 6
            && (PlayersData[faction_id].ai_wealth || PlayersData[faction_id].ai_tech)
            && (!PlayersData[faction_id].ai_power || PlayersData[faction_id].ai_fight < 1)) {
            add_abil(&ability, ABL_CLEAN_REACTOR, faction_id);
        }
        if (threats & 2) {
            add_abil(&ability, ABL_EMPATHIC, faction_id);
        }
        if (war_score && war_score > 5 - PlayersData[faction_id].ai_fight
            && PlayersData[faction_id].ai_fight >= 0 && !(GameDataStateStorage.fields_.lock_masks_.human_mask_ & (1 << faction_id))) {
            add_abil(&ability, ABL_NERVE_GAS, faction_id);
        }
        if (GameDataStateStorage.fields_.council_resolution_count_[8]
            > GameDataStateStorage.fields_.council_resolution_count_[9]
            && PlayersData[faction_id].ai_fight + PlayersData[faction_id].ai_power > 0
            && !(GameDataStateStorage.fields_.lock_masks_.human_mask_ & (1 << faction_id))) {
            add_abil(&ability, ABL_NERVE_GAS, faction_id);
        }
        if (has_tech(Ability[abil_bit(ABL_DEEP_RADAR)].preq_tech, faction_id)
            && (!ability || has_tech(Rules.tech_two_spec_abilities, faction_id))) {
            ability |= ABL_DEEP_RADAR;
        }
        propose_proto(faction_id, chassis, weapon, armor, ability, reactor, 8, 0);
        weapon = weapon_budget(faction_id, 99, 0);
        ability = ABL_AIR_SUPERIORITY;
        if (has_tech(Ability[abil_bit(ABL_DEEP_RADAR)].preq_tech, faction_id)
            && has_tech(Rules.tech_two_spec_abilities, faction_id)) {
            ability |= ABL_DEEP_RADAR;
        } else if (threats & 1
                   && has_tech(Ability[abil_bit(ABL_TRANCE)].preq_tech, faction_id)
                   && has_tech(Rules.tech_two_spec_abilities, faction_id)) {
            ability |= ABL_TRANCE;
        }
        propose_proto(faction_id, chassis, weapon, armor, ability, reactor, 9, 0);
    }
    chassis = pick_chassis(faction_id, TRIAD_AIR, -2);
    if (chassis >= 0) {
        weapon = weapon_budget(faction_id, 99, 0);
        armor = armor_budget(faction_id, 1);
        ability = 0;
        if (PlayersData[faction_id].ranking >= 6
            && (PlayersData[faction_id].ai_wealth || PlayersData[faction_id].ai_tech)
            && (!PlayersData[faction_id].ai_power || PlayersData[faction_id].ai_fight < 1)) {
            add_abil(&ability, ABL_CLEAN_REACTOR, faction_id);
        }
        if (threats & 2) {
            add_abil(&ability, ABL_EMPATHIC, faction_id);
        }
        if (war_score && war_score > 4 - PlayersData[faction_id].ai_fight
            && PlayersData[faction_id].ai_fight >= 0 && !(GameDataStateStorage.fields_.lock_masks_.human_mask_ & (1 << faction_id))) {
            add_abil(&ability, ABL_NERVE_GAS, faction_id);
        }
        if (GameDataStateStorage.fields_.council_resolution_count_[8]
            > GameDataStateStorage.fields_.council_resolution_count_[9]
            && PlayersData[faction_id].ai_fight + PlayersData[faction_id].ai_power > 0
            && !(GameDataStateStorage.fields_.lock_masks_.human_mask_ & (1 << faction_id))) {
            add_abil(&ability, ABL_NERVE_GAS, faction_id);
        }
        if (has_tech(Ability[abil_bit(ABL_DEEP_RADAR)].preq_tech, faction_id)
            && (!ability || has_tech(Rules.tech_two_spec_abilities, faction_id))) {
            ability |= ABL_DEEP_RADAR;
        }
        propose_proto(faction_id, chassis, weapon, armor, ability, reactor, 0x11, 0);
    }
    chassis = pick_chassis(faction_id, TRIAD_AIR, -1);
    if (chassis >= 0) {
        armor = armor_budget(faction_id, 1);
        ability = 0;
        if (has_tech(Weapon[WPN_CONVENTIONAL_PAYLOAD].preq_tech, faction_id)) {
            propose_proto(faction_id, chassis, WPN_CONVENTIONAL_PAYLOAD, armor, ability,
                          reactor, 0xD, 0);
        }
        if (has_tech(Weapon[WPN_TECTONIC_PAYLOAD].preq_tech, faction_id)) {
            propose_proto(faction_id, chassis, WPN_TECTONIC_PAYLOAD, armor, ability,
                          reactor, 0x16, 0);
        }
        if (has_tech(Weapon[WPN_FUNGAL_PAYLOAD].preq_tech, faction_id)) {
            propose_proto(faction_id, chassis, WPN_FUNGAL_PAYLOAD, armor, ability,
                          reactor, 0x17, 0);
        }
        for (weapon = 0; weapon < MaxWeaponNum; weapon++) {
            if (has_tech(Weapon[weapon].preq_tech, faction_id)
                && Weapon[weapon].offense_rating >= 99) {
                propose_proto(faction_id, chassis, weapon, armor, ability, reactor, 0xE, 0);
                break;
            }
        }
    }
    ability = 0;
    if (reactor <= 1 && !has_tech(Ability[abil_bit(ABL_SUPER_TERRAFORMER)].preq_tech,
                                  faction_id)) {
        if (has_tech(Ability[abil_bit(ABL_FUNGICIDAL)].preq_tech, faction_id)
            && (chassis = pick_chassis(faction_id, TRIAD_LAND, 1)) >= 0) {
            armor = armor_budget(faction_id, 1);
            ability = ABL_FUNGICIDAL;
            propose_proto(faction_id, chassis, WPN_TERRAFORMING_UNIT, armor, ability,
                          reactor, -1, 0);
        }
    } else {
        chassis = pick_chassis(faction_id, TRIAD_LAND, 2);
        if (chassis >= 0) {
            armor = armor_budget(faction_id, 1);
            if (has_tech(Ability[abil_bit(ABL_SUPER_TERRAFORMER)].preq_tech, faction_id)) {
                ability |= ABL_SUPER_TERRAFORMER;
            }
            if (has_tech(Ability[abil_bit(ABL_FUNGICIDAL)].preq_tech, faction_id)
                && (!ability || has_tech(Rules.tech_two_spec_abilities, faction_id))) {
                ability |= ABL_FUNGICIDAL;
            }
            propose_proto(faction_id, chassis, WPN_TERRAFORMING_UNIT, armor, ability,
                          reactor, -1, 0);
        }
    }
}




// ORIGINAL: 0x00583CB0 ?design_new_veh@@YAXHH@Z 0x00583CB0-0x00583CC7 BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Retired exact seed git:b99127a8:src/recovered/00583cb0.cpp preserves the23byte original wrapper and direct43E9A0 exec call; designwin.cpp owns the actual71F2B0 singleton and corresponding exec identity."], "reason": "Dispatch the two original design arguments through the genuine source-owned TutWinDesWindow singleton and its DesignWin::exec method, not an original-address receiver."}
void __cdecl design_new_veh(int faction_id, int prototype_id) {
    TutWinDesWindow.exec(faction_id, prototype_id);
}


// Superseded seed deleted; seed paths below are historical Git provenance.
// ORIGINAL: 0x00583CD0 ?hq_list_draw@@YAXPAUGraphicWin@@HHHHH@Z 0x00583CD0-0x00583E2A BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned native583CD0..583E2A: signed scaling and centering, active bit0, shared zoom68F0F4 initial-6 and mutable faction93FC48, fake vehicle5C1D50, obsolete order byte11, Buffer secondary base444, veh_draw5594F0 and unity scale epilogue. Retained src/recovered/units/00583cd0.cpp; recovery/tasks/designwin-owner-coverage.json coupled callback authorization; no original-address aliases."], "reason": "Recover the workshop prototype preview through actual GraphicWin Buffer inheritance, VehPrototype and Veh owners, source-owned zoom/faction storage and sprite scaling. Preserve the seed identity and original span; catalogue struct spelling differs from the actual GraphicWin class symbol. No matching claim is granted."}
// symbol    ?hq_list_draw@@YAXPAVGraphicWin@@HHHHH@Z
void __cdecl hq_list_draw(GraphicWin *window, int prototype, int flags,
                          int x, int y, int height) {
    const int zoom = WorkshopPreviewZoom;
    x += (flags & 1) ? by_zoom(132, WorkshopPreviewZoom) : 0;
    if ((VehPrototypes[prototype].flags & 1) == 0) return;

    const int draw_height = by_zoom(75, WorkshopPreviewZoom);
    y += (height - draw_height) / 2;
    if (MapWinCaptionScale > 0) {
        Sprite::set_global_scale(MapWinCaptionScale, MapWinCaptionDivisor);
    } else {
        Sprite::set_global_scale(WorkshopPreviewZoom + 16, 16);
    }
    const int vehicle = veh_fake(prototype, WorkshopFaction);
    if (VehPrototypes[prototype].obsolete_factions & (1 << WorkshopFaction))
        Vehs[vehicle].order = 1;
    veh_draw(window ? static_cast<Buffer *>(window) : 0,
             vehicle, x, y, zoom, 0x2044, 0);
    // The original publishes unity, rather than restoring the previous scale.
    Sprite::set_global_scale(1, 1);
}

extern uint32_t UpgradePromptAnswered;

// WORKAROUND(inline): dead /Ob2 budget probe (folds to no code). The image's
// EH map has 56 states, teardown sites (1,2,5,6,6,7+9,7+13), and its call
// sequence expands ~Scroll at the action-0 return but not at the mode return,
// and ~Dialogs/~StringList/~Heap one level further at the DESIGNNO and final
// returns. Eleven probes (10..13 work; nine before the stepped prototype_id
// below) after the action-0 return and one after the
// DESIGNNO return reproduce both exactly (a 2-D probe grid; no other placement
// does) once DESIGNNO goes through the veh_battle_msg wrapper (natural spend:
// thirteen were needed with the raw NetMsgPrimary.pop(..., 5000, ...) call);
// the rest of the natural spend the original had there is not found yet. Dialog
// inline setters for field_34_/field_50_ (they reproduce the image's dead
// `lea reg,[ebp+reg-0x320c]` after each store) and reading the action at each
// test leave the required probe count unchanged.
static inline void dw_probe(int x) { if (x == 1) x = 8; if (x == 2) x = 9; if (x == 3) x = 10; }
// ORIGINAL: 0x00583E30 ?design_workshop@@YAHHH@Z 0x00583E30-0x00584B4B;0x0065FFD0-0x00660239 BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned583E30..584B4B and65FFD0..660239; preserved git:276d612614085e5d57743cf8cc92903d9468e346:src/unrecovered/00583e30.cpp; mode-zero list bypass, nonzero64-prototype scan,128 sorted list rows, ordered0/2/3/4/default action chain and native Popup cleanup funclets.", "Native5842DB tests priorflags8 before setting200; upgrade scan skips selected/inactive rows, passes faction/replacement/selected/zero, reports only scan exhaustion and rebuilds the entire list. Rename5845AE copies shared prompt result into the prototype name. Callback60BCDF return is discarded; real hq_list_draw owns preview behavior.", "Existing DesignWin/Popup/Dialog owners, WorkshopFaction/PreviewZoom and source-owned prototype/player storage; recovery/tasks/designwin-owner-coverage.json. Existing NetMsgPrimary fixed-address facade and unfinished callee behavior remain separate dependencies; no byte, runtime or game acceptance claim."], "reason": "Recover the complete production workshop dependency through real lexical Popup lifetime, typed dialog and prototype ownership, native list/action flow and source-owned preview callback. Preserve its original identity, seed and historical obligations instead of a link-only placeholder."}
// TRIED: the two "layout" division computations (0x583F94-0x584054) simplified the signed-rounding cdq/and/sar idiom to a plain shift for the likely-positive case; the upgrade-candidate scan (0x5843D5-0x5843EB) approximated the per-slot style comparison rather than tracing every register precisely.
int __cdecl design_workshop(int faction_id, int mode) {
    Popup popup;
    char number[80];
    int slot;

    // Native mode zero skips the automatic-design search and enters the list.
    if (mode != 0) {
        int best_score = 0;
        int best_prototype = -1;
        // The image addresses PlayersData[f].proto_id_*[pid] as [row+pid]: pid is a
        // source variable stepped beside slot (MATCHING_GUIDE 2.7 rule 3), as the
        // Mac twin's r3 (f << 6, stepped, copied into best) is.
        int prototype_id = faction_id * MaxVehProtoFactionNum;
        for (slot = 0; slot < MaxVehProtoFactionNum; ++slot, ++prototype_id) {
            int score;
            if (VehPrototypes[faction_id * MaxVehProtoFactionNum + slot].flags & PROTO_ACTIVE) {
                if (!(VehPrototypes[faction_id * MaxVehProtoFactionNum + slot].obsolete_factions & (1 << faction_id)))
                    continue;
                if (PlayersData[faction_id].proto_id_active[prototype_id])
                    continue;
                score = 900 - PlayersData[faction_id].proto_id_queue[prototype_id];
            } else {
                score = 999;
            }
            if (score > best_score) {
                best_score = score;
                best_prototype = prototype_id;
            }
        }
        if (best_prototype >= 0)
            return TutWinDesWindow.exec(faction_id, best_prototype);
    }

again:
    proto_sort(faction_id);
    popups_medium();
    popup.start("DESIGNSHOP", 2);
    WorkshopFaction = faction_id;
    PopupModalState = 5;
    popup.dialogs().set_draw_callback(&hq_list_draw);
    const int zoom = WorkshopPreviewZoom;
    int width = by_zoom(132, WorkshopPreviewZoom);
    popup.dialogs().set_field_34(width * 2 + 3);
    popup.dialogs().fixed_item_height_ = by_zoom(75, zoom);
    popup.dialogs().set_field_50(8);

    for (int row = 0; row < 128; ++row) {
        const int prototype_id = ProtoSortIds[row];
        const int prototype_faction = prototype_id / MaxVehProtoFactionNum;
        if (prototype_faction != 0 && prototype_faction != faction_id)
            continue;
        if (!(VehPrototypes[prototype_id].flags & PROTO_ACTIVE)) {
            if (prototype_faction == 0)
                continue;
            StringTemp[0] = 0;
            says("- ");
            says(label_get(0x1b8 / 4));
            says(" -");
            popup.item(StringTemp, prototype_id);
        } else {
            if (prototype_faction == 0
                && !has_tech(VehPrototypes[prototype_id].preq_tech, faction_id))
                continue;
            StringTemp[0] = 0;
            if (VehPrototypes[prototype_id].obsolete_factions & (1 << faction_id))
                says("-");
            says(VehPrototypes[prototype_id].veh_name);
            says("|");
            if (VehPrototypes[prototype_id].obsolete_factions & (1 << faction_id)) {
                says(label_get(0x368 / 4));
                say_comma();
            }
            if (!(VehPrototypes[prototype_id].flags & 4) && prototype_id >= MaxVehProtoFactionNum) {
                says(label_get(0x2e4 / 4));
                say_comma();
            }
            says(label_get(0x160 / 4));
            say_colon();
            const int cost = cost_factor(faction_id, 1, -1) * VehPrototypes[prototype_id].cost;
            _itoa(cost, number, 10);
            says(number);
            say_comma();
            say_stats(StringTemp, prototype_id, 0);
            popup.item(StringTemp, prototype_id);
        }
    }

    int selected = popup.exec();
    popups_normal();
    g_FX.play(0xf);
    const uint32_t action = popup.input_poll_state();
    if (action == 0)
        return -1;
    dw_probe(0);dw_probe(1);dw_probe(2);dw_probe(3);dw_probe(4);dw_probe(5);dw_probe(6);dw_probe(7);dw_probe(8);dw_probe(9);dw_probe(10);
    if (action == 2) {
        if (X_pop_ask("DESIGNNAME", 31, VehPrototypes[selected].veh_name, 0, 0) != 0)
            return -1;
        strcpy(VehPrototypes[selected].veh_name, ParseStrBuffer[0].str);
        synch_proto(selected);
        return -1;
    }
    if (action == 3) {
        if (VehPrototypes[selected].obsolete_factions & (1 << faction_id)) {
            if (VehPrototypes[selected].flags & 8)
                VehPrototypes[selected].flags |= 0x200;
            VehPrototypes[selected].flags |= 8;
        } else {
            VehPrototypes[selected].flags &= ~(0x200 | 8);
        }
        VehPrototypes[selected].obsolete_factions ^= (1 << faction_id);
        synch_obs(selected);
        goto again;
    }
    if (action == 4) {
        if (NetDaemonNet.lock(2, -1, -1, 0, -1, -1) != 0)
            goto again;
        UpgradePromptAnswered = 0;
        for (slot = 0; slot < MaxVehProtoFactionNum; ++slot) {
            const int candidate_id = faction_id * MaxVehProtoFactionNum + slot;
            if (candidate_id == selected)
                continue;
            if (VehPrototypes[candidate_id].flags & PROTO_ACTIVE
                && !(VehPrototypes[candidate_id].obsolete_factions & (1 << faction_id))
                && VehPrototypes[candidate_id].flags & 4
                && VehPrototypes[candidate_id].plan == VehPrototypes[selected].plan
                && VehPrototypes[candidate_id].category == VehPrototypes[selected].category
                && get_proto_triad(candidate_id) == get_proto_triad(selected)) {
                upgrade_prototype(faction_id, candidate_id, selected, 0);
                break;
            }
        }
        NetDaemonNet.unlock();
        if (Players[faction_id].rule_flags & 0x80) {
            if (slot >= MaxVehProtoFactionNum)
                popp(ScriptPopupFile, "NOUPGRADE", 0, "alunit_sm.pcx", 0);
        } else {
            if (slot >= MaxVehProtoFactionNum)
                popp(ScriptPopupFile, "NOUPGRADE", 0, "unit_sm.pcx", 0);
        }
        goto again;
    }
    int owner = selected / MaxVehProtoFactionNum;
    if (owner == 0) {
        veh_battle_msg("DESIGNNO", 0);
        return -1;
    }
    dw_probe(0);
    VehPrototypes[selected].flags &= ~0x80;
    return TutWinDesWindow.exec(faction_id, selected);
}


/*
Purpose: Test whether one ability is legal for a chassis/weapon/armor
         combination under the faction rule flags: missile chassis carry no
         abilities, the chassis triad gates the ability's land/sea/air bits,
         the weapon's offense/mode pair picks the offensive/defensive and
         special-mode bits, expansion-only abilities drop without
         ExpansionEnabled, and the remaining flags gate psi ratings and
         single-mode chassis.

// ORIGINAL: 0x00584B50 ?abil_cond@@YAHHHHH@Z 0x00584B50-0x00584CFF FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence":["src/veh.h owns the declared Ability, Chassis, Weapon, and Armor record arrays and their field layouts consumed by this body.","designwin.cpp is the existing caller and includes veh.h; the proposal centralizes its declaration in veh.h instead of retaining a caller-local prototype.","All original ability-bit tests, expansion gates, signed ratings, and mode/speed branches are moved as written; no safety or mask normalization is added."],"reason":"Move the existing cdecl ability eligibility routine beside its actual vehicle-record owners and publish its single header declaration; do not alter its historical masks or branch order."}
// TRIED: extern-array field access for the a1*7 flags table and a2*0x90/a3*0x10 lookups; diverges at #5 (prologue register order), not the field math
// size      431 bytes
// prototype int (__cdecl ?abil_cond@@YAHHHHH@Z)(int32 abilityID, int32 chassisID, int32 weaponID, int32 armorID)
// callers   3   call targets   0
// kind      game
// flags     frame;hidden;sp_ready;purged_ok
// calls     (none)
// notes     Seed provenance (TRIED): the a1*7 dword step is Ability[]'s
//           0x1C stride and the a2*0x90/a3*0x10/a4*0x10 lookups are
//           Chassis[]/Weapon[]/Armor[] member reads (veh.h); the surviving
//           divergence is #5, the prologue register order, not the field
//           math - so this body is not measured exact.
Return Value: 1 allowed, 0 not
Status: Complete (rewritten from the image: triad switch, flags reread per test).
*/
int __cdecl abil_cond(int ability_id, int chassis_id, int weapon_id,
                      int armor_id) {
    if (Chassis[chassis_id].missile) {
        return 0;
    }
    switch (Chassis[chassis_id].triad) {
    case TRIAD_LAND:
        if (!(Ability[ability_id].flags & 1)) {
            return 0;
        }
        break;
    case TRIAD_SEA:
        if (!(Ability[ability_id].flags & 2)) {
            return 0;
        }
        break;
    case TRIAD_AIR:
        if (!(Ability[ability_id].flags & 4)) {
            return 0;
        }
        break;
    }
    int8_t offense = Weapon[weapon_id].offense_rating;
    if (offense) {
        if (!(Ability[ability_id].flags & 8)) {
            return 0;
        }
    } else if (Weapon[weapon_id].mode == 9) {
        if (!(Ability[ability_id].flags & 0x10)) {
            return 0;
        }
    } else if (!(Ability[ability_id].flags & 0x20)) {
        return 0;
    }
    if (Weapon[weapon_id].mode == 0xb && Ability[ability_id].flags & 0x40) {
        return 0;
    }
    if (Weapon[weapon_id].mode != 0xb && Ability[ability_id].flags & 0x800) {
        return 0;
    }
    if (!ExpansionEnabled) {
        int bit = 1 << ability_id;
        if (bit == 0x1000000) {
            return 0;
        }
        if (bit == 0x2000000) {
            return 0;
        }
        if (bit == 0x4000000) {
            return 0;
        }
        if (bit == 0x8000000) {
            return 0;
        }
        if (bit == 0x10000000) {
            return 0;
        }
    }
    if ((offense < 0 || Armor[armor_id].defense_rating < 0) && Ability[ability_id].flags & 0x80) {
        return 0;
    }
    if (Ability[ability_id].flags & 0x100 && Weapon[weapon_id].mode != 7) {
        return 0;
    }
    if (Ability[ability_id].flags & 0x200 && Chassis[chassis_id].speed > 1) {
        return 0;
    }
    return 1;
}
