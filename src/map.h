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
#include <stddef.h>

// Synchronization progress callback owned by map.cpp (original 0x00532C30).
void __cdecl synch_display(int stage, int chunk, int chunk_count, int subject);
int __cdecl action_build(int veh_id, char *base_name);
// Shared prototype ordering produced by proto_sort and proto_sort_2.
extern int ProtoSortCount;
extern int ProtoSortIds[128];
void __cdecl proto_sort(int faction_id);
void __cdecl proto_sort_2(int faction_id);

#include "game.h"
#include "faction.h"   // MaxPlayerNum, which base_who inlines
#include "base.h"      // Bases[], which port_to_port inlines

 /*
  * Map related objects, variables and functions.
  */
enum TerrainAltitudeBit {
    ALT_BIT_OCEAN_TRENCH = 0x0,
    ALT_BIT_OCEAN = 0x20,
    ALT_BIT_OCEAN_SHELF = 0x40,
    ALT_BIT_SHORE_LINE = 0x60,
    ALT_BIT_1_LEVEL_ABOVE_SEA = 0x80,
    ALT_BIT_2_LEVELS_ABOVE_SEA = 0xA0,
    ALT_BIT_3_LEVELS_ABOVE_SEA = 0xC0,
};

enum TerrainAltitude {
    ALT_OCEAN_TRENCH = 0,
    ALT_OCEAN = 1,
    ALT_OCEAN_SHELF = 2,
    ALT_SHORE_LINE = 3,
    ALT_1_LEVEL_ABOVE_SEA = 4,
    ALT_2_LEVELS_ABOVE_SEA = 5,
    ALT_3_LEVELS_ABOVE_SEA = 6,
};

enum TerrainRainfallBit { // land modifiers only
    RAINFALL_ARID = 0x0,
    RAINFALL_MOIST = 0x8, // can only have one value set, otherwise tile glitches
    RAINFALL_RAINY = 0x10, // " "
};

enum TerrainRockBit { // land modifiers only
    TERRAIN_BIT_ROLLING = 0x40, // can only have one value set, otherwise game will crash
    TERRAIN_BIT_ROCKY = 0x80, // " "
};

enum TerrainRockiness { // land modifiers only
    ROCKINESS_FLAT = 0,
    ROCKINESS_ROLLING = 1, // can only have one value set, otherwise game will crash
    ROCKINESS_ROCKY = 2, // " "
};

enum TerrainBit {  // was `: uint32_t`; C++11, and the compiler picks unsigned anyway for 0x80000000
    BIT_BASE_IN_TILE = 0x1,
    BIT_VEH_IN_TILE = 0x2,
    BIT_ROAD = 0x4,
    BIT_MAGTUBE = 0x8,
    BIT_MINE = 0x10,
    BIT_FUNGUS = 0x20,
    BIT_SOLAR_TIDAL = 0x40,
    BIT_RIVER = 0x80,
    BIT_RIVERBED = 0x100, // River source for world river creation and visual effect
    BIT_RIVER_LAKE = 0x200, // Shows more water for visual effect
    BIT_RSC_BONUS = 0x400, // Mineral, Nutrient, Energy
    BIT_BUNKER = 0x800,
    BIT_BASE_RADIUS = 0x1000, // production radius; 21 tiles per base (20 surrounding + base tile)
    BIT_MONOLITH = 0x2000,
    BIT_UNK_4000 = 0x4000, // continent + single tile island off coast, used by AI; boundary?
    BIT_FARM = 0x8000,
    BIT_ENERGY_RSC = 0x10000,
    BIT_MINERAL_RSC = 0x20000,
    BIT_AIRBASE = 0x40000,
    BIT_SOIL_ENRICHER = 0x80000,
    BIT_SUPPLY_REMOVE = 0x100000, // Prevent randomly generated pods from appearing here
    BIT_FOREST = 0x200000,
    BIT_CONDENSER = 0x400000,
    BIT_ECH_MIRROR = 0x800000,
    BIT_THERMAL_BORE = 0x1000000,
    BIT_UNK_2000000 = 0x2000000, // related to monoliths
    BIT_UNK_4000000 = 0x4000000, // related to pods
    BIT_UNK_8000000 = 0x8000000, // related to pods
    BIT_SUPPLY_POD = 0x10000000,
    BIT_NUTRIENT_RSC = 0x20000000,
    BIT_UNK_40000000 = 0x40000000, // ?
    BIT_SENSOR_ARRAY = 0x80000000,
};

enum TerrainLandmarkBit2 {
    BIT2_CRATER = 0x1,
    BIT2_VOLCANO = 0x2,
    BIT2_JUNGLE = 0x4,
    BIT2_URANIUM = 0x8,
    BIT2_SARGASSO = 0x10,
    BIT2_RUINS = 0x20,
    BIT2_DUNES = 0x40,
    BIT2_FRESH = 0x80,
    BIT2_MESA = 0x100,
    BIT2_CANYON = 0x200,
    BIT2_GEOTHERMAL = 0x400,
    BIT2_RIDGE = 0x800,
    BIT2_BOREHOLE = 0x1000,
    BIT2_NEXUS = 0x2000,
    BIT2_UNITY = 0x4000,
    BIT2_FOSSIL = 0x8000,
    //
    // Inferred (H11): every landmark bonus test masks it in and wants it
    // clear; the map editor clears it when it places a landmark.
    BIT2_LANDMARK_SUPPRESSED = 0x80000000,
};

enum TerrainLandmarkId {
    LM_CRATER = 0,
    LM_VOLCANO = 1,
    LM_JUNGLE = 2,
    LM_URANIUM = 3,
    LM_SARGASSO = 4,
    LM_RUINS = 5,
    LM_DUNES = 6,
    LM_FRESH = 7,
    LM_MESA = 8,
    LM_CANYON = 9,
    LM_GEOTHERMAL = 10,
    LM_RIDGE = 11,
    LM_BOREHOLE = 12,
    LM_NEXUS = 13,
    LM_UNITY = 14,
    LM_FOSSIL = 15,
};

enum ResourceType {
    RSC_NUTRIENTS = 0,
    RSC_MINERALS = 1,
    RSC_ENERGY = 2,
    RSC_PSI = 3, // dropped mechanic
};

