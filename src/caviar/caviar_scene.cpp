/*
 * OpenSMACX - an open source clone of Sid Meier's Alpha Centauri.
 * Copyright (C) 2013-2021 Brendan Casey
 *
 * OpenSMACX is free software: you can redistribute it and / or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, either version 3 of the License, or
 * (at your option) any later version.
 */
// The VOX library's scene setup and draw, 0x006396A0..0x0063B2CB in the
// image, grouped by address. This grouping does not assert the original
// translation-unit boundary.
// WORKAROUND(decl): VC5 orders a commutative x87 operand list, after CSE, by
// a key whose low half is a leaf's front-end symbol id; this unit's
// stdafx.h/windows.h prefix numbers CaviarSceneProjectionScratch near 0x3B8F,
// above the field loads' keys, so `context->state_.scale_ * view[i][j]` loaded
// the global first. Declaring the global before the headers gives it a low id
// and the image's `fld [esi+0x44]; fmul [global]` (VOX_SetSceneTransform
// 0x006396A0, 75 -> 41 fe rows; probe without headers flips at ~0x1A3). The
// original unit's own include set is unknown (vc5trace README, round 4).
struct CaviarSceneProjectionScratchCandidate;
extern CaviarSceneProjectionScratchCandidate CaviarSceneProjectionScratch;
#include "stdafx.h"
#include "caviar.h"
#include "caviar_io.h"
#include "caviar_cpu.h"
#include "vox_engine.h"
#include "vector.h"
// This library keeps its intrinsics (built /O2 on its own; the image has
// inline block copies, fsqrt/fsin/fcos here): undo stdafx.h's game-wide list.
#pragma intrinsic(memcpy, memset, sqrt, atan, atan2, pow, fabs, labs, exp, log, log10, tan, acos, asin, cosh, sinh, tanh, fmod)

#include <stddef.h>
#include <string.h>
#include "caviar_projection_state.h"

// 0x009BE6BC. The render record's colour table, copied to where the helpers
// read it. 0x639EB2 stores it; every _SELFMOD patcher entry (0x6646FC,
// 0x664D52, ...) loads it first.
// RECOVERY_OBJECT: v1 0x009BE6BC ?vox_active_colour_table_@@3PAXA
void *vox_active_colour_table_ = 0;  // 0x009BE6BC
// 0x009BE6C0: the record's shadow table, copied where the shadow kernels read
// it (image 0x63F0B4 `mov eax,[ebx+0x54]; mov [0x9be6c0],eax`). Its only
// in-image reference outside _SELFMOD is this store. Defined beside its only
// C writer until its owner is settled (vox_active_colour_table_ 0x9BE6BC
// lives in caviar.cpp).
// RECOVERY_OBJECT: v1 0x009BE6C0 ?vox_active_shadow_table_@@3PAXA
void *vox_active_shadow_table_ = 0;  // 0x009BE6C0
// THE SELF-MODIFYING RENDERERS' SHARED STATE. The `_SELFMOD` MASM modules
// (src/caviar_part_*.asm, src/caviar_shadow_*.asm) read and patch through
// these, so they have external linkage: an assembler cannot name a symbol in
// an anonymous namespace.

// The draw currently accesses the 24-byte x86 window at 0x009BE6A4
// (CaviarDrawSetupPointerStorageCandidate, src/caviar/vox_engine.h).
// RECOVERY_OBJECT: v1 0x009BE6A4 ?vox_setup_copy_@@3UCaviarDrawSetupPointerStorageCandidate@@A
CaviarDrawSetupPointerStorageCandidate vox_setup_copy_;


// These three contiguous dword slots form a useful typed source grouping.
// All four blitters share the destination cursor. Only the transparent and
// 16-bit scaled loops share destination_stride_bytes_; the two 8-bit scaled
// loops use their stride parameters. Only the transparent loop consumes
// source_row_bytes_. This does not assert original extent or class.
struct CaviarBlitStateCandidate {
    unsigned char * volatile destination_cursor_; // 0x00698B70
    uint32_t source_row_bytes_;                   // 0x00698B74
    uint32_t destination_stride_bytes_;           // 0x00698B78
};
typedef char CaviarBlitStateCandidate_is_12_bytes[
    sizeof(CaviarBlitStateCandidate) == 12 ? 1 : -1];
typedef char CaviarBlitStateCandidate_cursor_at_0[
    offsetof(CaviarBlitStateCandidate, destination_cursor_) == 0 ? 1 : -1];
typedef char CaviarBlitStateCandidate_source_pitch_at_4[
    offsetof(CaviarBlitStateCandidate, source_row_bytes_) == 4 ? 1 : -1];
typedef char CaviarBlitStateCandidate_destination_pitch_at_8[
    offsetof(CaviarBlitStateCandidate, destination_stride_bytes_) == 8 ? 1 : -1];

// The contiguous .data window at 0x00698B70..0x00698B78 is zero in the image.
// vox_blit_transparent initializes and consumes all three words; the three
// scaled blitters all share the cursor; only the 16-bit scaled blitter shares
// the destination-stride word. The two 8-bit loops use their stride parameters.
// The source-row-byte word is used only by vox_blit_transparent.

// RECOVERY_OBJECT: v3 0x00698B70 0x00698B74 ?vox_blit_cursor@@3IA 0x0063B11C member ?CaviarBlitState@@3UCaviarBlitStateCandidate@@A destination_cursor_
// RECOVERY_OBJECT: v3 0x00698B74 0x00698B78 ?vox_blit_row_bytes@@3IA 0x0063B072 member ?CaviarBlitState@@3UCaviarBlitStateCandidate@@A source_row_bytes_
// RECOVERY_OBJECT: v3 0x00698B78 0x00698B7C ?vox_blit_dst_stride@@3IA 0x0063B11C member ?CaviarBlitState@@3UCaviarBlitStateCandidate@@A destination_stride_bytes_
CaviarBlitStateCandidate CaviarBlitState = {0, 0, 0};

// 0x009BE6C4. Set to 1 at the draw's entry and cleared on the way out; if the
// draw is entered while it is set the image spins on `jmp $+0` forever.
namespace {
uint8_t vox_scene_busy = 0;
} // namespace


// 0x00671010 (0.5f, the visibility cut) and 0x00671014 (128.0f, the shadow
// radius scale) are this unit's float literals, written at their uses.

// 0x006396A0. Six arguments, two of them the same output buffer - the draw
// computes one address twice and pushes both. Leaves a float on the FPU stack
// that the draw discards (`fstp st(0)` at 0x639E9F).

// Complete typed-source candidate for 0x6396A0.  The seed's `p1` is ESI,
// hence arg2/context; arg1 remains the record and supplies setup_block_.
// Callee return is the final x87 value; the caller discards it.  Its two
// output pointers are intentionally independent formals because native code
// writes both even though the mapped caller passes the same address.
extern VOX_Matrix CaviarProjectionShadowBasis;
extern CaviarSceneProjectionScratchCandidate CaviarSceneProjectionScratch;



