/*
 * OpenSMACX - an open source clone of Sid Meier's Alpha Centauri.
 * Copyright (C) 2013-2021 Brendan Casey
 *
 * OpenSMACX is free software: you can redistribute it and / or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, either version 3 of the License, or
 * (at your option) any later version.
 *
 * OpenSMACX is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with OpenSMACX. If not, see <http://www.gnu.org/licenses/>.
 */

// INFERRED BOUNDARY, not a discovered historical filename. The movie
// decoder's C functions 0x005D3980..0x005D4231 carry Pentium Pro (/G6)
// instruction scheduling (0x005D3DF0, 0x005D3F50 and 0x005D4020 match only
// with /G6; 0x005D3980 is closer with it). The preceding macroblock decoder
// 0x005D2E70 and its driver 0x005D35B0 measure closer without /G6 and stay
// in movie_media_decoder.cpp, so the contribution boundary lies at
// 0x005D3980. These owners were split out of movie_media_decoder.cpp so that
// they compile with the evidenced /G6 recipe. Source order follows image
// address order.
#include "stdafx.h"
#include "movie_media.h"
#include "general.h"
#include "movie_decoder_owner.h"
#include "movie_decoder_huffman.h"
// This library keeps its intrinsics (built /O2 on its own; the image has
// inline block copies, fsqrt/fsin/fcos here): undo stdafx.h's game-wide list.
#pragma intrinsic(memcpy, memset, sqrt, atan, atan2, pow, fabs, labs, exp, log, log10, tan, acos, asin, cosh, sinh, tanh, fmod)

#include <cstring>
#include <stdlib.h>

// Naked owners assembled in movie_media_decoder.cpp.
extern "C" void __cdecl media_double_pixels(unsigned int *src, unsigned char *dst,
                                   int count);
extern "C" int __cdecl media_refpack_decode(unsigned short *samples, unsigned char *steps,
                                  int a3);

// ORIGINAL: 0x005D3980 sub_5d3980 0x005D3980-0x005D3DF0 FILE BYTE_EXACT
// symbol    ?media_decode_motion_packet@@YIHPAUMediaRuntime@@PAE@Z
// TRIED: __fastcall(int *, unsigned int *) direct transcription of the Ghidra decompile (malloc/free node-buffer growth, 10-bit signed coefficient unpack, memcpy raw blocks, 2-bit nibble pixel expansion, two helper calls); diverges at insn #4 in the prologue register-save order, not in control flow
// working copy - scaffold materialised by --work
// size      1136 bytes
// prototype
// callers   1   call targets   4
// kind      game
// flags     frame;hidden;sp_ready;purged_ok
// calls     0x005D439F 0x005D4448 0x00644EF2 0x006470A6


// Original inline-assembly reader (VC6 never emits this neg/lea/shr form):
// loads the DWORD that ends at p+2 and keeps its high word, i.e. the
// little-endian 16-bit value at p. ECX is saved around the block.
static inline DWORD movie_packet_read16(const unsigned char *p) {
    __asm {
        push ecx
        mov eax, p
        mov ecx, 2
        mov eax, dword ptr [eax + ecx - 4]
        neg ecx
        lea ecx, [ecx*8 + 0x20]
        shr eax, cl
        pop ecx
    }
}