/*
* Region notes:
* A tile's region is visible with debug mode in the bottom left of the main interface tile area
* Region id is used to index the [128] planning variable arrays in player_data struct
*
* 0: bad region, n/a
* 1...62: any offshoots from poles starting at 1,1 up to continents and islands
* 63: bad region - both poles land + single tile islands (this seems specific to huge Planet map)
* 64: bad region, n/a
* 65...126: start of water bodies from 1,1 onward (usually primary ocean) to smaller enclosed
* 127: bad region - both poles water
* 128: bad region, n/a
*/
struct Map {
    uint8_t climate; // 000 00 000 | altitude (3 bit) ; rainfall (2 bit) ; temperature (3 bit)
    uint8_t contour; // altitude details
    uint8_t val2; // 0000 0000 | site (0xF0) ; owner (0x0F) - last immediate control occupying tile
                                                            // or 0x0F for unoccupied
    uint8_t region; // grouping of disjoint water/land areas; see above notes for more details
    uint8_t visibility; // faction bitfield of those who can see tile (mapped: dim/bright)
    uint8_t val3; // 00 000 000 | rocky (2 bit); lock faction_id (3 bit); using faction_id (3 bit)
    // Inferred (H11): per-pass scratch bits. Cleared over the whole map before
    // use: world_rainfall's wind/cloud marks, the path flood fill's visited
    // mark (path.cpp) and a faction.cpp region scan.
    uint8_t work_flags;
    int8_t territory; // physical owner factionID of geographic area or -1 for unclaimed
    uint32_t bit; // see terrain_bit
    // One eight-dword array (H17): map_wipe clears it with a single `rep stosd`
    // of 8 from +0xC (0x0059109D); the Mac's synch_bit__Fiii stores `bit` at
    // +0xC + faction * 4 (faction 0 skipped) and code_at__Fii reads +0xC with
    // `srawi` (signed). [0] is the landmark word (FF FF FFFF | code (landmark tile
    // sequence); unk flags; landmark id, set by bit2_set); [1..7] is how each
    // faction sees the tile (ex. pods another faction already got).
    int visible[8];
};

// THE STRIDE THE IMAGE INDEXES `MapTiles` BY, at 0x0040CEBC and six other
// sites, all of the same shape:
//
//     lea edx, [eax + eax*4]        ; i*5
//     lea eax, [eax + edx*2]        ; i + i*10          = i*11
//     mov edx, dword ptr [0x94a30c] ; *MapTiles
//     lea eax, [edx + eax*4]        ; base + i*44       = 0x2C
//     test byte ptr [eax + 8], 1    ; ->bit & 1
//
// Three member offsets fall out of the same sites and agree with the fields
// above, which is what makes this a reading of the layout rather than only of
// its size: `[+0]` read as a byte and masked `0xE0` is `climate`'s altitude
// bits (0x0041ACD2), `[+0]` read whole is `climate` (0x0040B2FB), and `[+8]`
// tested against 1 is the low byte of `bit` (0x0040CECB).
static_assert(sizeof(Map) == 0x2C,
              "Map layout must match the original executable");

struct Landmark {
    int x;
    int y;
    char name[32];
};

struct Continent {
    int tile_count; // signed: original uses signed division and ordering comparisons
    int open_terrain; // count of non-rocky, non-fungus tiles (only 1 movement point to travel)
    int best_site; // inferred (H11): highest world_site value (0-15), reset_territory
    uint32_t pods; // current count of supply and unity pods in region
    uint32_t unk_5; // padding?
    uint8_t sea_coasts[8]; // sea specific regions, connections to land regions? bitmask
};

struct RulesNatural {
    LPSTR name;
    LPSTR name_short;
};

// THE ARRAY EXACTLY FILLS THE SPACE BETWEEN ITS BASE AND THE NEXT NAMED
// GLOBAL, which is what makes this a measurement and not a restatement.
// `Natural` sits at 0x0094ADE0 and `Weapon` at 0x0094AE60, a gap of
// 0x80. 16 elements of 0x8 is 0x80 - exactly that,
// with nothing left over. A wrong element size would either overflow the
// neighbour or leave a hole, and the element count is the tree's own
// (MaxNaturalNum).
//
// This is the SINGLETON-AND-ARRAY case that tools/derive_array_strides.py
// cannot reach: it reads a stride off an index computation, and code that
// walks these tables with a pointer never computes one.
static_assert(sizeof(RulesNatural) == 0x8,
              "RulesNatural layout must match the original executable");


static const int MaxNaturalNum = 16;
static const int MaxLandmarkNum = 64;
static const int RegionBounds = 63;
static const int MaxContinentNum = 128;
static const int MaxRegionLandNum = 64;

// Shared immutable radius tables are defined and originally bounded in map.cpp.
extern const int RadiusRange[9];
// Both live in the image at 0x0066EF50 / 0x0066EF74 - see the .data walk
// below. world_erosion (0x005C2CB0) reads them directly as its four- and
// eight-neighbour erosion steps.
// The same direction rows are already mapped and defined in veh.cpp.
// Map clients share that storage; the former RadiusBase spelling duplicated it.
extern int VehMoveDeltaX[9];
extern int VehMoveDeltaY[9];
// Original 0x0066EF98..0x0066EFBC, nine direction indices.
extern const int MapDirectionPermutation[9];
// THE FOUR DIAGONALS, at 0x0066EF28 / 0x0066EF3C - what world_rivers
// (0x005C38B0) steps along when it walks a channel, paired by index.
extern const int RiverStepX[4];
extern const int RiverStepY[4];

