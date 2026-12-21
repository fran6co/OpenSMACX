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