int __fastcall media_decode_motion_packet(MediaRuntime *runtime, unsigned char *packet) {
    // The image homes flagOK at -4, the four read16 cursors at -8,
    // the raw block count at -0x14 and packed_count at -0x18. The packet's block count
    // and its later byte size are different locals whose dead homes can pack;
    // a shared count/size variable ranked ahead of the flag and cursors.
    int flagOK = 1;
    // One cursor per read (em r26): a shared cursor counts 12 references and
    // takes the flag's home. Four cursors of count 3 retain the native packing.
    const unsigned char *p0 = packet;
    unsigned char *const previous_frame = runtime->owned_heap_63c;
    runtime->owned_heap_63c = runtime->owned_heap_638;
    runtime->owned_heap_638 = previous_frame;

    const DWORD motion_count = movie_packet_read16(p0);
    runtime->motion_vector_count = motion_count;
    const unsigned char *p2 = packet + 2;
    DWORD blocks = movie_packet_read16(p2);
    runtime->decoder_packet_value_624 = blocks;
    const unsigned char *p4 = packet + 4;
    const DWORD packed_count = movie_packet_read16(p4);
    runtime->decoder_packet_value_628 = packed_count;
    const unsigned char *p6 = packet + 6;
    const DWORD index_width = movie_packet_read16(p6);
    runtime->decoder_packet_value_62c = index_width;

    if (motion_count != 0) {
        if (static_cast<int>(motion_count) > runtime->decoder_capacity_630) {
            if (runtime->motion_coordinates != 0) {
                free(runtime->motion_coordinates);
                runtime->motion_coordinates = 0;
                runtime->decoder_capacity_630 = 0;
            }
            if (runtime->motion_pixel_offsets != 0) {
                free(runtime->motion_pixel_offsets);
                runtime->motion_pixel_offsets = 0;
            }
        }
        if (runtime->motion_coordinates == 0) {
            runtime->motion_coordinates = static_cast<MediaMotionCoordinate *>(
                malloc(motion_count * 8));
            runtime->decoder_capacity_630 = motion_count;
        }
        if (runtime->motion_pixel_offsets == 0) {
            runtime->motion_pixel_offsets = static_cast<int *>(
                malloc(motion_count * 4));
            runtime->decoder_capacity_630 = motion_count;
        }
        if (runtime->motion_coordinates == 0) flagOK = 0;
        if (runtime->motion_pixel_offsets == 0) flagOK = 0;
    }

    int block_count = packed_count + blocks;
    if (block_count != 0) {
        if (block_count > runtime->decoder_capacity_634 &&
            runtime->decoded_pixel_blocks != 0) {
            free(runtime->decoded_pixel_blocks);
            runtime->decoded_pixel_blocks = 0;
        }
        if (runtime->decoded_pixel_blocks == 0) {
            runtime->decoded_pixel_blocks =
                static_cast<MediaDecodedPixelBlock4x4 *>(malloc(block_count << 4));
            runtime->decoder_capacity_634 = block_count;
        }
        if (runtime->decoded_pixel_blocks == 0) return 0;
    }

    // The failed guard returns its tested value in eax; the decode arm
    // reloads flagOK before the final call's stack cleanup (0x5D3DE3).
    // WORKAROUND(volatile): retain that initial value copy and its separate
    // result lifetime; VC6 otherwise merges it into a reload after the join.
    int result = *(volatile int *)&flagOK;
    if (result != 0) {
        // One `bytes` for the header size and the packed-block size: the image
        // homes both at [ebp-8] (0x5D3C29 reads the header size, 0x5D3C61 stores
        // the packed size there); slot model 5 -> 2 membership moves.
        int bytes =
            (static_cast<int>(motion_count * 20 + 0x1f) >> 3) & ~3;
        const DWORD component_count = motion_count * 2;
        // A payload cursor distinct from the packet parameter stays in edx
        // through both motion loops. Keep advancing that same cursor through
        // the raw and packed sections, rather than introducing a packed-data
        // pointer whose longer register lifetime displaces the packed count.
        unsigned char *data = packet + 0xc;
        DWORD bit_position = component_count * 10 - 10;
        int *component = reinterpret_cast<int *>(runtime->motion_coordinates) +
                         component_count;
        for (DWORD remaining = component_count; remaining > 0; --remaining) {
            int value = *reinterpret_cast<const DWORD *>(
                            data + (bit_position >> 3)) >> (bit_position & 7);
            bit_position -= 10;
            value &= 0x3ff;
            if (value & 0x200) value |= 0xfffffc00;
            *--component = value;
        }

        const int *const rows = runtime->motion_row_offsets +
                                runtime->descriptor->output_height;
        for (int i = 0; i < static_cast<int>(motion_count); ++i) {
            runtime->motion_pixel_offsets[i] =
                rows[runtime->motion_coordinates[i].y] +
                runtime->motion_coordinates[i].x;
        }

        data += bytes;
        const DWORD raw_bytes = blocks * sizeof(MediaDecodedPixelBlock4x4);
        if (raw_bytes != 0) {
            memcpy(runtime->decoded_pixel_blocks, data, raw_bytes);
        }
        // Advance the cursor before computing the packed size: the image
        // homes them in that order (0x5D3C5E, then 0x5D3C61).
        data += raw_bytes;
        bytes = packed_count * 8;
        if (bytes != 0) {
            MediaDecodedPixelBlock4x4 *block = runtime->decoded_pixel_blocks + blocks;
            const unsigned char *run = data;
            for (int k = 0; k < static_cast<int>(packed_count); ++k) {
                DWORD selectors = *reinterpret_cast<const DWORD *>(run + 4);
                block->pixels[0xf] = run[selectors & 3];
                selectors >>= 2;
                block->pixels[0xe] = run[selectors & 3];
                selectors >>= 2;
                block->pixels[0xd] = run[selectors & 3];
                selectors >>= 2;
                block->pixels[0xc] = run[selectors & 3];
                selectors >>= 2;
                block->pixels[0xb] = run[selectors & 3];
                selectors >>= 2;
                block->pixels[0xa] = run[selectors & 3];
                selectors >>= 2;
                block->pixels[9] = run[selectors & 3];
                selectors >>= 2;
                block->pixels[8] = run[selectors & 3];
                selectors >>= 2;
                block->pixels[7] = run[selectors & 3];
                selectors >>= 2;
                block->pixels[6] = run[selectors & 3];
                selectors >>= 2;
                block->pixels[5] = run[selectors & 3];
                selectors >>= 2;
                block->pixels[4] = run[selectors & 3];
                selectors >>= 2;
                block->pixels[3] = run[selectors & 3];
                selectors >>= 2;
                block->pixels[2] = run[selectors & 3];
                selectors >>= 2;
                block->pixels[1] = run[selectors & 3];
                selectors >>= 2;
                block->pixels[0] = run[selectors & 3];
                run += 8;
                ++block;
            }
        }

        // WORKAROUND(decl): reuse the spent raw count for the frame count.
        // At 0x5D3D7D VC6 copies ECX to ESI before multiplying by EAX.
        blocks = (runtime->descriptor->output_width *
                  runtime->descriptor->output_height) >> 4;
        if ((index_width * blocks + 0x1f) & 0xffffffe0) {
            media_unpack_block_indices(runtime->motion_block_indices, data + bytes,
                       blocks, index_width);
        }
        media_compose_motion_frame(runtime->motion_block_indices, runtime->owned_heap_63c,
                   runtime->owned_heap_638,
                   runtime->motion_vector_count,
                   runtime->motion_pixel_offsets,
                   runtime->decoded_pixel_blocks,
                   runtime->descriptor->output_width,
                   runtime->descriptor->output_width >> 2,
                   runtime->descriptor->output_height >> 2);
        result = flagOK;
    }
    return result;
}