// WHERE THESE TABLES LIVE IN THE SHIPPED IMAGE, read off the .data run at
// 0x0066EF28 in the pinned executable. The world-builder family walks them with a raw
// index and no symbol, so this is the note that stops the next pass
// re-deriving the layout from the addressing:
//
//   0x0066EF28  RiverStepX[4] = { 1, 1, -1, -1 }
//   0x0066EF3C  RiverStepY[4] = { -1, 1, 1, -1 }
//               paired up they are the four diagonals, which is what
//               world_rivers (0x005C38B0) steps along; the fifth dword at
//               0x0066EF4C is zero padding.
//   0x0066EF50  VehMoveDeltaX (9 ints)
//   0x0066EF74  VehMoveDeltaY (9 ints)
//   0x0066EF98  { 9, 6, 3, 2, 1, 4, 7, 8, 5 } - a 9-int permutation of 1..8,
//               owned as MapDirectionPermutation in map.cpp.
//   0x0066EFBC  RadiusOffsetX (289 ints)
//   0x0066F440  RadiusOffsetY (289 ints) - the second base is exactly
//               0x484 = 289*4 past the first, which is what says "two
//               parallel tables" rather than "one big blob".
//
// 0x0066EFE0 and 0x0066F464, which world_erosion (0x005C2CB0) walks, are the
// SAME two tables at index 9 - the ring outside the 9-tile base - not
// separate tables. And the five 113-byte runs world_* copies its altitude
// bonus rows out of sit at 0x0068577C, 0x006857F0, 0x00685864, 0x0068593C
// and 0x006859B0, ahead of the live copies mapwin.cpp binds as AltBonus*.

extern const int RadiusOffsetX[289];
extern const int RadiusOffsetY[289];

/*
 * The four map tiles that meet at each corner of a tile's rendered diamond,
 * as offsets from that tile. The first index is the corner: 0 is west, 1
 * north, 2 east, 3 south. Within a row the order is constant relative to the
 * corner point, so element [c][1] is always the tile above it and [c][3]
 * always the tile below - which is what alt_get_ocean_detail() reads when it
 * shades a corner.
 *
 * Read from 00685EA0 and 00685EE0. Each address is referenced seven times in
 * .text: three times by alt_get_ocean_detail() at 00462190, twice by its
 * caller MapWin::gen_terrain_poly (00463FBB and 00464584) and twice more
 * between 004700DA and 004708E2, so the name has to serve the renderer rather
 * than just the one function.
 */
extern const int CornerOffsetX[4][4];
extern const int CornerOffsetY[4][4];

// Proven global storage windows, not a claim about an original class name.
// NetDaemon::synch opcode 2/0x1002 transfers the metadata prefix [949870,94A30C).
// map_write/map_read transfer [949870,94A314), including the two pointer cells.
// The original loader zero-fills both windows; no constructor is added.
// These mapped transfers do not prove the complete original allocation.
struct MapMetadataFields {
    int longitude_bounds_;                    // +0x000
    int latitude_bounds_;                     // +0x004
    uint32_t rand_seed_;                       // +0x008
    int sea_level_;                           // +0x00C
    int sea_level_council_;                    // +0x010
    // Signed tile count: pinned consumers use signed guards, loops and IDIV.
    int area_;                                 // +0x014
    int area_sq_root_;                         // +0x018
    BOOL is_flat_;                            // +0x01C
    int landmark_count_;                      // +0x020
    Landmark landmarks_[MaxLandmarkNum];       // +0x024, 64 * 40 bytes
    // abstract_at uses SAR for this width (59121B).
    int abstract_long_bounds_;                // +0xA24
    int abstract_lat_bounds_;                  // +0xA28
    uint32_t abstract_area_;                   // +0xA2C
    // world_build5C870C..5C872E walks seven signed dwords, testing each
    // against zero before rand()%3; size/ocean/land/erosion/orbit/clouds/life.
    int planet_rules_[7];                     // +0xA30
    char file_path_[80];                       // +0xA4C
};

struct MapStorageWindow {
    MapMetadataFields metadata_;
    Map *tiles_;                              // +0xA9C on i386
    uint8_t *abstract_tiles_;                  // +0xAA0 on i386
};

extern MapStorageWindow MapStorage;

// Transitional named source member aliases preserve caller spellings without creating
// reference objects, duplicate allocations or loader-address dependencies.
#define MapLongitudeBounds (MapStorage.metadata_.longitude_bounds_)
#define MapLatitudeBounds (MapStorage.metadata_.latitude_bounds_)
#define MapRandSeed (MapStorage.metadata_.rand_seed_)
#define MapSeaLevel (MapStorage.metadata_.sea_level_)
#define MapSeaLevelCouncil (MapStorage.metadata_.sea_level_council_)
#define MapArea (MapStorage.metadata_.area_)
#define MapAreaSqRoot (MapStorage.metadata_.area_sq_root_)
#define MapIsFlat (MapStorage.metadata_.is_flat_)
#define MapLandmarkCount (MapStorage.metadata_.landmark_count_)
#define MapLandmark (MapStorage.metadata_.landmarks_)
#define MapAbstractLongBounds (MapStorage.metadata_.abstract_long_bounds_)
#define MapAbstractLatBounds (MapStorage.metadata_.abstract_lat_bounds_)
#define MapAbstractArea (MapStorage.metadata_.abstract_area_)
#define MapSizePlanet (MapStorage.metadata_.planet_rules_[0])
#define MapOceanCoverage (MapStorage.metadata_.planet_rules_[1])
#define MapLandCoverage (MapStorage.metadata_.planet_rules_[2])
#define MapErosiveForces (MapStorage.metadata_.planet_rules_[3])
#define MapPlanetaryOrbit (MapStorage.metadata_.planet_rules_[4])
#define MapCloudCover (MapStorage.metadata_.planet_rules_[5])
#define MapNativeLifeForms (MapStorage.metadata_.planet_rules_[6])
#define MapFilePath (MapStorage.metadata_.file_path_)
#define MapTiles (MapStorage.tiles_)
#define MapAbstractTiles (MapStorage.abstract_tiles_)

