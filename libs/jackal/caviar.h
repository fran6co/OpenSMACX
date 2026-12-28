/*
 * OpenSMACX - an open source clone of Sid Meier's Alpha Centauri.
 * Copyright (C) 2013-2021 Brendan Casey
 *
 * OpenSMACX is free software: you can redistribute it and / or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, either version 3 of the License, or
 * (at your option) any later version.
 */
#pragma once

#include <stddef.h>
#include "jackal/color_table.h"
#include "caviar_render_types.h"

// caviar.cpp includes buffer.h; this forward declaration is only for the
// renderer's own Buffer-taking members declared below.
class Buffer;
class Palette;

// Shared readonly cut used by the loader's scaled chain walk.
extern const float vox_sqrt_two;

// The voxel engine installs these six callbacks as one contiguous table. The
// table precedes the renderer's disjoint packed projection rows and message
// storage in CaviarOutputMessageWindowCandidate; keep their measured offsets.
struct VoxIoCallbacks {
  void *(__cdecl *allocate)(unsigned long);
  void (__cdecl *release)(void *);
  int (__cdecl *read)(int, char *, long);
  int (__cdecl *write)(int, void *, long);
  long (__cdecl *seek)(int, long, int);
  long (__cdecl *tell)(int);
};

// UNALIGNED BY CONSTRUCTION: this group lives at 0xA5 inside `Caviar`, so it
// must have alignment 1 or the class grows. `pack(1)` is scoped to the struct
// and does not touch anything else.
#pragma pack(push, 1)
struct CaviarCamera {
  VOX_Vect position;    // +0  (0xA5)
  VOX_Matrix rotation;  // +12 (0xB1)
  float scaling;        // +48 (0xD5)
};
#pragma pack(pop)

// SAME STORY ONE STRUCT LATER: the six-int group lives at 0xED inside
// `Caviar`, so the block that carries it must have alignment 1 too.
#pragma pack(push, 1)
struct CaviarChannelBounds {
  // 0xD9..0xEC, five engine limits init seeds: 0, 0xc77fff00, 0x477fff00, 0,
  // 0x477fff00 - the outer pair is the float -65535/+65535 clip range.
  float lead_[5];        // 0x00; at Caviar+0xD9
  int values_[6];    // 0x14; at Caviar+0xED, the six channel bounds init, set_buffer and
                         // render_scene all reset to {0,0,0xff,0xff,0x100,0x100}
  unsigned char tail_[3];      // 0x2C; at Caviar+0x105
};
#pragma pack(pop)

// ---------------------------------------------------------------------------
// THE CVR RECORD - the in-memory form one .cvr file loads to. Everything the
// add_object family reads comes out of one of these, and the offsets below are
// read off those bodies' own loads (0x006176E0..0x00618080) and confirmed by
// caviar_free_record (0x00638430), which releases exactly these arrays:
//
//   +0x20  step_count_   the rotation count every instance index is taken
//                        modulo - `a % record->step_count_`
//   +0x24  part_count_   the length of the three per-part arrays below
//   +0x28  slots_        an array of part_count_ dwords, each freed
//   +0x2C  steps_        an array of part_count_ 8-byte entries
//   +0x30  parts_        an array of part_count_ CvrPart, all three pointers
//                      of every entry freed
//   +0x34  shadows_      an array of part_count_ 12-byte entries, +4 and +8
//                      of each freed
//
// A part is three PARALLEL ARRAYS, one entry per rotation step: the colour
// bytes, the geometry vectors and the matrices. add_object indexes all three
// with the same step, 1 / 12 / 36 bytes at a time.
// ---------------------------------------------------------------------------
struct CvrPart {
  unsigned char *colours_;     // +0x00, one byte per step
  VOX_Vect *vectors_;    // +0x04, one 12-byte vector per step
  VOX_Matrix *matrices_; // +0x08, one 36-byte matrix per step
};

struct CvrStep {
  unsigned int lead_;      // +0x00
  CvrShape *shape_;    // +0x04, the shape the transform scales this part by
};

