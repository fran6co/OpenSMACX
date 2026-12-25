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

#include "vert.h"

 /*
  * Texture class
  *
  * The original array lifetime helpers use a 0x70 stride; independently
  * bounded radius globals have that same extent. The constructor clears
  * the pixel pointer at 0, dimensions at 4 and 8, and borrowed flag at 0x6C.
  * Raster accesses and extract identify the vertex arrays between them,
  * as documented beside their declarations. close frees owned pixels;
  * borrowed textures do not release their external storage. These field
  * relationships support the layout below, not an original class-name claim.
  */
// The rasteriser uses the shared polygon vertex declaration in vert.h.
// The remaining types are reached only through pointers here.
class Buffer;
class TextureStore;
struct TexHeap;

// Shared raster key/threshold; terrain initialization supplies its value.
// Original storage and writer evidence are bound beside its definition.
extern unsigned int TextureRasterKey;
extern int TextureLightFloor;
extern int TextureLightCeiling;
extern int TextureRowPitchScratch;

/*
 * THE EDGE SCANNER, one per polygon side, and the state `setup_edge` and
 * `setup_edge_gouraud` fill in for the scanline loop that follows them.
 *
 * SIZED BY WHAT THE TWO SETUPS WRITE, and they agree with the callers: the
 * plain `setup_edge` writes 0x00..0x30 and stops, `setup_edge_gouraud` adds
 * the two fixed-point colour fields at 0x34 and 0x38 and stops, and the
 * largest caller (draw at 0x006233C0) declares `int edge[15]` = 0x3C bytes
 * for the pair of them. Fifteen ints is the superset, to the byte.
 */
struct EdgeScan {
    // ONE EDGE OF THE POLYGON, and the state the two setups leave for the
    // scanline loop. Named from what `setup_edge`, `setup_edge_gouraud` and
    // `edge_step` do to each slot; the three read as one DDA once the names
    // are in - `accumA += deltaA`, and so on down the channels.
    int f0;           // 0x00 vertex traversal direction, -1 or +1
    int counter;      // 0x04 rows this edge spans, the DDA's divisor
    int id;           // 0x08 next endpoint's vertex index
    int accumA;       // 0x0c first interpolant, accumulator
    int accumB;       // 0x10 second interpolant, accumulator
    int deltaA;       // 0x14 first interpolant's step
    int deltaB;       // 0x18 second interpolant's step
    int accumC;       // 0x1c third channel, accumulator
    int deltaC;       // 0x20 third channel's step
    int extraDeltaC;  // 0x24 added to accumC when the fraction wraps
    int fracAccum;    // 0x28 the DDA's fractional accumulator
    int fracDelta;    // 0x2c its step
    int fracSub;      // 0x30 what comes back off it on a wrap
    int accumD;       // 0x34 gouraud light, accumulator
    int deltaD;       // 0x38 gouraud light, step
};
static_assert(sizeof(EdgeScan) == 0x3C, "cached edge record stride");

// Embedded UV pairs share Vert's signed x/y representation and eight-byte
// stride: extract writes Texture+0x0C and +0x2C through +0x6B, while the
// original PAUVert APIs and setup consumers establish the same coordinate
// accesses. UV and screen geometry remain separate roles, not separate
// speculative record declarations.

class Texture {
 public:
  // homed from 00622db0.cpp
  void draw_trans_3(Buffer *buffer, Vert *verts, int *zvals, int count,
                   Vert *edgeVerts, int fill_color);

 public:
  // homed from 00619d80.cpp
  void draw_trans2(Buffer *buffer, Vert *verts, int use_eight_vertices);

 public:
  Texture();
  ~Texture();
  void close();