static_assert(sizeof(Landmark) == 40, "native landmark stride");
static_assert(offsetof(Landmark, x) == 0, "native landmark x");
static_assert(offsetof(Landmark, y) == 4, "native landmark y");
static_assert(offsetof(Landmark, name) == 8, "native landmark name");
static_assert(offsetof(MapMetadataFields, longitude_bounds_) == 0x000, "native longitude bounds");
static_assert(offsetof(MapMetadataFields, latitude_bounds_) == 0x004, "native latitude bounds");
static_assert(offsetof(MapMetadataFields, rand_seed_) == 0x008, "native map random seed");
static_assert(offsetof(MapMetadataFields, sea_level_) == 0x00C, "native sea level");
static_assert(offsetof(MapMetadataFields, sea_level_council_) == 0x010, "native council sea level");
static_assert(offsetof(MapMetadataFields, area_) == 0x014, "native map area");
static_assert(offsetof(MapMetadataFields, area_sq_root_) == 0x018, "native map area root");
static_assert(offsetof(MapMetadataFields, is_flat_) == 0x01C, "native flat map flag");
static_assert(offsetof(MapMetadataFields, landmark_count_) == 0x020, "native landmark count");
static_assert(offsetof(MapMetadataFields, landmarks_) == 0x024, "native landmark records");
static_assert(offsetof(MapMetadataFields, abstract_long_bounds_) == 0xA24, "native abstract longitude");
static_assert(offsetof(MapMetadataFields, abstract_lat_bounds_) == 0xA28, "native abstract latitude");
static_assert(offsetof(MapMetadataFields, abstract_area_) == 0xA2C, "native abstract area");
static_assert(offsetof(MapMetadataFields, planet_rules_) == 0xA30, "native planet rule array");
static_assert(offsetof(MapMetadataFields, file_path_) == 0xA4C, "native map file path");
static_assert(sizeof(MapMetadataFields) == 0xA9C, "native network metadata extent");
static_assert(sizeof(((MapMetadataFields *)0)->planet_rules_) == 0x1C, "native planet rule extent");
static_assert(offsetof(MapStorageWindow, metadata_) == 0, "native metadata prefix");
// Host witnesses can have eight-byte pointers. Only the actual i386 build
// establishes the pointer-tail/file span; host layout is not native ABI proof.
static_assert(sizeof(void *) != 4 || offsetof(MapStorageWindow, tiles_) == 0xA9C,
              "native map tile pointer cell");
static_assert(sizeof(void *) != 4 || offsetof(MapStorageWindow, abstract_tiles_) == 0xAA0,
              "native abstract pointer cell");
static_assert(sizeof(void *) != 4 || sizeof(MapStorageWindow) == 0xAA4,
              "native map file storage extent");
// The tile-flag mask cleared off a Map record's `bit` dword, and the value
// argument at the four tile-setter sites that hand the mask over rather than
// applying it. Image .data holds 0x00288050. See map.cpp, which defines it
// beside the evidence.
extern uint32_t MapTileFlagClearMask;          // 0x006919EC
void __cdecl map_resample(int width, int height);
extern int MapBaseSubmergedCount[8];
extern int MapBaseIdClosestSubmergedVeh[8];
extern int BrushVal1; // TODO: more descriptive variable name
extern int BrushVal2; // TODO: more descriptive variable name
extern int WorldBuildVal1; // TODO: more descriptive variable name

extern Continent Continents[MaxContinentNum];  // 0x009AA730
extern RulesNatural Natural[MaxNaturalNum];    // 0x0094ADE0
extern int MapLongitude; // signed half-width tile-row stride
extern int AltNatural[11];
// The table AltNatural is RESET from, immediately above it in .data and the
// same 11 ints: world_build's first statement copies all eleven over
// AltNatural (`mov ecx, 0xb; rep movsd` from 0x0068FAF4 to 0x0068FB4C) before
// any altitude band is computed. Shipped values { 0, 20, 40, 60, 80, 100,
// 120, 140, 160, 180, 200 } - the nominal contour of each altitude band.
extern int AltNaturalDefault[11];
// Shared contour targets: world_rivers selects a tile's river contour,
// elev_at compares the climate band, and world_linearize_contours maps the
// AltNaturalDefault intervals into this table before copying it to AltNatural.
extern int AltContour[11];

// `int` throughout, matching both the definition in src/map.cpp and the
// catalogue's ?whose_territory@@YAHHHHPAHH@Z. The header said `uint32_t`,
// so callers emitted ...@@YAHIIIPAHH@Z and found no definition.
int __cdecl whose_territory(int faction_id, int x, int y, int *base_id,
                                      BOOL ignore_comm);
int __cdecl base_territory(int faction_id, int x, int y);
int __cdecl crappy(int x, int y);
// NOTE: abs is a real call throughout the image (553 `call _abs` sites, zero
// inlined) and stdafx.h's project-wide `#pragma function(..., abs, ...)`
// line keeps it one. This file carried a non-inline `abs_call` forwarder
// before that line was extended (2026-09-03) - VC6 refuses to let a TU
// define the intrinsic (C2169), so the forwarder was the only source
// spelling that reached a call.
void __cdecl alt_put_detail(int x, int y, int detail);
int __cdecl alt_natural(int x, int y);
void __cdecl world_alt_put_detail(int x, int y);
BOOL __cdecl sea_coast(int region_dst, int region_src);
int __cdecl sea_coasts(int region_src);
BOOL __cdecl base_on_sea(int base_id, int region_sea);
int __cdecl base_coast(int base_id);
BOOL __cdecl port_to_coast(int base_id, int region);
BOOL __cdecl transport_base(int base_id);
BOOL __cdecl naval_base(int base_id);
BOOL __cdecl convoy(int veh_id, int base_id);
BOOL __cdecl get_there(int veh_id, int x_dst, int y_dst);
int __cdecl coast_or_border(int x_point_a, int y_point_a, int x_point_b,
                           int y_point_b, int faction_id);
