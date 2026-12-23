/*
 * OpenSMACX - an open source clone of Sid Meier's Alpha Centauri.
 * Copyright (C) 2013-2021 Brendan Casey
 *
 * OpenSMACX is free software: you can redistribute it and / or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, either version 3 of the License, or
 * (at your option) any later version.
 */
// Shared renderer storage. A separate archive member keeps references to
// this state from pulling in the detector or raster code. The grouping and
// internal projection boundaries are inferred from the original accesses.
#if defined(_MSC_VER) && _MSC_VER == 1100
typedef signed short int16_t;
typedef unsigned short uint16_t;
typedef int int32_t;
typedef unsigned int uint32_t;
typedef unsigned char uint8_t;
#else
#include <stdint.h>
#endif
#include "caviar_render_types.h"
#include "vox_setup.h"
#include "vox_raster.h"
#include "caviar_projection_state.h"

#include "caviar_cpu.h"

// Shared renderer state preceding the projection window.
// 0x009C0828: rect.right * 2, the right bound of the two-pixel renderers
// (0x665CD2 and 0x6673B2 `shl eax,1; mov [0x9C0828],eax`; compared at
// 0x665E8B). The one-pixel renderers keep rect.right at 0x009C0A10.
// RECOVERY_OBJECT: v1 0x009C0828 ?vox_clip_right_doubled_@@3HA
int32_t vox_clip_right_doubled_ = 0;

// 0x639EC3 stores ramp B; the shadow patchers (0x666F69, 0x66731D) and the
// part patchers (0x664715, ...) read it.
// RECOVERY_OBJECT: v1 0x009C082C ?vox_active_ramp_b_@@3PBHB
const int32_t *vox_active_ramp_b_ = 0; // 0x009C082C

// Preferences may override the detected renderer rank.
// Extent: compiled sizeof 0x1; next mapped object 0x009C0834, gap unreferenced.
// RECOVERY_OBJECT: v2 0x009C0830 0x009C0831 ?CaviarVoxelAlgoFlag@@3EA 0x0061861E
unsigned char CaviarVoxelAlgoFlag = 0;

// RECOVERY_OBJECT: v2 0x009C0834 0x009C0838 ?vox_user_chunk@@3P6ADHPAUCvrRecord@@PAUCvrChunkHeader@@@ZA 0x006381F0
vox_user_chunk_fn vox_user_chunk = 0; // 0x009C0834, zeroed on accepted CPU report

// The projection helpers and the assembly draw kernels share these cells.
// The 0x200-byte view describes observed accesses. Its original allocation
// and the boundaries between scratch values remain inferred.
// RECOVERY_OBJECT: v3 0x009C0840 ?CaviarProjectionCells@@3PAUCaviarProjectionCell@@A member ?CaviarKernelProjectionWindow@@3TCaviarKernelProjectionWindowCandidate@@A current_views_.cells_
// RECOVERY_OBJECT: v3 0x009C09E0 ?CaviarProjectionScratchE0@@3MA member ?CaviarKernelProjectionWindow@@3TCaviarKernelProjectionWindowCandidate@@A current_views_.tail_.scratch_e0_
// RECOVERY_OBJECT: v3 0x009C09E4 ?CaviarProjectionScratchE4@@3MA member ?CaviarKernelProjectionWindow@@3TCaviarKernelProjectionWindowCandidate@@A current_views_.tail_.scratch_e4_
// RECOVERY_OBJECT: v3 0x009C09E8 ?CaviarProjectionScratchE8@@3MA member ?CaviarKernelProjectionWindow@@3TCaviarKernelProjectionWindowCandidate@@A current_views_.tail_.scratch_e8_
// RECOVERY_OBJECT: v3 0x009C09EC ?CaviarProjectionScratchEC@@3MA member ?CaviarKernelProjectionWindow@@3TCaviarKernelProjectionWindowCandidate@@A current_views_.tail_.scratch_ec_
// RECOVERY_OBJECT: v3 0x009C09F0 ?CaviarProjectionScratchF0@@3MA member ?CaviarKernelProjectionWindow@@3TCaviarKernelProjectionWindowCandidate@@A current_views_.tail_.scratch_f0_
// RECOVERY_OBJECT: v3 0x009C09F4 ?CaviarProjectionScratchF4@@3MA member ?CaviarKernelProjectionWindow@@3TCaviarKernelProjectionWindowCandidate@@A current_views_.tail_.scratch_f4_
// RECOVERY_OBJECT: v3 0x009C09FC ?CaviarProjectionScratchFC@@3MA member ?CaviarKernelProjectionWindow@@3TCaviarKernelProjectionWindowCandidate@@A current_views_.tail_.scratch_fc_
// RECOVERY_OBJECT: v3 0x009C0A00 ?CaviarProjectionScratchA00@@3MA member ?CaviarKernelProjectionWindow@@3TCaviarKernelProjectionWindowCandidate@@A current_views_.tail_.scratch_a00_
// RECOVERY_OBJECT: v3 0x009C0A04 ?CaviarProjectionScratchA04@@3MA member ?CaviarKernelProjectionWindow@@3TCaviarKernelProjectionWindowCandidate@@A current_views_.tail_.scratch_a04_
// RECOVERY_OBJECT: v3 0x009C0A18 ?vox_active_ramp_a_@@3PAPAGA member ?CaviarKernelProjectionWindow@@3TCaviarKernelProjectionWindowCandidate@@A current_views_.tail_.active_ramp_a_
// RECOVERY_OBJECT: v3 0x009C0A1C ?vox_active_size_code_@@3EA member ?CaviarKernelProjectionWindow@@3TCaviarKernelProjectionWindowCandidate@@A current_views_.tail_.active_size_code_
CaviarKernelProjectionWindowCandidate CaviarKernelProjectionWindow = {0};
// RECOVERY_OBJECT: v1 0x009C0A40 ?CaviarFixedPointProjection@@3UCaviarFixedPointProjectionMatrix@@A
CaviarFixedPointProjectionMatrix CaviarFixedPointProjection = {0}; // 0x009C0A40
// Provisional descriptive name for this separately mapped three-float
// output window; the pin establishes its start and accessed bytes, not a wider
// allocation, original symbol, or lifetime.
// RECOVERY_OBJECT: v1 0x009C0A64 ?CaviarProjectionDirectionCandidate@@3UVOX_Vect@@A
VOX_Vect CaviarProjectionDirectionCandidate = {0}; // 0x009C0A64 observed bytes 0x009C0A64..0x009C0A6F
// RECOVERY_OBJECT: v1 0x009C0A70 ?vox_projection_component_@@3PAHA
int32_t vox_projection_component_[3] = {0}; // 0x009C0A70..0x009C0A78
// RECOVERY_OBJECT: v1 0x009C0A7C ?CaviarProjectionScaledMatrix@@3PAMA
float CaviarProjectionScaledMatrix[9] = {0}; // 0x009C0A7C