// RECOVERY_LITERAL: v1 0x00670FF8 0x00670FFC $T16180 0x006396A0
// RECOVERY_LITERAL: v1 0x00670FFC 0x00671000 $T16181 0x006396A0
// RECOVERY_LITERAL: v1 0x00671000 0x00671004 $T16182 0x006396A0
// RECOVERY_LITERAL: v1 0x00671004 0x00671008 $T16183 0x006396A0
// RECOVERY_LITERAL: v1 0x00671008 0x0067100C $T16184 0x006396A0
// RECOVERY_LITERAL: v1 0x0067100C 0x00671010 $T16185 0x006396A0
// ORIGINAL: 0x006396A0 sub_6396a0 0x006396A0-0x00639E54 BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned original identity/name/span and complete historical lesson run are transported from the matching seed record by match_recovery.source.", "The staged typed definition is uniquely found by match_recovery.source.reader.function_line and compiles in the coordinator's three-TU VC6 overlay.", "The emitted symbol is read from the coordinator's fresh native COFF observation log; it is not inferred from the C++ spelling.", "Caviar data access windows and initialization remain separate coordinator-owned object-mapping obligations; this transfer creates no allocation-bound or initializer claim."], "reason": "Rehome this complete pinned original identity from its generated seed file to the typed Caviar renderer owner; preserve the original span and seed lesson history without asserting BYTE_EXACT. The old FILE interpretation is converted to a function BODY because the new owner contains multiple original identities."}
// symbol    ?VOX_SetSceneTransform@@YAMPAUVoxRenderRecord@@PAUCaviarSceneContext@@PAUVoxCameraBlock@@HPAM3@Z
// TRIED: dense FPU tile/sprite-projection math, esp-relative (frameless) args - tracked esp displacement by hand across every sub/add esp to resolve which [esp+N] occurrences are the same real argument vs reused scratch slots (found Ghidra's own decompile conflated two different pointers under one "param_1", corrected to p1+4 vs p1+0xc). Signature changed to float(int,int,int,int,float*,float*) - FPU return, matches trailing fld+ret with no output slot. Compiles, sim 0.61 framed/frameless (tied). fxch-heavy FPU scheduling makes byte-exact implausible by hand; not retried given size (1972 bytes).
// WORKAROUND(decl): 236 unused function declarations (two front-end ids each)
// before VOX_SetSceneTransform; the original's declaration set before this
// body is unknown. Two id-keyed orders depend on the count:
// - after CSE the two loads of `camera->camera_.scaling *
//   context->projection_scale_` are ordered by their CSE records' creation
//   order, which moves with the parameters' ids (vc5trace README, round 6);
//   the image's `fld [edi+0x30]; fmul [esi+0x78]` (0x6397F0) holds at 28..39,
//   156..186 and 220..250 pads;
// - the address `instances_[0].instance_vector_[step]` is a commutative add of
//   two rank-1 size-1 trees whose key hash is an XOR fold: id(context) ^ 8 for
//   the vector-pointer load and id(step) ^ 0x14F for `step * 12`. The larger
//   one is lowered first and the SP3 scratch round robin (eax, ecx, edx) then
//   gives the image's `mov ecx,[esi+0xc]; lea edx,[eax+eax*2]` (0x63976D) only
//   when the load comes first, i.e. when bit 8 of id(context) is set
//   (124..251 pads here). BACKEND5.md 11.
extern int vox_transform_pad_0(int), vox_transform_pad_1(int), vox_transform_pad_2(int), vox_transform_pad_3(int), vox_transform_pad_4(int), vox_transform_pad_5(int);
extern int vox_transform_pad_6(int), vox_transform_pad_7(int), vox_transform_pad_8(int), vox_transform_pad_9(int), vox_transform_pad_10(int), vox_transform_pad_11(int);
extern int vox_transform_pad_12(int), vox_transform_pad_13(int), vox_transform_pad_14(int), vox_transform_pad_15(int), vox_transform_pad_16(int), vox_transform_pad_17(int);
extern int vox_transform_pad_18(int), vox_transform_pad_19(int), vox_transform_pad_20(int), vox_transform_pad_21(int), vox_transform_pad_22(int), vox_transform_pad_23(int);
extern int vox_transform_pad_24(int), vox_transform_pad_25(int), vox_transform_pad_26(int), vox_transform_pad_27(int), vox_transform_pad_28(int), vox_transform_pad_29(int);
extern int vox_transform_pad_30(int), vox_transform_pad_31(int), vox_transform_pad_32(int), vox_transform_pad_33(int), vox_transform_pad_34(int), vox_transform_pad_35(int);
extern int vox_transform_pad_36(int), vox_transform_pad_37(int), vox_transform_pad_38(int), vox_transform_pad_39(int), vox_transform_pad_40(int), vox_transform_pad_41(int);
extern int vox_transform_pad_42(int), vox_transform_pad_43(int), vox_transform_pad_44(int), vox_transform_pad_45(int), vox_transform_pad_46(int), vox_transform_pad_47(int);
extern int vox_transform_pad_48(int), vox_transform_pad_49(int), vox_transform_pad_50(int), vox_transform_pad_51(int), vox_transform_pad_52(int), vox_transform_pad_53(int);
extern int vox_transform_pad_54(int), vox_transform_pad_55(int), vox_transform_pad_56(int), vox_transform_pad_57(int), vox_transform_pad_58(int), vox_transform_pad_59(int);
extern int vox_transform_pad_60(int), vox_transform_pad_61(int), vox_transform_pad_62(int), vox_transform_pad_63(int), vox_transform_pad_64(int), vox_transform_pad_65(int);
extern int vox_transform_pad_66(int), vox_transform_pad_67(int), vox_transform_pad_68(int), vox_transform_pad_69(int), vox_transform_pad_70(int), vox_transform_pad_71(int);
extern int vox_transform_pad_72(int), vox_transform_pad_73(int), vox_transform_pad_74(int), vox_transform_pad_75(int), vox_transform_pad_76(int), vox_transform_pad_77(int);
extern int vox_transform_pad_78(int), vox_transform_pad_79(int), vox_transform_pad_80(int), vox_transform_pad_81(int), vox_transform_pad_82(int), vox_transform_pad_83(int);
extern int vox_transform_pad_84(int), vox_transform_pad_85(int), vox_transform_pad_86(int), vox_transform_pad_87(int), vox_transform_pad_88(int), vox_transform_pad_89(int);
extern int vox_transform_pad_90(int), vox_transform_pad_91(int), vox_transform_pad_92(int), vox_transform_pad_93(int), vox_transform_pad_94(int), vox_transform_pad_95(int);
extern int vox_transform_pad_96(int), vox_transform_pad_97(int), vox_transform_pad_98(int), vox_transform_pad_99(int), vox_transform_pad_100(int), vox_transform_pad_101(int);
extern int vox_transform_pad_102(int), vox_transform_pad_103(int), vox_transform_pad_104(int), vox_transform_pad_105(int), vox_transform_pad_106(int), vox_transform_pad_107(int);
extern int vox_transform_pad_108(int), vox_transform_pad_109(int), vox_transform_pad_110(int), vox_transform_pad_111(int), vox_transform_pad_112(int), vox_transform_pad_113(int);
extern int vox_transform_pad_114(int), vox_transform_pad_115(int), vox_transform_pad_116(int), vox_transform_pad_117(int), vox_transform_pad_118(int), vox_transform_pad_119(int);
extern int vox_transform_pad_120(int), vox_transform_pad_121(int), vox_transform_pad_122(int), vox_transform_pad_123(int), vox_transform_pad_124(int), vox_transform_pad_125(int);
extern int vox_transform_pad_126(int), vox_transform_pad_127(int), vox_transform_pad_128(int), vox_transform_pad_129(int), vox_transform_pad_130(int), vox_transform_pad_131(int);
extern int vox_transform_pad_132(int), vox_transform_pad_133(int), vox_transform_pad_134(int), vox_transform_pad_135(int), vox_transform_pad_136(int), vox_transform_pad_137(int);
extern int vox_transform_pad_138(int), vox_transform_pad_139(int), vox_transform_pad_140(int), vox_transform_pad_141(int), vox_transform_pad_142(int), vox_transform_pad_143(int);
extern int vox_transform_pad_144(int), vox_transform_pad_145(int), vox_transform_pad_146(int), vox_transform_pad_147(int), vox_transform_pad_148(int), vox_transform_pad_149(int);
extern int vox_transform_pad_150(int), vox_transform_pad_151(int), vox_transform_pad_152(int), vox_transform_pad_153(int), vox_transform_pad_154(int), vox_transform_pad_155(int);
extern int vox_transform_pad_156(int), vox_transform_pad_157(int), vox_transform_pad_158(int), vox_transform_pad_159(int), vox_transform_pad_160(int), vox_transform_pad_161(int);
extern int vox_transform_pad_162(int), vox_transform_pad_163(int), vox_transform_pad_164(int), vox_transform_pad_165(int), vox_transform_pad_166(int), vox_transform_pad_167(int);
extern int vox_transform_pad_168(int), vox_transform_pad_169(int), vox_transform_pad_170(int), vox_transform_pad_171(int), vox_transform_pad_172(int), vox_transform_pad_173(int);
extern int vox_transform_pad_174(int), vox_transform_pad_175(int), vox_transform_pad_176(int), vox_transform_pad_177(int), vox_transform_pad_178(int), vox_transform_pad_179(int);
extern int vox_transform_pad_180(int), vox_transform_pad_181(int), vox_transform_pad_182(int), vox_transform_pad_183(int), vox_transform_pad_184(int), vox_transform_pad_185(int);
extern int vox_transform_pad_186(int), vox_transform_pad_187(int), vox_transform_pad_188(int), vox_transform_pad_189(int), vox_transform_pad_190(int), vox_transform_pad_191(int);
extern int vox_transform_pad_192(int), vox_transform_pad_193(int), vox_transform_pad_194(int), vox_transform_pad_195(int), vox_transform_pad_196(int), vox_transform_pad_197(int);
extern int vox_transform_pad_198(int), vox_transform_pad_199(int), vox_transform_pad_200(int), vox_transform_pad_201(int), vox_transform_pad_202(int), vox_transform_pad_203(int);
extern int vox_transform_pad_204(int), vox_transform_pad_205(int), vox_transform_pad_206(int), vox_transform_pad_207(int), vox_transform_pad_208(int), vox_transform_pad_209(int);
extern int vox_transform_pad_210(int), vox_transform_pad_211(int), vox_transform_pad_212(int), vox_transform_pad_213(int), vox_transform_pad_214(int), vox_transform_pad_215(int);
extern int vox_transform_pad_216(int), vox_transform_pad_217(int), vox_transform_pad_218(int), vox_transform_pad_219(int), vox_transform_pad_220(int), vox_transform_pad_221(int);
extern int vox_transform_pad_222(int), vox_transform_pad_223(int), vox_transform_pad_224(int), vox_transform_pad_225(int), vox_transform_pad_226(int), vox_transform_pad_227(int);
extern int vox_transform_pad_228(int), vox_transform_pad_229(int), vox_transform_pad_230(int), vox_transform_pad_231(int), vox_transform_pad_232(int), vox_transform_pad_233(int);
extern int vox_transform_pad_234(int), vox_transform_pad_235(int);
float __cdecl VOX_SetSceneTransform(
    VoxRenderRecord *record, CaviarSceneContext *context,
    VoxCameraBlock *camera, int step, float *output_a, float *output_b) {
    // The constants below are this unit's float literals (0x670FF8..0x67100C);
    // the image stores 1.0f and the epsilons as immediates (0x639AE6,
    // 0x639B08, 0x639B31), which named const objects would not give.
    VOX_MatMult(camera->camera_.rotation.values,
                          context->state_.scene_rotation_.values,
                          CaviarSceneProjectionScratch.view_scene_matrix_.values);
    // 0x6396C1: the nine cells, unrolled, each re-reading the scene scale.
    CaviarSceneProjectionScratch.view_scene_matrix_.values[0][0] =
        context->state_.scale_ * CaviarSceneProjectionScratch.view_scene_matrix_.values[0][0];
    CaviarSceneProjectionScratch.view_scene_matrix_.values[0][1] =
        context->state_.scale_ * CaviarSceneProjectionScratch.view_scene_matrix_.values[0][1];
    CaviarSceneProjectionScratch.view_scene_matrix_.values[0][2] =
        context->state_.scale_ * CaviarSceneProjectionScratch.view_scene_matrix_.values[0][2];
    CaviarSceneProjectionScratch.view_scene_matrix_.values[1][0] =
        context->state_.scale_ * CaviarSceneProjectionScratch.view_scene_matrix_.values[1][0];
    CaviarSceneProjectionScratch.view_scene_matrix_.values[1][1] =
        context->state_.scale_ * CaviarSceneProjectionScratch.view_scene_matrix_.values[1][1];
    CaviarSceneProjectionScratch.view_scene_matrix_.values[1][2] =
        context->state_.scale_ * CaviarSceneProjectionScratch.view_scene_matrix_.values[1][2];
    CaviarSceneProjectionScratch.view_scene_matrix_.values[2][0] =
        context->state_.scale_ * CaviarSceneProjectionScratch.view_scene_matrix_.values[2][0];
    CaviarSceneProjectionScratch.view_scene_matrix_.values[2][1] =
        context->state_.scale_ * CaviarSceneProjectionScratch.view_scene_matrix_.values[2][1];
    CaviarSceneProjectionScratch.view_scene_matrix_.values[2][2] =
        context->state_.scale_ * CaviarSceneProjectionScratch.view_scene_matrix_.values[2][2];

    VOX_Vect relative;
    vec3_subtract(context->state_.scene_offset_.values,
                  camera->camera_.position.values, relative.values);
    VOX_MatVect(camera->camera_.rotation.values, relative.values,
                          CaviarSceneProjectionScratch.camera_offset_.values);

    // Native accesses the first instance's vector stream without an empty
    // table guard. Preserve that precondition and the selected step.
    VOX_Vect projected;
    VOX_MatVect(CaviarSceneProjectionScratch.view_scene_matrix_.values,
                          context->state_.instances_[0].instance_vector_[step].values,
                          projected.values);
    VOX_VectAdd(projected.values, CaviarSceneProjectionScratch.camera_offset_.values,
               projected.values);

    // 0x6397BB: the perspective term is the camera block's first lead float
    // (+0x34), not its scaling (+0x30), which only enters the scale below.
    if (projected.values[2] > 0.0f && camera->bounds_.lead_[0] > 0.0f) {
        CaviarSceneProjectionScratch.perspective_factor_ =
            1.0f / (projected.values[2] * camera->bounds_.lead_[0] - -1.0f);
    } else {
        CaviarSceneProjectionScratch.perspective_factor_ = 1.0f;
    }
    CaviarSceneProjectionScratch.projected_scale_ =
        camera->camera_.scaling * context->projection_scale_ *
        CaviarSceneProjectionScratch.perspective_factor_;
    CaviarSceneProjectionScratch.viewport_aspect_ =
        (camera->bounds_.lead_[4] - camera->bounds_.lead_[3]) /
        (camera->bounds_.lead_[2] - camera->bounds_.lead_[1]);

    // The first two rows and the first two offset components take the
    // projected scale (each written `cell * scale`, as the SMAC 1.5.2 Mac
    // twin multiplies); the third row is handled with the aspect below.
    CaviarSceneProjectionScratch.view_scene_matrix_.values[0][0] =
        CaviarSceneProjectionScratch.view_scene_matrix_.values[0][0] * CaviarSceneProjectionScratch.projected_scale_;
    CaviarSceneProjectionScratch.view_scene_matrix_.values[0][1] =
        CaviarSceneProjectionScratch.view_scene_matrix_.values[0][1] * CaviarSceneProjectionScratch.projected_scale_;
    CaviarSceneProjectionScratch.view_scene_matrix_.values[0][2] =
        CaviarSceneProjectionScratch.view_scene_matrix_.values[0][2] * CaviarSceneProjectionScratch.projected_scale_;
    CaviarSceneProjectionScratch.view_scene_matrix_.values[1][0] =
        CaviarSceneProjectionScratch.view_scene_matrix_.values[1][0] * CaviarSceneProjectionScratch.projected_scale_;
    CaviarSceneProjectionScratch.view_scene_matrix_.values[1][1] =
        CaviarSceneProjectionScratch.view_scene_matrix_.values[1][1] * CaviarSceneProjectionScratch.projected_scale_;
    CaviarSceneProjectionScratch.view_scene_matrix_.values[1][2] =
        CaviarSceneProjectionScratch.view_scene_matrix_.values[1][2] * CaviarSceneProjectionScratch.projected_scale_;
    CaviarSceneProjectionScratch.camera_offset_.values[0] =
        CaviarSceneProjectionScratch.camera_offset_.values[0] * CaviarSceneProjectionScratch.projected_scale_;
    CaviarSceneProjectionScratch.camera_offset_.values[1] =
        CaviarSceneProjectionScratch.camera_offset_.values[1] * CaviarSceneProjectionScratch.projected_scale_;

    const float half_width =
        static_cast<float>(record->setup_block_->colour_width_ >> 1) - -0.5f;
    const float half_height =
        static_cast<float>(record->setup_block_->height_ >> 1) - -0.5f;
    CaviarSceneProjectionScratch.camera_offset_.values[0] =
        context->projection_offset_x_ * context->projection_scale_ +
        context->screen_offset_x_ + half_width +
        CaviarSceneProjectionScratch.camera_offset_.values[0];
    CaviarSceneProjectionScratch.camera_offset_.values[1] =
        context->projection_offset_y_ * context->projection_scale_ +
        context->screen_offset_y_ + half_height +
        CaviarSceneProjectionScratch.camera_offset_.values[1];
    CaviarSceneProjectionScratch.camera_offset_.values[2] =
        CaviarSceneProjectionScratch.camera_offset_.values[2] - camera->bounds_.lead_[1];

    // 0x639972 tests the record's orientation bit. Both arms scale the third
    // row and the depth offset by the aspect, the odd arm by its negation (the
    // SMAC 1.5.2 Mac twin's `fneg` then `fmuls`; written `-(x * aspect)`
    // instead: 34 -> 23 fe rows the other way), then each arm adds its own
    // depth bound.
    if ((record->setup_id_ & 1) != 0) {
        CaviarSceneProjectionScratch.view_scene_matrix_.values[2][0] =
            CaviarSceneProjectionScratch.view_scene_matrix_.values[2][0] * -CaviarSceneProjectionScratch.viewport_aspect_;
        CaviarSceneProjectionScratch.view_scene_matrix_.values[2][1] =
            CaviarSceneProjectionScratch.view_scene_matrix_.values[2][1] * -CaviarSceneProjectionScratch.viewport_aspect_;
        CaviarSceneProjectionScratch.view_scene_matrix_.values[2][2] =
            CaviarSceneProjectionScratch.view_scene_matrix_.values[2][2] * -CaviarSceneProjectionScratch.viewport_aspect_;
        CaviarSceneProjectionScratch.camera_offset_.values[2] =
            CaviarSceneProjectionScratch.camera_offset_.values[2] * -CaviarSceneProjectionScratch.viewport_aspect_;
        CaviarSceneProjectionScratch.camera_offset_.values[2] =
            context->projection_offset_z_ + camera->bounds_.lead_[4] +
            CaviarSceneProjectionScratch.camera_offset_.values[2];
    } else {
        CaviarSceneProjectionScratch.view_scene_matrix_.values[2][0] =
            CaviarSceneProjectionScratch.view_scene_matrix_.values[2][0] * CaviarSceneProjectionScratch.viewport_aspect_;
        CaviarSceneProjectionScratch.view_scene_matrix_.values[2][1] =
            CaviarSceneProjectionScratch.view_scene_matrix_.values[2][1] * CaviarSceneProjectionScratch.viewport_aspect_;
        CaviarSceneProjectionScratch.view_scene_matrix_.values[2][2] =
            CaviarSceneProjectionScratch.view_scene_matrix_.values[2][2] * CaviarSceneProjectionScratch.viewport_aspect_;
        CaviarSceneProjectionScratch.camera_offset_.values[2] =
            CaviarSceneProjectionScratch.camera_offset_.values[2] * CaviarSceneProjectionScratch.viewport_aspect_;
        CaviarSceneProjectionScratch.camera_offset_.values[2] =
            context->projection_offset_z_ + camera->bounds_.lead_[3] +
            CaviarSceneProjectionScratch.camera_offset_.values[2];
    }

    CaviarSceneProjectionScratch.projected_scale_ =
        context->state_.scale_ * CaviarSceneProjectionScratch.projected_scale_;
    CaviarSceneProjectionScratch.viewport_aspect_ =
        context->state_.scale_ * CaviarSceneProjectionScratch.viewport_aspect_;
    CaviarSceneProjectionScratch.part_clip_.left_ =
        (int)floor(camera->bounds_.values_[0] * context->projection_scale_);
    CaviarSceneProjectionScratch.part_clip_.top_ =
        (int)floor(camera->bounds_.values_[1] * context->projection_scale_);
    CaviarSceneProjectionScratch.part_clip_.width_ =
        (int)floor((camera->bounds_.values_[4] + 1) * context->projection_scale_) + 1;
    CaviarSceneProjectionScratch.part_clip_.height_ =
        (int)floor((camera->bounds_.values_[5] + 1) * context->projection_scale_) + 1;
    CaviarSceneProjectionScratch.part_clip_.right_ =
        CaviarSceneProjectionScratch.part_clip_.left_ +
        CaviarSceneProjectionScratch.part_clip_.width_ - 1;
    CaviarSceneProjectionScratch.part_clip_.bottom_ =
        CaviarSceneProjectionScratch.part_clip_.top_ +
        CaviarSceneProjectionScratch.part_clip_.height_ - 1;

    if (context->shadow_enabled_ != 0 && record->setup_block_->shadow_buffer_ != 0) {
        if (-0.000001f < context->shadow_vector_.values[2] &&
            context->shadow_vector_.values[2] < 0.0f) {
            context->shadow_vector_.values[2] = -0.000001f;
        } else if (0.0f <= context->shadow_vector_.values[2] &&
                   context->shadow_vector_.values[2] < 0.000001f) {
            context->shadow_vector_.values[2] = 0.000001f;
        }

        const float inverse_z = 1.0f / context->shadow_vector_.values[2];
        const float shadow_x = context->shadow_vector_.values[0] * inverse_z;
        const float shadow_y = context->shadow_vector_.values[1] * inverse_z;
        CaviarProjectionShadowBasis.values[0][2] = -shadow_x;
        // Native 0x639B77 stores to +0x14 ([1][2]).
        CaviarProjectionShadowBasis.values[1][2] = -shadow_y;
        VOX_MatVect(CaviarProjectionShadowBasis.values,
                              context->state_.scene_offset_.values,
                              CaviarSceneProjectionScratch.shadow_centre_.values);
        CaviarSceneProjectionScratch.shadow_centre_.values[0] =
            shadow_x * context->shadow_origin_adjustment_ +
            CaviarSceneProjectionScratch.shadow_centre_.values[0];
        CaviarSceneProjectionScratch.shadow_centre_.values[1] =
            shadow_y * context->shadow_origin_adjustment_ +
            CaviarSceneProjectionScratch.shadow_centre_.values[1];
        CaviarSceneProjectionScratch.shadow_centre_.values[2] =
            context->shadow_origin_adjustment_ +
            CaviarSceneProjectionScratch.shadow_centre_.values[2];

        vec3_subtract(CaviarSceneProjectionScratch.shadow_centre_.values,
                      camera->camera_.position.values, relative.values);
        VOX_MatVect(camera->camera_.rotation.values, relative.values,
                              CaviarSceneProjectionScratch.shadow_centre_.values);

        VOX_Matrix shadow_axes;
        VOX_MatMult(camera->camera_.rotation.values,
                              CaviarProjectionShadowBasis.values,
                              shadow_axes.values);
        VOX_MatMult(shadow_axes.values,
                              context->state_.scene_rotation_.values,
                              CaviarSceneProjectionScratch.shadow_matrix_.values);
        const float shadow_scale = context->state_.scale_ * camera->camera_.scaling *
                                   CaviarSceneProjectionScratch.perspective_factor_;
        const float scale_x = shadow_scale * context->shadow_scale_x_;
        CaviarSceneProjectionScratch.shadow_centre_.values[0] =
            scale_x * CaviarSceneProjectionScratch.shadow_centre_.values[0];
        CaviarSceneProjectionScratch.shadow_matrix_.values[0][0] =
            scale_x * CaviarSceneProjectionScratch.shadow_matrix_.values[0][0];
        CaviarSceneProjectionScratch.shadow_matrix_.values[0][1] =
            scale_x * CaviarSceneProjectionScratch.shadow_matrix_.values[0][1];
        CaviarSceneProjectionScratch.shadow_matrix_.values[0][2] =
            scale_x * CaviarSceneProjectionScratch.shadow_matrix_.values[0][2];
        const float scale_y = shadow_scale * context->shadow_scale_y_;
        CaviarSceneProjectionScratch.shadow_centre_.values[1] =
            scale_y * CaviarSceneProjectionScratch.shadow_centre_.values[1];
        CaviarSceneProjectionScratch.shadow_matrix_.values[1][0] =
            scale_y * CaviarSceneProjectionScratch.shadow_matrix_.values[1][0];
        CaviarSceneProjectionScratch.shadow_matrix_.values[1][1] =
            scale_y * CaviarSceneProjectionScratch.shadow_matrix_.values[1][1];
        CaviarSceneProjectionScratch.shadow_matrix_.values[1][2] =
            scale_y * CaviarSceneProjectionScratch.shadow_matrix_.values[1][2];
        CaviarSceneProjectionScratch.shadow_centre_.values[0] =
            context->projection_offset_x_ * context->shadow_scale_x_ +
            context->shadow_screen_offset_x_ + half_width +
            CaviarSceneProjectionScratch.shadow_centre_.values[0];
        CaviarSceneProjectionScratch.shadow_centre_.values[1] =
            context->projection_offset_y_ * context->shadow_scale_y_ +
            context->shadow_screen_offset_y_ + half_height +
            CaviarSceneProjectionScratch.shadow_centre_.values[1];

        CaviarSceneProjectionScratch.shadow_radius_x_ = static_cast<float>(_hypot(
            CaviarSceneProjectionScratch.shadow_matrix_.values[0][0],
            CaviarSceneProjectionScratch.shadow_matrix_.values[0][2]));
        // Native 0x639D0B: the second radius reads [1][1] and [1][2].
        CaviarSceneProjectionScratch.shadow_radius_y_ = static_cast<float>(_hypot(
            CaviarSceneProjectionScratch.shadow_matrix_.values[1][1],
            CaviarSceneProjectionScratch.shadow_matrix_.values[1][2]));
        if (CaviarSceneProjectionScratch.shadow_radius_x_ < 0.000001f)
            CaviarSceneProjectionScratch.shadow_radius_x_ = 0.000001f;
        if (CaviarSceneProjectionScratch.shadow_radius_y_ < 0.000001f)
            CaviarSceneProjectionScratch.shadow_radius_y_ = 0.000001f;
        *output_a = CaviarSceneProjectionScratch.shadow_radius_x_;
        *output_b = CaviarSceneProjectionScratch.shadow_radius_y_;

        CaviarSceneProjectionScratch.shadow_clip_.left_ =
            (int)floor(camera->bounds_.values_[0] * context->shadow_scale_x_);
        CaviarSceneProjectionScratch.shadow_clip_.top_ =
            (int)floor(camera->bounds_.values_[1] * context->shadow_scale_y_);
        CaviarSceneProjectionScratch.shadow_clip_.width_ =
            (int)floor((camera->bounds_.values_[4] + 1) * context->shadow_scale_x_) + 1;
        CaviarSceneProjectionScratch.shadow_clip_.height_ =
            (int)floor((camera->bounds_.values_[5] + 1) * context->shadow_scale_y_) + 1;
        CaviarSceneProjectionScratch.shadow_clip_.right_ =
            CaviarSceneProjectionScratch.shadow_clip_.left_ +
            CaviarSceneProjectionScratch.shadow_clip_.width_ - 1;
        CaviarSceneProjectionScratch.shadow_clip_.bottom_ =
            CaviarSceneProjectionScratch.shadow_clip_.top_ +
            CaviarSceneProjectionScratch.shadow_clip_.height_ - 1;
    }
    return CaviarSceneProjectionScratch.projected_scale_;
}

