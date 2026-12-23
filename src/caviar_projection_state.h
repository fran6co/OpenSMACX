#pragma once

#include "caviar_render_types.h"

typedef struct CaviarSceneProjectionScratchCandidate CaviarSceneProjectionScratchCandidate;
typedef struct VoxRenderState VoxRenderState;
#pragma pack(push, 1)
struct CaviarSceneProjectionScratchCandidate {
  VOX_Vect camera_offset_;                      // +0x00, image 0x9C0ACC
  VOX_Matrix view_scene_matrix_;                // +0x0C, image 0x9C0AD8
  float perspective_factor_;                    // +0x30, image 0x9C0AFC
  float projected_scale_;                      // +0x34, image 0x9C0B00
  float viewport_aspect_;                      // +0x38, image 0x9C0B04
  CaviarRenderClipWindowCandidate part_clip_;   // +0x3C, image 0x9C0B08
  VOX_Vect shadow_centre_;                     // +0x54, image 0x9C0B20
  // 6396A0 writes the first two rows; 63A280 consumes all nine cells as
  // one matrix. The third row has no observed producer and starts zero.
  VOX_Matrix shadow_matrix_;                  // +0x60, image 0x9C0B2C
  float shadow_radius_x_;                      // +0x84, image 0x9C0B50
  float shadow_radius_y_;                      // +0x88, image 0x9C0B54
  CaviarRenderClipWindowCandidate shadow_clip_;// +0x8C, image 0x9C0B58
};
#pragma pack(pop)

typedef char caviar_scene_scratch_part_clip_offset_candidate[
    offsetof(CaviarSceneProjectionScratchCandidate, part_clip_) == 0x3C ? 1 : -1];
typedef char caviar_scene_scratch_shadow_clip_offset_candidate[
    offsetof(CaviarSceneProjectionScratchCandidate, shadow_clip_) == 0x8C ? 1 : -1];

// The raster and scene units share one projection state. Its vectors and
// matrices start on four-byte addresses, so they are members rather than
// objects of their own.
struct VoxRenderState {
  CaviarFixedPointProjectionMatrix fixed_;       // +0x00, image 0x9C0A40
  VOX_Vect unused_direction_;                    // +0x18, never referenced
  VOX_Vect direction_;                           // +0x24, image 0x9C0A64
  int32_t component_[3];                         // +0x30, image 0x9C0A70
  float scaled_matrix_[9];                       // +0x3C, image 0x9C0A7C
  VOX_Matrix matrix_;                            // +0x60, image 0x9C0AA0
  int32_t render_stage_;                         // +0x84, image 0x9C0AC4
  int32_t prepared_;                             // +0x88, image 0x9C0AC8
  CaviarSceneProjectionScratchCandidate scene_;  // +0x8C, image 0x9C0ACC
};

#ifdef __cplusplus
extern "C" {
#endif
extern VoxRenderState vox_render_state;
extern int32_t vox_octant_mask_;
#ifdef __cplusplus
}
#endif