struct CaviarData;

// Renderer-owned destinations, not loaded CVR models. Caviar::init allocates
// 1/12/36 bytes per entry; Caviar::close releases all three. The renderer's
// destructor tails close without a second array-destructor traversal.
// No constructor: Caviar::Caviar (0x00616DA0) clears slots_ with a written
// loop over the three members (the image's induction pointer is biased to
// +4, the indexed form; an expanded vector constructor walks from +0).
struct VoxInstance {
  unsigned char *instance_colour_;
  // RECOVERY_MEMBER: v3 VoxInstance instance_vector_ VOX_Vect* 0x4 0x00616DE0
  VOX_Vect *instance_vector_;
  // RECOVERY_MEMBER: v3 VoxInstance instance_matrix_ VOX_Matrix* 0x8 0x00616DE0
  VOX_Matrix *instance_matrix_;
};

// 0x0076E890, defined in caviar.cpp. Declared here (not in a game.cpp static)
// so the 0x300-byte pointer table load_bases (0x00453A20) fills can name its
// end bound as this object instead of a second name for the same address -
// the duplicate-globals census counts that as two names for one address.
extern CaviarData g_VCTB_CAVIARDATA;
extern CaviarData VbpCaviarData;
extern CaviarData SsfVoxelPart;
extern CaviarData UnitSdpPart;
extern CaviarData CaviarObjectSas;
extern CaviarData UnitSCDVoxelModel;
extern CaviarData UnitScjVoxelObject;
extern CaviarData g_SAGS_CAVIARDATA;
extern CaviarData SftVoxelObject;
extern CaviarData UnitVhrCaviar1;
extern CaviarData ShtCvr;
extern CaviarData SrbVoxelObject;
extern CaviarData AsasShape;
extern CaviarData VoxReslaser;
extern CaviarData ResboltVoxelModel;
extern CaviarData UnitFUNLOADVox;
extern CaviarData ModelTecload;
extern CaviarData SpDisswaveModelData;
extern CaviarData SpMarinedModelData;
extern CaviarData UnitSPNANOOVoxelModel;
extern CaviarData UnitSpSoporificCaviar;
extern CaviarData AA01Cvr;
extern CaviarData VehAaRoverCaviar;
extern CaviarData AaWingCaviar[2];
extern CaviarData CaviarModelAcp[4];
extern CaviarData ObjectUnitAx;
extern CaviarData VehAAPart;
extern CaviarData CaviarModelAcolpod;
extern CaviarData VoxelShapeUnitAt;
extern CaviarData VTACaviarModel;
extern CaviarData AtpVoxelData;
extern CaviarData CvrDataSSFA;
extern CaviarData VoxelVehSfta;
extern CaviarData Vw00VoxelPart;
extern CaviarData ViptawlCaviarModel;
extern CaviarData ObjectDataViptasgn;
extern CaviarData ViptapsiObj;
extern CaviarData VehViptrVoxelObj[4];
extern CaviarData VehicleVIPTAModel[2];
extern CaviarData PtmodCaviarModel;
extern CaviarData VbCaviar;
extern CaviarData UnitVgmcShape;
extern CaviarData VoxelDataVgmcp;
extern CaviarData VlightsVoxelModel;
extern CaviarData VoxelModelVpt;
extern CaviarData AModel;
extern CaviarData CaviarApwall;
extern CaviarData ASGENVoxelPart;
extern CaviarData ApsidVoxelModel;
extern CaviarData VehVA01CvrModel;
extern CaviarData VehicleVRObject[4];
extern CaviarData PartVHR2;
extern CaviarData VehVrcModel[4];
extern CaviarData VoxelVi;
extern CaviarData VGMTCaviar;
extern CaviarData VgmtpVoxelShape;
extern CaviarData VwntuVoxelData;
extern CaviarData VtVoxelModel;
extern CaviarData CaviarDROP;
extern CaviarData DROPLETCaviar;
extern CaviarData VclVoxelPart;
extern CaviarData VoxVclt00;
extern CaviarData VHTVBPObject;
extern CaviarData VhtpMesh;
extern CaviarData UnitVhta0Voxel[2];
extern CaviarData UnitVhttpModelObj;
extern CaviarData Vhttpa0Caviar[3];
extern CaviarData VSPModelData;
extern CaviarData VSPA0Model[2];
extern CaviarData CvrVSPTF;
extern CaviarData VehVSPTBCaviarObj;
extern CaviarData VehVflVoxelObject;
extern CaviarData CaviarVehVGS;
extern CaviarData VGSPVoxel;
extern CaviarData VJTPCaviar;
extern CaviarData Vjt0Voxel[2];
extern CaviarData g_VCU_CAVIARDATA;
extern CaviarData ObjectDataUnitVCUP;
extern CaviarData VehicleVcua0VoxelShape[2];
extern CaviarData UnitVcuwVoxelPart;
extern CaviarData CaviarVCT;
extern CaviarData VctpCaviarModel;
extern CaviarData VCT0Mesh[2];
extern CaviarData VwnttModelData;
extern CaviarData VwnstCaviar;
extern CaviarData VWNAAMesh;
extern CaviarData VWCaviarModel[16];
extern CaviarData UnitVmModel;
extern CaviarData ObjectVm13;
extern CaviarData CaviarDataVPBR0[4];
extern CaviarData CvrNW;
extern CaviarData NICaviar;
extern CaviarData CaviarModelNlc;
struct VoxRenderRecord;
typedef VoxRenderRecord VOX_ScnRenderHnd;
struct VoxCameraBlock;

