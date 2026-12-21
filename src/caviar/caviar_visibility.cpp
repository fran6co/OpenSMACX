/*
 * OpenSMACX - an open source clone of Sid Meier's Alpha Centauri.
 * Copyright (C) 2013-2021 Brendan Casey
 *
 * OpenSMACX is free software: you can redistribute it and / or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, either version 3 of the License, or
 * (at your option) any later version.
 */
#include "stdafx.h"
#include "caviar.h"
#include "vox_engine.h"
#include "caviar_projection_state.h"
#include "vector.h"
#include <math.h>
#include <cmath>
// This library keeps its intrinsics (built /O2 on its own; the image has
// inline block copies, fsqrt/fsin/fcos here): undo stdafx.h's game-wide list.
#pragma intrinsic(memcpy, memset, sqrt, atan, atan2, pow, fabs, labs, exp, log, log10, tan, acos, asin, cosh, sinh, tanh, fmod)
#include <float.h>

// 0x006282E0. Three arguments, a byte answer - the draw tests `al` and skips
// the part when it is non-zero.
OPENSMACX_NOINLINE
// Historical seed proposal; current ABI/field interpretation is stated below.
// PROPOSAL: signature -> extern "C" bool __cdecl sub_6282e0(float *a1,
// float a2, int a3). Evidence: `ret` with no epilogue clears only `al`
// on every branch (`mov al,1`/`xor al,al`), never `eax` - the callee-pop
// convention for a `bool` return under this compiler, not `int` (which
// would clear all of eax). Stack reads at [esp+4]/[esp+8]/[esp+0xc] with
// no prior push are three plain __cdecl arguments (float*, float, int),
// matching the Ghidra hint's arity.
// symbol    ?vox_part_behind@@YA_NPBUVOX_Vect@@MPBUVoxCameraBlock@@@Z
// ORIGINAL: 0x006282E0 sub_6282e0 0x006282E0-0x00628377 BYTE_EXACT
// symbol    ?VOX_ObjectOutView@@YA_NPBUVOX_Vect@@MPBUVoxCameraBlock@@@Z
bool __cdecl VOX_ObjectOutView(const VOX_Vect *position, float extent,
                             const VoxCameraBlock *view) {
    if (position->values[2] < view->bounds_.lead_[3]) return true;
    if (position->values[2] > view->bounds_.lead_[4]) return true;
    float delta = extent * CaviarSceneProjectionScratch.projected_scale_;
    delta *= CaviarBoundsRadiusScale;
    if (position->values[0] < -delta) return true;
    if (position->values[0] >
        static_cast<float>(view->bounds_.values_[4]) + delta) return true;
    if (position->values[1] < -delta) return true;
    if (position->values[1] >
        static_cast<float>(view->bounds_.values_[5]) + delta) return true;
    return false;
}

// RECOVERY_OBJECT: v1 0x00670C18 ?CaviarBoundsRadiusScale@@3MB
const float CaviarBoundsRadiusScale = 128.0f;        // 0x00670C18