  // ===== THE SOFTWARE BLITTERS =====
  // Every one of these is a scanline polygon fill over `Buffer`'s pixel
  // block, differing only in the blend it applies per texel: plain copy,
  // colour-key transparency, alpha, mask-from-source, mask-from-destination,
  // and the two gouraud-shaded variants that interpolate a colour along each
  // edge. `draw_coast` is the coastline overlay, which blends the edge band
  // of a neighbouring texture. The two `setup_edge` helpers are the shared
  // DDA edge walker, `static` because it reads and writes no Texture field -
  // the image's names end `QAA`, a static __cdecl member.
  // The parameter names below are read off the bodies, not guessed: every
  // one of these opens by storing its arguments into the fixed blit slots,
  // and the slot names say what went there. `zvals` is the per-vertex depth
  // array the light-threshold scan walks, `remap` is the colour-key table,
  // and `edgeVerts` is the second vertex-array base - the one that is either
  // `corners_` or `cornersAndMids_` on the texture itself, or a caller's
  // array when the polygon is not the whole texture.
  int extract(Buffer *buffer, int x, int y, int width, int height,
              TexHeap *heap);
  // 0x006196D0: rectangle forwarding overload. The third incoming 32-bit
  // slot is unused; int preserves its ABI without claiming its original type.
  int extract(Buffer *buffer, RECT *rect, int unused);
  // 0x006198E0 uses explicit UV vertices and opaque, inclusive spans from
  // borrowed 256-byte-pitch texture pages; unlike the color-key overload.
  void draw_trans(Buffer *buffer, Vert *verts, int count, Vert *uv);
  // 0x0061A281..0x0061A2AA selects four vertices for zero, eight otherwise.
  void draw_trans(Buffer *buffer, Vert *verts, int use_eight_vertices);
  // 0x006239B0, the narrowest of the sentinel wrappers: a5 == -1 forwards
  // straight to the four-argument overload above.
  void draw_trans(Buffer *buffer, Vert *verts, int count, Vert *last,
                  int sentinel);
  // 0x0061A760: the color-key raster over an arbitrary caller vertex/UV pair.
  // Four arguments (ret 0x10): the count is a plain scalar the catalogue had
  // as `int *`, and the last argument is the explicit UV vertex base. The
  // kernel skips only texels equal to the low byte of TextureRasterKey; the
  // provisional draw_color_key name records the behaviour, not an original
  // debug symbol.
  void draw_color_key(Buffer *buffer, Vert *verts, int count, Vert *uv);
  // 0x006239E0: the alternating-row variant. color == -1 forwards to the
  // four-argument overload before any lock or FPU reset; every other value
  // runs the keyed raster with absolute even screen rows recolored to the
  // color's low byte and odd rows copied, keeping color-key holes in both.
  void draw_color_key(Buffer *buffer, Vert *verts, int count, Vert *uv,
                      int color);
  void draw(Buffer *buffer, Vert *verts, int *zvals, int count, Vert *edgeVerts);
  void draw_trans(Buffer *buffer, Vert *verts, int *zvals, int count,
                  Vert *edgeVerts);
  void draw_mask_dest(Buffer *buffer, Vert *verts, uint8_t *remap,
                      uint8_t *palette, int count, Vert *edgeVerts);
  void draw_coast(Buffer *buffer, Vert *verts, int *zvals, Texture *coast,
                  uint8_t *remap, int count, Vert *edgeVerts);
  void draw(Buffer *buffer, Vert *verts, int *zvals, int count, Vert *edgeVerts,
            int lightThresh);
  void draw_coast(Buffer *buffer, Vert *verts, int *zvals, Texture *coast,
                  uint8_t *remap, int count, Vert *edgeVerts, int fill_color);
  static int setup_edge_gouraud(EdgeScan *edge, int index);
  static int setup_edge(EdgeScan *edge, int index);

