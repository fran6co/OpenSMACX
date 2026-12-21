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

// 0x00627E20. A 3x3 times a 3x3, 303 bytes - nine dot products over the same
// rows the vector multiply walks.
// ORIGINAL: 0x00627E20 ?vox_matrix_matrix_mul@@YAXPAY02$$CBM0PAY02M@Z 0x00627E20-0x00627F4F BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Original 0x00627E20-0x00627F4F computes nine dot products and stores row-major components one at a time; the x87 stack empties at each store and later products reload input memory. Complete extent agrees with src/unrecovered/00627e20.cpp.", "Existing scene and camera callers own VOX_Matrix records with float values[3][3]. Both input and output matrix parameters therefore point to rows; callers pass values rather than escaping the first three-element row."], "reason": "Multiply two row-major VOX matrices with their genuine three-float row bounds; retain per-cell original expression grouping and row-major sequential output stores, including input/output overlap behavior."}
// symbol    ?VOX_MatMult@@YAXPAY02$$CBM0PAY02M@Z
void __cdecl VOX_MatMult(const float (*left)[3], const float (*right)[3],
                                  float (*out)[3]) {
    // The plain row-by-column formula, as the SMAC 1.5.2 Mac VOX_MatMult
    // evaluates it (l0*r0 + l1*r1 + l2*r2 per cell); VC5 picks the x87
    // operand order itself. Row-major sequential stores: out may alias an
    // input, so no row or matrix is precomputed.
    out[0][0] = left[0][0] * right[0][0] + left[0][1] * right[1][0] + left[0][2] * right[2][0];
    out[0][1] = left[0][0] * right[0][1] + left[0][1] * right[1][1] + left[0][2] * right[2][1];
    out[0][2] = left[0][0] * right[0][2] + left[0][1] * right[1][2] + left[0][2] * right[2][2];
    out[1][0] = left[1][0] * right[0][0] + left[1][1] * right[1][0] + left[1][2] * right[2][0];
    out[1][1] = left[1][0] * right[0][1] + left[1][1] * right[1][1] + left[1][2] * right[2][1];
    out[1][2] = left[1][0] * right[0][2] + left[1][1] * right[1][2] + left[1][2] * right[2][2];
    out[2][0] = left[2][0] * right[0][0] + left[2][1] * right[1][0] + left[2][2] * right[2][0];
    out[2][1] = left[2][0] * right[0][1] + left[2][1] * right[1][1] + left[2][2] * right[2][1];
    out[2][2] = left[2][0] * right[0][2] + left[2][1] * right[1][2] + left[2][2] * right[2][2];
}
// The SMAC 1.5.2 Mac twin's shape (VOX_MatInvert): all nine cofactors, then
// the reciprocal of the determinant, then row-major outputs with negated
// cofactors (byte-exact under the VC5 SP3 back end). The image reserves the
// nine cofactor slots (sub esp,0x24), stores the reciprocal in the dead
// `matrix` home and keeps cof[0][1] and cof[0][2] on the x87 stack.
// All cofactors are formed before any destination write. This preserves the
// inverse's in-place/overlapping behavior, unlike the sequential multiply.
// A zero determinant is not special-cased in the original arithmetic.
// ORIGINAL: 0x00627F50 ?vox_matrix_inverse@@YAXPAY02$$CBMPAY02M@Z 0x00627F50-0x006280DF BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned original body, complete seed extent, and fresh VC6 symbol observation; recovery/tests/test_caviar_geometry.py checks original expression trees and bounded host behavior.", "Inverse snapshots cofactor inputs before stores and has no singular guard; cross preserves sequential overlapping writes; rotation uses scoped x87 intrinsics and reads all angles before stores. Numerical spill precision is not established by these structural bindings."], "reason": "Source-owned voxel geometry with typed matrix rows and original arithmetic/store ordering."}
void __cdecl vox_matrix_inverse(const float (*matrix)[3], float (*out)[3]) {
    float cof[3][3];
    float reciprocal;
    cof[0][0] = matrix[1][1] * matrix[2][2] - matrix[1][2] * matrix[2][1];
    cof[0][1] = matrix[1][0] * matrix[2][2] - matrix[1][2] * matrix[2][0];
    cof[0][2] = matrix[1][0] * matrix[2][1] - matrix[1][1] * matrix[2][0];
    cof[1][0] = matrix[0][1] * matrix[2][2] - matrix[0][2] * matrix[2][1];
    cof[1][1] = matrix[0][0] * matrix[2][2] - matrix[0][2] * matrix[2][0];
    cof[1][2] = matrix[0][0] * matrix[2][1] - matrix[0][1] * matrix[2][0];
    cof[2][0] = matrix[0][1] * matrix[1][2] - matrix[0][2] * matrix[1][1];
    cof[2][1] = matrix[0][0] * matrix[1][2] - matrix[0][2] * matrix[1][0];
    cof[2][2] = matrix[0][0] * matrix[1][1] - matrix[0][1] * matrix[1][0];
    reciprocal = 1.0f / (matrix[0][0] * cof[0][0] - matrix[0][1] * cof[0][1] + matrix[0][2] * cof[0][2]);
    // Every input read is above the stores, so an aliased out sees the same
    // values.
    out[0][0] = cof[0][0] * reciprocal;
    out[0][1] = -cof[1][0] * reciprocal;
    out[0][2] = cof[2][0] * reciprocal;
    out[1][0] = -cof[0][1] * reciprocal;
    out[1][1] = cof[1][1] * reciprocal;
    out[1][2] = -cof[2][1] * reciprocal;
    out[2][0] = cof[0][2] * reciprocal;
    out[2][1] = -cof[1][2] * reciprocal;
    out[2][2] = cof[2][2] * reciprocal;
}


// 0x006280E0. A 3x3 times a vector: three rows of three multiplies and a
// store, 107 bytes, no calls of its own.
// ORIGINAL: 0x006280E0 ?vox_matrix_vector_mul@@YAXPAY02$$CBMPBMPAM@Z 0x006280E0-0x0062814B BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Original 0x006280E0-0x0062814B loads three matrix rows, computes each dot product with its distinct x87 grouping, and stores output components at0x00628108,0x00628127,0x00628147 before reading the next row. Complete extent agrees with src/unrecovered/006280e0.cpp.", "Existing vox_draw_scene and vox_transform_camera call sites supply VOX_Matrix::values, a float[3][3], not a nine-element inner row. Pointer-to-row parameters preserve that C++ object boundary without changing pointer ABI."], "reason": "Multiply a VOX matrix by a three-float vector using actual row ownership, original dot-product grouping and sequential stores. Reload inputs between results to preserve observed overlap behavior."}
// symbol    ?VOX_MatVect@@YAXPAY02$$CBMPBMPAM@Z
void __cdecl VOX_MatVect(const float (*matrix)[3], const float *vector,
                                  float *out) {
    out[0] = (matrix[0][1] * vector[1] + matrix[0][2] * vector[2])
        + vector[0] * matrix[0][0];
    out[1] = (matrix[1][1] * vector[1] + matrix[1][2] * vector[2])
        + matrix[1][0] * vector[0];
    out[2] = (matrix[2][2] * vector[2] + matrix[2][1] * vector[1])
        + matrix[2][0] * vector[0];
}