// ORIGINAL: 0x005D3DF0 sub_5d3df0 0x005D3DF0-0x005D3F48 FILE BYTE_EXACT
// symbol    ?media_start_motion_frame@@YIHPAUMediaRuntime@@PAE@Z
// size      344 bytes
// prototype
// callers   ?   call targets   3
// kind      game
// flags     hidden;sp_ready;purged_ok
// calls     0x005D427C 0x006470A6 0x00644EF2
// TRIED: __fastcall(this,a2) signature chosen from the ecx=this / edx=a2 register reads at entry; PROPOSAL below. Landed at 0.88 mnemonic similarity - remaining divergence is prologue register-save scheduling, not logic.
// REWRITTEN 2026-11-07 as plain field arithmetic (0.905). The `result` local
//        gives the image's `mov eax, ebx` return and stack-homed frame_base;
//        the residual is scheduling (xor ebx and mov eax,1 placement).
int __fastcall media_start_motion_frame(MediaRuntime *runtime, unsigned char *frame_base) {
  int result = 0;
  const DWORD saved_index = runtime->palette_entry_count;
  // The image divides the aligned area as signed (cdq) below.
  const int allocation_size =
      (runtime->descriptor->output_width *
           runtime->descriptor->output_height + 0x0f) & 0xfffffff0;

  if (runtime->owned_heap_638 != 0) {
    free(runtime->owned_heap_638);
    runtime->owned_heap_638 = 0;
  }
  if (runtime->owned_heap_63c != 0) {
    free(runtime->owned_heap_63c);
    runtime->owned_heap_63c = 0;
  }
  if (runtime->motion_row_offsets != 0) {
    free(runtime->motion_row_offsets);
    runtime->motion_row_offsets = 0;
  }
  if (runtime->motion_block_indices != 0) {
    free(runtime->motion_block_indices);
    runtime->motion_block_indices = 0;
  }

  runtime->owned_heap_638 = static_cast<unsigned char *>(malloc(allocation_size));
  runtime->owned_heap_63c = static_cast<unsigned char *>(malloc(allocation_size));
  runtime->motion_row_offsets = static_cast<int *>(
      malloc(runtime->descriptor->output_height << 3));
  runtime->motion_block_indices = static_cast<unsigned int *>(
      malloc(allocation_size / 16 << 2));

  if (runtime->owned_heap_638 != 0 && runtime->owned_heap_63c != 0 &&
      runtime->motion_row_offsets != 0 && runtime->motion_block_indices != 0) {
    int value = -static_cast<int>(runtime->descriptor->output_width *
                                  runtime->descriptor->output_height);
    for (DWORD index = 0;
         index < runtime->descriptor->output_height * 2; ++index) {
      runtime->motion_row_offsets[index] = value;
      value += runtime->descriptor->output_width;
    }
    media_refpack_decode(reinterpret_cast<unsigned short *>(
                   frame_base + (saved_index + 4) * 3),
               runtime->owned_heap_638, 1);
    result = 1;
  }
  return result;
}