// INLINE, AND IN THE HEADER. The image has no `map_loc` - every caller
// computes the tile address itself, because this is a helper the tree
// invented to name what the original open-coded. Defined in a .cpp, VC6
// cannot inline it and every one of its callers pays a `call` the image
// does not make. Historical source census: more than a hundred such uses
// were then under map.cpp; that file grouping has since been reorganized.
// `int`, not `uint32_t`: the image shifts x with `sar ecx, 1` at 0x005001BF,
// which is the arithmetic shift a SIGNED right-shift compiles to. Unsigned
// gives `shr` and is one byte different in every caller.
// MapTiles itself, not the map_tiles() budget accessor: the accessor level
// flips the MapLongitude/tile-base register tie in set_course and alien_base
// (2026-11-20, no other marker moves).
inline Map *__cdecl map_loc(int x, int y) {
  return &MapTiles[(x >> 1) + y * MapLongitude];
}
void __cdecl temp_set(int x, int y, int temperature);
void __cdecl climate_set(int x, int y, int climate);
int __cdecl elev_at(int x, int y);
void __cdecl alt_set_both(int x, int y, int altitude_natural);
int __cdecl alt_get_ocean_detail(int x, int y, int corner, int point);
void __cdecl owner_set(int x, int y, int faction_id);
void __cdecl site_set(int x, int y, int site);
void __cdecl using_set(int x, int y, int faction_id);
BOOL __cdecl lock_map(int x, int y, int faction_id);
void __cdecl unlock_map(int x, int y, int faction_id);
void __cdecl rocky_set(int x, int y, int rocky);
void __cdecl code_set(int x, int y, int code);
int __cdecl minerals_at(int x, int y);
int __cdecl goody_at(int x, int y);
void __cdecl site_radius(int x, int y, int UNUSED(unk_val) unk_val);
int __cdecl new_landmark(int x, int y, LPCSTR name);
BOOL __cdecl valid_landmark(int x, int y, int faction_id);
void __cdecl kill_landmark(int x, int y);
int __cdecl is_coast(int x, int y, BOOL is_base_radius);
void __cdecl rebuild_vehicle_bits();
void __cdecl rebuild_base_bits();
BOOL __cdecl map_init();
void __cdecl map_wipe();
BOOL __cdecl map_write(FILE *map_file);
BOOL __cdecl map_read(FILE *map_file);
void __cdecl quick_zoc(int x_src, int y_src, int faction_id, int x_dst,
                                 int y_dst, int *x_zoc, int *y_zoc);
 int __cdecl radius_move(int x_src, int y_src, int x_dst, int y_dst, int range);
int __cdecl compass_move(int x_src, int y_src, int x_dst, int y_dst);
int __cdecl is_sensor(int x, int y);
int __cdecl good_sensor(int faction_id, int x, int y);
BOOL __cdecl has_temple(int faction_id);
void __cdecl world_alt_set(int x, int y, int altitude, BOOL is_set_both);
void __cdecl world_raise_alt(int x, int y);
void __cdecl world_lower_alt(int x, int y);
void __cdecl brush(int x, int y, int altitude);
void __cdecl paint_land(int x, int y, int altitude, int radius);
void __cdecl build_continent(int size);
void __cdecl build_hills(int altitude);
void __cdecl world_riverbeds();
BOOL __cdecl world_validate();
void __cdecl world_temperature();
void __cdecl world_rocky();
void __cdecl world_erosion();                  // 0x005C2CB0
int __cdecl world_site(int x, int y, BOOL is_ocean_site);
void __cdecl world_analysis();
void __cdecl world_polar_caps();
// Current owners: fixup_landmarks is in map_grid.cpp; world_rainfall is
// in world.cpp.
void __cdecl fixup_landmarks();
void __cdecl world_rainfall();
// Not yet recovered - pending_bodies forwarders. world_climate calls each
// BY NAME.
//
// Historical compiler/context notes from the 2026-09-05 pass: the old note
// placed world_fungus, world_build and Fractal methods in map.cpp and called
// several world-builder artifacts BLOCKED. Those owner/status statements are
// superseded: current recovered world-builder functions and Fractal methods
// are in world.cpp. The historical stack observation for world_erosion was
// `sub esp, 0x314` = the 722-byte Fractal plus fourteen stack locals.
// Historical notes also recorded six calls in world_rivers and rainfall and
// a condensed rainfall artifact whose middle pass wanted re-deriving.
// Current definitions for world_fungus, world_build, world_rainfall and
// Fractal methods are in world.cpp; this history is not a current TU claim.
// Names this pass settled, so nothing is re-derived:
//   0x0068FB20                      AltContour (map.h, below)
//   0x0068FAF4                      AltNaturalDefault (map.h, below)
//   0x006919EC                      MapTileFlagClearMask (map.cpp defines it)
//   0x0068FB50                      &AltNatural[1]
//   0x00945B00                      Paths (path.cpp)
//   0x009A6488                      ExpansionEnabled (game.cpp)
//   0x009502F0..0x00950304          WorldBuilder.deep_water / shelf / plains /
//                                   beach / hills
//   0x00950308 / 0x00950320         WorldBuilder.fungus / .islands
void __cdecl do_checksums(int type);           // 0x0051E760
void __cdecl world_shorelines();                // 0x005C3F70
void __cdecl world_rivers();                    // 0x005C38B0
// ?world_climate@@YAXXZ at 0x005C5A30 - still an original body, behind a
// forwarder in src/pending_bodies.cpp. See draw_map in mapwin.h.
void __cdecl world_climate();

// The skip flag world_climate tests (map.cpp defines both of the pair it
// reads); control_game (game.cpp) sets and clears it around each turn.
extern uint32_t WorldClimateSkipTerrainClear;  // 0x0068F21C
// map.cpp defines both. world_build raises the pair while it regenerates the
// terrain and clears them again at its tail, around world_climate.
extern uint32_t WorldClimateSkipTerritoryReset;  // 0x009B22EC
extern uint32_t WorldClimateRedrawRequest;       // 0x009B22E8
// ?custom_planet@@YAHHH@Z at 0x0058C2A0 - still an original body, behind a
// forwarder in src/pending_bodies.cpp. It has a second span at
// 0x006605A5-0x006607D7, which is why it is a long way from being promoted.
int __cdecl custom_planet(int a, int b);
void __cdecl world_linearize_contours();
void __cdecl world_crater(int x, int y);
void __cdecl world_monsoon(int x, int y);
void __cdecl world_sargasso(int x, int y);
void __cdecl world_ruin(int x, int y);
void __cdecl world_dune(int x, int y);
void __cdecl world_diamond(int x, int y);
void __cdecl world_fresh(int x, int y);
void __cdecl world_volcano(int x, int y, BOOL is_not_landmark);
void __cdecl world_borehole(int x, int y);
void __cdecl world_temple(int x, int y);
void __cdecl world_unity(int x, int y);
void __cdecl world_fossil(int x, int y);
void __cdecl world_canyon(int x, int y);
void __cdecl world_mesa(int x, int y);
void __cdecl world_ridge(int x, int y);
void __cdecl world_geothermal(int x, int y);
void __cdecl world_landmarks();
int __cdecl zoc_any(int x, int y, int faction_id);
int __cdecl zoc_veh(int x, int y, int faction_id);
int __cdecl zoc_sea(int x, int y, int faction_id);
int __cdecl zoc_move(int x, int y, int faction_id);
int __cdecl mandate_color(int mandate);