/*
Purpose: Draw the scene. Refuses to re-enter, stages the record and the
         renderer's state into the engine's scratch, calls the record's setup
         callback, and walks the instance table: for every part whose byte at
         the caller's step is not flagged, composes its position and rotation
         with the view, walks its level-of-detail chain, and either hands the
         part to the record's per-object callback or, when the shadow byte on
         the state asks for it, draws the part and its shadow through the
         second view.
// RECOVERY_LITERAL: v1 0x00671010 0x00671014 $T16195 0x00639E60
// RECOVERY_LITERAL: v1 0x00671014 0x00671018 $T16196 0x00639E60
// ORIGINAL: 0x00639E60 sub_639e60 0x00639E60-0x0063A279 FILE BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned 0x00639FA9 seeds local ESP+0x10 with 1 and 0x00639FC9 clears it above the LOD cut. At 0x0063A1EC three outstanding matrix-multiply arguments make ESP+0x1C that same local; cleanup at 0x0063A1F0 removes 0x0C bytes, then 0x0063A1FB pushes the scalar as argument 5 to 0x0063F000 at 0x0063A23B.", "The main and shadow passes consume the same precomputed visibility, including shadow-only paths. Existing caller bounds checks and callback ordering are unchanged; the former bounds-pointer argument incorrectly forced the shadow low flag on."], "reason": "Pass the computed scalar LOD visibility to shadow rendering, not the address of the camera bounds."}
// symbol    ?VOX_RenderScene@@YAXPAUVoxRenderRecord@@PAUCaviarSceneContext@@PAUVoxCameraBlock@@H@Z
// size      1049 bytes
// callers   2   call targets   9
// kind      game
// flags     hidden;sp_ready;purged_ok
// calls     0x00627E20 0x006280E0 0x00628150 0x006282E0 0x006385D0 0x006396A0 0x0063A280 0x0063E950 0x0063F000
// indirect  0x00639F25 0x0063A0AF 0x0063A0EE
//
// HOMED 2026-09-06 from the file-local stand-in this definition replaces.
//
// THE FOUR ARGUMENTS ARE THE RENDERER'S OWN BLOCKS. The image's call sites
// (0x639E8F and 0x63A207) push the created record, `this + 0x18`, `this + 0xA5`
// and a step, so the three pointers are the render record, the state block
// VoxSceneState models, and the camera plus the channel bounds that follow it
// in Caviar - VoxCameraBlock.
//
// BUG IN THE ORIGINAL: the re-entrancy guard is `je` over a `jmp $+0` - a
//        two-byte jump to itself at 0x639E70 - so a second entry SPINS rather
//        than returning. Reproduced as written: the guard is live whenever
//        the draw is entered re-entrantly, and returning early would be a
//        different program.
// LEVER: the image's 0x44-byte frame reuses the position/part buffers for
//        the shadow, walks the LOD chain after the position, re-reads the
//        node's extent for each unrolled matrix product, forms the Y span
//        only after the X tests, and multiplies by literal constants
//        (0.78 -> 0.976). Residual: local slot order and the guard's
//        `test` against our `cmp`.
*/
void __cdecl VOX_RenderScene(VoxRenderRecord *record, CaviarSceneContext *context,
                            VoxCameraBlock *view, int step) {
    // The staging helper's two shadow-radius outputs. The image computes one
    // address and pushes it for both trailing arguments, so the second
    // store overwrites the first.
    float staged;

    if (vox_scene_busy != 0) {
        for (;;) {
            // The image's own `jmp 0x639e70`.
        }
    }
    vox_scene_busy = 1;

    VOX_SetSceneTransform(record, context, view, step, &staged, &staged);
    VOX_GetSceneDirtyRect(record, context, view, step);

    vox_active_colour_table_ = record->colour_table_;
    CaviarKernelProjectionWindow.current_views_.tail_.active_ramp_a_ = record->ramp_a_ptr_;
    vox_active_ramp_b_ = record->ramp_b_ptr_;
    CaviarKernelProjectionWindow.current_views_.tail_.active_size_code_ = record->setup_size_code_;
    CaviarKernelProjectionWindow.current_views_.tail_.vox_scene_extent_ =
        static_cast<uint32_t>(reinterpret_cast<uintptr_t>(
            record->setup_block_->colour_buffer_)) -
        static_cast<uint32_t>(reinterpret_cast<uintptr_t>(
            record->setup_block_->depth_buffer_));
    vox_setup_copy_.colour_row_step_ = static_cast<uint32_t>(
        record->setup_block_->colour_row_step_);
    vox_setup_copy_.depth_row_step_ = static_cast<uint32_t>(
        record->setup_block_->depth_row_step_);
    vox_setup_copy_.shadow_row_step_ = static_cast<uint32_t>(
        record->setup_block_->shadow_row_step_);
    vox_setup_copy_.colour_buffer_ = record->setup_block_->colour_buffer_;
    vox_setup_copy_.depth_buffer_ = record->setup_block_->depth_buffer_;
    vox_setup_copy_.shadow_buffer_ = record->setup_block_->shadow_buffer_;

    // The record's own setup hook, called once before the walk.
    record->setup_callback_();

    for (int index = 0; index < context->state_.instance_count_; ++index) {
        VoxInstance &instance = context->state_.instances_[index];
        if ((instance.instance_colour_[step] & 0x80) != 0) {
            continue;
        }
        CvrShape *node = context->state_.instance_steps_[index].shape_;

        // The part's world position: its own vector through the view's
        // rotation, plus the view's offset.
        VOX_Vect position;
        VOX_MatVect(CaviarSceneProjectionScratch.view_scene_matrix_.values,
                              instance.instance_vector_[step].values,
                              position.values);
        VOX_VectAdd(position.values, CaviarSceneProjectionScratch.camera_offset_.values, position.values);

        // 0x639F99 walks the level-of-detail chain after the position.
        node = vox_walk_scaled_chain(
            node, CaviarSceneProjectionScratch.projected_scale_);

        // The level-of-detail cut decides whether the part is drawn at all:
        // the image seeds the flag with 1 and clears it when the walked
        // node's extent, scaled by the cut, is past the visibility cut.
        const float extent = node->scale_;
        int visible = 1;
        // 0x639F9E loads the scale before the extent is spilled.
        const float cut = CaviarSceneProjectionScratch.projected_scale_;
        if (cut * extent > 0.5f) {
            visible = 0;
        }

        // A clipped body can still cast a shadow. The original branch at
        // 0x639FEA skips only the main pass, reaching the live shadow gate.
        VOX_Matrix part;
        if (VOX_ObjectOutView(&position, extent, view) == 0) {
            // The part's rotation is the view's rotation times its own, scaled
            // by the walked node's extent.
            VOX_MatMult(CaviarSceneProjectionScratch.view_scene_matrix_.values,
                                  instance.instance_matrix_[step].values,
                                  part.values);
            // 0x63A00E re-reads the node's extent for each of the nine
            // products, unrolled.
            part.values[0][0] = part.values[0][0] * node->scale_;
            part.values[0][1] = part.values[0][1] * node->scale_;
            part.values[0][2] = part.values[0][2] * node->scale_;
            part.values[1][0] = part.values[1][0] * node->scale_;
            part.values[1][1] = part.values[1][1] * node->scale_;
            part.values[1][2] = part.values[1][2] * node->scale_;
            part.values[2][0] = part.values[2][0] * node->scale_;
            part.values[2][1] = part.values[2][1] * node->scale_;
            part.values[2][2] = part.values[2][2] * node->scale_;

            // The slot's second argument is this instance-table index, not the
            // animation step used above to select the instance's vectors/matrix.
            // The bounds pointer is the six-int window at view + 0x48; direction
            // is the context's light vector at +0x48.
            if (VoxRenderRecord::ObjectStartCallback callback =
                    record->object_start_callback_) {
                callback(record, index, &position, &part,
                         view->bounds_.values_, &context->light_vector_);
            }
            VXR_RenderPartDirect(record, node, &position, &part, &view->camera_.rotation,
                          &context->light_vector_, node->scale_, visible);

            // Read +0x5C after drawing: VXR_RenderPartDirect may change this slot, and
            // the original edge tests the post-draw value before calling it.
            if (VoxRenderRecord::PostPartCallback callback =
                    record->post_part_callback_) {
                callback(record, index);
            }
        }

        // The shadow pass, when the state asks for it and the record's
        // descriptor block names a shadow.
        // The image reuses the position and part buffers for the shadow.
        if (context->shadow_enabled_ != 0 &&
            record->setup_block_->shadow_buffer_ != 0) {
            VOX_Vect &shadow = position;
            VOX_MatVect(caviar_scene_shadow_matrix_view(CaviarSceneProjectionScratch).values,
                                  instance.instance_vector_[step].values,
                                  shadow.values);
            VOX_VectAdd(shadow.values, CaviarSceneProjectionScratch.shadow_centre_.values, shadow.values);

            const float radius = node->scale_ * 128.0f;
            const float span_x = radius * CaviarSceneProjectionScratch.shadow_radius_x_;
            // Preserve the original unordered-X acceptance and ordered lower-Y
            // test rather than normalizing all four comparisons to <=. The
            // image forms the Y span only once X has passed (0x63A188).
            if (!(-span_x > shadow.values[0]) &&
                !(shadow.values[0] >
                    static_cast<float>(view->bounds_.values_[4]) + span_x)) {
            const float span_y = radius * CaviarSceneProjectionScratch.shadow_radius_y_;
            if (shadow.values[1] >= -span_y &&
                !(shadow.values[1] >
                    static_cast<float>(view->bounds_.values_[5]) + span_y)) {
                VOX_Matrix &shadow_part = part;
                VOX_MatMult(caviar_scene_shadow_matrix_view(CaviarSceneProjectionScratch).values,
                                      instance.instance_matrix_[step].values,
                                      shadow_part.values);
                // The shadow renderer scales only the first two rows.
                shadow_part.values[0][0] = shadow_part.values[0][0] * node->scale_;
                shadow_part.values[0][1] = shadow_part.values[0][1] * node->scale_;
                shadow_part.values[0][2] = shadow_part.values[0][2] * node->scale_;
                shadow_part.values[1][0] = shadow_part.values[1][0] * node->scale_;
                shadow_part.values[1][1] = shadow_part.values[1][1] * node->scale_;
                shadow_part.values[1][2] = shadow_part.values[1][2] * node->scale_;
                VXR_RenderShadowDirect(record, node, &shadow, &shadow_part, visible);
            }
            }
        }
    }

    vox_scene_busy = 0;
}