// ---------------------------------------------------------------------------
// THE RENDERER AS THE ENGINE SEES IT. The engine's own draw (0x00639E60) and
// camera transform (0x0063A6F0) are handed this block as their first argument,
// and both call sites pass `this + 0x18` (image 0x61743F
// `lea eax, [ebp + 0x18]`), so every offset below lands on a Caviar member and
// the struct is the engine's name for the renderer's own state rather than a
// second object.
// ---------------------------------------------------------------------------
struct VoxSceneState {
  unsigned char lead_[0x4];          // +0x00  Caviar::field_18_
  int instance_count_;     // +0x04  Caviar::field_1C_, the count render
                               //         stores before it draws
  unsigned int draw_flags_;        // +0x08  Caviar::field_20_
  // RECOVERY_MEMBER: v3 VoxSceneState instances_ VoxInstance* 0xC 0x0063A6F0
  VoxInstance *instances_;     // +0x0C  Caviar::field_24_, &slots_[0]
  CvrStep *instance_steps_;    // +0x10  Caviar::field_28_, &instance_steps_[0]
  VOX_Vect scene_offset_;      // +0x14  Caviar::field_2C_ .. field_34_
  VOX_Matrix scene_rotation_;  // +0x20  Caviar::rotation_ at 0x38
  float scale_;                // +0x44  Caviar::field_5C_, seeded 1.0f
};

// THE THIRD BLOCK THE ENGINE IS HANDED. The draw reads the part's clip bounds
// at +0x48 and +0x58/+0x5c of this one, which are Caviar's six channel-bound
// ints at 0xED - so this is the camera and the bounds that follow it, passed
// as `this + 0xA5`.
#pragma pack(push, 1)

