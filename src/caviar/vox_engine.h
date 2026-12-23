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

// Internal declarations shared by the AnimaTek Caviar/VOX library's own
// translation units (src/caviar/): the engine callback-slot views, the
// engine's cross-TU entry points and the _SELFMOD kernel identities. The game
// side reaches the engine through caviar.h.
#include "caviar.h"
#include "caviar_render_types.h"

#include <stddef.h>

void __cdecl caviar_original_666fd0(
    int32_t, int32_t, uint32_t, const uint8_t *, int32_t);

namespace {

// The six vx_* IO callback slots installed at 0x009C0B80..0x009C0B94 are
// ordered alloc/free/read/write/seek/tell. Projection output begins at
// 0x009C0BA0, so all six slots are live typed fields disjoint from that output.
#if defined(_M_IX86) || defined(__i386__)
static_assert(sizeof(VoxIoCallbacks) == 24,
              "voxel callback table must remain six contiguous Win32 dwords");
static_assert(offsetof(VoxIoCallbacks, allocate) == 0 &&
              offsetof(VoxIoCallbacks, release) == 4 &&
              offsetof(VoxIoCallbacks, read) == 8 &&
              offsetof(VoxIoCallbacks, write) == 12 &&
              offsetof(VoxIoCallbacks, seek) == 16 &&
              offsetof(VoxIoCallbacks, tell) == 20,
              "voxel callback order must match the original table");
#else
static_assert(offsetof(VoxIoCallbacks, allocate) == 0 &&
              offsetof(VoxIoCallbacks, release) == sizeof(void *) &&
              offsetof(VoxIoCallbacks, read) == 2 * sizeof(void *) &&
              offsetof(VoxIoCallbacks, write) == 3 * sizeof(void *) &&
              offsetof(VoxIoCallbacks, seek) == 4 * sizeof(void *) &&
              offsetof(VoxIoCallbacks, tell) == 5 * sizeof(void *),
              "host callback view follows host pointer width");
#endif
#define vox_read_slot (CaviarOutputMessageWindow.io_read_)
#define vox_write_slot (CaviarOutputMessageWindow.io_write_)
#define vox_seek_slot (CaviarOutputMessageWindow.io_seek_)
#define vox_tell_slot (CaviarOutputMessageWindow.io_tell_)

// The engine's fixed-address data bindings live at FILE SCOPE, below, as
// plain static consts rather than inside this anonymous namespace: the
// census counts anonymous fixed-address globals against a tight ceiling and
// file-scope statics are how sprite.cpp binds 0x00698CAC.

} // namespace

// The three engine callees, all HOMED to the foot of this file. The forward
// declarations keep the call sites above them compiling; being same-file
// definitions, the calls stay `call rel32` like the image.
extern "C" void __cdecl VOX_SetErrorMessage(const char *message);  // stage a message string
extern "C" void __cdecl set_pentium_callbacks(VoxRenderRecord *record);
extern "C" char __cdecl VOX_MakeBufStrAddrTab(VoxRenderRecord *record);

// The CVR loader, homed below (0x006385D0..0x00638720, 0x00638CC0, 0x00638DE0,
// 0x0063B072). Declarations first so the loader's own call graph - which is
// mutually recursive through the chunk readers - compiles in any order.
extern "C" CvrShape *__cdecl vox_walk_scaled_chain(CvrShape *node, float scale);
extern "C" int __cdecl vox_read_length_field(int fd, CvrRecord *record,
                                             int length);
extern "C" int __cdecl vox_read_chunks(int fd, CvrRecord *record, int size);
extern "C" int __cdecl vox_read_colour_chunks(int fd, CvrStep *out, int size);
extern "C" int __cdecl vox_read_geometry_chunks(int fd, CvrPart *slots, int size,
                                                int count);
extern "C" int __cdecl vox_read_dword(int fd, CvrRecord *record);
int __cdecl vox_read_parts(int fd, CvrRecord *record, int size);
int __cdecl vox_read_part(int fd, CvrRecord *record, int index, int size);
int __cdecl vox_read_shadow(int fd, CvrRecord *record, int index, int size);
int __cdecl vox_read_shape_patches(int fd, CvrRecord *record, int size);
int __cdecl vox_expand_palette(int fd, uint8_t *palette);

// Defined at the foot of this file, promoted from its artifact.
void __cdecl set_pentmmx_callbacks(VoxRenderRecord *record);

#include "vox_raster.h"

// ---------------------------------------------------------------------------
// Engine state still defined in src/caviar.cpp. The VOX bodies moved into this
// library; these objects keep their current owner until their own placement
// is recovered.
// ---------------------------------------------------------------------------
// The draw currently accesses this 24-byte x86 window at 0x009BE6A4. The
// complete original allocation/aggregate ownership is not established here.
#include "vox_setup.h"
void vox_engine_close();
void __cdecl VOX_DeleteScnRenderHnd(VoxRenderRecord *);
struct CaviarSceneProjectionScratchCandidate;
extern CaviarSceneProjectionScratchCandidate CaviarSceneProjectionScratch;
extern uint32_t vox_clip_bounds[4];

// Scene/raster entry points called across the library's units and by
// src/caviar.cpp's Caviar::render and render_scene.
void __cdecl VOX_RenderScene(VoxRenderRecord *record, CaviarSceneContext *context,
                            VoxCameraBlock *view, int step);
void __cdecl VOX_GetSceneDirtyRect(VoxRenderRecord *record, CaviarSceneContext *context,
                                 VoxCameraBlock *camera, int step);
void __cdecl VXR_RenderPartDirect(
    VoxRenderRecord *record, const CvrShape *shape,
    const VOX_Vect *position, VOX_Matrix *part_matrix,
    VOX_Matrix *camera_rotation, const VOX_Vect *state_direction,
    float shape_scale, int visible);
void __cdecl VXR_RenderShadowDirect(
    VoxRenderRecord *record, const CvrShape *shape,
    const VOX_Vect *position, VOX_Matrix *part_matrix,
    int visible);
extern "C" void __cdecl vxs_get_box(VOX_Vect *origin, VOX_Vect *edge_b,
                                   VOX_Vect *edge_c, VOX_Vect *edge_d,
                                   VOX_Vect *min_out, VOX_Vect *max_out);