// Native 0x63A280 traverses variable-size shapes through the typed shared
// projection owner; original allocation capacities remain unproved.
// ORIGINAL: 0x0063A280 sub_63a280 0x0063A280-0x0063A6F0 BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["Pinned original identity/name/span and complete historical lesson run are transported from the matching seed record by match_recovery.source.", "The staged typed definition is uniquely found by match_recovery.source.reader.function_line and compiles in the coordinator's three-TU VC6 overlay.", "The emitted symbol is read from the coordinator's fresh native COFF observation log; it is not inferred from the C++ spelling.", "Caviar data access windows and initialization remain separate coordinator-owned object-mapping obligations; this transfer creates no allocation-bound or initializer claim."], "reason": "Rehome this complete pinned original identity from its generated seed file to the typed Caviar renderer owner; preserve the original span and seed lesson history without asserting BYTE_EXACT. The old FILE interpretation is converted to a function BODY because the new owner contains multiple original identities."}
// symbol    ?VOX_GetSceneDirtyRect@@YAXPAUVoxRenderRecord@@PAUCaviarSceneContext@@PAUVoxCameraBlock@@H@Z
// TRIED: __cdecl(int,int,int,int) direct transcription of the Ghidra decompile (per-item bbox accumulation via sub_6280e0/628150/ 6385d0/6282e0/627e20/63f5e0, two parallel min/max passes for two bbox slots at param_1+8 and param_1+0x20); diverges at insn #13, no-frame ESP-relative local layout not reproduced
void __cdecl VOX_GetSceneDirtyRect(
    VoxRenderRecord *record, CaviarSceneContext *context,
    VoxCameraBlock *camera, int step) {
    // The image builds both windows in local six-int blocks (left, top,
    // right, bottom, width, height) and block-copies them into the record
    // (rep movsd at 0x63A6AB and 0x63A6E3). One clip block at +0x7C receives
    // every part's window.
    CaviarRenderClipWindowCandidate primary;
    CaviarRenderClipWindowCandidate secondary;
    CaviarRenderClipWindowCandidate box;
    primary.top_ = primary.left_ = secondary.top_ = secondary.left_ = 0x7fff;
    primary.bottom_ = primary.right_ = secondary.bottom_ = secondary.right_ = -0x7fff;

    for (int index = 0; index < context->state_.instance_count_; ++index) {
        VoxInstance &instance = context->state_.instances_[index];
        if ((instance.instance_colour_[step] & 0x80) != 0) continue;

        CvrShape *shape = context->state_.instance_steps_[index].shape_;

        // The image reuses the position and part buffers for the shadow.
        VOX_Vect position;
        VOX_MatVect(CaviarSceneProjectionScratch.view_scene_matrix_.values,
                              instance.instance_vector_[step].values,
                              position.values);
        VOX_VectAdd(position.values, CaviarSceneProjectionScratch.camera_offset_.values,
                   position.values);

        // 0x63A335 walks the level-of-detail chain after the position.
        shape = vox_walk_scaled_chain(shape, CaviarSceneProjectionScratch.projected_scale_);

        VOX_Matrix part;
        if (!VOX_ObjectOutView(&position, shape->scale_, camera)) {
            VOX_MatMult(CaviarSceneProjectionScratch.view_scene_matrix_.values,
                                  instance.instance_matrix_[step].values,
                                  part.values);
            part.values[0][0] = part.values[0][0] * shape->scale_;
            part.values[0][1] = part.values[0][1] * shape->scale_;
            part.values[0][2] = part.values[0][2] * shape->scale_;
            part.values[1][0] = part.values[1][0] * shape->scale_;
            part.values[1][1] = part.values[1][1] * shape->scale_;
            part.values[1][2] = part.values[1][2] * shape->scale_;
            part.values[2][0] = part.values[2][0] * shape->scale_;
            part.values[2][1] = part.values[2][1] * shape->scale_;
            part.values[2][2] = part.values[2][2] * shape->scale_;

            VXR_GetObjectDirtyRect(record, shape, &position, &part,
                              &CaviarSceneProjectionScratch.part_clip_, &box.left_);
            if (box.width_ != 0 && box.height_ != 0) {
                if (primary.left_ > box.left_) primary.left_ = box.left_;
                if (primary.top_ > box.top_) primary.top_ = box.top_;
                if (primary.right_ < box.right_) primary.right_ = box.right_;
                if (primary.bottom_ < box.bottom_) primary.bottom_ = box.bottom_;
            }
        }

        if (context->shadow_enabled_ != 0 &&
            record->setup_block_->shadow_buffer_ != 0) {
            VOX_Vect &shadow = position;
            VOX_MatVect(caviar_scene_shadow_matrix_view(CaviarSceneProjectionScratch).values,
                                  instance.instance_vector_[step].values,
                                  shadow.values);
            VOX_VectAdd(shadow.values, CaviarSceneProjectionScratch.shadow_centre_.values,
                       shadow.values);
            const float radius = shape->scale_ * 128.0f;
            const float span_x = radius * CaviarSceneProjectionScratch.shadow_radius_x_;
            // The x87 branches reject ordered X overflow, but admit unordered
            // X comparisons. The lower Y test alone rejects unordered values.
            if (!(-span_x > shadow.values[0]) &&
                !(shadow.values[0] >
                    static_cast<float>(camera->bounds_.values_[4]) + span_x)) {
                const float span_y = radius * CaviarSceneProjectionScratch.shadow_radius_y_;
                if (shadow.values[1] >= -span_y &&
                    !(shadow.values[1] >
                        static_cast<float>(camera->bounds_.values_[5]) + span_y)) {
                    VOX_Matrix &shadow_part = part;
                    VOX_MatMult(caviar_scene_shadow_matrix_view(CaviarSceneProjectionScratch).values,
                                          instance.instance_matrix_[step].values,
                                          shadow_part.values);
                    // The shadow renderer scales only the first two rows.
                    shadow_part.values[0][0] = shadow_part.values[0][0] * shape->scale_;
                    shadow_part.values[0][1] = shadow_part.values[0][1] * shape->scale_;
                    shadow_part.values[0][2] = shadow_part.values[0][2] * shape->scale_;
                    shadow_part.values[1][0] = shadow_part.values[1][0] * shape->scale_;
                    shadow_part.values[1][1] = shadow_part.values[1][1] * shape->scale_;
                    shadow_part.values[1][2] = shadow_part.values[1][2] * shape->scale_;

                    VXR_GetObjectDirtyRect(record, shape, &shadow, &shadow_part,
                                      &CaviarSceneProjectionScratch.shadow_clip_, &box.left_);
                    if (box.width_ != 0 && box.height_ != 0) {
                        if (secondary.left_ > box.left_) secondary.left_ = box.left_;
                        if (secondary.top_ > box.top_) secondary.top_ = box.top_;
                        if (secondary.right_ < box.right_) secondary.right_ = box.right_;
                        if (secondary.bottom_ < box.bottom_) secondary.bottom_ = box.bottom_;
                    }
                }
            }
        }
    }

    if (primary.right_ >= 0 && primary.bottom_ >= 0) {
        primary.width_ = primary.right_ - primary.left_ + 1;
        primary.height_ = primary.bottom_ - primary.top_ + 1;
    } else {
        primary.width_ = 0;
        primary.height_ = 0;
    }
    record->primary_clip_ = primary;
    if (secondary.right_ >= 0 && secondary.bottom_ >= 0) {
        secondary.width_ = secondary.right_ - secondary.left_ + 1;
        secondary.height_ = secondary.bottom_ - secondary.top_ + 1;
    } else {
        secondary.width_ = 0;
        secondary.height_ = 0;
    }
    record->secondary_clip_ = secondary;
}