#pragma pack(push, 1)
struct CaviarSceneContext {
  // Context-relative offsets start at Caviar+0x18, so context+0x00..0x8C
  // correspond to Caviar+0x18..0xA4. Projection role names below describe
  // observed equations, not asserted original spellings.
  VoxSceneState state_;       // context+0x00
  // RECOVERY_MEMBER: v2 CaviarSceneContext light_vector_ VOX_Vect 0x48 0x00616DE0
  VOX_Vect light_vector_;     // context+0x48
  // RECOVERY_MEMBER: v2 CaviarSceneContext shadow_vector_ VOX_Vect 0x54 0x006181D0
  VOX_Vect shadow_vector_;    // context+0x54
  // RECOVERY_MEMBER: v1 CaviarSceneContext shadow_origin_adjustment_ 0x60 0x006396A0
  float shadow_origin_adjustment_;  // context+0x60
  // RECOVERY_MEMBER: v1 CaviarSceneContext projection_offset_x_ 0x64 0x006396A0
  float projection_offset_x_;       // context+0x64
  // RECOVERY_MEMBER: v1 CaviarSceneContext projection_offset_y_ 0x68 0x006396A0
  float projection_offset_y_;       // context+0x68
  // RECOVERY_MEMBER: v1 CaviarSceneContext projection_offset_z_ 0x6C 0x006396A0
  float projection_offset_z_;       // context+0x6C
  // RECOVERY_MEMBER: v1 CaviarSceneContext screen_offset_x_ 0x70 0x006396A0
  float screen_offset_x_;           // context+0x70
  // RECOVERY_MEMBER: v1 CaviarSceneContext screen_offset_y_ 0x74 0x006396A0
  float screen_offset_y_;           // context+0x74
  // RECOVERY_MEMBER: v1 CaviarSceneContext projection_scale_ 0x78 0x006396A0
  float projection_scale_;          // context+0x78
  // RECOVERY_MEMBER: v1 CaviarSceneContext shadow_screen_offset_x_ 0x7C 0x006396A0
  float shadow_screen_offset_x_;    // context+0x7C
  // RECOVERY_MEMBER: v1 CaviarSceneContext shadow_screen_offset_y_ 0x80 0x006396A0
  float shadow_screen_offset_y_;    // context+0x80
  // RECOVERY_MEMBER: v1 CaviarSceneContext shadow_scale_x_ 0x84 0x006396A0
  float shadow_scale_x_;           // context+0x84
  // RECOVERY_MEMBER: v1 CaviarSceneContext shadow_scale_y_ 0x88 0x006396A0
  float shadow_scale_y_;           // context+0x88
  // RECOVERY_MEMBER: v1 CaviarSceneContext shadow_enabled_ 0x8C 0x006396A0
  // Also controls preservation of the scene rectangle in VOX_RenderScene.
  unsigned char shadow_enabled_;         // context+0x8C
};
#pragma pack(pop)

struct VoxCameraBlock {
  CaviarCamera camera_;         // +0x00, Caviar::camera_ at 0xA5
  CaviarChannelBounds bounds_;  // +0x34, Caviar::field_D9_ at 0xD9
};
#pragma pack(pop)

extern "C" int vox_octant_mask_;
extern const float CaviarProjectionDirectionScale;
extern const float CaviarProjectionRoundThreshold;
extern const float CaviarProjectionRoundBelow;
extern const float CaviarProjectionRoundAbove;
extern const float CaviarProjectionAngleLimit;
extern const float CaviarProjectionAngleWrap;
extern const float CaviarProjectionPolarScale;
extern const float CaviarProjectionAzimuthScale;
extern const float CaviarBoundsRadiusScale;

bool __cdecl VOX_ObjectOutView(const VOX_Vect *position, float extent,
                             const VoxCameraBlock *view);
void __cdecl set_dir(const VoxRenderRecord *render_record);
void __cdecl set_dir_shadow(const VOX_Matrix *source);
void __cdecl fill_delta_tab_ex();