  // ===== THE SPAN RASTERISER FAMILY =====
  // Every one of these opens `mov esi, ecx` (or `mov edi, ecx`) and never
  // reads a stack slot for the receiver, so each is a __thiscall member -
  // the archive had them as `__stdcall` free functions or as invented
  // one-method classes (RasterSrc, RasterSrc2, GouraudSrc, TriRender) before
  // the prologues settled it. They differ only in the setup they drive and
  // the blend the inner loop applies:
  //   * the `setup_edge` group interpolates position only, flat colour;
  //   * the `setup_edge_gouraud` group adds a per-pixel interpolant
  //     (u/v, or a light value on top);
  //   * `setup_edge_gouraud_cached` sets up Gouraud polygon edges through TextureStore's
  //     independent geometry/light cache channels.
  // Names marked with an address are this tree's, not the image's: those
  // bodies carry no symbol in the shipped binary, so the name says what the
  // body does and the address is the only handle the catalogue has.
  void draw_upper_threshold_trans(Buffer *buffer, Vert *verts, int *zvals, int count,
                         Vert *edgeVerts, int light_thresh);                    // 0x0061AC60
  // Alternating-row depth-cutoff fill; fillColor == -1 delegates to the
  // ordinary cutoff rasterizer. UVs are coordinate pairs, not opaque words.
  void draw2(Buffer *buffer, Vert *verts, int *zvals, int count,
             Vert *uv, int zCutoff,
             int fillColor);                                    // 0x00624670
  // THE SIX THE CATALOGUE NEVER NAMED. Their members keep the address-derived
  // name the catalogue gave them - it is the only handle the archive has for
  // them, and homing looks the definition up by it. What they are:
  //   draw_trans_quad  gouraud affine rasteriser; `mode` picks the 4- or
  //               8-vertex vertex-array base at 0x0c / 0x2c
  //   draw_coast_flat  per-span fill across two textures with a shade table
  //   draw_coast_flat_quad  dual-texture remap raster over Buffer rows; mode selects
  //               the four-corner or eight-point UV perimeter.
  //   draw_coast_quad  gouraud-lit draw over a second texture's shade table
  //   draw_coast_threshold  per-vertex Gouraud light, mask/remap and palette compositor
  //   draw_coast_lookup_quad  gouraud family, hands each span to setup_edge_shaded
  //   draw_flat_cached  affine rasteriser, setup_edge family + setup_edge_cached
  //   draw_coast_cached  cached-edge family: four setup_edge_gouraud_cached setup call sites
  void draw_trans_quad(Buffer *bufParam, Vert *verts, int *zvals, int mode);
  void draw_coast_flat(Buffer *bufIn, Vert *verts, Texture *texB, uint8_t *shadeTable,
                  int vertCount, Vert *edge_vertices);
  void draw_coast_flat_quad(Buffer *buffer, Vert *vertices, Texture *shade,
                 unsigned char *remap, int use_eight_vertices);
  void draw_coast_quad(Buffer *buffer, Vert *vertArray, int *zvals, Texture *texB,
                 uint8_t *table, int wideFlag);
  void draw_coast_threshold(Buffer *buffer, Vert *vertices, int *zvals,
                 Texture *mask_texture, unsigned char *remap, int count,
                 Vert *uv, int threshold, unsigned char *palette);
  // Shade source exposes only its leading pixel-pointer cell, not a proved
  // Texture object. Lookup reads DWORDs at byte offsets, unlike remap's stride.
  void draw_coast_lookup_quad(Buffer *param_2, Vert *param_3, int *param_4,
                  const void *shade_source, const uint32_t *remap,
                  const unsigned char *lookup_bytes, int param_8);
  // The final pointer is the shared ten-record cache consumed by setup_edge_cached;
  // flags_ selects geometry-cache replay/fill and next_record_ is its cursor.
  void draw_flat_cached(Buffer *bufParam, Vert *vertsParam, int countParam,
                  Vert *edgeVerts, TextureStore *cache);
  // 0x0061D090: receiver loads and RET 0x10 establish Texture this + four
  // stack arguments; this replaces the old free-function catalogue shape.
  void draw_quad(Buffer *buffer, Vert *vertices, int *zvals, unsigned int flag);
  void draw_coast_cached(Buffer *buffer, Vert *vertices, int *zvals,
                  Texture *shade_texture, unsigned char *remap, int count,
                  Vert *edge_vertices, TextureStore *cache);
  // 0x00623F50. Seven stack arguments, the seventh the -1 sentinel that selects the
  // forward into the span filler - the same idiom `draw2` carries.
  void draw_coast_flat_or_fill(Buffer *buffer, Vert *verts, Texture *texB,
                  uint8_t *shadeTable, int vertCount, Vert *edge_vertices,
                  int sentinel);
  // 0x00624CA0. Six stack arguments, with the fifth a TextureStore* and the
  // sixth the -1 sentinel. Vertex-pointer contracts follow the callee's
  // accesses; source-generated historical signatures were only hypotheses.
  void draw_flat_cached_or_fill(Buffer *buffer, Vert *verts, int count, Vert *edge_vertices,
                  TextureStore *cache, int sentinel);
  void draw_trans_cached(Buffer *buf, Vert *verts, int *zvals, int count,
                  Vert *edgeVerts, TextureStore *cache);                       // 0x006212B0
  void draw_threshold_cached(Buffer *buf, Vert *verts, int *zvals, int count,
                  Vert *edgeVerts, int light_thresh,
                  TextureStore *cache);                              // 0x00622810

