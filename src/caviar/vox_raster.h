#pragma once

#include "caviar_render_types.h"

#define vox_alloc_slot (CaviarOutputMessageWindow.io_allocate_)
#define vox_free_slot (CaviarOutputMessageWindow.io_release_)

// Raster callbacks provided by the self-modifying assembly modules.
void __cdecl caviar_original_6647f0(
    int32_t, int32_t, int32_t, uint32_t, const uint8_t *, int32_t);
void __cdecl caviar_original_664000(
    int32_t, int32_t, int32_t, const int32_t *, uint32_t,
    const uint8_t *, int32_t);
void __cdecl caviar_original_665640(
    int32_t, int32_t, int32_t, uint32_t, const uint8_t *, int32_t);
void __cdecl caviar_original_664e50(
    int32_t, int32_t, int32_t, const int32_t *, uint32_t,
    const uint8_t *, int32_t);
void __cdecl caviar_original_666440(
    int32_t, int32_t, int32_t, uint32_t, const uint8_t *, int32_t);
void __cdecl caviar_original_665ca0(
    int32_t, int32_t, int32_t, const int32_t *, uint32_t,
    const uint8_t *, int32_t);
void __cdecl caviar_original_667b20(
    int32_t, int32_t, int32_t, uint32_t, const uint8_t *, int32_t);
void __cdecl caviar_original_667380(
    int32_t, int32_t, int32_t, const int32_t *, uint32_t,
    const uint8_t *, int32_t);
void __cdecl caviar_original_666a80(
    int32_t, int32_t, const int32_t *, uint32_t,
    const uint8_t *, int32_t);
void __cdecl vox_render_setup_hf();
void __cdecl vox_render_setup_if();
void __cdecl vox_render_setup_hb();
void __cdecl vox_render_setup_ib();

void __cdecl VXR_GetObjectDirtyRect(
    VoxRenderRecord *, const CvrShape *, const VOX_Vect *,
    const VOX_Matrix *, const CaviarRenderClipWindowCandidate *, int[6]);

extern "C" void __cdecl set_transform(const VOX_Matrix *);
extern "C" void __cdecl find_box_ex(const short *, const short *, int *);

void __cdecl caviar_original_666989();
void __cdecl caviar_original_66638f();
void __cdecl caviar_original_6646fb();
void __cdecl caviar_original_664d51();
void __cdecl caviar_original_668069();
void __cdecl caviar_original_667a6f();
void __cdecl caviar_original_665ba1();
void __cdecl caviar_original_66554b();
void __cdecl caviar_original_666f68();
// 0x0066731C: the contained-shadow patcher in src/caviar_shadow_contained.asm,
// the shared tail the four setup stubs below jump into. Its bytes are the
// stubs' second span; it has no mapping of its own.
void __cdecl caviar_shadow_contained_patch();

extern void *vox_active_colour_table_;
extern const int32_t *vox_active_ramp_b_;
extern int32_t vox_clip_right_doubled_;
extern int32_t vox_clip_bottom_;
extern int32_t vox_clip_left_minus_one_;

extern VOX_Matrix vox_projection_matrix_;
extern int32_t vox_projection_component_[3];
extern int32_t vox_projection_render_stage_;
extern int32_t vox_projection_prepared_;
extern int32_t vox_projection_octant_mask_;
extern VOX_Vect CaviarProjectionDirectionCandidate;
extern CaviarKernelProjectionWindowCandidate CaviarKernelProjectionWindow;
extern CaviarOutputMessageWindowCandidate CaviarOutputMessageWindow;
extern CaviarFixedPointProjectionMatrix CaviarFixedPointProjection;
extern float CaviarProjectionScaledMatrix[9];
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