struct CvrRecord {
  unsigned int flags_;       // +0x00, bit 0 distinguishes explicit step sizes
  unsigned int state_;       // +0x04, set to 3 after the file is consumed
  float version_;       // +0x08, selects the old palette format below 7
  char *description_;   // +0x0C
  char *palette_name_;  // +0x10
  // RECOVERY_MEMBER: v1 CvrRecord palette_ 0x14 0x00638720
  unsigned char *palette_;    // +0x14, instance palette data begins 0x302 bytes in
  unsigned char *field_18_;   // +0x18, payload of palette chunk 0x01030000
  char *parts_name_;    // +0x1C
  // BOTH SIGNED, and the division proves it: every add_object takes the step
  // modulo +0x20 with `idiv` (`cdq` before it), and tests +0x24 with
  // `test esi, esi / jle`. Unsigned members would give `div` and `jbe`.
  int step_count_;   // +0x20
  int part_count_;   // +0x24
  char **slot_table_;    // +0x28, per-part names
  // RECOVERY_MEMBER: v3 CvrRecord steps_ CvrStep* 0x2C 0x00638AD0
  CvrStep *steps_;       // +0x2C
  // RECOVERY_MEMBER: v3 CvrRecord parts_ CvrPart* 0x30 0x006388C0
  CvrPart *parts_;       // +0x30
  // RECOVERY_MEMBER: v3 CvrRecord shadows_ CvrShadow* 0x34 0x00638F30
  struct CvrShadow *shadows_; // +0x34
  unsigned int field_38_;    // +0x38, zeroed by the loader; role unresolved
  unsigned int field_3C_;    // +0x3C, zeroed by the loader; role unresolved
  // RECOVERY_MEMBER: v1 CvrRecord user_length_ 0x40 0x006381F0
  int user_length_;  // +0x40, callback's current chunk length minus 8
};

struct CvrShadow {
  unsigned int field_0_;    // +0x00, payload of chunk 0x04040401
  unsigned char *field_4_;    // +0x04
  unsigned char *field_8_;    // +0x08
};

struct CvrChunkHeader {
  int tag;
  int length;
};

struct CaviarData {
 public:
  // Loaded models have their own lifetime: original array initialization
  // supplies 0x616BC0 and destructor 0x456100 to the EH iterator.
  CaviarData();
  ~CaviarData() { close(); }
  void close();
  // 0x00616BD0. Loads a .cvr file into this slot: releases whatever record
  // it still holds, opens the file, hands the descriptor to the loader and
  // closes it again once the record is built.
  int init(char *name);
  // Loaded palette conversion and optional chunk release; names are descriptive.
  int apply_palette(Palette *destination, int unused);
  void release_palette_chunk();
  const CvrRecord *record() const { return record_; }

 private:
  unsigned int field_0_;         // +0x0, zeroed; role unresolved
  // RECOVERY_MEMBER: v1 CaviarData fileDescriptor_ 0x4 0x00616BD0
  int fileDescriptor_;       // +0x4, CRT _open result, including -1
 public:
  // Public data: colortables_init_faction (0x00423422) and colortables_init
  // (0x00423F8F, 0x00424153) read the loaded record's palette through the
  // member itself, not the inline record(). In the image that load is an
  // expression temporary (it takes the round-robin slot before palette_);
  // through record() it is an inlined-callee local the global allocator
  // serves, one temporary short.
  // RECOVERY_MEMBER: v3 CaviarData record_ CvrRecord* 0x8 0x00616C60
  CvrRecord *record_;        // +0x8, released by close and the destructor

 private:
  // add_object reads loaded definitions into separate VoxInstance storage.
  friend class Caviar;
};

class SelectPartWin;

class Caviar {
 public:
  friend class SelectPartWin;
  friend class DesignWin;
  friend class StatusWin;
  // Vehicle assembly starts a new instance list without releasing any of
  // the renderer's allocated slots or loaded model definitions.
  void reset_objects() { instance_count_ = 0; }
  void close();   // 0x00617020
  void get_scene_offset(float *out1, float *out2, float *out3);
  Caviar();
  // 0x00616DE0. Builds the 200-instance table and seeds the scene state: the
  // three allocations per instance, the rotation, the clipping defaults and
  // the channel bounds, then switches the renderer on.
  int init();
  // Original 0x4210F0 tails close; instance entries have no additional
  // destructor work. Loaded CaviarData models have a separate destructor.
  ~Caviar() { close(); }
  void set_camera_direct(const VOX_Vect *camera, const VOX_Matrix *matrix);
  void set_scaling(float scaling);
  float get_scaling();

