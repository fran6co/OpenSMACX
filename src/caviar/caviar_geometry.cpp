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

// The rotation helper uses x87 trig intrinsics. The scene and lighting
// routines call the runtime instead.
#pragma intrinsic(sin, cos)
// ORIGINAL: 0x00627D00 ?caviar_apply_rotation@@YAXPBMPAUVOX_Matrix@@@Z 0x00627D00-0x00627E19 BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned original body, complete seed extent, and fresh VC6 symbol observation; recovery/tests/test_caviar_geometry.py checks original expression trees and bounded host behavior.", "Inverse snapshots cofactor inputs before stores and has no singular guard; cross preserves sequential overlapping writes; rotation uses scoped x87 intrinsics and reads all angles before stores. Numerical spill precision is not established by these structural bindings."], "reason": "Source-owned voxel geometry with typed matrix rows and original arithmetic/store ordering."}
// The image stores the nine entries through one walking pointer (`lea
// eax,[edx+4]` then `add eax,4` steps, 0x00627D0F..), so the body writes
// `*out++`. Declaration order and products are the SMAC 1.5.2 Mac twin's
// (VOX_GetMatrixFromRot): the six values in angle order (cx, sx, cy, sy, cz,
// sz; the image's `fst` order too) and plain left-to-right triple products,
// no named shared product. VC5 re-associates them by symbol key and forms
// the two shared products itself (sz*sy, cz*sy). Byte-exact under the VC5 SP3
// back end; under VC5 RTM the first scheduling pass reaches x87 depth 8
// and no value stays on the FPU stack. Spelling the walk's start
// `matrix->values[0]` (or `&matrix->values[0][0]`) flips VOX_MatVect and
// VOX_VectAdd to MNEMONIC_ONLY; the cast keeps them exact.
void __cdecl caviar_apply_rotation(const float *angles, VOX_Matrix *matrix) {
    float cx = (float)cos(angles[0]);
    float sx = (float)sin(angles[0]);
    float cy = (float)cos(angles[1]);
    float sy = (float)sin(angles[1]);
    float cz = (float)cos(angles[2]);
    float sz = (float)sin(angles[2]);
    float *out = (float *)matrix;

    *out++ = cx * cy;
    *out++ = cx * sy * sz - sx * cz;
    *out++ = cx * sy * cz + sx * sz;
    *out++ = sx * cy;
    *out++ = sx * sy * sz + cx * cz;
    *out++ = sx * sy * cz - cx * sz;
    *out++ = -sy;
    *out++ = cy * sz;
    *out++ = cy * cz;
}
#pragma function(sin, cos)