// Separate direction-helper cells whose consumers share the existing
// projection matrix/state rather than owning an invented scratch aggregate.
// RECOVERY_OBJECT: v1 0x009C0AA0 ?vox_projection_matrix_@@3UVOX_Matrix@@A
VOX_Matrix vox_projection_matrix_ = {0};    // 0x009C0AA0
// RECOVERY_OBJECT: v1 0x009C0AC4 ?vox_projection_render_stage_@@3HA
int32_t vox_projection_render_stage_ = 0;   // 0x009C0AC4
// RECOVERY_OBJECT: v1 0x009C0AC8 ?vox_projection_prepared_@@3HA
int32_t vox_projection_prepared_ = 0;       // 0x009C0AC8

// RECOVERY_OBJECT: v1 0x009C0ACC ?CaviarSceneProjectionScratch@@3UCaviarSceneProjectionScratchCandidate@@A
CaviarSceneProjectionScratchCandidate CaviarSceneProjectionScratch = {0};

// RECOVERY_OBJECT: v1 0x009C0B70 ?vox_cpu_vendor@@3EA
unsigned char vox_cpu_vendor = 0;
// RECOVERY_OBJECT: v1 0x009C0B74 ?vox_projection_octant_mask_@@3HA
int32_t vox_projection_octant_mask_ = 0;    // 0x009C0B74

// Pinned 63934C writes one DWORD at9C0B78 on accepted CPU setup.
// This source scalar owns the corresponding storage; its complete original
// allocation extent and an original descriptive name remain unproved.
// RECOVERY_OBJECT: v1 0x009C0B78 ?vox_unk_9c0b78@@3IA
uint32_t vox_unk_9c0b78 = 0;    // 0x009C0B78, zeroed on accepted CPU report

// RECOVERY_OBJECT: v3 0x009C0B90 0x009C0B94 ?CaviarProjectionOutputWords@@3PAIA 0x006392E0 member ?CaviarOutputMessageWindow@@3UCaviarOutputMessageWindowCandidate@@A io_seek_
// 6392E0 copies the six callbacks to 9C0B80, the window's start; the separately
// mapped vox_clip_bottom_ at 9C0E60 bounds its 0x2E0 bytes.
// RECOVERY_OBJECT: v2 0x009C0B80 0x009C0E60 ?CaviarOutputMessageWindow@@3UCaviarOutputMessageWindowCandidate@@A 0x006392E0
CaviarOutputMessageWindowCandidate CaviarOutputMessageWindow = {0};

// The clipped renderers' bounds, written at each clipped entry from its
// rect argument [left, top, right, bottom] and read only inside _SELFMOD.
// 0x009C0E60: rect.bottom (0x664031 `mov eax,[edi+0Ch]; mov [0x9C0E60],eax`).
// RECOVERY_OBJECT: v1 0x009C0E60 ?vox_clip_bottom_@@3HA
int32_t vox_clip_bottom_ = 0;
// 0x009C0E64: rect.left - 1 (0x66400E..0x664016 `mov eax,[edi]; ...;
// dec eax; mov [0x9C0E64],eax`).
// RECOVERY_OBJECT: v1 0x009C0E64 ?vox_clip_left_minus_one_@@3HA
int32_t vox_clip_left_minus_one_ = 0;
