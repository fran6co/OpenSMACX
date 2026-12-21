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

// Historical body note: the original stores y/z scratch slots before reloading them;
// the LEVER annotation below retains the measured register/spill exploration.
// ORIGINAL: 0x006281E0 sub_6281e0 0x006281E0-0x00628217 BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence":["pinned image 01901cbf7196b0c5d0df9540a029520f5df8fd9a6b343deef8b5663872805fcf: complete original body 006281E0 is a cdecl three-float vector operation; see its preserved ORIGINAL span and instruction claim","prior transitional source spelling ?leaf_006281e0_redirect@@YAMPBM@Z is retained here as history only, not asserted as an original debug symbol","pinned direct E8 callsites span vehicle setup/drawing and Caviar projection; source counterparts pass float[3]/VOX_Vect::values buffers rather than Vector objects","src/vector.cpp already owns 0x00628150 vector_add with the same cdecl float-array shape; this is module co-location, not a claim of original TU or historical source name","the selected body keeps component/store order and existing overlap behavior; the scale locals preserve source-before-store aliasing; the length expression retains the original extended-precision accumulation order"],"reason":"Rehome the mapped free Vec3 operation into the existing vector-array module. The operation-derived API name does not assert an original class or source spelling; this binding records current ownership evidence only."}
// symbol    ?vec3_length@@YAMPBM@Z
// kind      game
// LEVER: under VC5, plain x/y/z locals summed y*y + z*z + x*x match; VC5
//        itself spills y and z to [esp] and the dead argument slot.
#if defined(_MSC_VER) && _MSC_VER <= 1200
// The pinned free operation uses inline fsqrt; Vector::normalize keeps the
// translation unit's CRT sqrt policy before and after this one definition.
#pragma intrinsic(sqrt)
#endif
float __cdecl vec3_length(const float *vector) {
    float x = vector[0];
    float y = vector[1];
    float z = vector[2];
    return (float)sqrt(y * y + z * z + x * x);
}

/*
Purpose: Normalise a vector in place: divide each component by the vector's
         length. The engine's own normaliser, in the Vector family - its
         neighbours are VOX_VectAdd (0x00628150) and the scale helper at
         0x006281B0 - and six game bodies call it besides Caviar::init, which
         normalises the scene's down vector with it.
// ORIGINAL: 0x00628220 sub_628220 0x00628220-0x0062828B FILE BYTE_EXACT
// symbol    ?vox_normalise_vector@@YAXPBMPAM@Z
//           (the image carries no name for this address; the fact records
//           what this tree emits. VC6 spells `const float *` and `float *`
//           out in full - PBM and PAM - where a repeated IDENTICAL type
//           would back-reference to `0`.)
// size      107 bytes
// callers   10   call targets   0
// kind      game
// flags     hidden;sp_ready;purged_ok
// calls     (none)
//
// HOMED 2026-09-06, homed from src/unrecovered/00628220.cpp - which carried
// five thousand scored spellings - and from the file-local stand-in this
// definition replaces (Caviar::init reached the image address through it)
// of the sum without reaching the image's 107 bytes. Nothing in that census
// is contradicted here; the body below is the faithful reading, not a new
// spelling of it.
//
// THE RECIPROCAL IS REAL. The image divides `1.0f` by the length
// (`fdivr dword ptr [0x670c08]`, 0x670C08 being a float 1.0f the engine
// keeps in data) and multiplies all three components by the answer, rather
// than dividing three times - so `scale` below is a real variable, not a
// transcription convenience.
//
// TRIED (archived census, 5760 scored units): no-locals src[i]*src[i] in every
//        order/association/operand-order, 69 of 107 bytes; locals x,y,z with
//        the tail reading source[], 69-76; the tail reading the locals, 85-95
//        with one stack slot too many; const source, /Oa, an __inline helper,
//        an aliasing store before the sum, dead stores, the sum in a variable
//        - none of them reproduce the image's two spill slots. /Op and /O1
//        both lose fsqrt to a call.
// TRIED (this pass, all 0-1 of 37 agreeing against the committed body's 1 of
//        37): `float v[3]` filled from source and read back per term - the
//        array is not enregistered either, and the frame pointer still comes
//        out where the image has `push ecx`; `float pair[2]` for y and z with
//        source[0] direct; y and z as the only locals with the sum's x term
//        reading source[0]; x,y,z locals with the tail reading the locals
//        (33 instructions against the image's 37). The two memory slots the
//        image spills y and z into are one `push ecx` and the CALLER'S OWN
//        ARGUMENT SLOT - VC6 reusing a dead parameter slot for a local - and
//        no spelling here produces it.
*/
void __cdecl vox_normalise_vector(const float *source, float *out) {
    // The image inlines vec3_length; the library is /Ob1, so the original
    // wrote it out. The components are re-read from source, so out may
    // alias source.
    float x = source[0];
    float y = source[1];
    float z = source[2];
    float scale = 1.0f / (float)sqrt((double)(y * y + z * z + x * x));
    out[0] = source[0] * scale;
    out[1] = source[1] * scale;
    out[2] = source[2] * scale;
}

// Each component is stored before the next one's input reads; retain that
// order when an output vector overlaps an input vector.
// WORKAROUND(decl): VC5 orders commutative x87 operands by translation-unit
// symbol state (recovery/COMPILER_EVIDENCE.md, "Symbol state"). Writing out
// vox_normalise_vector's length (0x628220, as the image does) removed a call
// and flipped vox_cross_product 0x628290; these four unused declarations
// restore the state (3..5 work, measured 2026-11-11). Stand-ins for the
// library's unknown original declaration set; remove with the header cleanup.
// CANARY-PADS: extern caviar_symbol_pad_
extern int caviar_symbol_pad_0(int);
extern int caviar_symbol_pad_1(int);
extern int caviar_symbol_pad_2(int);
extern int caviar_symbol_pad_3(int);
// ORIGINAL: 0x00628290 ?vox_cross_product@@YAXPBM0PAM@Z 0x00628290-0x006282D1 BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned original body, complete seed extent, and fresh VC6 symbol observation; recovery/tests/test_caviar_geometry.py checks original expression trees and bounded host behavior.", "Inverse snapshots cofactor inputs before stores and has no singular guard; cross preserves sequential overlapping writes; rotation uses scoped x87 intrinsics and reads all angles before stores. Numerical spill precision is not established by these structural bindings."], "reason": "Source-owned voxel geometry with typed matrix rows and original arithmetic/store ordering."}
void __cdecl vox_cross_product(const float *left, const float *right, float *out) {
    out[0] = left[1] * right[2] - right[1] * left[2];
    out[1] = right[0] * left[2] - left[0] * right[2];
    out[2] = left[0] * right[1] - right[0] * left[1];
}
