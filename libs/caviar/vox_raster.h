#pragma once

#include "caviar_render_types.h"

#define vox_alloc_slot (caviar_callbacks.io_allocate_)
#define vox_free_slot (caviar_callbacks.io_release_)

// The self-modifying renderers, one .asm module each: s1 and s2 draw 8-bit and 16-bit colour, a and o put
// the smaller and the larger depth in front.
extern "C" {
void __cdecl caviar_s1a_contained(
    int32_t, int32_t, int32_t, uint32_t, const uint8_t *, int32_t);
void __cdecl caviar_s1a_clipped(
    int32_t, int32_t, int32_t, const int32_t *, uint32_t,
    const uint8_t *, int32_t);
void __cdecl caviar_s1o_contained(
    int32_t, int32_t, int32_t, uint32_t, const uint8_t *, int32_t);
void __cdecl caviar_s1o_clipped(
    int32_t, int32_t, int32_t, const int32_t *, uint32_t,
    const uint8_t *, int32_t);
void __cdecl caviar_s2a_contained(
    int32_t, int32_t, int32_t, uint32_t, const uint8_t *, int32_t);
void __cdecl caviar_s2a_clipped(
    int32_t, int32_t, int32_t, const int32_t *, uint32_t,
    const uint8_t *, int32_t);
void __cdecl caviar_s2o_contained(
    int32_t, int32_t, int32_t, uint32_t, const uint8_t *, int32_t);
void __cdecl caviar_s2o_clipped(
    int32_t, int32_t, int32_t, const int32_t *, uint32_t,
    const uint8_t *, int32_t);
void __cdecl caviar_shadow_clipped(
    int32_t, int32_t, const int32_t *, uint32_t,
    const uint8_t *, int32_t);
}
void __cdecl vox_render_setup_hf();
void __cdecl vox_render_setup_if();
void __cdecl vox_render_setup_hb();
void __cdecl vox_render_setup_ib();

void __cdecl VXR_GetObjectDirtyRect(
    VoxRenderRecord *, const CvrShape *, const VOX_Vect *,
    const VOX_Matrix *, const CaviarRenderClipWindowCandidate *, int[6]);

extern "C" void __cdecl set_transform(const VOX_Matrix *);
extern "C" void __cdecl find_box_ex(const short *, const short *, int *);

// Each prepares its renderer for a draw.
extern "C" {
void __cdecl caviar_s2a_contained_patch();
void __cdecl caviar_s2a_clipped_patch();
void __cdecl caviar_s1a_clipped_patch();
void __cdecl caviar_s1a_contained_patch();
void __cdecl caviar_s2o_contained_patch();
void __cdecl caviar_s2o_clipped_patch();
void __cdecl caviar_s1o_contained_patch();
void __cdecl caviar_s1o_clipped_patch();
void __cdecl caviar_shadow_clipped_patch();
// 0x0066731C: the contained-shadow patcher in src/caviar_shadow_contained.asm,
// the shared tail the four setup stubs below jump into. Its bytes are the
// stubs' second span; it has no mapping of its own.
void __cdecl caviar_shadow_contained_patch();
}

extern void *vox_active_colour_table_;
extern "C" const int32_t *active_ramp_b;
extern "C" int32_t vox_right_bound_doubled;
extern "C" int32_t clip_bottom_;
extern "C" int32_t vox_clip_left;

extern "C" int32_t vox_octant_mask_;
extern "C" CaviarKernelProjectionWindowCandidate kernel_window;
extern "C" CaviarOutputMessageWindowCandidate caviar_callbacks;
extern const float CaviarProjectionDirectionScale;
extern const float CaviarProjectionRoundThreshold;
extern const float CaviarProjectionRoundBelow;
extern const float CaviarProjectionRoundAbove;
extern const float CaviarProjectionAngleWrap;
extern const float CaviarProjectionPolarScale;
extern const float CaviarProjectionAzimuthScale;

typedef uint8_t CaviarProjectionAngleRowCandidate[0x860];
extern const CaviarProjectionAngleRowCandidate *CaviarProjectionAngleRows[24];
extern const uint8_t *vox_projection_selected_angle_;
extern void *vox_active_shadow_table_;

void __cdecl set_light(const VOX_Matrix *part_matrix, const VOX_Vect *direction,
                       float shape_scale, const VOX_Matrix *camera_rotation);
extern VOX_Matrix CaviarProjectionShadowBasis;