// ORIGINAL: 0x005D3F50 sub_5d3f50 0x005D3F50-0x005D4014 FILE BYTE_EXACT
// symbol    @media_build_palette_words@4
// TRIED: signature cdecl() -> fastcall(int *param_1); evidence: ecx read directly at entry (dereferenced once for an object pointer, re-read every loop iteration), no stack access, plain `ret` (no callee-pop). Dropped Ghidra's explicit `& 0x1f` shift masks per the known lever (extra `and`); still MISMATCH at #4, likely register-allocation/prologue shape for the three precomputed shift amounts.
// working copy - scaffold materialised by --work
// size      196 bytes
// prototype
// callers   1   call targets   0
// kind      game
// flags     hidden;sp_ready;purged_ok
// calls     (none)


extern "C" void __fastcall media_build_palette_words(MediaRuntime *runtime) {
    const unsigned int shift_red = 8 - runtime->descriptor->pixel_format.red_bits;
    const unsigned int shift_green = 8 - runtime->descriptor->pixel_format.green_bits;
    const unsigned int shift_blue = 8 - runtime->descriptor->pixel_format.blue_bits;

    for (int index = 0; index < 256; ++index) {
        MediaDescriptor *const d = runtime->descriptor;
        unsigned int result = (d->palette_rgb_triplets_b0[index * 3 + 1] >> shift_green) << d->pixel_format.green_shift;
        result |= (d->palette_rgb_triplets_b0[index * 3] >> shift_red) << d->pixel_format.red_shift;
        result |= (d->palette_rgb_triplets_b0[index * 3 + 2] >> shift_blue) << d->pixel_format.blue_shift;
        if (d->flags & 0x40)
            result |= result << 0x10;
        d->palette_lookup.entries[index] = result;
    }
}