// Shared source-owned terrain tables; original starts and evidence live at
// their definitions in map_grid.cpp. Bonus source windows are 113 bytes, not a
// claim that the original allocations have exactly those upper bounds.
extern const unsigned char AltDirectionTable[49 * 5];
extern unsigned char AltBonusArid[113];
extern char AltBonusMoist[113];
extern char AltBonusRainy[113];
extern char AltBonusFlat[113];
extern char AltBonusOcean[113];

MEASURED inline BOOL __cdecl on_map(int x, int y) {
    return y >= 0 && y < (int)MapLatitudeBounds && x >= 0 && x < (int)MapLongitudeBounds;
}


// Shared inline coordinate-wrap implementation. Keep the mapped `xrange`
// symbol out of line for source owners whose pinned code calls it directly.
// The flat-first ternary: expanded copies (quick_zoc, brush, borehole,
// action_home, the scoot sampler) test the flat bit first, store each arm to
// the result and reread MapLongitudeBounds per arm.
inline int __cdecl wrap_map_x(int x) {
    return (MapIsFlat & 1) ? x
        : x < 0 ? x + MapLongitudeBounds
        : x >= MapLongitudeBounds ? x - MapLongitudeBounds : x;
}

// xrange is a header inline (Mac xrange__Fi): the second wrap, hoisting
// MapLongitudeBounds into one register. The image keeps one out-of-line copy
// at 0x0048BEE0 (marker in planwin.cpp, among PlanWin's COMDATs: opticenter's
// budget refuses it), which enemy_move, base_build and battle_fight also call;
// calculate_dimensions, Path::continents and value_of_base expand it.
MEASURED inline int __cdecl xrange(int x) {
    if (!(MapIsFlat & 1)) {
        const int longitude_bounds = MapLongitudeBounds;
        if (x < 0) return x + longitude_bounds;
        if (x >= longitude_bounds) return x - longitude_bounds;
    }
    return x;
}

// The third wrap spelling (provisional name; no Mac traceback symbol, its
// copies are all expanded): the argument is wrapped in place, `x += bounds` /
// `x -= bounds` into the argument's own register, with MapLongitudeBounds
// hoisted like xrange's. Image: world_rainfall's x_west (0x005C45CF
// `add esi,edi`), give_hints' enemy scan (0x00512D5E), use_ability's radius
// scan (0x004D828B `add eax,edx`), battle_fight's withdraw square (0x0050992D).
// Neither wrap_map_x (stores each arm to a new result) nor xrange (returns
// `x + bounds` as a new value) reproduces those arms; the in-place body with
// the bounds read twice instead costs use_ability's /Ob2 budget.
inline int __cdecl wrap_x_in_place(int x) {
    if (!(MapIsFlat & 1)) {
        const int longitude_bounds = MapLongitudeBounds;
        if (x < 0) x += longitude_bounds;
        else if (x >= longitude_bounds) x -= longitude_bounds;
    }
    return x;
}

// The fourth wrap spelling (provisional name; no Mac traceback symbol): the
// bounds are read into a local BEFORE the flat-bit test, so the read stays at
// the top of the loop body instead of being hoisted as a global register
// candidate. Image: terraform's treaty-radius loop loads MapLongitudeBounds
// at the body top, ahead of `test eax,eax` on the hoisted flat bit
// (0x004D4171); wrap_map_x there is hoisted to the preheader and reloaded at
// the latch.
inline int __cdecl wrap_x_bounds_first(int x) {
    const int longitude_bounds = MapLongitudeBounds;
    return (MapIsFlat & 1) ? x
        : x < 0 ? x + longitude_bounds
        : x >= longitude_bounds ? x - longitude_bounds : x;
}

// The Mac's abstract-map helpers (xrange_abstract__Fi, on_abstract__Fii,
// expand__Fi; enemy_strategy's bridge scan calls each): the wrap and the
// bounds test on the abstract map, and an abstract coordinate scaled to the map.
// Mac xrange_abstract__Fi tests the flat bit first and returns (`bnelr`);
// the image's one copy (enemy_strategy 0x00563170) lays the flat arm first.
inline int __cdecl xrange_abstract(int x) {
    if (MapIsFlat & 1) return x;
    if (x < 0) return x + MapAbstractLongBounds;
    if (x >= MapAbstractLongBounds) return x - MapAbstractLongBounds;
    return x;
}

inline BOOL __cdecl on_abstract(int x, int y) {
    return x >= 0 && x < MapAbstractLongBounds && y >= 0 && y < MapAbstractLatBounds;
}

inline int __cdecl expand(int x) {
    return x * 5;
}

MEASURED inline BOOL __cdecl bad_reg(int region) {
    return (region & RegionBounds) == RegionBounds || !(region & RegionBounds);
}

MEASURED inline int __cdecl alt_at(int x, int y) {
    return map_loc(x, y)->climate >> 5;
}

MEASURED inline int __cdecl alt_detail_at(int x, int y) {
    return map_loc(x, y)->contour;
}

MEASURED inline int __cdecl region_at(int x, int y) {
    return map_loc(x, y)->region;
}

void __cdecl region_set(int x, int y, int region);

void __cdecl bit_put(int x, int y, int bit);

void __cdecl bit_set(int x, int y, int bit, BOOL set);
void __cdecl bit2_set(int x, int y, int bit2, BOOL set);

// IN THE HEADER, and `MEASURED` so they are still emitted standalone. Both are
// real bodies in the image AND are inlined into their callers: `osmx calls
// 0x00592140` reports that goody_at makes NO calls at all, and it reads a
// tile's bits and tests whether the tile is ocean. A .cpp definition can only
// ever be one of those two things.
MEASURED inline int __cdecl bit_at(int x, int y) {
    return map_loc(x, y)->bit;
}