  // ===== THE -1 SENTINEL WRAPPERS =====
  // Five thin members that all read the same way: the LAST argument is a
  // sentinel, and when it is -1 the rest are forwarded to the rasteriser of
  // the same arity. The image never loads ECX in any of them, and every
  // callee is a __thiscall member - so the receiver travels through ECX
  // untouched, which is what makes these members of Texture rather than
  // __stdcall free functions the archive had them as. The arities below are
  // read off the image, not the archive: each wrapper's `ret N` is N dwords
  // and its callee's own `ret` accounts for the N-1 forwarded arguments
  // (draw_trans_cached ret 0x18 for draw_trans_cached_or_fill's 7, draw_coast_cached's 8 for
  // draw_coast_cached_or_fill's 9, and so on), so the two ends agree for the first time.
  void draw_trans_cached_or_fill(Buffer *buf, Vert *verts, int *zvals, int count,
                  Vert *edgeVerts, TextureStore *cache,
                  int sentinel);                                 // 0x00624C70
  // The sentinel overload forwards only for -1; the cache owns ten
  // lazily populated edge records, not a scalar output flag.
  void draw_cached_lit(Buffer *buf, Vert *verts, int *zvals, int count,
                        Vert *edgeVerts, TextureStore *cache,
                        int sentinel);                                 // 0x00624CD0
  void draw_coast_cached_or_fill(Buffer *buffer, Vert *vertices, int *zvals,
                  Texture *shade_texture, unsigned char *remap, int count,
                  Vert *edge_vertices, TextureStore *cache,
                  int sentinel);                                  // 0x00624D00
  void draw_threshold_cached_or_fill(Buffer *buf, Vert *verts, int *zvals, int count,
                  Vert *edgeVerts, int light_thresh,
                  TextureStore *cache, int sentinel);            // 0x00624D40
  void draw_coast_threshold_or_fill(Buffer *buffer, Vert *vertices, int *zvals,
                 Texture *mask_texture, unsigned char *remap, int count,
                 Vert *uv, int threshold, unsigned char *palette, int sentinel);
  // 0x00621870: cached Gouraud polygon, keyed borrowed storage and
  // unkeyed owned storage with the original integer-light arithmetic.
  void draw_cached_lit(Buffer *buffer, Vert *vertices, int *light, int count,
                        Vert *uv, TextureStore *cache);

 private:
  // Indexed pixel bytes from mem_get or TexHeap; borrowed_ selects lifetime.
  // Pinned extract copies width bytes per row, with 256-byte borrowed pitch.
  unsigned char *pixels_; // 0x00
  int iWidth_;
  int iHeight_;
  // THE TWO VERTEX-ARRAY BASES, 0x0c and 0x2c. Evidenced three ways: the
  // rasterisers take a base off `this` at one of exactly those two offsets
  // and index it as Vert[4] or Vert[8] (`draw_coast_quad` and
  // `draw_coast_flat_quad` both pick `+0xc` with a vertex count of 4 and `+0x2c` with
  // 8); `extract` fills the whole 0x60 bytes between 0x0c and 0x6c with
  // exactly 24 ints; and 0x0c + 4*8 is 0x2c, 0x2c + 8*8 is 0x6c, which is
  // `borrowed_` below. What goes in them is `extract`'s to say: `corners_`
  // gets the four corners (0,0), (w-1,0), (w-1,h-1), (0,h-1) and the wide
  // array gets those four plus the four edge midpoints, which is the 8-point
  // perimeter the gouraud rasterisers interpolate across.
  Vert corners_[4];        // 0x0c .. 0x2b
  Vert cornersAndMids_[8];  // 0x2c .. 0x6b
  uint32_t borrowed_;   // 0x6C, nonzero when the pixels are not ours to free
};

static_assert(sizeof(Texture) == 0x70,
              "Texture layout must match the original executable");

/*
 * THE TERRAIN TEXTURES, the 0x70-stride band 0x0076E8A0..0x007AD010 that
 * `load_terrain` (0x00451C50) extracts out of the terrain PCX sheets.
 * Declared here because the map renderer - gen_terrain_poly (0x004632D0) and
 * the gen_radius / gen_tile family - reaches them from another TU by absolute
 * address; definitions and lifetime/stride evidence live in texture_objects.cpp.
 * load_terrain owns extraction calls. Unlike the Sprite band there is no +8
 * companion read: a Texture carries no transparent index, so the renderer
 * passes the address of the object itself to every draw_* variant.
 */