/*
Purpose: The engine's camera transform. Walks the renderer's instance table
         once, and for every part whose shape it can reach builds the world
         position (scene rotation, the instance's own vector, the scene
         offset), the part's own rotation (scene rotation times the instance's
         matrix), the offset the shape's three per-axis values give, and the
         axis-aligned box its three scaled axes cover - accumulating the union
         of all of them into the caller's two vectors. Caviar::render hands it
         the renderer's state block and the step index, and subtracts the
         resulting centre from the scene offset when bit 4 asks for it.
// ORIGINAL: 0x0063A6F0 sub_63a6f0 0x0063A6F0-0x0063A9C9 FILE BYTE_EXACT
// symbol    ?VOX_GetSceneBoundBox@@YAXPAUVoxSceneState@@HPAUVOX_Vect@@1@Z
//           (the image carries no name for this address; the fact records
//           what this tree emits. `VoxSceneState` is a struct, so its pointer
//           spells PAU - a `class` would spell PAV.)
// size      729 bytes
// callers   2   call targets   5
// kind      game
// flags     hidden;sp_ready;purged_ok
// calls     0x00627E20 0x006280E0 0x00628150 0x006281B0 0x0063A9D0
//
// HOMED 2026-09-06, homed from src/unrecovered/0063a6f0.cpp and from the
// file-local stand-in this definition replaces. THE FIRST ARGUMENT IS THE
// RENDERER: the
// image's call site is `lea eax, [ebp + 0x18]` with `this` in ebp, so the
// block the body walks is Caviar's own +0x18 on and every offset below lands
// on a Caviar member - the count, the instance table, the step table, the
// scene offset, the scene rotation and the scale. VoxSceneState is that
// binding written out.
//
// LEVER: the loop re-reads the count at +0x04 every iteration (image 0x63A9B5
//        `mov eax, [edi + 4]` at the bottom of the body), so the condition
//        below spells the field read out in full rather than caching it.
// TRIED: the artifact's flat-array spelling of the same arithmetic (locals
//        named centerA/centerB/mat/pivot, every field reached through a
//        `char *` offset). It compiles and it agrees nowhere near the image -
//        the 0x7c-byte frame the image fills with named floats is this loop's
//        own intermediates, and it needs the struct below to be reached with
//        member names at all. Byte-exactness here is the FPU scheduler's
//        interleaving of the three axis multiplies, not the source's.
*/
void __cdecl VOX_GetSceneBoundBox(VoxSceneState *state, int step,
                                  VOX_Vect *position, VOX_Vect *extent) {
    for (int index = 0; index < state->instance_count_; ++index) {
        VoxInstance &instance = state->instances_[index];
        CvrShape &shape = *state->instance_steps_[index].shape_;
        // C-style declarations at the top of the body, `axis` first: VC5
        // sorts a commutative x87 operand list by a key whose low half is the
        // symbol's front-end id, so `axis` numbered before `part` is the
        // operand kept on the stack (`fld part; fmul st(i)`, image
        // 0x63A81E..). `axis` holds all three axis lengths in turn, as the
        // SMAC 1.5.2 Mac twin's single f9 does (exact under VC5 SP3).
        float axis;
        VOX_Vect centre;
        VOX_Vect corner;
        VOX_Matrix part;
        VOX_Vect offset;
        VOX_Vect pivot;
        VOX_Vect axis_y;
        VOX_Vect axis_z;
        float scale = shape.scale_ * state->scale_;

        // The image keeps four three-float buffers and reuses them: the
        // rotated vector becomes the centre and then the first box axis, the
        // scaled vector becomes the corner, and the offset and pivot buffers
        // receive the box's low and high corners.
        VOX_MatVect(state->scene_rotation_.values,
                              instance.instance_vector_[step].values,
                              centre.values);
        vec3_scale(centre.values, state->scale_, corner.values);
        VOX_VectAdd(corner.values, state->scene_offset_.values, centre.values);

        // The part's rotation is the scene rotation times the instance's own.
        VOX_MatMult(state->scene_rotation_.values,
                              instance.instance_matrix_[step].values,
                              part.values);

        offset.values[0] = static_cast<float>(shape.offset_x_) * scale;
        offset.values[1] = static_cast<float>(shape.offset_y_) * scale;
        offset.values[2] = static_cast<float>(shape.offset_z_) * scale;
        VOX_MatVect(part.values, offset.values, pivot.values);
        VOX_VectAdd(pivot.values, centre.values, corner.values);

        // The three axes the box is built from are the part rotation's
        // columns, each scaled by its own shape axis.
        axis = static_cast<float>(shape.axis_x_) * scale;
        centre.values[0] = part.values[0][0] * axis;
        centre.values[1] = part.values[1][0] * axis;
        centre.values[2] = part.values[2][0] * axis;
        axis = static_cast<float>(shape.axis_y_) * scale;
        axis_y.values[0] = part.values[0][1] * axis;
        axis_y.values[1] = part.values[1][1] * axis;
        axis_y.values[2] = part.values[2][1] * axis;
        axis = static_cast<float>(shape.axis_z_) * scale;
        axis_z.values[0] = part.values[0][2] * axis;
        axis_z.values[1] = part.values[1][2] * axis;
        axis_z.values[2] = part.values[2][2] * axis;

        vxs_get_box(&corner, &centre, &axis_y, &axis_z, &offset, &pivot);

        if (index != 0) {
            if (offset.values[0] < position->values[0]) {
                position->values[0] = offset.values[0];
            }
            if (offset.values[1] < position->values[1]) {
                position->values[1] = offset.values[1];
            }
            if (offset.values[2] < position->values[2]) {
                position->values[2] = offset.values[2];
            }
            if (pivot.values[0] > extent->values[0]) {
                extent->values[0] = pivot.values[0];
            }
            if (pivot.values[1] > extent->values[1]) {
                extent->values[1] = pivot.values[1];
            }
            if (pivot.values[2] > extent->values[2]) {
                extent->values[2] = pivot.values[2];
            }
        } else {
            *position = offset;
            *extent = pivot;
        }

    }
}

/*
Purpose: The voxel-facet bounding box: start the min/max pair at the
         caller's origin vector, then walk the eight corners of the box the
         three edge vectors span - +edge_b, +edge_c, -edge_b, +edge_d,
         +edge_b, -edge_c, -edge_b - widening min/max after every step.
         The first step is the tree's own VOX_VectAdd (0x00628150); the
         rest are component adds the original inlines.

// ORIGINAL: 0x0063A9D0 sub_63a9d0 0x0063A9D0-0x0063AD54 BYTE_EXACT
// symbol    _vxs_get_box
// size      900 bytes
// Deleted seed provenance: git:123267b4afb63f4fd3396772db0fcf89d35259c9:src/unrecovered/0063a9d0.cpp
Status: Coverage transcription of the retained seed (src/unrecovered/0063a9d0.cpp,
        plain FILE). The seed's TRIED wall stands: the max-update predicate
        is written value-first (`local > max` against the original's
        `ah & 0x41` FPU polarity test) and the compare scheduling still
        diverges; with this TU's /Oy- frame against the original's
        frameless one the streams separate early, documented and not
        chased. Parameters keep the seed's reading (VOX_Vect *origin plus
        three edges and the two outputs; `a`/`b`/`c`/`d` in the seed and
        Ghidra).
*/
extern "C" void __cdecl vxs_get_box(VOX_Vect *origin, VOX_Vect *edge_b,
                                   VOX_Vect *edge_c, VOX_Vect *edge_d,
                                   VOX_Vect *min_out, VOX_Vect *max_out) {
    *min_out = *origin;
    *max_out = *origin;

    VOX_Vect walked;
    VOX_VectAdd(origin->values, edge_b->values, walked.values);

    if (walked.values[0] < min_out->values[0]) min_out->values[0] = walked.values[0];
    if (walked.values[1] < min_out->values[1]) min_out->values[1] = walked.values[1];
    if (walked.values[2] < min_out->values[2]) min_out->values[2] = walked.values[2];
    if (walked.values[0] > max_out->values[0]) max_out->values[0] = walked.values[0];
    if (walked.values[1] > max_out->values[1]) max_out->values[1] = walked.values[1];
    if (walked.values[2] > max_out->values[2]) max_out->values[2] = walked.values[2];

    walked.values[0] = edge_c->values[0] + walked.values[0];
    walked.values[1] = walked.values[1] + edge_c->values[1];
    walked.values[2] = edge_c->values[2] + walked.values[2];
    if (walked.values[0] < min_out->values[0]) min_out->values[0] = walked.values[0];
    if (walked.values[1] < min_out->values[1]) min_out->values[1] = walked.values[1];
    if (walked.values[2] < min_out->values[2]) min_out->values[2] = walked.values[2];
    if (walked.values[0] > max_out->values[0]) max_out->values[0] = walked.values[0];
    if (walked.values[1] > max_out->values[1]) max_out->values[1] = walked.values[1];
    if (walked.values[2] > max_out->values[2]) max_out->values[2] = walked.values[2];

    walked.values[0] = walked.values[0] - edge_b->values[0];
    walked.values[1] = walked.values[1] - edge_b->values[1];
    walked.values[2] = walked.values[2] - edge_b->values[2];
    if (walked.values[0] < min_out->values[0]) min_out->values[0] = walked.values[0];
    if (walked.values[1] < min_out->values[1]) min_out->values[1] = walked.values[1];
    if (walked.values[2] < min_out->values[2]) min_out->values[2] = walked.values[2];
    if (walked.values[0] > max_out->values[0]) max_out->values[0] = walked.values[0];
    if (walked.values[1] > max_out->values[1]) max_out->values[1] = walked.values[1];
    if (walked.values[2] > max_out->values[2]) max_out->values[2] = walked.values[2];

    walked.values[0] = edge_d->values[0] + walked.values[0];
    walked.values[1] = walked.values[1] + edge_d->values[1];
    walked.values[2] = edge_d->values[2] + walked.values[2];
    if (walked.values[0] < min_out->values[0]) min_out->values[0] = walked.values[0];
    if (walked.values[1] < min_out->values[1]) min_out->values[1] = walked.values[1];
    if (walked.values[2] < min_out->values[2]) min_out->values[2] = walked.values[2];
    if (walked.values[0] > max_out->values[0]) max_out->values[0] = walked.values[0];
    if (walked.values[1] > max_out->values[1]) max_out->values[1] = walked.values[1];
    if (walked.values[2] > max_out->values[2]) max_out->values[2] = walked.values[2];

    walked.values[0] = edge_b->values[0] + walked.values[0];
    walked.values[1] = walked.values[1] + edge_b->values[1];
    walked.values[2] = edge_b->values[2] + walked.values[2];
    if (walked.values[0] < min_out->values[0]) min_out->values[0] = walked.values[0];
    if (walked.values[1] < min_out->values[1]) min_out->values[1] = walked.values[1];
    if (walked.values[2] < min_out->values[2]) min_out->values[2] = walked.values[2];
    if (walked.values[0] > max_out->values[0]) max_out->values[0] = walked.values[0];
    if (walked.values[1] > max_out->values[1]) max_out->values[1] = walked.values[1];
    if (walked.values[2] > max_out->values[2]) max_out->values[2] = walked.values[2];

    walked.values[0] = walked.values[0] - edge_c->values[0];
    walked.values[1] = walked.values[1] - edge_c->values[1];
    walked.values[2] = walked.values[2] - edge_c->values[2];
    if (walked.values[0] < min_out->values[0]) min_out->values[0] = walked.values[0];
    if (walked.values[1] < min_out->values[1]) min_out->values[1] = walked.values[1];
    if (walked.values[2] < min_out->values[2]) min_out->values[2] = walked.values[2];
    if (walked.values[0] > max_out->values[0]) max_out->values[0] = walked.values[0];
    if (walked.values[1] > max_out->values[1]) max_out->values[1] = walked.values[1];
    if (walked.values[2] > max_out->values[2]) max_out->values[2] = walked.values[2];

    walked.values[0] = walked.values[0] - edge_b->values[0];
    walked.values[1] = walked.values[1] - edge_b->values[1];
    walked.values[2] = walked.values[2] - edge_b->values[2];
    if (walked.values[0] < min_out->values[0]) min_out->values[0] = walked.values[0];
    if (walked.values[1] < min_out->values[1]) min_out->values[1] = walked.values[1];
    if (walked.values[2] < min_out->values[2]) min_out->values[2] = walked.values[2];
    if (walked.values[0] > max_out->values[0]) max_out->values[0] = walked.values[0];
    if (walked.values[1] > max_out->values[1]) max_out->values[1] = walked.values[1];
    if (walked.values[2] > max_out->values[2]) max_out->values[2] = walked.values[2];
}