// ORIGINAL: 0x005D4020 sub_5d4020 0x005D4020-0x005D4231 FILE BYTE_EXACT
// symbol    ?media_write_motion_frame@@YIXPAUMediaRuntime@@PAE1H@Z
// REWRITTEN 2026-11-07 from the image (0.93): for-loops, intrinsic memcpy
//        rows, flags&0x40 picks the dword path first. Residual: the image
//        homes dest on the stack in the 8-bit path; here it stays in edx.
// TRIED: not chased past the first instruction (MISMATCH #0 'push' vs 'sub', 62% mnemonic similarity) - __fastcall(this, dest, int, int) reproduces the `ret 8` pop count and the edx-as-second- register-arg evidence (no `mov ebp,esp` frame, `[esp+0x10]` live from entry with no stack spill) but the prologue's register-save order still differs. Structurally follows the raw disassembly's three shapes (mode==8 raw copy via media_double_pixels, else 2-byte-per-pixel CLUT unrolled x8, else 4-byte-per-pixel CLUT unrolled x8).
// working copy - scaffold materialised by --work
// size      529 bytes
// prototype
// callers   1   call targets   1
// kind      game
// flags     hidden;sp_ready;purged_ok
// calls     0x005D271D


void __fastcall media_write_motion_frame(MediaRuntime *runtime, unsigned char *dest,
                           unsigned char *unusedStackArg, int destStride) {
    unsigned char *src = runtime->owned_heap_638;
    DWORD row;
    (void)unusedStackArg;
    if (runtime->descriptor->pixel_format.total_component_bits == 8) {
        unsigned char *d8 = dest;
        if ((runtime->descriptor->flags & 0x40) != 0) {
            media_double_pixels(reinterpret_cast<unsigned int *>(src), d8,
                       static_cast<int>(runtime->descriptor->output_width *
                                        runtime->descriptor->output_height));
            return;
        }
        for (row = 0; row < runtime->descriptor->output_height; ++row) {
            memcpy(d8, src, runtime->descriptor->output_width);
            src += runtime->descriptor->output_width;
            d8 += (destStride >> 2) * 4;
        }
        return;
    }

    const DWORD *const clut = runtime->descriptor->palette_lookup.entries;
    if ((runtime->descriptor->flags & 0x40) != 0) {
        DWORD *out = reinterpret_cast<DWORD *>(dest);
        for (row = 0; row < runtime->descriptor->output_height; ++row) {
            for (DWORD column = 0;
                 column < runtime->descriptor->output_width; column += 8) {
                out[0] = clut[src[0]];
                out[1] = clut[src[1]];
                out[2] = clut[src[2]];
                out[3] = clut[src[3]];
                out[4] = clut[src[4]];
                out[5] = clut[src[5]];
                out[6] = clut[src[6]];
                out[7] = clut[src[7]];
                src += 8;
                out += 8;
            }
            out += (destStride - runtime->descriptor->output_width * 4) >> 2;
        }
        return;
    }

    unsigned short *out = reinterpret_cast<unsigned short *>(dest);
    for (row = 0; row < runtime->descriptor->output_height; ++row) {
        for (DWORD column = 0;
             column < runtime->descriptor->output_width; column += 8) {
            out[0] = static_cast<unsigned short>(clut[src[0]]);
            out[1] = static_cast<unsigned short>(clut[src[1]]);
            out[2] = static_cast<unsigned short>(clut[src[2]]);
            out[3] = static_cast<unsigned short>(clut[src[3]]);
            out[4] = static_cast<unsigned short>(clut[src[4]]);
            out[5] = static_cast<unsigned short>(clut[src[5]]);
            out[6] = static_cast<unsigned short>(clut[src[6]]);
            out[7] = static_cast<unsigned short>(clut[src[7]]);
            src += 8;
            out += 8;
        }
        out += (destStride - runtime->descriptor->output_width * 2) >> 1;
    }
}
