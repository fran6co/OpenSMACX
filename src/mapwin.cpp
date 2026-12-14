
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
// ORIGINAL: 0x00421880 ?on_redraw@thunk1_MapWin@@QAEXXZ 0x00421880-0x00421888 FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned constructor ??0MapWin@@QAE@H@Z at 0x004626E0 stores the MapWin view table at 0066A57C.", "Pinned view slot +0x30 contains original thunk VA 00421880.", "Original full-span receiver adjustment is sub ecx, dword ptr [ecx - 4]; its tail reaches 0046B1D0 (?on_redraw@MapWin@@QAEXXZ).", "The original tail target ?on_redraw@MapWin@@QAEXXZ is source-mapped in /home/fran6co/code/OpenSMACX/src/mapwin.cpp; the MapWin class-view entry is owned by src/mapwin.cpp."], "reason": "Bind the original receiver-adjustor identity to the typed callback source-mapped in /home/fran6co/code/OpenSMACX/src/mapwin.cpp through the compiler-generated MapWin class-view entry owned by src/mapwin.cpp; no adapter body or vtable is authored."}
// symbol    ?on_redraw@MapWin@@$4PPPPPPPM@A@AEXXZ
// kind game
// ORIGINAL: 0x004218A0 ?on_sys_close@thunk1_MapWin@@QAEXXZ 0x004218A0-0x004218A8 FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned constructor ??0MapWin@@QAE@H@Z at 0x004626E0 stores the MapWin view table at 0066A57C.", "Pinned view slot +0x38 contains original thunk VA 004218A0.", "Original full-span receiver adjustment is sub ecx, dword ptr [ecx - 4]; its tail reaches 0046F880 (?on_sys_close@MapWin@@QAEXXZ).", "The original tail target ?on_sys_close@MapWin@@QAEXXZ is source-mapped in /home/fran6co/code/OpenSMACX/src/mapwin.cpp; the MapWin class-view entry is owned by src/mapwin.cpp."], "reason": "Bind the original receiver-adjustor identity to the typed callback source-mapped in /home/fran6co/code/OpenSMACX/src/mapwin.cpp through the compiler-generated MapWin class-view entry owned by src/mapwin.cpp; no adapter body or vtable is authored."}
// symbol    ?on_sys_close@MapWin@@$4PPPPPPPM@A@AEXXZ
// kind game
// ORIGINAL: 0x004218C0 ?on_left_click@thunk1_MapWin@@QAEXHH@Z 0x004218C0-0x004218C8 FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned constructor ??0MapWin@@QAE@H@Z at 0x004626E0 stores the MapWin view table at 0066A57C.", "Pinned view slot +0x4C contains original thunk VA 004218C0.", "Original full-span receiver adjustment is sub ecx, dword ptr [ecx - 4]; its tail reaches 0046EBA0 (?on_left_click@MapWin@@QAEXHH@Z).", "The original tail target ?on_left_click@MapWin@@QAEXHH@Z is source-mapped in /home/fran6co/code/OpenSMACX/src/mapwin.cpp; the MapWin class-view entry is owned by src/mapwin.cpp."], "reason": "Bind the original receiver-adjustor identity to the typed callback source-mapped in /home/fran6co/code/OpenSMACX/src/mapwin.cpp through the compiler-generated MapWin class-view entry owned by src/mapwin.cpp; no adapter body or vtable is authored."}
// symbol    ?on_left_click@MapWin@@$4PPPPPPPM@A@AEXHH@Z
// kind game
// ORIGINAL: 0x004218D0 ?on_left_down@thunk1_MapWin@@QAEXHH@Z 0x004218D0-0x004218D8 FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned constructor ??0MapWin@@QAE@H@Z at 0x004626E0 stores the MapWin view table at 0066A57C.", "Pinned view slot +0x50 contains original thunk VA 004218D0.", "Original full-span receiver adjustment is sub ecx, dword ptr [ecx - 4]; its tail reaches 0046ED30 (?on_left_down@MapWin@@QAEXHH@Z).", "The original tail target ?on_left_down@MapWin@@QAEXHH@Z is source-mapped in /home/fran6co/code/OpenSMACX/src/mapwin.cpp; the MapWin class-view entry is owned by src/mapwin.cpp."], "reason": "Bind the original receiver-adjustor identity to the typed callback source-mapped in /home/fran6co/code/OpenSMACX/src/mapwin.cpp through the compiler-generated MapWin class-view entry owned by src/mapwin.cpp; no adapter body or vtable is authored."}
// symbol    ?on_left_down@MapWin@@$4PPPPPPPM@A@AEXHH@Z
// kind game
// ORIGINAL: 0x004218E0 ?on_left_up@thunk1_MapWin@@QAEXHH@Z 0x004218E0-0x004218E8 FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned constructor ??0MapWin@@QAE@H@Z at 0x004626E0 stores the MapWin view table at 0066A57C.", "Pinned view slot +0x54 contains original thunk VA 004218E0.", "Original full-span receiver adjustment is sub ecx, dword ptr [ecx - 4]; its tail reaches 0046EFF0 (?on_left_up@MapWin@@QAEXHH@Z).", "The original tail target ?on_left_up@MapWin@@QAEXHH@Z is source-mapped in /home/fran6co/code/OpenSMACX/src/mapwin.cpp; the MapWin class-view entry is owned by src/mapwin.cpp."], "reason": "Bind the original receiver-adjustor identity to the typed callback source-mapped in /home/fran6co/code/OpenSMACX/src/mapwin.cpp through the compiler-generated MapWin class-view entry owned by src/mapwin.cpp; no adapter body or vtable is authored."}
// symbol    ?on_left_up@MapWin@@$4PPPPPPPM@A@AEXHH@Z
// kind game
// ORIGINAL: 0x004218F0 ?on_right_click@thunk1_MapWin@@QAEXHH@Z 0x004218F0-0x004218F8 FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned constructor ??0MapWin@@QAE@H@Z at 0x004626E0 stores the MapWin view table at 0066A57C.", "Pinned view slot +0x58 contains original thunk VA 004218F0.", "Original full-span receiver adjustment is sub ecx, dword ptr [ecx - 4]; its tail reaches 0046EBE0 (?on_right_click@MapWin@@QAEXHH@Z).", "The original tail target ?on_right_click@MapWin@@QAEXHH@Z is source-mapped in /home/fran6co/code/OpenSMACX/src/mapwin.cpp; the MapWin class-view entry is owned by src/mapwin.cpp."], "reason": "Bind the original receiver-adjustor identity to the typed callback source-mapped in /home/fran6co/code/OpenSMACX/src/mapwin.cpp through the compiler-generated MapWin class-view entry owned by src/mapwin.cpp; no adapter body or vtable is authored."}
// symbol    ?on_right_click@MapWin@@$4PPPPPPPM@A@AEXHH@Z
// kind game
// ORIGINAL: 0x00421900 ?on_right_down@thunk1_MapWin@@QAEXHH@Z 0x00421900-0x00421908 FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned constructor ??0MapWin@@QAE@H@Z at 0x004626E0 stores the MapWin view table at 0066A57C.", "Pinned view slot +0x5C contains original thunk VA 00421900.", "Original full-span receiver adjustment is sub ecx, dword ptr [ecx - 4]; its tail reaches 0046EC10 (?on_right_down@MapWin@@QAEXHH@Z).", "The original tail target ?on_right_down@MapWin@@QAEXHH@Z is source-mapped in /home/fran6co/code/OpenSMACX/src/mapwin.cpp; the MapWin class-view entry is owned by src/mapwin.cpp."], "reason": "Bind the original receiver-adjustor identity to the typed callback source-mapped in /home/fran6co/code/OpenSMACX/src/mapwin.cpp through the compiler-generated MapWin class-view entry owned by src/mapwin.cpp; no adapter body or vtable is authored."}
// symbol    ?on_right_down@MapWin@@$4PPPPPPPM@A@AEXHH@Z
// kind game
// ORIGINAL: 0x00421910 ?on_left_double_click@thunk1_MapWin@@QAEXHH@Z 0x00421910-0x00421918 FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned constructor ??0MapWin@@QAE@H@Z at 0x004626E0 stores the MapWin view table at 0066A57C.", "Pinned view slot +0x70 contains original thunk VA 00421910.", "Original full-span receiver adjustment is sub ecx, dword ptr [ecx - 4]; its tail reaches 0046EBD0 (?on_left_double_click@MapWin@@QAEXHH@Z).", "The original tail target ?on_left_double_click@MapWin@@QAEXHH@Z is source-mapped in /home/fran6co/code/OpenSMACX/src/mapwin.cpp; the MapWin class-view entry is owned by src/mapwin.cpp."], "reason": "Bind the original receiver-adjustor identity to the typed callback source-mapped in /home/fran6co/code/OpenSMACX/src/mapwin.cpp through the compiler-generated MapWin class-view entry owned by src/mapwin.cpp; no adapter body or vtable is authored."}
// symbol    ?on_left_double_click@MapWin@@$4PPPPPPPM@A@AEXHH@Z
// kind game
// ORIGINAL: 0x00421930 ?on_button_clicked@thunk1_MapWin@@QAEXH@Z 0x00421930-0x00421938 FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned constructor ??0MapWin@@QAE@H@Z at 0x004626E0 stores the MapWin view table at 0066A57C.", "Pinned view slot +0xB0 contains original thunk VA 00421930.", "Original full-span receiver adjustment is sub ecx, dword ptr [ecx - 4]; its tail reaches 0046F8C0 (?on_button_clicked@MapWin@@QAEXH@Z).", "The original tail target ?on_button_clicked@MapWin@@QAEXH@Z is source-mapped in /home/fran6co/code/OpenSMACX/src/mapwin.cpp; the MapWin class-view entry is owned by src/mapwin.cpp."], "reason": "Bind the original receiver-adjustor identity to the typed callback source-mapped in /home/fran6co/code/OpenSMACX/src/mapwin.cpp through the compiler-generated MapWin class-view entry owned by src/mapwin.cpp; no adapter body or vtable is authored."}
// symbol    ?on_button_clicked@MapWin@@$4PPPPPPPM@A@AEXH@Z
// kind game
// ORIGINAL: 0x00421940 ?on_nc_hittest@thunk1_MapWin@@QAEXHH@Z 0x00421940-0x00421948 FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned constructor ??0MapWin@@QAE@H@Z at 0x004626E0 stores the MapWin view table at 0066A57C.", "Pinned view slot +0x12C contains original thunk VA 00421940.", "Original full-span receiver adjustment is sub ecx, dword ptr [ecx - 4]; its tail reaches 0046F660 (?on_nc_hittest@MapWin@@QAEXHH@Z).", "The original tail target ?on_nc_hittest@MapWin@@QAEXHH@Z is source-mapped in /home/fran6co/code/OpenSMACX/src/mapwin.cpp; the MapWin class-view entry is owned by src/mapwin.cpp."], "reason": "Bind the original receiver-adjustor identity to the typed callback source-mapped in /home/fran6co/code/OpenSMACX/src/mapwin.cpp through the compiler-generated MapWin class-view entry owned by src/mapwin.cpp; no adapter body or vtable is authored."}
// symbol    ?on_nc_hittest@MapWin@@$4PPPPPPPM@A@AEHHH@Z
// kind game
// ORIGINAL: 0x00462080 _$E26 0x00462080-0x00462098 FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot0x682540 selects initializer0x462080..0x462098 and registers exit0x4620a0..0x4620b4; complete independent decode establishes both ends.", "Original operations identify storage0x7d4060, source object?FarmMapWindow@@3VMapWin@@A. MainInterface uses constructor45EF10/destructor45EB80; FarmMap uses virtual-base constructor4626E0 with hidden most-derived argument1 and exit receiver7F5ACC calling own-part420F90 then virtual GraphicWin5D4DD0.", "Fresh physical mapwin.cpp COFF selects _$E26 via .CRT$XCU and registers _$E24, both naming the genuine global. The corrected declarations and actual linked table initialize MainInterface before FarmMap, matching original slots682534/682540; C++ owns reverse destruction and virtual-base lifetime.", "Current compiler-local symbols interpret present emission, not original debug names or historical TU identity. The bounded two-object ordering does not establish complete CRT order, strict linked preservation, runtime or game acceptance."], "reason": "Bind original startup to genuine source-owned ?FarmMapWindow@@3VMapWin@@A compiler-generated lifetime after correcting declaration order; no hand-authored callback or explicit virtual-base flag."}
// symbol    _$E16
// ORIGINAL: 0x004620A0 _$E24 0x004620A0-0x004620B4 FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned CRT slot0x682540 selects initializer0x462080..0x462098 and registers exit0x4620a0..0x4620b4; complete independent decode establishes both ends.", "Original operations identify storage0x7d4060, source object?FarmMapWindow@@3VMapWin@@A. MainInterface uses constructor45EF10/destructor45EB80; FarmMap uses virtual-base constructor4626E0 with hidden most-derived argument1 and exit receiver7F5ACC calling own-part420F90 then virtual GraphicWin5D4DD0.", "Fresh physical mapwin.cpp COFF selects _$E26 via .CRT$XCU and registers _$E24, both naming the genuine global. The corrected declarations and actual linked table initialize MainInterface before FarmMap, matching original slots682534/682540; C++ owns reverse destruction and virtual-base lifetime.", "Current compiler-local symbols interpret present emission, not original debug names or historical TU identity. The bounded two-object ordering does not establish complete CRT order, strict linked preservation, runtime or game acceptance."], "reason": "Bind original exit to genuine source-owned ?FarmMapWindow@@3VMapWin@@A compiler-generated lifetime after correcting declaration order; no hand-authored callback or explicit virtual-base flag."}
// symbol    _$E14
// click's base-routing Popup uses BasePop's item and exec() wrappers, which
// expand to the image's direct Dialogs::item and exec(0, 0) calls.
#include "stdafx.h"
#include "font_metrics.h"
#include "interface_fonts.h"
#include "rectangle_operations.h"
#include "popup_fonts.h"
#include "terraforming.h"

// MapWin constructor-installed Win branch: capture4, resize13, mouse17, update63.
// Table start is observed in the original constructor; full extent remains unknown.
// RECOVERY_GENERATED: v1 vtable 0x0066A57C 0x0066A6E4 ??_7MapWin@@6BWin@@@ 0x004626E0
// RECOVERY_GENERATED: v1 vtable 0x0066A574 ? ??_7MapWin@@6BBuffer@@@ 0x004626E0
#include "mapwin.h"
#include "lock.h"      // map_tile_bytes() - terrain_fixup walks its records
#include "console.h"
#include "planwin.h"   // PlanWindow is the complete MapWin-derived singleton.
#include "diplopop.h"  // PlanWin receiver checks popup visibility.
#include "tutwin.h"    // TutorialWindow - draw_cursor ends on its draw_arrow
#include "statuswin.h"
#include "worldwin.h"
#include "spritebox.h"
#include "net_class.h"
#include "texture.h"
#include "sprite.h"    // g_TER1_* band: gen_terrain_poly's sprite receivers
#include "random.h"    // Random local_rand - gen_terrain_poly's per-tile roll
#include "path.h"      // Paths.get and the route-preview pathfinder.
#include "general.h"   // range - veh.h's inline needs it (already below)
#include "game.h"      // ShadowColorTable/TerritoryColorTables/state globals
#include "veh.h"       // Vehs/VehPrototypes - the visibility walk
#include "base.h"      // Bases/base_at/crop_yield
#include "faction.h"   // PlayersData - visibility and treaty reads
#include "infowin.h"   // InfoFactionTextColors - the territory fill colours
#include "imagebutton.h"
#include "basewin.h"
#include "map.h"       // MapLongitudeBounds / MapLatitudeBounds / MapIsFlat / map_tiles
#include "general.h"   // mem_get, and the game-state flags the painters read
#include "strings.h"   // StringTemp is also the shared main-caption scratch buffer.
#include "win.h"
#include "alpha.h"     // Rules movement rate and label_get text lookup.
#include "pulldown.h"  // The context menu owns its live item and submenu rows.
#include "xpops.h"     // right_menu confirms the original whole-stack order.
#include "popup.h"     // click owns a genuine stack Popup for base routing.
#include "netmsg.h"    // NetMsgPrimary reports invalid inter-base routes.
#include "netdaemon.h" // click owns the vehicle/base lock interval.
#include "time.h"      // go_reset clears the prior capture/cursor state.
#include "win_pointer.h"
#include <cstring>
#include <stdlib.h>

// Inferred map-grid/storage contribution core. The address-bounded group
// includes map allocation and serialization, tile state, altitude/landmark
// operations, and their shared source-owned data. Its historical TU boundary
// remains unproved.

// Shared landmark lookups belong to these source arrays, not the old process.
// Direction data has 49 independently identified rows of five bytes; keep
// the following three-byte image gap out of the object. Initializers remain
// pinned ignored configure-time derivatives, not tracked binary dumps.
// RECOVERY_OBJECT: v2 0x00685684 0x00685779 ?AltDirectionTable@@3QBEB 0x005927D0
extern const unsigned char AltDirectionTable[49 * 5] = {
#include "terrain_alt_direction.inc"
};
// RECOVERY_OBJECT: v1 0x0068577C ?AltTemplateArid@@3QBEB
extern const unsigned char AltTemplateArid[113] = {
#include "terrain_landmark_arid.inc"
};
// RECOVERY_OBJECT: v1 0x006857F0 ?AltTemplateMoist@@3QBEB
extern const unsigned char AltTemplateMoist[113] = {
#include "terrain_landmark_moist.inc"
};
// RECOVERY_OBJECT: v1 0x00685864 ?AltTemplateFlat@@3QBEB
extern const unsigned char AltTemplateFlat[113] = {
#include "terrain_landmark_flat.inc"
};
// Pinned persistent reads cover 0x006858D8..0x00685908 and
// 0x00685908..0x0068593C in writable .data. These bounded windows do not
// establish original source constness, full allocation extents, or writers.
// RECOVERY_OBJECT: v2 0x006858D8 0x00685908 ?WorldCanyonOffsetValues@@3PAIA 0x005C7DFD
uint32_t WorldCanyonOffsetValues[12] = { 26, 27, 9, 1, 2, 0, 3, 4, 17, 23, 36, 35 };
// RECOVERY_OBJECT: v2 0x00685908 0x0068593C ?world_ridge_offset_val@@3PAIA 0x005C8299
uint32_t world_ridge_offset_val[13] = { 47, 44, 24, 20, 8, 7, 0, 5, 4, 17, 23, 35, 45 };
// RECOVERY_OBJECT: v1 0x0068593C ?AltTemplateRainy@@3QBEB
extern const unsigned char AltTemplateRainy[113] = {
#include "terrain_landmark_rainy.inc"
};
// RECOVERY_OBJECT: v1 0x006859B0 ?AltTemplateOcean@@3QBEB
extern const unsigned char AltTemplateOcean[113] = {
#include "terrain_landmark_ocean.inc"
};
// Shared renderer corner coordinates, formerly duplicated by map.h in each TU.
// Original get_alt reads signed dwords at (corner - 1) * 16 + neighbor * 4;
// alt_get_ocean_detail and the polygon renderer use the same four-by-four rows.
// RECOVERY_OBJECT: v2 0x00685EA0 0x00685EE0 ?CornerOffsetX@@3QAY03$$CBHA 0x00463FB9
const int CornerOffsetX[4][4] = {
    { -2, -1,  0, -1 },
    { -1,  0,  1,  0 },
    {  0,  1,  2,  1 },
    { -1,  0,  1,  0 },
};
// RECOVERY_OBJECT: v2 0x00685EE0 0x00685F20 ?CornerOffsetY@@3QAY03$$CBHA 0x00463FBF
const int CornerOffsetY[4][4] = {
    {  0, -1,  0,  1 },
    { -1, -2, -1,  0 },
    {  0, -1,  0,  1 },
    {  1,  0,  1,  2 },
};
// RECOVERY_OBJECT: v2 0x006861F0 0x00686330 ?OceanDetailShade@@3PAHA 0x00455400
int OceanDetailShade[80] = {
    37, 37, 37, 37, 37, 37, 36, 36, 36, 36,
    35, 35, 35, 35, 35, 25, 25, 25, 25, 25,
    25, 25, 25, 25, 25, 25, 25, 25, 25, 25,
    16, 16, 14, 13, 13, 12, 12, 11, 11, 10,
    10, 9, 9, 8, 8, 8, 7, 7, 6, 6,
    5, 5, 4, 4, 3, 3, 2, 1, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0
};
// RECOVERY_OBJECT: v1 0x007D3A78 ?AltBonusFlat@@3PADA
char AltBonusFlat[113];
// Both the writable rows and immutable templates have 113-byte accessed
// source windows. Original upper allocation bounds are unproved; their v1
// bindings claim starts only. Writable initial windows are loader-zero.
// RECOVERY_OBJECT: v1 0x007D3B74 ?AltBonusArid@@3PAEA
unsigned char AltBonusArid[113];
// RECOVERY_OBJECT: v1 0x007F64E8 ?AltBonusOcean@@3PADA
char AltBonusOcean[113];
// RECOVERY_OBJECT: v1 0x007F655C ?AltBonusRainy@@3PADA
char AltBonusRainy[113];
// RECOVERY_OBJECT: v1 0x007F65D0 ?AltBonusMoist@@3PADA
char AltBonusMoist[113];


// Eight pointer slots, initially zero; startup publishes slot0 at0x0058F1C1
// after constructing slots1..7. draw_tile bounds its walk at0x007D3C5C.
// RECOVERY_OBJECT: v2 0x007D3C3C 0x007D3C5C ?MapWinTable@@3PAPAVMapWin@@A 0x0058F040
MapWinSlots MapWinTable;

// The original startup pass writes all 256 dwords immediately after the
// map-window slots (with one intervening dword). Its consumers and meaning
// remain to be identified; keep the storage distinct from MapWinTable.
// RECOVERY_OBJECT: v2 0x007D3C60 0x007D4060 ?MapWinStartupWords@@3PAHA 0x00471030
int MapWinStartupWords[256];

// 0x007D3C28..0x007D3C38 - rectangle published by calculate_dimensions for
// the primary window: west/north/east/south map-view bounds, also consumed by
// MapWin::focus's base-window hit test.
// Original462A9F..462AEB publishes four adjacent dwords;46B330 passes their
// start to in_box. The loader supplies sixteen zero bytes, and both compiler
// flag sets emit a standalone tagRECT object. Do not absorb the next dword.
// RECOVERY_OBJECT: v2 0x007D3C28 0x007D3C38 ?MapWinPrimaryCorner@@3UtagRECT@@A 0x00462980
RECT MapWinPrimaryCorner;

void __cdecl help_any();
void __cdecl action_patrol(int vehicle_id, int x, int y);


/*
Purpose: Shore-edge detail for one corner of a tile whose scan found the coast.
Original Offset: n/a
Return Value: Detail value for the corner
Status: Complete

MSVC emitted each of the four occurrences as a four-entry jump table guarded by
an unsigned `cmp corner, 3 / ja`, with the out-of-range arm falling through to
the shared `return detail` after `detail` had already been loaded with 60. A
corner outside 0..3 is therefore 60 rather than undefined, and a negative one
takes the same arm because the compare is unsigned.

The four tables hold only two distinct values between them, 57 at 00462684 and
67 at 0046259F, and re-indexed by the direction the scan was looking in they
collapse to one rule: coast above the corner reads 67, coast below it reads 57.
That is the same 60 +7 / -3 shading the corner arm applies arithmetically.
*/
static inline int alt_shore_detail(int corner, int west, int north, int east, int south) {
    int detail = 60;
    switch (corner) {
      case 0:
        detail = west;
        break;
      case 1:
        detail = north;
        break;
      case 2:
        detail = east;
        break;
      case 3:
        detail = south;
        break;
    }
    return detail;
}

/*
Purpose: Is any of the eight tiles a tile's odd-q ring holds land?
// ORIGINAL: 0x004620C0 sub_4620c0 0x004620C0-0x00462184 FILE BYTE_EXACT
// symbol    ?is_land_near@@YAHHH@Z
// NO IMAGE CALLER AND NO IMAGE REFERENCE AT ALL, so the name is derived from
//        the body, not from a catalogue entry. The eight offsets it walks are
//        the first eight entries of map.h's VehMoveDeltaX/VehMoveDeltaY - the
//        image's own copies of those tables are 0x0066EF50 and 0x0066EF74,
//        and the ninth entry is the tile itself, which this skips. "Land" is
//        the altitude nibble of `climate` reaching ALT_BIT_SHORE_LINE, the
//        same test is_ocean() inverts.
// TRIED: nullary contract head (reads [ebp+8]/[ebp+0xc], no ecx use -> 2
//        plain int args, not __thiscall).
// TRIED: 3/68 after `!on_map(x, y)` for the guard and `& 0xE0` for the
//        altitude nibble (this one the image NARROWS to `and al,0xe0 / cmp
//        eax,0x60`, the opposite of 0x00591E90 next to it, so `& ~0x1F` is
//        wrong here). The wall is the prologue: the image spends `push ecx`
//        on a stack slot before its callee-saved pushes and keeps
//        `MapIsFlat & 1` in it, reloading it every iteration along with the
//        `x` and `y` parameters, where this tree enregisters the flag in EBX
//        and the arguments - the receiver-spill wall the brief documents for
//        the Palette bodies. 68 instructions against 75 and every one after
//        the slot is register-shifted. Left here.
// size      196 bytes
// prototype
// callers   0   call targets   0
// kind      game
// flags     frame;hidden;sp_ready;purged_ok
// calls     (none)
Return Value: Is land within the ring? true/false
Status: Complete
*/
BOOL __cdecl is_land_near(int x, int y) {
    if (!on_map(x, y)) {
        return false;
    }
    for (int i = 0; i < 8; i++) {
        int x_radius = wrap_map_x(x + VehMoveDeltaX[i]);
        int y_radius = y + VehMoveDeltaY[i];
        if (on_map(x_radius, y_radius)
            && (map_loc(x_radius, y_radius)->climate & ~0x1F) >= ALT_BIT_SHORE_LINE) {
            return true;
        }
    }
    return false;
}

/*
Purpose: Interpolate the rendered altitude detail at one point of a tile's
         terrain polygon, so that the map renderer can slope the tile towards
         its neighbours and break the contour at the water's edge.
// ORIGINAL: 0x00462190 ?alt_get_ocean_detail@@YAHHHHH@Z 0x00462190-0x00462699 BYTE_EXACT
// LEVER: call_diff --all flagged this body as making 1 call the image does not
//        (`0 vs 1 - MORE`) - `alt_shore_detail`'s switch has a jump table, which VC6's
//        automatic /Ob2 inlining did not fold at all four call sites without an explicit
//        hint. `__forceinline` on `alt_shore_detail` brought call_diff back to agreement
//        (image and tree both make 0 direct calls, 4 indirect jumps apiece) and moved
//        6/431 agreeing instructions to 9/431.
// TRIED: remaining mismatch starts at the prologue - image is `sub esp, 0xc` (3
//            spill slots), this tree is `sub esp, 8` (2) - the same "image spills a
//            local the tree keeps in a register" shape as 0x00532A90/0x00532B70, on a
//            431-instruction body. Not chased further at this size.
// TRIED: 2026-11-08 rewrite from the image after the move into mapwin.cpp:
//        range(v, 0, 79) gives the image's clamp block order, wrap_map_x its
//        `x < 0` first wrap, and a `detail = 60; switch` helper its preloaded
//        `mov eax, 0x3c` before the `cmp/ja`. Control flow now follows the
//        image block for block (18/431 from 13/431). The wall is allocation:
//        the image keeps `corner` in EBX and spills the MapIsFlat & 1 CSE to
//        [ebp-8] and the corner-loop counter to [ebp-0xc] (`sub esp, 0xc`);
//        this tree gives EBX to the flag and keeps one slot. A 600 s permute
//        found no exact spelling.
// size      1289 bytes
// prototype 
// callers   1   call targets   0
// kind      game
// flags     frame;sp_ready;purged_ok
// calls     (none)
Return Value: Altitude detail, 0 to 79; 0 for a tile off the map
Status: Complete

`corner` selects one of the tile's four diamond corners - 0 west, 1 north,
2 east, 3 south - and `point` selects which point of the polygon near that
corner is being asked about:

    point 0   the tile's own centre, so its own contour byte unaltered
    point 1   the edge midpoint on one side of the corner
    point 2   the corner itself
    point 3   the edge midpoint on the other side

and the value is the mean of the tiles that touch that point: one for the
centre, two for an edge midpoint, four for a corner. Every term is clamped to
0..79 before it is summed, and the mean is an arithmetic shift rather than a
division because every term is then non-negative.

The corner case applies the relief bias that gives the coast its lip: +7 when
the tile above the corner is at ALT_BIT_SHORE_LINE or above, -3 when the tile
below it is. Those two are CornerOffset[corner][1] and [corner][3], the same
two tiles the two edge midpoints average against.

The centre and edge-midpoint cases instead look for a shoreline crossing. The
tile's own altitude decides which way round the test goes, and a crossing
returns one of two fixed details, 57 or 67, chosen by corner - so a polygon
point that straddles the waterline is pinned to a constant instead of being
interpolated.

An off-map neighbour contributes nothing but does not shrink the divisor, so a
point on the edge of the map reads at half or a quarter depth. That is the
original's arithmetic, not an omission here.

Verification note: THE ORIGINAL BOUNDS-CHECKS `corner` IN ONE HALF OF ITSELF
AND NOT THE OTHER. All four shore switches guard it with an unsigned
`cmp / ja`, while `shl esi, 4` at 004622ED and `shl ebx, 4` at 0046239B index
the sixteen-entry offset tables with no check at all, so `corner == 4` in the
original reads the Y table as the X table and a negative one reads below the
array. It is latent: the sole caller, MapWin::gen_terrain_poly, derives the
argument from a value it has already reduced. This recovery reproduces the
guarded half exactly and leaves the unguarded half as an out-of-range index
rather than hard-coding the adjacent table, so an even `point` with a `corner`
outside 0..3 is unreachable-and-unspecified here where it is
unreachable-and-accidental there.

Verification note: THE THREE-STEP SCAN IS TWO-THIRDS DEAD, in the original as
much as here. Its body reads MapTiles, MapIsFlat and the two bounds and writes
nothing, so an iteration that does not return is unobservable. It can only
return on `point == 1 && i == 0` or `point == 3 && i == 2`, so iteration 1
never returns for any input, iteration 2 never returns for point 1, iteration 0
never returns for point 3, and for point 0 - or any point that is even and not
2 - the entire loop cannot return at all. It is transcribed as written because
it is what 004624BE through 0046256A and 004625AB through 00462657 execute.
The sweep's two surviving `i < 3` -> `i <= 3` mutants are that fact: a fourth
iteration matches neither `i == 0` nor `i == 2` and so cannot return either.

Verification note: the scan's own direction arithmetic proves it further. The
scan starts at `corner * 2 - 4` and (c*2-4) & 7 == (1 + c*2 + 3) & 7, so
iteration 0 tests exactly the neighbour point 1 averaged against; likewise
(c*2-2) & 7 == (3 + c*2 + 3) & 7, so iteration 2 tests point 3's. The scan
never looks at a tile the average did not already read.

Verification note: THE LOWER CLAMP ARMS CANNOT FIRE. `contour` is a uint8_t
field, so the value fed to each `if (v < 0) v = 0;` is in 0..255 and the arm is
unreachable; only the upper arm can act. The original tests it all the same
(00462262, 004622A5, 0046235B), so fifteen mutants survive across the three
sites - the `0 -> 1` and the drop of each `v = 0`, the `0 -> 1` in each
`if (v < 0)`, and each `< -> <=`, which for v == 0 assigns 0 to a 0. The three
`> -> >=` on the upper arm are equivalent for the same reason: they assign 79
to a 79. The final clamp before the return is NOT in that class - point 2's -3
can take the mean below zero and its +7 can take it past 79, and point 0
returns a raw contour byte that can be up to 255 - but its own `0 -> 1` and
`< -> <=` are still equivalent, because `detail == 0` returns 0 either way, and
so is its `> -> >=` at 79.
*/
int __cdecl alt_get_ocean_detail(int x, int y, int corner, int point) {
    if (!on_map(x, y)) {
        return 0;
    }
    int detail;
    // Centre first, then an else-if chain, as in the Mac twin
    // (alt_get_ocean_detail 0x13C428 `cmpwi r6,0; bne`).
    if (point == 0) {
        detail = map_loc(x, y)->contour;
    } else if (point & 1) {
        // An edge midpoint: this tile averaged with the one across that edge.
        int x_edge = wrap_x_in_place(x + VehMoveDeltaX[(point + corner * 2 + 3) & 7]);
        int y_edge = y + VehMoveDeltaY[(point + corner * 2 + 3) & 7];
        // The pair sums in `detail` itself (ebx at 0x46226B-0x4622B7). A separate
        // `sum` local takes esi there instead, and VC6 then copies the shore
        // test into the centre arm, where the image jumps to 0x462498 (133 rows).
        detail = range(map_loc(x, y)->contour, 0, 79);
        if (on_map(x_edge, y_edge)) {
            detail += range(map_loc(x_edge, y_edge)->contour, 0, 79);
        }
        detail >>= 1;
    } else {
        // The corner itself: the four tiles that meet there.
        detail = 0;
        for (int i = 0; i < 4; i++) {
            // Copy-out wrap (0x462313 `add ecx,eax`, 0x46231D `mov ecx,eax`):
            // the in-place form enters this loop with a jmp the image lacks.
            int x_meet = wrap_map_x(x + CornerOffsetX[corner][i]);
            int y_meet = y + CornerOffsetY[corner][i];
            if (on_map(x_meet, y_meet)) {
                detail += range(map_loc(x_meet, y_meet)->contour, 0, 79);
            }
        }
        detail >>= 2;
    }
    if (point == 2) {
        int x_above = wrap_map_x(x + CornerOffsetX[corner][1]);
        int y_above = y + CornerOffsetY[corner][1];
        if (on_map(x_above, y_above)
            && (map_loc(x_above, y_above)->climate & ~0x1F) >= ALT_BIT_SHORE_LINE) {
            detail += 7;
        }
        int x_below = wrap_map_x(x + CornerOffsetX[corner][3]);
        int y_below = y + CornerOffsetY[corner][3];
        if (on_map(x_below, y_below)
            && (map_loc(x_below, y_below)->climate & ~0x1F) >= ALT_BIT_SHORE_LINE) {
            detail -= 3;
        }
    } else if ((map_loc(x, y)->climate & ~0x1F) < ALT_BIT_SHORE_LINE) {
        // Water looking for land.
        for (int i = 0; i < 3; i++) {
            int x_scan = wrap_map_x(x + VehMoveDeltaX[(corner * 2 - 4 + i) & 7]);
            int y_scan = y + VehMoveDeltaY[(corner * 2 - 4 + i) & 7];
            if (on_map(x_scan, y_scan)
                && (map_loc(x_scan, y_scan)->climate & ~0x1F) >= ALT_BIT_SHORE_LINE) {
                if (point == 1 && !i) {
                    return alt_shore_detail(corner, 57, 67, 67, 57);
                } else if (point == 3 && i == 2) {
                    return alt_shore_detail(corner, 67, 67, 57, 57);
                }
            }
        }
    } else {
        // Land looking for water.
        for (int i = 0; i < 3; i++) {
            int x_scan = wrap_map_x(x + VehMoveDeltaX[(corner * 2 - 4 + i) & 7]);
            int y_scan = y + VehMoveDeltaY[(corner * 2 - 4 + i) & 7];
            if (on_map(x_scan, y_scan)
                && (map_loc(x_scan, y_scan)->climate & ~0x1F) < ALT_BIT_SHORE_LINE) {
                if (point == 1 && !i) {
                    return alt_shore_detail(corner, 67, 57, 57, 67);
                } else if (point == 3 && i == 2) {
                    return alt_shore_detail(corner, 57, 57, 67, 67);
                }
            }
        }
    }
    return range(detail, 0, 79);
}

// The active map bounds, panel layouts, faction caption records and tutorial
// base rectangle all have source-owned receivers below.
// Superseded seed deleted; seed paths below are historical Git provenance.
/*
Purpose: Fill one map panel's sub-rectangle record from the Console window's
         DIB dimensions and latch the panel's dirty bit: a non-zero panel
         index gets the width split into quarters around the record's thirds
         slot plus a half-centred remainder, while panel zero writes the
         whole record itself, taking three quarters of the width in
         multiplayer and the full width otherwise.

// ORIGINAL: 0x0046FA20 ?UNK5@MapWin@@QAEXH@Z 0x0046FA20-0x0046FB10 BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence":["pinned:terranx_original.exe:01901cbf7196b0c5d0df9540a029520f5df8fd9a6b343deef8b5663872805fcf:0x0046FA20-0x0046FB10","pinned Console constructor 0x0050F460 installs vbtable 0x0066EF04 at the complete-object start; its second entry is 0x23D94, the Console virtual GraphicWin base","GraphicWin is the virtual base of MapWin and inherits Win then Buffer; sizeof(Win)=0x444 and Buffer::dib_ is +0x7C, so DIB header biWidth/biHeight are +0x4C4/+0x4C8 within GraphicWin","original 0x0046FA4B/51 and 0x0046FAA2/BF access ConsoleGlobal plus the loaded virtual-base displacement plus 0x4C8/0x4C4; explicit source conversion names that actual GraphicWin/Buffer member path","original 0x0046FA34/40/AC/D3 reads distinct dwords 0x008EA0B8 and 0x008EA0B0; both are zero in pinned initial image storage and the original body reads each twice","pinned caller search finds the direct MapWin::init call at 0x00470BA1; caller search covers mapped spans only"],"reason":"Move the original nonvirtual MapWin layout writer into its genuine class owner. Access Console's live DIB through its measured virtual GraphicWin base and Buffer member, while keeping the two separately owned address-bound geometry words and every original panel calculation/latch operation. This is a source-ownership proposal only: current VC6 emitted-member lowering and the unknown writers/semantic names of the two zero-filled geometry words still require native/reference qualification."}
// symbol    ?UNK5@MapWin@@QAEXH@Z
// TRIED: nothing yet - MISMATCH #5 xor/push (78% mnemonic sim). `this` is unused throughout (thiscall receiver never touched).
// TRIED: 0x00915B74/0x00915B78/0x00939F48 are all used as index-table bases (`[reg + addr]`), so declared as `extern int Table[]`/`extern Rec4 OutputTable[]` rather than fixed-address globals, matching the lever note.
// Historical scaffold emission (superseded by typed member owner): ?MapWin_UNK5@@YIXPAVMapWin@@PAXH@Z
// size      240 bytes
// prototype void (__thiscall ?UNK5@MapWin@@QAEXH@Z)(MapWin* this, int)
// callers   1   call targets   0
// kind      game
// flags     frame;hidden;sp_ready;purged_ok
// calls     (none)
// notes     Seed provenance (TRIED): the receiver is never touched - the
//           records hang off fixed slots and the DIB reads walk
//           ConsoleGlobal's virtual GraphicWin base through the object's own
//           vbtable, so the receiver stays an unused thiscall parameter.
//           TRIED 2026-09-27 (this transcription): the member spelling
//           ConsoleGlobal.dib_.bmiHeader.biWidth measured 5/75 - the walk is
//           right but the tree's Console declaration enters it at a
//           different dword than the image ([obj+0] here) - and the raw
//           offset spelling of the same reads (ConsoleGlobal+0x24258, the
//           pixel_to_tile idiom) measured 0/75 because it drops the vbtable
//           walk entirely. The member spelling stands as the honest model;
//           the remaining gap is the source Console layout's vbptr slot.
Return Value: n/a
Status: Coverage transcription - unclaimed body, seed
        git:276d612614085e5d57743cf8cc92903d9468e346:src/unrecovered/0046fa20.cpp retained.
*/
// MapPanelRect is RECT-shaped; the image inlines set_rectangle_dimensions
// for both panels (the right edge is x + width). The absolute 0x008EA0B0 and
// 0x008EA0B8 reads are WorldClimateWorldWin (0x008E9F60) + 0x150 / + 0x158,
// its Win::client_rect_.top / .bottom (client_rect_ is Win + 0x14C), inside
// the 0x239D4-byte WorldWin rather than two separate words.
void MapWin::UNK5(int panel) {
    if (panel != 0) {
        const int width = ConsoleGlobal.dib_.bmiHeader.biWidth;
        set_rectangle_dimensions(&MapPanelRects[panel],
                                 (width * 3) / 4, 0, width / 4,
                                 (WorldClimateWorldWin.client_rect().top -
                                  ConsoleGlobal.dib_.bmiHeader.biHeight -
                                  WorldClimateWorldWin.client_rect().bottom) / 2);
    } else {
        int right;
        if (IsMultiplayerNet != 0) {
            right = (ConsoleGlobal.dib_.bmiHeader.biWidth * 3) / 4;
        } else {
            right = ConsoleGlobal.dib_.bmiHeader.biWidth;
        }
        set_rectangle_dimensions(&MapPanelRects[0], 0, 0, right,
                                 WorldClimateWorldWin.client_rect().top -
                                 ConsoleGlobal.dib_.bmiHeader.biHeight -
                                 WorldClimateWorldWin.client_rect().bottom);
    }
    MapPanelDirtyMask |= 1 << panel;
}

// ORIGINAL: 0x00470A90 ?init@MapWin@@QAEXHH@Z 0x00470A90-0x00470EC2 BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["git:e82971b277b557e89a52143c7c51170d6d3b0bd4:src/recovered/units/00470a90.cpp retains the complete 1074-byte seed; mode zero uses MapWin_UNK5 panels and Players records, mode two uses BaseWin::rect1_, and mode three selects label 0x204.", "git:e82971b277b557e89a52143c7c51170d6d3b0bd4:src/recovered/units/00588aa0.cpp stores find_font(10, 1) at the original display-font slot.", "Pinned 0x00470DC2 reads pointer storage 0x00945778; config_popups at 0x00588F61 writes the selector result to that same slot. src/popup.cpp owns Font *PopupMapLabelFont and src/popup_fonts.h declares it; the pinned pre-CRT value is zero."], "reason": "Initialize the secondary MapWin view from the source-owned borrowed PopupMapLabelFont cache, preserving the original direct data reference and pre-write null state without another lookup or fallback."}
void MapWin::init(int mode, int update) {
    RECT bounds;
    buffer_a_.init(100, 50, 0, 0);
    view_active_ = 1;
    if (this == MapWinTable[1]) {
        bounds = WorldMapBounds;
        zoom_offset_ = -8;
    } else if (mode != 0) {
        if (mode == 3) {
            bounds = WorldMapBounds;
        } else if (mode == 2) {
            bounds = TutWinBaseWindow.rect1_;
        } else {
            bounds = WorldMapBounds;
        }
    } else {
        const int index = map_view_index_;
        if (index < (IsMultiplayerNet != 0) + 1) {
            if ((MapPanelDirtyMask & (1 << index)) == 0) {
                UNK5(index);
            }
            bounds = MapPanelRects[map_view_index_];
            if (map_view_index_ != 0) {
                zoom_offset_ = -8;
            }
        } else {
            set_rectangle_dimensions(&bounds, index * 0x28, index * 0x28, 0x190, 0x190);
        }
    }

    StringTemp[0] = '\0';
    if (mode != 0) {
        if (mode != 3) {
            strcat(StringTemp, label_get(0x1E));
        } else {
            strcat(StringTemp, label_get(0x204));
        }
    } else {
        strcat(StringTemp, label_get(0x1D));
        if (map_view_index_ != 0) {
            space();
            strcat(StringTemp, "#");
            char number[80];
            _itoa(map_view_index_ + 1, number, 10);
            strcat(StringTemp, number);
        } else {
            StringTemp[0] = '\0';
            parse_set(Players[ConsoleGlobal.faction_id_].noun_gender, Players[ConsoleGlobal.faction_id_].is_noun_plural);
            strcat(StringTemp, Players[ConsoleGlobal.faction_id_].formal_name_faction);
            say_colon();
            strcat(StringTemp, label_get(0));
            space();
            say_year(StringTemp);
        }
    }

    int flags = 0x20000430;
    if (mode == 3) {
        flags = 0x400020;
    } else if (mode == 0 && map_view_index_ != 0) {
        flags = 0x20010430;
    }
    if (this == &WorldClimateWorldWin.mapWin_) {
        flags = (flags & ~0x10) | 0x40400001;
    }
    init(&bounds, StringTemp, flags);
    if (mode != 0) {
        view_flags_ = 0x80000082;
        zoom_offset_ = -7;
    } else {
        view_flags_ = 0x10EE3;
        zoom_offset_ = map_view_index_ != 0 ? -8 : 0;
    }
    if (map_view_index_ != 0) {
        // config_popups publishes this borrowed font. The original reads
        // the cache directly, including its pre-initialization null value.
        Win::window_font_ = PopupMapLabelFont;
    }
    if (mode == 0) {
        do_image_buttons();
        view_flags_ &= 0x9FFFFFFF;
        if (map_view_index_ == 0) {
            if (IsMultiplayerNet) {
                view_flags_ |= 0x20000000;
            } else {
                view_flags_ |= 0x60000000;
            }
        } else if (map_view_index_ == 1) {
            view_flags_ |= 0x40000000;
            standard_caption();
        } else {
            standard_caption();
        }
        if (update == 0) {
            if (WorldClimateSkipTerrainClear != 0) {
                view_flags_ &= 0xFFFFF73F;
            }
            redraw();
            view_flags_ |= 0x8C0;
        }
    }
}

// Superseded seed deleted; seed paths below are historical Git provenance.
// ORIGINAL: 0x00470920 ?init@MapWin@@QAEXPAURECT@@PADH@Z 0x00470920-0x00470A90 BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["src/recovered/units/00470920.cpp; original calls clear, cache setup and GraphicWin::init(RECT*) for the PlanWin, secondary MapWin slot, WorldWin and ordinary receivers.", "Original 0x004709EB identifies the complete PlanWin at 0x00834D70 and 0x004709F3 tests DiplomacyPopup; 0x005D50A0 supplies null-RECT behavior."], "reason": "Home receiver selection through real PlanWin, popup, interface and WorldWin owners and the original GraphicWin rectangle overload."}
// symbol    ?init@MapWin@@QAEXPAUtagRECT@@PADH@Z
void MapWin::init(RECT *bounds, char *caption, int flags) {
    clear(map_view_index_);
    altitude_scale_ = 0x19;
    if (owned_ != 0) {
        free_if_set(owned_);
        owned_ = 0;
    }
    owned_ = static_cast<TerrainCacheEntry *>(mem_get(MapArea * sizeof(*owned_)));
    int count = MapArea;
    if (count > 0) {
        int tile = 0;
        do {
            int sample;
            for (sample = 0; sample < 4; ++sample) {
                owned_[tile].brightness[sample] = 0xFF;
            }
            for (sample = 0; sample < 5; ++sample) {
                owned_[tile].altitude[sample] = 0xFF;
            }
            owned_[tile].terrain_bits = 0;
            owned_[tile].terrain_bits |= MapTiles[0].climate & 0xD0;
            ++tile;
        } while (tile < MapArea);
    }
    view_active_ = 1;

    if ((view_flags_ & 0x1000000U) != 0 ||
        this == static_cast<MapWin *>(&ConsoleGlobal)) {
        return;
    }
    if (this == static_cast<MapWin *>(&PlanWindow)) {
        if (DiplomacyPopup.is_visible() != 0) {
            GraphicWin::init(bounds, caption, flags, &MainInterfaceGlobal, 0, 0);
            return;
        }
        GraphicWin::init(bounds, caption, flags, &MainInterfaceGlobal, 0, 0);
    } else if (this == MapWinTable[1]) {
        GraphicWin::init(bounds, 0, 0x20, &MainInterfaceGlobal, 0, 0);
    } else if (this == &WorldClimateWorldWin.mapWin_) {
        GraphicWin::init(bounds, 0, 0, 0, 0, 0);
        return;
    } else {
        GraphicWin::init(bounds, caption, flags | 0x30000000, 0, 0, 0);
    }
}

void __cdecl base_draw(Buffer *target, int base_id, int pixel_x, int pixel_y,
                       int style, int flags);

void __cdecl draw_my_dest(int vehicle_id);


// MainInterfaceGlobal now lives in src/interface.cpp. Keep its pinned
// CRT slot 0x00682534 before FarmMapWindow at 0x00682540; requalify the
// cross-TU compiler order after this ownership move.

// The farm display and terrain-fixup pass share one complete MapWin. Its
// same-type heap allocation at 0x58F177 requests 0x22480 bytes; the constructor's
// GraphicWin base at +0x21A6C writes through +0xA13, independently closing
// that extent. All original image-initial bytes are zero.
// CRT[0x682540] invokes 0x462080, constructing this most-derived object and
// registering 0x4620A0. That exit destroys the MapWin own part (0x420F90),
// then its GraphicWin virtual base (0x5D4DD0), both from receiver 0x7F5ACC.
// C++ owns this complete lifetime; runtime init_dummy/cache population and
// shutdown are separate, still-unfinished startup dependencies.
// RECOVERY_OBJECT: v2 0x007D4060 0x007F64E0 ?FarmMapWindow@@3VMapWin@@A 0x00462080
MapWin FarmMapWindow;

// Four coordinate pairs: terrain copies eight DWORDs at464D12..464D21 and
// draw_map translates four Vert objects at46A940..46A95D. The following
// 7D3C28 rectangle is a separate object, not a fifth corner.
// RECOVERY_OBJECT: v2 0x007D3BE8 0x007D3C08 ?MapCornerCopy@@3PAUVert@@A 0x0046A550
Vert MapCornerCopy[4];
// Terrain's four-corner producer and BaseWin's farm consumer share this buffer.
// RECOVERY_OBJECT: v2 0x007D3C08 0x007D3C28 ?MapCornerScratch@@3PAUVert@@A 0x004632D0
Vert MapCornerScratch[4];
// Original46AB95/46ABDF call the actual USER32 rectangle predicate.
// RECOVERY_IMPORT: v1 __imp__IsRectEmpty@4 USER32.dll name:IsRectEmpty
// All three original references are the mouse handler's pump-reentry guard.
// RECOVERY_OBJECT: v2 0x007F67C4 0x007F67C8 ?MapMouseFeedbackBusy@@3HA 0x0046F000
int MapMouseFeedbackBusy;
// The route builder resets/accumulates this separately from corner storage.
// RECOVERY_OBJECT: v2 0x007D3B70 0x007D3B74 ?MapDestinationCost@@3HA 0x00467430
int MapDestinationCost;

// RECOVERY_OBJECT: v2 0x00945AE0 0x00945AE4 ?MapEditorPaintId@@3HA 0x0046B510
int MapEditorPaintId;
// RECOVERY_OBJECT: v2 0x00945AE4 0x00945AE8 ?MapEditorBrushId@@3HA 0x0046B510
int MapEditorBrushId;

// Original46B510's retained seed supplies the control flow and tool cases.
// The tile and redraw receivers now use their source-owned C++ objects.
// RECOVERY_ASSOCIATED: v1 switch_targets 0x0046B510 0x0046BFD0 0x0046BFFC 0x0046B663
// RECOVERY_ASSOCIATED: v1 switch_selector 0x0046B510 0x0046BFFC 0x0046C01A 0x0046B65D
// ORIGINAL: 0x0046B510 ?editor@MapWin@@QAEXHHH@Z 0x0046B510-0x0046BFCF BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Original46F000 calls46B510; git:276d612614085e5d57743cf8cc92903d9468e346:src/unrecovered/0046b510.cpp retains the complete seed and original bounds.", "Pinned46B510 normalizes tools 6..25 to a row index, multiplies by 0x20, and reads the paint and erase words at 0x00691888 and 0x0069188C.", "src/terraforming.h: RulesTerraforming is 0x20 bytes, with bit at +0x10 and bit_incompatible at +0x14; src/alpha.cpp owns Terraforming at 0x00691878, so both original operands resolve through the genuine mutable array.", "Map tile, MapWin receiver, radius, faction and base uses resolve through typed source declarations."], "reason": "Implement the original map-editing paths and shared editor selection in source-owned C++, reading both original masks from the genuine Terraforming rows while retaining the seed and original identity."}
// TRIED: `mov edx,edx` prologue zeroing (used explicit `bool`/int locals instead of a single xor'd register reused for 0); divergence is in the prologue register setup (push vs xor at insn #4), not in the switch body, which was cross-checked field-for-field against src/map.h's Map struct and the 11-entry jump table.
void MapWin::editor(int tile_x, int tile_y, int erase) {
    if (editor_drag_ != 0) {
        if (tile_x == static_cast<int>(editor_last_x_) &&
            tile_y == static_cast<int>(editor_last_y_)) return;
        editor_last_x_ = tile_x;
        editor_last_y_ = tile_y;
    }

    int radius = MapEditorBrushId;
    int step = radius == 1 ? 2 : 1;
    if (radius > 1) --radius;
    int limit = RadiusRange[radius];
    int first = 0;
    int changed = 0;
    int stop = 0;
    int used_outer_ring = 0;
    uint32_t river_changed = 1;
    int pass = 0;

    // 46B595: non-rotated outer loop; stop and pass are tested at the top,
    // `changed` after the increment at 46BE68.
    while (1) {
        if (stop != 0 || pass > 8) break;
        if (pass != 0) {
            if (MapEditorBrushId != 0 || editor_drag_ != 0) break;
            first = RadiusRange[pass - 1];
            limit = RadiusRange[pass];
            step = 1;
            used_outer_ring = 1;
        }
        int index = first;
        // 46B5F6: index < limit is the top test; stop is checked after the
        // increment at 46BE55 and jumps back to it.
        while (1) {
            if (index >= limit) break;
            int x = wrap_map_x(tile_x + RadiusOffsetX[index]);
            const int y = tile_y + RadiusOffsetY[index];
            if (y >= 0 && y < MapLatitudeBounds && x >= 0 && x < MapLongitudeBounds) {
                switch (MapEditorPaintId) {
                case 0:
                    if (editor_drag_ != 0) {
                        // 46B687/46B6C3: lowering land sets altitude 2,
                        // raising ocean sets altitude 3.
                        if (erase != 0) {
                            if (!is_ocean(x, y))
                                world_alt_set(x, y, ALT_OCEAN_SHELF, 1);
                        } else if (is_ocean(x, y)) {
                            world_alt_set(x, y, ALT_SHORE_LINE, 1);
                        }
                    } else if (erase != 0) {
                        world_lower_alt(x, y);
                    } else {
                        world_raise_alt(x, y);
                    }
                    changed = 1;
                    break;
                case 1: {
                    const int rocky = map_loc(x, y)->val3 >> 6;
                    if (erase != 0) {
                        rocky_set(x, y, range(rocky - 1, 0, 2));
                    } else {
                        rocky_set(x, y, range(rocky + 1, 0, 2));
                    }
                    // Mac witness: one combined test after both stores.
                    if ((erase != 0 && rocky != 0) ||
                        (erase == 0 && rocky < 2)) {
                        changed = 1;
                    }
                    break;
                }
                case 2:
                    if (erase != 0) {
                        river_changed =
                            map_loc(tile_x, tile_y)->bit & BIT_RIVERBED;
                        bit_set(tile_x, tile_y, BIT_RIVERBED, 0);
                    } else {
                        river_changed =
                            (~map_loc(tile_x, tile_y)->bit >> 8) & 1;
                        bit_set(tile_x, tile_y, BIT_RIVERBED, 1);
                    }
                    stop = 1;
                    break;
                case 3:
                    if (erase != 0) {
                        bit_set(tile_x, tile_y,
                                BIT_RSC_BONUS | BIT_NUTRIENT_RSC, 0);
                    } else if ((map_loc(tile_x, tile_y)->bit & BIT_RSC_BONUS) != 0) {
                        if ((map_loc(tile_x, tile_y)->bit & BIT_ENERGY_RSC) != 0) {
                            bit_set(tile_x, tile_y, BIT_ENERGY_RSC, 0);
                            bit_set(tile_x, tile_y, BIT_MINERAL_RSC, 1);
                        } else if ((map_loc(tile_x, tile_y)->bit & BIT_MINERAL_RSC) != 0) {
                            bit_set(tile_x, tile_y, BIT_MINERAL_RSC, 0);
                        } else {
                            bit_set(tile_x, tile_y, BIT_ENERGY_RSC, 1);
                        }
                    } else {
                        bit_set(tile_x, tile_y,
                                BIT_RSC_BONUS | BIT_NUTRIENT_RSC, 1);
                        bit_set(tile_x, tile_y, BIT_SUPPLY_POD, 0);
                    }
                    stop = 1;
                    break;
                case 4:
                    if (erase != 0) {
                        if ((map_loc(x, y)->bit & BIT_SUPPLY_POD) != 0 ||
                            (map_loc(x, y)->bit & BIT_SUPPLY_REMOVE) == 0)
                            changed = 1;
                        bit_set(x, y, BIT_SUPPLY_POD, 0);
                        bit_set(x, y, BIT_SUPPLY_REMOVE, 1);
                    } else {
                        if ((map_loc(x, y)->bit & BIT_SUPPLY_REMOVE) != 0 ||
                            (map_loc(x, y)->bit & BIT_SUPPLY_POD) == 0)
                            changed = 1;
                        bit_set(x, y, BIT_SUPPLY_POD, 1);
                        bit_set(x, y, BIT_SUPPLY_REMOVE | BIT_NUTRIENT_RSC |
                                          BIT_RSC_BONUS, 0);
                    }
                    break;
                case 5:
                    // The image rereads ConsoleGlobal.faction_id_ after each
                    // clobber/call (46BA2C, 46BA77, 46BAED).
                    if (erase != 0) {
                        if (is_known(x, y, ConsoleGlobal.faction_id_))
                            changed = 1;
                        map_loc(x, y)->visibility &=
                            ~(1 << ConsoleGlobal.faction_id_);
                        const int base_id = base_at(x, y);
                        if (base_id >= 0)
                            Bases[base_id].visibility &=
                                ~(1 << ConsoleGlobal.faction_id_);
                    } else {
                        if (!is_known(x, y, ConsoleGlobal.faction_id_))
                            changed = 1;
                        spot_loc(x, y, ConsoleGlobal.faction_id_);
                        synch_bit(x, y, ConsoleGlobal.faction_id_);
                    }
                    break;
                case 26:
                    if (erase != 0) {
                        changed = (map_loc(x, y)->visible[0] &
                                   (BIT2_LANDMARK_SUPPRESSED | BIT2_JUNGLE)) ==
                                      BIT2_JUNGLE &&
                                  !is_ocean(x, y);
                        bit2_set(x, y, BIT2_JUNGLE, 0);
                    } else {
                        changed = !((map_loc(x, y)->visible[0] &
                                     (BIT2_LANDMARK_SUPPRESSED | BIT2_JUNGLE)) ==
                                        BIT2_JUNGLE &&
                                    !is_ocean(x, y));
                        bit2_set(x, y, BIT2_JUNGLE, 1);
                        bit2_set(x, y, BIT2_LANDMARK_SUPPRESSED, 0);
                    }
                    break;
                case 27:
                    if (erase != 0) {
                        changed = (map_loc(x, y)->visible[0] &
                                   (BIT2_LANDMARK_SUPPRESSED | BIT2_DUNES)) ==
                                  BIT2_DUNES;
                        bit2_set(x, y, BIT2_DUNES, 0);
                    } else {
                        changed = (map_loc(x, y)->visible[0] &
                                   (BIT2_LANDMARK_SUPPRESSED | BIT2_DUNES)) !=
                                  BIT2_DUNES;
                        bit2_set(x, y, BIT2_DUNES, 1);
                        bit2_set(x, y, BIT2_LANDMARK_SUPPRESSED, 0);
                    }
                    break;
                case 28:
                    if (erase != 0) {
                        changed = (map_loc(x, y)->visible[0] &
                                   (BIT2_LANDMARK_SUPPRESSED | BIT2_URANIUM)) ==
                                  BIT2_URANIUM;
                        bit2_set(x, y, BIT2_URANIUM, 0);
                    } else {
                        changed = (map_loc(x, y)->visible[0] &
                                   (BIT2_LANDMARK_SUPPRESSED | BIT2_URANIUM)) !=
                                  BIT2_URANIUM;
                        bit2_set(x, y, BIT2_URANIUM, 1);
                        bit2_set(x, y, BIT2_LANDMARK_SUPPRESSED, 0);
                    }
                    break;
                case 29:
                    if (erase != 0) {
                        changed = (map_loc(x, y)->visible[0] &
                                   (BIT2_LANDMARK_SUPPRESSED | BIT2_GEOTHERMAL)) ==
                                  BIT2_GEOTHERMAL;
                        bit2_set(x, y, BIT2_GEOTHERMAL, 0);
                    } else {
                        changed = (map_loc(x, y)->visible[0] &
                                   (BIT2_LANDMARK_SUPPRESSED | BIT2_GEOTHERMAL)) !=
                                  BIT2_GEOTHERMAL;
                        bit2_set(x, y, BIT2_GEOTHERMAL, 1);
                        bit2_set(x, y, BIT2_LANDMARK_SUPPRESSED, 0);
                    }
                    break;
                default: {
                    // 46BD4D: no range check - tools outside 6..25 (and any
                    // id above 29 or negative) index Terraforming[id - 6]
                    // as-is, bug for bug.
                    uint32_t mask = Terraforming[MapEditorPaintId - 6].bit;
                    const uint32_t erase_mask =
                        Terraforming[MapEditorPaintId - 6].bit_incompatible;
                    if (is_ocean(x, y) == is_ocean(tile_x, tile_y)) {
                        if (erase != 0) {
                            if ((map_loc(x, y)->bit & mask) != 0) changed = 1;
                            bit_set(x, y, mask, 0);
                        } else {
                            if ((map_loc(x, y)->bit & mask) == 0)
                                changed = (mask & (BIT_ROAD | BIT_MAGTUBE)) != 0
                                    ? 2 : 1;
                            if ((mask & BIT_MAGTUBE) != 0) mask |= BIT_ROAD;
                            bit_set(x, y, erase_mask, 0);
                            bit_set(x, y, mask, 1);
                        }
                    }
                    break;
                }
                }
                for (int faction = 1; faction < 8; ++faction)
                    synch_bit(x, y, faction);
            }
            index += index != 0 ? step : 1;
            if (stop != 0) break;
        }
        ++pass;
        if (changed != 0) break;
    }

    if (editor_drag_ != 0 && (editor_drag_ & 4) == 0) {
        draw_radius(tile_x, tile_y, radius, 2);
        return;
    }
    if (MapEditorPaintId != 0 && MapEditorPaintId != 2) {
        if (MapEditorPaintId == 0x12 && changed != 0) {
            world_climate();
            ::draw_map(1);
        } else if (used_outer_ring == 0 && MapEditorBrushId == 0 &&
                   changed <= 1) {
            if (changed != 0) {
                ::draw_radius(tile_x, tile_y, 0, 2);
            }
        } else {
            ::draw_map(1);
        }
    } else if (river_changed != 0) {
        world_climate();
        ::draw_map(1);
    }
}

// ORIGINAL: 0x0046C020 ?UNK4@MapWin@@QAEXHH@Z 0x0046C020-0x0046C0C9 FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["git:b2de7f29042d247ee9b448c814029bbbbc35f230:src/unrecovered/0046c020.cpp", "Pinned original image review controls route precedence, cursor sprite dispatch, signed zoom, actual API imports and original member/data dependencies. Bounded compile and host controls do not establish game acceptance."], "reason": "Recover the genuine MapWin/Console owner operation using typed members, actual shared storage, virtual base APIs and full original branch evidence; keep seed and historical obligations. Superseded scaffold retired at user request; historical claims and seed findings are transferred, not freshly granted. Current matching/restoration and any documented unfinished stages remain obligations."}
// kind      game
// LEVER: table walk over 0x7D3C3C..0x7D3C5C needed its own `extern MapWin *g_7d3c3c_tbl[]` (pointer-increment do/while, `p == g_7d3c3c_tbl` for the first-element special case) instead of the scaffold's fixed-address `int *const g_007d3c3c`.
void MapWin::UNK4(int tile_x, int tile_y) {
    editor(tile_x, tile_y, static_cast<int>(editor_drag_ & 2));
    editor_drag_ = 0;

    if (MapEditorPaintId == 0 || MapEditorPaintId == 2 ||
        MapEditorPaintId == 0x12) {
        world_climate();

        ::draw_map(1);
    } else {
        ::draw_map(1);
    }
}

/*
Purpose: Build a map window - attach its embedded GraphicWin virtual base,
         then its own TextureStore/Buffer/Font/ImageButton members.
// ORIGINAL: 0x004626E0 ??0MapWin@@QAE@H@Z 0x004626E0-0x00462868;0x00655860-0x00655920 BYTE_EXACT
// symbol    ??0MapWin@@QAE@XZ
// size      584 bytes
// prototype void (__thiscall ??0MapWin@@QAE@H@Z)(MapWin* this, int)
// callers   3   call targets   9
// kind      game
// flags     frame;sp_ready;purged_ok
// calls     0x005D4CF0 0x006252A0 0x005D7210 0x00618EA0 0x006456E4 0x006457C2
Return Value: this

The compiler owns the construction machinery from the declarations in
mapwin.h: the vbtable store, the virtual GraphicWin base at +0x21A6C under
the most-derived flag, the two TextureStore vector ranges, the lone
TextureStore, the three Buffers, the three Fonts, the ImageButton array, and
the vbase-branch vtable pair the old hand body spelled at graphic_win and
graphic_win+0x444. The body keeps the eight scalar clears, which the image
runs after the members.
*/
MapWin::MapWin() {
    view_active_ = 0;
    owned_ = 0;
    goto_targeting_ = 0;
    editor_drag_ = 0;
    incremental_scroll_ = 0;
    cursor_sprite_ = 0;
    cached_zoom_offset_ = static_cast<uint32_t>(0xffffd8f1);
    cached_altitude_scale_ = 0xffffffff;
}

/*
Purpose: Tear down a map window's own members. Nothing here calls
         MapWin::clear as MapWin - it is reached by name.
// ORIGINAL: 0x00420F90 ??1MapWin@@QAE@XZ 0x00420F90-0x004210CB;0x00651190-0x00651250 BYTE_EXACT
// TRIED: the three Buffer teardowns are the only divergence - the image makes
//            three `call ??1Buffer` (0x005D7410) where the in-class
//            `MEASURED virtual ~Buffer() { close(); }` in buffer.h expands
//            into each of them, and the expansion is what carries this body's
//            `sub esp, 8` for the spare slot, the `mov dword ptr [edi], 0`
//            vtable-null store and the `call 0x421088` unwind funclet - 93
//            instructions against the image's 73. Defining ~Buffer out of
//            line in buffer.cpp made THIS body byte-exact, 73 of 73, and
//            silenced the compiler's own deleting-destructor trio in every
//            other TU: deleting_thunks.cpp's ??_GBuffer claim at 0x005E3610
//            went UNRESOLVED, and that trade is not this file's to make.
//            Reverted; recorded here because the fix is one move away and
//            belongs to whoever owns both buffer.h and deleting_thunks.cpp.
// symbol    ??1MapWin@@UAE@XZ
// body      src/mapwin.h
// size      315 bytes
// prototype void (__thiscall ??1MapWin@@QAE@XZ)(MapWin* this)
// callers   1   call targets   6
// kind      game
// flags     frame;hidden;sp_ready;purged_ok
// calls     0x00462870 0x005D7410 0x00618EE0 0x006252B0 0x006456E4
Return Value: n/a

The original receiver is the GraphicWin virtual-base subobject, not MapWin's
front. FarmMapWindow's registered exit at 0x4620A0 passes 0x7F5ACC (its front
plus 0x21A6C) first to this own-part destructor and then to GraphicWin's
destructor at 0x5D4DD0. Complete destruction therefore includes both stages.

The in-class destructor in mapwin.h owns only clear(0) explicitly. The
compiler supplies the EH frame, vtable transitions, vtordisp and member
destruction, emitting the own-part symbol identified above. A complete
object's generated destruction also tears down its GraphicWin virtual base;
do not reproduce the original receiver adjustment or double-destroy that base
by hand. The funclet span 0x00651190-0x00651250 belongs to the EH machinery.
*/
/*
Purpose: Unknown; the legacy implementation is a bare return with no body.
// ORIGINAL: 0x00467960 ?UNK3@MapWin@@QAEXXZ 0x00467960-0x00467961 BYTE_EXACT
// size      1 bytes
// prototype void (__thiscall ?UNK3@MapWin@@QAEXXZ)(MapWin* this)
// callers   0   call targets   0
// kind      game
// flags     hidden;sp_ready;purged_ok
// calls     (none)
Return Value: n/a
Status: Complete
*/
void MapWin::UNK3() {
}

/*
Purpose: Refresh the map's image buttons; the legacy implementation is a bare
         return, so the buttons are never rebuilt here.
// ORIGINAL: 0x0046FB80 ?do_image_buttons@MapWin@@QAEXXZ 0x0046FB80-0x0046FB81 BYTE_EXACT
// size      1 bytes
// prototype void (__thiscall ?do_image_buttons@MapWin@@QAEXXZ)(MapWin* this)
// callers   2   call targets   0
// kind      game
// flags     hidden;sp_ready;purged_ok
// calls     (none)
Return Value: n/a
Status: Complete
*/
// WORKAROUND(noinline): both callers (on_resize before it, init after it, one
// band) call this empty body out of line. An empty body is never over the
// per-callee size cap, so the original's source was not empty (code that
// compiles to nothing still counts toward the cap) or the callers could not
// see it; neither is established.
#pragma auto_inline(off)
void MapWin::do_image_buttons() {
}
#pragma auto_inline(on)


/*
Purpose: Push the map's caption into the main interface's date field. The
         original acts on the interface and caption it keeps at fixed
         addresses rather than on anything reached through the map window.
// ORIGINAL: 0x0046FB10 ?main_caption@MapWin@@QAEXXZ 0x0046FB10-0x0046FB20 BYTE_EXACT
// size      16 bytes
// prototype void (__thiscall ?main_caption@MapWin@@QAEXXZ)(MapWin* this)
// callers   11   call targets   1
// kind      game
// flags     hidden;sp_ready;purged_ok
// calls     0x0045BE80
Return Value: n/a
Status: Complete
*/
void MapWin::main_caption() {
    // The original pushes the same scratch storage used by the string
    // producers, not an independent caption allocation.
    MainInterfaceGlobal.set_date(StringTemp);
}


/*
Purpose: Build the map-window caption from the selected label and publish it
         through the window's real GraphicWin/Win base.
*/
// ORIGINAL: 0x0046FB20 ?standard_caption@MapWin@@QAEXXZ 0x0046FB20-0x0046FB7B BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Retained original 0x0046FB20 seed; MapWin mode field and virtual GraphicWin/Win base; Labels and StringTemp source owners"], "reason": "Home the map window caption in the typed MapWin owner translation unit"}
void MapWin::standard_caption() {
    StringTemp[0] = '\0';
    LPSTR text;
    if ((view_flags_ & 0x40000000U) != 0) {
        text = Labels.strings_ptr[0x100];
    } else {
        text = Labels.strings_ptr[0x101];
    }
    strcat(StringTemp, StringTable.get(text));

    Win::set_caption(StringTemp);
}


/*
Purpose: Close the map window - free the buffer it owns at 0x4, then close its
         graphic base. The base is located through the object's own vbtable,
         not a fixed offset, so an embedded MapWin closes its own base.
// ORIGINAL: 0x00470F70 ?close@MapWin@@QAEXXZ 0x00470F70-0x00470F98 BYTE_EXACT
// size      40 bytes
// prototype void (__thiscall ?close@MapWin@@QAEXXZ)(MapWin* this)
// callers   4   call targets   2
// kind      game
// flags     hidden;sp_ready;purged_ok
// calls     0x005D4E40 0x00644EF2
Return Value: n/a
Status: Complete
*/
void MapWin::close() {
    if (owned_) {
        free_if_set(owned_);
        owned_ = nullptr;
    }
    // The qualified base call follows this object's virtual-base relationship;
    // the compiler obtains its GraphicWin receiver through the vbtable.
    GraphicWin::close();
}

// The primary console occupies slot zero and is closed by its own owner.
// Shutdown closes only populated secondary windows, then the separately
// constructed farm window, whose owned buffer is released by MapWin::close.
// Superseded seed deleted; seed paths below are historical Git provenance.
// ORIGINAL: 0x004710E0 ?mapwin_system_shutdown@@YAXXZ 0x004710E0-0x0047115F BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["src/unrecovered/004710e0.cpp retains the original loop over MapWinTable at 0x007D3C3C..0x007D3C5C and the final receiver at 0x007D4060", "src/mapwin.cpp binds those receivers as MapWinTable and FarmMapWindow; MapWin::close releases owned_ before GraphicWin::close"], "reason": "Replace the executable forwarder with typed shutdown of active secondary map windows and the independent farm window; preserve the seed for restoration measurement."}
void __cdecl mapwin_system_shutdown() {
    for (size_t slot = 0; slot < MapWinTableSlots; ++slot) {
        MapWin *window = MapWinTable[slot];
        if (window == nullptr) continue;
        if (slot == 0) continue;
        if (window->view_active_ != 0) {
            window->close();
        }
    }
    FarmMapWindow.close();
}

// Unreferenced in the pinned image (no call, jump or data reference).
// Original effect: return without modifying EAX; callee stack cleanup 8 bytes.
// ORIGINAL: 0x00471160 mapwin_nullsub1 0x00471160-0x00471163 BYTE_EXACT
// RECOVERY_BINDING: v1 {"reason": "Bind the unreferenced original leaf as an empty/constant source function in the translation unit whose address band contains it; its original name, prototype and callers remain unknown.", "evidence": ["pinned:terranx_original.exe:0x00471160-0x00471163 return without modifying EAX; callee stack cleanup 8 bytes", "pinned scan: no rel32 call/jmp and no dword reference to this address anywhere in the image", "address band: nearest mapped neighbours are 0x004710E0 ?mapwin_system_shutdown@@YAXXZ (src/mapwin.cpp) and 0x004711A0 ?terrain_fixup@@YAXPAUMapWin@@@Z (src/mapwin.cpp)"]}
// symbol    ?mapwin_nullsub1@@YGXHH@Z
// kind      game
void __stdcall mapwin_nullsub1(int, int) {
}

// Unreferenced in the pinned image (no call, jump or data reference).
// Original effect: return without modifying EAX; callee stack cleanup 8 bytes.
// ORIGINAL: 0x00471170 mapwin_nullsub2 0x00471170-0x00471173 BYTE_EXACT
// RECOVERY_BINDING: v1 {"reason": "Bind the unreferenced original leaf as an empty/constant source function in the translation unit whose address band contains it; its original name, prototype and callers remain unknown.", "evidence": ["pinned:terranx_original.exe:0x00471170-0x00471173 return without modifying EAX; callee stack cleanup 8 bytes", "pinned scan: no rel32 call/jmp and no dword reference to this address anywhere in the image", "address band: nearest mapped neighbours are 0x004710E0 ?mapwin_system_shutdown@@YAXXZ (src/mapwin.cpp) and 0x004711A0 ?terrain_fixup@@YAXPAUMapWin@@@Z (src/mapwin.cpp)"]}
// symbol    ?mapwin_nullsub2@@YGXHH@Z
// kind      game
void __stdcall mapwin_nullsub2(int, int) {
}

// Unreferenced in the pinned image (no call, jump or data reference).
// Original effect: return without modifying EAX; callee stack cleanup 8 bytes.
// ORIGINAL: 0x00471180 mapwin_nullsub3 0x00471180-0x00471183 BYTE_EXACT
// RECOVERY_BINDING: v1 {"reason": "Bind the unreferenced original leaf as an empty/constant source function in the translation unit whose address band contains it; its original name, prototype and callers remain unknown.", "evidence": ["pinned:terranx_original.exe:0x00471180-0x00471183 return without modifying EAX; callee stack cleanup 8 bytes", "pinned scan: no rel32 call/jmp and no dword reference to this address anywhere in the image", "address band: nearest mapped neighbours are 0x004710E0 ?mapwin_system_shutdown@@YAXXZ (src/mapwin.cpp) and 0x004711A0 ?terrain_fixup@@YAXPAUMapWin@@@Z (src/mapwin.cpp)"]}
// symbol    ?mapwin_nullsub3@@YGXHH@Z
// kind      game
void __stdcall mapwin_nullsub3(int, int) {
}

// Unreferenced in the pinned image (no call, jump or data reference).
// Original effect: return without modifying EAX; callee stack cleanup 8 bytes.
// ORIGINAL: 0x00471190 mapwin_nullsub4 0x00471190-0x00471193 BYTE_EXACT
// RECOVERY_BINDING: v1 {"reason": "Bind the unreferenced original leaf as an empty/constant source function in the translation unit whose address band contains it; its original name, prototype and callers remain unknown.", "evidence": ["pinned:terranx_original.exe:0x00471190-0x00471193 return without modifying EAX; callee stack cleanup 8 bytes", "pinned scan: no rel32 call/jmp and no dword reference to this address anywhere in the image", "address band: nearest mapped neighbours are 0x004710E0 ?mapwin_system_shutdown@@YAXXZ (src/mapwin.cpp) and 0x004711A0 ?terrain_fixup@@YAXPAUMapWin@@@Z (src/mapwin.cpp)"]}
// symbol    ?mapwin_nullsub4@@YGXHH@Z
// kind      game
void __stdcall mapwin_nullsub4(int, int) {
}

// Superseded seed deleted; seed paths below are historical Git provenance.
// ORIGINAL: 0x00471030 ?mapwin_system_init@@YAXH@Z 0x00471030-0x004710DF BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence":["Pinned original 0x00471030-0x004710DF fills 0x007D3C60..0x007D4060, calls compute_lighting_table, clears/reinitializes eight MapWinTable slots, then initializes the FarmMapWindow cache","src/unrecovered/00471030.cpp retains the seed; src/mapwin.cpp owns the table, FarmMapWindow and each called method","Pinned47107F reloads MapWinTable[slot] after clear;4710AA and4710BB reload active/init receivers. Preserve unchecked replacement and null behavior rather than retaining the pre-clear pointer."],"reason":"Recover map-window system startup with typed slot and storage ownership; leave the startup-word table's wider meaning open until consumers are identified."}
void __cdecl mapwin_system_init(int reset_windows) {
    MapWin::compute_lighting_table();
    for (size_t word = 0; word < 256; ++word) {
        if (word >= 10 && word <= 65) {
            MapWinStartupWords[word] = 1;
        } else {
            MapWinStartupWords[word] = 0;
        }
    }
    for (int slot = 0; slot < static_cast<int>(MapWinTableSlots); ++slot) {
        if (MapWinTable[slot] == nullptr) continue;
        if (reset_windows != 0) {
            MapWinTable[slot]->clear(static_cast<int>(slot));
            MapWinTable[slot]->view_active_ = slot == 0;
            if (slot == 1) MapWinTable[1]->view_active_ = 1;
        }
        if (slot == 0 || MapWinTable[slot]->view_active_ != 0) {
            MapWinTable[slot]->init(0, 0);
        }
    }
    FarmMapWindow.init_dummy();
}

// An indirect caller can request another map view centered on a tile. Slot
// zero is the console; only an allocated, inactive secondary slot is reused.
// Superseded seed deleted; seed paths below are historical Git provenance.
// Historical seed observations (not fresh measurements or acceptance):
// TRIED: for(;;){...if(p>=end)return;} vs do/while(p<end) vs goto-found form - all three land the same `jae + jmp` where the original has a single `jl` (140B vs 141B, one instruction over)
// ORIGINAL: 0x00470FA0 sub_470fa0 0x00470FA0-0x0047102D BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned original 0x00470FA0-0x0047102D scans MapWinTable slots 1..7 for a nonnull receiver with field_1DD74_ clear, calls clear and init, writes its 0x1DD9C/0x1DDA0 center, then invokes Win virtual slot 1 with zero", "src/unrecovered/00470fa0.cpp retains the two-argument seed and its compiler trials; src/win.h identifies virtual slot 1 as show(int)"], "reason": "Recover activation of a free secondary map view using its real MapWin receiver and inherited virtual show operation, not an invented vtable class."}
// symbol    ?mapwin_activate_free_slot@@YAXHH@Z
void __cdecl mapwin_activate_free_slot(int tile_x, int tile_y) {
    for (int slot = 1; slot < static_cast<int>(MapWinTableSlots); ++slot) {
        if (MapWinTable[slot] == nullptr || MapWinTable[slot]->view_active_ != 0)
            continue;
        if (slot >= 0) {
            MapWinTable[slot]->clear(MapWinTable[slot]->map_view_index_);
            MapWinTable[slot]->init(0, 1);
            MapWinTable[slot]->center_x_ = tile_x;
            MapWinTable[slot]->center_y_ = tile_y;
            MapWinTable[slot]->show(0);
        }
        return;
    }
}
/*
Purpose: Answer WM_SYSCLOSE: clear the window's per-slot state words, then run
         close() - the same owned-pointer free and vbtable walk, inlined.
// ORIGINAL: 0x0046F880 ?on_sys_close@MapWin@@QAEXXZ 0x0046F880-0x0046F8C0 BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned46F880 reads entered GraphicWin-view state at -3CF4/-3CF8, then frees owned buffer at MapWin-front+4 and closes its GraphicWin virtual base.", "Fresh VC6 comparison: old helper emits guard -25760 and front -434D8 (double conversion); typed members emit -3CF4/-3CF8 and a single -21A6C conversion to MapWin::close.", "MapWin::close owns the same free, null-before-base-close sequence. It is an ordinary nonvirtual member; compiler-owned inlining/receiver conversion replaces the raw helper. Historical LEVER below describes the old seed spelling, not current guidance."], "reason": "Recover the system-close callback with genuine MapWin state and the existing owning cleanup method; preserve the original guard, clear, free/null and GraphicWin close order. Historical matching claim remains a restoration obligation."}
// symbol    ?on_sys_close@MapWin@@UAEXXZ
// LEVER: byte-exact on promotion from the 0046f880 archive unit. The Q
//   spelling enters with `this` on the GraphicWin virtual base, and the image
//   folds the guard and clear off the ENTERED this ([ecx - 0x3cf4],
//   [ecx - 0x3cf8]) while materializing the walked-back front in esi only for
//   the inlined close tail. Spell each flag access as a ONE-SHOT
//   `((MapWin *)((uint8_t *)this - 0x21A6C))->field...` conversion and VC6
//   folds it the same way; naming one `base` local up front materializes esi
//   at the top and puts the guard/store on [esi + 0x1dd78] instead
//   (TRIED: single base local for everything - 17 of 19, two addressing
//   divergences). The image has close() INLINED here - its two callees
//   (0x005D4E40 GraphicWin::close, 0x00644EF2 free) are the only calls - so
//   the body spells the free and the vbtable walk out rather than calling
//   close(), whose E8 would be an edge the image lacks.
// size      64 bytes
// prototype void (__thiscall ?on_sys_close@MapWin@@QAEXXZ)(MapWin* this)
// callers   0   call targets   2
// kind      game
// flags     sp_ready;purged_ok
// calls     0x005D4E40 0x00644EF2
Return Value: n/a
Status: Complete
*/
void MapWin::on_sys_close() {
    if (map_view_index_ != 0) {
        view_active_ = 0;
        close();
    }
}

// Original0x0046F8C0 resets the side panels before dispatching one of the four
// map-window buttons. The fourth button toggles the custom world-scale label.
// Superseded seed deleted; seed paths below are historical Git provenance.
// ORIGINAL: 0x0046F8C0 ?on_button_clicked@MapWin@@QAEXH@Z 0x0046F8C0-0x0046F9E6 FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["src/recovered/units/0046f8c0.cpp", "Pinned original image review controls route precedence, cursor sprite dispatch, signed zoom, actual API imports and original member/data dependencies. Bounded compile and host controls do not establish game acceptance."], "reason": "Recover the genuine MapWin/Console owner operation using typed members, actual shared storage, virtual base APIs and full original branch evidence; keep seed and historical obligations."}
// symbol    ?on_button_clicked@MapWin@@UAEXH@Z
// RECOVERY_ASSOCIATED: v1 switch_targets 0x0046F8C0 0x0046F9E8 0x0046F9F8 0x0046F8E6
void MapWin::on_button_clicked(int button) {
    ConsoleInfoWin.reset();
    ConsoleStatusWin.reset();
    switch (button) {
    case 0:
        if (map_view_index_ != 0) {
            view_active_ = 0;
            close();
        }
        break;
    case 1:
        ConsoleGlobal.zoom(0x203, map_view_index_);
        break;
    case 2:
        ConsoleGlobal.zoom(0x204, map_view_index_);
        break;
    case 3:
        if (map_view_index_ != 0) {
            view_flags_ ^= 0x40000000U;
            standard_caption();
        }
        break;
    default:
        break;
    }
}


/*
Purpose: Report a left click on the map, but only when map input is enabled.
         The VC6 override ABI enters through the GraphicWin virtual base;
         ordinary typed member calls perform the receiver adjustment.
// ORIGINAL: 0x0046EBA0 ?on_left_click@MapWin@@QAEXHH@Z 0x0046EBA0-0x0046EBC5 BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned callback enters its GraphicWin view and subtracts 21A6C once before MapWin::click; distinct incoming adjustors retain their source mappings.", "Fresh VC6 private comparison: previous raw-this spelling emits ECX-434D8, twice the MapWin virtual-base offset; direct typed click emits ECX-21A6C as pinned.", "Existing MapWin virtual GraphicWin hierarchy and typed override generate the receiver conversion; left/right forward the original two integers and button0/1 without changing callers or view tables."], "reason": "Recover MapWin click dispatch with compiler-owned virtual-base adjustment, not a second raw source receiver subtraction. Preserve input gate, original arguments, button selector and historical matching obligation."}
// symbol    ?on_left_click@MapWin@@UAEXHH@Z
// size      37 bytes
// prototype void (__thiscall ?on_left_click@MapWin@@QAEXHH@Z)(MapWin* this, int, int)
// callers   0   call targets   1
// kind      game
// flags     frame;hidden;sp_ready;purged_ok
// calls     0x0046D5D0
Return Value: n/a
Status: Complete
*/
void MapWin::on_left_click(int a1, int a2) {
    if (MapInputEnabled == 0) {
        return;
    }
    click(a1, a2, 0);
}

/*
Purpose: Report a right click on the map, but only when map input is enabled.
         Same compiler-owned virtual-base adjustment as the left click.
// ORIGINAL: 0x0046EBE0 ?on_right_click@MapWin@@QAEXHH@Z 0x0046EBE0-0x0046EC05 BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned callback enters its GraphicWin view and subtracts 21A6C once before MapWin::click; distinct incoming adjustors retain their source mappings.", "Fresh VC6 private comparison: previous raw-this spelling emits ECX-434D8, twice the MapWin virtual-base offset; direct typed click emits ECX-21A6C as pinned.", "Existing MapWin virtual GraphicWin hierarchy and typed override generate the receiver conversion; left/right forward the original two integers and button0/1 without changing callers or view tables."], "reason": "Recover MapWin click dispatch with compiler-owned virtual-base adjustment, not a second raw source receiver subtraction. Preserve input gate, original arguments, button selector and historical matching obligation."}
// symbol    ?on_right_click@MapWin@@UAEXHH@Z
// size      37 bytes
// prototype void (__thiscall ?on_right_click@MapWin@@QAEXHH@Z)(MapWin* this, int, int)
// callers   0   call targets   1
// kind      game
// flags     frame;hidden;sp_ready;purged_ok
// calls     0x0046D5D0
Return Value: n/a
Status: Complete
*/
void MapWin::on_right_click(int a, int b) {
    if (MapInputEnabled == 0) {
        return;
    }
    click(a, b, 1);
}


/*
Purpose: Unknown; the legacy implementation is a constant return that returns.
// ORIGINAL: 0x0046EBD0 ?on_left_double_click@MapWin@@QAEXHH@Z 0x0046EBD0-0x0046EBD3 BYTE_EXACT
// symbol    ?on_left_double_click@MapWin@@UAEXHH@Z
// size      3 bytes
// prototype void (__thiscall ?on_left_double_click@MapWin@@QAEXHH@Z)(MapWin* this, int, int)
// callers   0   call targets   0
// kind      game
// flags     hidden;sp_ready;purged_ok
// calls     (none)
Return Value: n/a
Status: Complete
*/
void MapWin::on_left_double_click(int, int) {
}

/*
Purpose: Unknown; the legacy implementation is a constant return that returns.
// ORIGINAL: 0x0046EFF0 ?on_left_up@MapWin@@QAEXHH@Z 0x0046EFF0-0x0046EFF3 BYTE_EXACT
// symbol    ?on_left_up@MapWin@@UAEXHH@Z
// size      3 bytes
// prototype void (__thiscall ?on_left_up@MapWin@@QAEXHH@Z)(MapWin* this, int, int)
// callers   0   call targets   0
// kind      game
// flags     sp_ready;purged_ok
// calls     (none)
Return Value: n/a
Status: Complete
*/
void MapWin::on_left_up(int, int) {
}


/*
Purpose: Unknown; the legacy implementation is a constant return that returns 0.
// ORIGINAL: 0x00462970 ?UNK2@MapWin@@QAEHXZ 0x00462970-0x00462973 BYTE_EXACT
// size      3 bytes
// prototype int (__thiscall ?UNK2@MapWin@@QAEHXZ)(MapWin* this)
// callers   0   call targets   0
// kind      game
// flags     hidden;sp_ready;purged_ok
// calls     (none)
Return Value: 0, always
Status: Complete
*/
int MapWin::UNK2() {
    return 0;
}


/*
Purpose: Broadcast one tile through the live MapWin table. The original
         global __cdecl entry walks slots at 0x007D3C3C, skips null entries,
         exempts slot zero from the 0x1DD74 activity gate, and dispatches the
         surviving windows through MapWin::draw_radius with radius zero.
         The owning MapWin implementation uses the existing typed table and
         member dispatch; this is not a Console receiver method.
// ORIGINAL: 0x0046AF40 ?draw_tile@@YAXHHH@Z 0x0046AF40-0x0046AF86 BYTE_EXACT
// size      70 bytes
// prototype void (__cdecl ?draw_tile@@YAXHHH@Z)(int xCoord, int yCoord, int drawType)
// callers   34   call targets   1
// kind      game
// flags     frame;hidden;sp_ready;purged_ok
// calls     0x0046A2A0
Return Value: n/a. EAX on return is path-dependent leftover (draw_radius's own
              residue, the zero flag read at 0x0046AF5F, or a stale value when
              the last slot is empty), not a computed result, so unlike
              GraphicWin::close there is no residue to preserve and the void
              return is faithful.
Status: Broadcast body complete; radius renderer dependencies remain unfinished.
*/
void __cdecl draw_tile(int x_coord, int y_coord, int draw_type) {
    for (size_t slot = 0; slot < MapWinTableSlots; ++slot) {
        // Re-read every iteration, as `mov ecx, dword ptr [esi]` at 0x0046AF51
        // does: a callee that rewrites the table is seen by later slots.
        MapWin *const window = MapWinTable[slot];
        // 0x0046AF53 test / 0x0046AF55 je - the null test comes first, so an
        // empty slot 0 draws nothing despite the exemption below.
        if (window == nullptr) {
            continue;
        }
        // 0x0046AF57 `cmp esi, 0x7d3c3c` / 0x0046AF5D je. The cursor only ever
        // walks forward from the table base, so comparing it against that base
        // is exactly "is this slot index 0?" - the primary map window is
        // exempt from the activity gate.
        if (slot != 0) {
            const uint32_t active =
                window->view_active_;
            if (active == 0) {
                continue;
            }
        }
        // 0x0046AF71: __thiscall on the slot value still live in ECX, with the
        // pushes at 0x0046AF6C..0x0046AF70 giving the stack order
        // (x_coord, y_coord, 0, draw_type) - the pushes run right to left, so
        // the last one (`push eax`, [ebp+8]) is the first stack argument. The
        // literal 0 is this function's discriminator; see draw_tiles.
        // THE METHOD, not the seam directly - the image's own call site is
        // `call 0x46a2a0`, a direct rel32; the free `draw_radius` (mapwin.cpp)
        // is the worked example of the same lever.
        window->draw_radius(x_coord, y_coord, 0, draw_type);
    }
}


/*
Purpose: Broadcast a tile and its surrounding ring through the live MapWin
         table. This global __cdecl entry has the same slot/null/activity
         checks as draw_tile and dispatches MapWin::draw_radius with radius
         one, as shown by its original push at 0x0046B16D.
// ORIGINAL: 0x0046B140 ?draw_tiles@@YAXHHH@Z 0x0046B140-0x0046B186 BYTE_EXACT
// size      70 bytes
// prototype
// callers   10   call targets   1
// kind      game
// flags     frame;hidden;sp_ready;purged_ok
// calls     0x0046A2A0
Return Value: n/a; same path-dependent EAX leftover as draw_tile.
Status: Broadcast body complete; radius renderer dependencies remain unfinished.
*/
void __cdecl draw_tiles(int x_coord, int y_coord, int draw_type) {
    for (size_t slot = 0; slot < MapWinTableSlots; ++slot) {
        // 0x0046B151, mirroring 0x0046AF51.
        MapWin *const window = MapWinTable[slot];
        // 0x0046B153 test / 0x0046B155 je.
        if (window == nullptr) {
            continue;
        }
        // 0x0046B157 `cmp esi, 0x7d3c3c` / 0x0046B15D je.
        if (slot != 0) {
            const uint32_t active =
                window->view_active_;
            if (active == 0) {
                continue;
            }
        }
        // 0x0046B171, with `push 1` at 0x0046B16D supplying the radius.
        // THE METHOD, not the seam directly - same lever as draw_tile above.
        window->draw_radius(x_coord, y_coord, 1, draw_type);
    }
}


// Both original identities are free __cdecl entry points. Their shared
// MapWinTable and typed draw_radius receiver path are owned here; no fixed
// executable-address dispatch was added to the recovered bodies.

/*
Purpose: Report whether this object IS the process-wide Console.

             xor eax,eax / cmp ecx,0x9156B0 / sete al / ret

         An identity comparison against a fixed address, normalised to 0 or 1
         by `sete`. It dereferences nothing, so there is no memory access to
         model - only the address itself.

         0x009156B0 is already bound and named: ConsoleGlobal in console.h. So
         this adds no NEW fixed-address binding, it reuses the one the Console
         recovery already declared, and the comparison is written against the
         name rather than the literal.
// ORIGINAL: 0x00462960 ?UNK1@MapWin@@QAEHXZ 0x00462960-0x0046296C BYTE_EXACT
// size      12 bytes
// prototype int (__thiscall ?UNK1@MapWin@@QAEHXZ)(MapWin* this)
// callers   0   call targets   0
// kind      game
// flags     hidden;sp_ready;purged_ok
// calls     (none)
Return Value: 1 when this is ConsoleGlobal, 0 otherwise
Status: Complete
*/
int MapWin::UNK1() {
    return this == static_cast<MapWin *>(&ConsoleGlobal) ? 1 : 0;
}

// Original0x0046B310 tests the requested tile against the visible scroll
// window, clamps it to the map, and recentres only when it reaches an edge.
// The primary Console-derived map has an additional base-window hit region.
// ORIGINAL: 0x0046B310 ?focus@MapWin@@QAEHHH@Z 0x0046B310-0x0046B50C FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["git:276d612614085e5d57743cf8cc92903d9468e346:src/unrecovered/0046b310.cpp", "Pinned original image review controls route precedence, cursor sprite dispatch, signed zoom, actual API imports and original member/data dependencies. Bounded compile and host controls do not establish game acceptance."], "reason": "Recover the genuine MapWin/Console owner operation using typed members, actual shared storage, virtual base APIs and full original branch evidence; keep seed and historical obligations."}
// TRIED: literal register-mirroring transcription (eax/ecx/edx/ebx/edi as plain int locals) of the singleton-fast-path vs. wrap/clamp slow-path split on `this == 0x9156b0`; the sign-extraction idiom `and 0x80000000; neg; sbb; and 2; add 2` reduced to `(field < 0) ? 4 : 2`. MISMATCH #4 push/xor in the prologue - compiles and the branch/merge structure follows the disasm.
int MapWin::focus(int x, int y) {
    int moved = 0;
    if (this == static_cast<MapWin *>(&ConsoleGlobal)) {
        if (in_box(x, y, &MapWinPrimaryCorner) == 0) {
            if (map_view_index_ == 0) {
                ConsoleGlobal.field_23BFC_ = 1;
                ConsoleGlobal.cursor_blink_phase_ = ConsoleGlobal.cursor_active_ == 0;
            }
            incremental_scroll_ = 1;
            set_center(x, y, 1);
            incremental_scroll_ = 0;
            return 1;
        }
        return 0;
    }
    const int left = view_origin_x_;
    const int top = view_origin_y_;
    const int right = wrap_map_x(left + even_row_columns_ * 2 - 2);
    const int bottom = top + rows_below_ * 2 - 2;
    if (!(MapIsFlat & 1)) {
        if (x <= static_cast<int>(odd_row_columns_ * 2) &&
            left >= MapLongitudeBounds - static_cast<int>(odd_row_columns_ * 2)) {
            x += MapLongitudeBounds;
        }
    }
    const int margin = (view_flags_ & 0x80000000) ? 4 : 2;
    if (margin_x_ == 0) {
        if (MapIsFlat & 1) {
            x = range(x, margin, MapLongitudeBounds - margin - 1);
            if (x & 1) {
                x--;
            }
            if (y & 1) {
                x++;
            }
        }
        if (x <= left + margin || x >= right - margin) {
            moved = 1;
        }
    }
    if (margin_y_ == 0) {
        y = range(y, margin, MapLatitudeBounds - margin - 1);
        if (x & 1) {
            x--;
        }
        if (y & 1) {
            x++;
        }
        if (y <= top + margin || y >= bottom - margin) {
            moved = 1;
        }
    }
    if (moved) {
        if (map_view_index_ == 0) {
            ConsoleGlobal.field_23BFC_ = 1;
            ConsoleGlobal.cursor_blink_phase_ = ConsoleGlobal.cursor_active_ == 0;
        }
        set_center(x, y, 1);
    }
    return moved;
}

// Superseded seed deleted; seed paths below are historical Git provenance.
// ORIGINAL: 0x0046B1F0 ?set_center@MapWin@@QAEXHHH@Z 0x0046B1F0-0x0046B303 BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["src/recovered/units/0046b1f0.cpp and original 0x0046B1F0-0x0046B303; Vehs+0xE is faction_id."], "reason": "Home map recentering with real receiver fields, destination vehicle state and redraw."}
void MapWin::set_center(int x, int y, int draw_type) {
    TutorialWindow.reset();
    if ((x ^ y) & 1) {
        if (x & 1) {
            --x;
        }
        if (y & 1) {
            ++x;
        }
    }
    const int old_x = center_x_;
    const int old_y = center_y_;
    // The image inlines the shared wrap (one `mov eax,ebx` for both the flat
    // and in-range paths) and sets the -1 destination on the non-Console
    // path only.
    center_x_ = wrap_map_x(x);
    center_y_ = y;

    int destination;
    if (this == static_cast<MapWin *>(&ConsoleGlobal)) {
        destination = DestinationVehicleId;
        if (destination >= 0 &&
            (Vehs[destination].faction_id == ConsoleGlobal.faction_id_ ||
             (GameDataStateStorage.fields_.game_state_ & STATE_OMNISCIENT_VIEW)) &&
            !(GameDataStateStorage.fields_.game_more_preferences_ & 0x2000000)) {
            ConsoleGlobal.cover_window_.fill(9);
        }
    } else {
        destination = -1;
    }
    if (old_x != center_x_ || old_y != center_y_) {
        draw_map(draw_type);
        if (map_view_index_ == 0) {
            WorldClimateWorldWin.follow_center(x, y);
        }
    }
    if (destination >= 0) {
        draw_my_dest(destination);
    }
}

// The binder recorded the formerly unfinished state; the tile walker is now
// source-owned. base_draw remains the explicit unfinished rendering callee.
// Superseded seed deleted; seed paths below are historical Git provenance.
// ORIGINAL: 0x00469B40 ?gen_bases_only@MapWin@@QAEXXZ 0x00469B40-0x00469C9F BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["src/recovered/units/00469b40.cpp retains the complete tile-walk seed; MapWin fields at 0x1DDA4..0x1DDD8 and map_loc determine the source-owned traversal."], "reason": "Home the base-only tile traversal reached by WorldWin redraw; base_draw remains an explicitly unfinished rendering dependency."}
void MapWin::gen_bases_only() {
    for (int row = 0; row < rows_above_ + rows_below_ + 1; ++row) {
        const int tile_y = view_origin_y_ + row;
        const int start_x = view_origin_x_ + (row & 1);
        const int count = (row & 1) ? odd_row_columns_ : even_row_columns_;
        for (int i = 0; i < count; ++i) {
            const int wrapped_x = wrap_map_x(start_x + i * 2);
            if (on_map(wrapped_x, tile_y)) {
                Map *tile = map_loc(wrapped_x, tile_y);
                if ((tile->bit & 1) != 0) {
                    const int owner = tile->val2 & 0xF;
                    if (owner < 8) {
                        if (owner >= 0) {
                            int pixel_x;
                            int pixel_y;
                            tile_to_pixel(wrapped_x, tile_y, &pixel_x, &pixel_y);
                            const int faction = (GameDataStateStorage.fields_.game_state_ & STATE_OMNISCIENT_VIEW)
                                                    ? -1 : ConsoleGlobal.faction_id_;
                            draw_bases(wrapped_x, tile_y, pixel_x,
                                       pixel_y - tile_center_dy_, faction);
                        }
                    }
                }
            }
        }
    }
}

// Superseded seed deleted; seed paths below are historical Git provenance.
// ORIGINAL: 0x00467190 ?draw_bases@MapWin@@QAEXHHHHH@Z 0x00467190-0x004672B8 BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["src/recovered/units/00467190.cpp complete 296-byte seed; pinned original 0x00467190-0x004672B8; BaseWin+0x40B0C owns focused base id."], "reason": "Home map base-overlay eligibility and typed Base/Map visibility checks; base_draw remains explicitly unfinished."}
void MapWin::draw_bases(int tile_x, int tile_y, int pixel_x, int pixel_y,
                        int faction_id) {
    if ((view_flags_ & 0x200080) == 0) {
        return;
    }
    if (MapBaseDisplayOverride == 0 && ControlTurnPhase == 0 &&
        (GameDataStateStorage.fields_.game_rules_ & 0x80) == 0) {
        return;
    }
    const int base_id = base_at(tile_x, tile_y);
    if (base_id < 0) {
        return;
    }
    if ((GameDataStateStorage.fields_.game_state_ & STATE_OMNISCIENT_VIEW) == 0) {
        if ((PlayersData[faction_id].flags & 0x200) == 0 &&
            (map_loc(tile_x, tile_y)->visibility & (1 << faction_id)) == 0) {
            return;
        }
        if (Bases[base_id].faction_id_current != ConsoleGlobal.faction_id_ &&
            (Bases[base_id].visibility &
             (1 << ConsoleGlobal.faction_id_)) == 0) {
            return;
        }
    }
    if ((view_flags_ & 0x200000) != 0 &&
        base_id != TutWinBaseWindow.focused_base_id()) {
        return;
    }
    base_draw(static_cast<Buffer *>(this), base_id, pixel_x, pixel_y,
              zoom_offset_, (view_flags_ >> 18) & 8);
}


/*
// ORIGINAL: 0x0046B1D0 ?on_redraw@MapWin@@QAEXXZ 0x0046B1D0-0x0046B1E8 BYTE_EXACT
// symbol    ?on_redraw@MapWin@@UAEXXZ
// size      24 bytes
// prototype void (__thiscall ?on_redraw@MapWin@@QAEXXZ)(MapWin* this)
// callers   0   call targets   1
// kind      game
// flags     sp_ready;purged_ok
// calls     0x0046A550
// TRIED 2026-09-26 (Win slot-12 on_redraw rename batch): the rename made
//            this a genuine Win slot12 override, so VC6 now enters it with
//            the GraphicWin-subobject receiver instead of the complete
//            object (-0x21A6C delta folded into every this-relative
//            displacement). The raw offsets were re-anchored for that
//            convention: the flag read is +4 and the draw_map receiver is
//            the unadjusted this, which emits the image's
//            `mov eax,[ecx-0x21a68] ... add ecx,0xfffde594; call 0x46a550`.
//            The pre-rename spellings (-0x21a68 read, -0x21a6c receiver)
//            measured BYTE_EXACT only while the function overrode nothing.
Status: Complete
*/
void MapWin::on_redraw() {
    if (owned_ != 0) {
        draw_map(1);
    }
}
/*
// ORIGINAL: 0x0046FA00 ?on_resize@MapWin@@QAEXHH@Z 0x0046FA00-0x0046FA1A BYTE_EXACT
// symbol    ?on_resize@MapWin@@UAEXHH@Z
// size      26 bytes
// prototype void (__thiscall ?on_resize@MapWin@@QAEXHH@Z)(MapWin* this, int, int)
// callers   0   call targets   1
// kind      game
// flags     sp_ready;purged_ok
// calls     0x0046FB80
Status: Complete
*/
void MapWin::on_resize(int, int) {
    if ((view_flags_ & 0x80000000) == 0) do_image_buttons();
}
// Scroll the retained image, then regenerate the exposed tile regions.
// Tile damage uses inclusive Y and possibly wrapped X, unlike pixel RECTs.
// The original's meaningful domain has live window/buffer objects and map
// coordinates, dimensions and altitude sums representable as signed ints.
// ORIGINAL: 0x0046A550 ?draw_map@MapWin@@QAEXH@Z 0x0046A550-0x0046AD51 BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Original46A550..46AD51 and caller46B1D0; retired seed git:5605e9af:src/unrecovered/0046a550.cpp records this identity and exact span.", "Original46AC00..46ACCD establishes independent rectangle snapshots;46A940..46A95D translates four shared Vert values;46AD18/46AD42 dispatch through Win slots17/63.", "Original46A58D..46A5A7 snapshots old origin only for an existing incremental image; calculate_dimensions owns initialization on full rendering."], "reason": "MapWin owns this unadjusted-this map-scrolling controller; direct callers and its tile/damage members identify the owner. The original independently saves each tile region around two clipped generations, unlike the retained transcription seed."}
// TRIED (retired seed git:5605e9af:src/unrecovered/0046a550.cpp): prologue diverges at #6 (orig 'push edi' before 'xor edi,edi', rebuilt reorders them) regardless of where the vbase/mapBuf virtual-base pointer is computed (top of function vs. first use) or where 'int edi' is declared/initialised; body is otherwise a full instruction-level transcription (goto per original jcc, register-named locals, stack slots as vXX locals) reaching 319/702 common mnemonics.
// WORKAROUND(decl): named dimensions and wrap results affect VC6's
// register choices. The two damage rectangles share the scratch RECT.
void MapWin::draw_map(int draw_type) {
    // Original46A563..46A57A zeroes [ebp-0x60] (vertical) before [ebp-0x40]
    // (horizontal): vertical_pixels is declared first.
    RECT vertical_pixels = {0, 0, 0, 0};
    // One 16-byte scratch rectangle at [ebp-0x50], between the two pixel
    // rectangles: it receives the clip copy (46A5D6..5FD), the vertical
    // damage top (46A753/46A778 spill to [ebp-0x4c] = .top) and both damage
    // snapshots (46AC03, 46AC7C). The clip copy survives only because this
    // same variable is read back by the snapshot restores.
    RECT rect;
    RECT horizontal_pixels = {0, 0, 0, 0};
    // WORKAROUND(decl): the wrapped edges occupy [ebp-8] and [ebp-0xc].
    // After publishing the damage rectangle the same slots hold the
    // current pixel Y and the X coordinate used by get_alt.
    int left_edge;
    int right_edge;
    // Uninitialised on purpose: the image only writes these slots when the
    // incremental flag is set (46A595..46A5A4); there is no zero store.
    int old_x;
    int old_y;
    int mouse_x;
    int mouse_y;

    if (margin_x_ != 0 || margin_y_ != 0) {
        incremental_scroll_ = 0;
    }
    if (incremental_scroll_ != 0) {
        old_x = view_origin_x_;
        old_y = view_origin_y_;
    }
    calculate_dimensions();

    if (incremental_scroll_ != 0) {
        // The origin is read from the members at every use, not cached.
        if (old_x == view_origin_x_ && old_y == view_origin_y_) {
            return;
        }
        // 0x0046A5D6..46A5FD: a 16-byte copy of the buffer's saved clip
        // (Buffer+0x30) that nothing reads before it is overwritten.
        rect = Buffer::clip_rect();

        if (old_x == view_origin_x_) {
            horizontal_damage_.left = 0;
            horizontal_damage_.top = 0;
            horizontal_damage_.right = 0;
            horizontal_damage_.bottom = 0;
        } else {
            // VC6 hoists the shared longitude load to 0x46A621, keeping
            // the flags from the horizontal motion test for 0x46A633.
            // The Mac draw_map (0x1476F0..0x147890) finishes the rectangle
            // in each direction before wrapping both horizontal edges.
            if (old_x < view_origin_x_) {
                const int columns = even_row_columns_ + odd_row_columns_;
                if (view_origin_x_ - old_x > columns) {
                    rect.left = view_origin_x_ - 1;
                    // WORKAROUND(decl): the reference keeps the partial
                    // sum in EDX through the addition at 0x46A644.
                    int span;
                    int &width = span;
                    width = MapLongitudeBounds - view_origin_x_;
                    width += rect.left;
                    rect.right = width + old_x + 2;
                    rect.top = view_origin_y_;
                    rect.bottom = rows_below_ + rows_above_ + rect.top;
                } else {
                    const int left = columns + old_x - 2;
                    rect.right = view_origin_x_ - old_x + left + 2;
                    rect.left = left;
                    rect.top = view_origin_y_;
                    rect.bottom = rows_below_ + rows_above_ + rect.top;
                }
            } else {
                if (old_x - view_origin_x_ > even_row_columns_ + odd_row_columns_) {
                    rect.right = MapLongitudeBounds - old_x;
                    rect.left = even_row_columns_ + odd_row_columns_ + old_x - 1;
                    rect.right += view_origin_x_;
                    rect.right += rect.left;
                    rect.top = view_origin_y_;
                } else {
                    rect.left = view_origin_x_;
                    rect.right = rect.left - view_origin_x_ + old_x + 1;
                    rect.top = view_origin_y_;
                }
                rect.bottom = rows_below_ + rows_above_ + rect.top;
            }
            // The right wrap shares the unchanged result across the flat
            // and in-range paths. The damage address stays in EDX at 46A6DA.
            RECT *const damage = &horizontal_damage_;
            left_edge = wrap_map_x(rect.left);
            rect.left = left_edge;
            right_edge = xrange(rect.right);
            rect.right = right_edge;
            *damage = rect;
            damage->left += -1;
            damage->right += 1;
        }

        if (old_y == view_origin_y_) {
            vertical_damage_.left = 0;
            vertical_damage_.top = 0;
            vertical_damage_.right = 0;
            vertical_damage_.bottom = 0;
        } else {
            // Both directions use the top coordinate to compute the bottom
            // edge, which stays in EDX through both wraps (0x46A77D..0x46A7AC).
            int top;
            int bottom;
            if (old_y < view_origin_y_) {
                // WORKAROUND(volatile): finish the row sum in EDX before
                // reusing EAX for the even column count at 0x46A738.
                const volatile MapWin *window = this;
                const int rows = window->rows_below_ + window->rows_above_;
                rect.right = window->even_row_columns_;
                const int left = view_origin_x_;
                rect.left = left;
                top = rows + old_y - 1;
                rect.right += window->odd_row_columns_;
                // WORKAROUND(decl): reading through the reference lets VC6
                // reload old_y at 0x46A750 before spilling rect.top.
                rect.bottom = old_y;
                const LONG &previous_y = rect.bottom;
                rect.top = top;
                bottom = top - previous_y;
                rect.right += left;
                bottom += view_origin_y_;
            } else {
                const int columns = even_row_columns_ + odd_row_columns_;
                rect.left = view_origin_x_;
                rect.right = columns + view_origin_x_;
                top = view_origin_y_;
                bottom = top - view_origin_y_ + old_y;
                rect.top = top;
            }
            rect.bottom = bottom;
            // gt r105: the image wraps rect.right in place (0x46A7A0..0x46A7AC,
            // `add eax,edi` / `sub eax,edi` into the input's register) and
            // spills rect.top ([ebp-0x4c]) instead. A named `right` result is a
            // second web that loses to rect.top (pass 6) and is cut at the
            // *damage copy, so it was stored per arm; assigning the xrange
            // result straight back keeps one rect.right web, served early.
            const int left = xrange(rect.left);  // WORKAROUND(decl): named local, see above
            rect.left = left;
            rect.right = xrange(rect.right);
            RECT *const damage = &vertical_damage_;
            *damage = rect;
            // 46A7CA: add ecx,-4 (not sub ecx,4).
            damage->top += -4;
            damage->bottom += 4;
        }

        int current_pixel_x;
        int &current_pixel_y = left_edge;
        tile_to_pixel(view_origin_x_, view_origin_y_,
                      &current_pixel_x, &current_pixel_y);
        // Conversion may change the origin. Cache it only after that call,
        // then retain the same tile through all four altitude queries.
        const int altitude_y = view_origin_y_;
        int &altitude_x = right_edge;
        altitude_x = view_origin_x_;
        int altitude = get_alt(altitude_x, altitude_y, 4);
        altitude += get_alt(altitude_x, altitude_y, 3);
        altitude += get_alt(altitude_x, altitude_y, 2);
        altitude += get_alt(altitude_x, altitude_y, 1);
        // SAR rounds negative sums down, unlike signed division by four.
        current_pixel_y += altitude >> 2;

        int old_pixel_x;
        int old_pixel_y;
        tile_to_pixel(old_x, old_y, &old_pixel_x, &old_pixel_y);
        altitude = get_alt(old_x, old_y, 4);
        altitude += get_alt(old_x, old_y, 3);
        altitude += get_alt(old_x, old_y, 2);
        altitude += get_alt(old_x, old_y, 1);
        old_pixel_y += altitude >> 2;

        const int dx = old_pixel_x - current_pixel_x;
        const int dy = old_pixel_y - current_pixel_y;
        // 46A8B8..46A8FA evaluates the four offsets left to right into
        // frame slots before converting `this` (null-checked) for the source.
        // dest_x is computed before dest_y (0x46A8E3 tests dx first).
        const int source_x = dx < 0 ? -dx : 0;
        const int source_y = dy < 0 ? -dy : 0;
        const int dest_x = dx > 0 ? dx : 0;
        const int dest_y = dy > 0 ? dy : 0;
        Buffer::copy(this, source_x, source_y, dest_x, dest_y,
                     Buffer::dib_.bmiHeader.biWidth,
                     -Buffer::dib_.bmiHeader.biHeight);
        for (int corner = 0; corner < 4; ++corner) {
            MapCornerCopy[corner].x -= dx;
            MapCornerCopy[corner].y -= dy;
        }

        // 46A95F..46A971: both pixel rectangles get left = right (still the
        // zero initialisers here) before being rebuilt below.
        vertical_pixels.left = vertical_pixels.right;
        horizontal_pixels.left = horizontal_pixels.right;

        // Seam test on the live origin; each |x| is alpha.h's ABS macro
        // (sub/jns at 46A976, test/jl at 46A997).
        if (ABS(view_origin_x_ - old_x) >
            even_row_columns_ + odd_row_columns_) {
            if (view_origin_x_ < old_x) {
                set_rectangle_dimensions(
                    &horizontal_pixels,
                    Buffer::dib_.bmiHeader.biWidth - ABS(dx), 0,
                    ABS(dx), -Buffer::dib_.bmiHeader.biHeight);
                GraphicWin::fill(
                    Buffer::dib_.bmiHeader.biWidth - ABS(dx), 0,
                    ABS(dx), -Buffer::dib_.bmiHeader.biHeight, 0);
            } else {
                set_rectangle_dimensions(&horizontal_pixels, 0, 0,
                                         ABS(dx),
                                         -Buffer::dib_.bmiHeader.biHeight);
                GraphicWin::fill(0, 0, ABS(dx),
                                 -Buffer::dib_.bmiHeader.biHeight, 0);
            }
        } else if (dx < 0) {
            // 46AA64: neg edi, then width - edi: the same |dx| form as the
            // branch above (the abs value is materialised, then subtracted).
            set_rectangle_dimensions(&horizontal_pixels,
                                     Buffer::dib_.bmiHeader.biWidth - ABS(dx), 0,
                                     ABS(dx), -Buffer::dib_.bmiHeader.biHeight);
            GraphicWin::fill(Buffer::dib_.bmiHeader.biWidth - ABS(dx), 0, ABS(dx),
                             -Buffer::dib_.bmiHeader.biHeight, 0);
        } else {
            set_rectangle_dimensions(&horizontal_pixels, 0, 0, dx,
                                     -Buffer::dib_.bmiHeader.biHeight);
            GraphicWin::fill(0, 0, dx, -Buffer::dib_.bmiHeader.biHeight, 0);
        }

        if (dy < 0) {
            set_rectangle_dimensions(&vertical_pixels, 0,
                                     -Buffer::dib_.bmiHeader.biHeight - ABS(dy),
                                     Buffer::dib_.bmiHeader.biWidth, ABS(dy));
            GraphicWin::fill(0, -Buffer::dib_.bmiHeader.biHeight - ABS(dy),
                             Buffer::dib_.bmiHeader.biWidth, ABS(dy), 0);
        } else {
            set_rectangle_dimensions(&vertical_pixels, 0, 0,
                                     Buffer::dib_.bmiHeader.biWidth, dy);
            GraphicWin::fill(0, 0, Buffer::dib_.bmiHeader.biWidth, dy, 0);
        }
    }

    // Clearing may have disabled incremental rendering. Full rendering
    // inherits the current clip and skips the incremental feedback/reset.
    if (incremental_scroll_ == 0) {
        const int faction = (GameDataStateStorage.fields_.game_state_ & 0x80) != 0
                                ? -1 : ConsoleGlobal.faction_id_;
        gen_map(faction, draw_type < 0);
    } else {
        if (IsRectEmpty(&vertical_pixels)) {
            Buffer::set_clip(&horizontal_pixels);
            const int faction = (GameDataStateStorage.fields_.game_state_ & 0x80) != 0
                                    ? -1 : ConsoleGlobal.faction_id_;
            gen_map(faction, draw_type < 0);
        } else if (IsRectEmpty(&horizontal_pixels)) {
            vertical_pixels.top -= 10;
            Buffer::set_clip(&vertical_pixels);
            const int faction = (GameDataStateStorage.fields_.game_state_ & 0x80) != 0
                                    ? -1 : ConsoleGlobal.faction_id_;
            gen_map(faction, draw_type < 0);
        } else {
            vertical_pixels.top -= 10;
            rect = vertical_damage_;
            vertical_damage_.left = horizontal_damage_.right;
            Buffer::set_clip(&horizontal_pixels);
            int faction = (GameDataStateStorage.fields_.game_state_ & 0x80) != 0
                              ? -1 : ConsoleGlobal.faction_id_;
            gen_map(faction, draw_type < 0);
            vertical_damage_ = rect;

            // Save this rectangle AFTER the first generation: that call
            // may have changed it. The old seed omitted this second save.
            rect = horizontal_damage_;
            horizontal_damage_.left = horizontal_damage_.right;
            Buffer::set_clip(&vertical_pixels);
            faction = (GameDataStateStorage.fields_.game_state_ & 0x80) != 0
                          ? -1 : ConsoleGlobal.faction_id_;
            gen_map(faction, draw_type < 0);
            horizontal_damage_ = rect;
        }
        if (goto_targeting_ != 0) {
            ConsoleGlobal.get_mouse_pos(&mouse_x, &mouse_y);
            on_mouse_move(mouse_x, mouse_y);
        }
        Buffer::restore_clip();
    }
    if (draw_type != 0) {
        on_update();
    }
}



// ORIGINAL: 0x004672C0 ?direct_dest_line@MapWin@@QAEXHHHHHHHH@Z 0x004672C0-0x0046742C BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Original4672C0..46742C; retired seed git:5605e9af:src/recovered/units/004672c0.cpp records this identity and exact span.", "Original467388 uses source Y as the default color; both tile conversions precede center-offset reads, and cover rendering performs both screen-to-client conversions."], "reason": "MapWin projects both endpoints and draws the route edge on either CoverWindow or its own Buffer. Preserve both target branches and the original phase/color selection; the patterned Buffer dependency remains explicitly unfinished."}
void MapWin::direct_dest_line(int x1, int y1, int x2, int y2, int triad,
                             int pattern_on, int pattern_off, int cover) {
    int color;
    Win::update_cursor(0, 1);
    int pixel_x1;
    int pixel_y1;
    int pixel_x2;
    int pixel_y2;
    tile_to_pixel(x1, y1, &pixel_x1, &pixel_y1);
    tile_to_pixel(x2, y2, &pixel_x2, &pixel_y2);
    // Both center offsets are read after BOTH conversions, then reused.
    const int center_x = tile_center_dx_;
    const int center_y = tile_center_dy_;
    pixel_x1 += center_x;
    pixel_y1 += center_y;
    pixel_x2 += center_x;
    pixel_y2 += center_y;

    switch (triad) {
    case 0:
        color = 0xfa;
        break;
    case 1:
        color = 0xfe;
        if (cover == 0) {
            pixel_x1++;
            pixel_x2++;
            pixel_y1++;
            pixel_y2++;
        }
        break;
    case 2:
        color = 0xf9;
        if (cover == 0) {
            pixel_y1--;
            pixel_y2--;
        }
        break;
    }
    // BUG IN THE ORIGINAL: no default; any other triad leaves color unset
    // (the image reads its dead y1 home slot at 467388).
    if (group_move_ != 0) {
        color = 0xfb;
    }

    if (cover != 0) {
        Win::screen_to_client(&pixel_x1, &pixel_y1);
        Win::screen_to_client(&pixel_x2, &pixel_y2);
        ConsoleGlobal.cover_window_.Buffer::line(pixel_x1, pixel_y1, pixel_x2, pixel_y2, color);
    } else {
        const int phase = (pattern_on + pattern_off - 1) & PlanLineCounter;
        // This genuine nine-argument dependency is not omitted: its owning
        // Buffer implementation is a separate, explicit recovery obligation.
        Buffer::line(pixel_x1, pixel_y1, pixel_x2, pixel_y2,
                     0, color, pattern_on, pattern_off, phase);
    }
}

// Route-preview tile distance: wrapped |dx| plus |dy|. The x term is map.h's
// x_dist; an open-coded copy with its own temporaries shifts VC6's register
// choice in draw_vehicles (0x00466CA0).
static inline int mapwin_route_distance(int x1, int y1, int x2, int y2) {
    return x_dist(x1, x2) + abs(y1 - y2);
}

// ORIGINAL: 0x00467430 ?dest_line@MapWin@@QAEXHHHHHHHHHHH@Z 0x00467430-0x00467958 BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Original467430..467958; retired seed git:5605e9af:src/recovered/units/00467430.cpp records this identity and exact span.", "Original467481/467483 establish connected-region admission;4676DD tests the pass index, not the per-pass step count. Cost writes46759x/467718/46792x own the separate7D3B70 scalar."], "reason": "MapWin owns route-preview traversal and cost publication. Original pass0 validates the whole route; pass1 charges and draws each edge. Connected land/sea uses path traversal and air/disconnected routes use the direct fallback."}
void MapWin::dest_line(int x1, int y1, int x2, int y2, int proto_id,
                      int faction, int triad, int repeat,
                      int pattern_on, int pattern_off, int cover) {
    int fallback = 0;
    if (triad == 0) {
        // Original467481/483: equal regions RETAIN flag0 (path mode).
        if (map_loc(x1, y1)->region != map_loc(x2, y2)->region) {
            fallback = 1;
        }
    } else if (triad == 1) {
        const int base1 = base_at(x1, y1);
        const int base2 = base_at(x2, y2);
        if (base1 >= 0) {
            if (base2 >= 0) {
                if (!port_to_port(base1, base2)) {
                    fallback = 1;
                }
            } else if (!base_on_sea(base1, map_loc(x2, y2)->region)) {
                fallback = 1;
            }
        } else if (base2 >= 0) {
            if (!base_on_sea(base2, map_loc(x1, y1)->region)) {
                fallback = 1;
            }
        } else if (map_loc(x1, y1)->region != map_loc(x2, y2)->region) {
            fallback = 1;
        }
    } else if (triad == 2) {
        fallback = 1;
    }

    // Pass0 validates the whole route; pass1 charges and draws every edge.
    for (int pass = 0; !fallback && pass < 2; ++pass) {
        Win::update_cursor(0, 1);
        int x = x1;
        int y = y1;
        int steps = 0;
        int last_direction = -1;
        MapDestinationCost = 0;
        for (;;) {
            Win::update_cursor(0, 1);
            int flags = 0x80;
            if (!repeat) {
                flags = 0xC0;
            }
            if (Weapon[VehPrototypes[proto_id].weapon_id].offense_rating == 0 &&
                !has_project(SP_XENOEMPATYH_DOME, faction)) {
                flags |= 0x10;
            }
            int direction;
            if ((mapwin_route_distance(x, y, x2, y2) & ~1) <= 2) {
                direction = compass_move(x, y, x2, y2);
            } else {
                direction = Paths.find(x, y, x2, y2, proto_id, faction, flags,
                                       last_direction);
                if (direction < 0) {
                    fallback = 1;
                    break;
                }
            }
            last_direction = direction;
            const int prev_x = x;
            const int prev_y = y;
            x = wrap_map_x(x + VehMoveDeltaX[direction]);
            y += VehMoveDeltaY[direction];
            if (pass != 0) {
                if (proto_id >= 0) {
                    MapDestinationCost += hex_cost(
                        proto_id, faction, prev_x, prev_y, x, y,
                        speed_proto(proto_id) == Rules.move_rate_roads);
                }
                if (tile_in_view(prev_x, prev_y, 0) ||
                    tile_in_view(x, y, 0)) {
                    direct_dest_line(prev_x, prev_y, x, y, triad, pattern_on,
                                     pattern_off, cover);
                }
            }
            // Arrival bypasses fog rejection and the safety step increment.
            if (x == x2 && y == y2) {
                break;
            }
            if ((PlayersData[faction].flags & 0x200) == 0 &&
                (map_loc(x, y)->visibility & (1 << faction)) == 0 &&
                (GameDataStateStorage.fields_.game_state_ & 0x80) == 0 &&
                (GameDataStateStorage.fields_.game_rules_ & 0x100) == 0) {
                fallback = 1;
            }
            if (++steps > MapLongitudeBounds * 2) {
                fallback = 1;
                break;
            }
            if (fallback) {
                break;
            }
        }
    }

    if (fallback) {
        MapDestinationCost = (mapwin_route_distance(x1, y1, x2, y2) >> 1) *
                             Rules.move_rate_roads;
        direct_dest_line(x1, y1, x2, y2, triad, pattern_on, pattern_off, cover);
    }
}

// The custom title strip returns HTCLIENT; points outside it use Win's normal
// non-client hit test through the genuine virtual GraphicWin/Win base.
// ORIGINAL: 0x0046F660 ?on_nc_hittest@MapWin@@QAEXHH@Z 0x0046F660-0x0046F6F9 BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["git:5605e9af:src/unrecovered/0046f660.cpp; retained identity, exact span, and return-register evidence.", "src/mapwin.h:MapWin::on_nc_hittest and src/win.h:Win::on_nc_hittest/client_rect_ establish the owner, inherited hit-test contract, and named client rectangle fields.", "Pinned MapWin and PlanWin constructor-installed Win views preserve the original on_nc_hittest receiver adjustments through their existing typed class callbacks."], "reason": "Home the original map-window non-client hit test in its typed owner, returning the client hit code for the custom title strip and delegating other points to the genuine Win base."}
// symbol    ?on_nc_hittest@MapWin@@UAEHHH@Z
// TRIED (retired seed git:5605e9af:src/unrecovered/0046f660.cpp): the seed's int return was contradicted by its standalone scaffold's void declaration (C2556/C2371); keeping void dropped the mov eax,1 custom-hit result. Its remaining MISMATCH #6 ('mov' vs 'push') concerns instruction scheduling around the in_box/RECT stores.
int MapWin::on_nc_hittest(int x, int y) {
    RECT title_strip = {0, 0xe, 0x50, 0x1f};
    int diff = client_width();
    diff -= 0x5b;
    title_strip.left = diff;
    title_strip.right = diff + 0x50;
    if (in_box(x, y, &title_strip)) {
        return 1;
    }
    return Win::on_nc_hittest(x, y);
}

// ORIGINAL: 0x0046F000 ?on_mouse_move@MapWin@@QAEXHH@Z 0x0046F000-0x0046F651 BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Original46F000..46F651; retired seed git:5605e9af:src/unrecovered/0046f000.cpp records this identity and exact span.", "Original517DD3..517E66 permits repeat mode with waypoint count3; endpoint x[5]/y[5] physically alias y[0]/hoverX. Original46F2EF..46F30A indexes both five-entry arrays directly, so the C++ does too.", "Original46F0E1/46F118 skip directly to CoverWindow update;46F3A2..46F3B0 retains the base-path endpoint quirk;46F5DD tests the shared string address."], "reason": "The original MapWin/PlanWin/Console Win-branch slot17 entries4218B0/48BFA0/51DE70 dispatch this two-coordinate notification. Genuine virtual inheritance owns the receiver adjustment; it is distinct from the four-argument Win mouse router."}
// TRIED (retired seed git:5605e9af:src/unrecovered/0046f000.cpp): 'this' treated as a secondary-base receiver (MapWin front recovered via self - 0x21a6c, verified against field_1EF4C_/field_1EF50_ in the existing MapWin scaffold layout), with the per-unit waypoint loop and vbtable-adjusted set_cursor thunk transcribed mechanically field-offset-by-field-offset against raw disassembly. It compiles and reaches instruction #3 before diverging (prologue register-save order); not chased further given the function's size and fixed-point waypoint bookkeeping in the middle third.
// symbol    ?on_mouse_move@MapWin@@UAEXHH@Z
void MapWin::on_mouse_move(int pixel_x, int pixel_y) {
    if (MapMouseFeedbackBusy != 0 || FactionUpkeepActive != 0 ||
        ConsoleControlTurnActive != 0 || MapInputEnabled == 0 ||
        map_view_index_ != 0) {
        return;
    }

    int tile_x;
    int tile_y;
    if (pixel_to_tile(pixel_x, pixel_y, &tile_x, &tile_y) != 0 ||
        tile_y < 0 || tile_y >= MapLatitudeBounds ||
        tile_x < 0 || tile_x >= MapLongitudeBounds) {
        return;
    }
    if (editor_drag_ != 0) {
        editor(tile_x, tile_y, editor_drag_ == 2);
        return;
    }

    if (ConsoleGlobal.selecting(tile_x, tile_y) != 0) {

        // 46F0E1 and46F118 skip the text builder and reach the shared
        // soft_update at46F601.
        if (goto_targeting_ != 0) {
            MapMouseFeedbackBusy = 1;
            do_all_non_input();
            MapMouseFeedbackBusy = 0;
            if (feedback_hover_x_ != static_cast<uint32_t>(tile_x) ||
                feedback_hover_y_ != tile_y) {

                ConsoleGlobal.cover_window_.fill(9);
                feedback_hover_x_ = static_cast<uint32_t>(tile_x);
                feedback_hover_y_ = tile_y;

                if (ConsoleGlobal.selected_vehicle_ >= 0) {
                    const int vehicle = ConsoleGlobal.selected_vehicle_;
                    feedback_proto_ = Vehs[vehicle].proto_id;
                    feedback_repeat_ = ConsoleGlobal.cursor_mode_ == 8;
                    if (feedback_repeat_ != 0) {
                        Vehs[vehicle].waypoint_x[Vehs[vehicle].waypoint_count] =
                            static_cast<int16_t>(tile_x);
                        Vehs[vehicle].waypoint_y[Vehs[vehicle].waypoint_count] =
                            static_cast<int16_t>(tile_y);
                    } else if (ConsoleGlobal.cursor_mode_ == 1) {
                        if ((Vehs[vehicle].state & 0x02000000U) != 0) {
                            Vehs[vehicle].waypoint_x[Vehs[vehicle].waypoint_count] =
                                static_cast<int16_t>(tile_x);
                            Vehs[vehicle].waypoint_y[Vehs[vehicle].waypoint_count] =
                                static_cast<int16_t>(tile_y);
                        } else {
                            Vehs[vehicle].waypoint_x[0] = static_cast<int16_t>(tile_x);
                            Vehs[vehicle].waypoint_y[0] = static_cast<int16_t>(tile_y);
                            Vehs[vehicle].waypoint_count = 0;
                        }
                    }
                    feedback_triad_ = Chassis[VehPrototypes[Vehs[vehicle].proto_id].chassis_id].triad;

                    // The original reloads both count and repeat each iteration, then
                    // pumps before reading the next segment's coordinates/count again.
                    for (int segment = 0;
                         segment < Vehs[vehicle].waypoint_count + 1 +
                                       (feedback_repeat_ != 0 && Vehs[vehicle].waypoint_count != 0);
                         ++segment) {
                        Win::update_cursor(0, 1);
                        const int start_x = segment != 0 ? Vehs[vehicle].waypoint_x[segment - 1]
                                                         : Vehs[vehicle].x;
                        const int start_y = segment != 0 ? Vehs[vehicle].waypoint_y[segment - 1]
                                                         : Vehs[vehicle].y;
                        const int next = (segment + 1) % (Vehs[vehicle].waypoint_count + 2);
                        const int end_x = next != 0 ? Vehs[vehicle].waypoint_x[next - 1]
                                                    : Vehs[vehicle].x;
                        const int end_y = next != 0 ? Vehs[vehicle].waypoint_y[next - 1]
                                                    : Vehs[vehicle].y;
                        // The UI cycles count 0..3 even in repeat mode (517E0A..517E66),
                        // so segment + 1 can reach 5: the original indexes straight
                        // past both five-entry arrays, x[5] landing on y[0] and y[5]
                        // on feedback_hover_x_.
                        feedback_x_[segment] = start_x;
                        feedback_y_[segment] = start_y;
                        feedback_x_[segment + 1] = end_x;
                        feedback_y_[segment + 1] = end_y;
                        feedback_segment_count_ = segment + 1;
                        dest_line(start_x, start_y, end_x, end_y,
                                  feedback_proto_, ConsoleGlobal.faction_id_,
                                  feedback_triad_, feedback_repeat_, 3, 5, 1);
                    }
                } else {
                    Win::update_cursor(0, 1);
                    feedback_proto_ = 10;
                    feedback_x_[0] = Bases[picked_base_id_].x;
                    feedback_y_[0] = Bases[picked_base_id_].y;
                    // Original46F3A2 loads tile_y;46F3B0 writes the NEXT X slot.
                    // No store initializes y[1] on this branch. Preserve this quirk.
                    feedback_x_[1] = tile_y;
                    feedback_triad_ = 2;
                    feedback_repeat_ = 0;
                    feedback_segment_count_ = 1;
                    dest_line(feedback_x_[0], feedback_y_[0],
                              feedback_x_[1], feedback_y_[1],
                              feedback_proto_, ConsoleGlobal.faction_id_,
                              feedback_triad_, feedback_repeat_, 3, 5, 1);
                }

                StringTemp[0] = '\0';
                // One strcat per arm: the image pops this strcat's arguments
                // on their own (add esp, 8) before the next call, which only
                // happens when the call ends an arm; the arms then cross-jump.
                if (ConsoleGlobal.cursor_mode_ == 8) {
                    strcat(StringTemp, label_get(410));
                } else if (group_move_ != 0) {
                    strcat(StringTemp, label_get(433));
                } else {
                    strcat(StringTemp, label_get(411));
                }
                space();
                say_loc(StringTemp, tile_x, tile_y, 0, 2, 0);
                say_colon();
                strcat(StringTemp, label_get(412));
                strcat(StringTemp, " = ");
                char number[80];
                _itoa(MapDestinationCost / Rules.move_rate_roads, number, 10);
                strcat(StringTemp, number);
                if (MapDestinationCost % Rules.move_rate_roads != 0) {
                    space();
                    _itoa(MapDestinationCost % Rules.move_rate_roads, number, 10);
                    strcat(StringTemp, number);
                    strcat(StringTemp, "/");
                    _itoa(Rules.move_rate_roads, number, 10);
                    strcat(StringTemp, number);
                }

                ConsoleGlobal.cover_window_.set_text_color(0x9f, 0x41, 1, 1);
                ConsoleGlobal.cover_window_.set_font(find_font(12, 1), 0, 0, 0);
                const int width = ConsoleGlobal.dib_.bmiHeader.biWidth;
                // The Mac writes the text x back into pixel_x (and keeps a
                // separate y), which is the image's register plan.
                pixel_x -=
                    ConsoleGlobal.cover_window_.text_width(StringTemp) * pixel_x / width;
                const int text_y = ConsoleGlobal.tile_pixel_height_ + pixel_y;
                // 46F5DD tests StringTemp's ADDRESS, not its first character.
                if (StringTemp) {
                    ConsoleGlobal.cover_window_.write_l(StringTemp, pixel_x, text_y,
                                                        static_cast<int>(strlen(StringTemp)));
                }
            }
        }
        ConsoleGlobal.cover_window_.soft_update();
    } else {
        reset_cursor();
    }
}

// Original4216F0..42180C: genuine MapWin thiscall, not the seed's stdcall.
// Proposed name; the original has no surviving decorated method identity.
// ORIGINAL: 0x004216F0 sub_4216f0 0x004216F0-0x0042180C BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Original4216F0..42180C; retired seed git:5605e9af:src/unrecovered/004216f0.cpp records this identity and exact span; gen_radius469190 calls this method for overlay admission."], "reason": "The original uses a MapWin receiver and three stack arguments, testing its viewport and optional altitude margin. The seed stdcall declaration loses the genuine receiver; tile_in_view is a behavior-based provisional name."}
// TRIED (retired seed git:5605e9af:src/unrecovered/004216f0.cpp): the synthetic Obj4216F0 __thiscall receiver was rejected because disassembly reads [ecx+0x1ddaN] without loading ecx from the stack; this is the this-not-a-parameter signal, so IDA's guessed __stdcall(int,int,int) was wrong (a proposal, not a catalogue fact; no mangled name survives). The seed landed at 0.74 similarity: its tile-pointer expression collapsed arithmetic that the original keeps as an explicit zeroed accumulator beside imul, a register-allocation difference that plain restatement did not move.
// symbol    ?tile_in_view@MapWin@@QAEHHHH@Z
// body      src/basewin.h


// Next vehicle in a stack, -1 past the end (the image re-tests the id).
static inline int mapwin_next_in_stack(int vehicle) {
    if (vehicle < 0) return -1;
    return Vehs[vehicle].next_veh_id_stack;
}

// Superseded seed deleted; seed paths below are historical Git provenance.
// ORIGINAL: 0x00466CA0 ?draw_vehicles@MapWin@@QAEXHHHHH@Z 0x00466CA0-0x0046718F FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["src/recovered/units/00466ca0.cpp", "Pinned original image review controls route precedence, cursor sprite dispatch, signed zoom, actual API imports and original member/data dependencies. Bounded compile and host controls do not establish game acceptance."], "reason": "Recover the genuine MapWin/Console owner operation using typed members, actual shared storage, virtual base APIs and full original branch evidence; keep seed and historical obligations."}
void MapWin::draw_vehicles(int tile_x, int tile_y, int pixel_x, int pixel_y,
                           int faction_id) {
    int draw_state = 2;
    // Function scope, not the cursor block: the image packs the spilled
    // vehicle y into draw_state's slot and gives these their own slots below.
    int mouse_x;
    int mouse_y;
    int cursor_tile_x;
    int cursor_tile_y;
    if (MapBaseDisplayOverride == 0 && ControlTurnPhase == 0 &&
        (GameDataStateStorage.fields_.game_rules_ & 0x80) == 0) {
        return;
    }
    const uint32_t window_flags = view_flags_;
    if ((window_flags & 0x01000000U) != 0 ||
        (window_flags & 0x802000C0U) == 0 ||
        (window_flags & 0x00001000U) != 0) {
        return;
    }

    if ((window_flags & 0x80000000U) == 0 ||
        (window_flags & 0x80U) != 0) {
        if ((GameDataStateStorage.fields_.game_state_ & STATE_OMNISCIENT_VIEW) != 0 ||
            (PlayersData[faction_id].flags & 0x200U) != 0 ||
            (map_loc(tile_x, tile_y)->visibility & (1U << faction_id)) != 0) {
            draw_bases(tile_x, tile_y, pixel_x, pixel_y, faction_id);
        }
    }
    if ((view_flags_ & 0x80000000U) != 0) return;

    int target = -1;
    if (VehDrawSuppressedVehicle != -1 &&
        Vehs[VehDrawSuppressedVehicle].x == tile_x &&
        Vehs[VehDrawSuppressedVehicle].y == tile_y) {
        target = VehDrawSuppressedVehicle;
        draw_state = 3;
        goto draw_target;
    }
    if (BattleDrawAttacker >= 0 &&
        tile_x == Vehs[BattleDrawAttacker].x &&
        tile_y == Vehs[BattleDrawAttacker].y) {
        target = BattleDrawAttacker;
        if (VehPrototypes[Vehs[target].proto_id].chassis_id == 8) {
            target = mapwin_next_in_stack(target);
            if (target < 0) return;
        }
        goto draw_target;
    }
    if (BattleDrawDefender >= 0 &&
        tile_x == Vehs[BattleDrawDefender].x &&
        tile_y == Vehs[BattleDrawDefender].y) {
        target = BattleDrawDefender;
        goto draw_target;
    }

    if ((GameDataStateStorage.fields_.game_state_ & STATE_OMNISCIENT_VIEW) == 0 &&
        (PlayersData[faction_id].flags & 0x200U) == 0 &&
        (map_loc(tile_x, tile_y)->visibility & (1U << faction_id)) == 0) {
        return;
    }
    draw_state = 3;
    if (tile_x == Vehs[ConsoleGlobal.selected_vehicle_].x &&
        tile_y == Vehs[ConsoleGlobal.selected_vehicle_].y &&
        (GameDataStateStorage.fields_.lock_masks_.human_mask_ & (1U << Vehs[ConsoleGlobal.selected_vehicle_].faction_id)) != 0 &&
        veh_selectable(ConsoleGlobal.selected_vehicle_) != 0 &&
        (Vehs[ConsoleGlobal.selected_vehicle_].state & 0x4200U) == 0) {
        target = ConsoleGlobal.selected_vehicle_;
        if (ConsoleGlobal.cursor_active_ != 0 &&
            ConsoleGlobal.cursor_blink_phase_ != 0 &&
            ConsoleGlobal.field_23BE4_ != 0 &&
            Vehs[target].order == 0 && ConsoleGlobal.survey_mode_ == 0 &&
            (IsMultiplayerNet == 0 || ConsoleControlTurnActive == 0)) {
            if ((GameDataStateStorage.fields_.game_more_preferences_ & 0x200U) != 0) return;
            get_mouse_pos(&mouse_x, &mouse_y);
            pixel_to_tile(mouse_x, mouse_y, &cursor_tile_x, &cursor_tile_y);
            if ((mapwin_route_distance(cursor_tile_x, cursor_tile_y,
                                       Vehs[ConsoleGlobal.selected_vehicle_].x,
                                       Vehs[ConsoleGlobal.selected_vehicle_].y) & ~1) <= 2) {
                return;
            }
            draw_state = 0x403;
        }
    } else {
        target = ConsoleGlobal.selected_vehicle_;
        if ((view_flags_ & 0x00200040U) == 0) return;
        target = veh_at(tile_x, tile_y);
    }

    if ((view_flags_ & 0x00200000U) != 0) {
        for (target = veh_at(tile_x, tile_y); target >= 0;
             target = Vehs[target].next_veh_id_stack) {
            if (Vehs[target].home_base_id == TutWinBaseWindow.focused_base_id()) break;
        }
    }
    if (target < 0) return;

    if ((GameDataStateStorage.fields_.game_state_ & STATE_OMNISCIENT_VIEW) == 0) {
        if (Vehs[target].faction_id != ConsoleGlobal.faction_id_ ||
            (Vehs[target].flags & 0x440U) == 0x440U) {
            if ((Vehs[target].visibility & (1U << ConsoleGlobal.faction_id_)) == 0)
                return;
        }
    }

    {
        if (base_who(tile_x, tile_y) >= 0) {
            if (ConsoleGlobal.cursor_active_ == 0 ||
                target != ConsoleGlobal.selected_vehicle_ ||
                veh_ready(target) == 0 || (Vehs[target].state & 0x4200U) != 0 ||
                ConsoleGlobal.field_23BE4_ == 0) {
                return;
            }
        }
    }

draw_target:
    veh_draw(static_cast<Buffer *>(this), target, pixel_x, pixel_y,
             zoom_offset_, draw_state, 1);
}

// Original468F90..469183: distinct from the five-argument tile renderer.
// ORIGINAL: 0x00468F90 ?draw_vehicles@MapWin@@QAEXHHHH@Z 0x00468F90-0x00469183 BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Original468F90..469183; retired seed git:5605e9af:src/recovered/units/00468f90.cpp records this identity and exact span; the original vehicle scan caps extension at10, unlike terrain and overlay scans."], "reason": "The four-argument MapWin overload scans a clipped radius and calls the distinct five-argument tile renderer. It preserves the capped upward extension, asymmetric rows and live viewport/center reads."}
void MapWin::draw_vehicles(int x, int y, int radius, int faction) {
    int span = radius * 2 + 2;
    RECT viewport = current_clip();
    int upper_tile_y = 32000;
    int ignored_x;
    pixel_to_tile(viewport.left, viewport.top, &ignored_x, &upper_tile_y);
    while (upper_tile_y < y - span && span < 10) {
        span += 2;
    }
    span += 2;
    const int extent = span;
    if (span < 0) {
        return;
    }
    for (int row = -extent; row <= extent + 1; ++row) {
        // Not a symmetric diamond: negative rows narrow by distance,
        // positive rows by parity.
        int half_width =
            extent - (row <= 0 ? ABS(row) : (row & 1));
        const int tile_y = y + row;
        if (radius == 0) {
            half_width += 2;
        }
        for (int column = -half_width; column <= half_width; column += 2) {
            const int tile_x = wrap_map_x(x + column);
            if (tile_y >= 0 && tile_y < MapLatitudeBounds && tile_x >= 0 &&
                tile_x < MapLongitudeBounds) {
                if (tile_in_view(tile_x, tile_y, 0)) {
                    int pixel_x;
                    int pixel_y;
                    tile_to_pixel(tile_x, tile_y, &pixel_x, &pixel_y);
                    draw_vehicles(tile_x, tile_y, pixel_x,
                                  pixel_y - tile_center_dy_, faction);
                }
            }
        }
    }
}

/*
Purpose: Render one map tile - terrain first, then vehicles and overlays.
         The tile coordinates enter as (x, y) and are transformed IN PLACE by
         tile_to_pixel through pointers to their own parameter homes, so the
         pre-call pair has to survive in registers (ebx/edi in the image) to
         reach gen_terrain_poly as arguments 7/8 while the post-call pair is
         read back from the same homes as arguments 9/10 - and to gate the
         vehicle/overlay tail, which the ORIGINAL pair does, not the pixel
         pair. The surface handed to gen_terrain_poly is the window's own
         Buffer base; converting `this` to it walks the vbtable to the
         GraphicWin virtual base and adds 0x444, and VC6 emits the null
         select around that walk itself (measured on a standalone probe:
         every spelling of the plain `Buffer *surface = this;` upcast
         produces the test/jne/xor-jmp/lea shape the image carries).
// ORIGINAL: 0x00468C20 ?gen_tile@MapWin@@QAEXHHHH@Z 0x00468C20-0x00468CC5 FILE BYTE_EXACT
// size      165 bytes
// prototype void (__thiscall ?gen_tile@MapWin@@QAEXHHHH@Z)(MapWin* this, int, int, int, int)
// callers   0   call targets   4
// kind      game
// flags     frame;hidden;sp_ready;purged_ok
// calls     0x00462F00 0x004632D0 0x00466CA0 0x004688E0
// Pixel outputs are separate locals and the flags word a local read
// after tile_to_pixel; that spelling gives the image schedule.
*/
void MapWin::gen_tile(int x, int y, int a3, int a4) {
    int pixel_x;
    int pixel_y;
    tile_to_pixel(x, y, &pixel_x, &pixel_y);
    const int flags = view_flags_;
    const int zoom = zoom_offset_;
    gen_terrain_poly(this, this, zoom, a3, -1, flags,
                     x, y, pixel_x, pixel_y);
    if (on_map(x, y) && a4 != 0) {
        draw_vehicles(x, y, pixel_x, pixel_y - tile_center_dy_, a3);
        gen_overlays(x, y);
    }
}

// WORKAROUND(inline): image 0x00469237..0x469288 and 0x4692C3..0x469314 expand
// gen_tile (0x00468C20) inline with a4 == 0 - the flags word loads before
// the receiver conversion and the folded `on_map(x, y) && 0` leaves only the
// out-of-line on_map call - but VC6 does not auto-inline the member here.
static inline void gen_tile_expanded(MapWin *window, int x, int y, int a3, int a4) {
    int pixel_x;
    int pixel_y;
    window->tile_to_pixel(x, y, &pixel_x, &pixel_y);
    const int flags = window->view_flags_;
    const int zoom = window->zoom_offset_;
    MapWin::gen_terrain_poly(window, window, zoom, a3, -1, flags,
                     x, y, pixel_x, pixel_y);
    // WORKAROUND(noinline): the image calls on_map (0x004712A0) out of line
    // inside this expansion (0x469283, 0x46930F); the original's /Ob2
    // budget refused the nested inline.
    // MEASURED 2026-11-19 (par-1): plain on_map expands at both gen_radius sites
    // (5 -> 227) and breaks gen_map; 16 dead probes in gen_radius refuse it only
    // after tile_in_view/wrap_map_x flip first. Kept.
    BOOL (__cdecl *const on_map_call)(int, int) = on_map;
    if (on_map_call(x, y) && a4 != 0) {
        window->draw_vehicles(x, y, pixel_x, pixel_y - window->tile_center_dy_, a3);
        window->gen_overlays(x, y);
    }
}

// WORKAROUND(inline): a dead chain that folds to no code but spends the /Ob2
// budget, so the last tile_in_view site stays a call (0x004696A6) as in the
// image. Measured exact at 44..54 links (2026-11-25: 44..56, kept at 44); the member-pointer call it replaces
// kept the call but added a vbtable receiver adjustment the image lacks.
static inline int gen_radius_budget_probe(int x) {
    if (x == 0) x = 1;
    if (x == 1) x = 4;
    if (x == 2) x = 7;
    if (x == 3) x = 10;
    if (x == 4) x = 13;
    if (x == 5) x = 16;
    if (x == 6) x = 19;
    if (x == 7) x = 22;
    if (x == 8) x = 25;
    if (x == 9) x = 28;
    if (x == 10) x = 31;
    if (x == 11) x = 34;
    if (x == 12) x = 37;
    if (x == 13) x = 40;
    if (x == 14) x = 43;
    if (x == 15) x = 46;
    if (x == 16) x = 49;
    if (x == 17) x = 52;
    if (x == 18) x = 55;
    if (x == 19) x = 58;
    if (x == 20) x = 61;
    if (x == 21) x = 64;
    if (x == 22) x = 67;
    if (x == 23) x = 70;
    if (x == 24) x = 73;
    if (x == 25) x = 76;
    if (x == 26) x = 79;
    if (x == 27) x = 82;
    if (x == 28) x = 85;
    if (x == 29) x = 88;
    if (x == 30) x = 91;
    if (x == 31) x = 94;
    if (x == 32) x = 97;
    if (x == 33) x = 100;
    if (x == 34) x = 103;
    if (x == 35) x = 106;
    if (x == 36) x = 109;
    if (x == 37) x = 112;
    if (x == 38) x = 115;
    if (x == 39) x = 118;
    if (x == 40) x = 121;
    if (x == 41) x = 124;
    if (x == 42) x = 127;
    if (x == 43) x = 130;
    return x;
}

// Original469190..469718, not the register/goto seed's rectangle arguments.
// ORIGINAL: 0x00469190 ?gen_radius@MapWin@@QAEXHHHHH@Z 0x00469190-0x00469718 BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Original469190..469718; retired seed git:5605e9af:src/recovered/units/00469190.cpp records this identity and exact span.", "Original469333..469355 converts left/top then right/top, not the transposed seed arguments;4691FB fills via the genuine GraphicWin receiver. Radius-zero scan widening does not apply to the overlay scan."], "reason": "MapWin owns clipped terrain, vehicle and overlay generation. The original scan is asymmetric; top-left and top-right clip conversions determine terrain extension, while overlays later recompute from the left conversion."}
void MapWin::gen_radius(int x, int y, int radius, int faction, int skip_terrain) {
    RECT clip;
    int row;
    if (compute_clip(x, y, radius, &clip) == 0) {
        return;
    }
    Buffer::set_clip(&clip);
    if (radius == 0 && skip_terrain == 0) {
        if ((view_flags_ & 0x10000000U) == 0) {
            GraphicWin::fill(&clip, 0x41);
        }
        {
            const int column_x = x - 1;
            const int tile_x = wrap_map_x(column_x);
            const int tile_y = y - 3;
            if (on_map(tile_x, tile_y)) {
                gen_tile_expanded(this, tile_x, tile_y, faction, 0);
            }
        }
        {
            const int column_x = x + 1;
            const int tile_x = wrap_map_x(column_x);
            const int tile_y = y - 3;
            if (on_map(tile_x, tile_y)) {
                gen_tile_expanded(this, tile_x, tile_y, faction, 0);
            }
        }
    }

    int span = radius * 2 + 2;
    int upper_left_y = 32000;
    int upper_right_y = 32000;
    int ignored_x;
    pixel_to_tile(clip.left, clip.top, &ignored_x, &upper_left_y);
    pixel_to_tile(clip.right, clip.top, &ignored_x, &upper_right_y);
    upper_left_y = upper_right_y < upper_left_y ? upper_right_y : upper_left_y;
    while (upper_left_y < y - span) {
        span += 2;
    }
    span += 2;
    if (skip_terrain == 0) {
        for (row = -span; row <= span + 1; ++row) {
            int half_width = span -
                (row <= 0 ? ABS(row) : (row & 1));
            if (radius == 0) {
                half_width += 2;
            }
            const int tile_y = y + row;
            for (int column = -half_width; column <= half_width; column += 2) {
                const int column_x = x + column;
                const int tile_x = wrap_map_x(column_x);
                if (on_map(tile_x, tile_y)) {
                    if (tile_in_view(tile_x, tile_y, 0)) {
                        int pixel_x;
                        int pixel_y;
                        tile_to_pixel(tile_x, tile_y, &pixel_x, &pixel_y);
                        gen_window_terrain(this, zoom_offset_, faction, -1,
                                           view_flags_, tile_x, tile_y,
                                           pixel_x, pixel_y);
                    }
                }
            }
        }
    }

    draw_vehicles(x, y, radius, faction);
    draw_base_names();
    if ((view_flags_ & 0x2000) != 0) {
        if (radius == 0) {
            {
                const int column_x = x - 1;
                const int tile_x = wrap_map_x(column_x);
                const int tile_y = y - 3;
                if (on_map(tile_x, tile_y)) {
                    gen_overlays(tile_x, tile_y);
                }
            }
            {
                const int column_x = x + 1;
                const int tile_x = wrap_map_x(column_x);
                const int tile_y = y - 3;
                if (on_map(tile_x, tile_y)) {
                    gen_overlays(tile_x, tile_y);
                }
            }
        }
        gen_radius_budget_probe(0);  // WORKAROUND(inline): see gen_radius_budget_probe
        span = radius * 2 + 2;
        upper_left_y = 32000;
        pixel_to_tile(clip.left, clip.top, &ignored_x, &upper_left_y);
        while (upper_left_y < y - span) {
            span += 2;
        }
        span += 2;
        for (row = -span; row <= span + 1; ++row) {
            const int half_width = span -
                (row <= 0 ? ABS(row) : (row & 1));
            const int tile_y = y + row;
            for (int column = -half_width; column <= half_width; column += 2) {
                const int column_x = x + column;
                const int tile_x = wrap_map_x(column_x);
                // The image calls tile_in_view out of line here (0x4696A6): the
                // original's /Ob2 budget was spent by now (see the probe above).
                if (on_map(tile_x, tile_y) && tile_in_view(tile_x, tile_y, 0)) {
                    gen_overlays(tile_x, tile_y);
                }
            }
        }
    }
    if ((view_flags_ & 0x20000) != 0) {
        draw_legend();
    }
    Buffer::restore_clip();
}

// Original46A2A0..46A496. This consumes the SAME copied vertices produced
// by gen_terrain_poly, never a detached radius-local copy or address alias.
// ORIGINAL: 0x0046A2A0 ?draw_radius@MapWin@@QAEXHHHH@Z 0x0046A2A0-0x0046A496 BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Original46A2A0..46A496; retired seed git:5605e9af:src/recovered/units/0046a2a0.cpp records this identity and exact span.", "Original46A437 passes shared7D3BE8 vertices to the selected genuine radius Texture; signed zoom selects the texture. Console state is observed after generation and soft_update precedes optional do_all_draws."], "reason": "This unadjusted MapWin receiver owns radius generation, the live console cursor-overlay decision and the bounded update. It consumes the same four copied vertices as the terrain producer and scroll controller."}
void MapWin::draw_radius(int x, int y, int radius, int draw_type) {
    const int faction = (GameDataStateStorage.fields_.game_state_ & 0x80) != 0 ? -1 : ConsoleGlobal.faction_id_;
    gen_radius(x, y, radius, faction, draw_type < 0);

    if (ConsoleGlobal.cursor_active_ == 0) {
        const int network = IsMultiplayerNet;
        if ((network == 0 || ConsoleControlTurnActive == 0) && draw_type >= 0 &&
            (ConsoleGlobal.cursor_blink_phase_ != 0 || ConsoleGlobal.survey_mode_ != 0) &&
            (ConsoleGlobal.field_23BE4_ != 0 || (network != 0 && (GameDataStateStorage.fields_.game_state_ & 2) != 0)) &&
            (map_view_index_ == 0 || (view_flags_ & 0x80000000U) != 0)) {
            const int cursor_y =
                ConsoleGlobal.cursor_history_y_[ConsoleGlobal.cursor_history_index_];
            int cursor_x =
                ConsoleGlobal.cursor_history_x_[ConsoleGlobal.cursor_history_index_];
            if (tile_in_view(cursor_x, cursor_y, 0)) {
                if (zoom_offset_ <= -8) {
                    g_RADIUS2_TEXTURE.draw_trans(this, MapCornerCopy, 0);
                } else {
                    g_RADIUS1_TEXTURE.draw_trans(this, MapCornerCopy, 0);
                }
            }
        }
    }
    if (draw_type != 0) {
        RECT clip;
        if (compute_clip(x, y, radius, &clip) != 0) {
            if (draw_type < 2) {
                GraphicWin::soft_update(&clip);
            } else {
                GraphicWin::soft_update(&clip);
                do_all_draws();
            }
        }
    }
}

// The three-argument overload is the original radius-1 convenience call.
// ORIGINAL: 0x0046A530 ?draw_radius@MapWin@@QAEXHHH@Z 0x0046A530-0x0046A54A BYTE_EXACT
void MapWin::draw_radius(int x, int y, int draw_type) {
    draw_radius(x, y, 1, draw_type);
}

/*
Purpose: Repaint every live MapWin slot - the FREE draw_map, not the method
         above. Mirrors draw_tile/draw_tiles in mapwin.h: slot 0 is exempt
         from the activity gate, every other slot only draws when its
         view_active_ dword is non-zero.
// ORIGINAL: 0x0046B190 ?draw_map@@YAXH@Z 0x0046B190-0x0046B1CA BYTE_EXACT
// size      58 bytes
// prototype void (__cdecl ?draw_map@@YAXH@Z)(int)
// callers   68   call targets   1
// kind      game
// flags     frame;hidden;sp_ready;purged_ok
// calls     0x0046A550
Return Value: n/a
Status: Complete
*/
void __cdecl draw_map(int draw_type) {
    // Reload each slot after earlier callbacks; the primary slot bypasses
    // the activity gate. The image walks the same eight-pointer storage.
    for (int slot = 0; slot < static_cast<int>(MapWinTableSlots); ++slot) {
        MapWin *const window = MapWinTable[slot];
        if (window != nullptr) {
            if (slot == 0 ||
                window->view_active_ != 0) {
                window->draw_map(draw_type);
            }
        }
    }
}

/*
Purpose: Repaint the radius around a tile on every live MapWin slot. Like
         the free draw_map above, call the genuine MapWin method directly;
         the original call site is a direct rel32 to 0x46A2A0.
// ORIGINAL: 0x0046AEF0 ?draw_radius@@YAXHHHH@Z 0x0046AEF0-0x0046AF38 BYTE_EXACT
// size      72 bytes
// prototype void (__cdecl ?draw_radius@@YAXHHHH@Z)(int, int, int, int)
// callers   2   call targets   1
// kind      game
// flags     hidden;sp_ready;purged_ok
// calls     0x0046A2A0
Return Value: n/a
Status: Complete
*/
void __cdecl draw_radius(int x_coord, int y_coord, int a3, int draw_type) {
    for (int slot = 0; slot < static_cast<int>(MapWinTableSlots); ++slot) {
        MapWin *const window = MapWinTable[slot];
        if (window != nullptr) {
            if (slot == 0 ||
                window->view_active_ != 0) {
                window->draw_radius(x_coord, y_coord, a3, draw_type);
            }
        }
    }
}

// The first extra receiver is WorldClimateWorldWin's complete embedded MapWin:
// original WorldWin storage 0x008E9F60 + constructor/destructor member offset
// 0x152C = 0x008EB48C. The next is TutWinBaseWindow's MapWin member:
// original BaseWin storage 0x006A7628 + member offset 0x1E674 = 0x006C5C9C.
// Both are genuine declared members with compiler-owned lifetimes.

/*
Purpose: Fix up terrain on every live MapWin slot, then the embedded world
         map, tutorial BaseWin map and shared farm display, in that order.
// ORIGINAL: 0x00471240 ?mapwin_terrain_fixup@@YAXXZ 0x00471240-0x00471293 BYTE_EXACT
// size      83 bytes
// prototype void (__cdecl ?mapwin_terrain_fixup@@YAXXZ)()
// callers   1   call targets   1
// kind      game
// flags     hidden;sp_ready;purged_ok
// calls     0x004711A0
Return Value: n/a
Status: Complete
*/
void __cdecl mapwin_terrain_fixup() {
    for (unsigned int slot = 0; slot < MapWinTableSlots; ++slot) {
        // BUG IN THE ORIGINAL: unlike draw_tile/draw_tiles/draw_radius, this
        // reads the active field at +0x1DD74 for every non-zero slot
        // WITHOUT first checking that the slot itself is non-null - only
        // slot 0 skips the read. An unpopulated
        // later slot would dereference a null MapWin*. Reproduced as-is.
        if (slot == 0 || MapWinTable[slot]->view_active_ != 0) {
            terrain_fixup(MapWinTable[slot]);
        }
    }
    terrain_fixup(&WorldClimateWorldWin.mapWin_);
    terrain_fixup(&TutWinBaseWindow.mapWin_);
    terrain_fixup(&FarmMapWindow);
}

// THE SLOT INDEX go_reset (time.cpp) works against, defined here beside the
// table it indexes. The image seeds the dword at 0x0068A5CC with 0xffffffff -
// no window selected - so the initialiser folds straight into .data and pays
// no dynamic initialiser.
// Console::on_key_click loads the entire slot into EDI at 0x517BF4.
// RECOVERY_OBJECT: v2 0x0068A5CC 0x0068A5D0 ?MapWinSelectedSlot@@3HA 0x00517BF4
int MapWinSelectedSlot = -1;

/*
// ORIGINAL: 0x0046EB90 ?on_lose_mouse_capture@MapWin@@QAEXXZ 0x0046EB90-0x0046EB95 BYTE_EXACT
// symbol    ?on_lose_mouse_capture@MapWin@@UAEXXZ
// size      5 bytes
// prototype void (__thiscall ?on_lose_mouse_capture@MapWin@@QAEXXZ)(MapWin* this)
// callers   0   call targets   0
// kind      thunk
// flags     thunk;sp_ready;purged_ok
// calls     (none)
Return Value: n/a
Status: Complete
*/
// Losing the pointer cancels the go mode wholesale: the whole body is one
// tail `jmp go_reset` (E9 at 0x0046EB90), which a void function whose only
// statement is the void call compiles to under /O2 - the same sibcall merge
// game_close (game.cpp) documents.
void MapWin::on_lose_mouse_capture() {
    go_reset();
}

// ====================
// MapLongitude in map.h/map.cpp owns the map tile row stride (original
// 0x0068FAF0). Cast it to int at each legacy index use to retain the
// signed dword arithmetic of the original loads.

// 0x00939E5C - the main interface's own copy of the screen width, taken when
// the main window is sized: the setter at 0x0051D760 does
// `*this_screen_width_ = WinScreenWidth; this_dword_ = WinScreenWidth;` in
// that order, and `*g_00939EF0 = *this` copies it back out. Every reader
// tests it against 1000 to pick between the two fixed layouts - 550x300
// below, 704x384 at and above (0x00589760), 200x180 / 250x212 in
// InfoWin::UNK4 - which is 0.6875 of 800 and of 1024 alike, so the threshold
// is "is the desktop the wide one". config_popups now publishes the genuine
// IfaceScreenWidth storage declared in game.h.

// THE POINT-LIGHT TABLES. Three parallel signed-byte tables, one per tile
// flag, each indexed by the byte `AltDirectionTable` picks for the tile's
// code and the corner being lit - exactly the indexing the AltBonus* family
// below gets, so they are the same shape of table in the same family:
//
//     mov cl, byte ptr [eax + edx + 0x685684]   ; AltDirectionTable[code*5 + corner]
//     movsx edx, byte ptr [ecx + 0x685a24]      ; -> one of the three here
//
// `get_point_light` (0x00470790) picks between them on three low bits of the
// tile's `bit2` dword - 0x1, 0x2 and 0x200 - and nothing else in the tree
// names what those flags mean, so the names carry the selecting bit rather
// than a guessed terrain class. 0x00685A24 and 0x00685B60 are in the file
// image's .data and their bytes read as small signed deltas; AltLightBit2 is
// the accessed member of the chosen landmark storage window below; the
// third, 0x007F6750, is past the bytes the file carries and is zero until
// something fills it.
// The 49 declared direction rows select bytes0..112; original allocation
// bounds remain unproved for these selected reads.
// Initializers are pinned ignored derivatives, not runtime image aliases.
// RECOVERY_OBJECT: v1 0x00685A24 _AltLightBit1
static const signed char AltLightBit1[113] = {
#include "terrain_point_light_bit1.inc"
};
// Keep loader-zero storage mutable: absence of observed direct writers is
// not proof that computed or indirect writes never occur.
// Extent: compiled sizeof 0x71; next mapped object 0x007F67C4, gap unreferenced.
// RECOVERY_OBJECT: v2 0x007F6750 0x007F67C1 _AltLightBit200 0x00470818
static signed char AltLightBit200[113];

// Four mutable ocean-shade quads, shared across terrain calls. The renderer
// publishes each cell before passing these same slices to Texture painters,
// which may clamp the cells in place. Original storage is 7F6644..7F6684.
// RECOVERY_OBJECT: v2 0x007F6644 0x007F6684 _OceanCornerShades 0x004632D0
static int OceanCornerShades[16];

// The initializer at 0x00470420 writes four consecutive 7x7 corner-light
// tables (0x007F6688..0x007F674C). get_brighting indexes run k as
// [k*49 + v*7 + w - 8] for altitude-detail nibbles v, w, unchecked, so a zero
// nibble reads in front of the run (for run 0, the ocean-shade tail and the
// alignment gap before this table) and nibbles above 7 read past it.
// RECOVERY_OBJECT: v2 0x007F6688 0x007F674C ?MapLightingTable@@3PACA 0x00470420
signed char MapLightingTable[4 * 49];

// 0x00685684 and the five tables behind it - THE ALTITUDE BONUS LOOKUP
// `get_alt` walks. 0x00685684 is the direction table (five bytes a direction,
// the first naming it and the four after it the neighbours it fans out to);
// the other five are the per-terrain bonus rows that direction's byte is
// indexed into. map.cpp owns the direction and bonus storage; the bonus
// objects retain start-only bindings where original allocation bounds are unknown.
// CornerOffsetX/Y in map.cpp own the coordinate tables at 0x00685EA0 / 0x00685EE0;
// each corner row supplies four signed neighbor offsets to the same walk.
// The pinned image initializes both signed zoom-override words to -1.
// FontQueue::get_zoom at 0x005592D0 uses the first only when positive;
// otherwise it derives the scale from its explicit zoom argument.
// RECOVERY_OBJECT: v2 0x00691E6C 0x00691E70 ?MapWinCaptionScale@@3HA 0x005592D0
int MapWinCaptionScale = -1;
// RECOVERY_OBJECT: v2 0x00691E70 0x00691E74 ?MapWinCaptionDivisor@@3HA 0x005592D0
int MapWinCaptionDivisor = -1;

// GetAsyncKeyState is intentionally snapshotted once in MapWin's input path;
// keep that load site and reuse timing. GetKeyState is sampled only once at
// its original call point and uses the SDK's SHORT return type.

// ====================
// STORAGE gen_terrain_poly READS. Bounded source-owned tables below carry
// object mappings; the remaining address aliases still need their storage
// and producer closure. The terrain-band receivers themselves are the
// declared objects in texture.h / sprite.h.

// The shared raster light limits are owned by Texture (texture.h).
// Land rendering temporarily selects -4/+4 and restores -256/+256.

// Neighbour-mask texture and rotation pairs for moisture, jungle and fungus.
// 463623..463629 zero the masks; 463BCA/463BD2 and 463D82..463DE5
// only set bits 0..7. The six byte readers at 463EEB/463F64,
// 464EB6/464EEB and 46506C/4650C0 therefore bound this table to
// [685484,685684): 256 pairs, texture rows 0..14 and rotations 0..3.
// No direct writer or escaped pointer occurs in the pinned image references.
// Keep the original exceptional pairs for masks CA and DA ({11,2});
// geometric diagonal normalization would change them to {5,1}.
// RECOVERY_OBJECT: v2 0x00685484 0x00685684 _LandMoistureTable 0x004632D0
static const unsigned char LandMoistureTable[256][2] = {
    // Masks 00..0F.
    {0, 0}, {0, 0}, {1, 0}, {1, 0}, {0, 0}, {0, 0}, {1, 0}, {1, 0},
    {1, 3}, {1, 3}, {2, 0}, {2, 0}, {1, 3}, {1, 3}, {3, 0}, {3, 0},
    // Masks 10..1F.
    {0, 0}, {0, 0}, {1, 0}, {1, 0}, {0, 0}, {0, 0}, {1, 0}, {1, 0},
    {1, 3}, {1, 3}, {2, 0}, {2, 0}, {1, 3}, {1, 3}, {3, 0}, {3, 0},
    // Masks 20..2F.
    {1, 2}, {1, 2}, {4, 0}, {4, 0}, {1, 2}, {1, 2}, {4, 0}, {4, 0},
    {2, 3}, {2, 3}, {5, 0}, {5, 0}, {2, 3}, {2, 3}, {6, 0}, {6, 0},
    // Masks 30..3F.
    {1, 2}, {1, 2}, {4, 0}, {4, 0}, {1, 2}, {1, 2}, {4, 0}, {4, 0},
    {3, 3}, {3, 3}, {7, 0}, {7, 0}, {3, 3}, {3, 3}, {8, 0}, {8, 0},
    // Masks 40..4F.
    {0, 0}, {0, 0}, {1, 0}, {1, 0}, {0, 0}, {0, 0}, {1, 0}, {1, 0},
    {1, 3}, {1, 3}, {2, 0}, {2, 0}, {1, 3}, {1, 3}, {3, 0}, {3, 0},
    // Masks 50..5F.
    {0, 0}, {0, 0}, {1, 0}, {1, 0}, {0, 0}, {0, 0}, {1, 0}, {1, 0},
    {1, 3}, {1, 3}, {2, 0}, {2, 0}, {1, 3}, {1, 3}, {3, 0}, {3, 0},
    // Masks 60..6F.
    {1, 2}, {1, 2}, {4, 0}, {4, 0}, {1, 2}, {1, 2}, {4, 0}, {4, 0},
    {2, 3}, {2, 3}, {5, 0}, {5, 0}, {2, 3}, {2, 3}, {6, 0}, {6, 0},
    // Masks 70..7F.
    {1, 2}, {1, 2}, {4, 0}, {4, 0}, {1, 2}, {1, 2}, {4, 0}, {4, 0},
    {3, 3}, {3, 3}, {7, 0}, {7, 0}, {3, 3}, {3, 3}, {8, 0}, {8, 0},
    // Masks 80..8F.
    {1, 1}, {1, 1}, {2, 1}, {3, 1}, {1, 1}, {1, 1}, {2, 1}, {3, 1},
    {4, 3}, {4, 3}, {5, 1}, {6, 1}, {4, 3}, {4, 3}, {7, 1}, {8, 1},
    // Masks 90..9F.
    {1, 1}, {1, 1}, {2, 1}, {3, 1}, {1, 1}, {1, 1}, {2, 1}, {3, 1},
    {4, 3}, {4, 3}, {5, 1}, {6, 1}, {4, 3}, {4, 3}, {7, 1}, {8, 1},
    // Masks A0..AF.
    {2, 2}, {2, 2}, {5, 2}, {7, 2}, {2, 2}, {2, 2}, {5, 2}, {7, 2},
    {5, 3}, {5, 3}, {9, 0}, {10, 0}, {5, 3}, {5, 3}, {10, 3}, {11, 0},
    // Masks B0..BF.
    {2, 2}, {2, 2}, {5, 2}, {7, 2}, {2, 2}, {2, 2}, {5, 2}, {7, 2},
    {6, 3}, {6, 3}, {10, 2}, {12, 0}, {6, 3}, {6, 3}, {11, 3}, {13, 0},
    // Masks C0..CF.
    {1, 1}, {1, 1}, {2, 1}, {3, 1}, {1, 1}, {1, 1}, {2, 1}, {3, 1},
    {4, 3}, {4, 3}, {11, 2}, {6, 1}, {4, 3}, {4, 3}, {7, 1}, {8, 1},
    // Masks D0..DF.
    {1, 1}, {1, 1}, {2, 1}, {3, 1}, {1, 1}, {1, 1}, {2, 1}, {3, 1},
    {4, 3}, {4, 3}, {11, 2}, {6, 1}, {4, 3}, {4, 3}, {7, 1}, {8, 1},
    // Masks E0..EF.
    {3, 2}, {3, 2}, {6, 2}, {8, 2}, {3, 2}, {3, 2}, {6, 2}, {8, 2},
    {7, 3}, {7, 3}, {10, 1}, {11, 1}, {7, 3}, {7, 3}, {12, 3}, {13, 1},
    // Masks F0..FF.
    {3, 2}, {3, 2}, {6, 2}, {8, 2}, {3, 2}, {3, 2}, {6, 2}, {8, 2},
    {8, 3}, {8, 3}, {11, 2}, {13, 2}, {8, 3}, {8, 3}, {13, 3}, {14, 0},
};

// Sensor-distance origin shared with Console::new_base: 4CFF65/4CFF6B
// publish X/Y before redraw, and 4CFF9E/4CFFA4 reset each signed DWORD
// to -99. The original initial storage also contains -99 for each.
// RECOVERY_OBJECT: v2 0x00685478 0x0068547C ?MapFocusX@@3HA 0x004CF7C0
int MapFocusX = -99;
// RECOVERY_OBJECT: v2 0x0068547C 0x00685480 ?MapFocusY@@3HA 0x004CF7C0
int MapFocusY = -99;

// Original 46479D..464B62 reads signed receiver/rotation pairs. Only a
// texture of -1 suppresses drawing: Crater row 31 uses texture 2 with
// rotation -1, which the corner mask turns into rotation 3.
struct LandmarkTextureChoice {
    signed char texture;
    signed char rotation;
};
static_assert(sizeof(LandmarkTextureChoice) == 2, "landmark pair stride");

// The renderer's unchecked signed code-byte domain is 0..127. Monsoon can
// preserve an existing landmark bit while replacing that code; the renderer
// then reads through adjacent original bytes. This is a chosen C++ storage
// window for those observed reads, not a claim that the image had one original
// aggregate allocation or that its gap bytes had independent owners.
struct TerrainLandmarkStorageWindow {
    LandmarkTextureChoice mount_planet[49];
    unsigned char gap_mount_mesa[2];
    LandmarkTextureChoice sunny_mesa[49];
    unsigned char gap_mesa_point_light[2];
    signed char alt_light_bit2[113];
    unsigned char gap_point_light_crater[3];
    LandmarkTextureChoice garland_crater[49];
    unsigned char gap_crater_ocean[114];
    // Original 0x4645C4/CA reads each x/y pair; the 4x4 walk advances eight
    // bytes at 0x4645E7 and ends at 0x464706. These are read-only texel
    // coordinates in the pinned references.
    Vert ocean_corner_uvs[16];
};

static_assert(offsetof(TerrainLandmarkStorageWindow, mount_planet) == 0x000 &&
              offsetof(TerrainLandmarkStorageWindow, sunny_mesa) == 0x064 &&
              offsetof(TerrainLandmarkStorageWindow, alt_light_bit2) == 0x0C8 &&
              offsetof(TerrainLandmarkStorageWindow, garland_crater) == 0x13C &&
              offsetof(TerrainLandmarkStorageWindow, ocean_corner_uvs) == 0x210 &&
              sizeof(TerrainLandmarkStorageWindow) == 0x290,
              "landmark storage window member offsets");

// Existing object identities remain separate member mappings; the unknown
// bytes between them are initialized from the pinned image in the ignored
// configure-time cache.
// RECOVERY_OBJECT: v3 0x00685A98 0x00685AFA _MountPlanetTable 0x004632D0 member ?TerrainLandmarkStorageWindowData@@3UTerrainLandmarkStorageWindow@@A mount_planet
// RECOVERY_OBJECT: v3 0x00685AFC 0x00685B5E _SunnyMesaTable 0x004632D0 member ?TerrainLandmarkStorageWindowData@@3UTerrainLandmarkStorageWindow@@A sunny_mesa
// RECOVERY_OBJECT: v3 0x00685B60 _AltLightBit2 member ?TerrainLandmarkStorageWindowData@@3UTerrainLandmarkStorageWindow@@A alt_light_bit2
// RECOVERY_OBJECT: v3 0x00685BD4 0x00685C36 _GarlandCraterTable 0x004632D0 member ?TerrainLandmarkStorageWindowData@@3UTerrainLandmarkStorageWindow@@A garland_crater
// RECOVERY_OBJECT: v3 0x00685CA8 0x00685D28 _OceanCornerUVs 0x004632D0 member ?TerrainLandmarkStorageWindowData@@3UTerrainLandmarkStorageWindow@@A ocean_corner_uvs
TerrainLandmarkStorageWindow TerrainLandmarkStorageWindowData = {
    {
#include "terrain_mount_planet.inc"
    },
    {
#include "terrain_landmark_gap_mount_mesa.inc"
    },
    {
#include "terrain_sunny_mesa.inc"
    },
    {
#include "terrain_landmark_gap_mesa_point_light.inc"
    },
    {
#include "terrain_point_light_bit2.inc"
    },
    {
#include "terrain_landmark_gap_point_light_crater.inc"
    },
    {
#include "terrain_garland_crater.inc"
    },
    {
#include "terrain_landmark_gap_crater_ocean.inc"
    },
    {
        {27, 27}, {27, 55}, {0, 55}, {0, 0},
        {27, 27}, {27, 0}, {55, 0}, {55, 55},
        {27, 27}, {55, 27}, {55, 55}, {27, 55},
        {27, 27}, {0, 27}, {0, 0}, {27, 0},
    },
};

// OceanDetailShade is the shared load_cycling-owned table in game.cpp.
// Unworked tiles use this separately owned scalar read at 464148 instead
// of get_point_light's value; it is not part of that cycling table.
// RECOVERY_OBJECT: v2 0x00686354 0x00686358 _UnworkedCornerLight 0x004632D0
static int UnworkedCornerLight = 2;

// Four land triangles, twelve (x,y) texel coordinates: 463E99..463F8B
// visits the full array. Overlay base 686098 is vertex 1 of this SAME
// allocation; 464ED2/465088 select vertex 3*rotation+1, with rotation&3.
// The dune call at 464254..464353 borrows an unrotated triangle slice.
// Keep that shared lifetime and mutable-pointer API, although the original
// 6233C0/61B1F0 consumers only read UVs through 61FC90. The asymmetric
// 27/28 centres and 1/2/53/54 edge coordinates are intentional data.
// RECOVERY_OBJECT: v2 0x00686090 0x006860F0 _LandCornerUVs 0x004632D0
static Vert LandCornerUVs[12] = {
    {27, 28}, {0, 55}, {0, 1},
    {27, 27}, {0, 0}, {54, 0},
    {28, 27}, {55, 1}, {55, 53},
    {28, 29}, {55, 55}, {2, 55},
};

// Four edge quads. 463FB1 increments the byte offset BEFORE loads using
// displacement 6860E8, so the first vertex is 6860F0, not land vertex 11.
// The offset terminates at 0x80 (464012): exactly sixteen vertices.
// RECOVERY_OBJECT: v2 0x006860F0 0x00686170 _EdgeMidUVs 0x004632D0
// The coast-mask table (0x00684730) is defined by icons.cpp.
extern unsigned char CoastMaskTable[53][8];
static const Vert EdgeMidUVs[16] = {
    {27, 27}, {0, 27}, {0, 0}, {27, 0},
    {28, 27}, {28, 0}, {55, 0}, {55, 27},
    {28, 28}, {55, 28}, {55, 55}, {28, 55},
    {27, 28}, {27, 55}, {0, 55}, {0, 28},
};

// Four triangles around the tile centre: left/top, top/right,
// right/bottom, bottom/left. Corner IDs are centre=0, left=1, top=2,
// right=3, bottom=4. The original normal walk (463E68..463F85) visits
// twelve dwords per table; the wireframe walk (466ADC..466BAF) independently
// visits four groups of three. These are real tables, not image pointers.
// RECOVERY_OBJECT: v2 0x00685F20 0x00685F50 _LandCornerXStep 0x004632D0
static const int LandCornerXStep[12] = {
    0, -2, 0,  0, 0, 2,  0, 2, 0,  0, 0, -2
};
// RECOVERY_OBJECT: v2 0x00685F50 0x00685F80 _LandCornerYStep 0x004632D0
static const int LandCornerYStep[12] = {
    0, 0, -2,  0, -2, 0,  0, 0, 2,  0, 2, 0
};
// RECOVERY_OBJECT: v2 0x00685F80 0x00685FB0 _LandCornerId 0x004632D0
static const int LandCornerId[12] = {
    0, 1, 2,  0, 2, 3,  0, 3, 4,  0, 4, 1
};

// THE RENDERER'S SCRATCH, in .data immediately below MapWinTable:
// 0x007D3C08 - the four primary corner vertices as eight ints (the image
// reads the y half through the alias 0x007D3C0C, one int up);
// 0x007D3BE8 - the eight-int copy the tile under the map landmark keeps;
// 0x007D3AF0 - the sixteen ocean corner vertices (four per corner);
// 0x007F6644 - the sixteen shared ocean shades defined beside their biased
// lighting consumer above. gen_terrain_poly fills these after each
// alt_get_ocean_detail call; the helper itself returns only the table index.
// The four-by-four walk writes x/y at 46459E/4645AC and passes the
// same four-vertex slices at 46466D/46469A/4646C6. All observed original
// references belong to this renderer; 7D3B70 is a separate scalar.
// Keep static zero-initialized storage, not a fresh per-call array.
// RECOVERY_OBJECT: v2 0x007D3AF0 0x007D3B70 _OceanCornerVerts 0x004632D0
static Vert OceanCornerVerts[16];

// Path::get has no out-of-line copy in the image: every caller expands it
// with the (MapLongitudeBounds >> 1) row stride (0x466793 here, sensors in
// path.cpp). path.h is included before map.h, so the body is repeated here.
// WORKAROUND(decl): the original header placement of this inline is unknown.
inline int Path::get(int x, int y) {
    return map_table_[(x >> 1) + (MapLongitudeBounds >> 1) * y];
}

/*
Purpose: Render one map tile's terrain polygon stack - the base land or
         ocean fill with per-corner lighting, landmark overlays, farms,
         jungle, fungus and forest, rivers and coasts, roads and magtubes,
         improvement and wreck sprites, territory borders, wireframes, grid
         overlays and the editor's numeric readouts.
         The two compiled callers (gen_tile 0x00468C73 and gen_map's
         terrain scan 0x00469E47) push ten words and clean up 0x28 bytes
         themselves, so the body is the FREE __cdecl function those sites
         spell; the catalogued member mangle below remains the identity of
         record for the span (mapwin.h documents the reinterpretation; the
         former pending_bodies.cpp forwarder was removed when this body
         landed, journal 64).

         RECEIVER EVIDENCE (journal 55, terrain-poly-receivers-20260921,
         re-verified per site against the pinned image): every one of the
         44 blitter calls is __thiscall - each callee ends `ret imm16` and
         no caller does `add esp` after it - and every ECX receiver traces
         to a fixed terrain-band global from texture.h / sprite.h or to
         the incoming Buffer* a1 (the three Buffer::line sites). Zero
         receivers are MapWin fields or stack locals; the MapWin* a2
         supplies lighting through get_alt/get_point_light, its visibility
         record through owned_, and its font_b_ for the readouts.

         THE EXTENT CAVEAT, RESOLVED (journal 56's mandatory pre-work):
         g_ROCKY_TEXTURES stays [4] and g_FARM_TEXTURES stays [9].
         load_terrain fills the rocky band with exactly four extracts -
         bases 0x76E9E0 and 0x76EA50 (outer bound `cmp edi, 0x76EAC0` at
         0x451D67), each extracting two slots 0xE0 apart - and the farm
         band with exactly nine (three inner extracts a row from 0x799238,
         outer `cmp esi, 0x799628` at 0x45213F = 9 * 0x70). The renderer's
         rocky index `variant + 2 * rockiness - 2` stays inside 0..3 for
         the real rockiness values 1..2 because Random::get(0, 2) can never
         return 2: the recovered 0x00625770 body computes
         ((range * (seed & 0xFFFF)) >> 16) + min, and with range == 2 the
         product tops at 0x1FFFE, which shifts down to 1. The farm index
         `aridity + 3 * variant` is bounded by 2 + 3 = 5 with this exclusive
         roll, inside the nine filled slots.

         THE THREE NEIGHBOUR-MASK LOOPS the scaffold carried empty,
         restored from the image: 0x464E24-0x464EA2 walks the four
         DIAGONAL neighbours (RiverStepX/Y) collecting a
         land-with-base-radius corner mask into the dead a5 parameter
         slot - the shipped binary then indexes the jungle textures with
         the EARLIER 8-neighbour base mask at 0x464EB6, so the a5 mask is
         dead from 0x464EA4 on; the loop stays because its reads are the
         image's own behaviour. 0x464F5B-0x464FD6 collects the four-corner
         fungus mask that selects g_FOREST_TEXTURES[mask], and
         0x4654EC-0x46555F the four-corner river mask (neighbour
         tile->bit & BIT_RIVER) that selects g_RIVER_TEXTURES[mask].
// ORIGINAL: 0x004632D0 ?gen_terrain_poly@MapWin@@QAAHPAUBuffer@@PAUMapWin@@HHHHHHHH@Z 0x004632D0-0x00466C92;0x00655920-0x00655932 FILE
// RECOVERY_BINDING: v1 {"evidence": ["Original4632D0..466C92 and unwind655920..655932; the retired seed git:3e36a6a4:src/unrecovered/004632d0.cpp records the same identity and spans, including historical missing-receiver analysis (its durable facts live in the TRIED note below; the seed file's deletion and this body's landing are one change).", "Original4712D0..471316 explicitly converts its nullable MapWin argument to Buffer before forwarding ten arguments to this renderer. Original469190..469718 and40F0F0..40FCB3 also supply explicit buffer/window arguments.", "Original texture/sprite call sites require genuine object receivers; declaring Random local_rand gives the compiler ownership of constructor, destructor and exception cleanup. Original464D12..464D21 copies four shared corner vertices for the map-radius and scroll consumers."], "reason": "The source-owned terrain renderer is a cdecl free function with explicit Buffer and nullable MapWin arguments, not the catalogue member spelling. It owns the compiled candidate while the original seed remains provenance; storage, lifecycle and dependent-renderer discoveries remain unfinished recovery obligations."}
// symbol    ?gen_terrain_poly@MapWin@@SAHPAVBuffer@@PAV1@HHHHHHHH@Z
// size      14804 bytes
// prototype int (__cdecl ?gen_terrain_poly@MapWin@@QAAHPAUBuffer@@PAUMapWin@@HHHHHHHH@Z)(Buffer*, MapWin*, int, int, int, int, int, int, int, int)
// callers   7   call targets   38
// kind      game
// flags     frame;sp_ready;purged_ok
// calls     0x00462190 0x0046FE70 0x00470790 0x004E3A50 0x004E3EF0 0x004E6E50 0x0050BA00 0x00591B50 0x00592030 0x00592140 0x005BF010 0x005BF1F0 0x005BFE90 0x005C4FD0 0x005DA680 0x005DAC70 0x005DACB0 0x005DD130 0x005E15F0 0x005E4B9A 0x005E5833 0x0061A760 0x0061B1F0 0x0061C090 0x0061E540 0x00622DB0 0x006233C0 0x006239E0 0x00623F80 0x00624670 0x00625730 0x00625740 0x00625750 0x00625770 0x00644F3A 0x006453E0 0x00645470 0x0064FC88
// TRIED (seed git:3e36a6a4:src/unrecovered/004632d0.cpp, retired
//            atomically by this body): the 113 fixed globals it reads are
//            named in sprite.h /
//            texture.h (the terrain Sprite/Texture band
//            0x0075B098..0x007AD1B0, ~50 of them the +8
//            `&name[k].cTransparentIndex_` companion of a named array);
//            CornerOffsetX/Y, the former CornerLightTable lookup (now
//            bounded corner-light windows), AltLightBit1/2/200 and
//            AltDirectionTable are bound in map.h and above in this file;
//            the rest are the named bindings above. Its BLOCKED note's
//            remaining unnamed .rdata/BSS list (684730, 685478..,
//            685A98.., 686090.., 6861F0, 686354, 68E564.., 952832..,
//            96C9E1, 97D04A, 9A6490.., 9AB88C, 9BB548) is discharged by
//            the bounded RECOVERY_OBJECT tables above this body, not by
//            fresh fixed-address bindings. Its BLOCKED note's
//            56-call count was corrected to the machine's 44. The SEH
//            frame and the Random ctor/dtor calls are the compiler's, from
//            declaring `Random local_rand;` - the note's own TRIED result.
*/
int __cdecl MapWin::gen_terrain_poly(Buffer *buffer, MapWin *window, int a3, int a4,
                             int a5, int a6, int a7, int a8, int a9,
                             int a10) {
    // THE FRAME (image `sub esp, 0x5bc`, locals [ebp-0x5c8]..[ebp-0x10]):
    // coast_remap -0x5c8 and territory_mask -0x4c8 are whole 0x100-byte
    // colour-remap tables (draw_coast / draw_mask_dest take them beside the
    // 256-entry TerritoryColorTables rows); rocky_uv -0x3c8, ocean_uv
    // -0x368, edge_vertices -0x2e8, edge_uv -0x268, land_uv -0x1e8,
    // land_vertices -0x188 (12 Verts each side of the fans), an int[4] at
    // -0x128, local_11c -0x118, triangle_light -0x114, coastal_mask -0x104,
    // result -0xf4, the landmark quad's Vert[4] -0xf0 and int[4] -0xd0,
    // local_b8 -0xb4, the readouts' RECT -0xa4, overlay_uv -0x68, the
    // Random -0x70. numbuf's 80 bytes sit at -0x238, INSIDE edge_uv's tail:
    // in the original the two lived in disjoint block scopes.
    uint8_t coast_remap[0x100];
    uint8_t territory_mask[0x100];
    Vert rocky_uv[12];
    Vert ocean_uv[16];
    Vert edge_vertices[16];
    Vert land_uv[12];
    Vert land_vertices[12];
    int ocean_zvals[4];
    int triangle_light[4];
    RECT text_rect;
    uint32_t local_11c;
    // [ebp-0xf4]: zeroed before the Random constructor (0x4632F6), so it is
    // initialized at its declaration ahead of local_rand.
    int result = 0;
    int local_c4;
    // Round 53 rolesplit (slot rows 237 -> 218): the first river step's y and the
    // adjacent-base flag are variables of their own.
    // The territory flag dies after 0x4650E8. The image reuses -0xbc for
    // the region at 0x4651BE. VC6 currently shares -0xb8 instead.
    uint32_t territory_flag;
    uint32_t local_bc;
    int local_b8[4];
    Vert quad[4];
    int quad_z[4];
    int local_a8;
    int local_a4;
    int local_a0;
    int local_9c;
    int local_98;
    // Landmark index, then the road pass's base-visible flag (one image home,
    // [ebp-0x90]; the flag was a separate local_94b, w2b r59).
    int local_94;
    int local_90;
    uint32_t local_8c;
    int local_88;
    uint32_t local_84;
    int local_80;
    int local_78;
    int local_70;
    Vert overlay_uv[4];
    uint32_t territory_faction;
    Map *road_neighbor;
    uint32_t skip_terrain;
    int focus_y;
    uint32_t local_44;
    uint32_t local_40;
    uint32_t local_38;
    // [ebp-0x2c]: one int for the 0x80000004 tile test, the geosync bitmask's mask (its
    // address goes to bitmask, so the image keeps it in memory: never cached,
    // no test replacement), the river edge counter and the a6 & 0x20 road-pass
    // flag (w2b r59). Every image reference to -0x2c is one of these roles, and
    // an address-taken local is never pooled, so they are one variable (the
    // road flag was a separate volatile stand-in; slotmodel membership 27 -> 13).
    // OPEN (w2b r60): the Mac twin keeps them apart (0x80000004 test at
    // 0xa24(r1), bitmask's mask at 0x484(r1) beside offset 0x480, road flag in
    // r27), so the Mac source has three variables. Separate PC variables
    // (function- or block-scope mask, plain road flag) lose a block (782/783)
    // and fe 1221 -> 1398..1624; the image's write-through and re-tests need
    // one address-taken variable. r61: a block-scoped address-taken mask does
    // pool (probes/slotshare/scope.py), and a separate road flag then spills into
    // its slot with the image's re-tests, but the 0x80000004 flag gets a register
    // and the second 8-way loop loses a block (782, fe 1398). The image also reloads it in the 8-way loop
    // (0x463D89) where ours caches it in edi: register pressure (the image holds
    // x in esi, y in edi, local_84 in ebx there), and that missing reload is the
    // count that ranks it below local_38 (-0x34 vs the image's -0x2c).
    int local_30;
    uint32_t local_2c;
    uint32_t local_28;
    uint32_t local_24;
    uint32_t local_20;
    int local_1c;
    uint32_t local_18;
    int local_14;
    // The neighbour y of both tail scans (river and road): one home in the
    // image (slot membership, offb.py; bijection-off 67 -> 65 with the
    // magtube flag split below).
    uint32_t local_34b;
    // The tile flags read up front.
    uint32_t local_34c;
    Random local_rand;
    // Not zeroed at entry: the image's only entry store is result's.
    int crop_diff;
    int iVar5;
    // The dead `= 0` (no entry store is emitted) makes iVar6 one web from
    // entry: 986 -> 892 fe rows, differing frame slots 30 -> 28 (sg r108).
    int iVar6 = 0;
    int iVar7;
    int iVar13;
    int iVar19;
    uint32_t uVar12;
    int32_t uVar15;
    Map *neighbor;
    uint8_t bVar10;
    char cVar4;
    uint32_t uVar16b;
    (void)uVar16b;
    (void)cVar4;

    // Own early epilogue at 0x463322: the on_map inline's last test falls
    // through into the `return 0` (Random destroyed via 0x625740).
    if (!on_map(a7, a8)) {
        return 0;
    }
    local_14 = a7 >> 1;
    int *const tile_bit2_ptr = &MapTiles[MapLongitude * a8 + local_14].visible[0];
    local_34c = *tile_bit2_ptr;
    if (window != 0 && window == &WorldClimateWorldWin.mapWin_ &&
        (a6 & 0x80000000) == 0 && (*tile_bit2_ptr & 0x400000) == 0) {
        return 1;
    }
    local_rand.reseed(static_cast<uint32_t>(reinterpret_cast<uintptr_t>(&MapTiles[MapLongitude * a8 + local_14])));
    local_18 = is_ocean(a7, a8);
    if (local_18 == 0) {
        TextureLightFloor = 0xfffffffc;
        TextureLightCeiling = 4;
    }
    // No else: [ebp-0x90] is stored only here (0x4633F0); the shipped code
    // reads it uninitialized for tiles without a landmark code.
    if ((local_34c & 0x103) != 0) {
        local_94 = MapTiles[MapLongitude * a8 + local_14].visible[0] >> 24;
    }
    iVar5 = by_zoom(50, a3);
    local_98 = (iVar5 + 1) / 4;
    // One store before the window test (Mac twin 0x13DE48 forms local_98*2
    // once, ahead of the get_alt arm); the image's store after the test at
    // 0x46343A is scheduling, not a per-arm copy.
    local_78 = local_98 * 2;
    if (window != 0) {
        local_44 = (window->get_alt(a7, a8, 4) + window->get_alt(a7, a8, 3) +
                    window->get_alt(a7, a8, 2) + window->get_alt(a7, a8, 1)) >> 2;
    } else {
        local_44 = 0;
    }
    a10 = a10 + (int)local_44;
    territory_faction = (uint32_t)a4;
    if (a4 < 0) {
        territory_faction = MapTiles[MapLongitude * a8 + local_14].val3 & 7;
        if ((int)territory_faction <= 0) {
            territory_faction = (uint32_t)ConsoleGlobal.faction_id_;
        }
    }
    // local_84 first, as the image (0x4634F2); local_38 before local_8c is against
    // its order (0x463502 local_8c, 0x463508 local_38) but gives the image's esi
    // tile pointer and split flags load at 0x46351D below (fe 1002 -> 979).
    local_84 = (MapTiles[MapLongitude * a8 + local_14].climate >> 3) & 3;
    local_38 = (uint32_t)(MapTiles[MapLongitude * a8 + local_14].val3 >> 6);
    local_8c = (uint32_t)(MapTiles[MapLongitude * a8 + local_14].climate >> 5);
    // OPEN (w2b r62): the image's `mov edx, [flags]; test dh, 2` (0x46351D) is
    // BACKEND 46's split load: edx is free at the test because the image keeps
    // this tile's pointer (the MapLongitude * a8 + local_14 CSE, L3557-L3586) in
    // esi; ours puts it in edx (reginverse: tmp1369#165, pass 17, edx by class
    // order) and the constant 1 of local_90/local_1c in esi, where the image has
    // edx. A named flags local, a named Map * for L3557-L3586 (1332-1439, A2/A
    // lose blocks) and the a4 index spellings do not move it.
    // r63 control: every const-1 reference of L3577-L3688 replaced by 5, singly,
    // by role (local_70, local_1c) and all at once, leaves the pointer in edx:
    // the constant's edx in the image is a consequence (edx left free), not
    // the cause. tmp1369 is not re-split (reginverse --resplit is empty).
    // PARKED (r64): the image's esi range is ours (last use 0x308, esi reloaded
    // at 0x38A), and the piece has no copy preference. A function-wide
    // `Map *const tile` from L3520 does get esi, but it drops the image's
    // recomputation at 0x4634E3 (`lea esi, [eax+edx*4]`), so it is not the source.
    if (a4 >= 0 && (PlayersData[a4].flags & 0x200) == 0) {
        // 0x463529 indexes `+0xC + 4 * a4` with no faction-zero branch:
        // visible[0] is the landmark word.
        local_24 = MapTiles[MapLongitude * a8 + local_14].visible[a4];
    } else {
        local_24 = MapTiles[MapLongitude * a8 + local_14].bit;
    }
    if (a3 >= -6 && (a6 & 0x80000000) == 0) {
        local_90 = 0;
    } else {
        local_90 = 1;
    }
    bVar10 = (uint8_t)a4;
    local_11c = a6 & 0x1000000;
    if (local_11c != 0) {
        local_84 = 0;
        local_38 = 0;
        local_24 = 0;
        local_70 = 1;
        local_1c = 1;
    } else if ((GameDataStateStorage.fields_.game_rules_ & 0x100) != 0 &&
               (GameDataStateStorage.fields_.game_state_ & 0x80) == 0 &&
               // 0x4635C4: no observer guard; a4 == -1 reads the byte
               // before PlayersData[0] like the shipped code.
               (PlayersData[a4].flags & 0x200) == 0 &&
               (MapTiles[MapLongitude * a8 + local_14].visibility &
                (1 << a4)) == 0) {
        local_84 = 0;
        local_38 = 0;
        local_24 = local_24 & 0xffffffdf;
        local_70 = 1;
        local_1c = 0;
    } else {
        local_70 = 0;
        if ((GameDataStateStorage.fields_.game_state_ & 0x80) != 0 || a4 < 1 ||
            (GameDataStateStorage.fields_.game_more_preferences_ & 1) == 0 ||
            a3 <= -8) {
            local_1c = 1;
        } else {
        local_1c = 0;
        // THE 25-SQUARE RADIUS SCAN (0x4636BE-0x463A1D).
        // VC6 splits an element index from the later fungus mask. Counting
        // bytes keeps both at -0x3c, with the original 0x24 and 0x64 bounds.
        for (local_40 = 0; (int)local_40 < 25 * (int)sizeof(int); local_40 += sizeof(int)) {
            // PARKED (w2b r39, first layout difference 0x4636E1): the image wraps in place in eax
            // and stores x once at the join; wrap_x_in_place or an in-place if on local_20 gives that
            // store but enregisters x (ebx) with y in memory (image: x [ebp-0x1c], y ebx), and
            // anything_at's -1 arm then duplicates (jmp 88 -> 89); fe 1209 -> 1358+.
            // w2b r41 (pass 23, ebx): x 40 against y 20; ties go to y (key 138 > 136). x's
            // def/use/def is in the loop-head block b45 (n_b 5 x 2 = A10, +60), y's in the
            // join b50 (n_b 3, A6, +36); later blocks weigh both alike and the image reads y
            // at the same sites. VC6 coalesces every wrap temporary into local_20 (helper
            // returns, block temp, pointer/reference forms), so x's web keeps the wrap.
            // r57 (BACKEND 86, r57 correction): the image's single store after the wrap
            // (0x4636EE `mov [ebp-0x1c],eax`) is the per-arm stores cross-jumped into
            // one, because every arm leaves x in eax (`add eax,ecx` / `sub eax,ecx`).
            // Through wrap_map_x the negative arm adds into the bounds register
            // (`add ecx,eax`), so that arm keeps its own store. Writing the wrap
            // out gives the image's arms and moves the first layout difference from
            // +0x419 to +0x8A2 (fe 1209 -> 1208). base_ecology's event_x behaves the
            // same way.
            // WORKAROUND(inline): the original helper or spelling at this site is
            // unknown; wrap_map_x(t) itself and MapLongitudeBounds + x in the header
            // leave the arm in ecx.
            {
                const int t = *reinterpret_cast<const int *>(
                    reinterpret_cast<const char *>(RadiusOffsetX) + local_40) + a7;
                local_20 = (uint32_t)((MapIsFlat & 1) ? t
                    : t < 0 ? t + MapLongitudeBounds
                    : t >= MapLongitudeBounds ? t - MapLongitudeBounds : t);
            }
            iVar5 = *reinterpret_cast<const int *>(
                reinterpret_cast<const char *>(RadiusOffsetY) + local_40) + a8;
            if (on_map((int)local_20, iVar5)) {
                if ((int)local_40 < 9 * (int)sizeof(int)) {
                    // 0x4637B9 indexes the treaty row with the no-owner -1
                    // unguarded, as the shipped code does.
                    const int owner = anything_at((int)local_20, iVar5);
                    if (owner == a4) {
                        local_1c = 1;
                        break;
                    }
                    if (VehDrawPositionX >= 0 &&
                        Vehs[VehDrawPositionVehicle].faction_id == a4 &&
                        VehDrawPositionX == (int)local_20 &&
                        VehDrawPositionY == iVar5) {
                        local_1c = 1;
                        break;
                    }
                    if ((PlayersData[a4].diplo_treaties[owner] & 1) != 0) {
                        for (iVar19 = veh_at((int)local_20, iVar5); iVar19 >= 0;
                             iVar19 = veh_down(iVar19)) {
                            if (Vehs[iVar19].faction_id == a4) {
                                local_1c = 1;
                                break;
                            }
                        }
                        if (local_1c != 0) {
                            break;
                        }
                    }
                }
                if (is_sensor((int)local_20, iVar5) != 0 &&
                    map_loc((int)local_20, iVar5)->territory == a4) {
                    local_1c = 1;
                        break;
                }
                if (base_who((int)local_20, iVar5) == a4) {
                    local_1c = 1;
                        break;
                }
                if (VehDrawPositionX == (int)local_20 &&
                    VehDrawPositionY == iVar5) {
                    // 0x463888: the owner test indexes the global (v*13 in a
                    // scratch register); the local copy's v*13 is formed again
                    // in place and scaled at both proto reads (MATCHING_GUIDE
                    // 2.7 "Index or address CSE").
                    if (Vehs[VehDrawPositionVehicle].faction_id == a4) {
                        const int draw_veh = VehDrawPositionVehicle;
                        if (has_abil(Vehs[draw_veh].proto_id, ABL_DEEP_RADAR) != 0 &&
                            (Chassis[VehPrototypes[Vehs[draw_veh].proto_id].chassis_id].triad == '\x02' ||
                         local_18 ==
                             (uint32_t)(Chassis[VehPrototypes[Vehs[draw_veh].proto_id].chassis_id].triad == '\x01'))) {
                            local_1c = 1;
                            break;
                        }
                    }
                }
                // 0x463943: the no-owner -1 row is read unguarded as well.
                const int veh_owner = veh_who((int)local_20, iVar5);
                if (veh_owner == a4 ||
                    (PlayersData[veh_owner].diplo_treaties[a4] & 1) != 0) {
                    for (iVar19 = veh_top(veh_at((int)local_20, iVar5));
                         iVar19 >= 0; iVar19 = veh_down(iVar19)) {
                        if (Vehs[iVar19].faction_id == a4 &&
                            has_abil(Vehs[iVar19].proto_id, ABL_DEEP_RADAR) != 0 &&
                            (Chassis[VehPrototypes[Vehs[iVar19].proto_id].chassis_id].triad == '\x02' ||
                             local_18 ==
                                 (uint32_t)(Chassis[VehPrototypes[Vehs[iVar19].proto_id].chassis_id].triad == '\x01'))) {
                            local_1c = 1;
                            break;
                        }
                    }
                }
            }
        }
        if (local_1c == 0 && ExpansionEnabled != 0) {
            // Geosynchronous Survey Pods within the 81-square diamond.
            for (iVar7 = 0; iVar7 < 81; ++iVar7) {
                iVar6 = RadiusOffsetY[iVar7];
                iVar19 = RadiusOffsetX[iVar7];
                iVar13 = (iVar6 - iVar19) >> 1;
                iVar5 = (iVar6 + iVar19) >> 1;
                if (iVar13 * iVar13 + iVar5 * iVar5 < 25) {
                    iVar19 = wrap_map_x(iVar19 + a7);
                    iVar5 = iVar6 + a8;
                    // has_fac written out (w2b r59): the mask is local_30 ([ebp-0x2c],
                    // lea at 0x463B04), the slot every other local_30 role uses, and an
                    // address-taken local is never pooled with others, so it is not
                    // has_fac's own `mask`. is_built is materialized (0x463B34 `and cl,bl;
                    // neg cl; sbb ecx,ecx; neg ecx; mov [ebp-0x44],ecx`).
                    if (on_map(iVar19, iVar5) && base_who(iVar19, iVar5) == a4) {
                        iVar6 = base_at(iVar19, iVar5);
                        int offset;
                        bitmask(FAC_GEOSYNC_SURVEY_POD, &offset, &local_30);
                        BOOL is_built = (Bases[iVar6].facilities_built[offset] & local_30) != 0;
                        if (is_built) {
                            local_1c = 1;
                            break;
                        }
                    }
                }
            }
        }
        }
    }
    // THE CORNER MASKS: which corners of a land tile touch ocean (the
    // coastline gate), and the three 8-neighbour texture masks.
    // coastal_mask is an aggregate-initialised array declared here (sk r54).
    // The Mac twin (0x13E804) clears the four masks as separate statements
    // (`li r0,0` each), then all of coastal_mask from one `li r3,0`, after
    // the arms: an initializer, not four assignments. In VC6 the
    // initializer's zero fill uses a scratch register outside the const-0
    // web: the image's two zero registers (edx for the masks from the join
    // at 0x463603, ecx for the locals, the local_18 test and the first loop's
    // index). Plain stores share one web (all edx, a block and a loop lost).
    // OPEN: the explicit 0 for [0] still joins the locals' web (ecx); the
    // image stores [0] from edx with the fill.
    if (local_1c != 0) {
        *tile_bit2_ptr = *tile_bit2_ptr & 0xffdfffff;
    } else {
        *tile_bit2_ptr = *tile_bit2_ptr | 0x200000;
    }
    local_28 = 0;
    local_40 = 0;
    local_2c = 0;
    local_30 = 0;
    int coastal_mask[4] = {0};
    local_20 = a6 & 0x80000000;
    if (local_20 == 0) {
        if (local_18 != 0) {
            if ((local_24 & 0x20) != 0) {
                for (iVar5 = 0; iVar5 < 8; ++iVar5) {
                    // The direction is written at both subscripts: the image
                    // scales it once (`shl edi,2`, 0x463663) and indexes both
                    // tables by that byte offset; a named direction local is
                    // indexed `[dir*4+..]` at each read instead.
                    iVar19 = wrap_map_x(VehMoveDeltaX[(iVar5 - 1) & 7] + a7);
                    iVar6 = VehMoveDeltaY[(iVar5 - 1) & 7] + a8;
                    if (on_map(iVar19, iVar6)) {
                        neighbor = map_loc(iVar19, iVar6);
                        if ((neighbor->bit & 0x20) != 0 &&
                            (neighbor->climate & ~0x1F) >= 0x40) {
                            local_40 |= 1 << iVar5;
                        }
                    }
                }
            }
        } else {
            for (iVar5 = 0; iVar5 < 8; ++iVar5) {
                // xrange (sg r108): the image wraps x in eax and returns into the
                // bounds register (0x463C16 `add ecx,eax`), the in-range and
                // subtract arms sharing the copy at 0x463C20 `mov ecx,eax`;
                // wrap_x_in_place wraps in place (no copy), wrap_map_x adds a block.
                iVar19 = xrange(VehMoveDeltaX[iVar5] + a7);
                iVar6 = VehMoveDeltaY[iVar5] + a8;
                if (on_map(iVar19, iVar6) && is_ocean(iVar19, iVar6)) {
                    if ((iVar5 & 1) != 0) {
                        coastal_mask[((iVar5 >> 1) - 2) & 3] |= 2;
                    } else {
                        coastal_mask[((iVar5 >> 1) + 1) & 3] |= 4;
                        coastal_mask[((iVar5 >> 1) - 2) & 3] |= 1;
                    }
                }
            }
            local_30 = (uint32_t)((local_34c & 0x80000004) == 4);
            if (local_84 != 0 || (local_24 & 0x20) != 0 || local_30 != 0) {
                // OPEN (w2b r59-r60): the image copies the wrapped x into esi
                // (0x463D1A `mov esi,eax`) and builds y in edi. Not role reuse
                // (reusedeck: no faithful rename moves it), not the wrap
                // spelling (xrange, wrap_x_in_place and a written-out ?: are
                // equal or worse).
                for (iVar5 = 0; iVar5 < 8; ++iVar5) {
                    iVar19 = wrap_map_x(VehMoveDeltaX[(iVar5 - 1) & 7] + a7);
                    iVar6 = VehMoveDeltaY[(iVar5 - 1) & 7] + a8;
                    if (on_map(iVar19, iVar6)) {
                        neighbor = map_loc(iVar19, iVar6);
                        if ((neighbor->bit & 0x20) != 0 &&
                            (neighbor->climate & ~0x1F) >= 0x40) {
                            local_40 |= 1 << iVar5;
                        }
                        if (local_30 != 0 &&
                            (neighbor->visible[0] & 0x80000004) == 4 &&
                            (neighbor->climate & ~0x1F) >= 0x60) {
                            local_2c |= 1 << iVar5;
                        }
                        if (local_84 != 0 &&
                            ((neighbor->climate & ~0x1F) < 0x60 ||
                             ((neighbor->climate >> 3) & 3) >= (int)local_84)) {
                            // WORKAROUND(decl): the folded choice counts the seventh
                            // mask reference here. Testing it in the fan instead leaves
                            // an extra load and AND before 0x463E92.
                            local_28 |= local_28 == 1 ? (1 << iVar5) : (1 << iVar5);
                        }
                    }
                }
            }
        }
    }
    // Reuse the scan index for the doubled width. Inlining the shift lets
    // VC6 spill this product across the readouts and grows the frame by four.
    iVar5 = local_78 << 1;
    a9 = a9 + iVar5;
    a10 = a10 + local_78;

    // THE WIREFRAME EXIT: a far-out zoom or an unexplored tile draws only
    // the tile's diamond outline. The image places this block at
    // 0x466ACB, after the readouts' `result = 1` and before the common
    // exit 0x466C32 (VC6's layout); the Mac twin (get_alt 0x13EDE0, line
    // 0x13EEC4) has it here in source order, which is written in place
    // (1122 -> 1119 rows against the former goto target at the end).
    if (0x15 < a5 ||
        ((GameDataStateStorage.fields_.game_rules_ & 0x100) == 0 && a4 >= 0 &&
         (PlayersData[a4].flags & 0x200) == 0 &&
         (MapTiles[MapLongitude * a8 + local_14].visibility & (1 << a4)) == 0)) {
        if (local_20 == 0) {
            for (int tri = 0; tri < 4; ++tri) {
                for (int corner = 0; corner < 3; ++corner) {
                    const int step = tri * 3 + corner;
                    const int y_step = LandCornerYStep[step];
                    const int pixel_x = LandCornerXStep[step] * local_78 + a9;
                    const int pixel_y = y_step * local_98 + a10;
                    land_vertices[step].x = pixel_x;
                    land_vertices[step].y = pixel_y;
                    if (window != 0) {
                        const int id = LandCornerId[step];
                        // The corner id is one value for both calls (the image
                        // keeps it in ebx from 0x466B28; read at each call, VC6
                        // adds a jmp and a control-flow hunk). The cache byte is
                        // narrowed to char at the call (movsx after the join).
                        int delta;
                        // Both tests are values (!= 0, MATCHING_GUIDE 3.7): the image
                        // lays their arms in place.
                        if ((a8 >= MapLatitudeBounds || a7 >= MapLongitudeBounds) != 0) {
                            delta = 0;
                        } else {
                            window->get_alt(a7, a8, id);
                            delta = (char)window->get_alt_raw(a7, a8, id);
                        }
                        land_vertices[step].y -= delta;
                    }
                }
                // Field stores, not a struct copy: the image's MapCornerScratch pointer is
                // anchored at .y (0x7D3C0C, end 0x7D3C2C; 0x4640BC/0x466ADE), which VC6
                // picks only when both fields are referenced (a Vert copy anchors at .x).
                MapCornerScratch[tri].x = land_vertices[tri * 3 + 1].x;
                MapCornerScratch[tri].y = land_vertices[tri * 3 + 1].y;
            }
            for (int edge = 0; edge < 4; ++edge) {
                buffer->line(MapCornerScratch[edge].x, MapCornerScratch[edge].y,
                             MapCornerScratch[(edge + 1) & 3].x,
                             MapCornerScratch[(edge + 1) & 3].y, 0xc2);
            }
            const int cursor = ConsoleGlobal.cursor_history_index_;
            if ((ConsoleGlobal.cursor_history_x_[cursor] == a7 &&
                ConsoleGlobal.cursor_history_y_[cursor] == a8) != 0) {
                // Named index: the image re-forms [i*4+K] at both reads (0x466C0A, 0x466C16).
                // 0x466C21: `mov ecx, 8; rep movsd`.
                for (int corner = 0; corner < 4; corner++) {
                    MapCornerCopy[corner] = MapCornerScratch[corner];
                }
            }
        }

        goto LAB_00466c32;
    }

    // Four triangle fans, three vertices apiece (463E99-463F8B).
    int tri;
    int fan_index;
    local_bc = 0;
    local_c4 = local_rand.get(0, 2);
    skip_terrain = a6 & 0x10000000;
    if (skip_terrain != 0) {
        goto LAB_00465605;
    }
    for (tri = 0; tri < 4; ++tri) {
        for (int corner = 0; corner < 3; ++corner) {
            const int vertex = tri * 3 + corner;
            const int x_step = LandCornerXStep[vertex];
            const int y_step = LandCornerYStep[vertex];
            const int pixel_x = x_step * local_78 + a9;
            const int pixel_y = y_step * local_98 + a10;
            land_vertices[vertex].x = pixel_x;
            land_vertices[vertex].y = pixel_y;
            // Both paths use 686090, not the overlay's shifted 686098.
            // Three arms, as in the Mac twin (0x13F044..0x13F0A4: one copy per arm);
            // VC6 cross-jumps the two plain copies, but stack.c counts all three, which
            // puts land_uv in the image's home (-0x1E8, above edge_uv and edge_vertices).
            if (local_18 != 0 || (local_24 & 0x8000) != 0) {
                land_uv[vertex] = LandCornerUVs[vertex];
            } else if (local_84 != 0 && local_20 == 0) {
                land_uv[vertex] = LandCornerUVs
                    [((LandMoistureTable[local_28][1] + tri) & 3) * 3 + corner];
            } else {
                land_uv[vertex] = LandCornerUVs[vertex];
            }
            if (local_38 != 0) {
                rocky_uv[vertex] = LandCornerUVs[vertex];
            }
            if ((int)local_8c >= 3 && local_84 != 0) {
                // WORKAROUND(decl): VC6 counts these arms before merging
                // the stores. This keeps the radius and altitude slots at
                // -0x3c and -0x40 with the two masks at -0x24 and -0x28.
                if (local_20 == local_bc) {
                    local_bc = LandMoistureTable[local_28][0];
                } else if (local_bc == 1) {
                    local_bc = LandMoistureTable[local_28][0];
                } else if (local_bc == local_84) {
                    local_bc = LandMoistureTable[local_28][0];
                } else {
                    local_bc = LandMoistureTable[local_28][0];
                }
            }
        }
    }
    {
    // 0x463FD3..0x465433: edge_uv lives in this block; numbuf, in the
    // sibling readout block, shares its frame bytes (-0x238 inside -0x268).
    Vert edge_uv[16];
    // The fan, edge and lighting loops reuse the dead a5 slot for tri
    // (0x463E92, 0x463F9A, 0x46400A). In the image ecx steps by 8
    // through the four quads and esi carries tri + k - 2.
    for (tri = 0; tri < 4; ++tri) {
        for (int k = 0; k < 4; ++k) {
            const int x_step = CornerOffsetX[tri][(tri + k - 2) & 3];
            edge_vertices[tri * 4 + k].x = x_step * local_78 + a9;
            edge_vertices[tri * 4 + k].y = CornerOffsetY[tri][(tri + k - 2) & 3] * local_98 + a10;
            edge_uv[tri * 4 + k].x = EdgeMidUVs[tri * 4 + k].x;
            edge_uv[tri * 4 + k].y = EdgeMidUVs[tri * 4 + k].y;
        }
    }
    local_80 = 0;
    territory_flag = a6 & 0x10000;
    if (territory_flag != 0 &&
        ((PlayersData[ConsoleGlobal.faction_id_].flags & 0x200) != 0 ||
         (MapTiles[MapLongitude * a8 + local_14].visibility &
          (1 << ConsoleGlobal.faction_id_)) != 0 ||
         (GameDataStateStorage.fields_.game_state_ & 0x80) != 0) &&
        local_20 != 0) {
        local_80 = 1;
        territory_faction = whose_territory(ConsoleGlobal.faction_id_, a7, a8, 0, 0);
    }

    // Each triangle publishes its middle vertex and light as one corner
    // of the shared diamond.
    for (tri = 0; tri < 4; ++tri) {
        for (int corner = 0; corner < 3; ++corner) {
            if ((int)local_8c >= 3 && window != 0) {
                land_vertices[tri * 3 + corner].y -=
                    window->get_alt(a7, a8, LandCornerId[tri * 3 + corner]);
            }
            // 0x464115 re-tests the window after get_alt (Mac: two ifs).
            if ((int)local_8c < 3) {
                triangle_light[corner] = tri;
            } else if (window != 0) {
                if (local_1c != 0) {
                    const int step = tri * 3 + corner;
                    triangle_light[corner] =
                        window->get_point_light(a7, a8, LandCornerId[step]);
                } else {
                    triangle_light[corner] = UnworkedCornerLight;
                }
            } else {
                triangle_light[corner] = 0;
            }
        }
        // Field stores, not a struct copy: the image's MapCornerScratch pointer is
        // anchored at .y (0x7D3C0C, end 0x7D3C2C; 0x4640BC/0x466ADE), which VC6
        // picks only when both fields are referenced (a Vert copy anchors at .x).
        MapCornerScratch[tri].x = land_vertices[tri * 3 + 1].x;
        MapCornerScratch[tri].y = land_vertices[tri * 3 + 1].y;
        local_b8[tri] = triangle_light[1];
        if (local_18 == 0 && (local_80 == 0 || (int)territory_faction <= 0) &&
            local_20 == 0) {
            if ((local_24 & 0x8000) != 0 && (a6 & 1) != 0) {
                g_FARM_TEXTURES[local_84 + 3 * local_c4].draw(
                    buffer, land_vertices + tri * 3, triangle_light, 3,
                    land_uv + tri * 3,
                    local_1c != 0 ? -1 : 0x41);
                if (local_38 != 0) {
                    g_ROCKY_TEXTURES[local_c4 + 2 * local_38 - 2].draw_trans_3(
                        buffer, land_vertices + tri * 3, triangle_light, 3,
                        rocky_uv + tri * 3,
                        local_1c != 0 ? -1 : 0x41);
                }
            } else {
                if ((local_34c & 0x40) != 0) {
                    g_DUNE_LAND_TEXTURE.draw(
                        buffer, land_vertices + tri * 3, triangle_light, 3,
                        LandCornerUVs + tri * 3,
                        local_1c != 0 ? -1 : 0x41);
                } else {
                    // `sub eax, 0; je / dec; je / dec; jne` (0x464284) with
                    // the bodies laid out rainy, moist, flat.
                    switch (local_84) {
                    case 2:
                        g_RAINY_LAND_TEXTURES[local_bc].draw(
                            buffer, land_vertices + tri * 3, triangle_light, 3,
                            land_uv + tri * 3,
                            local_1c != 0 ? -1 : 0x41);
                        break;
                    case 1:
                        g_MOIST_LAND_TEXTURES[local_bc].draw(
                            buffer, land_vertices + tri * 3, triangle_light, 3,
                            land_uv + tri * 3,
                            local_1c != 0 ? -1 : 0x41);
                        break;
                    case 0:
                        g_FLAT_ARID_LAND_TEXTURE.draw(
                            buffer, land_vertices + tri * 3, triangle_light, 3,
                            land_uv + tri * 3,
                            local_1c != 0 ? -1 : 0x41);
                        break;
                    }
                }
                if (local_38 != 0) {
                    g_ROCKY_TEXTURES[local_c4 + 2 * local_38 - 2].draw_trans_3(
                        buffer, land_vertices + tri * 3, triangle_light, 3,
                        rocky_uv + tri * 3,
                        local_1c != 0 ? -1 : 0x41);
                }
            }
        }
    }

    // THE SOLID-FILL EXIT: editor solid mode, known enemy
    // territory, or the no-terrain flag stops at one flat polygon.
    // The Mac twin has separate calls at 0x13F884 and 0x13F8F4.
    // VC6 must share the faction lookup and push at 0x46441F. The
    // other arms load their constants into eax before pushing them.
    // One exit keeps the Random unwind object at -0x70.
    if (local_11c != 0) {
        int fill;
        if (local_18 != 0) {
            fill = 0xa1;
        } else if (territory_faction == 0xffffffff) {
            fill = 0x11;
        } else {
        draw_faction:
            fill = InfoFactionTextColors[territory_faction];
        }
        buffer->poly(MapCornerScratch, 4, fill);
        TextureLightFloor = 0xffffff00;
        TextureLightCeiling = 0x100;
        return 1;
    }
    if (local_18 == 0) {
        if (local_80 != 0 && 0 < (int)territory_faction) {
            goto draw_faction;
        }
        if (local_20 != 0) {
            // Mac twin (0x13F974/0x13F998): one poly call per arm, one
            // shared return. No shared fill local: the image computes each
            // arm's colour in its own register (ecx 0x46445B, edx 0x46446E).
            if ((a6 & 0x10) != 0) {
                buffer->poly(MapCornerScratch, 4,
                             ((MapTiles[MapLongitude * a8 + local_14].climate >> 3) & 3) *
                                     2 + 0x95);
            } else {
                buffer->poly(MapCornerScratch, 4, (0xe - (int)local_8c) * 2);
            }
            TextureLightFloor = 0xffffff00;
            TextureLightCeiling = 0x100;
            return 1;
        }
    }

    // Rotated edge quads join each fan's outer vertices and neighboring
    // edge midpoints (46447D-464519), indexed straight off the arrays.
    for (fan_index = 0; fan_index < 4; ++fan_index) {
        const int next = (fan_index + 1) & 3;
        edge_vertices[next * 4].x = land_vertices[fan_index * 3].x;
        edge_vertices[next * 4].y = land_vertices[fan_index * 3].y;
        edge_vertices[next * 4 + 1].x =
            (land_vertices[fan_index * 3 + 1].x + land_vertices[fan_index * 3 + 2].x) >> 1;
        edge_vertices[next * 4 + 1].y =
            (land_vertices[fan_index * 3 + 1].y + land_vertices[fan_index * 3 + 2].y) >> 1;
        edge_vertices[next * 4 + 2].x = land_vertices[fan_index * 3 + 2].x;
        edge_vertices[next * 4 + 2].y = land_vertices[fan_index * 3 + 2].y;
        edge_vertices[next * 4 + 3].x =
            (land_vertices[next * 3 + 2].x + land_vertices[next * 3 + 1].x) >> 1;
        edge_vertices[next * 4 + 3].y =
            (land_vertices[next * 3 + 2].y + land_vertices[next * 3 + 1].y) >> 1;
    }

    // THE OCEAN PASS: per corner, four sub-vertices at the tiles that meet
    // there, shaded through alt_get_ocean_detail (sites 4/5/6) and then
    // the ocean wireframe fill. The image's per-corner shade run lives at
    // 0x7F6644 and its vertices at 0x7D3AF0. Shades, vertices and UVs are
    // indexed [corner * 4 + sub] (one shared byte offset in the image,
    // 0x46456D..0x4645E7).
    if ((a6 & 0x2000000) == 0) {
        for (iVar5 = 0; iVar5 < 4; iVar5++) {
            if (local_18 != 0 || coastal_mask[iVar5] != 0) {
                for (int sub = 0; sub < 4; sub++) {
                    OceanCornerShades[iVar5 * 4 + sub] = 0;
                    const int direction = (sub + iVar5 - 2) & 3;
                    const int dx = CornerOffsetX[iVar5][direction] * local_78;
                    OceanCornerVerts[iVar5 * 4 + sub].x = dx + a9;
                    OceanCornerVerts[iVar5 * 4 + sub].y =
                        CornerOffsetY[iVar5][direction] * local_98 + a10;
                    // 0x4645BD reads the shade before 0x4645C4/CA read the
                    // UV pair: the UV copy follows the call.
                    OceanCornerShades[iVar5 * 4 + sub] =
                        OceanDetailShade[alt_get_ocean_detail(a7, a8, iVar5,
                                                              sub)];
                    ocean_uv[iVar5 * 4 + sub].x =
                        TerrainLandmarkStorageWindowData
                            .ocean_corner_uvs[iVar5 * 4 + sub].x;
                    ocean_uv[iVar5 * 4 + sub].y =
                        TerrainLandmarkStorageWindowData
                            .ocean_corner_uvs[iVar5 * 4 + sub].y;
                }
                if (local_18 != 0 && local_20 == 0) {
                    // 0x46460C: jge against 0x10, then four separate
                    // subtractions of the same register (no loop).
                    if (OceanCornerShades[iVar5 * 4 + 0] >= 0x10 ||
                        OceanCornerShades[iVar5 * 4 + 1] >= 0x10 ||
                        OceanCornerShades[iVar5 * 4 + 2] >= 0x10 ||
                        OceanCornerShades[iVar5 * 4 + 3] >= 0x10) {
                        // [1] before [0] (sg r108): the image's loads/stores at
                        // 0x46462D-0x464655 follow (892 -> 830).
                        ocean_zvals[1] = OceanCornerShades[iVar5 * 4 + 1] - 0x10;
                        ocean_zvals[0] = OceanCornerShades[iVar5 * 4 + 0] - 0x10;
                        ocean_zvals[2] = OceanCornerShades[iVar5 * 4 + 2] - 0x10;
                        ocean_zvals[3] = OceanCornerShades[iVar5 * 4 + 3] - 0x10;
                        // 0x46468B pushes the literal 0x41: no shade select
                        // on this path.
                        if (local_1c != 0) {
                            g_OCEAN_TEXTURES[1].draw(
                                buffer, OceanCornerVerts + iVar5 * 4,
                                ocean_zvals, 4, ocean_uv + iVar5 * 4);
                        } else {
                            g_OCEAN_TEXTURES[1].draw(
                                buffer, OceanCornerVerts + iVar5 * 4,
                                ocean_zvals, 4, ocean_uv + iVar5 * 4, 0x41);
                        }
                    }
                    g_OCEAN_TEXTURES[0].draw2(
                        buffer, OceanCornerVerts + iVar5 * 4,
                        OceanCornerShades + iVar5 * 4, 4,
                        ocean_uv + iVar5 * 4, 0x10,
                        local_1c != 0 ? -1 : 0x41);
                }
            }
        }
    }
    if (local_18 != 0 && local_20 != 0) {
        buffer->poly(MapCornerScratch, 4, 0xbe);
        TextureLightFloor = 0xffffff00;
        TextureLightCeiling = 0x100;
        return 1;
    }

    // THE LANDMARK OVERLAYS (sites 7-10): one quad per family, receiver
    // index from the sequence-indexed table, vertices from the corner
    // scratch the per-triangle loop filled. 0x46479D/0x464918/0x464A55
    // sign-extend the texture byte and compare the dword with -1; mount
    // and mesa re-read it at the draw, the crater keeps it in ebx.
    // OPEN (w2b r64): ours narrows the mount/mesa tests to `cmp dl, 0xff` and
    // reuses dl at the draw. (int)/(short) casts and `-1 !=` change nothing;
    // assigning the byte to an int local gives the image's `movsx; cmp r, -1`
    // but the draw then reuses the local instead of re-reading (fe 1227/1238).
    // r65: no global or pointer store sits between test and draw in the image
    // (only frame stores; no call). An int-returning inline helper (by
    // reference, pointer, value, or a BOOL test) still narrows (fe 1332); a
    // block-scoped `const int texture` around both bodies gives the movsx
    // compare but reuses it at the draw (fe 1355). Downstream (tmp1696, the
    // mesa `(rotation - 2) & 3` index, image esi, ours ecx): ours holds a
    // const-0 web in ebx across the mesa and crater blocks (`xor ebx, ebx`,
    // 0x464BD0) where the image zeroes eax locally and keeps the crater's
    // texture in ebx.
    // WORKAROUND(volatile): the mount and mesa texture tests read the byte through a volatile
    // lvalue. The image sign-extends and re-reads it at each draw (0x46479D/0x4647AE,
    // 0x4648A2/0x4648D4, 0x464918/0x464929); a plain read is narrowed to `cmp dl, 0xff`,
    // dl is reused at the draw, the draw arms' first pushes head-merge above the `je`
    // and the else arm folds local_94 == 0 into the index. With it the arms are the
    // image's (fe 806 -> 801; sg r108). The int locals give the image's movsx / cmp eax,-1 (em r15).
    int mount_texture;
    if (local_70 == 0 && (local_34c & 2) != 0 && local_94 >= 0 &&
        (mount_texture = *(volatile signed char *)&TerrainLandmarkStorageWindowData.mount_planet[local_94].texture) != -1) {
        const int rotation =
            TerrainLandmarkStorageWindowData.mount_planet[local_94].rotation;
        // Grouped as in the Mac twin (0x13FE04-0x13FEB0): the four corner copies, then the
        // four heights, with the indices written rotation + k. That keeps the four index
        // temporaries live together, so they take ecx/edx/esi/eax as in the image
        // (0x4647d5 lea edx, 0x464802 lea esi; em r22).
        quad[0].x = MapCornerScratch[rotation & 3].x;
        quad[0].y = MapCornerScratch[rotation & 3].y;
        quad[1].x = MapCornerScratch[(rotation + 1) & 3].x;
        quad[1].y = MapCornerScratch[(rotation + 1) & 3].y;
        quad[2].x = MapCornerScratch[(rotation + 2) & 3].x;
        quad[2].y = MapCornerScratch[(rotation + 2) & 3].y;
        quad[3].x = MapCornerScratch[(rotation + 3) & 3].x;
        quad[3].y = MapCornerScratch[(rotation + 3) & 3].y;
        quad_z[0] = local_b8[rotation & 3];
        quad_z[1] = local_b8[(rotation + 1) & 3];
        quad_z[2] = local_b8[(rotation + 2) & 3];
        quad_z[3] = local_b8[(rotation + 3) & 3];
        overlay_uv[0].x = 0;
        overlay_uv[0].y = 0;
        overlay_uv[1].x = 0x37;
        overlay_uv[1].y = 0;
        overlay_uv[2].x = 0x37;
        overlay_uv[2].y = 0x37;
        overlay_uv[3].x = 0;
        overlay_uv[3].y = 0x37;
        // 0x464888: the draw_trans call is the fall-through block.
        // WORKAROUND(decl): inferred from the image (sg r20): the draw_color_key arm keeps the
        // `[edi*2]` index (0x4648D4). Against a literal 0 VC6 folds
        // local_94 == 0 into that arm's index (`[<r>]`, probes in any
        // spelling: != 0, (unsigned), address-taken, global); against a value
        // known zero only from the enclosing `local_70 == 0` test it does not,
        // and still compares with the zero register. The Mac twin compares
        // with a literal 0 (0x13FEE0), so the original operand is unknown.
        if (local_94 != local_70) {
            g_MOUNT_PLANET_TEXTURES[TerrainLandmarkStorageWindowData
                                        .mount_planet[local_94].texture]
                .draw_trans(buffer, quad, quad_z, 4, overlay_uv);
        } else {
            g_MOUNT_PLANET_TEXTURES[TerrainLandmarkStorageWindowData
                                        .mount_planet[local_94].texture]
                .draw_color_key(buffer, quad, 4, overlay_uv);
        }
    }
    int mesa_texture;
    if ((local_34c & 0x100) != 0 && local_70 == 0 && local_94 >= 0 &&
        (mesa_texture = *(volatile signed char *)&TerrainLandmarkStorageWindowData.sunny_mesa[local_94].texture) != -1) {
        const int rotation =
            TerrainLandmarkStorageWindowData.sunny_mesa[local_94].rotation;
        // Grouped as in the Mac twin (0x13FE04-0x13FEB0): the four corner copies, then the
        // four heights, with the indices written rotation + k. That keeps the four index
        // temporaries live together, so they take ecx/edx/esi/eax as in the image
        // (0x4647d5 lea edx, 0x464802 lea esi; em r22).
        quad[0].x = MapCornerScratch[rotation & 3].x;
        quad[0].y = MapCornerScratch[rotation & 3].y;
        quad[1].x = MapCornerScratch[(rotation + 1) & 3].x;
        quad[1].y = MapCornerScratch[(rotation + 1) & 3].y;
        quad[2].x = MapCornerScratch[(rotation + 2) & 3].x;
        quad[2].y = MapCornerScratch[(rotation + 2) & 3].y;
        quad[3].x = MapCornerScratch[(rotation + 3) & 3].x;
        quad[3].y = MapCornerScratch[(rotation + 3) & 3].y;
        quad_z[0] = local_b8[rotation & 3];
        quad_z[1] = local_b8[(rotation + 1) & 3];
        quad_z[2] = local_b8[(rotation + 2) & 3];
        quad_z[3] = local_b8[(rotation + 3) & 3];
        // Mac store order (0x140034-0x140054); it gives the image's mesa stores and
        // local 0x37/zero registers (0x4649BB-0x4649F5; em r22).
        overlay_uv[1].x = 0;
        overlay_uv[1].y = 0;
        overlay_uv[2].x = 0x37;
        overlay_uv[2].y = 0;
        overlay_uv[3].x = 0x37;
        overlay_uv[3].y = 0x37;
        overlay_uv[0].x = 0;
        overlay_uv[0].y = 0x37;
        g_SUNNY_MESA_TEXTURES[TerrainLandmarkStorageWindowData
                                  .sunny_mesa[local_94].texture]
            .draw_trans(buffer, quad, quad_z, 4, overlay_uv);
    }
    if ((local_34c & 1) != 0 && local_70 == 0 && local_94 >= 0) {
        const int texture =
            TerrainLandmarkStorageWindowData.garland_crater[local_94].texture;
        if (texture != -1) {
            const int rotation = TerrainLandmarkStorageWindowData
                                     .garland_crater[local_94].rotation;
            // Mac grouping as in the mount and mesa blocks (Mac 0x1400CC-0x140178).
            quad[0].x = MapCornerScratch[rotation & 3].x;
            quad[0].y = MapCornerScratch[rotation & 3].y;
            quad[1].x = MapCornerScratch[(rotation + 1) & 3].x;
            quad[1].y = MapCornerScratch[(rotation + 1) & 3].y;
            quad[2].x = MapCornerScratch[(rotation + 2) & 3].x;
            quad[2].y = MapCornerScratch[(rotation + 2) & 3].y;
            quad[3].x = MapCornerScratch[(rotation + 3) & 3].x;
            quad[3].y = MapCornerScratch[(rotation + 3) & 3].y;
            quad_z[0] = local_b8[rotation & 3];
            quad_z[1] = local_b8[(rotation + 1) & 3];
            quad_z[2] = local_b8[(rotation + 2) & 3];
            quad_z[3] = local_b8[(rotation + 3) & 3];
            overlay_uv[1].x = 0;
            overlay_uv[1].y = 0;
            overlay_uv[2].x = 0x37;
            overlay_uv[2].y = 0;
            overlay_uv[3].x = 0x37;
            overlay_uv[3].y = 0x37;
            overlay_uv[0].x = 0;
            overlay_uv[0].y = 0x37;
            g_GARLAND_CRATER_TEXTURES[texture].draw_trans(
                buffer, quad, quad_z, 4, overlay_uv);
        }
    }

    // THE VIEW BORDER LINES: with the show-grid preference or the
    // overlay flag, the tile outline is drawn 0x25/0xbe between this
    // tile's corners and its west/north neighbours' (site: Buffer::line
    // at 0x464CB3). The image re-indexes this tile from a8/local_14 each
    // time (0x464B8B, 0x464C67) and masks altitude as a dword.
    if ((((GameDataStateStorage.fields_.game_preferences_ & 0x100) != 0 &&
          local_20 == 0) ||
         (a6 & 0x4000000) != 0) &&
        ((MapTiles[MapLongitude * a8 + local_14].climate & ~0x1F) >= 0x60 ||
         local_20 != 0 ||
         (GameDataStateStorage.fields_.game_more_preferences_ & 0x800000) != 0)) {
        iVar5 = wrap_map_x(a7 - 1);
        for (int edge = 0; edge < 2; edge++) {
            iVar19 = a8 - 1;
            if (iVar19 >= 0 && iVar19 < MapLatitudeBounds && iVar5 >= 0 &&
                iVar5 < MapLongitudeBounds) {
                const int altitude =
                    MapTiles[MapLongitude * iVar19 + (iVar5 >> 1)].climate &
                    ~0x1F;
                if (altitude >= 0x60 || local_20 != 0 ||
                    (GameDataStateStorage.fields_.game_more_preferences_ &
                     0x800000) != 0) {
                    // 0x464C62 re-tests the neighbour before the centre;
                    // spelled `0x60 > altitude`, the outer test's mirror
                    // (`altitude < 0x60`) is jump-threaded away, and
                    // assigning 0x25 first keeps MapLongitude in a register
                    // through the centre index (the forest reload, 0x464FCC).
                    if (0x60 > altitude ||
                        (MapTiles[MapLongitude * a8 + local_14].climate &
                         ~0x1F) < 0x60) {
                        uVar15 = 0xbe;
                    } else {
                        uVar15 = 0x25;
                    }
                    buffer->line(MapCornerScratch[edge].x,
                                 MapCornerScratch[edge].y,
                                 MapCornerScratch[(edge + 1) & 3].x,
                                 MapCornerScratch[(edge + 1) & 3].y, uVar15);
                }
            }
            iVar5 = wrap_map_x(iVar5 + 2);
        }
    }
    const int cursor = ConsoleGlobal.cursor_history_index_;
    if ((a7 == ConsoleGlobal.cursor_history_x_[cursor] &&
        a8 == ConsoleGlobal.cursor_history_y_[cursor]) != 0) {
        // Named index as above (0x464CFB, 0x464D07); a7/a8 first gives the image's load order.
        for (iVar5 = 0; iVar5 < 4; iVar5++) {
            MapCornerCopy[iVar5] = MapCornerScratch[iVar5];
        }
    }
    // Order against the image: it computes and stores a9 first (0x464D23-0x464D42).
    // Writing a10 first gives the image's register tie for the two webs passed to
    // the draw calls below (a9 in esi, a10 in edi, e.g. 0x465E1D); fe 1087 -> 1002.
    a10 = a10 - (local_44 + local_78);
    a9 = a9 - local_78 * 2;
    // 0x464D45: the positive-scale block is the fall-through.
    if (MapWinCaptionScale > 0) {
        Sprite::set_global_scale(MapWinCaptionScale, MapWinCaptionDivisor);
    } else {
        Sprite::set_global_scale(a3 + 0x10, 0x10);
    }

    // THE LANDMARK RESOURCE SPRITE (site 21).
    if ((a6 & 0x200) != 0 && local_70 == 0) {
        uVar12 = MapTiles[MapLongitude * a8 + local_14].visible[0];
        if ((uVar12 & 0x80000008) == 8) {
            g_TER1_LANDMARK_RESOURCE_SPRITES[4].draw(
                buffer, a9, a10);
        } else if ((uVar12 & 0x80000400) == 0x400) {
            g_TER1_LANDMARK_RESOURCE_SPRITES[5].draw(
                buffer, a9, a10);
        }
    }

    // THE JUNGLE OVERLAY (site 11), gated by base radius, unworked and
    // unexplored-clear. The corner mask loop lands in the dead a5
    // parameter slot; the receiver indexes with the EARLIER 8-neighbour
    // base mask (see the header note).
    if (local_30 != 0 && local_18 == 0 && local_70 == 0) {
        a5 = 0;  // the image's dead-slot mask
        for (int k = 0; k < 4; k++) {
            int nx = wrap_map_x(RiverStepX[k] + a7);
            const int ny = RiverStepY[k] + a8;
            if (ny >= 0 && ny < MapLatitudeBounds && nx >= 0 &&
                nx < MapLongitudeBounds) {
                Map *const ntile = &MapTiles[MapLongitude * ny + (nx >> 1)];
                if ((ntile->visible[0] & 0x80000004) == 4 &&
                    (ntile->climate & ~0x1F) >= 0x60) {
                    a5 |= 1 << k;
                }
            }
        }
        TextureRasterKey = 9;
        uVar12 = LandMoistureTable[local_2c][1];
        for (int e = 0; e < 4; e++) {
            overlay_uv[e].x = LandCornerUVs[(uVar12 & 3) * 3 + 1].x;
            overlay_uv[e].y = LandCornerUVs[(uVar12 & 3) * 3 + 1].y;
            uVar12++;
        }
        g_JUNGLE_LAND_TEXTURES[LandMoistureTable[local_2c][0]].draw_color_key(
            buffer, MapCornerScratch, 4, overlay_uv);
    }

    // 0x464F1B: both the forest and the fungus overlay are skipped as a
    // pair when local_20 is set.
    if (local_20 == 0) {
        // THE FOREST OVERLAY (site 12): receiver = the four-corner forest
        // mask collected afresh here.
        if ((local_24 & 0x200000) != 0 && (int)local_8c >= 3 &&
            (a6 & 1) != 0 && local_70 == 0) {
            uVar12 = 0;  // esi in the image
            for (int k = 0; k < 4; k++) {
                int nx = wrap_map_x(RiverStepX[k] + a7);
                const int ny = RiverStepY[k] + a8;
                if (ny >= 0 && ny < MapLatitudeBounds && nx >= 0 &&
                    nx < MapLongitudeBounds &&
                    (MapTiles[MapLongitude * ny + (nx >> 1)].bit &
                     0x200000) != 0) {
                    uVar12 |= 1u << k;
                }
            }
            overlay_uv[1].x = 0x37;
            overlay_uv[2].x = 0x37;
            overlay_uv[2].y = 0x37;
            overlay_uv[0].x = 0;
            overlay_uv[3].y = 0x37;
            overlay_uv[0].y = 0;
            overlay_uv[1].y = 0;
            overlay_uv[3].x = 0;
            TextureRasterKey = 9;
            g_FOREST_TEXTURES[uVar12].draw_trans(buffer, MapCornerScratch,
                                                 local_b8, 4, overlay_uv);
        }

        // THE FUNGUS OVERLAY (site 13): receiver row from the 8-neighbour
        // land-with-fungus mask, +15 for water. The shade uses worked state.
        if ((local_24 & 0x20) != 0 && (int)local_8c >= 2 && local_70 == 0 &&
            a3 > -10) {
            TextureRasterKey = 9;
            uVar12 = LandMoistureTable[local_40][1];
            for (int e = 0; e < 4; e++) {
                overlay_uv[e].x = LandCornerUVs[(uVar12 & 3) * 3 + 1].x;
                overlay_uv[e].y = LandCornerUVs[(uVar12 & 3) * 3 + 1].y;
                uVar12++;
            }
            g_FUNGUS_TEXTURES[LandMoistureTable[local_40][0] +
                              15 * (local_18 != 0)]
                .draw_color_key(buffer, MapCornerScratch, 4, overlay_uv,
                                local_1c != 0 ? -1 : 0x41);
        }
    }

    // THE TERRITORY BORDER (site 14): the per-corner faction bytes the
    // 8-neighbour walk collected, remapped through the shared table.
    if (territory_flag != 0 &&
        ((PlayersData[ConsoleGlobal.faction_id_].flags & 0x200) != 0 ||
         (MapTiles[MapLongitude * a8 + local_14].visibility &
          (1 << ConsoleGlobal.faction_id_)) != 0 ||
         (GameDataStateStorage.fields_.game_state_ & 0x80) != 0) &&
        local_20 == 0) {
        territory_faction =
            whose_territory(ConsoleGlobal.faction_id_, a7, a8, 0, 0);
        if ((int)territory_faction >= 0) {
            // 0x465185..0x46519F: byte 0 as an immediate, then bytes 1..9
            // (dwords at +1/+5, byte +9) from the zero register: a separate
            // [0] store and a 1..9 clear loop. The Mac twin agrees (0x140B58:
            // one store, the 1..8 run CodeWarrior unrolls, and the remainder
            // loop from 9 to 10, all into the 0x100-byte table at 0x7DC(r1),
            // 0x100 below coast_remap as here). A 0..9 loop stores
            // dword/dword/word at +0/+4/+8 instead.
            territory_mask[0] = 0;
            for (int clear = 1; clear < 10; clear++) {
                territory_mask[clear] = 0;
            }
            local_44 = 0;
            // Original 0x0046517B/0x004651B2 reload the map width/base
            // after whose_territory, then cache the center's region (+3).
            const uint32_t center_region = MapTiles[MapLongitude * a8 + local_14].region;
            for (int dir = 0; dir < 8; dir++) {
                iVar5 = wrap_map_x(VehMoveDeltaX[dir] + a7);
                iVar19 = VehMoveDeltaY[dir] + a8;
                if (iVar19 >= 0 && iVar19 < MapLatitudeBounds && iVar5 >= 0 &&
                    iVar5 < MapLongitudeBounds &&
                    ((MapTiles[MapLongitude * iVar19 + (iVar5 >> 1)]
                          .climate &
                      ~0x1F) < 0x60) ==
                        ((MapTiles[MapLongitude * a8 + local_14].climate &
                          ~0x1F) < 0x60) &&
                    MapTiles[MapLongitude * iVar19 + (iVar5 >> 1)].region ==
                        center_region) {
                    uVar12 = whose_territory(ConsoleGlobal.faction_id_, iVar5,
                                             iVar19, 0, 0);
                    if (territory_faction != uVar12) {
                        local_44 = 1;
                        cVar4 = (char)territory_faction;
                        if (((uint32_t)dir & 1) == 0) {
                            if (dir == 0) {
                                territory_mask[8] = cVar4 + 1;
                                territory_mask[2] = cVar4 + 1;
                            } else {
                                territory_mask[dir] = cVar4 + 1;
                                territory_mask[dir + 2] = cVar4 + 1;
                            }
                        }
                        territory_mask[dir + 1] = cVar4 + 1;
                    }
                }
            }
            if (local_44 != 0) {
                overlay_uv[1].x = 0x3b;
                overlay_uv[2].x = 0x3b;
                overlay_uv[2].y = 0x3b;
                overlay_uv[3].y = 0x3b;
                overlay_uv[0].x = 0;
                overlay_uv[0].y = 0;
                overlay_uv[1].y = 0;
                overlay_uv[3].x = 0;
                g_RAINFALL_SINGLE_TILE_TEXTURE.draw_mask_dest(
                    buffer, MapCornerScratch, territory_mask,
                    reinterpret_cast<uint8_t *>(TerritoryColorTables), 4,
                    overlay_uv);
            }
        }
    }

    // THE COAST OVERLAY (site 15): the 53-entry mask table per corner
    // code, blitted against the rainfall single-tile band.
    if (a3 > -8 && local_18 == 0) {
        for (int corner = 0; corner < 4; corner++) {
            uVar12 = (uint32_t)coastal_mask[corner];
            if (uVar12 != 0) {
                for (int i = 0; i < 0x35; i++) {
                    coast_remap[i] = CoastMaskTable[i][uVar12];
                    if (coast_remap[i] > 1) {
                        coast_remap[i] = TerrainCoastPalette[coast_remap[i] + 2];
                    }
                }
                if (uVar12 == 7 && ((a8 - a7) & 2) != 0) {
                    coast_remap[5] = 0;
                    // 0x4653C0: one dword store clears 0x0E..0x11.
                    *reinterpret_cast<uint32_t *>(coast_remap + 0xe) = 0;
                    // Three separate runs (0x4653CA/0x4653E6/0x465402),
                    // each reading the four published colors backward.
                    int shade;
                    for (shade = 0x12; shade <= 0x15; ++shade) {
                        coast_remap[shade] = TerrainCoastPalette[0x19 - shade];
                    }
                    for (shade = 0x16; shade <= 0x19; ++shade) {
                        coast_remap[shade] = TerrainCoastPalette[0x1d - shade];
                    }
                    for (shade = 0x1a; shade <= 0x1d; ++shade) {
                        coast_remap[shade] = TerrainCoastPalette[0x21 - shade];
                    }
                }
                // The image copies the mid-UV run for this corner field by
                // field (0x465425, not rep movsd) and passes the ocean
                // shade run as zvals.
                for (int e = 0; e < 4; e++) {
                    ocean_uv[corner * 4 + e].x = edge_uv[corner * 4 + e].x;
                    ocean_uv[corner * 4 + e].y = edge_uv[corner * 4 + e].y;
                }
                g_OCEAN_TEXTURES[0].draw_coast(
                    buffer, edge_vertices + corner * 4,
                    OceanCornerShades + corner * 4,
                    &g_RAINFALL_SINGLE_TILE_TEXTURES[0], coast_remap, 4,
                    ocean_uv + corner * 4, local_1c != 0 ? -1 : 0x41);
            }
        }
    }
    }

    // THE RIVER OVERLAYS (sites 16/17): the corner river mask the
    // diagonal walk collects selects the receiver row.
    if ((a6 & 0x400) != 0 &&
        (MapTiles[MapLongitude * a8 + local_14].bit & 0x80) != 0 &&
        local_18 == 0) {
        uVar12 = 0;  // ebx in the image
        for (int k = 0; k < 4; k++) {
            int nx = wrap_map_x(RiverStepX[k] + a7);
            const int ny = RiverStepY[k] + a8;
            if (ny >= 0 && ny < MapLatitudeBounds && nx >= 0 &&
                nx < MapLongitudeBounds &&
                (MapTiles[MapLongitude * ny + (nx >> 1)].bit & 0x80) != 0) {
                uVar12 |= 1u << k;
            }
        }
        overlay_uv[0].x = 0;
        overlay_uv[1].x = 0x37;
        overlay_uv[2].x = 0x37;
        overlay_uv[2].y = 0x37;
        overlay_uv[3].y = 0x37;
        overlay_uv[0].y = 0;
        overlay_uv[1].y = 0;
        overlay_uv[3].x = 0;
        TextureRasterKey = 9;
        g_RIVER_TEXTURES[uVar12].draw_trans_3(buffer, MapCornerScratch,
                                              local_b8, 4, overlay_uv,
                                              local_1c != 0 ? -1 : 0x41);
        if ((MapTiles[MapLongitude * a8 + local_14].bit & 0x200) != 0) {
            g_RIVER_TEXTURES[0].draw_trans_3(buffer, MapCornerScratch,
                                             local_b8, 4, overlay_uv,
                                             local_1c != 0 ? -1 : 0x41);
        }
    }

LAB_00465605:;
    // THE SENSOR SWEEP: the distance class between the map focus tile and
    // this tile (and each corner) decides whether the tile outline joins
    // the sweep display (Buffer::line at 0x465A3B). The image re-derives
    // the tile from MapLongitude * a8 + local_14 at every read in this
    // tail (0x465673, 0x4656B9, 0x4660B4, ...), never through `tile`.
    if (MapWinCaptionScale > 0) {
        Sprite::set_global_scale(MapWinCaptionScale, MapWinCaptionDivisor);
    } else {
        Sprite::set_global_scale(a3 + 0x10, 0x10);
    }
    if ((local_20 != 0 && skip_terrain == 0) ||
        (a4 >= 0 && (PlayersData[a4].flags & 0x200) == 0 &&
         (MapTiles[MapLongitude * a8 + local_14].visibility &
          (1 << a4)) == 0)) {
        goto LAB_00466c32;
    }
    if ((GameDataStateStorage.fields_.game_preferences_ & 0x200) != 0 && local_20 == 0) {
        uVar12 = MapTiles[MapLongitude * a8 + local_14].val3 & 7;
        // 0x4656D5: the image keeps the dead `< 0` clamp on the masked
        // owner (`and ebx, 7; jge`).
        if ((int)uVar12 < 0) {
            uVar12 = 0;
        }
        if (a4 >= 0 && (int)uVar12 != a4 &&
            (PlayersData[a4].diplo_treaties[uVar12] & 8) == 0) {
            uVar12 = 0;
        }
        // 0x4656FF-0x46580E: a sign expansion that evaluates its argument
        // (an inlined vector_dist against the focus tile) once per arm.
        local_44 = (vector_dist(a7, a8, MapFocusX, MapFocusY) <= 2) + (int)uVar12 > 0
            ? 1
            : ((vector_dist(a7, a8, MapFocusX, MapFocusY) <= 2) + (int)uVar12 < 0
                   ? -1
                   : 0);
        // 0x465A49: the image tests the memory-resident counter (`inc; store;
        // dec; cmp 4`) and walks RiverStepX/Y with a separate 0-based index,
        // strength-reduced into the byte offset at [ebp-0x28].
        // The neighbour's owner reuses the dead a5 home (slot membership:
        // the image keeps it at [ebp+0x18] with a5's other roles).
        local_30 = 1;
        iVar7 = 0;
        do {
            iVar5 = wrap_map_x(RiverStepX[iVar7] + a7);
            local_34b = RiverStepY[iVar7] + a8;
            if (on_map(iVar5, (int)local_34b)) {
                a5 = MapTiles[MapLongitude * (int)local_34b + (iVar5 >> 1)].val3 & 7;
                if (a5 < 0) {
                    a5 = 0;
                }
                if (a4 >= 0 && a5 != a4 &&
                    (PlayersData[a4].diplo_treaties[a5] & 8) == 0) {
                    a5 = 0;
                }
                uVar12 = (vector_dist(iVar5, (int)local_34b, MapFocusX, MapFocusY) <= 2) +
                                 a5 > 0
                    ? 1
                    : ((vector_dist(iVar5, (int)local_34b, MapFocusX, MapFocusY) <= 2) +
                               a5 < 0
                           ? -1
                           : 0);
                if (uVar12 != local_44) {
                    buffer->line(
                        MapCornerScratch[local_30 & 3].x,
                        MapCornerScratch[local_30 & 3].y,
                        MapCornerScratch[(local_30 + 1) & 3].x,
                        MapCornerScratch[(local_30 + 1) & 3].y, 0xf9);
                }
            }
            iVar7++;
        } while (++local_30 - 1 < 4);
    }

    // THE KELP FARM SPRITE (site 22).
    if ((a6 & 1) != 0 && (local_24 & 0x8000) != 0 && local_18 != 0) {
        g_TER1_KELP_FARM_SPRITE.draw(
            buffer, a9, a10);
    }

    // THE BASE/ROAD/MAGTUBE PASS (sites 18-20 and the sensor-array
    // highlight): base_at's visibility first, then the eight neighbours'
    // road bits pick the edge receivers.
    // The flag is tested from a6 itself: testing local_30 lets VC6 thread the
    // later re-tests on the skip path (blocks 783 -> 786); the image re-tests
    // memory at 0x465DA9 and 0x465F14 (address-taken: reloaded after calls).
    local_30 = a6 & 0x20;
    if ((a6 & 0x20) != 0) {
        local_88 = base_at(a7, a8);
        if (local_88 >= 0 && a4 >= 0 &&
            Bases[local_88].faction_id_current != a4 &&
            (Bases[local_88].visibility & (1 << a4)) == 0) {
            local_88 = -1;
        }
        if (local_18 == 0 && ((local_24 & 4) != 0 || local_88 >= 0)) {
            // 0x465B29: a dword flag in the image ([ebp+0x28]), zeroed only
            // after the magtube bit test fails.
            if (((local_24 & 8) != 0) || (local_a0 = 0, local_88 >= 0)) {
                local_a0 = 1;
            }
            local_94 = 0;
            // The magtube flag is not local_2c: the image keeps local_2c's
            // corner-mask role with tile_bit2_ptr and this flag elsewhere.
            int magtube_drawn = 0;
            {
                int k = 0;
                do {
                    iVar5 = wrap_map_x(VehMoveDeltaX[k] + a7);
                    local_34b = VehMoveDeltaY[k] + a8;
                    if (on_map(iVar5, (int)local_34b)) {
                        iVar19 = MapLongitude * (int)local_34b + (iVar5 >> 1);
                        road_neighbor = &MapTiles[iVar19];
                        if ((road_neighbor->climate & ~0x1F) >= 0x60) {
                            // 0x465BD8: the signed `% 8` edge index is
                            // formed before the tile bits are read.
                            iVar13 = (k + 2) % 8;
                            // 0x465BFF: one [+0xC + 4*a4] read; faction 0
                            // reads the landmark word visible[0].
                            if (a4 >= 0) {
                                local_44 = MapTiles[iVar19].visible[a4];
                            } else {
                                local_44 = road_neighbor->bit;
                            }
                            iVar5 = base_at(iVar5, (int)local_34b);
                            if (iVar5 >= 0 && a4 >= 0 &&
                                Bases[iVar5].faction_id_current != a4 &&
                                (Bases[iVar5].visibility & (1 << a4)) == 0) {
                                iVar5 = -1;
                            }
                            if (((local_44 & 4) != 0) || iVar5 >= 0) {
                                local_94 = 1;
                                overlay_uv[0].x = 0;
                                overlay_uv[0].y = 0;
                                overlay_uv[1].x = 0x37;
                                overlay_uv[1].y = 0;
                                overlay_uv[2].x = 0x37;
                                overlay_uv[2].y = 0x37;
                                overlay_uv[3].x = 0;
                                overlay_uv[3].y = 0x37;
                                if (local_a0 != 0 &&
                                    (((local_44 & 8) != 0) || iVar5 >= 0)) {
                                    g_MAGTUBE_TEXTURES[iVar13 + 1].draw_trans(
                                        buffer, MapCornerScratch, local_b8, 4,
                                        overlay_uv);
                                    magtube_drawn = 1;
                                } else {
                                    g_ROAD_TEXTURES[iVar13 + 1].draw_trans(
                                        buffer, MapCornerScratch, local_b8, 4,
                                        overlay_uv);
                                }
                            }
                        }
                    }
                    k = k + 1;
                } while (k < 8);
            }
            if (local_88 < 0 &&
                ((local_a0 != 0 && magtube_drawn == 0) || local_94 == 0)) {
                overlay_uv[0].x = 0;
                overlay_uv[0].y = 0;
                overlay_uv[1].x = 0x37;
                overlay_uv[1].y = 0;
                overlay_uv[2].x = 0x37;
                overlay_uv[2].y = 0x37;
                overlay_uv[3].x = 0;
                overlay_uv[3].y = 0x37;
                // 0x465D62: the receiver test repeats both halves.
                if (local_a0 != 0 && magtube_drawn == 0) {
                    g_MAGTUBE_TEXTURES[0].draw_trans(
                        buffer, MapCornerScratch, local_b8, 4, overlay_uv);
                } else {
                    g_ROAD_TEXTURES[0].draw_trans(
                        buffer, MapCornerScratch, local_b8, 4, overlay_uv);
                }
            }
        }
    }
    if ((local_30 != 0 && (local_24 & 0x8000) != 0 && -8 < a3) ||
        (a6 & 0x1000) != 0) {
        crop_diff = crop_yield(territory_faction, 0xffffffff, a7, a8, 0);
    }

    // THE BONUS/RESOURCE SPRITES (sites 23/24). The image keeps a6 & 0x200
    // in a dword ([ebp+0x2c], 0x465DE9) and re-tests it at 0x466439.
    local_a8 = a6 & 0x200;
    if (local_a8 != 0) {
        iVar5 = bonus_at(a7, a8, 0);
        if (iVar5 != 0 && -8 < a3) {
            if (iVar5 == 4) {
                g_TER1_LANDMARK_RESOURCE_SPRITES
                    [4 + (local_18 != 0)]
                        .draw(buffer, a9, a10);
            } else {
                // 0x465E61: index*11 once, scaled by four in the key load
                // and the receiver, as the keyed Sprite::draw inline gives;
                // no keyed draw_dest overload is known, so the receiver is
                // named once.
                Sprite *const resource = &g_TER1_SEA_LAND_RESOURCE_SPRITES
                    [(((local_14 + a8 & 1U) - 4) +
                      ((uint32_t)(local_18 != 0) + iVar5 * 2) * 2)];
                resource->draw_dest(buffer, resource->transparent_index(),
                                    a9, a10, ShadowColorTable);
            }
        }
    }
    // THE IMPROVEMENT SPRITES (sites 25-35), each gated by its tile flag;
    // receivers are the g_TER1_* band in flag order. Two blocks: the image
    // re-tests the flag at 0x465F14.
    if (local_30 != 0) {
        if ((local_24 & 0x800) != 0 && -8 < a3 && local_18 == 0) {
            g_TER1_BUNKER_SPRITE.draw(
                buffer, a9, a10);
        }
        if ((local_24 & 0x40000) != 0 && -8 < a3 && local_18 == 0) {
            g_TER1_AIRBASE_SPRITE.draw(
                buffer, a9,
                a10);
        }
        if ((local_24 & 0x80000000) != 0 && -8 < a3) {
            g_TER1_SENSOR_ARRAY_SPRITE.draw_dest(
                buffer, g_TER1_SENSOR_ARRAY_SPRITE.transparent_index(),
                a9, a10, ShadowColorTable);
        }
    }
    if (local_30 != 0) {
        // 0x465F29: the farm flag is kept ([ebp+0x14]) for the enricher
        // overlay test at 0x46610C.
        local_9c = local_24 & 0x8000;
        if (local_9c != 0 && -8 < a3 && local_18 == 0) {
            if ((local_24 & 0x80000) != 0) {
                iVar5 = range(crop_diff - 1, 0, 3);
                g_TER1_SOIL_ENRICHER_SPRITES[iVar5].draw(
                    buffer,
                    a9, a10);
            } else {
                iVar5 = range(crop_diff - 1, 0, 3);
                g_TER1_FARM_SPRITES[iVar5].draw(
                    buffer, a9, a10);
            }
        }
        if ((local_24 & 0x10) != 0 && -8 < a3) {
            if (local_18 != 0) {
                if (ExpansionEnabled != 0 || (int)local_8c == 2) {
                    g_TER1_MINING_PLATFORM_SPRITE.draw(
                        buffer,
                        a9,
                        a10);
                }
            } else {
                g_TER1_MINE_SPRITE.draw(
                    buffer, a9,
                    a10);
            }
        }
        if ((local_24 & 0x40) != 0 && -8 < a3) {
            if (local_18 != 0) {
                if (ExpansionEnabled != 0 || (int)local_8c == 2) {
                    g_TER1_TIDAL_HARNESS_SPRITE.draw(
                        buffer,
                        a9,
                        a10);
                }
            } else {
                g_TER1_SOLAR_COLLECTOR_SPRITE.draw(
                    buffer,
                    a9,
                    a10);
            }
        }
        if ((local_24 & 0x400000) != 0 && -8 < a3) {
            g_TER1_CONDENSER_SPRITE.draw(
                buffer, a9,
                a10);
        }
        if ((local_24 & 0x800000) != 0 && -8 < a3) {
            g_TER1_ECHELON_MIRROR_SPRITE.draw(
                buffer, a9, a10);
        }
        if ((local_24 & 0x1000000) != 0 && -8 < a3) {
            if ((MapTiles[MapLongitude * a8 + local_14].visible[0] & 0x80001000) ==
                0x1000) {
                g_TER1_BOREHOLE_CLUSTER_SPRITE.draw(
                    buffer, a9, a10);
            } else {
                g_TER1_BOREHOLE_SPRITE.draw(
                    buffer, a9,
                    a10);
            }
        }
        if (local_9c != 0 && -8 < a3 && local_18 == 0 && crop_diff >= 5 &&
            (local_24 & 0x80000) != 0) {
            g_TER1_SOIL_ENRICHER_SPRITES[0].draw(
                buffer, a9, a10);
        }
        uVar12 = MapTiles[MapLongitude * a8 + local_14].visible[0];
        if ((uVar12 & 0x80002000) == 0x2000) {
            // 0x466179: each arm shifts the code byte itself. Mac twin
            // (0x142048..0x1420A0): the shifted code is compared and each
            // arm draws its own sprite (no shared draw).
            if (((int)uVar12 >> 0x18) < 2) {
                g_TER1_MANIFOLD_NEXUS_SPRITES[(int)uVar12 >> 0x18].draw(
                    buffer, a9, a10);
            } else if (((int)uVar12 >> 0x18) > 4) {
                g_TER1_MANIFOLD_NEXUS_SPRITES[((int)uVar12 >> 0x18) - 3].draw(
                    buffer, a9, a10);
            }
        }
        // 0x4661F8-0x4663CA: every arm draws its own constant receiver
        // (tail-merged calls), not one through a selected pointer.
        uVar12 = MapTiles[MapLongitude * a8 + local_14].visible[0];
        if ((uVar12 & 0x80004000) == 0x4000 && ExpansionEnabled != 0) {
            uVar16b = uVar12 & 0xff000000;
            if (uVar16b == 0) {
                if (goody_at(a7, a8) != 0) {
                    g_TER1WRECK_UNITY_WRECKAGE_SPRITES[0].draw(
                        buffer,
                        a9, a10);
                } else {
                    g_TER1WRECK_UNITY_WRECKAGE_ALT_SPRITES[0].draw(
                        buffer,
                        a9, a10);
                }
            } else if ((int)uVar16b < 0x8000000) {
                g_TER1WRECK_UNITY_WRECKAGE_SPRITES[(int)uVar12 >> 0x18].draw(
                    buffer,
                    a9, a10);
            } else if (uVar16b == 0x8000000) {
                if (goody_at(a7, a8) != 0) {
                    g_TER1WRECK_UNITY_WRECKAGE_SPRITES[8].draw(
                        buffer,
                        a9, a10);
                } else {
                    g_TER1WRECK_UNITY_WRECKAGE_ALT_SPRITES[1].draw(
                        buffer,
                        a9, a10);
                }
            } else if (uVar16b == 0xa000000) {
                if (goody_at(a7, a8) != 0) {
                    g_TER1WRECK_UNITY_WRECKAGE_SPRITES[9].draw(
                        buffer,
                        a9, a10);
                } else {
                    g_TER1WRECK_UNITY_WRECKAGE_ALT_SPRITES[2].draw(
                        buffer,
                        a9, a10);
                }
            } else if (uVar16b == 0xc000000) {
                g_TER1WRECK_UNITY_WRECKAGE_SPRITES[10].draw(
                    buffer,
                    a9, a10);
            } else if (uVar16b == 0xf000000) {
                g_TER1WRECK_UNITY_WRECKAGE_SPRITES[11].draw(
                    buffer,
                    a9, a10);
            } else if (uVar16b == 0x10000000) {
                g_TER1WRECK_UNITY_WRECKAGE_SPRITES[12].draw(
                    buffer,
                    a9, a10);
            } else if (uVar16b == 0x13000000) {
                if (goody_at(a7, a8) != 0) {
                    g_TER1WRECK_UNITY_WRECKAGE_SPRITES[13].draw(
                        buffer,
                        a9, a10);
                } else {
                    g_TER1WRECK_UNITY_WRECKAGE_ALT_SPRITES[3].draw(
                        buffer,
                        a9, a10);
                }
            } else if (uVar16b == 0x14000000) {
                g_TER1WRECK_UNITY_WRECKAGE_SPRITES[14].draw(
                    buffer,
                    a9, a10);
            }
        }
        uVar12 = MapTiles[MapLongitude * a8 + local_14].visible[0];
        if ((uVar12 & 0x80008000) == 0x8000 && ExpansionEnabled != 0 &&
            (int)(uVar12 & 0xff000000) < 0x6000000) {
            g_FOSSIL_FIELD_RIDGE_SPRITES[(int)uVar12 >> 0x18].draw(
                buffer, a9, a10);
        }
    }

    // THE POD/MONOLITH/GRID OVERLAYS (sites 38-41).
    if (local_a8 != 0 && -8 < a3) {
        if (goody_at(a7, a8) != 0) {
            uVar12 = MapTiles[MapLongitude * a8 + local_14].visible[0];
            if ((uVar12 & 0x80004000) != 0x4000 ||
                ((uVar12 = uVar12 & 0xff000000, uVar12 != 0 &&
                  uVar12 != 0x8000000) &&
                 (uVar12 != 0xa000000 && uVar12 != 0x13000000))) {
                g_TER1_UNITY_POD_SPRITES
                    [local_18 + ((int)(a7 * 7 + a8 * 5) % 3) * 2]
                        .draw(buffer, a9, a10);
            }
        }
        if ((MapTiles[MapLongitude * a8 + local_14].bit & 0x2000) != 0) {
            g_TER1_MONOLITH_SPRITE.draw_dest(
                buffer, g_TER1_MONOLITH_SPRITE.transparent_index(), a9,
                a10, ShadowColorTable);
        }
    }
    if (local_18 == 0) {
        // 0x466543: a6 & 8 is kept ([ebp+8]) for the corner test below.
        local_a4 = a6 & 8;
        if (local_a4 != 0) {
            const int climate = MapTiles[MapLongitude * a8 + local_14].climate & 7;
            g_TER1_WHITE_ORG_YEL_TILE_SPRITES[local_90 + climate * 2].draw(
                buffer, a9, a10);
        }
        if (local_20 == 0 && (a6 & 0x10) != 0) {
            // 0x4665BA: the rainfall bits are read before local_90 moves.
            iVar5 = (MapTiles[MapLongitude * a8 + local_14].climate >> 3) & 3;
            if (local_90 != 0 && local_a4 != 0) {
                local_90 = local_90 + 1;
            }
            g_TER1_BOTTOM_LEFT_TILE_SPRITES[local_90 + iVar5 * 3].draw(
                buffer,
                a9, a10);
        }
    }

    // THE EDITOR READOUTS: the window's own Buffer (vbtable walk at every
    // call), the shared StringTemp scratch and window->font_b_. Every write
    // is the guarded two-argument Buffer::write_cent_l inline (the image
    // tests StringTemp's address before strlen at 0x46675D, 0x466844,
    // 0x466970 and 0x466A94) on one frame RECT ([ebp-0xA4]).
    if (window != 0) {
        char numbuf[80];
        if ((a6 & 4) != 0) {
            StringTemp[0] = 0;
            uVar12 = site_at(a7, a8, 0);
            say_num(uVar12);
            text_rect.left = a9;
            text_rect.top = a10;
            text_rect.bottom = a10 + local_78 * 2;
            text_rect.right = a9 + local_78 * 4;
            window->set_text_color(
                is_ocean(a7, a8) ? 0xFC : 0xFF,
                0, 1, 1);
            window->set_font(&window->font_b_, 0, 0, 0);
            if (uVar12 != 0 && local_18 == 0) {
                window->write_cent_l(StringTemp, &text_rect);
            }
        }
        if ((a6 & 0x4000) != 0) {
            StringTemp[0] = 0;
            // 0x466793 expands Path::get inline ((MapLongitudeBounds >> 1)
            // row stride).
            say_num(Paths.get(a7, a8));
            window->set_text_color(0xff, 0, 1, 1);
            window->set_font(&window->font_b_, 0, 0, 0);
            // WORKAROUND(decl): the climate and dimension reads keep the
            // width at -0x74. Counting both pairs of stores before merging
            // puts text_rect at -0xa4 and local_b8 at -0xb4. The extra
            // X reference breaks the X/Y tie so ESI holds X from 0x465A7D.
            if ((local_8c | local_98 | local_78) && a9) {
                text_rect.left = a9;
                text_rect.top = a10;
            } else {
                text_rect.left = a9;
                text_rect.top = a10;
            }
            text_rect.right = a9 + local_78 * 4;
            text_rect.bottom = a10 + local_78 * 2;
            window->write_cent_l(StringTemp, &text_rect);
        }
        // THE LOCK-FACTION READOUT, written out twice in the image (both
        // blocks identical, 0x466870 and 0x46699C - kept faithfully).
        if ((a6 & 0x80000) != 0 && (MapTiles[MapLongitude * a8 + local_14].val3 & 0x38) != 0) {
            const int double_width = local_78 << 1;
            text_rect.left = a9;
            text_rect.top = a10;
            text_rect.right = a9 + double_width * 2;
            text_rect.bottom = a10 + local_78 * 2;
            const int color = InfoFactionTextColors[
                (MapTiles[MapLongitude * a8 + local_14].val3 >> 3) & 7];
            window->set_text_color(color, 0, 1, 1);
            window->set_font(&window->font_b_, 0, 0, 0);
            StringTemp[0] = 0;
            say_num((MapTiles[MapLongitude * a8 + local_14].val3 >> 3) & 7);
            window->write_cent_l(StringTemp, &text_rect);
        }
        if ((a6 & 0x80000) != 0 && (MapTiles[MapLongitude * a8 + local_14].val3 & 0x38) != 0) {
            const int double_width = local_78 << 1;
            text_rect.left = a9;
            text_rect.top = a10;
            text_rect.right = a9 + double_width * 2;
            text_rect.bottom = a10 + local_78 * 2;
            const int color = InfoFactionTextColors[
                (MapTiles[MapLongitude * a8 + local_14].val3 >> 3) & 7];
            window->set_text_color(color, 0, 1, 1);
            window->set_font(&window->font_b_, 0, 0, 0);
            StringTemp[0] = 0;
            say_num((MapTiles[MapLongitude * a8 + local_14].val3 >> 3) & 7);
            window->write_cent_l(StringTemp, &text_rect);
        }
    }
    result = 1;
    goto LAB_00466c32;

LAB_00466c32:;
    // THE COMMON EXIT.
    if (0 < MapWinCaptionScale && window != 0) {
        window->field_8_ = 99999;
    }
    Sprite::set_global_scale(1, 1);
    TextureLightFloor = 0xffffff00;
    TextureLightCeiling = 0x100;
    return result;
}

// The pinned image catalogue calls this entry sub_4688E0; the source name is
// inferred from both typed MapWin callers (gen_tile at 0x00468CB9 and gen_map
// at 0x0046A221), not from an original decorated name. Catalogued code span:
// [0x004688E0, 0x00468BC5). Its jump/selector data at 0x00468BC8..0x00468C12
// is adjacent data outside that span and is intentionally not source-mapped
// here. See build/recovery/mapwin-gen-overlays-oct6/REPORT.md for the pinned
// hash, full call chains, data interpretation, and remaining identity limits.
// RECOVERY_ASSOCIATED: v1 switch_targets 0x004688E0 0x00468BC8 0x00468BE8 0x00468A49
// RECOVERY_ASSOCIATED: v1 switch_selector 0x004688E0 0x00468BE8 0x00468C12 0x00468A43
// ORIGINAL: 0x004688E0 sub_4688e0 0x004688E0-0x00468BC5 BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["pinned:terranx_original.exe:01901cbf7196b0c5d0df9540a029520f5df8fd9a6b343deef8b5663872805fcf", "build/recovery/mapwin-gen-overlays-oct6/REPORT.md:catalogue-chunk-caller-storage", "build/recovery/mapwin-gen-overlays-oct6/INDEPENDENT-REVIEW-OCT6.md:original-0x4689EF-per-goal-reset", "native:COFF:218f67bf0421f47c7bbcbabcfa583b5d325520e1eff7580df081c758b94aa1cc:752bytes-39references"], "reason": "Complete MapWin goal overlays through genuine PlayerData Goal arrays, mapped game state and inherited Buffer APIs. Local name is inferred from two receiver-backed callers, not an original decorated symbol. Catalogue/chunk, receiver accesses and ret8 support extent; adjacent selector tables stay outside. Preserve unchecked strings, signed-short priorities, duplicate mutation and per-renderable-goal reset/global updates."}
// symbol    ?gen_overlays@MapWin@@QAEXHH@Z
void MapWin::gen_overlays(int x, int y) {
    if ((view_flags_ & 0x2000U) == 0) {
        return;
    }

    int pixel_x;
    int pixel_y;
    tile_to_pixel(x, y, &pixel_x, &pixel_y);

    // The original visits factions 1 through 7. In ordinary view it keeps
    // only the local faction; with omniscience it walks all seven rows.
    // Each faction draws at most one goal: the first renderable record at
    // this tile.
    for (int faction = 1; faction < MaxPlayerNum; ++faction) {
        const int omniscient =
            GameDataStateStorage.fields_.game_state_ & STATE_OMNISCIENT_VIEW;
        if (!omniscient && faction != ConsoleGlobal.faction_id_) {
            continue;
        }

        int goal_index = 0;
        Goal *walk = PlayersData[faction].goals;
        for (; goal_index < MaxGoalsNum; ++goal_index, ++walk) {
            Goal &goal = *walk;
            if (x != goal.x || y != goal.y) {
                continue;
            }
            const int16_t type = goal.type;
            if (type < 0 || goal.priority == 0) {
                continue;
            }
            if (goal.priority >= 0) {
                goto found;
            }
            // A negative priority suppresses this record when any OTHER
            // record (earlier or later) has the same type at this tile: the
            // image mutates the current Goal's type to -1 in place and stops
            // at the first such duplicate.
            for (int other = 0; other < MaxGoalsNum; ++other) {
                if (other != goal_index &&
                    x == PlayersData[faction].goals[other].x &&
                    y == PlayersData[faction].goals[other].y &&
                    type == PlayersData[faction].goals[other].type) {
                    goal.type = -1;
                    break;
                }
            }
            if (goal.type >= 0) {
                goto found;
            }
        }
        continue;

    found:
        RECT text_area;
        set_rectangle_dimensions(&text_area, pixel_x, pixel_y, tile_pixel_width_,
                                 tile_pixel_height_);

        // The image resets the shared text buffer, then in omniscient view
        // prepends only the faction noun's FIRST character: it truncates
        // StringTemp at index 1 right after the strcat.
        StringTemp[0] = '\0';
        if (omniscient) {
            parse_set(Players[faction].noun_gender, Players[faction].is_noun_plural);
            strcat(StringTemp, Players[faction].noun_faction);
            StringTemp[1] = '\0';
        }

        // Each label is the one-character .rdata string the image's case
        // block pushes (0x00686360.."s" at 0x00686378, in case-block order).
        // The original adjacent selector tables (0x00468BC8/0x00468BE8) map
        // only these Goal type values to a one-character label and color;
        // the cases stay in the image's block order. Other nonnegative
        // types, including values above 0x29, keep the default color and
        // have no label. Keep numeric identities rather than inventing
        // names for the enum values.
        int color = 0xFF;
        switch (PlayersData[faction].goals[goal_index].type) {
        case 0:
// RECOVERY_LITERAL: v1 0x00686360 0x00686362 $SG62559 0x004688E0
            strcat(StringTemp, "a");
            color = 0xF9;
            break;
        case 2:
// RECOVERY_LITERAL: v1 0x00686364 0x00686366 $SG62561 0x004688E0
            strcat(StringTemp, "d");
            color = 0xFB;
            break;
        case 9:
// RECOVERY_LITERAL: v1 0x00686368 0x0068636A $SG62563 0x004688E0
            strcat(StringTemp, "f");
            color = 0xFA;
            break;
        case 8:
// RECOVERY_LITERAL: v1 0x0068636C 0x0068636E $SG62565 0x004688E0
            strcat(StringTemp, "c");
            color = 0xFE;
            break;
        case 6:
// RECOVERY_LITERAL: v1 0x00686370 0x00686372 $SG62567 0x004688E0
            strcat(StringTemp, "n");
            color = 0xFC;
            break;
        case 41:
// RECOVERY_LITERAL: v1 0x00686374 0x00686376 $SG62569 0x004688E0
            strcat(StringTemp, "^");
            color = 0xFF;
            break;
        case 3:
// RECOVERY_LITERAL: v1 0x00686378 0x0068637A $SG62571 0x004688E0
            strcat(StringTemp, "s");
            color = 0xFD;
            break;
        }

        const int16_t priority = PlayersData[faction].goals[goal_index].priority;
        char number[80];
        _itoa(ABS(priority), number, 10);
        strcat(StringTemp, number);

        Buffer::set_text_color(color, 0, 1, 1);
        Buffer::set_font(&font_b_, 0, 0, 0);
        Buffer::write_cent_l(StringTemp, &text_area);
    }
}

// Original0x00467DE0 draws base labels and map landmarks in the visible map
// rectangle. Both data collections use their source-owned records and counts.
// ORIGINAL: 0x00467DE0 ?draw_base_names@MapWin@@QAEXXZ 0x00467DE0-0x004688E0 FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["git:276d612614085e5d57743cf8cc92903d9468e346:src/unrecovered/00467de0.cpp", "Pinned original image review controls route precedence, cursor sprite dispatch, signed zoom, actual API imports and original member/data dependencies. Bounded compile and host controls do not establish game acceptance."], "reason": "Recover the genuine MapWin/Console owner operation using typed members, actual shared storage, virtual base APIs and full original branch evidence; keep seed and historical obligations."}
// TRIED: Ghidra transcription with `this` restored on every Buffer/ Strings call Ghidra dropped (set_clip/set_font/set_text_color/ write_cent_l via a virtual-base offset `*(int*)(*(int*)this+4)`, Strings::get via fixed g_009b90d8); diverges at insn #6 (mov vs push), i.e. within the vtable/vbase-offset prologue read.
void MapWin::draw_base_names() {
    if (MapBaseDisplayOverride == 0 && ControlTurnPhase == 0 &&
        (GameDataStateStorage.fields_.game_rules_ & 0x80U) == 0) {
        return;
    }

    // The image reaches the Buffer virtual base through the vbase table at
    // every call (no null-checked Buffer* local), so call the members on this.
    // The guarded write helper binds its Buffer& before the text test and
    // spills it to [ebp-8] (0x004680B3, 0x00468233, 0x0046886D).
    const RECT &clip = current_clip();
    RECT saved_clip = clip;
    restore_clip();
    draw_base_dest(0);

    if ((view_flags_ & 0x800U) != 0 &&
        (GameDataStateStorage.fields_.game_more_preferences_ & MPREF_MAP_SHOW_BASE_NAMES) != 0) {
        // 0x00467E6C: cmp -0x0B / jg.
        if (zoom_offset_ <= -11) {
            set_clip(&saved_clip);
            return;
        }

        char text[256];
        int pixel_x;
        int pixel_y;
        for (int base_id = 0; base_id < GameDataStateStorage.fields_.base_current_count_; ++base_id) {
            // 0x00467EB2: the visibility test comes first; the console
            // faction is reread for each test and shifted without masking.
            if ((GameDataStateStorage.fields_.game_state_ & STATE_OMNISCIENT_VIEW) == 0 &&
                Bases[base_id].faction_id_current != ConsoleGlobal.faction_id_ &&
                (Bases[base_id].visibility & (1 << ConsoleGlobal.faction_id_)) == 0) {
                continue;
            }

            // 0x00467EEC: tile_in_view(Bases[base_id].x, Bases[base_id].y, 0) expanded in place.
            if (!tile_in_view(Bases[base_id].x, Bases[base_id].y, 0)) {
                continue;
            }

            tile_to_pixel(Bases[base_id].x, Bases[base_id].y, &pixel_x, &pixel_y);
            // 0x00467F8B: the font is selected per drawn base, not once.
            set_font(&font_a_, 0, 0, 0);
            text[0] = '\0';
            strcat(text, Bases[base_id].name_string);
            if ((Bases[base_id].state & 0x10U) != 0 &&
                Bases[base_id].faction_id_current == ConsoleGlobal.faction_id_) {
                strcat(text, " (*)");
            }
            set_text_color(ChatItemIdTable[Bases[base_id].faction_id_current],
                           ChatShadowColors[Bases[base_id].faction_id_current], 1, 1);
            if ((GameDataStateStorage.fields_.game_state_ & STATE_DEBUG_MODE) != 0 &&
                ((GameDataStateStorage.fields_.game_state_ & STATE_OMNISCIENT_VIEW) != 0 ||
                 (GameDataStateStorage.fields_.lock_masks_.human_mask_ &
                  (1 << ConsoleGlobal.faction_id_)) == 0)) {
                // 0x00468025: one scaled PlayersData index (shl eax,2) is
                // reused for both targets; no PlayerData pointer is formed.
                // 0x00468043: a negative target x never highlights.
                if (PlayersData[Bases[base_id].faction_id_current].x_target >= 0 &&
                    Bases[base_id].x == PlayersData[Bases[base_id].faction_id_current].x_target &&
                    Bases[base_id].y == PlayersData[Bases[base_id].faction_id_current].y_target) {
                    set_text_color(0xFF, 0, 1, 1);
                }
            }
            Buffer::write_cent_l(text, pixel_x + tile_center_dx_,
                         pixel_y + zoom_unit_ * 7 / 2);

            if ((GameDataStateStorage.fields_.game_state_ & STATE_DEBUG_MODE) != 0 &&
                (GameDataStateStorage.fields_.game_state_ & STATE_OMNISCIENT_VIEW) != 0 &&
                zoom_offset_ > -4) {
                const int region = map_loc(Bases[base_id].x, Bases[base_id].y)->region;
                // 0x0046812E: the line reuses the name buffer.
                text[0] = '\0';
                paren_on(text);
                strcat(text, table_text(PlansShortName[
                    PlayersData[Bases[base_id].faction_id_current].region_base_plan[region]]));
                strcat_colon(text);
                // 0x0046819D/0x004685B6: two strcat statements cross-jumped
                // at their shared push/call, each cleaned up by add esp,8.
                const int production_id = Bases[base_id].queue_production_id[0];
                if (production_id >= 0) {
                    strcat(text, VehPrototypes[production_id].veh_name);
                } else {
                    strcat(text, table_text(Facility[-production_id].name));
                }
                paren_off(text);
                Buffer::write_cent_l(text, pixel_x + tile_center_dx_,
                             pixel_y + zoom_unit_ * 7 / 2 +
                                 font_line_advance(font_a_));
            } else if ((GameDataStateStorage.fields_.game_more_preferences_ &
                        MPREF_MAP_SHOW_PROD_WITH_BASE_NAMES) == 0 &&
                       (view_flags_ & 0x08000000U) == 0) {
                if (is_objective(base_id) &&
                    (GameDataStateStorage.fields_.game_rules_ & 0x20000000U) == 0) {
                    text[0] = '\0';
                    strcat(text, label_get(898));
                    CharUpperA(text);
                    Buffer::write_cent_l(text, pixel_x + tile_center_dx_,
                                 pixel_y + zoom_unit_ * 7 / 2 +
                                     font_line_advance(font_a_));
                }
            } else if (Bases[base_id].faction_id_current != ConsoleGlobal.faction_id_ &&
                       !spying(Bases[base_id].faction_id_current)) {
                if (is_objective(base_id) &&
                    (GameDataStateStorage.fields_.game_rules_ & 0x20000000U) == 0) {
                    text[0] = '\0';
                    strcat(text, label_get(898));
                    CharUpperA(text);
                    Buffer::write_cent_l(text, pixel_x + tile_center_dx_,
                                 pixel_y + zoom_unit_ * 7 / 2 +
                                     font_line_advance(font_a_));
                }
            } else {
                text[0] = '\0';
                paren_on(text);
                if (is_objective(base_id) &&
                    (GameDataStateStorage.fields_.game_rules_ & 0x20000000U) == 0) {
                    strcat(text, label_get(898));
                    strcat_colon(text);
                    CharUpperA(text);
                } else if ((Bases[base_id].governor & GOV_ACTIVE) != 0 &&
                           (Bases[base_id].governor & GOV_MANAGES_PRODUCTION) != 0) {
                    // 0x004684F1: one strcat per label; VC6 cross-jumps them.
                    if ((Bases[base_id].governor & GOV_PRIORITY_EXPLORE) != 0) {
                        strcat(text, label_get(650));
                    } else if ((Bases[base_id].governor & GOV_PRIORITY_DISCOVER) != 0) {
                        strcat(text, label_get(651));
                    } else if ((Bases[base_id].governor & GOV_PRIORITY_BUILD) != 0) {
                        strcat(text, label_get(652));
                    } else if ((Bases[base_id].governor & GOV_PRIORITY_CONQUER) != 0) {
                        strcat(text, label_get(653));
                    } else {
                        strcat(text, label_get(649));
                    }
                    strcat_colon(text);
                }
                // 0x0046819D/0x004685B6: two strcat statements cross-jumped
                // at their shared push/call, each cleaned up by add esp,8.
                const int production_id = Bases[base_id].queue_production_id[0];
                if (production_id >= 0) {
                    strcat(text, VehPrototypes[production_id].veh_name);
                } else {
                    strcat(text, table_text(Facility[-production_id].name));
                }
                paren_off(text);
                Buffer::write_cent_l(text, pixel_x + tile_center_dx_,
                             pixel_y + zoom_unit_ * 7 / 2 +
                                 font_line_advance(font_a_));
            }
        }

        int landmark_intensity;
        if (zoom_offset_ <= 0) {
            landmark_intensity = 1;
        } else {
            landmark_intensity = by_zoom(1, zoom_offset_);
        }
        set_text_color(0xFF, 0, landmark_intensity, landmark_intensity);
        set_font(&font_c_, 0, 0, 0);
        for (int index = 0; index < MapLandmarkCount; ++index) {
            const int tile_x = MapLandmark[index].x;
            const int tile_y = MapLandmark[index].y;
            // 0x00468721: visibility is tested before the window range.
            if ((GameDataStateStorage.fields_.game_state_ & STATE_OMNISCIENT_VIEW) == 0 &&
                (PlayersData[ConsoleGlobal.faction_id_].flags & 0x200U) == 0 &&
                (map_loc(tile_x, tile_y)->visibility & (1 << ConsoleGlobal.faction_id_)) == 0) {
                continue;
            }
            // 0x0046877D: tile_in_view(tile_x, tile_y, 0) expanded in place.
            if (!tile_in_view(tile_x, tile_y, 0)) {
                continue;
            }
            const Map *const tile = map_loc(tile_x, tile_y);
            // 0x00468810: a base tile hides the label only when its owner
            // nibble is a faction id (checked < 8 first, then >= 0).
            if ((tile->bit & BIT_BASE_IN_TILE) != 0) {
                const int owner = tile->val2 & 0x0F;
                if (owner < 8 && owner >= 0) {
                    continue;
                }
            }
            tile_to_pixel(tile_x, tile_y, &pixel_x, &pixel_y);
            Buffer::write_cent_l(MapLandmark[index].name, pixel_x + tile_center_dx_,
                         pixel_y + zoom_unit_ * 7 / 2);
        }
        set_clip(&saved_clip);
        return;
    }
    set_clip(&saved_clip);
}

// Original0x0046C0D0 builds the quick/context menu from live map owners, then
// revalidates the selected base, vehicle and cursor before dispatching an
// action. PullDown and MenuEntry own the modal menu and nested submenus.
// ORIGINAL: 0x0046C0D0 ?right_menu@MapWin@@QAEXHHHH@Z 0x0046C0D0-0x0046D552;0x00655944-0x00655959 FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["git:276d612614085e5d57743cf8cc92903d9468e346:src/unrecovered/0046c0d0.cpp", "Pinned original image review controls route precedence, cursor sprite dispatch, signed zoom, actual API imports and original member/data dependencies. Bounded compile and host controls do not establish game acceptance."], "reason": "Recover the genuine MapWin/Console owner operation using typed members, actual shared storage, virtual base APIs and full original branch evidence; keep seed and historical obligations."}
// symbol    ?right_menu@MapWin@@QAEHHHHH@Z
// TRIED: full transcription of both menu-build paths (quick 6-item and the full context menu) and the whole 3-level action dispatch (39 item ids across 4 jump-table ranges); MISMATCH #15 is in the SEH/PullDown-construction prologue, not the menu logic - coverage is close to 100% of the original's ~5270 bytes. A few multi-arg call orderings (e.g. lock_veh) were derived from push order rather than re-verified against a second source.
    // Label forms follow the image per site (BACKEND, round-robin counts from
    // string arguments): written at the call, a label is two round-robin
    // temporaries; label_get and say_label keep the offset in a named local
    // (first fit, no pick). client_to_screen_fwd: see graphicwin.h.
int MapWin::right_menu(int tile_x, int tile_y, int screen_x, int screen_y) {
    PullDown menu;
    client_to_screen_fwd(&screen_x, &screen_y);
    int base_id = base_at(tile_x, tile_y);
    int vehicle_id = veh_at(tile_x, tile_y);
    // Address-taken by lock_veh below, so every use reloads it from the frame.
    int selected_vehicle = ConsoleGlobal.selected_vehicle_;
    int zoom;
    menu.init(0);

    if (map_view_index_ == 1) {
        menu.add_item(0x320, StringTable.get(Labels.strings_ptr[0xC04 / 4]));
        menu.add_separator(0x63);
        menu.add_item(0x323, StringTable.get(Labels.strings_ptr[0xC68 / 4]));
        menu.add_item(0x324, StringTable.get(Labels.strings_ptr[0xC6C / 4]));
        menu.add_item(0x325, StringTable.get(Labels.strings_ptr[0xC70 / 4]));
        menu.add_separator(0x63);
        menu.add_item(0x321, StringTable.get(Labels.strings_ptr[0x910 / 4]));
        menu.add_item(0x322, StringTable.get(Labels.strings_ptr[0x914 / 4]));
        menu.show(screen_x, screen_y, pop_expire);
        if ((GameDataStateStorage.fields_.game_state_ & 0x800U) != 0) return 0;

        // Both paths apply only the signed upper bound to the slot:
        // PullDown::get_selected_id().
        const int item_id = menu.get_selected_id();
        // 0x0046C2C4/2E3/2F8: three separate early returns.
        if (base_id != base_at(tile_x, tile_y)) return 0;
        if (vehicle_id != veh_at(tile_x, tile_y)) return 0;
        if (selected_vehicle != ConsoleGlobal.selected_vehicle_) return 0;
        if (IsMultiplayerNet != 0) {
            base_at(tile_x, tile_y);
            veh_at(tile_x, tile_y);
            selected_vehicle = ConsoleGlobal.selected_vehicle_;
        }
        // 0x0046C32F: the mouse position is read through this window.
        get_mouse_pos(&screen_x, &screen_y);
        client_to_screen_fwd(&screen_x, &screen_y);
        switch (item_id) {
        case 0x320:
            WorldClimateWorldWin.set_center(tile_x, tile_y);
            WorldClimateWorldWin.set_world_map();
            MainInterfaceGlobal.button_group(1).set(0x3EE, 1);
            return 0;
        // Item ids per the image's jump table (0x0046D554): 0x321/0x322
        // centre, 0x323 zoom in, 0x324 zoom out, 0x325 reset.
        case 0x321:
            MapWinTable[0]->set_center(tile_x, tile_y, 1);
            return 0;
        case 0x322:
            set_center(tile_x, tile_y, 1);
            return 0;
        // 0x0046C406: the three zoom cases share one store + Win slot 62
        // (redraw, +0xF8) tail.
        case 0x323:
            if (zoom_offset_ < 0) {
                zoom = zoom_offset_ + 2;
                goto set_zoom;
            }
            break;
        case 0x324:
            if (zoom_offset_ > -0xE) {
                zoom = zoom_offset_ - 2;
                goto set_zoom;
            }
            break;
        case 0x325:
            zoom = -8;
            if (zoom_offset_ != zoom) {
            set_zoom:
                zoom_offset_ = zoom;
                redraw();
            }
            break;
        default:
            break;
        }
        return 0;
    }

    // Eligibility uses the entry-selected unit, not the clicked tile's stack.
    // The original indexes its vehicle/prototype/chassis tables directly.
    if (ConsoleGlobal.cursor_active_ != 0 &&
        Chassis[VehPrototypes[Vehs[selected_vehicle].proto_id].chassis_id].triad == TRIAD_AIR) {
        menu.add_item(0x6E, StringTable.get(Labels.strings_ptr[0xB18 / 4]));
    }
    menu.add_item(2, StringTable.get(Labels.strings_ptr[0x8D4 / 4]));
    // 0x0046C4A6: byte test of bit 0x40 (scenario editor), not 0x4000.
    if ((GameDataStateStorage.fields_.game_state_ & STATE_SCENARIO_EDITOR) != 0 &&
        vehicle_id >= 0) {
        menu.add_item(0x29A, StringTable.get(Labels.strings_ptr[0xDFC / 4]));
        menu.add_item(0x29B, StringTable.get(Labels.strings_ptr[0x104C / 4]));
    }
    if (base_id >= 0 && vehicle_id >= 0 &&
        stack_check(vehicle_id, 0xA, ConsoleGlobal.faction_id_, -1, -1) != 0 &&
        ConsoleGlobal.edit_lock() == 0) {
        // 0x0046C549: each arm loads and pushes its own label string and the
        // two StringTable::get calls are cross-jumped into one.
        menu.add_item(6, stack_check(vehicle_id, 1, -1, -1, -1) == 1
                             ? StringTable.get(Labels.strings_ptr[0x8E0 / 4])
                             : StringTable.get(Labels.strings_ptr[0x8E4 / 4]));
    }
    menu.add_separator(0x63);

    if (base_id >= 0) {
        // 0x0046C59F: the base entry is offered when the base is visible to
        // the player (omniscient, own, spied or pact), not when it is hidden.
        if ((GameDataStateStorage.fields_.game_state_ & STATE_OMNISCIENT_VIEW) != 0 ||
            Bases[base_id].faction_id_current == ConsoleGlobal.faction_id_ ||
            spying(Bases[base_id].faction_id_current) != 0 ||
            (PlayersData[ConsoleGlobal.faction_id_]
                 .diplo_treaties[Bases[base_id].faction_id_current] & 1U) != 0) {
            menu.add_item(5, StringTable.get(Labels.strings_ptr[0x894 / 4]));
        }
        // 0x0046C632: owner is tested before the omniscient bit, and the
        // trailing separator belongs to this block.
        if (Bases[base_id].faction_id_current == ConsoleGlobal.faction_id_ ||
            (GameDataStateStorage.fields_.game_state_ & STATE_OMNISCIENT_VIEW) != 0) {
            // The original shares StringTemp and indents these entries with
            // BufferJoinSpace; production also includes the label before the name.
            ::clear();
            space();
            strcat(StringTemp, StringTable.get(Labels.strings_ptr[0x898 / 4]));
            menu.add_item(0x33, StringTemp);

            ::clear();
            space();
            strcat(StringTemp, label_get(0x89C / 4));
            space();
            const int production = Bases[base_id].queue_production_id[0];
            if (production < 0) {
                const int fac = ABS(production);
                strcat(StringTemp, StringTable.get(Facility[fac].name));
            } else {
                strcat(StringTemp, VehPrototypes[production].veh_name);
            }
            menu.add_item(0x34, StringTemp);

            ::clear();
            space();
            strcat(StringTemp, label_get(0x8A0 / 4));
            menu.add_item(0x35, StringTemp);

            ::clear();
            space();
            strcat(StringTemp, label_get(0x8A4 / 4));
            menu.add_item(0x36, StringTemp);

            ::clear();
            space();
            say_label(0x8A8 / 4);
            menu.add_item(0x37, StringTemp);

            ::clear();
            space();
            say_label(0x8AC / 4);
            menu.add_item(0x38, StringTemp);

            if ((GameDataStateStorage.fields_.game_more_preferences_ &
                 MPREF_ADV_DETAIL_RIGHT_CLICK_MENUS) != 0) {
                ::clear();
                space();
                say_label(0x8B0 / 4);
                menu.add_item(0x39, StringTemp);
            }
            menu.add_separator(0x63);
        }
    }

    if (ConsoleGlobal.cursor_active_ != 0) {
        menu.add_item(1, StringTable.get(Labels.strings_ptr[0x8B4 / 4]));
        if (tile_x != Vehs[selected_vehicle].x || tile_y != Vehs[selected_vehicle].y) {
            if ((GameDataStateStorage.fields_.game_more_preferences_ &
                 MPREF_ADV_DETAIL_RIGHT_CLICK_MENUS) != 0) {
                menu.add_item(0x69, StringTable.get(Labels.strings_ptr[0x8B8 / 4]));
                if (Chassis[VehPrototypes[Vehs[selected_vehicle].proto_id].chassis_id].triad ==
                        TRIAD_AIR &&
                    Weapon[VehPrototypes[Vehs[selected_vehicle].proto_id].weapon_id]
                            .offense_rating != 0) {
                    menu.add_item(0x6A, StringTable.get(Labels.strings_ptr[0x8BC / 4]));
                }
            }
            if (has_abil(Vehs[selected_vehicle].proto_id, ABL_DROP_POD)) {
                menu.add_item(0x67, StringTable.get(Labels.strings_ptr[0x8C0 / 4]));
            }
            if (can_arty(Vehs[selected_vehicle].proto_id, 1) &&
                cursor_dist(tile_x, tile_y, Vehs[selected_vehicle].x,
                            Vehs[selected_vehicle].y) <= Rules.artillery_max_rng) {
                menu.add_item(0x68, StringTable.get(Labels.strings_ptr[0x8C8 / 4]));
            }
        }
        // 0x0046CB14: VC6 folds the `>> 1` of cursor_dist into `& ~1` <= 2.
        if (cursor_dist(tile_x, tile_y, Vehs[selected_vehicle].x,
                        Vehs[selected_vehicle].y) <= 1) {
            menu.add_item(0x65, StringTable.get(Labels.strings_ptr[0x8CC / 4]));
            if (VehPrototypes[Vehs[selected_vehicle].proto_id].plan == 9) {
                menu.add_item(0x66, StringTable.get(Labels.strings_ptr[0x8D0 / 4]));
            }
        }
        menu.add_item(0xC7, StringTable.get(Labels.strings_ptr[0xE1C / 4]));
        menu.add_item(0xC8, StringTable.get(Labels.strings_ptr[0x1098 / 4]));
        menu.add_separator(0x63);
    }
    if (ConsoleGlobal.cursor_active_ != 0) {
        menu.add_item(4, StringTable.get(Labels.strings_ptr[0x8D8 / 4]));
    } else if (ConsoleGlobal.edit_lock() == 0) {
        menu.add_item(3, StringTable.get(Labels.strings_ptr[0x8DC / 4]));
    }

    if (base_id < 0 && vehicle_id >= 0 &&
        stack_check(vehicle_id, 0xA, ConsoleGlobal.faction_id_, -1, -1) != 0 &&
        ConsoleGlobal.edit_lock() == 0) {
        menu.add_item(6, stack_check(vehicle_id, 1, -1, -1, -1) == 1
                             ? StringTable.get(Labels.strings_ptr[0x8E0 / 4])
                             : StringTable.get(Labels.strings_ptr[0x8E4 / 4]));
    }
    menu.add_item(8, StringTable.get(Labels.strings_ptr[0x8E8 / 4]));
    if ((GameDataStateStorage.fields_.game_more_preferences_ &
         MPREF_ADV_DETAIL_RIGHT_CLICK_MENUS) != 0) {
        menu.add_separator(0x63);
        if (find_landmark(tile_x, tile_y, 1) >= 0) {
            menu.add_item(9, StringTable.get(Labels.strings_ptr[0x8EC / 4]));
            menu.add_item(0xB, StringTable.get(Labels.strings_ptr[0x8F0 / 4]));
        } else {
            menu.add_item(9, StringTable.get(Labels.strings_ptr[0x8F4 / 4]));
        }
    }
    // 0x0046CCE4: the preference test skips only the landmark entries; this
    // separator and items 7 and 0xA are added unconditionally.
    menu.add_separator(0x63);
    menu.add_item(7, StringTable.get(Labels.strings_ptr[0x8F8 / 4]));
    menu.add_item(0xA, StringTable.get(Labels.strings_ptr[0x8FC / 4]));

    if (ConsoleControlTurnActive != 0) {
        menu.disable_item(1);
        menu.disable_item(3);
        menu.disable_item(4);
        menu.disable_item(5);
        menu.disable_item(8);
        menu.disable_item(9);
        menu.disable_item(0xB);
        int disabled_id;
        for (disabled_id = 0x33; disabled_id <= 0x39; ++disabled_id)
            menu.disable_item(disabled_id);
        for (disabled_id = 0x64; disabled_id <= 0x6E; ++disabled_id)
            menu.disable_item(disabled_id);
    }

    menu.show(screen_x, screen_y, pop_expire);
    if ((GameDataStateStorage.fields_.game_state_ & 0x800U) != 0) return 0;
    const int item_id = menu.get_selected_id();
    if (base_id != base_at(tile_x, tile_y) ||
        vehicle_id != veh_at(tile_x, tile_y) ||
        selected_vehicle != ConsoleGlobal.selected_vehicle_) {
        return 0;
    }
    int net_blocked;  // edi
    int net_mask;     // esi
    if (IsMultiplayerNet != 0) {
        net_blocked = ConsoleControlTurnActive != 0 ||
                      NetDaemonNet.automated_lock_active_ != 0 ||
                      NetDaemonNet.primary_state_.leading_words_[2] != 0;
        net_mask = (1 << ConsoleGlobal.faction_id_) &
                   NetDaemonNet.primary_state_.trailing_words_[6];
        base_id = base_at(tile_x, tile_y);
        vehicle_id = veh_at(tile_x, tile_y);
        selected_vehicle = ConsoleGlobal.selected_vehicle_;
    } else {
        // 0x0046CF52: cleared in the else arm, esi first.
        net_mask = 0;
        net_blocked = 0;
    }
    get_mouse_pos(&screen_x, &screen_y);
    client_to_screen_fwd(&screen_x, &screen_y);

    // Case bodies follow the image's address order (0xA before 9, 0xC8
    // before 0xC7, 0x65 after 0x39); 0x35-0x38 are four separate bodies.
    switch (item_id) {
    case 1:
        if (net_blocked || net_mask) break;
        if (NetDaemonNet.lock_veh(&selected_vehicle, net_mask, -1, -1, net_mask) != 0) break;
        Vehs[selected_vehicle].order = ORDER_MOVE_TO;
        Vehs[selected_vehicle].waypoint_x[0] = static_cast<int16_t>(tile_x);
        Vehs[selected_vehicle].waypoint_y[0] = static_cast<int16_t>(tile_y);
        Vehs[selected_vehicle].state &= ~0x00010000U;
        synch_veh(selected_vehicle);
        NetDaemonNet.unlock_veh();
        break;
    case 2:
        ConsoleGlobal.set_view(0);
        ConsoleGlobal.set_cursor(tile_x, tile_y);
        set_center(tile_x, tile_y, 1);
        break;
    case 3:
        if (net_blocked || net_mask) break;
        ConsoleGlobal.set_move(net_mask);
        if (selected_vehicle >= 0) break;
        GameDataStateStorage.fields_.game_state_ |= 2U;
        ConsoleGlobal.field_23BE4_ = static_cast<uint32_t>(net_mask);
        break;
    case 4:
        ConsoleGlobal.set_center(Vehs[selected_vehicle].x,
                                 Vehs[selected_vehicle].y, 1);
        break;
    case 5:
        TutWinBaseWindow.zoom(base_id, 0);
        break;
    case 6:
        if (vehicle_id >= 0 &&
            stack_check(vehicle_id, 0xA, ConsoleGlobal.faction_id_, -1, -1) != 0) {
            ConsoleGlobal.activate(tile_x, tile_y, 0);
        }
        break;
    case 7:
        ConsoleStatusWin.set_loc(tile_x, tile_y);
        ConsoleStatusWin.redraw();
        ConsoleInfoWin.set_state(-1, 0);
        break;
    case 8:
        if (net_blocked || net_mask) break;
        if ((GameDataStateStorage.fields_.game_state_ & 2U) == 0) {
            ConsoleGlobal.set_move(1);
            if (ConsoleGlobal.cursor_active_ != 0 &&
                ConsoleGlobal.selected_vehicle_ >= 0) {
                if (X_pop("REALLYOVER", nullptr) == 0) break;
            }
        }
        GameDataStateStorage.fields_.game_state_ |= 2U;
        ConsoleGlobal.field_23BE4_ = static_cast<uint32_t>(net_mask);
        ConsoleGlobal.field_23BE8_ = static_cast<uint32_t>(net_mask);
        break;
    case 0xA:
        help_any();
        break;
    case 9:
        if (net_blocked || net_mask) break;
        ConsoleGlobal.name_landmark(tile_x, tile_y);
        break;
    case 0xB:
        if (net_blocked || net_mask) break;
        ConsoleGlobal.erase_landmark(tile_x, tile_y);
        break;
    case 0x33:
        if (net_blocked || net_mask) break;
        TutWinBaseWindow.soft_zoom(base_id);
        TutWinBaseWindow.production(net_mask, net_mask);
        break;
    case 0x34:
        if (net_blocked || net_mask) break;
        TutWinBaseWindow.soft_zoom(base_id);
        TutWinBaseWindow.hurry();
        break;
    case 0x35:
        if (net_blocked || net_mask) break;
        TutWinBaseWindow.soft_zoom(base_id);
        TutWinBaseWindow.gov_on(0x01000000);
        break;
    case 0x36:
        if (net_blocked || net_mask) break;
        TutWinBaseWindow.soft_zoom(base_id);
        TutWinBaseWindow.gov_on(0x02000000);
        break;
    case 0x37:
        if (net_blocked || net_mask) break;
        TutWinBaseWindow.soft_zoom(base_id);
        TutWinBaseWindow.gov_on(0x04000000);
        break;
    case 0x38:
        if (net_blocked || net_mask) break;
        TutWinBaseWindow.soft_zoom(base_id);
        TutWinBaseWindow.gov_on(0x08000000);
        break;
    case 0x39:
        if (net_blocked || net_mask) break;
        ConsoleGlobal.go_to(base_id, -1, net_mask);
        break;
    case 0x65: {
        Menu &main_menu = ConsoleGlobal.alpha_menu_;
        const int index = main_menu.id_to_index(3);
        main_menu.entries_[index].pull_down->show(screen_x, screen_y, 0);
        break;
    }
    case 0x66: {
        Menu &main_menu = ConsoleGlobal.alpha_menu_;
        const int index = main_menu.id_to_index(9);
        main_menu.entries_[index].pull_down->show(screen_x, screen_y, 0);
        break;
    }
    case 0x67:
        if (net_blocked || net_mask) break;
        NetDaemonNet.veh_drop(selected_vehicle, tile_x, tile_y);
        break;
    case 0x68:
        if (net_blocked || net_mask) break;
        action_arty(selected_vehicle, tile_x, tile_y);
        break;
    case 0x69:
        if (net_blocked || net_mask) break;
        action_patrol(selected_vehicle, tile_x, tile_y);
        break;
    case 0x6A:
        if (net_blocked || net_mask) break;
        ConsoleGlobal.set_bombing_run(selected_vehicle, tile_x, tile_y);
        break;
    case 0x6E:
        if (net_blocked || net_mask) break;
        ConsoleGlobal.go_home(selected_vehicle);
        break;
    // 0x0046D4BA: 0xC7 dispatches to disband (0x004D2AC0) and 0xC8 to
    // destroy (0x004D52A0); the 0xC8 body comes first.
    case 0xC8:
        if (net_blocked || net_mask) break;
        ConsoleGlobal.destroy(selected_vehicle);
        break;
    case 0xC7:
        if (net_blocked || net_mask) break;
        ConsoleGlobal.disband(selected_vehicle);
        break;
    case 0x29A:
        if (net_blocked || net_mask) break;
        ConsoleGlobal.editor_edit_veh(vehicle_id);
        break;
    case 0x29B:
        if (net_blocked || net_mask) break;
        ConsoleGlobal.editor_kill_veh(vehicle_id);
        break;
    default:
        break;
    }
    return 0;
}

// Original0x00469720 labels the eight neighboring tiles around the current
// console cursor using the original keypad order and this window's map scale.
// Superseded seed deleted; seed paths below are historical Git provenance.
// ORIGINAL: 0x00469720 ?draw_legend@MapWin@@QAEXXZ 0x00469720-0x004698C8;0x00655932-0x00655944 FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["src/recovered/units/00469720.cpp", "Pinned original image review controls route precedence, cursor sprite dispatch, signed zoom, actual API imports and original member/data dependencies. Bounded compile and host controls do not establish game acceptance."], "reason": "Recover the genuine MapWin/Console owner operation using typed members, actual shared storage, virtual base APIs and full original branch evidence; keep seed and historical obligations."}
void MapWin::draw_legend() {
    Font legend_font;
    legend_font.init(DefaultFontFace,
                     (tile_pixel_height_ * 2) / 3, 1);
    // The image's 0x90-byte local frame holds this 0x50-byte conversion
    // buffer immediately before its 0x28-byte Font object (0x469746/0x46976d).
    char direction_text[0x50];

    for (int direction = 0; direction < 8; ++direction) {
        // Reloaded at the loop head in the original; drawing callbacks may
        // run before the next direction reads the cursor history again.
        const int cursor = ConsoleGlobal.cursor_history_index_;
        int tile_x = wrap_map_x(ConsoleGlobal.cursor_history_x_[cursor] +
                                VehMoveDeltaX[direction]);
        const int tile_y = ConsoleGlobal.cursor_history_y_[cursor] +
                           VehMoveDeltaY[direction];
        if (tile_y < 0 || tile_y >= MapLatitudeBounds || tile_x < 0 ||
            tile_x >= MapLongitudeBounds) {
            continue;
        }
        int pixel_x;
        int pixel_y;
        tile_to_pixel(tile_x, tile_y, &pixel_x, &pixel_y);
        StringTemp[0] = '\0';
        const int label = MapDirectionPermutation[direction];
        _itoa(label, direction_text, 10);
        strcat(StringTemp, direction_text);
        Buffer::set_text_color(0xFF, 0, 1, 1);
        Buffer::write_cent(&legend_font, StringTemp, pixel_x, pixel_y,
                           tile_pixel_width_, tile_pixel_height_);
    }
}

// Original0x004698D0 draws the seven-by-seven diplomacy key to the right of
// the map. The row and column indices both omit faction zero, the native-life
// record, exactly as the original table bounds do.
// Superseded seed deleted; seed paths below are historical Git provenance.
// ORIGINAL: 0x004698D0 ?draw_wars@MapWin@@QAEXXZ 0x004698D0-0x00469B32 FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["src/recovered/units/004698d0.cpp", "Pinned original image review controls route precedence, cursor sprite dispatch, signed zoom, actual API imports and original member/data dependencies. Bounded compile and host controls do not establish game acceptance."], "reason": "Recover the genuine MapWin/Console owner operation using typed members, actual shared storage, virtual base APIs and full original branch evidence; keep seed and historical obligations."}
void MapWin::draw_wars() {
    Font *const font = &font_b_;
    const int character_width = font->width("W");
    int y = font_line_advance(*font);
    int max_width = character_width;
    Buffer::set_font(font, 0, 0, 0);

    for (int faction = 1; faction < MaxPlayerNum; ++faction) {
        int width = character_width;
        StringTemp[0] = '\0';
        parse_set(Players[faction].noun_gender, Players[faction].is_noun_plural);
        strcat(StringTemp, Players[faction].noun_faction);
        say_colon();
        Buffer::set_text_color(InfoFactionTextColors[faction], 0, 1, 1);
        width = Buffer::write_l(StringTemp, width, y);
        if (max_width <= width) {
            max_width = width;
        }
        // Loop advances read font_b_ fields straight off this.
        y += (font_b_.unk_1_ >= 0 ? font_b_.pixel_height() + font_b_.unk_1_ : font_b_.line_height());
    }

    // The image never initialises letter before the grid loop.
    char letter;
    if (font_b_.unk_1_ >= 0) {
        y = font_b_.pixel_height() + font_b_.unk_1_;
    } else {
        y = font_b_.line_height();
    }
    for (int row = 1; row < MaxPlayerNum; ++row) {
        int x = max_width;
        for (int column = 1; column < MaxPlayerNum; ++column) {
            Buffer::set_text_color(InfoFactionTextColors[column], 0, 1, 1);
            const uint32_t flags = PlayersData[row].diplo_treaties[column];
            if ((flags & 8U) == 0) {
                letter = '-';
            } else if ((flags & 0x10U) != 0) {
                letter = 'W';
            } else if ((flags & 1U) != 0) {
                letter = 'P';
            } else if ((flags & 2U) != 0) {
                letter = 'T';
            } else if ((flags & 4U) != 0) {
                letter = 't';
            }
            StringTemp[1] = '\0';
            StringTemp[0] = letter;
            Buffer::write_l(StringTemp, x, y);
            x += character_width;
        }
        y += (font_b_.unk_1_ >= 0 ? font_b_.pixel_height() + font_b_.unk_1_ : font_b_.line_height());
    }
}

// WORKAROUND(inline): dead /Ob2 budget probe for MapWin::click. The image's
// first 18 return sites tear the Popup down five states deep and the last
// three six deep, final seven (116 EH states); without spend after the
// right_menu return ours keeps sites 8-20 a level deeper (125 states). Ten
// constant calls of this folded three-test chain reproduce the image's unwind
// map and teardown calls exactly (as did eight four-test calls); no natural
// spelling for that spend has been found yet. 2026-11-20: seven calls give
// the image's EH map and call multiset at the current head (nine left the
// base-zoom return's ~FlatButton, site 42 at 0x0046EAAA, out of line).
// 2026-11-22: eight since the triad route took the Mac's `ok` flag (seven
// duplicate the final teardown at 0x0046EAC2).
static inline int click_probe(int x) {
    if (x == 0) x = 7;
    if (x == 1) x = 8;
    if (x == 2) x = 9;
    return x;
}

// Original0x0046D5D0 handles a map click as one Popup lifetime spanning the
// editor, base-routing, cursor-order and map-selection paths. The local
// cursor mode is captured before Console::selected clears it; this is also
// the value consumed by the order dispatch near the end of the original.
// RECOVERY_ASSOCIATED: v1 switch_targets 0x0046D5D0 0x0046EB68 0x0046EB90 0x0046E1B7
// ORIGINAL: 0x0046D5D0 ?click@MapWin@@QAEXHHH@Z 0x0046D5D0-0x0046EB68;0x00655959-0x00655E92 FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["git:276d612614085e5d57743cf8cc92903d9468e346:src/unrecovered/0046d5d0.cpp", "Pinned original image review controls route precedence, cursor sprite dispatch, signed zoom, actual API imports and original member/data dependencies. Bounded compile and host controls do not establish game acceptance.", "Pinned 0x0046DB35..48 dereferences base_find's result without a sign/range check; pinned 0x0046DC14 tests only negative dialog results; 0x0046DD67..76 writes Base + 0x110 + 2*selected_triad without a bounds check. src/base.h owns auto-forward words at 0x110, 0x112, 0x114 and padding_0 at 0x116."], "reason": "Recover the genuine MapWin/Console owner operation using typed members, actual shared storage, virtual base APIs and full original branch evidence; preserve unchecked original lookup/index paths and retain seed/historical obligations."}
// Historical seed status only: the following TRIED text describes the old
// 0x0046D5D0 leaf transcription, which ended at 0x0046DD86. It is not a claim
// that the complete owner body below remains partial; retain the detailed seed
// observations and their obligations as history.
// TRIED: GENUINELY PARTIAL - literal register-machine transliteration (same technique as 0x00547C10/0x00448D90: raw EBP(n)-mapped buffer standing in for the Popup/Scroll/2xFlatButton ensemble, original_method<> calls for their lifecycle, goto per basic block) but covers roughly the first ~1/4 of the function only (asm 0x0046D5D0-0x0046DD86 of a 0x46D5D0-0x46EB38+ span: the SEH-free prologue, the AlphaMenu/InfoWin/StatusWin/TutWin reset calls, the editor-mode/key-state checks, Console::edit_lock gate, pixel_to_tile click resolution, the world-climate redraw dispatch, and the NetDaemon base-lock + Dialogs base-picker + port_to_port confirmation flow, each with its own full Popup-cleanup early-exit). Every remaining branch (unit orders, right-click menu, build/terraform dispatch, and the shared tail at 0x46EB38) is UNWRITTEN - the two forward labels it would reach (LAB_0046eac4, LAB_0046eb38) are stubbed empty and the function returns there instead. Left this way rather than guessing the remaining ~3/4: every call/branch actually present above is a faithful, push-order- verified transcription, not invented filler. 1643 rebuilt bytes against 5528 scored original bytes.
// RECOVERY_LITERAL: v1 0x0068638C 0x00686397 $SG62913 0x0046D5D0
// RECOVERY_LITERAL: v2 merged 0x00682820 0x00682822 ??_C@_01FCOA@?5?$AA@ 0x0046D5D0
// RECOVERY_LITERAL: v2 merged 0x00682E9C 0x00682E9E ??_C@_01GFI@?$CI?$AA@ 0x0046D5D0
// RECOVERY_LITERAL: v2 merged 0x00682E98 0x00682E9A ??_C@_01KMMP@?$CJ?$AA@ 0x0046D5D0
// RECOVERY_LITERAL: v1 0x00686398 0x0068639F $SG62932 0x0046D5D0
void MapWin::click(int pixel_x, int pixel_y, int button) {
    Popup popup;
    if (ignore_next_click_ != 0) {
        ignore_next_click_ = 0;
        return;
    }

    ConsoleGlobal.alpha_menu_.hide();
    ConsoleInfoWin.reset();
    ConsoleStatusWin.reset();
    TutorialWindow.reset();
    ConsoleGlobal.survey_mode_ = 0;
    TutWinBaseWindow.cancel_zoom_wait();

    // 0x0046D6D0: the cursor tests are dword flags (xor/sete), not bytes.
    int cursor_sprite_1 = cursor_sprite_ == &g_CURSOR_SPRITES[1];
    int cursor_sprite_9 = cursor_sprite_ == &g_CURSOR_SPRITES[9];
    int editor_tool = picked_base_id_;
    int editor_mode = group_move_;
    go_reset();

    // 0x0046D703: HIBYTE of the async key state (mov bl, ah), not bit 15.
    int control_down = HIBYTE(GetAsyncKeyState(VK_CONTROL));
    if ((GameDataStateStorage.fields_.game_state_ & STATE_SCENARIO_EDITOR) != 0 &&
        (GetKeyState(VK_SCROLL) & 1) != 0 &&
        !HIBYTE(GetAsyncKeyState(VK_SHIFT))) {
        control_down = !control_down;
    }

    int cursor_sprite_5 = cursor_sprite_ == &g_CURSOR_SPRITES[5];
    int cursor_mode = ConsoleGlobal.selected();
    if (cursor_mode != 0 && cursor_sprite_5) return;
    if ((button != 0 || ConsoleControlTurnActive != 0) &&
        (cursor_sprite_1 || cursor_sprite_9 || cursor_mode != 0)) {
        return;
    }

    int tile_x;
    int tile_y;
    int vehicle_id;
    if (pixel_to_tile(pixel_x, pixel_y, &tile_x, &tile_y) != 0) return;
    // 0x0046D8A6 is the inline on_map (y before x) with its own fallthrough
    // teardown at 0x0046D8C4.
    if (!on_map(tile_x, tile_y)) return;

    if (editor_drag_ != 0) {
        // 0x0046D94B..9B3 is UNK4 (0x0046C020) expanded: its first
        // ::draw_map stays a call, the second expands (pass-2 sites).
        UNK4(tile_x, tile_y);
        return;
    }

    // The selected-base route is available only to the base cursor on the
    // owning faction. Pinned 0x0046DB35..48 dereferences base_find's result
    // without a range check; 0x0046DC14 tests only negative dialog results.
    if (cursor_sprite_9 && editor_tool >= 0 &&
        Bases[editor_tool].faction_id_current == ConsoleGlobal.faction_id_) {
        set_base(editor_tool);
        if (NetDaemonNet.lock_base(BaseIDCurrentSelected, 0, -1, -1) != 0) {
            return;
        }

        int target_base = base_find(tile_x, tile_y, ConsoleGlobal.faction_id_,
                                    -1, -2, -1);
        parse_says(0, Bases[editor_tool].name_string, -1, -1);
        parse_says(1, Bases[target_base].name_string, -1, -1);
        popup.start(PopupStartCaption, "DESTTRIAD2", -1, nullptr, 0x40, nullptr);
        for (int triad = 0; triad < MaxTriadNum; ++triad) {
            StringTemp[0] = '\0';
            says(table_text(Triad[triad]));
            space();
            paren_on();
            // WORKAROUND(decl): the named slot gives the image's `movsx eax`
            // (0x0046DBC0); the direct argument loads it into ecx.
            int slot_base = Bases[editor_tool].auto_forward_slots[triad];
            say_base(StringTemp, slot_base);
            paren_off();
            popup.item(StringTemp, triad);
        }
        int selected_triad = popup.exec();
        if (selected_triad >= 0) {
            // 0x0046DC1A reads both bases' regions before any test.
            int source_region = region_at(Bases[editor_tool].x, Bases[editor_tool].y);
            int target_region = region_at(Bases[target_base].x, Bases[target_base].y);
            // The Mac's `ok` flag (set before the tests, cleared on a ferry
            // or region failure); VC6 threads it into direct jumps: the
            // DESTNO block (0x0046DC9C) falls into the unlock and the
            // same-base store `or edi,-1` sits at 0x0046DD64. The slot write
            // has no bounds check.
            int ok = 1;
            if (editor_tool != target_base) {
                if (selected_triad == 1) {
                    if (!port_to_port(editor_tool, target_base)) {
                        ok = 0;
                    }
                } else if (selected_triad == 0 && target_region != source_region) {
                    ok = 0;
                }
            }
            if (ok) {
                Bases[editor_tool].auto_forward_slots[selected_triad] =
                    static_cast<int16_t>(editor_tool == target_base ? -1 : target_base);
            } else {
                parse_say(2, Triad[selected_triad], -1, -1);
                NetMsgPrimary.pop("DESTNO", 0x1388, 0, nullptr);
            }
        }
        NetDaemonNet.unlock_base(BaseIDCurrentSelected);
        return;
    }

    // Cursor sprite 1 applies a fake group-order marker or edits waypoints.
    if (cursor_sprite_1) {
        // 0x0046DD91..DE93: the live selection is read for the tests and
        // only stored to vehicle_id just before lock_veh (0x0046DF1D).
        if ((ConsoleGlobal.cursor_active_ == 0 ||
             ConsoleGlobal.selected_vehicle_ < 0) &&
            ConsoleGlobal.field_23D1C_ != 0) {
            ConsoleGlobal.set_cursor(tile_x, tile_y);
            vehicle_id = veh_fake(0, ConsoleGlobal.faction_id_);
            Vehs[vehicle_id].x = static_cast<int16_t>(tile_x);
            Vehs[vehicle_id].y = static_cast<int16_t>(tile_y);
            Vehs[vehicle_id].order = 0x18;
            Vehs[vehicle_id].waypoint_x[0] = static_cast<int16_t>(tile_x);
            Vehs[vehicle_id].waypoint_y[0] = static_cast<int16_t>(tile_y);
            Vehs[vehicle_id].state = 0;
            ConsoleGlobal.group(vehicle_id);
            return;
        }
        if (ConsoleGlobal.selected_vehicle_ < 0) return;
        vehicle_id = ConsoleGlobal.selected_vehicle_;
        // 0x0046DF0E reads the live editor-mode member, not the copy
        // captured before go_reset.
        if (NetDaemonNet.lock_veh(&vehicle_id, group_move_ != 0 ? 4 : 0,
                                  -1, -1, 0) != 0) {
            return;
        }
        // 0x0046DFBF: the locked vehicle always takes order 0x18, written in
        // each arm (Mac witness stores it after the state test in both arms).
        if ((Vehs[vehicle_id].state & 0x02000000U) != 0) {
            Vehs[vehicle_id].order = 0x18;
            Vehs[vehicle_id].state |= 0x02000200U;
            Vehs[vehicle_id].waypoint_x[Vehs[vehicle_id].waypoint_count] =
                static_cast<int16_t>(tile_x);
            Vehs[vehicle_id].waypoint_y[Vehs[vehicle_id].waypoint_count] =
                static_cast<int16_t>(tile_y);
            Vehs[vehicle_id].state &= ~0x00010000U;
        } else {
            Vehs[vehicle_id].order = 0x18;
            Vehs[vehicle_id].waypoint_x[0] = static_cast<int16_t>(tile_x);
            Vehs[vehicle_id].waypoint_y[0] = static_cast<int16_t>(tile_y);
            Vehs[vehicle_id].state &= ~0x02010000U;
            Vehs[vehicle_id].waypoint_count = 0;
            Vehs[vehicle_id].patrol_current_point = 0;
        }
        if (editor_mode != 0) ConsoleGlobal.group(vehicle_id);
        synch_veh(vehicle_id);
        NetDaemonNet.unlock_veh();
        if (ConsoleGlobal.cursor_active_ == 0) ConsoleGlobal.set_move(1);
        return;
    }

    // Original46E11F..E216 exits for every nonzero captured cursor mode.
    // A negative live selection takes cleanup only, without clearing the
    // order state; an out-of-table mode with a vehicle still clears it.
    if (cursor_mode != 0) {
        vehicle_id = ConsoleGlobal.selected_vehicle_;
        if (vehicle_id < 0) return;
        switch (cursor_mode) {
        case 4:
            // This is NetDaemon::veh_drop (0x00532140), not the unrelated
            // free vehicle-list helper at 0x005C0080.
            NetDaemonNet.veh_drop(vehicle_id, tile_x, tile_y);
            break;
        case 2:
            ConsoleGlobal.set_road_to(vehicle_id, tile_x, tile_y, 0x1B);
            break;
        case 3:
            ConsoleGlobal.set_road_to(vehicle_id, tile_x, tile_y, 0x1C);
            break;
        case 8:
            action_patrol(vehicle_id, tile_x, tile_y);
            break;
        case 10:
            action_arty(vehicle_id, tile_x, tile_y);
            break;
        case 11:
            ConsoleGlobal.set_bombing_run(vehicle_id, tile_x, tile_y);
            break;
        }
        ConsoleGlobal.field_23BE4_ = 0;
        return;
    }

    if ((GameDataStateStorage.fields_.game_state_ & STATE_SCENARIO_EDITOR) != 0 &&
        control_down && ConsoleControlTurnActive == 0) {
        ConsoleGlobal.set_view(1);
        ConsoleGlobal.set_cursor(tile_x, tile_y);
        auto_undo();
        editor(tile_x, tile_y, button);
        return;
    }

    // 0x0046E36D: the shift/control/right-menu dispatch is for nonzero
    // buttons; 0x0046E43A/E529 test game_more_preferences_ (+0x4) bit 0x100.
    if (button != 0) {
        if (HIBYTE(GetAsyncKeyState(VK_SHIFT))) {
            // 0x0046E3C1: the status-window branch has its own teardown;
            // right_menu and the recenter share 0x0046E4B0.
            if (control_down) {
                ConsoleStatusWin.set_loc(tile_x, tile_y);
                ConsoleStatusWin.redraw();
                ConsoleInfoWin.set_state(-1, 0);
                return;
            }
            if ((GameDataStateStorage.fields_.game_more_preferences_ & 0x100) == 0 &&
                ConsoleControlTurnActive == 0) {
                right_menu(tile_x, tile_y, pixel_x, pixel_y);
            } else {
                ConsoleGlobal.set_view(button);
                ConsoleGlobal.set_cursor(tile_x, tile_y);
                if (this == MapWinTable[0]) incremental_scroll_ = 1;
                set_center(tile_x, tile_y, 1);
                incremental_scroll_ = 0;
            }
            return;
        }
        if (((GameDataStateStorage.fields_.game_more_preferences_ & 0x100) != 0 ||
             map_view_index_ == 1) &&
            ConsoleControlTurnActive == 0) {
            right_menu(tile_x, tile_y, pixel_x, pixel_y);
            return;
        }
        // WORKAROUND(inline): budget probe, see click_probe.
        click_probe(1000); click_probe(1001); click_probe(1002); click_probe(1003);
        click_probe(1004); click_probe(1005); click_probe(1006); click_probe(1007);
    }

    if (map_view_index_ == 0) {
        if (ConsoleGlobal.cursor_active_ == 0 || button != 0 ||
            ConsoleControlTurnActive != 0 || ConsoleGlobal.edit_lock() != 0) {
            ConsoleGlobal.set_view(button);
            ConsoleGlobal.set_cursor(tile_x, tile_y);
        }
    }
    if (button != 0 && field_1DD7C_ > 1) return;

    int base_id = base_at(tile_x, tile_y);
    if (map_view_index_ != 1 && base_id >= 0 && button == 0 &&
        ConsoleControlTurnActive == 0) {
        // 0x0046E776/E7C1: an unseen or inaccessible base ends the click.
        if ((Bases[base_id].faction_id_current == ConsoleGlobal.faction_id_ ||
             (Bases[base_id].visibility & (1 << ConsoleGlobal.faction_id_)) != 0 ||
             (GameDataStateStorage.fields_.game_state_ & STATE_OMNISCIENT_VIEW) != 0) &&
            ((GameDataStateStorage.fields_.game_state_ & STATE_OMNISCIENT_VIEW) != 0 ||
             Bases[base_id].faction_id_current == ConsoleGlobal.faction_id_ ||
             spying(Bases[base_id].faction_id_current) != 0 ||
             (PlayersData[ConsoleGlobal.faction_id_]
                  .diplo_treaties[Bases[base_id].faction_id_current] & 1) != 0)) {
            set_center(tile_x, tile_y, 0);
            if (map_view_index_ != 0 && (view_flags_ & 0x40000000U) != 0)
                MapWinTable[0]->set_center(tile_x, tile_y, 0);
            TutWinBaseWindow.zoom(base_id, 0);
        }
        return;
    }

    if (this == MapWinTable[0]) incremental_scroll_ = 1;
    set_center(tile_x, tile_y, 1);
    incremental_scroll_ = 0;
    vehicle_id = veh_at(tile_x, tile_y);
    if (map_view_index_ != 1 && vehicle_id >= 0 &&
        Vehs[vehicle_id].faction_id == ConsoleGlobal.faction_id_ && button == 0 &&
        ConsoleControlTurnActive == 0 && ConsoleGlobal.edit_lock() == 0) {
        // 0x0046E957: activate has its own teardown before the final one
        // at 0x0046E9FC.
        ConsoleGlobal.activate(tile_x, tile_y, 0);
        return;
    }
}

// Original0x00467970 paints visible base destinations and the local faction's
// vehicle waypoint/transport routes over the map. Both record families are
// owned arrays in base.h and veh.h; no archive-shaped mirror is needed.
// Superseded seed deleted; seed paths below are historical Git provenance.
// ORIGINAL: 0x00467970 ?draw_base_dest@MapWin@@QAEXH@Z 0x00467970-0x00467DD9 FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["src/recovered/units/00467970.cpp", "Pinned original image review controls route precedence, cursor sprite dispatch, signed zoom, actual API imports and original member/data dependencies. Bounded compile and host controls do not establish game acceptance."], "reason": "Recover the genuine MapWin/Console owner operation using typed members, actual shared storage, virtual base APIs and full original branch evidence; keep seed and historical obligations."}
void MapWin::draw_base_dest(int draw_type) {
    int line_type;
    // One variable: the image keeps the base-route direction and the
    // vehicle's triad in the same frame slot.
    int direction;
    int drew = 0;
    if (view_flags_ & 0x40000U) {
        for (int base_id = 0; base_id < GameDataStateStorage.fields_.base_current_count_;
             ++base_id) {
            if (Bases[base_id].faction_id_current != ConsoleGlobal.faction_id_) {
                continue;
            }
            for (direction = 0; direction < 3; ++direction) {
                const int16_t destination = Bases[base_id].auto_forward_slots[direction];
                if (destination < 0) {
                    continue;
                }
                const int x = Bases[base_id].x;
                const int y = Bases[base_id].y;
                const int dest_x = Bases[destination].x;
                const int dest_y = Bases[destination].y;
                if (tile_in_view(x, y, 0) ||
                    tile_in_view(dest_x, dest_y, 0)) {
                    // The three cases fall through (no break): one store
                    // survives, reached by three dispatch tests, and
                    // line_type takes the frame's last slot ([ebp-0x20]).
                    switch (direction) {
                    case 0:
                        line_type = 10;
                    case 1:
                        line_type = 10;
                    case 2:
                        line_type = 10;
                    }
                    dest_line(x, Bases[base_id].y, dest_x, dest_y, line_type,
                              ConsoleGlobal.faction_id_, direction, 0, 3, 5, 0);
                    drew = 1;
                }
            }
        }
    }
    if (view_flags_ & 0xC00000U) {
        for (int veh_id = 0; veh_id < GameDataStateStorage.fields_.vehicle_current_count_;
             ++veh_id) {
            const int faction = Vehs[veh_id].faction_id;
            if (faction != ConsoleGlobal.faction_id_) {
                continue;
            }
            const uint32_t state = Vehs[veh_id].state & 0x01000200U;
            if (!((state == 0x01000200U && (view_flags_ & 0x400000U)) ||
                  (Vehs[veh_id].order == ORDER_MOVE_TO && (view_flags_ & 0x800000U)))) {
                continue;
            }
            const int proto_id = Vehs[veh_id].proto_id;
            direction = get_proto_triad(proto_id);
            if (state == 0x01000200U && (view_flags_ & 0x400000U)) {
                for (int i = 0; i < Vehs[veh_id].waypoint_count + (Vehs[veh_id].waypoint_count > 1); ++i) {
                    dest_line(Vehs[veh_id].waypoint_x[i % (Vehs[veh_id].waypoint_count + 1)],
                              Vehs[veh_id].waypoint_y[i % (Vehs[veh_id].waypoint_count + 1)],
                              Vehs[veh_id].waypoint_x[(i + 1) % (Vehs[veh_id].waypoint_count + 1)],
                              Vehs[veh_id].waypoint_y[(i + 1) % (Vehs[veh_id].waypoint_count + 1)],
                              Vehs[veh_id].proto_id, Vehs[veh_id].faction_id, direction,
                              (Vehs[veh_id].state & 0x01000200U) == 0x01000200U, 3, 5, 0);
                }
            } else {
                dest_line(Vehs[veh_id].x, Vehs[veh_id].y, Vehs[veh_id].waypoint_x[0], Vehs[veh_id].waypoint_y[0],
                          proto_id, faction, direction, (Vehs[veh_id].state & 0x01000200U) == 0x01000200U, 2, 2, 0);
                if (Vehs[veh_id].state & VSTATE_UNK_2000000) {
                    for (int point = 0; point < Vehs[veh_id].waypoint_count; ++point) {
                        dest_line(Vehs[veh_id].waypoint_x[point], Vehs[veh_id].waypoint_y[point],
                                  Vehs[veh_id].waypoint_x[point + 1],
                                  Vehs[veh_id].waypoint_y[point + 1], Vehs[veh_id].proto_id,
                                  Vehs[veh_id].faction_id, direction,
                                  (Vehs[veh_id].state & 0x01000200U) == 0x01000200U,
                                  2, 2, 0);
                    }
                }
            }
            drew = 1;
        }
    }
    if (draw_type != 0 && drew) {
        on_update();
    }
}

// ORIGINAL: 0x00468CD0 ?compute_clip@MapWin@@QAEHHHHPAURECT@@@Z 0x00468CD0-0x00468F8D FILE BYTE_EXACT
// symbol    ?compute_clip@MapWin@@QAEHHHHPAUtagRECT@@@Z
//           The same windows.h `typedef struct tagRECT` mangling every other
//           `RECT *` parameter in this tree carries; the bytes are the body below.
// TRIED: this->tile_center_dy_ (offset 0x1DDC0, matches self[0x7770] and the class's own field name) and the virtual-base offset table at *(int*)this (vbptr[1] gives the displacement, then +this+0x474 or +0x4c8) reproduce the two IntersectRect-source-rect and default-bottom reads; diverges early (#6) given the function's size (701 bytes, four scan loops) - not chased further.
// working copy - scaffold materialised by --work
// size      701 bytes
// prototype int (__thiscall ?compute_clip@MapWin@@QAEHHHHPAURECT@@@Z)(MapWin* this, int, int, int, RECT*)
// callers   3   call targets   1
// kind      game
// flags     frame;hidden;sp_ready;purged_ok
// calls     0x00462F00
// indirect  0x00468EF0 0x00468F58


int MapWin::compute_clip(int x, int y, int radius, RECT *clip) {
    RECT rect;
    int pixel_x;
    int pixel_y;
    int i;
    rect.left = 100000;
    int column = wrap_map_x(x - radius * 2);
    for (i = -radius; i <= radius; ++i) {
        if (on_map(column, y + i * 2)) {
            tile_to_pixel(column, y + i * 2, &pixel_x, &pixel_y);
            if (pixel_x < rect.left) {
                rect.left = pixel_x;
            }
        }
    }
    rect.right = 0;
    column = wrap_map_x(x + radius * 2 + 2);
    for (i = -radius; i <= radius; ++i) {
        if (on_map(column, y + i * 2)) {
            tile_to_pixel(column, y + i * 2, &pixel_x, &pixel_y);
            if (pixel_x > rect.right) {
                rect.right = pixel_x;
            }
        }
    }
    int row = y - radius * 2;
    rect.top = 100000;
    if (!on_map(x, row)) {
        rect.top = 0;
    } else {
        for (i = -radius; i <= radius; ++i) {
            tile_to_pixel(x + i * 2, row, &pixel_x, &pixel_y);
            if (pixel_y < rect.top) {
                rect.top = pixel_y;
            }
        }
    }
    rect.bottom = 0;
    row = y + radius * 2 + 2;
    if (!on_map(x, row)) {
        rect.bottom = pixel_height();
    } else {
        for (i = -radius; i <= radius; ++i) {
            tile_to_pixel(x + i * 2, row, &pixel_x, &pixel_y);
            if (pixel_y > rect.bottom) {
                rect.bottom = pixel_y;
            }
        }
    }
    rect.top -= tile_center_dy_;
    // WORKAROUND(decl): a named pointer to rect2_ for the first IntersectRect only; the image (0x00468EE3) forms &rect before &rect2_ there, the direct spelling the other way round.
    const RECT *bounds = &rect2_;
    if (IntersectRect(clip, &rect, bounds)) {
        if (radius == 0) {
            const int grow_y = (rect.bottom - rect.top) / 4;
            const int grow_x = (rect.right - rect.left) / 4;
            expand_rect(&rect, grow_x, grow_y);
        }
        IntersectRect(clip, &rect, &rect2_);
    }
    if (clip->right - clip->left > 0 && clip->bottom - clip->top > 0) {
        return 1;
    }
    return 0;
}

/*
Purpose: Generate the whole visible map - background, terrain, vehicles,
         overlays, base names, legend and territory wars. Three row-major
         scans walk the same window rectangle: rows come from view_origin_y_
         plus the scan index, columns start at view_origin_x_ biased by the
         ROW's parity - odd rows sit one tile right and take their column
         count from odd_row_columns_ where even rows take it from even_row_columns_ -
         and the column steps two tiles at a time because SMAC rows
         interleave.
         Each visited column is seam-wrapped once against MapLongitudeBounds
         unless the map is flat, then bounds-gated, then optionally gated by
         the two zoom rectangles at horizontal_damage_.left and vertical_damage_.left - whose
         own left/right order may be swapped on a cylindrical map, in which
         case membership is the union of the two arcs. The vehicle and
         overlay scans admit a two-tile margin around those rectangles.
         The overlay scan still calls tile_to_pixel even though it discards
         the pixel pair: the image does the same (0x0046A215), and the call
         cannot be dropped without changing behavior visible to a replacing
         callee.
// ORIGINAL: 0x00469CA0 ?gen_map@MapWin@@QAEXHH@Z 0x00469CA0-0x0046A292 FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Original469CA0..46A292; retired seed git:5605e9af:src/unrecovered/00469ca0.cpp records this identity and exact span."], "reason": "The three scan passes are implemented as a typed MapWin member over its owned viewport and damage rectangles, with the image's terrain, vehicle, overlay, label and legend helpers retained as real calls."}
// TRIED (retired seed git:5605e9af:src/unrecovered/00469ca0.cpp): faithful three-loop transcription matched through instruction #28 and diverged at
//            #29 on the i&1 parity scheduling in the row/column base
//            computation; hoisting `i & 1` to a temp changed nothing. The
//            body below spells the scans idiomatically instead.
// TRIED: 2026-09-21 variant deck (four spellings of the row/col base and
//            count select: inline ternary, hoisted parity temp, parity
//            between the two bases, if-selected count) - all four compile
//            gen_map to identical sizes (1488 bytes /c /O2 /Gy /GR- /GX,
//            1456 bytes with /Oy-) against the original's 1522, so the
//            parity spelling is byte-neutral and the ternary form stays.
//            The remaining extent gap is allocator-shaped: the image
//            memory-homes the vehicle/overlay scans' eight +/-2 zoom
//            margins at [ebp-0x30..-0x1c] through store-then-reload chains
//            inside a 0x38-byte frame, keeps the scan index in the dead a2
//            parameter slot and the third scan's column base in the dead a1
//            slot, and reloads MapLongitudeBounds once per iteration into a
//            register this tree re-reads; none of that is reachable by
//            spelling, and the emitted call/reference set (fill, both
//            bounds globals, MapIsFlat, tile_to_pixel, gen_terrain_poly,
//            draw_vehicles, gen_overlays, draw_base_names, draw_legend,
//            draw_wars, on_map) agrees with the image's nine targets.
// size      1522 bytes
// prototype void (__thiscall ?gen_map@MapWin@@QAEXHH@Z)(MapWin* this, int, int)
// callers   1   call targets   9
// kind      game
// flags     frame;hidden;sp_ready;purged_ok
// calls     0x00462F00 0x004632D0 0x00466CA0 0x00467DE0 0x004688E0 0x00469720 0x004698D0 0x004712A0 0x005D5250
*/
// NOTE: written for use WITHOUT the surrounding `#pragma inline_depth(0)` /
// `#pragma inline_depth(8)` pair. The image expands three helpers inline in
// every scan: on_map's bounds test (0x469D60..0x469D82, 0x469F0D..0x469F2E,
// 0x46A10D..0x46A12E), the seam wrap (0x469D31..0x469D5D and the two copies)
// and, in the terrain scan, gen_tile with a4 == 0 (0x469E02..0x469E4E: the
// flags word loads at 0x469E13 before the null-checked Buffer conversion and
// the nested on_map call at 0x469E4E is out of line with its result
// discarded). inline_depth(0) suppresses all of these, which is why the old
// body had to hand-copy them.
// The vehicle and overlay scans test the tile against both damage rectangles
// widened by two tiles. The image copies each rectangle through a pointer
// temporary (lea eax,[esi+0x21a58]; mov edx,eax at 0x469F42 and 0x46A142) and
// expands the same code in both scans: one inline taking the two rectangles
// by address. X is half-open and may wrap the seam; Y is inclusive.
static inline int tile_near_damage(int x, int y, const RECT *vertical,
                                   const RECT *horizontal) {
    RECT near_vertical;
    RECT near_horizontal;
    near_vertical = *vertical;
    near_horizontal = *horizontal;
    near_vertical.left -= 2;
    near_vertical.right += 2;
    near_vertical.top -= 2;
    near_vertical.bottom += 2;
    near_horizontal.left -= 2;
    near_horizontal.right += 2;
    near_horizontal.top -= 2;
    near_horizontal.bottom += 2;
    return (y >= near_vertical.top && y <= near_vertical.bottom &&
            (near_vertical.left > near_vertical.right && (MapIsFlat & 1) == 0
                 ? x >= near_vertical.left || x < near_vertical.right
                 : x >= near_vertical.left && x < near_vertical.right)) ||
           (y >= near_horizontal.top && y <= near_horizontal.bottom &&
            (near_horizontal.left > near_horizontal.right && (MapIsFlat & 1) == 0
                 ? x >= near_horizontal.left || x < near_horizontal.right
                 : x >= near_horizontal.left && x < near_horizontal.right));
}
void MapWin::gen_map(int a1, int a2) {
    int i;
    int row;
    int px;
    int py;
    if (a2 == 0) {
        if ((view_flags_ & 0x82000000) == 0 && incremental_scroll_ == 0) {
            GraphicWin::fill(0x41);
        }
        for (i = 0; i < rows_above_ + rows_below_ + 1; i++) {
            row = view_origin_y_ + i;
            const int odd = i & 1;
            const int start = view_origin_x_ + odd;
            const int count = odd ? odd_row_columns_ : even_row_columns_;
            for (int j = 0; j < count; j++) {
                const int col = start + j * 2;
                const int wrapped = wrap_map_x(col);
                // No margin here: the terrain scan reads the two damage
                // rectangles straight from the members (0x469D92..0x469E00).
                if (on_map(wrapped, row) &&
                    (incremental_scroll_ == 0 ||
                     (row >= vertical_damage_.top && row <= vertical_damage_.bottom &&
                      (vertical_damage_.left > vertical_damage_.right && (MapIsFlat & 1) == 0
                           ? wrapped >= vertical_damage_.left ||
                                 wrapped < vertical_damage_.right
                           : wrapped >= vertical_damage_.left &&
                                 wrapped < vertical_damage_.right)) ||
                     (row >= horizontal_damage_.top && row <= horizontal_damage_.bottom &&
                      (horizontal_damage_.left > horizontal_damage_.right && (MapIsFlat & 1) == 0
                           ? wrapped >= horizontal_damage_.left ||
                                 wrapped < horizontal_damage_.right
                           : wrapped >= horizontal_damage_.left &&
                                 wrapped < horizontal_damage_.right)))) {
                    // 0x469E02..0x469E53: gen_tile(wrapped, row, a1, 0)
                    // expanded inline (see gen_radius).
                    gen_tile_expanded(this, wrapped, row, a1, 0);
                }
            }
        }
    }

    for (i = 0; i < rows_above_ + rows_below_ + 1; i++) {
        row = view_origin_y_ + i;
        const int odd = i & 1;
        const int start = view_origin_x_ + odd;
        const int count = odd ? odd_row_columns_ : even_row_columns_;
        for (int j = 0; j < count; j++) {
            const int col = start + j * 2;
            const int wrapped = wrap_map_x(col);
            if (on_map(wrapped, row) &&
                (incremental_scroll_ == 0 ||
                 tile_near_damage(wrapped, row, &vertical_damage_, &horizontal_damage_))) {
                tile_to_pixel(wrapped, row, &px, &py);
                draw_vehicles(wrapped, row, px, py - tile_center_dy_, a1);
            }
        }
    }

    draw_base_names();

    if ((view_flags_ & 0x2000) != 0) {
        for (i = 0; i < rows_above_ + rows_below_ + 1; i++) {
            row = view_origin_y_ + i;
            const int odd = i & 1;
            const int start = view_origin_x_ + odd;
            const int count = odd ? odd_row_columns_ : even_row_columns_;
            for (int j = 0; j < count; j++) {
                const int col = start + j * 2;
                const int wrapped = wrap_map_x(col);
                if (on_map(wrapped, row) &&
                    (incremental_scroll_ == 0 ||
                     tile_near_damage(wrapped, row, &vertical_damage_, &horizontal_damage_))) {
                    // The pixel pair is discarded, as in the image (0x46A215).
                    tile_to_pixel(wrapped, row, &px, &py);
                    gen_overlays(wrapped, row);
                }
            }
        }
    }

    if ((view_flags_ & 0x20000) != 0) {
        draw_legend();
    }
    if ((view_flags_ & 0x100000) != 0) {
        draw_wars();
    }
}

// ORIGINAL: 0x0046A4A0 ?draw_tile@MapWin@@QAEXHHH@Z 0x0046A4A0-0x0046A52F FILE BYTE_EXACT
// working copy - scaffold materialised by --work
// size      143 bytes
// prototype void (__thiscall ?draw_tile@MapWin@@QAEXHHH@Z)(MapWin* this, int xCoord, int yCoord, int)
// callers   1   call targets   1
// kind      game
// flags     frame;hidden;sp_ready;purged_ok
// calls     0x0046A2A0

void MapWin::draw_tile(int a1, int a2, int a3) {
    int rowStart = view_origin_y_;
    int col = a1; int row = a2;
    if (row < rowStart) { return; }
    if (row >= rows_below_ + rows_above_ + rowStart) { return; }
    if ((MapIsFlat & 1) == 0) {
        int colStart = view_origin_x_;
        if (col < colStart) {
            col = MapLongitudeBounds + col;
        }
        if (col >= even_row_columns_ + odd_row_columns_ + colStart) {
            col = col - MapLongitudeBounds;
        }
    }
    int colStart2 = view_origin_x_;
    if (col < colStart2) { return; }
    if (col >= even_row_columns_ + odd_row_columns_ + colStart2) {
        return;
    }
    draw_radius(a1, row, 0, a3);
}

// ORIGINAL: 0x00470ED0 ?init_dummy@MapWin@@QAEXXZ 0x00470ED0-0x00470F68 FILE BYTE_EXACT
// working copy - scaffold materialised by --work
// size      152 bytes
// prototype void (__thiscall ?init_dummy@MapWin@@QAEXXZ)(MapWin* this)
// callers   1   call targets   2
// kind      game
// flags     hidden;sp_ready;purged_ok
// calls     0x005D4510 0x00644EF2

void MapWin::init_dummy() {
    int count;
    int i;
    int j;

    altitude_scale_ = 0x19;
    if (owned_ != 0) {
        free_if_set(owned_);
        owned_ = 0;
    }
    owned_ = static_cast<TerrainCacheEntry *>(mem_get(MapArea * sizeof(*owned_)));
    count = MapArea;
    if (count > 0) {
        i = 0;
        do {
            for (j = 0; j < 4; j++) {
                owned_[i].brightness[j] = 0xFF;
            }
            for (j = 0; j < 5; j++) {
                owned_[i].altitude[j] = 0xFF;
            }
            owned_[i].terrain_bits = 0;
            owned_[i].terrain_bits |= MapTiles[0].climate & 0xD0;
            i++;
        } while (i < MapArea);
    }
}

// Cache writes for one corner altitude and its detail nibble.
static inline void set_alt_cache(MapWin *w, int x, int y, int corner, int value) {
    if (w->owned_ != 0) {
        if (value >= 0x7F) {
            value = 0x7F;
        }
        w->owned_[(MapLongitudeBounds >> 1) * y + (x >> 1)].altitude[corner] =
            static_cast<unsigned char>(value);
    }
}

// The Mac masks value in place, then clears and ors the nibble in two
// statements (get_alt exact with that order).
static inline void set_alt_detail(MapWin *w, int x, int y, int corner, int value) {
    if (w->owned_ != 0 && corner != 0) {
        TerrainCacheEntry &entry =
            w->owned_[(MapLongitudeBounds >> 1) * y + (x >> 1)];
        const int shift = (corner - 1) * 4;
        value &= 0xF;
        entry.altitude_detail &= ~(0xF << shift);
        entry.altitude_detail |= value << shift;
    }
}

// ORIGINAL: 0x0046FE70 ?get_alt@MapWin@@QAEHHHH@Z 0x0046FE70-0x00470414 FILE BYTE_EXACT
// TRIED: get_alt_ratio() helper factoring the repeated scale-ratio computation (4 call sites collapsed to 1 call + reuse); recursive self-call kept inline per original; diverges at insn #3
// working copy - scaffold materialised by --work
// size      1444 bytes
// prototype int (__thiscall ?get_alt@MapWin@@QAEHHHH@Z)(MapWin* this, int, int, int)
// callers   8   call targets   1
// kind      game
// flags     frame;sp_ready;purged_ok
// calls     0x0046FE70


int MapWin::get_alt(int x, int y, int corner) {
    if (!on_map(x, y)) {
        return 0;
    }
    Map *tile = map_loc(x, y);
    if ((tile->climate & ~0x1F) < 0x60) {
        return 0;
    }
    int alt = tile->climate >> 5;
    TerrainCacheEntry *entry;
    int cached;
    if (owned_ == 0) {
        cached = 0;
    } else {
        entry = owned_ + ((MapLongitudeBounds >> 1) * y + (x >> 1));
        cached = entry->altitude[corner];
    }
    if (cached != 0xFF) {
        return static_cast<signed char>(cached);
    }
    int bonus = 0;
    const int direction = tile->visible[0] >> 24;
    // Original 0x0046FF47 zero-extends Arid; the other four table loads
    // sign-extend their bytes.
    if (tile->visible[0] & 2) {
        bonus = AltBonusArid[AltDirectionTable[corner + direction * 5]];
    } else if (tile->visible[0] & 1) {
        bonus = AltBonusMoist[AltDirectionTable[corner + direction * 5]];
    } else if (tile->visible[0] & 0x200) {
        bonus = AltBonusRainy[AltDirectionTable[corner + direction * 5]];
    } else if (tile->visible[0] & 0x100) {
        bonus = AltBonusFlat[AltDirectionTable[corner + direction * 5]];
    } else if (tile->visible[0] & 0x800) {
        bonus = AltBonusOcean[AltDirectionTable[corner + direction * 5]];
    }
    if (corner == 0) {
        int value = (alt - 3) * by_zoom(altitude_scale_, zoom_offset_);
        if (bonus > 0) {
            value += by_zoom(altitude_scale_, zoom_offset_) * bonus / 100;
            if (value >= 0x7F) {
                value = 0x7F;
            }
        } else if (bonus < 0) {
            value += by_zoom(altitude_scale_, zoom_offset_) * bonus / 100;
            if (value <= -0x7F) {
                value = -0x7F;
            }
        }
        set_alt_cache(this, x, y, 0, value);
        return value;
    }
    // The (corner - 1) row of the corner tables: four neighbours.
    int edge = 0;
    int sum = 0;
    int alt_sum = 0;
    int count = 0;
    for (;;) {
        int nx = wrap_map_x(CornerOffsetX[corner - 1][count] + x);
        int ny = CornerOffsetY[corner - 1][count] + y;
        if (!on_map(nx, ny) || (map_loc(nx, ny)->climate & ~0x1F) < 0x60) {
            sum = 0;
            alt_sum = 0xC;
            edge = 1;
            break;
        }
        sum += get_alt(nx, ny, 0);
        alt_sum += map_loc(nx, ny)->climate >> 5;
        if (++count >= 4) {
            break;
        }
    }
    int value = sum >> 2;
    // WORKAROUND(decl): the neighbour arms scale through a named local. Any
    // two of the four bonus sites named give the image's register choice at
    // 0x00470234 (none, one, three or all four do not): a local-count tie
    // that appeared with the by_zoom header inline, not a known source form.
    if (bonus > 0) {
        int scale = by_zoom(altitude_scale_, zoom_offset_);
        value += scale * bonus / 100;
        if (value >= 0x7F) {
            value = 0x7F;
        }
    } else if (bonus < 0) {
        int scale = by_zoom(altitude_scale_, zoom_offset_);
        value += scale * bonus / 100;
        if (value <= -0x7F) {
            value = -0x7F;
        }
    }
    // Each neighbour stores the value under its opposite corner; the Mac's
    // counter runs 0..3 with ((i + 2) & 3) + 1 as the corner (exact).
    for (int i = 0; i < 4; ++i) {
        int nx = wrap_map_x(CornerOffsetX[corner - 1][i] + x);
        int ny = CornerOffsetY[corner - 1][i] + y;
        if (on_map(nx, ny)) {
            set_alt_cache(this, nx, ny, ((i + 2) & 3) + 1, value);
            if (!edge) {
                set_alt_detail(this, nx, ny, ((i + 2) & 3) + 1,
                               alt_sum - (alt_at(nx, ny) << 2) + 4);
            } else {
                set_alt_detail(this, nx, ny, ((i + 2) & 3) + 1, 4);
            }
        }
    }
    return value;
}

// ORIGINAL: 0x00462F00 ?tile_to_pixel@MapWin@@QAEXHHPAHPAH@Z 0x00462F00-0x0046303C FILE BYTE_EXACT
// symbol    ?tile_to_pixel@MapWin@@QAEXHHPAH0@Z
// size      316 bytes
// prototype void (__thiscall ?tile_to_pixel@MapWin@@QAEXHHPAHPAH@Z)(MapWin* this, int xCoord, int yCoord, int*, int*)
// callers   18   call targets   1
// kind      game
// flags     frame;hidden;sp_ready;purged_ok
// calls     0x0046FE70
// Original0x00462F4D and0x00462F6B load the receiver's horizontal margin;
// 0x00462F95 reloads the original x argument for the out-of-view fallback.
// The four altitude samples use the unwrapped input coordinates, in4..1 order.
// LEVER: wrapped_x is seeded from tile_x before the width load and the seam
// add is width + tile_x (the image's `mov edx,eax / lea eax,[ebx+edx]`).
// Exact once the four samples are summed and shifted in one expression.
void MapWin::tile_to_pixel(int tile_x, int tile_y, int *pixel_x, int *pixel_y) {
    int wrapped_x = tile_x;
    int map_width = MapLongitudeBounds;
    int relative_x;
    bool in_view = false;
    if (tile_y >= view_origin_y_ &&
        tile_y < rows_below_ + rows_above_ + view_origin_y_) {
        int flat = MapIsFlat & 1;
        if (flat == 0) {
            if (tile_x < view_origin_x_) {
                wrapped_x = map_width + tile_x;
            }
            if (wrapped_x >= even_row_columns_ + odd_row_columns_ + view_origin_x_) {
                wrapped_x -= map_width;
            }
        }
        if (wrapped_x >= view_origin_x_ &&
            wrapped_x < even_row_columns_ + odd_row_columns_ + view_origin_x_) {
            in_view = true;
            relative_x = tile_x - view_origin_x_;
            if (flat == 0) {
                if (relative_x < 0) {
                    relative_x += map_width;
                } else if (relative_x >= map_width) {
                    relative_x -= map_width;
                }
            }
        }
    }
    if (!in_view) {
        relative_x = tile_x - view_origin_x_;
        if (relative_x > map_width / 2) {
            relative_x -= map_width;
        }
        if (relative_x < -(map_width / 2)) {
            relative_x += map_width;
        }
    }
    *pixel_x = tile_center_dx_ * (relative_x - 1) + margin_x_;
    int altitude = (get_alt(tile_x, tile_y, 4) + get_alt(tile_x, tile_y, 3) +
                    get_alt(tile_x, tile_y, 2) + get_alt(tile_x, tile_y, 1)) >> 2;
    *pixel_y = (tile_y - view_origin_y_ - 1) * tile_center_dy_ +
               margin_y_ - altitude;
}

// ORIGINAL: 0x004711A0 ?terrain_fixup@@YAXPAUMapWin@@@Z 0x004711A0-0x0047123B FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"reason":"Initialize the existing twelve-byte terrain cache through its named fields; preserve signed area tests and the first-tile climate source.","evidence":["Pinned4711F5/471206 write offsets0..3/4..8;47120F..471229 clears then masks first MapTiles climate into offset9; offsets10..11 are untouched.","Pinned4711E1..4711E3 uses signed JLE;47122B..471234 reloads MapArea and uses signed JL. Allocation remains unchecked."]}
// symbol    ?terrain_fixup@@YAXPAVMapWin@@@Z
// MapWin is a class here and a struct in the image, so the tag differs.
// TRIED: hoisting `base = owned_+offset` into its own statement before the `j = j+1` increment, to force add-before-inc ordering - same MISMATCH #30 'add' vs 'inc' either way (/O2 schedules inc first regardless of source order). similarity 0.9667, rebuilt_bytes == original_bytes (155).
// working copy - scaffold materialised by --work
// size      155 bytes
// prototype
// callers   1   call targets   2
// kind      game
// flags     frame;hidden;sp_ready;purged_ok
// calls     0x005D4510 0x00644EF2
void __cdecl terrain_fixup(MapWin * window) {
    int count2 = 0;
    if (window != 0) {
        if (window->owned_ != 0) {
            free_if_set(window->owned_);
            window->owned_ = 0;
        }
        window->owned_ = static_cast<TerrainCacheEntry *>(mem_get(MapArea * sizeof(*window->owned_)));
        if (MapArea > 0) {
            do {
                int j;
                for (j = 0; j < 4; j++) {
                    window->owned_[count2].brightness[j] = 0xFF;
                }
                for (j = 0; j < 5; j++) {
                    window->owned_[count2].altitude[j] = 0xFF;
                }
                window->owned_[count2].terrain_bits = 0;
                const unsigned char first_climate = MapTiles[0].climate;
                window->owned_[count2].terrain_bits |= first_climate & 0xd0;
                count2 = count2 + 1;
            } while (count2 < MapArea);
        }
    }
}


/*
Purpose: Check whether the coordinates are on the map.
// ORIGINAL: 0x004712A0 ?on_map@@YAHHH@Z 0x004712A0-0x004712CC BYTE_EXACT
// body      src/map.h
// size      44 bytes
// prototype BOOL (__cdecl ?on_map@@YAHHH@Z)(int xCoord, int yCoord)
// callers   7   call targets   0
// kind      game
// flags     frame;hidden;sp_ready;purged_ok
// calls     (none)
Return Value: Are the coordinates on the map? true/false
Status: Complete
*/
// BODY IN map.h, as `MEASURED inline`: the image writes it out at
// some call sites and calls it at others, and a .cpp definition is only ever
// one of those. The marker stays here because that is where the catalogue
// reads it.



// Reset only the five altitude samples, retaining brightness, terrain and
// detail. MapArea is tested as signed and re-read after each complete row.
// The existing cache receiver/storage model supports this source home;
// original invocation and method spelling remain unresolved.
// ORIGINAL: 0x0046FC30 sub_46fc30 0x0046FC30-0x0046FC7B BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned01901cbf7196b0c5d0df9540a029520f5df8fd9a6b343deef8b5663872805fcf full75-byte span46FC30..46FC7B independently decodes to receiver+4 null gate, signed MapArea949884 count/reload, fiveFF byte writes at4..8 and12-byte row advance; terminatingRET fixes exclusive bound. Ghidra candidate is discovery provenance, not original-name evidence.", "MapWin owned_ TerrainCacheEntry* is source-bound at+4; real cache allocation uses MapArea*12. Existing clear_terrain46FD90 and clear_alt46FB90 access identical storage/domain; TerrainCacheEntry altitude[5] owns offsets4..8. No new allocation/type or fixed-address view is introduced.", "Bounded original direct/absolute-pointer/caller search found no reference. Negative search does not prove unused; exact original receiver class spelling and invocation remain obligations, not inferred from adjacency. recovery/tasks/map-cache-all-altitude-owner-oct10.json authorizes reviewed source home. No new historical byte claim."], "reason": "Recover the complete altitude-only terrain-cache reset through existing MapWin storage. Source role/name is descriptive; original invocation and nominal method name remain unresolved."}
// symbol    ?clear_all_altitude@MapWin@@QAEXXZ
void MapWin::clear_all_altitude() {
    if (owned_ != 0) {
        for (int tile = 0; tile < MapArea; ++tile) {
            for (int sample = 0; sample < 5; ++sample) {
                owned_[tile].altitude[sample] = 0xFF;
            }
        }
    }
}

// ORIGINAL: 0x0046FC80 ?UNK6@MapWin@@QAEXHHH@Z 0x0046FC80-0x0046FCD3 FILE BYTE_EXACT
// TRIED: naming the three tables `static int *const` - /O2 then folds the
//   0x66F440-0x66EFBC pair into one walking pointer with an `add`, which the
//   image never does: it keeps each table as its own SIB-indexed base. Spelled
//   `extern int NAME[]` (map.h's arrays) the addresses stay unknown at compile
//   time and the folding cannot happen. MISMATCH #23.
// size      83 bytes
// callers   0   call targets   0
// kind      game
// flags     frame;hidden;sp_ready;purged_ok
// calls     (none)
// TRIED: `reinterpret_cast<int *>(owned_)[idx * 3]` (one load, the image's
//   shape) versus `(*reinterpret_cast<int **>(owned_))[idx * 3]` (two) - the
//   second scores 26 of 30, the first 21 of 30, because with it VC6 folds
//   `RadiusRange[a3 + 1]` into `[eax*4 + 4]` where the image holds
//   `[eax*4 + 0x66f8c8]`: map.h's RadiusRange is a const header array, so its
//   address is a per-TU constant and the +1 becomes a displacement instead of
//   part of an absolute base. An `extern` RadiusRange would give the image's
//   disp32 shape but moves the array's linkage in every TU that uses it.
void MapWin::UNK6(int UNUSED(x) x, int UNUSED(y) y, int radius) {
    if (owned_ != 0) {
        int i = 0;
        int count = RadiusRange[radius + 1];
        if (count > 0) {
            do {
                // The original ignores x/y: these are offsets around
                // owned_, not around a selected tile. They can be negative,
                // so an ordinary allocation starting at owned_ is unsafe
                // for such radii. No centering, wrapping or guard is added.
                // Original 0x0046FC9C reloads the full-width word at
                // 0x00949870 here, not the half-width MapLongitude stride.
                int idx = RadiusOffsetY[i] * (MapLongitudeBounds >> 1)
                        + (RadiusOffsetX[i] >> 1);
                TerrainCacheEntry *entry = owned_ + idx;
                ++i;
                *reinterpret_cast<uint32_t *>(entry->brightness) = 0xFFFFFFFFu;
            } while (i < count);
        }
    }
}

// ORIGINAL: 0x0046FB90 ?clear_alt@MapWin@@QAEXHHH@Z 0x0046FB90-0x0046FC29 FILE BYTE_EXACT
// TRIED: 153/153 bytes (edit distance 1 pair, same total size).
// Original writes the -1 fill via `or edx,0xffffffff` into a register
// it already holds, then stores that register (2 ops); every source
// form tried here - a direct `*rec = -1`, a named `fill` temp shared
// between the int32 and byte stores, writing the byte store before the
// int32 store - still lowers to a single fused `mov dword ptr[rec],-1`
// (equal cost, different bytes). ~10 tries; not found.
// size      153 bytes
// callers   1   call targets   0
// kind      game
// flags     frame;hidden;sp_ready;purged_ok
// calls     (none)
void MapWin::clear_alt(int x, int y, int radius) {
    if (owned_ != 0) {
        int i = 0;
        int count = RadiusRange[radius + 1];
        if (count > 0) {
            // Original 0x0046FBB2 loads full x bounds, halved only for
            // cache indexing; wrapping and coordinate gates use full width.
            int width = MapLongitudeBounds;
            do {
                int dx = RadiusOffsetX[i] + x;
                if ((MapIsFlat & 1) == 0) {
                    if (dx < 0) {
                        dx += width;
                    } else if (dx >= width) {
                        dx -= width;
                    }
                }
                int dy = RadiusOffsetY[i] + y;
                if (dy >= 0 && dy < MapLatitudeBounds && dx >= 0 && dx < width) {
                    TerrainCacheEntry &cell =
                        owned_[(width >> 1) * dy + (dx >> 1)];
                    for (int k = 0; k < 5; k++) {
                        cell.altitude[k] = -1;
                    }
                    // The original reloads width only after a valid store.
                    width = MapLongitudeBounds;
                }
                i++;
            } while (i < count);
        }
    }
}

// The original invalidates brightness around the cache origin, then resets
// altitude data around the requested tile. UNK6 owns the first typed walk.
// ORIGINAL: 0x0046FD20 ?UNK8@MapWin@@QAEXHHH@Z 0x0046FD20-0x0046FD83 FILE BYTE_EXACT
void MapWin::UNK8(int x, int y, int radius) {
    if (owned_ != 0) {
        int i = 0;
        const int count = RadiusRange[radius + 1];
        if (count > 0) {
            do {
                const int index =
                    RadiusOffsetY[i] * (MapLongitudeBounds >> 1) +
                    (RadiusOffsetX[i] >> 1);
                TerrainCacheEntry *entry = owned_ + index;
                ++i;
                *reinterpret_cast<uint32_t *>(entry->brightness) = 0xFFFFFFFFu;
            } while (i < count);
        }
    }
    clear_alt(x, y, radius);
}

// ORIGINAL: 0x0046FCE0 ?UNK7@MapWin@@QAEXXZ 0x0046FCE0-0x0046FD1A FILE BYTE_EXACT
// size      58 bytes
// prototype void (__thiscall ?UNK7@MapWin@@QAEXXZ)(MapWin* this)
// callers   0   call targets   0
// kind      game
// flags     hidden;sp_ready;purged_ok
// calls     (none)
// Original 0x0046FCE8/0x0046FD09 tests and reloads signed MapArea.
// Only brightness bytes 0..3 are reset; the five altitude bytes and
// terrain/detail fields remain untouched.
void MapWin::UNK7() {
    if (owned_ != 0) {
        for (int i = 0; i < MapArea; ++i) {
            for (int j = 0; j < 4; ++j) {
                owned_[i].brightness[j] = 0xFF;
            }
        }
    }
}

// ORIGINAL: 0x0046FE00 ?get_relative_alt@MapWin@@QAEHHHH@Z 0x0046FE00-0x0046FE67 FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"reason":"Read the named terrain detail word with the original full-width row stride and x86 masked shift semantics.","evidence":["Pinned46FE39 loads949870 (MapLongitudeBounds), then arithmetic-halves it; MapLongitude is already a half-width stride and is not this operand.","Pinned46FE4D reads word at record+0A;46FE52..46FE5B reduces detail-derived shift through CL and x86 count masking. Preserve direct unchecked row access after get_alt."]}
// working copy - scaffold materialised by --work
// size      103 bytes
// prototype int (__thiscall ?get_relative_alt@MapWin@@QAEHHHH@Z)(MapWin* this, int, int, int)
// callers   4   call targets   1
// kind      game
// flags     frame;hidden;sp_ready;purged_ok
// calls     0x0046FE70

int MapWin::get_relative_alt(int x, int y, int detail) {
    get_alt(x, y, detail);
    return get_relative_alt_raw(x, y, detail);
}


// Fixed-slot bindings carried from 00462870.cpp

// ORIGINAL: 0x00462870 ?clear@MapWin@@QAEXH@Z 0x00462870-0x00462959 FILE BYTE_EXACT
// HOMED 2026-09-04 from the 0x00462870 artifact; the artifact's
// `g_9392c0`/`g_939340`/`g_009392b8`/`g_00949870`/`g_00949874` are the
// ConsoleGlobal's cursor_history_x_/cursor_history_y_/cursor_history_index_
// members (console.h) and the tree's
// MapLongitudeBounds / MapLatitudeBounds (map.h), and `g_00939e5c` is the new
// IfaceScreenWidth binding above. Measured in the tree: 8/65.
// Exact with the `? 0 : -6` ternary, zoom before view_flags_, and the
// cursor index read directly.
// working copy - scaffold materialised by --work
// size      233 bytes
// prototype void (__thiscall ?clear@MapWin@@QAEXH@Z)(MapWin* this, int)
// callers   12   call targets   1
// kind      game
// flags     frame;sp_ready;purged_ok
// calls     0x00644EF2

void MapWin::clear(int index) {
    map_view_index_ = index;
    zoom_offset_ = IfaceScreenWidth >= 1000 ? 0 : -6;
    view_flags_ = 0;
    view_active_ = (index == 0);

    int halfHeight = MapLatitudeBounds / 2;
    center_y_ = halfHeight;
    int halfWidth = MapLongitudeBounds / 2;
    center_x_ = (halfWidth ^ halfHeight) & 1 ^ halfWidth;

    if (index == 0) {
        int cy = ConsoleGlobal.cursor_history_y_[ConsoleGlobal.cursor_history_index_];
        int cx = ConsoleGlobal.cursor_history_x_[ConsoleGlobal.cursor_history_index_];
        if (cy >= 0 && cy < MapLatitudeBounds && cx >= 0 && cx < MapLongitudeBounds) {
            center_x_ = cx;
            center_y_ = ConsoleGlobal.cursor_history_y_[ConsoleGlobal.cursor_history_index_];
        }
    }

    cursor_resource_id_ = 0x7f00;
    cursor_sprite_ = 0;
    if (owned_ != 0) {
        free_if_set(owned_);
        owned_ = 0;
    }
}


// THE VISIBILITY RECORD, one 0xC-byte slot per half-map column and row, that
// `owned_` points at. Bytes 0..3 hold the four cached corner brightnesses
// (FF = "not computed", 80 = neutral zero) and bytes 10 and 11
// hold the four altitude-detail nibbles `get_alt` leaves behind for the same
// four corners. get_brighting walks it, so the helper is spelled once here and
// expanded at every site - the image computes the address inline at each of
// them, and a plain .cpp function would cost a `call` the image does not make.
static inline TerrainCacheEntry *brighting_tile(
    TerrainCacheEntry *owned, int row, int col_half) {
    return owned + ((MapLongitudeBounds >> 1) * row + col_half);
}

// Fixed-slot bindings carried from 00470550.cpp

// RECOVERY_ASSOCIATED: v1 switch_targets 0x00470550 0x00470778 0x00470788 0x004706EE
// ORIGINAL: 0x00470550 ?get_brighting@MapWin@@QAEHHHH@Z 0x00470550-0x00470776 FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"reason":"Read current lighting storage without adding lazy initialization or table writes to brightness lookup.","evidence":["Pinned470550..470776 calls get_alt four times and dispatches its lookup through470778;470704/47071D/470736/47074C read signed table bytes directly, without calling the initializer or quick_root.","mapwin_system_init at471030 owns the explicit compute_lighting_table call;470420..470536 owns the four49-byte table writes. Lookup before startup must retain the existing zero-initialized storage rather than generate values on demand."]}
// HOMED 2026-09-04 from the 0x00470550 artifact. 16/202 in the tree. The
// The image reads all four runs through the one biased base
// MapLightingTable - 8 (0x7F6680, +0x31/+0x62/+0x93), without range checks.
// TRIED: chained-OR bounds check vs nested ifs, and caching `this` in a named local before the owned_==0 check - none change when the compiler spills `this` to [ebp-4] relative to the row/col bound-check jumps (MISMATCH #6 'push' vs 'mov'); not chased further. Switch-table index math (v1..v4 nibble packing, per-case table*7 stride) is a faithful transcription.
// working copy - scaffold materialised by --work
// size      550 bytes
// prototype int (__thiscall ?get_brighting@MapWin@@QAEHHHH@Z)(MapWin* this, int, int, int)
// callers   1   call targets   1
// kind      game
// flags     frame;sp_ready;purged_ok
// calls     0x0046FE70


int MapWin::get_brighting(int x, int y, int corner) {
    if (!on_map(x, y)) {
        return 0;
    }
    int v0;
    if (owned_ == 0) {
        v0 = 0;
    } else {
        v0 = brighting_tile(owned_, y, x >> 1)->brightness[corner];
    }
    if (v0 != 0xff) {
        return v0 - 0x80;
    }
    if (alt_at(x, y) < ALT_SHORE_LINE) {
        brighting_tile(owned_, y, x >> 1)->brightness[corner] = 0x80;
        return 0;
    }
    get_alt(x, y, 1);
    int v1 = get_relative_alt_raw(x, y, 1);
    get_alt(x, y, 2);
    int v2 = get_relative_alt_raw(x, y, 2);
    get_alt(x, y, 3);
    int v3 = get_relative_alt_raw(x, y, 3);
    get_alt(x, y, 4);
    int v4 = get_relative_alt_raw(x, y, 4);
    // The original indexes each 7x7 run from nibble 1 without a range check;
    // a zero nibble reads the bytes in front of the run.
    switch (corner) {
    case 0:
        v0 = MapLightingTable[v1 * 7 + v2 - 8];
        break;
    case 1:
        v0 = MapLightingTable[v2 * 7 + v3 + 0x31 - 8];
        break;
    case 2:
        v0 = MapLightingTable[v3 * 7 + v4 + 0x62 - 8];
        break;
    case 3:
        v0 = MapLightingTable[v4 * 7 + v1 + 0x93 - 8];
        break;
    }
    brighting_tile(owned_, y, x >> 1)->brightness[corner] = (unsigned char)(v0 + 0x80);
    return v0;
}

// RECOVERY_ASSOCIATED: v1 switch_targets 0x00470420 0x00470538 0x00470548 0x00470483
// ORIGINAL: 0x00470420 ?compute_lighting_table@MapWin@@QAEXXZ 0x00470420-0x00470536 BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence":["The original 0x00470420..0x00470536 body fills four 49-byte tables using quick_root; its retired transcription remains in Git history","src/mapwin.cpp: MapLightingTable bounds 0x007F6688..0x007F674C and corner_light_value/get_brighting consumers","src/general.h: quick_root(int)","Pinned470420..470536 never consumes incoming ECX: first ECX access at470460 is MOV ECX,-3 before all quadrant dispatch; startup471033 makes the direct call without setting a receiver. The initializer is static and writes the shared lighting tables."],"reason":"Build the four 7-by-7 signed corner-light tables in their source-owned storage using the existing integer-root routine."}
// symbol    ?compute_lighting_table@MapWin@@SAXXZ
void MapWin::compute_lighting_table() {
    int x;
    int y;
    for (int quadrant = 0; quadrant < 4; ++quadrant) {
        for (int i = 1; i < 8; ++i) {
            for (int j = 1; j < 8; ++j) {
                switch (quadrant) {
                case 0:
                    x = i - 4;
                    y = j - 4;
                    break;
                case 1:
                    x = 4 - j;
                    y = i - 4;
                    break;
                case 2:
                    x = 4 - i;
                    y = 4 - j;
                    break;
                case 3:
                    x = j - 4;
                    y = 4 - i;
                    break;
                }
                x *= 100;
                y *= 100;
                const int root = quick_root(y * y + x * x);
                int light = -3 * (x + y);
                if (root != 0) {
                    light /= root;
                }
                MapLightingTable[quadrant * 49 + i * 7 + j - 8] = static_cast<signed char>(light);
            }
        }
    }
}

// Fixed-slot bindings carried from 00470790.cpp
// ORIGINAL: 0x00470790 ?get_point_light@MapWin@@QAEHHHH@Z 0x00470790-0x00470917 FILE BYTE_EXACT
// HOMED 2026-09-04 from the 0x00470790 artifact. 22/139 under /O2 /GX.
// These original storage identities have named bindings here or in map.h:
// g_00685684 = AltDirectionTable, g_00685A24/g_00685B60/g_007F6750 =
// AltLightBit1/the window's alt_light_bit2/AltLightBit200; the two remaining
// CornerOffset tables map.h defines, g_0094988C = MapIsFlat (map.h), and the
// tile read is `*map_tiles`/`*MapRowStride`. Two spellings measured:
// TRIED: `map_loc(a1, a2)->bit2` for the tile read - 6/139, and the image's
//            `mov eax,[0x68faf0]` came out relocation-masked to `[0]`; the
//            explicit `*map_tiles` + `*MapRowStride` form reads the same two
//            globals in the image's order and scored 9/139.
// LEVER: the neighbour walk as an up-counting `for (j = 0; j < 4; ++j)` over
//            `CornerOffsetX[a3-1]` / `CornerOffsetY[a3-1]` with the corner
//            arguments `(j+1)&3` and `(j+2)&3`, instead of the do/while that
//            carries a down-counting 0xfffffffe counter and its `check` temp
//            - 9/139 -> 22/139, and the frame drops two slots.
// TRIED: none confirmed byte-exact; MISMATCH #4 'mov' vs 'push' - the do/while neighbour-sum loop's register pressure does not reproduce the original's ebp-frame local layout.
// size      391 bytes
// prototype int (__thiscall ?get_point_light@MapWin@@QAEHHHH@Z)(MapWin* this, int, int, int)
// callers   1   call targets   1
// kind      game
// flags     frame;hidden;sp_ready;purged_ok
// calls     0x00470550

// The image's neighbour wraps reload MapLongitudeBounds per arm (map.h's
// flat-first wrap_map_x).
int MapWin::get_point_light(int x, int y, int corner) {
    int total = 0;
    int localLight = 0;

    unsigned int rec = MapTiles[static_cast<int>(MapLongitude) * y + (x >> 1)].visible[0];
    if (rec & 1) {
        const int shade = static_cast<int>(rec) >> 0x18;
        if (shade >= 0) {
            localLight = AltLightBit1[AltDirectionTable[corner + shade * 5]];
        }
    } else if (rec & 2) {
        const int shade = static_cast<int>(rec) >> 0x18;
        if (shade >= 0) {
            localLight = TerrainLandmarkStorageWindowData
                             .alt_light_bit2[AltDirectionTable[corner + shade * 5]];
        }
    } else if (rec & 0x200) {
        const int shade = static_cast<int>(rec) >> 0x18;
        if (shade >= 0) {
            localLight = AltLightBit200[AltDirectionTable[corner + shade * 5]];
        }
    }

    if (corner == 0) {
        for (int i = 0; i < 4; ++i) {
            total += get_brighting(x, y, i);
        }
        return (total >> 2) + localLight;
    }

    for (int j = 0; j < 4; ++j) {
        const int prev_corner = j - 3;
        total += get_brighting(wrap_map_x(x + CornerOffsetX[corner - 1][j]),
                               y + CornerOffsetY[corner - 1][j], prev_corner & 3);
        total += get_brighting(wrap_map_x(x + CornerOffsetX[corner - 1][j]),
                               y + CornerOffsetY[corner - 1][j], (j - 2) & 3);
    }

    return (total >> 3) + localLight;
}

// Fixed-slot bindings carried from 00462980.cpp

// ORIGINAL: 0x00462980 ?calculate_dimensions@MapWin@@QAEXXZ 0x00462980-0x00462EFA FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned462D82/462DB1 load initial or bypass count;462DA2/462DEB/462E1A reload after each row. Third pass keeps the prior count and retests owned_ at462DF8.", "Pinned stores brightness0..3 and altitude4..8; terrain/detail9..11 remain untouched. No allocation, range guard or safety fix is introduced.", "GraphicWin inherits Win then Buffer; Win size0x444 and Buffer DIB biWidth/biHeight0x80/0x84 identify GraphicWin offsets0x4C4/0x4C8. MapWin virtually inherits GraphicWin and Console inherits MapWin.", "Pinned462A23/462A57/462B23 read width and462A3E/462A77/462B6A read stored signed height independently. Pinned463058 onward compares pixel width before negative stored height; the short circuit and output-write paths are retained.", "Pinned Font init calls462E5D/462E9C/462EE1 load the LPCSTR global691B2C for fonts A/C/B with styles0/2/1. interface_fonts.h declares LPCSTR DefaultFontFace; font.h declares Font::init(LPCSTR,int,int); each call reloads the global pointer."], "reason": "Invalidate the existing cache through named brightness/altitude fields while retaining the original shared signed area-count flow. Use the genuine virtual GraphicWin/Buffer DIB members rather than a fixed MapWin base displacement; preserve original read points and signed-height arithmetic. Restore Font::init pointer arguments rather than treating a font-name character as an address."}
// size      1402 bytes
// prototype void (__thiscall ?calculate_dimensions@MapWin@@QAEXXZ)(MapWin* this)
// callers   3   call targets   1
// kind      game
// flags     hidden;sp_ready;purged_ok
// calls     0x00618F40
void MapWin::calculate_dimensions() {
    margin_x_ = 0;
    margin_y_ = 0;
    const int zoom_scale = (by_zoom(50, zoom_offset_) + 1) / 4;
    zoom_unit_ = zoom_scale;
    if (zoom_scale < 1) {
        zoom_unit_ = 1;
    }
    // The sizes are derived from the stored fields (VC6 forwards the stored
    // values), with only tile_width a local. The image divides with signed
    // IDIV; mapwin.h still declares tile_center_dx_..zoom_unit_ uint32_t, so
    // the reads feeding a division are cast to int.
    half_tile_height_ = zoom_unit_ * 2;
    tile_center_dx_ = half_tile_height_ * 2;
    tile_center_dy_ = half_tile_height_;
    const int tile_width = half_tile_height_ * 4;
    tile_pixel_width_ = tile_width;
    tile_pixel_height_ = zoom_unit_ * 4;
    odd_row_columns_ = (pixel_width() + tile_width - 1) / tile_width;
    rows_above_ = (tile_pixel_height_ - dib_.bmiHeader.biHeight + static_cast<int>(half_tile_height_) - 1) / tile_pixel_height_;
    even_row_columns_ = (pixel_width() + tile_center_dy_ * 2 + tile_width - 1) / tile_width;
    rows_below_ = (tile_pixel_height_ - dib_.bmiHeader.biHeight + static_cast<int>(half_tile_height_) - 1) / tile_pixel_height_;
    if (this == static_cast<MapWin *>(&ConsoleGlobal)) {
        const int y = center_y_;
        const int x = center_x_;
        MapWinPrimaryCorner.left = x;
        MapWinPrimaryCorner.top = y;
        MapWinPrimaryCorner.right = x;
        MapWinPrimaryCorner.bottom = y;
        const int rows = rows_above_;
        const int columns = odd_row_columns_;
        expand_rect(&MapWinPrimaryCorner, columns, rows);
        expand_rect(&MapWinPrimaryCorner, -4, -4);
        MapWinPrimaryCorner.bottom -= 2;
    }
    if (odd_row_columns_ > MapLongitudeBounds / 2) {
        odd_row_columns_ = MapLongitudeBounds / 2;
        even_row_columns_ = odd_row_columns_ + 1;
        margin_x_ = (pixel_width() - odd_row_columns_ * tile_pixel_width_) / 2;
    }
    if (rows_above_ > MapLatitudeBounds / 2) {
        rows_above_ = MapLatitudeBounds / 2;
        rows_below_ = rows_above_ + 1;
        margin_y_ = (pixel_height() - tile_pixel_height_ * rows_above_) / 2;
    }
    odd_row_columns_ = odd_row_columns_ < MapLongitudeBounds / 2 ? odd_row_columns_
                                                         : MapLongitudeBounds / 2;
    even_row_columns_ = even_row_columns_ < MapLongitudeBounds / 2 ? even_row_columns_
                                                         : MapLongitudeBounds / 2;
    view_origin_y_ = center_y_ - rows_above_;
    view_origin_y_ = range(view_origin_y_, -2, MapLatitudeBounds + (2 - rows_above_) * 2);
    view_origin_x_ = xrange(center_x_ - odd_row_columns_);
    if (MapIsFlat & 1) {
        view_origin_x_ = range(view_origin_x_, -4, MapLongitudeBounds + (2 - odd_row_columns_) * 2);
    }
    view_origin_x_ = ((view_origin_x_ ^ view_origin_y_) & 1) ^ view_origin_x_;
    int fog_width;
    // WORKAROUND(decl): each fog extent goes through a block-local scaled
    // value, so by_zoom's shift finishes in eax before the copy as in the
    // image (0x00462CC7, 0x00462D0E); the Mac stores by_zoom's result directly.
    // Measured 2026-11-23: the Mac form (both fields from `?:`, then
    // `field /= 3` for all three) is 25 rows, registers only (sar after the
    // copy, a constant 1/0xff register); with a named-result by_zoom 21.
    if ((view_flags_ & 2) && zoom_offset_ > -11) {
        int scaled = by_zoom(12, zoom_offset_);
        fog_width = scaled;
    } else {
        fog_width = 0;
    }
    fog_width_ = fog_width;
    int fog_height;
    if ((view_flags_ & 2) && zoom_offset_ > -11) {
        int scaled = by_zoom(4, zoom_offset_);
        fog_height = scaled;
    } else {
        fog_height = 0;
    }
    fog_height_ = fog_height;
    altitude_scale_ = 0x19;
    if (GameDataStateStorage.fields_.game_more_preferences_ & 0x10000) {
        altitude_scale_ = 8;
        fog_width_ = fog_width / 3;
        fog_height_ = fog_height / 3;
    }
    if (altitude_scale_ != cached_altitude_scale_) {
        cached_altitude_scale_ = altitude_scale_;
        clear_all_altitude();
    }
    if (zoom_offset_ != static_cast<int>(cached_zoom_offset_)) {
        UNK7();
        clear_all_altitude();
        cached_zoom_offset_ = zoom_offset_;
        int size = tile_pixel_height_ * 5 / 16;
        if (size > 12) {
            size = 12;
        }
        if (font_a_size_ != size) {
            font_a_size_ = size;
            font_a_.init(DefaultFontFace, size, 0);
        }
        size = tile_pixel_height_ * 5 / 16;
        if (size > 12) {
            size = 12;
        }
        if (font_c_size_ != size) {
            font_c_size_ = size;
            font_c_.init(DefaultFontFace, size, 2);
        }
        size = tile_pixel_height_ * 2 / 5;
        if (size > 12) {
            size = 12;
        }
        if (font_b_size_ != size) {
            font_b_size_ = size;
            font_b_.init(DefaultFontFace, size, 1);
        }
    }
}

// ORIGINAL: 0x00463040 ?pixel_to_tile@MapWin@@QAEHHHPAHPAH@Z 0x00463040-0x004632CC FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["GraphicWin inherits Win then Buffer; Win size0x444 and Buffer DIB biWidth/biHeight0x80/0x84 identify GraphicWin offsets0x4C4/0x4C8. MapWin virtually inherits GraphicWin and Console inherits MapWin.", "Pinned462A23/462A57/462B23 read width and462A3E/462A77/462B6A read stored signed height independently. Pinned463058 onward compares pixel width before negative stored height; the short circuit and output-write paths are retained."], "reason": "Use the genuine virtual GraphicWin/Buffer DIB members rather than a fixed MapWin base displacement; preserve original read points and signed-height arithmetic."}
// symbol    ?pixel_to_tile@MapWin@@QAEHHHPAH0@Z
//           VC6 merges the two identical `int *` argument types into the
//           back-reference `0`, so the definition emits `PAH0` where the
//           catalogue spells `PAHPAH`. Same two pointers, one mangling.
// TRIED: MISMATCH #10 'lea' vs 'cmp' - transcribed the Ghidra pseudocode almost verbatim (including the vbtable-indirected bounds check via *(int*)(*this+4)); the entry sequence loading eax/ecx from [edi] and [eax+4] diverges around instruction 10, not chased further.
// working copy - scaffold materialised by --work
// size      652 bytes
// prototype int (__thiscall ?pixel_to_tile@MapWin@@QAEHHHPAHPAH@Z)(MapWin* this, int, int, int*, int*)
// callers   7   call targets   1
// kind      game
// flags     frame;hidden;sp_ready;purged_ok
// calls     0x0046FE70

int MapWin::pixel_to_tile(int x_pixel, int y_pixel, int *out_tile_x,
                          int *out_tile_y) {
    if (x_pixel >= pixel_width() || y_pixel >= pixel_height()) {
        return 1;
    }
    x_pixel -= margin_x_;
    y_pixel -= margin_y_;
    if (x_pixel < 0 || y_pixel < 0) {
        return 1;
    }
    // WORKAROUND(decl): VC6 folds the identical quotients after assigning
    // registers. This keeps the origin reload ahead of the width spill
    // at 0x4630B2 and 0x4630B5.
    int origin = view_origin_x_;
    int width = tile_pixel_width_;
    int tile_x = wrap_map_x(origin +
                            (y_pixel ? x_pixel / width : x_pixel / width) * 2 + 1);
    // The wrapped column is saved at [ebp-0x18] (0x4630ED). The lower
    // arm reloads that copy while decrementing the output tile in esi.
    int saved_column = tile_x;
    int column;
    int row = view_origin_y_ + (y_pixel / tile_pixel_height_) * 2 + 1;
    int upper;
    // No half-width local: the image reads tile_center_dx_ once here and keeps
    // it as a compiler CSE temporary in its own frame slot ([ebp-0x10],
    // 0x463109) for the two corner products; a named copy is propagated
    // back to member reads and loses that slot (frame 0x14 vs 0x18).
    if (wrap_map_x(origin + ((x_pixel - tile_center_dx_) / width) * 2 + 1) ==
        tile_x) {
        column = saved_column + 1;
        tile_x++;
        row--;
        upper = 1;
    } else {
        tile_x--;
        column = saved_column;
        row--;
        upper = 0;
    }
    // Pixel offsets of the diamond's left and right corners.
    // Spell out both offsets. VC6 shares the subtraction at 0x46315C,
    // keeping origin in ECX and the second wrap's bound in EDX.
    // Both corners are Mac xrange (the Mac twin wraps both in place,
    // 0x13D950..0x13D9B0, with the flat test first): the image wraps them in
    // place (0x46316F/0x463177 on ecx, 0x463190/0x463198 on eax) with the
    // bounds read once per corner, as xrange does. wrap_map_x / wrap_x_in_place
    // here built the result in the bounds register and copied it out at an
    // extra join (blocks 48 vs 47, three layout differences, 10 slot rows).
    // WORKAROUND(decl): the folded choice keeps tile_x in ESI through
    // the corner split and allows both loop arms to reload it into EDX.
    const int left = tile_center_dx_ *
        xrange(row ? column - origin - 1 : column - origin - 1);
    const int right = tile_center_dx_ * xrange(column - origin);
    // The pixel offset from the left corner reuses x_pixel: the image stores it to
    // x_pixel's own home (0x4631A7 `mov [ebp+8],eax`) and multiplies from there
    // (0x46325B `imul ecx,[ebp+8]`); a separate local took [ebp-0x18] and pushed
    // `right - left` to [ebp-0x14] (slot map: 4 wrong homes -> the sym7/sym8 tie only).
    x_pixel -= left;
    // No span local: `right - left` stays in the loop test and the compiler
    // hoists it (image 0x46319A..0x4631AA: the right product, x_pixel's
    // update, then the difference stored to [ebp-0x18]; a named local after
    // x_pixel sinks the product below the x_pixel store, ap r90).
    int top;
    int bottom;
    do {
        if (upper) {
            upper = 0;
            top = (row - view_origin_y_) * tile_center_dy_ -
                  get_alt(tile_x, row, 1);
            bottom = (row - view_origin_y_ - 1) * tile_center_dy_ -
                     get_alt(tile_x, row, 2);
            tile_x--;
            row++;
        } else {
            upper = 1;
            top = (row - view_origin_y_ - 1) * tile_center_dy_ -
                  get_alt(tile_x, row, 2);
            bottom = (row - view_origin_y_) * tile_center_dy_ -
                     get_alt(tile_x, row, 3);
            tile_x++;
            row++;
        }
        // WORKAROUND(decl): VC6 folds the two arms after ordering the
        // products. The image subtracts top from bottom first at 0x463257.
    } while ((row ? (bottom - top) * x_pixel : (bottom - top) * x_pixel)
             <= (y_pixel - top) * (right - left));
    row -= 2;
    // WORKAROUND(volatile): test the flat bit before reloading the
    // column (0x463274..0x463276). VC6 folds the helper's flat test.
    *out_tile_x = (MapIsFlat & 1) ? tile_x
        : wrap_map_x(static_cast<volatile int &>(tile_x));
    *out_tile_y = row;
    if (on_map(*out_tile_x, *out_tile_y)) {
        return 0;
    }
    return 1;
}

// MapWin::draw_cursor, 0x0046AD60. The map's terrain cursor repaint: fetch
// the current cursor tile from the parallel x/y tables, clip it against the
// view window (with the cylindrical wrap when the map is round), and hand
// the tile to draw_radius as a radius-0 repaint. mapwin.h declares the
// member; the distinct free cursor remains a separate operation.
// LEVER: the cursor index is read at each subscript, y before x, and the
// adjusted x is seeded before the nested view tests (the image's
// `mov eax,edx` ahead of the y compare).
/*
Purpose: Repaint the map tile under the terrain cursor.
// ORIGINAL: 0x0046AD60 ?draw_cursor@MapWin@@QAEXXZ 0x0046AD60-0x0046ADF1 FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Original46AD60..46ADF1; retired seed git:ee30a69d:src/unrecovered/0046ad60.cpp records the same identity and spans with its table-addressing TRIED note kept below.", "The receiver is mapwin.h's own window: the view fields 0x1DDA4..0x1DDD8 are declared members and draw_radius is declared beside them; 0x0094988C is map.cpp's MapIsFlat and 0x00949870 its MapLongitudeBounds.", "The cursor index and parallel x/y arrays at 0x009392B8/0x009392C0/0x00939340 are ConsoleGlobal members, as declared in console.h."], "reason": "Coverage transcription of terrain cursor repaint on the typed MapWin receiver using the Console owner for cursor history."}
Status: Coverage transcription - unclaimed body
*/
void MapWin::draw_cursor() {
    int y = ConsoleGlobal.cursor_history_y_[ConsoleGlobal.cursor_history_index_];
    int x = ConsoleGlobal.cursor_history_x_[ConsoleGlobal.cursor_history_index_];
    if (tile_in_view(x, y, 0)) {
        draw_radius(x, y, 0, 2);
    }
}

// ORIGINAL: 0x0046AE00 ?draw_cursor@@YAXXZ 0x0046AE00-0x0046AEED FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"reason":"Use full map longitude bounds for viewport seam adjustments while retaining cursor gating and arrow dispatch.","evidence":["Pinned46AE80 adds949870 MapLongitudeBounds to tile X;46AE9A subtracts the same full-width object.68FAF0 MapLongitude is a different half-width row stride."]}
// NOTE ON THE HANDOFF: this was queued as "declare it on MapWin", but the
// image's mangled name is ?draw_cursor@@YAXXZ - a FREE function taking
// nothing, not a member. It walks every slot of the map-window table rather
// than acting on one window, which is what the name is hiding. So it lives at
// file scope beside the other free drawing helpers, not on the class.
//
// TRIED: MapWinTable spelled as the header's `MapWinSlots &` accessor. The
// image walks a live cursor (`add ebx,4 / cmp ebx,0x7d3c5c`) and an index loop
// compares a different thing; the walk is kept, the end bound spelled as the
// table's own one-past-the-end slot.
// LEVER: the walk is an int index loop after all - VC6 strength-reduces it to
//        the image's ebx cursor with a signed `jl` and an `index == 0` slot
//        compare. MapWin::draw_cursor's body is spelled out in the loop: the
//        image inlines that member here, and this compiler keeps a plain
//        `window->draw_cursor()` out of line (measured: 20 instructions with
//        a call; `inline` on the member inlines it but drops the
//        out-of-line 0x0046AD60 copy console.cpp calls).
// size      237 bytes
// callers   2   call targets   2
// kind      game
// flags     frame;sp_ready;purged_ok
// calls     0x0046A2A0 0x004BDEA0
// 0x0046AE04 reads ConsoleGlobal's survey mode at 0x9392B0: any active
// survey mode suppresses this cursor pass.

void __cdecl draw_cursor() {
    if (ConsoleGlobal.survey_mode_ == 0) {
        for (int index = 0; index < (int)MapWinTableSlots; ++index) {
            MapWin *window = MapWinTable[index];
            if (window != 0 && (index == 0 || window->view_active_ != 0)) {
                // MapWin::draw_cursor, expanded: the image inlines it here.
                int y = ConsoleGlobal.cursor_history_y_[ConsoleGlobal.cursor_history_index_];
                int x = ConsoleGlobal.cursor_history_x_[ConsoleGlobal.cursor_history_index_];
                if (window->tile_in_view(x, y, 0)) {
                    window->draw_radius(x, y, 0, 2);
                }
            }
        }
    }
    TutorialWindow.draw_arrow();
}

/*
Purpose: Refresh the fog-of-war drawing over one tile (or a second tile
         with it): under the map fog preference every live map window
         redraws the tile with the caller's radius (plus one when widened)
         against the acting faction; without it every live window draws
         the single tile with the caller's draw type.

// HISTORICAL SCAFFOLD ROLE: SCAFFOLD Transitional leaf collection, not completed genuine owner recovery; preserve body evidence during owner migration.
// ORIGINAL: 0x0046AF90 ?draw_tile_fixup@@YAXHHHH@Z 0x0046AF90-0x0046B031 FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["source:src/mapwin.h MapWinTable, MapWinTableSlots, field_1DD74_, and draw_radius", "source:src/mapwin.cpp source definition of both draw_tile_fixup overloads", "source:src/game.h GameDataStateStorage preference field; source:src/console.h ConsoleGlobal"], "reason": "Own the original one-tile map redraw in MapWin: its existing table, activity member, draw method, global preference and active faction are all declared source owners."}
// size      161 bytes
// prototype
// callers   7   call targets   1
// kind      game
// flags     frame;hidden;sp_ready;purged_ok
// calls     0x0046A2A0
Return Value: n/a
Status: Coverage transcription - claim pending re-measurement
*/

void __cdecl draw_tile_fixup(int x_coord, int y_coord, int wider_radius,
                             int draw_type) {
    if (GameDataStateStorage.fields_.game_more_preferences_ & MPREF_MAP_SHOW_FOG_WAR) {
        int const faction = ConsoleGlobal.faction_id_;
        for (unsigned int slot = 0; slot < MapWinTableSlots; ++slot) {
            MapWin *const window = MapWinTable[slot];
            if (window == 0) {
                continue;
            }
            if (slot != 0 && window->view_active_ == 0) {
                continue;
            }
            window->draw_radius(x_coord, y_coord, (wider_radius != 0) + 1,
                                faction);
        }
    } else {
        for (unsigned int slot = 0; slot < MapWinTableSlots; ++slot) {
            MapWin *const window = MapWinTable[slot];
            if (window == 0) {
                continue;
            }
            if (slot != 0 && window->view_active_ == 0) {
                continue;
            }
            window->draw_radius(x_coord, y_coord, 0, draw_type);
        }
    }
}

/*
Purpose: The twin-tile form of draw_tile_fixup: the first walk redraws
         (x_coord, y_coord) with the widened-radius rule, a second walk
         redraws (second_x_coord, second_y_coord) the same way unless the
         caller passed -1, and the no-fog path draws only the first tile
         with the caller's draw type.

// HISTORICAL SCAFFOLD ROLE: SCAFFOLD Transitional leaf collection, not completed genuine owner recovery; preserve body evidence during owner migration.
// ORIGINAL: 0x0046B040 ?draw_tile_fixup@@YAXHHHHHH@Z 0x0046B040-0x0046B132 FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["source:src/mapwin.h MapWinTable, MapWinTableSlots, field_1DD74_, and draw_radius", "source:src/mapwin.cpp source definition of the one-tile sibling", "pinned original function 0x0046B040 span 0x0046B040-0x0046B132 and retained FILE/BYTE_EXACT claim"], "reason": "Own the original paired-tile overload beside MapWin's existing map redraw API; retain its second fog walk and first-tile-only non-fog branch."}
// size      242 bytes
// prototype
// callers   ?   call targets   1
// kind      game
// flags     frame;hidden;sp_ready;purged_ok
// calls     0x0046A2A0
Return Value: n/a
Status: Coverage transcription - claim pending re-measurement
*/

void __cdecl draw_tile_fixup(int x_coord, int y_coord, int second_x_coord,
                             int second_y_coord, int wider_radius,
                             int draw_type) {
    if (GameDataStateStorage.fields_.game_more_preferences_ & MPREF_MAP_SHOW_FOG_WAR) {
        int const faction = ConsoleGlobal.faction_id_;
        for (unsigned int slot = 0; slot < MapWinTableSlots; ++slot) {
            MapWin *const window = MapWinTable[slot];
            if (window == 0) {
                continue;
            }
            if (slot != 0 && window->view_active_ == 0) {
                continue;
            }
            window->draw_radius(x_coord, y_coord, (wider_radius != 0) + 1,
                                faction);
        }
        if (second_x_coord != -1) {
            int const faction = ConsoleGlobal.faction_id_;
            for (unsigned int slot = 0; slot < MapWinTableSlots; ++slot) {
                MapWin *const window = MapWinTable[slot];
                if (window == 0) {
                    continue;
                }
                if (slot != 0 && window->view_active_ == 0) {
                    continue;
                }
                window->draw_radius(second_x_coord, second_y_coord,
                                    (wider_radius != 0) + 1, faction);
            }
        }
    } else {
        for (unsigned int slot = 0; slot < MapWinTableSlots; ++slot) {
            MapWin *const window = MapWinTable[slot];
            if (window == 0) {
                continue;
            }
            if (slot != 0 && window->view_active_ == 0) {
                continue;
            }
            window->draw_radius(x_coord, y_coord, 0, draw_type);
        }
    }
}

typedef short (__stdcall *KeyStateFn)(int);

// ORIGINAL: 0x0046EC10 ?on_right_down@MapWin@@QAEXHH@Z 0x0046EC10-0x0046ED21 FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned46EC10 has five indirect key-state API calls and one Win-slot17 callback at46ED0C, not six virtual calls.", "Win::on_mouse_move(int,int) is slot17; MapWin overrides it and on_left_down already uses the same typed operation.", "Fresh VC6 candidate calculates Win view through the real vbtable, publishes WinPointerOwner4=0 then WinPointerOwner3 only when null, reloads view/vptr and calls +44 with original x/y. No caching across callback or owner publication."], "reason": "Recover right-button input through existing MapWin/Win members and virtual dispatch rather than an invented slot class or integer-vtable receiver. Preserve original key polling, state stores, global owner publication, arguments and early exits."}
// symbol    ?on_right_down@MapWin@@UAEXHH@Z
// size      273 bytes
// prototype void (__thiscall ?on_right_down@MapWin@@QAEXHH@Z)(MapWin* this, int, int)
// callers   0   call targets   1
// kind      game
// flags     frame;hidden;sp_ready;purged_ok
// calls     0x004B4A20
// indirect  0x0046EC76 0x0046EC82 0x0046EC91 0x0046EC9D 0x0046ED0C 0x0046ED18
// PRESERVED UNIT - measured MNEMONIC_ONLY.
//
void MapWin::on_right_down(int x_coord, int y_coord) {
    if (MapInputEnabled == 0) {
        return;
    }

    if (this->goto_targeting_ != 0) {
        ConsoleStatusWin.set_title(0);
    }

    this->field_1DD7C_ = 0;
    this->goto_targeting_ = 0;
    this->editor_drag_ = 0;
    this->group_move_ = 0;
    this->feedback_hover_x_ = -1;
    this->ignore_next_click_ = 0;

    if (ConsoleGlobal.cursor_mode_ != 0) {
        return;
    }

    KeyStateFn get_key_state = &::GetAsyncKeyState;

    uint8_t shift_down = 0;
    shift_down = static_cast<uint8_t>(static_cast<uint16_t>(get_key_state(0x10)) >> 8);
    if (shift_down) {
        uint8_t ctrl_down = 0;
        ctrl_down = static_cast<uint8_t>(static_cast<uint16_t>(get_key_state(0x11)) >> 8);
        if (ctrl_down) {
            goto check_flag;
        }
    }

    if (!(::GetKeyState(0x91) & 1)) {
        goto abort;
    }

    {
        uint8_t ctrl_down2 = 0;
        ctrl_down2 = static_cast<uint8_t>(static_cast<uint16_t>(get_key_state(0x11)) >> 8);
        if (ctrl_down2) {
            goto abort;
        }
    }

check_flag:
    if (GameDataStateStorage.fields_.game_state_ & 0x40) {
        this->editor_drag_ = 2;
        this->editor_last_y_ = -1;
        this->editor_last_x_ = -1;

        grab_pointer();
        on_mouse_move(x_coord, y_coord);
        return;
    }

abort:
    get_key_state(0x11);
}

// Superseded seed deleted; seed paths below are historical Git provenance.
// ORIGINAL: 0x0046ED30 ?on_left_down@MapWin@@QAEXHH@Z 0x0046ED30-0x0046EFE1 FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["src/recovered/units/0046ed30.cpp", "Pinned original image review controls route precedence, cursor sprite dispatch, signed zoom, actual API imports and original member/data dependencies. Bounded compile and host controls do not establish game acceptance."], "reason": "Recover the genuine MapWin/Console owner operation using typed members, actual shared storage, virtual base APIs and full original branch evidence; keep seed and historical obligations."}
// symbol    ?on_left_down@MapWin@@UAEXHH@Z
void MapWin::on_left_down(int x_coord, int y_coord) {
    if (MapInputEnabled == 0) {
        return;
    }
    go_reset();
    field_1DD7C_ = 0;
    goto_targeting_ = 0;
    editor_drag_ = 0;
    feedback_hover_x_ = -1;
    ignore_next_click_ = 0;
    group_move_ = 0;
    if (ConsoleControlTurnActive != 0 || map_view_index_ != 0) {
        return;
    }
    if (ConsoleGlobal.cursor_mode_ != 0) {
        if (ConsoleGlobal.cursor_mode_ != 8) {
            return;
        }
        goto_targeting_ = 1;
        grab_pointer();
        ConsoleGlobal.cover_window_.fill(9);
        ConsoleGlobal.cover_window_.show(0);
        on_mouse_move(x_coord, y_coord);
        return;
    }
    // Shift+Ctrl, or Scroll Lock without Ctrl, is the undo click.
    if ((HIBYTE(GetAsyncKeyState(VK_SHIFT)) && HIBYTE(GetAsyncKeyState(VK_CONTROL))) ||
        ((GetKeyState(VK_SCROLL) & 1) && !HIBYTE(GetAsyncKeyState(VK_CONTROL)))) {
        if (GameDataStateStorage.fields_.game_state_ & 0x40) {
            auto_undo();
            editor_drag_ = 1;
            editor_last_y_ = -1;
            editor_last_x_ = -1;
            grab_pointer();
            on_mouse_move(x_coord, y_coord);
            return;
        }
    }
    if (HIBYTE(GetAsyncKeyState(VK_CONTROL))) {
        return;
    }
    if (ConsoleGlobal.edit_lock() != 0) {
        return;
    }
    int tile_x;
    int tile_y;
    if (ConsoleGlobal.cursor_active_ == 0 || (view_flags_ & 0x40000U) != 0) {
        if (pixel_to_tile(x_coord, y_coord, &tile_x, &tile_y) != 0 ||
            !on_map(tile_x, tile_y)) {
            return;
        }
    }
    if (view_flags_ & 0x40000U) {
        picked_base_id_ = base_find(tile_x, tile_y, ConsoleGlobal.faction_id_);
        if (picked_base_id_ < 0) {
            return;
        }
    }
    MapWinSelectedSlot = map_view_index_;
    if (HIBYTE(GetAsyncKeyState(VK_SHIFT)) &&
        (GameDataStateStorage.fields_.game_state_ & 0x40) == 0) {
        go_timer(3);
        return;
    }
    GoTimer.start(go_timer, 3, ConsoleGlobal.cursor_active_ != 0 ? 0x14D : 0x3E8, 5);
}




// ORIGINAL: 0x0046F700 ?on_nc_left_down@MapWin@@QAEXHH@Z 0x0046F700-0x0046F880 FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned46F700 reads Win client_rect_.right/+154 and left/+14C, computes right-left-5B, then advances each half-open rectangle by15.", "Win::on_button_clicked(int) is virtual slot44/+B0; MapWin has the existing real override at46F8C0.", "Fresh VC6 private candidate reproduces vbtable-dependent client rectangle reads and independently reloads receiver/vptr for each +B0 call; keep the three early returns and final fallthrough."], "reason": "Recover non-client map buttons using the real Win client rectangle and MapWin virtual on_button_clicked; preserve four ordered hit tests and callbacks 3,2,1,0."}
// symbol    ?on_nc_left_down@MapWin@@UAEXHH@Z
// size      384 bytes
// prototype void (__thiscall ?on_nc_left_down@MapWin@@QAEXHH@Z)(MapWin* this, int, int)
// callers   0   call targets   1
// kind      game
// flags     frame;hidden;sp_ready;purged_ok
// calls     0x005FA7E0
// indirect  0x0046F784 0x0046F7D3 0x0046F822 0x0046F871
// PRESERVED UNIT - measured MISMATCH.
//
void MapWin::on_nc_left_down(int x_coord, int y_coord) {
    RECT rect = {0, 0xe, 0x11, 0x1f};

    int diff = client_width();
    diff -= 0x5b;
    rect.left = diff;
    rect.right = diff + 0x11;
    if (in_box(x_coord, y_coord, &rect)) {
        on_button_clicked(3);
        return;
    }

    rect.left = rect.left + 0x15;
    rect.right = rect.right + 0x15;
    if (in_box(x_coord, y_coord, &rect)) {
        on_button_clicked(2);
        return;
    }

    rect.left = rect.left + 0x15;
    rect.right = rect.right + 0x15;
    if (in_box(x_coord, y_coord, &rect)) {
        on_button_clicked(1);
        return;
    }

    rect.left = rect.left + 0x15;
    rect.right = rect.right + 0x15;
    if (in_box(x_coord, y_coord, &rect)) {
        on_button_clicked(0);
    }
}

// ORIGINAL: 0x0046FD90 ?clear_terrain@MapWin@@QAEXXZ 0x0046FD90-0x0046FDFE FILE BYTE_EXACT
// size      110 bytes
// prototype void (__thiscall ?clear_terrain@MapWin@@QAEXXZ)(MapWin* this)
// callers   4   call targets   0
// kind      game
// flags     hidden;sp_ready;purged_ok
// calls     (none)
// Both passes load the owned pointer directly from MapWin+4. Clear every
// brightness record before starting the altitude pass; bytes 9..11 retain
// their terrain/detail state. A nonpositive signed MapArea does no writes.

void MapWin::clear_terrain() {
    UNK7();
    if (owned_ != 0) {
        for (int altitude_entry = 0; altitude_entry < MapArea;
             ++altitude_entry) {
            // An unsigned 0xFF byte store; a signed -1 is hoisted into a
            // register.
            for (int slot = 0; slot < 5; ++slot) {
                owned_[altitude_entry].altitude[slot] = 0xFF;
            }
        }
    }
}
// Compiler-generated Win-branch capture adjustor from the genuine
// MapWin override and virtual GraphicWin base; no handwritten thunk body.
/*
Purpose: Adjust the receiver from MapWin's thunk1 subobject to the one
         MapWin::on_lose_mouse_capture expects, then forward unchanged.
// ORIGINAL: 0x00421870 ?on_lose_mouse_capture@thunk1_MapWin@@QAEXXZ 0x00421870-0x00421878 FILE BYTE_EXACT
// symbol    ?on_lose_mouse_capture@MapWin@@$4PPPPPPPM@A@AEXXZ
// size      8 bytes
// prototype void (__thiscall ?on_lose_mouse_capture@thunk1_MapWin@@QAEXXZ)(MapWin* this)
// callers   0   call targets   0
// kind      game
// flags     hidden;sp_ready;purged_ok
// calls     (none)
Return Value: n/a
Status: Complete
*/

// Compiler-generated Win slot13 adjustor for the genuine MapWin resize
// override. The virtual-base layout owns the receiver adjustment.
/*
Purpose: Adjust the receiver from MapWin's thunk1 subobject to the one
         MapWin::on_resize expects, then forward unchanged.
// ORIGINAL: 0x00421890 ?on_resize@thunk1_MapWin@@QAEXHH@Z 0x00421890-0x00421898 FILE BYTE_EXACT
// symbol    ?on_resize@MapWin@@$4PPPPPPPM@A@AEXHH@Z
// size      8 bytes
// prototype void (__thiscall ?on_resize@thunk1_MapWin@@QAEXHH@Z)(MapWin* this, int, int)
// callers   0   call targets   0
// kind      game
// flags     sp_ready;purged_ok
// calls     (none)
Return Value: n/a
Status: Complete
*/

// Compiler-generated Win slot17 receiver adjustment for MapWin mouse feedback.
// The original catalogue name remains on the mapping below.
/*
Purpose: Adjust the receiver from MapWin's thunk1 subobject to the one
         MapWin::on_mouse_move expects, then forward unchanged.
// ORIGINAL: 0x004218B0 ?on_mouse_move@thunk1_MapWin@@QAEXHH@Z 0x004218B0-0x004218B8 FILE BYTE_EXACT
// symbol    ?on_mouse_move@MapWin@@$4PPPPPPPM@A@AEXHH@Z
// size      8 bytes
// prototype void (__thiscall ?on_mouse_move@thunk1_MapWin@@QAEXHH@Z)(MapWin* this, int, int)
// callers   0   call targets   0
// kind      game
// flags     hidden;sp_ready;purged_ok
// calls     (none)
Return Value: n/a
Status: Complete
*/

// The C++ compiler owns the scalar deleting destructor below. Do not
// add a hand-written deleting wrapper or explicit destructor cascade.
// Current source ownership is not original TU or COMDAT-selection proof.
// ORIGINAL: 0x00421830 ??_GMapWin@@UAEPAXI@Z 0x00421830-0x00421866 FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["historical seed:src/recovered/units/00421830.cpp", "task:window-generated-deletion-owners", "Pinned entry receives the MapWin virtual GraphicWin subobject at complete-object+0x21A6C; own-part destructor, virtual-base destructor and conditional delete are separate native stages.", "Fresh emitted code and receiver/target controls remain required. Duplicate COMDAT emission does not establish historical translation-unit placement or retained link selection."], "reason": "The existing real class lifetime generates this deleting entry; bind compiler-owned code rather than transcribing receiver arithmetic or invoking member/base destructors twice."}

// ORIGINAL: 0x00421820 ??_Gthunk1_MapWin@@UAEPAXI@Z 0x00421820-0x00421828 FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned image 01901cbf7196b0c5d0df9540a029520f5df8fd9a6b343deef8b5663872805fcf: constructor span at 0x004626E0 stores table 0x0066A57C; exact cell 0x0066A57C is 0x00421820.", "The complete original thunk bytes at 0x00421820 tail to pinned target 0x00421830.", "Fresh full build build-fpcqf1x8: ??_7MapWin@@6BWin@@@+0x0 COFF relocation selects ??_EMapWin@@$4PPPPPPPM@A@AEPAXI@Z; thunk bytes and its unique relative tail relocation target ??_EMapWin@@UAEPAXI@Z.", "The owner compile receipt inputs were unchanged and match current files at proposal emission; selected output is observed in the fresh MAP/PE but this proposal does not claim complete link-preservation acceptance.", "Historical source kind `game`, original identity/name, complete span, and parsed claims/lessons are checked unchanged after native-writer readback."], "reason": "The pinned MapWin constructor at 0x004626E0 installs the ??_7MapWin@@6BWin@@@ address point; its exact slot cell at +0x0 selects original identity 0x00421820. The fresh full-build owner COFF vftable relocation selects the compiler-generated thunk ??_EMapWin@@$4PPPPPPPM@A@AEPAXI@Z, whose unique physical relative tail targets ??_EMapWin@@UAEPAXI@Z. The original marker name and complete source history remain attached to this FILE identity."}
// kind      game
// symbol    ??_EMapWin@@$4PPPPPPPM@A@AEPAXI@Z

// ORIGINAL: 0x00421950 ??_Gthunk2_MapWin@@UAEPAXI@Z 0x00421950-0x00421961 FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned image 01901cbf7196b0c5d0df9540a029520f5df8fd9a6b343deef8b5663872805fcf: constructor span at 0x004626E0 stores table 0x0066A574; exact cell 0x0066A574 is 0x00421950.", "The complete original thunk bytes at 0x00421950 tail to pinned target 0x00421830.", "Fresh full build build-fpcqf1x8: ??_7MapWin@@6BBuffer@@@+0x0 COFF relocation selects ??_EMapWin@@$4PPPPPLLI@EEE@AEPAXI@Z; thunk bytes and its unique relative tail relocation target ??_EMapWin@@UAEPAXI@Z.", "The owner compile receipt inputs were unchanged and match current files at proposal emission; selected output is observed in the fresh MAP/PE but this proposal does not claim complete link-preservation acceptance.", "Historical source kind `game`, original identity/name, complete span, and parsed claims/lessons are checked unchanged after native-writer readback."], "reason": "The pinned MapWin constructor at 0x004626E0 installs the ??_7MapWin@@6BBuffer@@@ address point; its exact slot cell at +0x0 selects original identity 0x00421950. The fresh full-build owner COFF vftable relocation selects the compiler-generated thunk ??_EMapWin@@$4PPPPPLLI@EEE@AEPAXI@Z, whose unique physical relative tail targets ??_EMapWin@@UAEPAXI@Z. The original marker name and complete source history remain attached to this FILE identity."}
// kind      game
// symbol    ??_EMapWin@@$4PPPPPLLI@EEE@AEPAXI@Z

// ORIGINAL: 0x00421920 ?on_nc_left_down@thunk1_MapWin@@QAEXHH@Z 0x00421920-0x00421928 FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned image 01901cbf7196b0c5d0df9540a029520f5df8fd9a6b343deef8b5663872805fcf: constructor span at 0x004626E0 stores table 0x0066A57C; exact cell 0x0066A600 is 0x00421920.", "The complete original thunk bytes at 0x00421920 tail to pinned target 0x0046F700.", "Fresh full build build-fpcqf1x8: ??_7MapWin@@6BWin@@@+0x84 COFF relocation selects ?on_nc_left_down@MapWin@@$4PPPPPPPM@A@AEXHH@Z; thunk bytes and its unique relative tail relocation target ?on_nc_left_down@MapWin@@UAEXHH@Z.", "The owner compile receipt inputs were unchanged and match current files at proposal emission; selected output is observed in the fresh MAP/PE but this proposal does not claim complete link-preservation acceptance.", "Historical source kind `game`, original identity/name, complete span, and parsed claims/lessons are checked unchanged after native-writer readback."], "reason": "The pinned MapWin constructor at 0x004626E0 installs the ??_7MapWin@@6BWin@@@ address point; its exact slot cell at +0x84 selects original identity 0x00421920. The fresh full-build owner COFF vftable relocation selects the compiler-generated thunk ?on_nc_left_down@MapWin@@$4PPPPPPPM@A@AEXHH@Z, whose unique physical relative tail targets ?on_nc_left_down@MapWin@@UAEXHH@Z. The original marker name and complete source history remain attached to this FILE identity."}
// kind      game
// symbol    ?on_nc_left_down@MapWin@@$4PPPPPPPM@A@AEXHH@Z
// ORIGINAL: 0x004210D0 sub_4210d0 0x004210D0-0x004210E7 FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["pinned:terranx_original.exe:01901cbf7196b0c5d0df9540a029520f5df8fd9a6b343deef8b5663872805fcf:0x004210D0..0x004210E6 adjusts ECX by +0x21A6C, calls MapWin destructor 0x00420F90, calls GraphicWin destructor 0x005D4DD0, then returns", "pinned BaseWin and replay cleanup continuations pass the complete embedded MapWin address in ECX before tail-jumping to 0x004210D0; helper uses its own receiver and does not read caller-frame state", "src/mapwin.h declares MapWin publicly virtually derives from GraphicWin; its pinned vbtable 0x0066C870 supplies the +0x21A6C virtual-base offset"], "reason": "Bind the pinned generated MapWin virtual-base teardown entry to the real MapWin object and its GraphicWin virtual base while retaining the canonical MapWin marker home."}
// compile_context src/basewin.cpp
// kind game
// symbol    ??_DMapWin@@QAEXXZ
// RECOVERY_GENERATED: v1 vbtable 0x0066C870 0x0066C878 ??_8MapWin@@7B@ 0x004626E0