  // 0x00618520 and 0x00618560 - the image's UNK13 and UNK14, named from what
  // both bodies do: they read the created render record's clip bounds, one to
  // fill the engine's clip rectangle and return its address, the other to
  // copy the same four values into a caller's array. The catalogue spells
  // the first `X` (void) but the body returns the rectangle's address in eax,
  // so the declaration says so.
  unsigned int *clip_rect();
  void fill_clip_rect(unsigned int *destination);
  // 0x00618430. Copies 0x100 bytes of shadow table into the created record.
  int set_shadow_table(unsigned char *table);
  // 0x006183D0. Rejects a draw with no Buffer and resets the six-int group.
  int set_buffer(Buffer *buffer);
  // The image's UNK2: it stores a borrowed colour-table source in the scene
  // record, raises field_4_'s bit 4 - the bit object_start tests to decide
  // where the next draw reads its colour table from - calls render, and drops
  // the bit again. centre_x/centre_y are the centre of the box
  // render builds 0x100 deep around, and render_flags is render's own mask.
  int render_with_colour_table(Buffer *buffer, int centre_x, int centre_y,
                               const void *colour_table, int render_flags);
  // 0x00617230. The renderer's own draw. Not homed yet - pending_bodies.cpp
  // forwards it - and the declaration is what keeps the wrapper's call a
  // plain `call rel32` like the image. centre_x/centre_y are the centre of
  // the 0x100-deep box it builds (its own body subtracts 0x80 from each) and
  // flags is its bit mask.
  int render(Buffer *buffer, int centre_x, int centre_y, int flags);
  // 0x00617920..0x00618080. The eight add_object overloads append the parts of
  // one .cvr definition to the renderer's instance table: each part's three
  // arrays are indexed with the caller's step, the geometry is accumulated
  // into the instance's own vector and matrix, and the instance's palette and step
  // entry are copied out of the record. Every one returns 0, 1 when the table
  // is full (200), 7 when a definition carries no record, or 0x10 on a null
  // argument.
  int add_object(CaviarData *definition, VOX_Vect *offset, int step);
  int add_object(CaviarData *definition, CaviarData *geometry,
                 VOX_Vect *offset, int step);
  int add_object(CaviarData *definition, unsigned char *object,
                 CaviarData *geometry, VOX_Vect *offset, int step);
  int add_object(CaviarData *definition, unsigned char *object, VOX_Vect *offset,
                 int step);
  int add_object(CaviarData *definition, CaviarData *geometry, int step);
  int add_object(CaviarData *definition, unsigned char *object,
                 CaviarData *geometry, int step);
  int add_object(CaviarData *definition, int step);
  int add_object(CaviarData *definition, unsigned char *object, int step);
  int stub3(int a, int b, int c);
  // 0x00617620. Renders with the engine's monochrome table: fills the shared
  // 0x1800-byte colour source with one byte repeated, raises field_4_'s bit 3
  // - the "read the colour from the shared source" bit - draws, and drops it.
  // colour is truncated to a byte, the same table index render's own output
  // goes through.
  // 0x00617080, the catalogue's UNK1 and the renderer's own top-level draw:
  // reset the channel bounds, hand the record and the camera to the engine,
  // union the clip rectangle the draw produced into the viewport, clear.
  int render_scene(Buffer *buffer, int flags);
  // 0x00618470. Clears the two scene surfaces and, when the argument is zero,
  // the viewport's slice of the shared colour table.
  void clear_buffers(int fill);
  // 0x006171A0. Renders and blits the result into surface A as a multi-table
  // destination; the table rows are the blit's source remap table.
  int render_multi_table_dest(Buffer *buffer, int centre_x, int centre_y,
                              int fill, ColorTable *bits, int flags);
  int render_mono(Buffer *buffer, int centre_x, int centre_y, int colour,
                  int flags);
  int stub4(int, int, int, int);
  void stub5(int, int);
  void stub6(int, int);
  void stub7(int, int);
  void stub9(int, int, int);
  void stub12(int, int, int);
  void set_background(int menu_id);
  void set_scene_offset(float offset_x, float offset_y, float offset_z);
  void set_scene_rotation(float x, float y, float z);
  // ProdPicker::exec writes this existing one-byte state immediately after
  // initialization; keep the byte private while exposing that observed store.
  void set_shadow_enabled(int value) { scene_context_.shadow_enabled_ = static_cast<unsigned char>(value); }
  VOX_Vect &light_vector() { return scene_context_.light_vector_; }
  VOX_Vect &shadow_vector() { return scene_context_.shadow_vector_; }
  // 0x00618DA0. The engine's per-object callback: fills the handle's colour
  // table with 0x1800 bytes chosen by field_4_'s bits - the shared monochrome
  // source when bit 3 is on, the caller's table when bit 4 is on, otherwise
  // the instance table's entry for the callback's instance index.
  // The renderer installs this static __cdecl function in the engine's
  // six-argument callback slot. It has no implicit Caviar receiver; the body
  // obtains the active renderer from CaviarScene.
  static void __cdecl object_start(VOX_ScnRenderHnd *handle, long instance,
                                   VOX_Vect *position, VOX_Matrix *orientation,
                                   int *bounds, VOX_Vect *direction);
  // 0x006181D0. The shadow direction as two angles: the three floats it
  // writes are the rotation's second column.
  void set_shadow_vector(float elevation, float azimuth);

