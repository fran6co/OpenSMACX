// VOX geometry, raster records and projection state shared by the game
// and the renderer. Include the fixed-width integer types first.
#pragma once

#include <stddef.h>
#include "caviar_projection.h"
struct VoxRenderState;
#ifdef __cplusplus
extern "C"
#endif
extern struct VoxRenderState vox_render_state;

typedef struct CvrRasterItemHeaderCandidate CvrRasterItemHeaderCandidate;
typedef struct CaviarRenderClipWindowCandidate CaviarRenderClipWindowCandidate;
typedef struct VOX_Vect VOX_Vect;
typedef struct VOX_Matrix VOX_Matrix;
typedef struct CvrShape CvrShape;
typedef struct CaviarSceneSetupDescriptorCandidate CaviarSceneSetupDescriptorCandidate;
typedef struct VoxRenderRecord VoxRenderRecord;
// One variable record in the raster stream. The first twelve shorts provide
// low/high endpoints, extent and base vectors used by 63F5E0; the dword at
// +0x18 is the record's item count, and bit 0 of the byte at +0x1C selects
// whether the inline payload begins with a byte-size dword. The complete
// payload/record extent varies and is not represented as a fixed object.
#pragma pack(push, 1)
struct CvrRasterItemHeaderCandidate {
  int16_t endpoint_[6];       // +0x00..+0x0B
  int16_t extent_[3];         // +0x0C..+0x11
  int16_t base_[3];            // +0x12..+0x17
  uint32_t item_count_;        // +0x18
  uint8_t flags_;              // +0x1C
  uint8_t unknown_1d_[3];      // +0x1D..+0x1F
  uint8_t inline_payload_[1];  // +0x20, variable
};
#pragma pack(pop)

typedef char cvr_raster_item_prefix_must_be_0x20[
    offsetof(CvrRasterItemHeaderCandidate, inline_payload_) == 0x20 ? 1 : -1];

// A 63A280 output rectangle consists of six adjacent dwords at each of the
// render record's +8 and +0x20 windows. Its final two words are extent values.
struct CaviarRenderClipWindowCandidate {
  int32_t left_;
  int32_t top_;
  int32_t right_;
  int32_t bottom_;
  int32_t width_;
  int32_t height_;
};

typedef char caviar_clip_window_must_be_24[
    sizeof(CaviarRenderClipWindowCandidate) == 0x18 ? 1 : -1];

struct VOX_Vect {
  float values[3];
};

struct VOX_Matrix {
  float values[3][3];
};

// Historical prefix-only qualification: the camera transform
// (0x0063A6F0) reads scale at +8 and six signed shorts at +0x14..+0x1f.
// Raster callers also prove the packed variable-tail accesses below; no
// complete allocation extent is inferred from either access family.
// The historical +0x20 interpretation remains a retained qualification
// and restoration obligation. Raster callers prove the directly following
// packed wire fields, but neither byte_size_ nor these accesses prove the
// allocation's complete extent or variable stream capacity.
#pragma pack(push, 1)
struct CvrShape {
  uint32_t field_0_;   // +0x00, serialized prefix; interpretation unresolved
  uint32_t byte_size_; // +0x04, current shape bytes moved by patch chunks
  float scale_;        // +0x08, the whole-shape scale
  // The scale-chain walker follows this serialized byte displacement from
  // the current shape, not a relocated native pointer. Bit 0 of field_0_
  // gates its use; the following word's interpretation remains unresolved.
  int32_t next_shape_offset_; // +0x0C
  uint32_t field_10_;         // +0x10
  int16_t axis_x_;     // +0x14, the three per-axis extents the AABB is built from
  int16_t axis_y_;     // +0x16
  int16_t axis_z_;     // +0x18
  int16_t offset_x_;   // +0x1A, the three per-axis offsets
  int16_t offset_y_;   // +0x1C
  int16_t offset_z_;   // +0x1E
  int16_t raster_origin_[3]; // +0x20..+0x25, flat-path source vector
  uint32_t item_count_; // +0x26, observed dword traversal count (unaligned)
  uint8_t item_stream_[1]; // +0x2A, variable payload start; not a capacity
};
#pragma pack(pop)

// A borrowed view into Caviar's scene setup storage. On the original 32-bit
// target this is 0x24 bytes: 33 bytes are accessed, followed by three bytes of
// padding. Host-width pointer members intentionally make host layout wider.
// This is a source-owned view, not a recovered SDK class or allocation bound.
struct CaviarSceneSetupDescriptorCandidate {
  void *colour_buffer_;        // +0x00
  void *depth_buffer_;         // +0x04
  void *shadow_buffer_;        // +0x08
  int32_t colour_width_;       // +0x0C
  int32_t height_;             // +0x10; also ramp entry count
  int32_t colour_row_step_;    // +0x14
  int32_t depth_row_step_;     // +0x18
  int32_t shadow_row_step_;    // +0x1C
  uint8_t pixel_size_;         // +0x20
  uint8_t padding_[3];         // +0x21..+0x23
};