void __cdecl synch_bit(int x, int y, int faction_id);

MEASURED inline int __cdecl veh_who(int x, int y) {
    Map *tile = map_loc(x, y);
    // Two returns of -1, as base_who and anything_at: Path::find's two
    // expansions (0x59AE58, 0x59B6EF) store -1 in two separate copies. The
    // second one is a ternary arm, not a second guard clause: with the guard
    // clause (one /Ob2 cost class dearer, same copy 0x00500250) enemy_move
    // refuses this inline at 0x56CA61 where the image expands it
    // (MATCHING_GUIDE 2.8).
    if (!(tile->bit & BIT_VEH_IN_TILE)) {
        return -1;
    }
    // `int`: the image branches with `jl` at 0x00500281 - the SIGNED test -
    // and `uint32_t` gives `jb`, one opcode different in each of the three
    // siblings that share this shape.
    int owner = tile->val2 & 0xF;
    return owner >= 8 ? -1 : owner;
}

MEASURED inline int __cdecl x_dist(int x_point_a, int x_point_b) {
    int dist = abs(x_point_a - x_point_b);
    if (!(MapIsFlat & 1)) {
        return dist > (int)MapLongitude ? MapLongitudeBounds - dist : dist;
    }
    return dist;
}

// Emitted at 0x004F8090 and called from five functions, but inlined by the
// four-argument overload and by vulnerable.
MEASURED inline int __cdecl vector_dist(int x_distance, int y_distance) {
    x_distance = abs(x_distance);
    y_distance = abs(y_distance);
    int largest = (x_distance > y_distance) ? x_distance : y_distance;
    int smallest = (x_distance < y_distance) ? x_distance : y_distance;
    // Preserve `>> 1`, not `/ 2` (arithmetic shift semantics).
    return largest - ((((y_distance + x_distance) >> 1) - smallest + 1) >> 1);
}

// No named locals: probe 0x0059F120 expands x_dist at level 3 (probe ->
// vulnerable -> this -> x_dist, 0x5A16B3) and calls the two-argument
// overload. A level-3 site gets what is left of its parent's share after the
// parent's own charge (MATCHING_GUIDE 2.8 rule 8), and the two-local body was
// dear enough to refuse it; vulnerable, mind_control and the out-of-line copy
// 0x005A5910 compile identically either way.
// The Mac's four-argument vector_dist__Fiiii (ours was a second inline,
// map_dist, with this body). enemy_move loads the first x into a register
// before the abs call at each site (0x576FF1: y, ty, x; abs; push tx, x;
// x_dist; vector_dist), the fingerprint of inline parameters, and so can
// share one tail between two arms (0x576FEE jmp 0x576FFD).
MEASURED inline int __cdecl vector_dist(int x_point_a, int y_point_a, int x_point_b, int y_point_b) {
    return vector_dist(x_dist(x_point_a, x_point_b), abs(y_point_a - y_point_b));
}

// Not inline: its only caller, enemy_strategy, calls it out of line twice
// (0x56313B, 0x5631C3) and no unit open-codes it; the body is in map_grid.cpp
// beside abstract_set.
uint8_t __cdecl abstract_at(int x, int y);

void __cdecl abstract_set(int x, int y, uint8_t region);

int __cdecl radius_move(int x_radius_off, int y_radius_off, int range);

// INLINE: the image has no temp_at - it open-codes what this names.
inline uint32_t __cdecl temp_at(int x, int y) {
    return map_loc(x, y)->climate & 7;
}

// The Mac's climate_at__Fii body: the rainfall level 0-2 (rlwinm 29,30,31 =
// (climate >> 3) & 3), not the masked RAINFALL_* bits. Its callers compare
// levels (Mac enemy_move +0xcdc `cmpwi r3, 2`, world_rocky `cmpwi r0, 1`).
// VC6 folds the level compare back into the masked byte compare
// (enemy_move 0x56C786: and dl, 0x18 / cmp dl, 0x10 / jb).
inline int __cdecl climate_at(int x, int y) {
    return (map_loc(x, y)->climate >> 3) & 3;
}

// The Mac's sunny__Fii body (24 bytes): elevation above the shelf, floored
// at 0. Its callers pass temp_at(x, y) first (can_terraform 0x668,
// enemy_move 0xcec and 0x2124), which the 2000 body ignores.
inline int __cdecl sunny(int temp, int alt) {
    return alt - 2 < 0 ? 0 : alt - 2;
}

// INLINE: the image has no altitude_at - it open-codes what this names.
inline int __cdecl altitude_at(uint32_t x, uint32_t y) {
    return map_loc(x, y)->climate & 0xE0;
}

// INLINE: the image has no owner_at - it open-codes what this names.
// `int`, not `uint32_t`: its callers compare the result against 8, and the
// image branches with `jl` - the SIGNED test - at 0x00500281 and in two
// siblings. Unsigned gives `jb`, one opcode different in each of them.
inline int __cdecl owner_at(int x, int y) {
  return map_loc(x, y)->val2 & 0xF;
}

// INLINE: the image has no lock_at - it open-codes what this names.
inline uint32_t __cdecl lock_at(uint32_t x, uint32_t y) {
    return (map_loc(x, y)->val3 >> 3) & 7;
}

// The Mac's rocky_at__Fii body (rocky level 0-2). VC6 folds a compare of
// the shifted level into the image's masked dword compare (and ecx, -0x40 /
// cmp ecx, 0x40 / jle at 0x004D3C24 is `rocky_at(x, y) > 1`).
inline int __cdecl rocky_at(int x, int y) {
    return map_loc(x, y)->val3 >> 6;
}

// INLINE: the image has no bit2_at - it open-codes what this names.
inline uint32_t __cdecl bit2_at(uint32_t x, uint32_t y) {
    return map_loc(x, y)->visible[0];
}

// The Mac's code_at__Fii (40 bytes, out of line; can_terraform calls it):
// the landmark code, `lwz +0xC / srawi 24`, a signed int. The image has no
// copy out of line; VC6 folds its zero test into `test [+0xC], 0xff000000`
// (near_landmark 0x005C5C3B, can_terraform 0x005653D7).
inline int __cdecl code_at(int x, int y) {
    return map_loc(x, y)->visible[0] >> 24;
}