  // `static`, because the image's own names for these end in `QAA` - a public
  // member declared `__cdecl`, which takes no receiver in ecx and puts every
  // argument on the stack. WinMain's `call 0x6185a0` sets up no ecx at all, so
  // the only spelling a call site can use is `Caviar::init_class()`, and that
  // is `C2352: illegal call of non-static member function` unless it is
  // declared this way. Same rule tools/emit_translation_unit.py applies to
  // every other `*::init_class`, and the same one palette.h already follows
  // for `set_active_window`.
  static int init_class();
  static void close_class();
  // The six file-IO shims handed to the voxel engine (0x00618E10..
  // 0x00618E90). STATIC, each `__cdecl`, none touches a receiver: the
  // bodies read their parameters straight off [esp+4].. with no this -
  // measured on the image; the catalogue's QAA spellings on vx_seek and
  // vx_tell would shift every read +4 and the bytes do not have that.
  // Forward the six typed engine callbacks to the allocator and CRT.
  static void *vx_malloc(unsigned long size);
  static void vx_free(void *block);
  static int vx_read(int fd, char *buffer, long count);
  static int vx_write(int fd, void *buffer, long count);
  static long vx_seek(int fd, long offset, int origin);
  static long vx_tell(int fd);

 private:
  float scene_scale_;
  // Fields are carved out of the opaque span rather than appended, keeping
  // the total at the pinned 0x14D0.
  unsigned int state_flags_;  // 0x4
  unsigned char field_8_[0xC];  // 0x8
  // 0x14. The Buffer set_buffer stores and render draws into - named from
  // the setter that writes it (0x006183F0 `mov dword ptr [ecx + 0x14], eax`
  // with the Buffer * in eax).
  Buffer *buffer_;
  // The engine's first two arguments both receive this+0x18, and source
  // callers now pass the actual composed owner rather than downcasting its
  // VoxSceneState prefix. The state prefix and its Caviar tail share one
  // lifetime through +0xA4; camera_view_ remains at the pinned +0xA5.
  // RECOVERY_MEMBER: v2 Caviar scene_context_ CaviarSceneContext 0x18 0x006396A0
  CaviarSceneContext scene_context_;  // 0x18..0xA4