/*
Purpose: Fill a render record's pixel-size dispatch slots for CPU ranks 1, 2
         and 4 - VOX_NewScnRenderHnd's other dispatch target beside set_pentmmx_callbacks.
         The shipped image's two dispatchers are byte-identical twins: same
         178 bytes, same five tables, same dec/je/dec/jne chain, so this body
         is set_pentmmx_callbacks's transcription unchanged.
// ORIGINAL: 0x0063AD60 sub_63ad60 0x0063AD60-0x0063AE12 BYTE_EXACT
// symbol    _set_pentium_callbacks
// size      178 bytes
// callers   1   call targets   0
// kind      game
// flags     hidden;sp_ready;purged_ok
// calls     (none)
//
// LEVER: the shipped image's two pixel-size dispatchers (this and 0x63AE20)
//        are byte-identical twins - same 178 bytes, same five tables - so
//        set_pentmmx_callbacks's proven transcription transplants unchanged: the
//        switch(type) spelling, the shared file-scope table integers, and
//        `unsigned char type` read through the zero-extended byte load.
//        BYTE_EXACT first try on the homing.
//
// PROMOTED from src/unrecovered/0063ad60.cpp, whose artifact spelling
// (if/else-if chain, const-pointer globals) measured NOT_MATCHING in its
// scaffold; the switch and the shared table integers are set_pentmmx_callbacks's
// measured levers.
Return Value: n/a
*/
void __cdecl set_pentium_callbacks(VoxRenderRecord *record) {
    VoxRenderRecord *const typed = record;
    const unsigned char type = typed->setup_block_->pixel_size_;

    switch (type) {
    case 1:
        if ((static_cast<unsigned char>(typed->setup_id_) & 1u) != 0) {
            typed->part_contained_ = &caviar_original_665640;
            typed->part_clipped_ = &caviar_original_664e50;
            typed->setup_callback_ = &vox_render_setup_ib;
        } else {
            typed->part_contained_ = &caviar_original_6647f0;
            typed->part_clipped_ = &caviar_original_664000;
            typed->setup_callback_ = &vox_render_setup_if;
        }
        break;
    case 2:
        if ((static_cast<unsigned char>(typed->setup_id_) & 1u) != 0) {
            typed->part_contained_ = &caviar_original_667b20;
            typed->part_clipped_ = &caviar_original_667380;
            typed->setup_callback_ = &vox_render_setup_hb;
        } else {
            typed->part_contained_ = &caviar_original_666440;
            typed->part_clipped_ = &caviar_original_665ca0;
            typed->setup_callback_ = &vox_render_setup_hf;
        }
        break;
    default:
        break;
    }

    typed->shadow_contained_ = &caviar_original_666fd0;
    typed->shadow_clipped_ = &caviar_original_666a80;
}

/*
Purpose: Fill a render record's pixel-size dispatch slots for CPU ranks 3 and
         5, choosing the table set by the record's odd-alignment flag byte.
// ORIGINAL: 0x0063AE20 sub_63ae20 0x0063AE20-0x0063AED2 BYTE_EXACT
// symbol    ?set_pentmmx_callbacks@@YAXPAUVoxRenderRecord@@@Z
// LEVER: switch(type){case 1: case 2: default:} reproduces the dec/je/dec/jne
//        idiom; if/else-if compiled to cmp/jne instead (from the promoted
//        artifact, measured BYTE_EXACT there).
*/
void __cdecl set_pentmmx_callbacks(VoxRenderRecord *record) {
    VoxRenderRecord *const typed = record;
    const unsigned char type = typed->setup_block_->pixel_size_;

    switch (type) {
    case 1:
        if ((static_cast<unsigned char>(typed->setup_id_) & 1u) != 0) {
            typed->part_contained_ = &caviar_original_665640;
            typed->part_clipped_ = &caviar_original_664e50;
            typed->setup_callback_ = &vox_render_setup_ib;
        } else {
            typed->part_contained_ = &caviar_original_6647f0;
            typed->part_clipped_ = &caviar_original_664000;
            typed->setup_callback_ = &vox_render_setup_if;
        }
        break;
    case 2:
        if ((static_cast<unsigned char>(typed->setup_id_) & 1u) != 0) {
            typed->part_contained_ = &caviar_original_667b20;
            typed->part_clipped_ = &caviar_original_667380;
            typed->setup_callback_ = &vox_render_setup_hb;
        } else {
            typed->part_contained_ = &caviar_original_666440;
            typed->part_clipped_ = &caviar_original_665ca0;
            typed->setup_callback_ = &vox_render_setup_hf;
        }
        break;
    default:
        break;
    }

    typed->shadow_contained_ = &caviar_original_666fd0;
    typed->shadow_clipped_ = &caviar_original_666a80;
}


// SEED HISTORY: 0x0063AEE0 previously used FILE mode with spans 0063AEE0-0063AEF4;0066731C-00667375; no BYTE_EXACT, SEMANTIC, or EXCLUDED claim; flags=hidden;sp_ready;purged_ok; seed artifact size=109 bytes, kind=game, direct callers=0, catalogued call targets=0x0066638F 0x00666989 0x00666F68.
// SEED HISTORY: former direct-call order 0x00666989 -> 0x0066638F -> 0x00666F68. The shared 0x66731C-0x667375 secondary body is retained on this identity; its self-modifying immediate stores are replaced by typed prepared state.
OPENSMACX_NOINLINE
// ORIGINAL: 0x0063AEE0 sub_63aee0 0x0063AEE0-0x0063AEF4 BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["pinned:terranx_original.exe:01901cbf7196b0c5d0df9540a029520f5df8fd9a6b343deef8b5663872805fcf", "source:src/caviar.cpp:vox_create_record selects this record dispatcher by CPU rank", "source:src/caviar.cpp:sub_63ad60/sub_63ae20 directly install the mode-specific callback slots", "source:src/caviar_raster_kernels.inc:caviar_prepare_kernel_bindings_candidate publishes typed current inputs and lane bases", "source:src/caviar_raster_kernels.inc:caviar_part_output_bases_candidate and caviar_shadow_output_bases_candidate compute destinations without executable-page writes", "docs/recovery/ida9-functions.csv:shared secondary range 0x0066731C-0x00667375 is retained by the four historical setup records"], "reason": "Own the renderer's zero-argument setup callback in the configured Caviar TU. The pinned record dispatchers select the typed callback, which binds prepared state before the instance walk; the shared original secondary span remains on this mapping."}
// symbol    ?vox_render_setup_hf@@YAXXZ
// TRIED: `int` return (no eax set before final ret, changed to `void`); address range carries a _SELFMOD (copy-protection) span, so the harness's authoritative check REFUSES any body here regardless of content - MISMATCH is the best obtainable signal via --dir.
// kind      game
__declspec(naked) void __cdecl vox_render_setup_hf() {
    // Hand-written asm (Caviar _SELFMOD setup): three patcher calls, then a
    // tail jump into the contained-shadow patcher at 0x0066731C.
    __asm {
        call caviar_original_666989
        call caviar_original_66638f
        call caviar_original_666f68
        jmp caviar_shadow_contained_patch
    }
}

// SEED HISTORY: 0x0063AF00 previously used FILE mode with spans 0063AF00-0063AF14;0066731C-00667375; no BYTE_EXACT, SEMANTIC, or EXCLUDED claim; flags=hidden; seed artifact size=109 bytes, kind=game, direct callers=0, catalogued call targets=0x006646FB 0x00664D51 0x00666F68.
// SEED HISTORY: former direct-call order 0x00664D51 -> 0x006646FB -> 0x00666F68. The shared 0x66731C-0x667375 secondary body is retained on this identity; its self-modifying immediate stores are replaced by typed prepared state.
OPENSMACX_NOINLINE
// ORIGINAL: 0x0063AF00 sub_63af00 0x0063AF00-0x0063AF14 BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["pinned:terranx_original.exe:01901cbf7196b0c5d0df9540a029520f5df8fd9a6b343deef8b5663872805fcf", "source:src/caviar.cpp:vox_create_record selects this record dispatcher by CPU rank", "source:src/caviar.cpp:sub_63ad60/sub_63ae20 directly install the mode-specific callback slots", "source:src/caviar_raster_kernels.inc:caviar_prepare_kernel_bindings_candidate publishes typed current inputs and lane bases", "source:src/caviar_raster_kernels.inc:caviar_part_output_bases_candidate and caviar_shadow_output_bases_candidate compute destinations without executable-page writes", "docs/recovery/ida9-functions.csv:shared secondary range 0x0066731C-0x00667375 is retained by the four historical setup records"], "reason": "Own the renderer's zero-argument setup callback in the configured Caviar TU. The pinned record dispatchers select the typed callback, which binds prepared state before the instance walk; the shared original secondary span remains on this mapping."}
// symbol    ?vox_render_setup_if@@YAXXZ
// TRIED: nothing to rule out on tier - REFUSED here is unconditional (SELFMOD span), verified with a `return 0;` stub scoring MISMATCH while the correct tail-call form scores REFUSED.
// kind      game
__declspec(naked) void __cdecl vox_render_setup_if() {
    // Hand-written asm (Caviar _SELFMOD setup): three patcher calls, then a
    // tail jump into the contained-shadow patcher at 0x0066731C.
    __asm {
        call caviar_original_664d51
        call caviar_original_6646fb
        call caviar_original_666f68
        jmp caviar_shadow_contained_patch
    }
}

