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
// Expects short, int, unsigned int and unsigned char.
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
  int x_;
  int y_;
  int z_;
  unsigned int unobserved_word_;
};

struct CaviarFixedPointProjectionMatrix {
  short word_00_;
  short word_02_;
  short word_04_;
  short word_06_;
  short word_08_;
  short word_0A_;
  int dword_0C_;
  int dword_10_;
  int dword_14_;
};

// Shared accessed windows reached by the current projection producer, scalar
// and shadow consumers, and error-message writer. These exact extents describe
// observed source accesses only, not original allocation bounds.
#pragma pack(push, 1)
struct CaviarKernelStepRowCandidate {
  int x_;
  int y_;
  int z_;
  unsigned int unobserved_word_;
};
struct CaviarKernelAliasTailCandidate {
  float scratch_e0_;             // +0x00, 0x9C09E0
  float scratch_e4_;             // +0x04, 0x9C09E4
  float scratch_e8_;             // +0x08, 0x9C09E8
  float scratch_ec_;             // +0x0C, 0x9C09EC
  float scratch_f0_;             // +0x10, 0x9C09F0
  float scratch_f4_;             // +0x14, 0x9C09F4
  unsigned int vox_scene_extent_;     // +0x18, 0x9C09F8; prior local source view
  float scratch_fc_;             // +0x1C, 0x9C09FC
  float scratch_a00_;            // +0x20, 0x9C0A00
  float scratch_a04_;            // +0x24, 0x9C0A04
  unsigned char unknown_28_[0x10];
  unsigned short **active_ramp_a_; // +0x38, 0x9C0A18
  unsigned char active_size_code_;      // +0x3C, 0x9C0A1C
  unsigned char unknown_3d_[0x23];      // +0x3D..+0x5F
};
struct CaviarKernelKnownProjectionViewsCandidate {
  CaviarProjectionCell cells_[0x1A];
  CaviarKernelAliasTailCandidate tail_;
};
union CaviarKernelProjectionWindowCandidate {
  CaviarKernelKnownProjectionViewsCandidate current_views_;
  CaviarKernelStepRowCandidate raster_step_rows_[32];
  unsigned int accessed_words_[0x80];
};
// 6409E3..640A38 writes 26 rows of three packed dwords with stride16.
// The source row/window sizes describe those accesses, not a proved original
// array allocation. In particular, the last row's fourth word is not written.
struct CaviarProjectionOutputRowCandidate {
  unsigned int packed_x_;
  int depth_offset_;
  unsigned int packed_z_;
  unsigned int unobserved_word_;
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
  unsigned char unidentified_callback_gap_[8];
  CaviarProjectionOutputRowCandidate projection_rows_[0x1A];
  unsigned char unidentified_gap_[0x20];
  char message_[0x100];
};
#pragma pack(pop)