extern Texture RainfallSingleSquareMaterials[2];  // 0x0076E8A0
extern Texture PlanetRockySurfaces[4];                 // 0x0076E9E0
extern Texture FungusMaterials[30];               // 0x00776A80
extern Texture g_SUNNY_MESA_TEXTURES[8];            // 0x007797F8
extern Texture GarlandCraterPlanetTileTextures[3];        // 0x00788100
extern Texture JungleLandMapSkins[15];          // 0x00789C28
extern Texture TerrainMountPlanetTexs[3];          // 0x0078A340
extern Texture ForestTexs[16];               // 0x0078A758
extern Texture OverlayRainfallSingleTileTileTexture;      // 0x0078DD80
extern Texture RoadLandscapeTexs[9];                  // 0x00792218
extern Texture MagtubeMaterials[9];               // 0x00798E08
extern Texture FarmLandscapeTextures[9];                  // 0x00799238
extern Texture RainyLandMaterials[16];           // 0x00799738
extern Texture MaterialLandscapeFlatAridLand;            // 0x00799E48
extern Texture MoistLandLandscapeGround[16];           // 0x00799EB8
extern Texture OceanGroundTextures[2];                 // 0x007A7820
extern Texture RiverLandscapeTerrains[16];                // 0x007A7AA0
extern Texture TileTextureDuneLandOverlay;                 // 0x007AC220

// Shared radius overlays, selected by the signed map-window zoom.
extern Texture Radius1Surface;
extern Texture GroundRadius2Texture;

 /*
  * TextureStore class
  *
  * Reusable polygon-edge cache. Original 625080 uses flag bits 1/2 to
  * recompute light/geometry channels independently, and advances a ten-slot
  * ring of 0x3C-byte records after each admitted positive-height edge.
  * Both lifetime bodies set flags=3 and cursor=0 without clearing records.
  */
class TextureStore {
 public:
  // REAL AND OUT OF LINE. A body spelled `{ ; }` inline is trivial to VC6 and
  // MapWin's constructor then emits no call at all for the lone TextureStore
  // at front+0x1DB0C, which the image does emit (`call ??0TextureStore` there,
  // its only caller). Out of line, VC6's own constructor - which returns the
  // object in eax exactly as the image does - is called both there and for
  // the two arrays through the vector-construction helper.
  TextureStore();
  ~TextureStore();
  EdgeScan *next_edge_record();

  // Source names express the cache protocol, not recovered debug names.
  // 625139/6251AC/62523B read flag bits; 6250E0..6250FA advances and wraps
  // the cursor at exactly ten. A replay requires previously initialized
  // selected channels; unused record fields intentionally remain untouched.
  // RECOVERY_MEMBER: v1 TextureStore flags_ 0x0 0x00625080
  unsigned int flags_;
  // RECOVERY_MEMBER: v1 TextureStore next_record_ 0x4 0x00625080
  int next_record_;
  // SIZED BY THE EMBEDDED ARRAYS, 2026-08-30. MapWin and Console carry
  // TextureStore BY VALUE as TextureStore[4] at front+0xC and
  // TextureStore[0xC4] at front+0x98C - the image's own ??_M element
  // destructor is ??1TextureStore (0x006252B0) in both - and the second
  // array's end lands exactly on the lone TextureStore at front+0x1DB0C,
  // whose end is the field the map already names altitude_scale_. This pins
  // stride 0x260 independently of the helper: 0x98C = 0xC + 4*0x260 and
  // 0x1DB0C = 0x98C + 0xC4*0x260. Helper6250EA..F4 selects +8+cursor*3C,
  // and accesses the same UV/X/light fields as an EdgeScan. Do not zero
  // the array in construction: the original initializes channels lazily.
  // RECOVERY_MEMBER: v4 TextureStore edges_ EdgeScan[10] 0x8 0x258 0x00625080
  EdgeScan edges_[10];
};

static_assert(sizeof(TextureStore) == 0x260,
              "TextureStore must match the embedded array stride in MapWin");


typedef void *func_texture_free(void *);