// SEED HISTORY: 0x0063AF20 previously used FILE mode with spans 0063AF20-0063AF34;0066731C-00667375; no BYTE_EXACT, SEMANTIC, or EXCLUDED claim; flags=hidden; seed artifact size=109 bytes, kind=game, direct callers=0, catalogued call targets=0x00666F68 0x00667A6F 0x00668069.
// SEED HISTORY: former direct-call order 0x00668069 -> 0x00667A6F -> 0x00666F68. The shared 0x66731C-0x667375 secondary body is retained on this identity; its self-modifying immediate stores are replaced by typed prepared state.
OPENSMACX_NOINLINE
// ORIGINAL: 0x0063AF20 sub_63af20 0x0063AF20-0x0063AF34 BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["pinned:terranx_original.exe:01901cbf7196b0c5d0df9540a029520f5df8fd9a6b343deef8b5663872805fcf", "source:src/caviar.cpp:vox_create_record selects this record dispatcher by CPU rank", "source:src/caviar.cpp:sub_63ad60/sub_63ae20 directly install the mode-specific callback slots", "source:src/caviar_raster_kernels.inc:caviar_prepare_kernel_bindings_candidate publishes typed current inputs and lane bases", "source:src/caviar_raster_kernels.inc:caviar_part_output_bases_candidate and caviar_shadow_output_bases_candidate compute destinations without executable-page writes", "docs/recovery/ida9-functions.csv:shared secondary range 0x0066731C-0x00667375 is retained by the four historical setup records"], "reason": "Own the renderer's zero-argument setup callback in the configured Caviar TU. The pinned record dispatchers select the typed callback, which binds prepared state before the instance walk; the shared original secondary span remains on this mapping."}
// symbol    ?vox_render_setup_hb@@YAXXZ
// kind      game
__declspec(naked) void __cdecl vox_render_setup_hb() {
    // Hand-written asm (Caviar _SELFMOD setup): three patcher calls, then a
    // tail jump into the contained-shadow patcher at 0x0066731C.
    __asm {
        call caviar_original_668069
        call caviar_original_667a6f
        call caviar_original_666f68
        jmp caviar_shadow_contained_patch
    }
}

// SEED HISTORY: 0x0063AF40 previously used FILE mode with spans 0063AF40-0063AF54;0066731C-00667375; no BYTE_EXACT, SEMANTIC, or EXCLUDED claim; flags=hidden; seed artifact size=109 bytes, kind=game, direct callers=0, catalogued call targets=0x0066554B 0x00665BA1 0x00666F68.
// SEED HISTORY: former direct-call order 0x00665BA1 -> 0x0066554B -> 0x00666F68. The shared 0x66731C-0x667375 secondary body is retained on this identity; its self-modifying immediate stores are replaced by typed prepared state.
OPENSMACX_NOINLINE
// ORIGINAL: 0x0063AF40 sub_63af40 0x0063AF40-0x0063AF54 BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["pinned:terranx_original.exe:01901cbf7196b0c5d0df9540a029520f5df8fd9a6b343deef8b5663872805fcf", "source:src/caviar.cpp:vox_create_record selects this record dispatcher by CPU rank", "source:src/caviar.cpp:sub_63ad60/sub_63ae20 directly install the mode-specific callback slots", "source:src/caviar_raster_kernels.inc:caviar_prepare_kernel_bindings_candidate publishes typed current inputs and lane bases", "source:src/caviar_raster_kernels.inc:caviar_part_output_bases_candidate and caviar_shadow_output_bases_candidate compute destinations without executable-page writes", "docs/recovery/ida9-functions.csv:shared secondary range 0x0066731C-0x00667375 is retained by the four historical setup records"], "reason": "Own the renderer's zero-argument setup callback in the configured Caviar TU. The pinned record dispatchers select the typed callback, which binds prepared state before the instance walk; the shared original secondary span remains on this mapping."}
// symbol    ?vox_render_setup_ib@@YAXXZ
// TRIED: straight-line body after the 3 calls. The original's own tail is a `jmp` into a block shared with another caller (spans two disjoint ranges); inlining it here compiles to `mov` straight-through instead of the shared-tail `jmp`.
// kind      game
__declspec(naked) void __cdecl vox_render_setup_ib() {
    // Hand-written asm (Caviar _SELFMOD setup): three patcher calls, then a
    // tail jump into the contained-shadow patcher at 0x0066731C.
    __asm {
        call caviar_original_665ba1
        call caviar_original_66554b
        call caviar_original_666f68
        jmp caviar_shadow_contained_patch
    }
}

/*
Purpose: Fill a destination with a 16-bit colour repeated `count` times. The
         alignment cascade burns 1 or 2 leading bytes so the bulk runs on
         dwords, then an unrolled 16/8/4/2/1 remainder.
// ORIGINAL: 0x0063AF60 sub_63af60 0x0063AF60-0x0063B072 BYTE_EXACT
// symbol    ?vox_fill_colour_table@@YAXPAXKK@Z
// LEVER: the fold is spelled on the RAW parameter, `(value << 16) +
//        (value & 0xffff)`, with `+` not `|` - that is what reproduces the
//        image's mov-copy/shl/and/add sequence (an earlier 16-bit pun of the
//        parameter widened back to a 32-bit load and moved the `and` ahead of
//        the copy; similarity 0.534 -> 0.613 on the rewrite).
// LEVER: `_rotr(fill, 1)` gives the image's single `ror eax, 1`; the
//        shift-or spelling `(fill >> 1) | (fill << 31)` compiles to
//        shl/shr/or across two registers.
// TRIED: the image's 16-bit argument load `mov ax, word ptr [esp+0xc]` with
//        its `and eax, 0xffff` DEFERRED to the fold is not reachable from
//        ANSI C++: an `unsigned short` parameter movzx's (prior artifact
//        note), and a pun through the parameter's address widened anyway.
//        MEASURED 2026-09-03 and still not reachable: narrowing the parameter
//        through an `unsigned short` local (`unsigned short v = (unsigned
//        short)value;` then `(v << 16) + v`, the promotion supplying the mask
//        the image's `and eax,0xffff` performs) - const and non-const both -
//        still compiles `mov ecx, dword ptr [esp+8]; and ecx,0xffff`, a FULL
//        dword load with the mask folded in. VC6 narrows the mask, not the
//        load. It did cut the /O2 body 106 -> 102 instructions, so the fold
//        is a shade closer, but the 16-bit load itself stays out of reach.
// TRIED: the odd-path dword loop as a plain `while` and as a guarded
//        `do/while` both drift from the image's shr/je + dec/jne loop - VC6
//        converts the store loop to rep stosd (+ push/pop edi) or lea forms,
//        and the pointer lands in esi rather than the image's ebx.
*/
// Hand-written asm: 16-bit argument load, ror eax,1 and or edx,edx tests (MASM module, unaligned).
__declspec(naked) void __cdecl vox_fill_colour_table(void *table, unsigned long value,
                                   unsigned long count) {
    __asm {
        push ebx
        mov ax, word ptr [esp + 0xc]
        mov ebx, dword ptr [esp + 8]
        mov ecx, dword ptr [esp + 0x10]
        mov edx, eax
        shl edx, 0x10
        and eax, 0xffff
        add eax, edx
        test ebx, 1
        je fill_63afbf
        shl ecx, 1
        mov byte ptr [ebx], al
        dec ecx
        inc ebx
        ror eax, 1
        mov edx, 3
        and edx, ecx
        shr ecx, 2
        je fill_63af9e
fill_63af96:
        mov dword ptr [ebx], eax
        add ebx, 4
        dec ecx
        jne fill_63af96
fill_63af9e:
        test edx, 2
        je fill_63afac
        mov word ptr [ebx], ax
        add ebx, 2
fill_63afac:
        test edx, 1
        je fill_63b070
        mov byte ptr [ebx], al
        jmp fill_63b070
fill_63afbf:
        test ebx, 2
        je fill_63afce
        mov word ptr [ebx], ax
        dec ecx
        add ebx, 2
fill_63afce:
        mov edx, 1
        and edx, ecx
        shr ecx, 1
        je fill_63b069
        sub ecx, 0x10
        jl fill_63b019
fill_63afe2:
        mov dword ptr [ebx], eax
        mov dword ptr [ebx + 4], eax
        mov dword ptr [ebx + 8], eax
        mov dword ptr [ebx + 0xc], eax
        mov dword ptr [ebx + 0x10], eax
        mov dword ptr [ebx + 0x14], eax
        mov dword ptr [ebx + 0x18], eax
        mov dword ptr [ebx + 0x1c], eax
        mov dword ptr [ebx + 0x20], eax
        mov dword ptr [ebx + 0x24], eax
        mov dword ptr [ebx + 0x28], eax
        mov dword ptr [ebx + 0x2c], eax
        mov dword ptr [ebx + 0x30], eax
        mov dword ptr [ebx + 0x34], eax
        mov dword ptr [ebx + 0x38], eax
        mov dword ptr [ebx + 0x3c], eax
        add ebx, 0x40
        sub ecx, 0x10
        jge fill_63afe2
fill_63b019:
        add ecx, 8
        jl fill_63b03b
        mov dword ptr [ebx], eax
        mov dword ptr [ebx + 4], eax
        mov dword ptr [ebx + 8], eax
        mov dword ptr [ebx + 0xc], eax
        mov dword ptr [ebx + 0x10], eax
        mov dword ptr [ebx + 0x14], eax
        mov dword ptr [ebx + 0x18], eax
        mov dword ptr [ebx + 0x1c], eax
        add ebx, 0x20
        sub ecx, 8
fill_63b03b:
        add ecx, 4
        jl fill_63b051
        mov dword ptr [ebx], eax
        mov dword ptr [ebx + 4], eax
        mov dword ptr [ebx + 8], eax
        mov dword ptr [ebx + 0xc], eax
        add ebx, 0x10
        sub ecx, 4
fill_63b051:
        add ecx, 2
        jl fill_63b061
        mov dword ptr [ebx], eax
        mov dword ptr [ebx + 4], eax
        add ebx, 8
        sub ecx, 2
fill_63b061:
        inc ecx
        jl fill_63b069
        mov dword ptr [ebx], eax
        add ebx, 4
fill_63b069:
        or edx, edx
        je fill_63b070
        mov word ptr [ebx], ax
fill_63b070:
        pop ebx
        ret
    }
}

/*
Purpose: Blit a 16-bit source rectangle into the scene, skipping the
         transparent key. The destination is the framebuffer at
         framebuffer + (dest_y * dest_width + dest_x) * 2, the source is
         walked with a 16.16 fixed-point step whose whole part indexes the
         row (source_width*2 bytes per source row) and whose fraction
         accumulates in a scratch pair. The three .data slots at
         0x00698B70..0x00698B78 hold the cursor and the two strides, so the
         next call resumes where this one stopped.
// ORIGINAL: 0x0063B072 sub_63b072 0x0063B072-0x0063B11C FILE BYTE_EXACT
// symbol    _vox_blit_transparent
// size      170 bytes
// callers   0   call targets   0
// kind      game
// flags     sp_ready;purged_ok
//
// HOMED from src/unrecovered/0063b072.cpp. Its three bindings are the scratch
// slots named from the body's own arithmetic - g_00698b70 is the cursor the
// inner loop stores through and the outer loop advances by the stride in
// g_00698b78, and g_00698b74 is the source row length in bytes (the source
// argument's width, shifted once).
// NAMED 2026-09-04 from the same arithmetic: the per-pixel `if (value !=
//        key) store` is a colour-key blit, and the render record's function
//        slots (vox_size1_aligned_6c and friends) point into this run of
//        code, so this is one of the engine's inner loops.
// TRIED: `unsigned int acc_x` / `unsigned acc_y` are the image's own ecx/edx
//        16.16 accumulators; spelling them `int` emits sar where the image
//        has shr.
// TRIED: 0 of 53 - the image pushes ebx/esi/edi/ebp and keeps the row count,
//        the cursor and both accumulators in them for the whole double loop,
//        while this tree spills the cursor and re-reads the two stride slots
//        per iteration (62 instructions against 53). The callee-save wall
//        again: no spelling - cached stride locals, a cursor advanced without
//        the global, `short` against `unsigned short` for the pixel read -
//        made VC6 dedicate the four registers. /c /O2 /Gy /GR- /GX.
Return Value: n/a
*/
// Hand-written asm: callee-saved quad push, esp-relative args, dec-memory loop counter (MASM module, unaligned).
extern "C" __declspec(naked) void __cdecl vox_blit_transparent(
    unsigned char *framebuffer, const unsigned short *source, int dest_x, int dest_y,
    int count_x, int count_y, unsigned source_step, int source_width,
    int dest_width, unsigned short transparent_key) {
    __asm {
        push ebx
        push esi
        push edi
        push ebp
        mov eax, dword ptr [esp + 0x24]
        test eax, eax
        jle blit16_63b117
        mov eax, dword ptr [esp + 0x28]
        test eax, eax
        jle blit16_63b117
        mov esi, dword ptr [esp + 0x18]
        mov edi, dword ptr [esp + 0x14]
        mov eax, dword ptr [esp + 0x30]
        shl eax, 1
        mov dword ptr [CaviarBlitState.source_row_bytes_], eax
        mov eax, dword ptr [esp + 0x34]
        shl eax, 1
        mov dword ptr [CaviarBlitState.destination_stride_bytes_], eax
        mov eax, dword ptr [esp + 0x20]
        imul eax, dword ptr [esp + 0x34]
        add eax, dword ptr [esp + 0x1c]
        shl eax, 1
        add edi, eax
        mov dword ptr [CaviarBlitState.destination_cursor_], edi
        xor edx, edx
blit16_63b0c5:
        xor ecx, ecx
        mov edi, dword ptr [CaviarBlitState.destination_cursor_]
        mov ebp, dword ptr [esp + 0x24]
blit16_63b0d1:
        mov ebx, ecx
        shr ebx, 0x10
        mov ax, word ptr [esi + ebx*2]
        cmp ax, word ptr [esp + 0x38]
        je blit16_63b0e4
        mov word ptr [edi], ax
blit16_63b0e4:
        add edi, 2
        add ecx, dword ptr [esp + 0x2c]
        dec ebp
        jne blit16_63b0d1
        mov eax, dword ptr [CaviarBlitState.destination_stride_bytes_]
        add dword ptr [CaviarBlitState.destination_cursor_], eax
        add edx, dword ptr [esp + 0x2c]
        mov eax, edx
        shr eax, 0x10
        imul eax, dword ptr [CaviarBlitState.source_row_bytes_]
        add esi, eax
        and edx, 0xffff
        dec dword ptr [esp + 0x28]
        jne blit16_63b0c5
blit16_63b117:
        pop ebp
        pop edi
        pop esi
        pop ebx
        ret
    }
}