// The halved |dy| + x_dist reach. alien_move, enemy_planet_buster and
// enemy_move load all four coordinates into registers before the abs call at
// each site (0x56F0E0: y, ty, tx, x; abs; push tx, x; x_dist), the fingerprint
// of inline parameters. The image has no copy out of line; every caller
// expands it (action_destroy, action_home, action_airdrop, action_give too:
// sar 1, not a signed /2).
// The Mac's name: cursor_dist__Fiiii, same body.
inline int cursor_dist(int x1, int y1, int x2, int y2) {
    return (abs(y1 - y2) + x_dist(x1, x2)) >> 1;
}

MEASURED inline BOOL __cdecl is_ocean(int x, int y) {
    return (map_loc(x, y)->climate & ~0x1F) < ALT_BIT_SHORE_LINE;
}

// Resource bonus queries use the canonical provider in map_grid.cpp.
int __cdecl bonus_at(int x, int y, int unk_val);

MEASURED inline int __cdecl base_who(int x, int y) {
    Map *tile = map_loc(x, y);
    // Two early returns: Path::find's expansion (0x59B1C1, 0x59B1D5) stores
    // -1 to its result in two separate copies, after `jne` and `jl`.
    if (!(tile->bit & BIT_BASE_IN_TILE)) {
        return -1;
    }
    // `int`, as in veh_who: the image's test is `jl`.
    int owner = tile->val2 & 0xF;
    if (owner >= MaxPlayerNum) {
        return -1;
    }
    return owner;
}

// is_known is a header inline like base_who: its out-of-line copy 0x00579840
// sits in the same run of copies in enemy_move's unit, the image calls it only
// from enemy_move (13 sites), and every other caller expands the
// MAP_REVEALED-or-visibility test.
MEASURED inline BOOL __cdecl is_known(int x, int y, int faction_id) {   // 00579840
    return (PlayersData[faction_id].flags & PFLAG_MAP_REVEALED
        || map_loc(x, y)->visibility & (1 << faction_id));
}

// is_port is a header inline like base_who and anything_at: its out-of-line
// copy 0x00579A00 closes the run of header-inline copies in enemy_move's unit
// (x_dist, base_who, anything_at, veh_top, veh_moves, proto_power), the image
// calls it only from the budget-exhausted giants (probe 4, enemy_move 2), and
// everything else (enemy_strategy, facility_avail, veh_avail, pact_withdraw,
// time_warp, base_build) expands `is_coast(Bases[b].x, Bases[b].y, r)`.
MEASURED inline BOOL __cdecl is_port(int base_id, BOOL is_base_radius) {   // 00579A00
    return is_coast(Bases[base_id].x, Bases[base_id].y, is_base_radius);
}

// MEASURED inline, as base_who: world_alt_set and action_fungal inline it.
// Two early returns, as base_who: enemy_move's two expansions whose result
// is kept (0x56BB35, 0x56C194) store -1 to `owner` in two separate copies,
// after `jne` and after `jl`; the nested-if body has one. Same copy
// (0x005798E0) and the same /Ob2 decisions in every caller.
MEASURED inline int __cdecl anything_at(int x, int y) {
    Map *tile = map_loc(x, y);
    if (!(tile->bit & (BIT_VEH_IN_TILE | BIT_BASE_IN_TILE))) {
        return -1;
    }
    // `int`, as in veh_who: the image's test is `jl`.
    int owner = tile->val2 & 0xF;
    if (owner >= MaxPlayerNum) {
        return -1;
    }
    return owner;
}

// Defined by the world-generation owner in world.cpp.
BOOL __cdecl near_landmark(int x, int y);

// Historical header-placement evidence follows; standalone ownership is in map.cpp.
// MEASURED inline: naval_base (0x0050E3C0) and convoy (0x0050E5C0) call_diff MORE
// by exactly this - the image inlines port_to_port's whole 422-byte body at both,
// despite it having its own real callers elsewhere (get_there, veh.cpp's
// valid_patrol) that keep it a real call there. This tree's compiler is less
// selective: get_there (0x0056B320, not in this file's scope) went from
// call_diff-clean to FEWER-by-one after this move - it was already MISMATCH
// (12/147) and stays MISMATCH, so `osmx check` holds at 0 REGRESSED, but its call
// shape is now slightly worse. valid_patrol (veh.cpp) was unaffected either way.
// Left this way because naval_base/convoy's fix is unconditionally right (the
// image really does inline it there) and per-call-site selectivity is not
// something a header-scope `inline` keyword can express.
BOOL __cdecl port_to_port(int base_id_src, int base_id_dst);

// MEASURED inline: `callers 0` in the image - lock_map (0x00591C90), its only
// source-level caller, call_diff'd MORE by exactly one call on this.
MEASURED inline void __cdecl lock_set(int x, int y, int faction_id) {
    Map *tile = map_loc(x, y);
    tile->val3 &= 0xC7;
    tile->val3 |= (faction_id & 7) << 3;
}

// Map owns this lookup and its same-unit landmark removal consumer.
int __cdecl find_landmark(int x, int y, int radius_range_offset);

MEASURED void __cdecl map_shutdown();

void __cdecl alt_set(int x, int y, int altitude);
void __cdecl delete_landmark(int x, int y);

// site_at is a header inline like is_known: its out-of-line copy 0x005797D0
// sits in the run of header-inline copies in enemy_move's unit (x_dist,
// site_at, is_known, base_who, ...), the image calls it only from enemy_move,
// and every other caller (give_hints, setup_player,
// MapWin::gen_terrain_poly) expands the cached-site lookup; reset_territory
// writes the lookup out on its walked tile pointer, as the image reads it.
MEASURED inline int __cdecl site_at(int x, int y, int is_ocean_site) {   // 005797D0
    Map *tile = map_loc(x, y);
    if (tile->bit & BIT_BASE_RADIUS) {
        return 0;
    }
    int site = tile->val2 >> 4;
    if (site != 0) {
        return site;
    }
    const int generated = world_site(x, y, is_ocean_site);
    site_set(x, y, generated);
    return generated;
}