  // NAMED THROUGH A PACKED STRUCT, because 0xA5 is not 4-aligned. The
  // arithmetic is exact: `set_camera_direct` memcpys a `VOX_Vect` to 0xA5 and
  // a `VOX_Matrix` to 0xB1, 0xA5 + 12 is 0xB1, and 0xB1 + 36 is 0xD5, which is
  // where `get_scaling` reads its float - the image does it in one
  // `fld dword ptr [ecx + 0xd5]`.
  //
  // Declaring those three as ordinary members makes VC6 pad to their natural
  // 4-byte alignment and `sizeof(Caviar)` stops being 0x14D0. `#pragma pack(1)`
  // on the group alone gives it alignment 1, so it sits at 0xA5 with no
  // padding and the class size is unchanged.
  // 0xA5, 0x63 bytes: the camera and the channel bounds that follow it, which
  // is what the engine's draw is handed as its third argument (the call sites
  // push `this + 0xA5`). CaviarCamera is the first member, so every
  // `camera_view_.camera_` spelling below lands on the offsets set_camera_direct
  // measured.
  VoxCameraBlock camera_view_;
  int background_id_;
  // THE STEP TABLE. Two dwords per drawn instance, copied out of the record's
  // +0x2C entry the instance was built from; 0x10C + 200*8 is 0x74C, so it is
  // exactly 200 long and 0x13CC is the count in use.
  CvrStep instance_steps_[200];  // 0x10C
  // Original construction clears three pointers per entry; close frees
  // those allocations directly, never passing them to model-record cleanup.
  // RECOVERY_MEMBER: v4 Caviar slots_ VoxInstance[200] 0x74C 0x960 0x00616DA0
  VoxInstance slots_[200];      // 0x74C
  // Per-instance colour sources: add_object selects the record's palette
  // after its 0x302-byte header, or the supplied byte buffer. object_start
  // copies 0x1800 bytes from the selected pointer, not from a numeric ID.
  // RECOVERY_MEMBER: v1 Caviar instance_palettes_ 0x10AC 0x00617920
  unsigned char *instance_palettes_[200]; // 0x10AC; 200 Win32 pointers end at 0x13CC
  // RECOVERY_MEMBER: v1 Caviar field_13CC_ 0x13CC 0x004C1D20
  unsigned int instance_count_;  // 0x13CC
  // The last observed field access ends at 0x13D0. All six containing
  // windows leave another 0x100 bytes before their next field. The global
  // renderer has the same 0x14D0 extent on Windows and Mac. Type unknown.
  unsigned char field_13D0_[0x100];
};

// The loader and its matching release walk own the CVR record allocations.
CvrRecord *__cdecl vox_load_record(int fd);
void __cdecl caviar_free_record(CvrRecord *record);

// ---------------------------------------------------------------------------
// The voxel (CAVIAR) engine seam init_class reaches. None of the three is
// recovered yet; each is a pending_bodies forwarder, for the same reason as
// `caviar_free_record` above. Both 0x0063AF60 and 0x006393C0 are __cdecl -
// the image cleans their arguments with one `add esp, 0x20` that covers the
// pair of calls - and 0x006392E0's answer is tested with `test al, al`.
// ---------------------------------------------------------------------------

// 0x006392E0. Hands the six vx_* file-IO callbacks (the table init_class
// builds, 0x00618E10..0x00618E90) to the voxel engine and reports whether it
// initialised; a false answer skips the CAVIAR_INVALIDCPU popup. char, not
// int: the image's call site tests the answer with `test al, al` - a byte
// -sized value (init_class: image instruction 25).
char __cdecl vox_init_callbacks(const VoxIoCallbacks *callbacks, int flag);

// 0x0063AF60. Fills the scene colour table with `count` entries of `value`
// (0xffff through 0x10000 entries here).
extern "C" void __cdecl vox_fill_colour_table(void *table, unsigned long value,
                                              unsigned long count);

VoxRenderRecord *__cdecl VOX_NewScnRenderHnd(
    int setup_id, void *setup_data, void *shadow_data,
    CaviarSceneSetupDescriptorCandidate *setup_block, int size_code);

// 0x0063A6F0, the engine's camera transform - homed in caviar.cpp. Takes the
// renderer's own state block (Caviar::scene_state_, which is what the image's
// call site passes as `this + 0x18`), the step index, and the two vectors the
// union of everything drawn is accumulated into.
void __cdecl VOX_GetSceneBoundBox(VoxSceneState *state, int step,
                                  VOX_Vect *position, VOX_Vect *extent);

extern Caviar VehCaviarModel;

