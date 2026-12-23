/*
 * OpenSMACX - an open source clone of Sid Meier's Alpha Centauri.
 * Copyright (C) 2013-2021 Brendan Casey
 *
 * OpenSMACX is free software: you can redistribute it and / or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, either version 3 of the License, or
 * (at your option) any later version.
 */
// VOX projection tables shared by the raster and scene records.
// Expects int16_t, int32_t, uint32_t and uint8_t.
#pragma once

typedef struct CaviarProjectionCell CaviarProjectionCell;
typedef struct CaviarFixedPointProjectionMatrix CaviarFixedPointProjectionMatrix;
typedef struct CaviarKernelStepRowCandidate CaviarKernelStepRowCandidate;
typedef struct CaviarKernelAliasTailCandidate CaviarKernelAliasTailCandidate;
typedef struct CaviarKernelKnownProjectionViewsCandidate CaviarKernelKnownProjectionViewsCandidate;
typedef union CaviarKernelProjectionWindowCandidate CaviarKernelProjectionWindowCandidate;
typedef struct CaviarProjectionOutputRowCandidate CaviarProjectionOutputRowCandidate;
typedef struct CaviarOutputMessageWindowCandidate CaviarOutputMessageWindowCandidate;
// Independently measured isometric projection views. The row structures keep
// the observed 16-byte strides; the fourth word remains uninterpreted.
struct CaviarProjectionCell {
  int32_t x_;
  int32_t y_;
  int32_t z_;
  uint32_t unobserved_word_;
};

struct CaviarFixedPointProjectionMatrix {
  int16_t word_00_;
  int16_t word_02_;
  int16_t word_04_;
  int16_t word_06_;
  int16_t word_08_;
  int16_t word_0A_;
  int32_t dword_0C_;
  int32_t dword_10_;
  int32_t dword_14_;
};

typedef char CaviarProjectionCell_stride_is_16[
    sizeof(CaviarProjectionCell) == 0x10 ? 1 : -1];

// Shared accessed windows reached by the current projection producer, scalar
// and shadow consumers, and error-message writer. These exact extents describe
// observed source accesses only, not original allocation bounds.
#pragma pack(push, 1)
struct CaviarKernelStepRowCandidate {
  int32_t x_;
  int32_t y_;
  int32_t z_;
  uint32_t unobserved_word_;
};
struct CaviarKernelAliasTailCandidate {
  float scratch_e0_;             // +0x00, 0x9C09E0
  float scratch_e4_;             // +0x04, 0x9C09E4
  float scratch_e8_;             // +0x08, 0x9C09E8
  float scratch_ec_;             // +0x0C, 0x9C09EC
  float scratch_f0_;             // +0x10, 0x9C09F0
  float scratch_f4_;             // +0x14, 0x9C09F4
  uint32_t vox_scene_extent_;     // +0x18, 0x9C09F8; prior local source view
  float scratch_fc_;             // +0x1C, 0x9C09FC
  float scratch_a00_;            // +0x20, 0x9C0A00
  float scratch_a04_;            // +0x24, 0x9C0A04
  uint8_t unknown_28_[0x10];
  unsigned short **active_ramp_a_; // +0x38, 0x9C0A18
  uint8_t active_size_code_;      // +0x3C, 0x9C0A1C
#if defined(_M_IX86) || defined(__i386__)
  uint8_t unknown_3d_[0x23];      // +0x3D..+0x5F
#else
  uint8_t remaining_[0x27 - sizeof(unsigned short **)];
#endif
};
struct CaviarKernelKnownProjectionViewsCandidate {
  CaviarProjectionCell cells_[0x1A];
  CaviarKernelAliasTailCandidate tail_;
};
union CaviarKernelProjectionWindowCandidate {
  CaviarKernelKnownProjectionViewsCandidate current_views_;
  CaviarKernelStepRowCandidate raster_step_rows_[32];
  uint32_t accessed_words_[0x80];
};
// 6409E3..640A38 writes 26 rows of three packed dwords with stride16.
// The source row/window sizes describe those accesses, not a proved original
// array allocation. In particular, the last row's fourth word is not written.
struct CaviarProjectionOutputRowCandidate {
  uint32_t packed_x_;
  int32_t depth_offset_;
  uint32_t packed_z_;
  uint32_t unobserved_word_;
};
struct CaviarOutputMessageWindowCandidate {
  // 6392E0 installs six callbacks; 640A27's first projection destination is
  // 9C0BA0, after all six slots. The old projection base at9C0B90 was an
  // address-expression base, not the builder's first output element.
  void *(__cdecl *io_allocate_)(unsigned long);
  void (__cdecl *io_release_)(void *);
  int (__cdecl *io_read_)(int, char *, long);
  int (__cdecl *io_write_)(int, void *, long);
  long (__cdecl *io_seek_)(int, long, int);
  long (__cdecl *io_tell_)(int);
#if defined(_M_IX86) || defined(__i386__)
  uint8_t unidentified_callback_gap_[8];
#endif
  CaviarProjectionOutputRowCandidate projection_rows_[0x1A];
  uint8_t unidentified_gap_[0x20];
  char message_[0x100];
};
#pragma pack(pop)