// 0x006393C0. Creates the scene render record from the descriptor block
// init_class fills at 0x009BB438; the created handle lands at 0x009BB478.
// The renderer record VOX_NewScnRenderHnd builds. 0x80 bytes are allocated and
// all of them are zeroed. Historical tail-as-padding interpretation is
// superseded by the dispatch/callsite evidence for five nonvirtual callbacks.
// The record holds three six-dword windows of one type (caviar_render_types.h):
// the two accumulated bounds VOX_RenderScene copies in whole (signed compares,
// 0x0063A280) and the draw rectangle the part drawers copy out whole
// (rep movsd, ecx=6, from +0x38: 0x0063E994, 0x0063F029, 0x0063F61E).

#ifdef __cplusplus  // its callback types are nested in the record
struct VoxRenderRecord {
    uint32_t setup_id_;        // 0x00 - first argument, stored verbatim
    CaviarSceneSetupDescriptorCandidate *setup_block_; // 0x04 borrowed scene view
    CaviarRenderClipWindowCandidate primary_clip_;   // +0x08, bounds and extents
    CaviarRenderClipWindowCandidate secondary_clip_; // +0x20, bounds and extents
    // +0x38: the draw rectangle. left/top are zero until the first draw;
    // right/bottom/width/height are the rectangle the last draw covered and
    // its extent, created as {0xff, 0xff, 0x100, 0x100} - a right/bottom one
    // short of the extent, which is why the body that reads them adds one.
    // width is 0 when a side is negative.
    CaviarRenderClipWindowCandidate draw_;           // +0x38..+0x4F
    void *colour_table_;       // 0x50
    void *shadow_table_;       // 0x54
    // 0x58: six-argument per-instance callback installed by init_class.
    // 0x5C: post-part callback; VOX_RenderScene reloads it after VXR_RenderPartDirect
    // and calls it with this record and the same instance index.
    typedef void (__cdecl *ObjectStartCallback)(VoxRenderRecord *, long,
        VOX_Vect *, VOX_Matrix *, int32_t *, VOX_Vect *);
    typedef void (__cdecl *PostPartCallback)(VoxRenderRecord *, int32_t);
    ObjectStartCallback object_start_callback_; // +0x58
    PostPartCallback post_part_callback_;       // +0x5C
    // +0x60 is an array of depth-row pointers. +0x64 is an array of signed
    // relative row offsets, not pointers. VOX_MakeBufStrAddrTab frees/reallocates both
    // arrays and preserves the descriptor's live rereads while filling them.
    uint16_t **ramp_a_ptr_; // 0x60 depth-row pointers
    int32_t *ramp_b_ptr_;   // 0x64 relative row offsets
    uint8_t setup_size_code_;  // 0x68 - low byte of the last argument
    uint8_t field_69_[0x6C - 0x69];
    // Nonvirtual callback data in the original 0x6c..0x7f record tail.
    // Slot identity/signature remains subject to the pending fresh serializer
    // parent/member proof; these types reflect the observed call protocols.
    typedef void (__cdecl *PartContainedCallback)(int32_t, int32_t, int32_t,
        uint32_t, const uint8_t *, int32_t);
    typedef void (__cdecl *PartClippedCallback)(int32_t, int32_t, int32_t,
        const int32_t *, uint32_t, const uint8_t *, int32_t);
    typedef void (__cdecl *ShadowContainedCallback)(int32_t, int32_t,
        uint32_t, const uint8_t *, int32_t);
    typedef void (__cdecl *ShadowClippedCallback)(int32_t, int32_t,
        const int32_t *, uint32_t, const uint8_t *, int32_t);
    typedef void (__cdecl *SetupCallback)(void);
    PartContainedCallback part_contained_;    // +0x6c
    PartClippedCallback part_clipped_;        // +0x70
    ShadowContainedCallback shadow_contained_; // +0x74
    ShadowClippedCallback shadow_clipped_;     // +0x78
    SetupCallback setup_callback_;            // +0x7c
};
#endif

// Shared voxel geometry uses the matrices' real three-float row bounds.
void __cdecl caviar_apply_rotation(const float *angles, VOX_Matrix *matrix);
void __cdecl VOX_MatVect(const float (*)[3], const float *, float *);
void __cdecl VOX_MatMult(const float (*)[3], const float (*)[3],
                                  float (*)[3]);
void __cdecl vox_matrix_inverse(const float (*)[3], float (*)[3]);
void __cdecl vox_cross_product(const float *, const float *, float *);
void __cdecl vox_normalise_vector(const float *, float *);
