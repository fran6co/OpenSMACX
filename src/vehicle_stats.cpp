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
#include "general.h"
#include "alpha.h"
#include "veh.h"
#include "strings.h"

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
    itoa(off_rating, num_buf, 10);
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
// RECOVERY_LITERAL: v1 0x0068F118 0x0068F11A $SG49684 0x0057D6D0
        strcat(stat, "<");
    }
    int def_rating = armor_proto(proto_id, -1, 0);
    itoa(def_rating, num_buf, 10);
    strcat(stat, num_buf);
    if (has_abil(proto_id, ABL_COMM_JAMMER)) {
// RECOVERY_LITERAL: v1 0x0068F11C 0x0068F11E $SG49687 0x0057D6D0
        strcat(stat, "+");
    }
    if (has_abil(proto_id, ABL_TRANCE)) {
// RECOVERY_LITERAL: v1 0x0068F120 0x0068F122 $SG49689 0x0057D6D0
        strcat(stat, "t");
    }
    if (has_abil(proto_id, ABL_AAA)) {
// RECOVERY_LITERAL: v1 0x0068F124 0x0068F126 $SG49691 0x0057D6D0
        strcat(stat, ">");
    }
    if (VehPrototypes[proto_id].armor_id == ARM_PULSE_3_ARMOR
        || VehPrototypes[proto_id].armor_id == ARM_PULSE_8_ARMOR) {
// RECOVERY_LITERAL: v1 0x0068F128 0x0068F12A $SG49694 0x0057D6D0
        strcat(stat, "p");
    }
    if (VehPrototypes[proto_id].armor_id == ARM_RESONANCE_3_ARMOR
        || VehPrototypes[proto_id].armor_id == ARM_RESONANCE_8_ARMOR) {
// RECOVERY_LITERAL: v1 0x0068F12C 0x0068F12E $SG49697 0x0057D6D0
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
// RECOVERY_LITERAL: v1 0x0068F130 0x0068F132 $SG49705 0x0057D7D0
        strcat(stat, "?"); // PSI
    } else if (off_rating >= 99) {
// RECOVERY_LITERAL: v1 0x0068F134 0x0068F136 $SG49708 0x0057D7D0
        strcat(stat, "*");
    } else {
        say_offense(stat, proto_id);
    }
// RECOVERY_LITERAL: v1 0x0068F138 0x0068F13A $SG49710 0x0057D7D0
    strcat(stat, "-");
    if (get_proto_defense_rating(proto_id) < 0) {
// RECOVERY_LITERAL: v1 0x0068F13C 0x0068F13E $SG49712 0x0057D7D0
        strcat(stat, "?");
    } else {
        say_defense(stat, proto_id);
    }
// RECOVERY_LITERAL: v1 0x0068F140 0x0068F142 $SG49714 0x0057D7D0
    strcat(stat, "-");
    int speed = speed_proto(proto_id) / Rules.move_rate_roads;
    itoa(speed, num_buf, 10);
    strcat(stat, num_buf);
    if (VehPrototypes[proto_id].reactor_id > RECT_FISSION) {
// RECOVERY_LITERAL: v1 0x0068F144 0x0068F146 $SG49717 0x0057D7D0
        strcat(stat, "*");
        itoa(VehPrototypes[proto_id].reactor_id, num_buf, 10);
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
    itoa(speed, num_buf, 10);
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
        itoa(VehPrototypes[proto_id].reactor_id, num_buf, 10);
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
                itoa(VehPrototypes[proto_id].carry_capacity, num_buf, 10);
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
            itoa(VehPrototypes[proto_id].carry_capacity, num_buf, 10);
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
        itoa(speed, num_buf, 10);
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
        itoa(VehPrototypes[proto_id].reactor_id, num_buf, 10);
        strcat(stat, num_buf);
        paren_off(stat);
    }
}