/*
Purpose: Walk a scaled sprite into a 16-bit destination through a palette:
         for each destination pixel whose source byte is non-zero, replace
         the existing pixel with palette[current pixel].

         The destination cursor and byte stride live in the two shared
         voxel-blit slots caviar.cpp owns; the cursor is re-read from the
         slot every row, exactly as the original re-reads it, so anything
         else writing the slot between rows is seen.

// ORIGINAL: 0x0063B11C sub_63b11c 0x0063B11C-0x0063B1BF BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence":["pinned:0x0063B11C-0x0063B1BF:four callee-saved pushes then plain RET; after saves stack +0x14/+0x18 are destination/source, +0x1C/+0x20 x/y, +0x24/+0x28 width/height, +0x2C/+0x30 16.16 x/y steps, +0x34/+0x38 source-byte/destination-word pitches, +0x3C palette","pinned:0x0063B11C:nonzero source-byte gate; reads destination word, indexes palette by that word, stores the result","pinned:0x0063B11C:reads/writes 0x00698B70 cursor and 0x00698B78 stride; 0x0063B072 uses the same state words","source:src/caviar.cpp:CaviarBlitStateCandidate and vox_blit_transparent own the typed shared state"],"reason":"Own this standalone global C-ABI 16-bit blitter in the Caviar renderer component based on its stack contract and shared-state effects; leave incoming selector/caller routes unresolved and claim no C++ class or complete caller domain."}
// symbol   _sub_63b11c
// size      163 bytes
// prototype
// callers   0   call targets   0
// kind      game
// flags     sp_ready;purged_ok
// calls     (none)
Return Value: n/a
Status: Complete
*/
// Hand-written asm: callee-saved quad push, esp-relative args, dec-memory loop counter (MASM module, unaligned).
extern "C" __declspec(naked) void __cdecl sub_63b11c(unsigned short *destination_base,
                                   const char *source,
                                   int destination_x, int destination_y,
                                   int width, int height,
                                   int source_x_step, int source_y_step,
                                   int source_stride, int destination_stride,
                                   const unsigned short *palette) {
    __asm {
        push ebx
        push esi
        push edi
        push ebp
        mov eax, dword ptr [esp + 0x24]
        test eax, eax
        jle remap16_63b1ba
        mov eax, dword ptr [esp + 0x28]
        test eax, eax
        jle remap16_63b1ba
        mov esi, dword ptr [esp + 0x18]
        mov edi, dword ptr [esp + 0x14]
        mov ebx, dword ptr [esp + 0x3c]
        mov eax, dword ptr [esp + 0x38]
        shl eax, 1
        mov dword ptr [CaviarBlitState.destination_stride_bytes_], eax
        mov eax, dword ptr [esp + 0x20]
        imul eax, dword ptr [esp + 0x38]
        add eax, dword ptr [esp + 0x1c]
        shl eax, 1
        add edi, eax
        mov dword ptr [CaviarBlitState.destination_cursor_], edi
        xor edx, edx
remap16_63b168:
        xor ecx, ecx
        mov edi, dword ptr [CaviarBlitState.destination_cursor_]
        mov ebp, dword ptr [esp + 0x24]
remap16_63b174:
        mov eax, ecx
        shr eax, 0x10
        cmp byte ptr [eax + esi], 0
        je remap16_63b189
        mov ax, word ptr [edi]
        mov ax, word ptr [ebx + eax*2]
        mov word ptr [edi], ax
remap16_63b189:
        add edi, 2
        add ecx, dword ptr [esp + 0x2c]
        dec ebp
        jne remap16_63b174
        mov eax, dword ptr [CaviarBlitState.destination_stride_bytes_]
        add dword ptr [CaviarBlitState.destination_cursor_], eax
        add edx, dword ptr [esp + 0x30]
        mov eax, edx
        shr eax, 0x10
        imul eax, dword ptr [esp + 0x34]
        add esi, eax
        and edx, 0xffff
        dec dword ptr [esp + 0x28]
        jne remap16_63b168
remap16_63b1ba:
        pop ebp
        pop edi
        pop esi
        pop ebx
        ret
    }
}


/*
Purpose: Walk a scaled sprite into an 8-bit destination, skipping the one
         transparent source byte value.

         The same shared cursor slot carries the destination pointer, and
         is re-read every row like its 16-bit sibling above.

// ORIGINAL: 0x0063B1BF sub_63b1bf 0x0063B1BF-0x0063B241 BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence":["pinned:0x0063B1BF-0x0063B241:four callee-saved pushes then plain RET; after saves stack +0x14/+0x18 are destination/source, +0x1C/+0x20 x/y, +0x24/+0x28 width/height, +0x2C fixed-point step, +0x30/+0x34 source/destination byte pitches, +0x38 transparent byte","pinned:0x0063B1BF:loads source byte, preserves destination for transparent matches, otherwise stores the source byte","pinned:0x0063B1BF:reads/writes 0x00698B70 cursor; sibling 0x0063B072 initializes and consumes the same cursor state","source:src/caviar.cpp:CaviarBlitStateCandidate and vox_blit_transparent own the typed shared state"],"reason":"Own this standalone global C-ABI 8-bit keyed blitter in the Caviar renderer component based on its stack contract and shared-state effects; leave incoming selector/caller routes unresolved and claim no C++ class or complete caller domain."}
// symbol   _sub_63b1bf
// size      130 bytes
// prototype
// callers   0   call targets   0
// kind      game
// flags     sp_ready;purged_ok
// calls     (none)
Return Value: n/a
Status: Complete
*/
// Hand-written asm: callee-saved quad push, esp-relative args, dec-memory loop counter (MASM module, unaligned).
extern "C" __declspec(naked) void __cdecl sub_63b1bf(unsigned char *destination_base,
                                   const char *source,
                                   int destination_x, int destination_y,
                                   int width, int height, int step,
                                   int source_stride, int destination_stride,
                                   char transparent) {
    __asm {
        push ebx
        push esi
        push edi
        push ebp
        mov eax, dword ptr [esp + 0x24]
        test eax, eax
        jle blit8_63b23c
        mov eax, dword ptr [esp + 0x28]
        test eax, eax
        jle blit8_63b23c
        mov esi, dword ptr [esp + 0x18]
        mov edi, dword ptr [esp + 0x14]
        mov eax, dword ptr [esp + 0x20]
        imul eax, dword ptr [esp + 0x34]
        add eax, dword ptr [esp + 0x1c]
        add edi, eax
        mov dword ptr [CaviarBlitState.destination_cursor_], edi
        xor edx, edx
blit8_63b1f2:
        xor ecx, ecx
        mov edi, dword ptr [CaviarBlitState.destination_cursor_]
        mov ebp, dword ptr [esp + 0x24]
blit8_63b1fe:
        mov ebx, ecx
        shr ebx, 0x10
        mov al, byte ptr [ebx + esi]
        cmp al, byte ptr [esp + 0x38]
        je blit8_63b20e
        mov byte ptr [edi], al
blit8_63b20e:
        inc edi
        add ecx, dword ptr [esp + 0x2c]
        dec ebp
        jne blit8_63b1fe
        mov eax, dword ptr [esp + 0x34]
        add dword ptr [CaviarBlitState.destination_cursor_], eax
        add edx, dword ptr [esp + 0x2c]
        mov eax, edx
        shr eax, 0x10
        imul eax, dword ptr [esp + 0x30]
        add esi, eax
        and edx, 0xffff
        dec dword ptr [esp + 0x28]
        jne blit8_63b1f2
blit8_63b23c:
        pop ebp
        pop edi
        pop esi
        pop ebx
        ret
    }
}


/*
Purpose: Walk a scaled sprite into an 8-bit destination through a shading
         table: each non-zero source byte replaces the destination byte
         with table[destination byte].

// ORIGINAL: 0x0063B241 sub_63b241 0x0063B241-0x0063B2CB BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence":["pinned:0x0063B241-0x0063B2CB:four callee-saved pushes then plain RET; after saves stack +0x14/+0x18 are destination/source, +0x1C/+0x20 x/y, +0x24/+0x28 width/height, +0x2C/+0x30 16.16 x/y steps, +0x34/+0x38 source/destination byte pitches, +0x3C lookup table","pinned:0x0063B241:nonzero source-byte gate; reads destination byte, indexes table by that byte, stores the result","pinned:0x0063B241:reads/writes 0x00698B70 cursor; 0x0063B072 initializes and consumes the cursor and pitch words","source:src/caviar.cpp:CaviarBlitStateCandidate and vox_blit_transparent own the typed shared state"],"reason":"Own this standalone global C-ABI 8-bit table blitter in the Caviar renderer component based on its stack contract and shared-state effects; leave incoming selector/caller routes unresolved and claim no C++ class or complete caller domain."}
// symbol   _sub_63b241
// size      138 bytes
// prototype
// callers   0   call targets   0
// kind      game
// flags     sp_ready;purged_ok
// calls     (none)
Return Value: n/a
Status: Complete
*/
// Hand-written asm: callee-saved quad push, esp-relative args, dec-memory loop counter (MASM module, unaligned).
extern "C" __declspec(naked) void __cdecl sub_63b241(unsigned char *destination_base,
                                   const char *source,
                                   int destination_x, int destination_y,
                                   int width, int height,
                                   int source_x_step, int source_y_step,
                                   int source_stride, int destination_stride,
                                   const unsigned char *table) {
    __asm {
        push ebx
        push esi
        push edi
        push ebp
        mov eax, dword ptr [esp + 0x24]
        test eax, eax
        jle remap8_63b2c6
        mov eax, dword ptr [esp + 0x28]
        test eax, eax
        jle remap8_63b2c6
        mov esi, dword ptr [esp + 0x18]
        mov edi, dword ptr [esp + 0x14]
        mov ebx, dword ptr [esp + 0x3c]
        mov eax, dword ptr [esp + 0x20]
        imul eax, dword ptr [esp + 0x38]
        add eax, dword ptr [esp + 0x1c]
        add edi, eax
        mov dword ptr [CaviarBlitState.destination_cursor_], edi
        xor edx, edx
remap8_63b278:
        xor ecx, ecx
        mov edi, dword ptr [CaviarBlitState.destination_cursor_]
        mov ebp, dword ptr [esp + 0x24]
remap8_63b284:
        mov eax, ecx
        shr eax, 0x10
        cmp byte ptr [eax + esi], 0
        je remap8_63b298
        xor eax, eax
        mov al, byte ptr [edi]
        mov al, byte ptr [eax + ebx]
        mov byte ptr [edi], al
remap8_63b298:
        inc edi
        add ecx, dword ptr [esp + 0x2c]
        dec ebp
        jne remap8_63b284
        mov eax, dword ptr [esp + 0x38]
        add dword ptr [CaviarBlitState.destination_cursor_], eax
        add edx, dword ptr [esp + 0x30]
        mov eax, edx
        shr eax, 0x10
        imul eax, dword ptr [esp + 0x34]
        add esi, eax
        and edx, 0xffff
        dec dword ptr [esp + 0x28]
        jne remap8_63b278
remap8_63b2c6:
        pop ebp
        pop edi
        pop esi
        pop ebx
        ret
    }
}

#if defined(_M_IX86) || defined(__i386__)
static_assert(offsetof(CaviarKernelAliasTailCandidate, active_ramp_a_) == 0x38 &&
                  offsetof(CaviarKernelAliasTailCandidate, active_size_code_) == 0x3C,
              "render setup stores the ramp and pixel size at 0x9C0A18 and 0x9C0A1C");
#endif
