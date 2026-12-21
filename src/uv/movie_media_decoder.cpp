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

// The pinned image credits the EA uV/uV2 1.50 player at file offset 0x291F08.
// This is subsystem provenance, not proof of per-function original modules
// or permission to replace these mappings with an unverified dependency.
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

// MPEG DCT coefficient table zero (ISO/IEC 13818-2, Table B-14).
// Each prefix has a positive and negative code, in that order. The
// secondary lookup already consumed eight bits for the long prefixes.
#define MAD_CODE(bits, prefix, run, level, sign) \
    { (bits), ((run) << 10) | (((sign) ? -(level) : (level)) & 1023), \
      0, (((prefix) << 1) | (sign)) << (16 - (bits)) }
#define MAD_VLC(width, prefix, run, level) \
    MAD_CODE((width) > 12 ? (width) - 7 : (width) + 1, prefix, run, level, 0), \
    MAD_CODE((width) > 12 ? (width) - 7 : (width) + 1, prefix, run, level, 1),

// RECOVERY_OBJECT: v1 0x00695B58 ?movie_media_decoder_static_storage@@3UMediaDecoderStaticStorage@@A
MediaDecoderStaticStorage movie_media_decoder_static_storage = {
    {
        MAD_VLC(2, 0x3, 0, 1)

        MAD_VLC(3, 0x3, 1, 1)

        MAD_VLC(4, 0x4, 0, 2)
        MAD_VLC(4, 0x5, 2, 1)

        MAD_VLC(5, 0x5, 0, 3)
        MAD_VLC(5, 0x7, 3, 1)
        MAD_VLC(5, 0x6, 4, 1)

        MAD_VLC(6, 0x6, 1, 2)
        MAD_VLC(6, 0x7, 5, 1)
        MAD_VLC(6, 0x5, 6, 1)
        MAD_VLC(6, 0x4, 7, 1)

        MAD_VLC(7, 0x6, 0, 4)
        MAD_VLC(7, 0x4, 2, 2)
        MAD_VLC(7, 0x7, 8, 1)
        MAD_VLC(7, 0x5, 9, 1)

        MAD_VLC(8, 0x26, 0, 5)
        MAD_VLC(8, 0x21, 0, 6)
        MAD_VLC(8, 0x25, 1, 3)
        MAD_VLC(8, 0x24, 3, 2)
        MAD_VLC(8, 0x27, 10, 1)
        MAD_VLC(8, 0x23, 11, 1)
        MAD_VLC(8, 0x22, 12, 1)
        MAD_VLC(8, 0x20, 13, 1)

        MAD_VLC(10, 0xa, 0, 7)
        MAD_VLC(10, 0xc, 1, 4)
        MAD_VLC(10, 0xb, 2, 3)
        MAD_VLC(10, 0xf, 4, 2)
        MAD_VLC(10, 0x9, 5, 2)
        MAD_VLC(10, 0xe, 14, 1)
        MAD_VLC(10, 0xd, 15, 1)
        MAD_VLC(10, 0x8, 16, 1)

        MAD_VLC(12, 0x1d, 0, 8)
        MAD_VLC(12, 0x18, 0, 9)
        MAD_VLC(12, 0x13, 0, 10)
        MAD_VLC(12, 0x10, 0, 11)
        MAD_VLC(12, 0x1b, 1, 5)
        MAD_VLC(12, 0x14, 2, 4)
        MAD_VLC(12, 0x1c, 3, 3)
        MAD_VLC(12, 0x12, 4, 3)
        MAD_VLC(12, 0x1e, 6, 2)
        MAD_VLC(12, 0x15, 7, 2)
        MAD_VLC(12, 0x11, 8, 2)
        MAD_VLC(12, 0x1f, 17, 1)
        MAD_VLC(12, 0x1a, 18, 1)
        MAD_VLC(12, 0x19, 19, 1)
        MAD_VLC(12, 0x17, 20, 1)
        MAD_VLC(12, 0x16, 21, 1)

        MAD_VLC(13, 0x1a, 0, 12)
        MAD_VLC(13, 0x19, 0, 13)
        MAD_VLC(13, 0x18, 0, 14)
        MAD_VLC(13, 0x17, 0, 15)
        MAD_VLC(13, 0x16, 1, 6)
        MAD_VLC(13, 0x15, 1, 7)
        MAD_VLC(13, 0x14, 2, 5)
        MAD_VLC(13, 0x13, 3, 4)
        MAD_VLC(13, 0x12, 5, 3)
        MAD_VLC(13, 0x11, 9, 2)
        MAD_VLC(13, 0x10, 10, 2)
        MAD_VLC(13, 0x1f, 22, 1)
        MAD_VLC(13, 0x1e, 23, 1)
        MAD_VLC(13, 0x1d, 24, 1)
        MAD_VLC(13, 0x1c, 25, 1)
        MAD_VLC(13, 0x1b, 26, 1)

        MAD_VLC(14, 0x1f, 0, 16)
        MAD_VLC(14, 0x1e, 0, 17)
        MAD_VLC(14, 0x1d, 0, 18)
        MAD_VLC(14, 0x1c, 0, 19)
        MAD_VLC(14, 0x1b, 0, 20)
        MAD_VLC(14, 0x1a, 0, 21)
        MAD_VLC(14, 0x19, 0, 22)
        MAD_VLC(14, 0x18, 0, 23)
        MAD_VLC(14, 0x17, 0, 24)
        MAD_VLC(14, 0x16, 0, 25)
        MAD_VLC(14, 0x15, 0, 26)
        MAD_VLC(14, 0x14, 0, 27)
        MAD_VLC(14, 0x13, 0, 28)
        MAD_VLC(14, 0x12, 0, 29)
        MAD_VLC(14, 0x11, 0, 30)
        MAD_VLC(14, 0x10, 0, 31)

        MAD_VLC(15, 0x18, 0, 32)
        MAD_VLC(15, 0x17, 0, 33)
        MAD_VLC(15, 0x16, 0, 34)
        MAD_VLC(15, 0x15, 0, 35)
        MAD_VLC(15, 0x14, 0, 36)
        MAD_VLC(15, 0x13, 0, 37)
        MAD_VLC(15, 0x12, 0, 38)
        MAD_VLC(15, 0x11, 0, 39)
        MAD_VLC(15, 0x10, 0, 40)
        MAD_VLC(15, 0x1f, 1, 8)
        MAD_VLC(15, 0x1e, 1, 9)
        MAD_VLC(15, 0x1d, 1, 10)
        MAD_VLC(15, 0x1c, 1, 11)
        MAD_VLC(15, 0x1b, 1, 12)
        MAD_VLC(15, 0x1a, 1, 13)
        MAD_VLC(15, 0x19, 1, 14)

        MAD_VLC(16, 0x13, 1, 15)
        MAD_VLC(16, 0x12, 1, 16)
        MAD_VLC(16, 0x11, 1, 17)
        MAD_VLC(16, 0x10, 1, 18)
        MAD_VLC(16, 0x14, 6, 3)
        MAD_VLC(16, 0x1a, 11, 2)
        MAD_VLC(16, 0x19, 12, 2)
        MAD_VLC(16, 0x18, 13, 2)
        MAD_VLC(16, 0x17, 14, 2)
        MAD_VLC(16, 0x16, 15, 2)
        MAD_VLC(16, 0x15, 16, 2)
        MAD_VLC(16, 0x1f, 27, 1)
        MAD_VLC(16, 0x1e, 28, 1)
        MAD_VLC(16, 0x1d, 29, 1)
        MAD_VLC(16, 0x1c, 30, 1)
        MAD_VLC(16, 0x1b, 31, 1)
    },
    {   // MPEG default intra quantization matrix
         8, 16, 19, 22, 26, 27, 29, 34,
        16, 16, 22, 24, 27, 29, 34, 37,
        19, 22, 26, 27, 29, 34, 34, 38,
        22, 22, 26, 27, 29, 34, 37, 40,
        22, 26, 27, 29, 32, 35, 40, 48,
        26, 27, 29, 32, 35, 40, 48, 58,
        26, 27, 29, 34, 38, 46, 56, 69,
        27, 29, 35, 38, 46, 56, 69, 83
    }
};
#undef MAD_VLC
#undef MAD_CODE

// VC6 combines the contributions before and after the MAD lookup tables
// into the unnamed section at 0x009C3000, stripping the $ suffixes.
#pragma data_seg("$IDCT")
// RECOVERY_OBJECT: v1 0x009C3000 ?movie_media_idct_storage@@3UMediaDecoderIdctStorage@@A
MediaDecoderIdctStorage movie_media_idct_storage = {
    0, NULL, {0},
    {0x5A82799A, // round(2^31 / sqrt(2))
     0x3F0A8BD4, // sqrt(2) * sin(pi/8)
     0x3FA73D75, // sqrt(2) * cos(pi/8)
     0x3EC3EF15, // sin(pi/8)
     0x59C00000}, // 1.5 * 2^52
    {0}
};
#pragma data_seg()

#pragma data_seg("UVA_DATA")
// RECOVERY_OBJECT: v1 0x009C5000 ?movie_media_transform_workspace@@3UMediaTransformWorkspace@@A
MediaTransformWorkspace movie_media_transform_workspace = {0};
// The conversion tables start with the 64-entry block scale lookup at
// 0x9C5820, followed by the 12-byte bit state and three adjacent
// 128-DWORD color banks. The remap table follows those banks exactly.
// RECOVERY_OBJECT: v2 0x009C5820 0x009C9594 ?movie_media_conversion_tables@@3UMediaConversionTableStorage@@A 0x005CC940
MediaConversionTableStorage movie_media_conversion_tables = {0};

#pragma data_seg()

// The coefficient table immediately precedes the run dispatch table in the
// DWORD-aligned assembly contribution. VC6 aligns a C++ definition to 8.
// RECOVERY_OBJECT: v1 0x009C9594 ?movie_media_coefficient_tables@@3UMediaCoefficientTableStorage@@A
extern MediaCoefficientTableStorage movie_media_coefficient_tables;
// RECOVERY_OBJECT: v1 0x009B2D64 ?movie_media_decoder_process_storage@@3UMediaDecoderProcessStorage@@A
MediaDecoderProcessStorage movie_media_decoder_process_storage;
// RECOVERY_OBJECT: v1 0x009C314C ?movie_media_decoder_tables@@3UMediaDecoderTableStorage@@A
extern MediaDecoderTableStorage movie_media_decoder_tables;

#pragma data_seg("$READER")
// The frame bit reader is three globals, not one 12-byte object: cursor,
// accumulator and bit count at 0x009C464C/50/54. 0x005D2E70 loads the
// accumulator before the bit count on its record-mode-0 path, which VC6
// emits only when the fields are separate objects (through one struct it
// reloads the count first, 515/517). The struct-era identity
// (movie_media_frame_bit_state) is retained on the cursor.
// RECOVERY_OBJECT: v4 0x009C464C ?movie_media_frame_bit_state@@3UMovieDecoderBitState@@A target ?movie_media_frame_bit_cursor@@3PBEB
const uint8_t *movie_media_frame_bit_cursor = NULL;
// RECOVERY_OBJECT: v2 0x009C4650 0x009C4654 ?movie_media_frame_bit_accumulator@@3IA 0x005D3837
uint32_t movie_media_frame_bit_accumulator = 0;
// RECOVERY_OBJECT: v1 0x009C4654 ?movie_media_frame_bit_count@@3HA
int32_t movie_media_frame_bit_count = 0;
#pragma data_seg()

/*
Purpose: Decode one 64-coefficient block for the movie codec: dequant the DC
         term through the table at 0x009C5820, then walk coefficients 63..1
         through the dispatch table at 0x009C9AA8 - zero runs, direct table
         dequant, negated dequant, the two-zero arm through 0x009C95A4, and
         the ZRL run arm walking 0x009C95A4/0x009C95A0 while the escape count
         lasts - refilling the accumulator a byte at a time whenever fewer
         than 8 bits remain, and publishing the cursor/accumulator/count back
         to their slots on the way out.

// symbol    ?sub_5cf150@@YAHXZ
// size      416 bytes
// prototype int (__cdecl sub_5cf150)(void)
// callers   3   call targets   0
// kind      game
// flags     hidden;sp_ready;purged_ok
// calls     (none)
Status: Coverage transcription - unclaimed body (the original keeps the
        bit-reader state register-resident across the whole switch; this
        spelling re-reads the globals, diverging at instruction 0 - seed
        TRIED).
*/

// 0x005CF150 is assembled from src/uv/movie_media_decoder_uv.asm: it dispatches
// through an eight-entry code-pointer table in UVA_DATA (0x009C9AA8), which
// VC6 inline asm cannot emit. Its callers below name the assembled symbol.

// The first five source-owned coefficient words are the exact operands read
// at 009C9594..009C95A4. They remain part of the shared decoder table window.
// The TRIED lines in this family retain superseded General-transcript history.

// Source-owned 005CF5C7 and 005CF852 row converters. Their table slices are
// the three observed 128-DWORD banks at the front of the shared conversion
// owner; the source indices select entries using bits 17..23.

// Mapped IDCT block pipeline owned beside its shared decoder workspace.
/*
Purpose: One 8-point inverse DCT row, the butterfly half of the movie codec's
         IDCT: reads the eight coefficients through the incoming ESI table
         pointer, mixes them through the fixed constants at 0x009C3018..28,
         and writes the eight spatial samples to the row pointer that
         *reinterpret_cast<int *>(0x009C3004) currently holds.

         The register channel: the source pointer arrives in ESI with no
         stack or register-argument convention behind it (the sibling
         0x005D2B20/0x5D2C0A finding), so the parameter here is that value
         made explicit - the caller below passes its own table literals.
         The two fp sums are stored as doubles into the scratch slots at
         0x009C3008/0x009C3010 exactly as the image does, and their low
         dwords are what feed the integer butterfly.
*/

typedef int int32_t;
typedef unsigned int uint32_t;
typedef short int16_t;
typedef unsigned short uint16_t;
typedef signed char int8_t;
typedef unsigned char uint8_t;
typedef int int32;
typedef unsigned int uint32;
typedef short int16;
typedef unsigned short uint16;
// `char`, NOT `signed char`. They are distinct MSVC types and mangle
// differently - D against C - and the catalogue's `int8` means the first:
// counted over every catalogued mangled name, `PAD` appears 508 times and
// `PAC` once. Spelling it `signed char` made 150 derived prototypes emit a
// symbol no target object holds. `int8_t` keeps its C meaning below; neither
// catalogue ever uses it.
typedef char int8;
typedef unsigned char uint8;

// The 3x3 numerical member bodies are consolidated in src/jackal/vector.cpp.

// IMA ADPCM nibble -> step-index adjustment, pre-scaled by 64 so the index
// itself travels as a byte offset: the eight dwords are {-1,-1,-1,-1,2,4,6,8}
// times 64, and the 0x1600 clamp below is 88 * 64, the IMA step index's own
// maximum. Image .data at 0x00694DF4.
// Pinned image initial bytes: eight prefix words, 89 rows of 16 deltas,
// eight adjustments, then four zero state words. Every delta was compared
// with the original, including signed nibbles and the final step of 32767.
// Earlier seed notes describing these lookup words as zero were incorrect.
#define MEDIA_ADPCM_MAG(s, n) (((s) >> 3) + (((n) & 1) ? ((s) >> 2) : 0) + (((n) & 2) ? ((s) >> 1) : 0) + (((n) & 4) ? (s) : 0))
#define MEDIA_ADPCM_ROW(s) MEDIA_ADPCM_MAG(s, 0), MEDIA_ADPCM_MAG(s, 1), MEDIA_ADPCM_MAG(s, 2), MEDIA_ADPCM_MAG(s, 3), MEDIA_ADPCM_MAG(s, 4), MEDIA_ADPCM_MAG(s, 5), MEDIA_ADPCM_MAG(s, 6), MEDIA_ADPCM_MAG(s, 7), -MEDIA_ADPCM_MAG(s, 0), -MEDIA_ADPCM_MAG(s, 1), -MEDIA_ADPCM_MAG(s, 2), -MEDIA_ADPCM_MAG(s, 3), -MEDIA_ADPCM_MAG(s, 4), -MEDIA_ADPCM_MAG(s, 5), -MEDIA_ADPCM_MAG(s, 6), -MEDIA_ADPCM_MAG(s, 7)
// Access-window binding: native coefficient readers at 0x005CDB90/0x005CDD10
// overlap the first delta row; 0x005CE6E3 owns the four trailing state writes.
// This groups proven storage accesses, not a recovered original declaration.
// RECOVERY_OBJECT: v2 0x00693794 0x00694E24 ?MediaAdpcmTables@@3UMediaAdpcmStorage@@A 0x005CE6E3
MediaAdpcmStorage MediaAdpcmTables = {
    {0, 240, 460, 392, 0, 0, -208, -220,
     MEDIA_ADPCM_ROW(7), MEDIA_ADPCM_ROW(8), MEDIA_ADPCM_ROW(9),
     MEDIA_ADPCM_ROW(10), MEDIA_ADPCM_ROW(11), MEDIA_ADPCM_ROW(12),
     MEDIA_ADPCM_ROW(13), MEDIA_ADPCM_ROW(14), MEDIA_ADPCM_ROW(16),
     MEDIA_ADPCM_ROW(17), MEDIA_ADPCM_ROW(19), MEDIA_ADPCM_ROW(21),
     MEDIA_ADPCM_ROW(23), MEDIA_ADPCM_ROW(25), MEDIA_ADPCM_ROW(28),
     MEDIA_ADPCM_ROW(31), MEDIA_ADPCM_ROW(34), MEDIA_ADPCM_ROW(37),
     MEDIA_ADPCM_ROW(41), MEDIA_ADPCM_ROW(45), MEDIA_ADPCM_ROW(50),
     MEDIA_ADPCM_ROW(55), MEDIA_ADPCM_ROW(60), MEDIA_ADPCM_ROW(66),
     MEDIA_ADPCM_ROW(73), MEDIA_ADPCM_ROW(80), MEDIA_ADPCM_ROW(88),
     MEDIA_ADPCM_ROW(97), MEDIA_ADPCM_ROW(107), MEDIA_ADPCM_ROW(118),
     MEDIA_ADPCM_ROW(130), MEDIA_ADPCM_ROW(143), MEDIA_ADPCM_ROW(157),
     MEDIA_ADPCM_ROW(173), MEDIA_ADPCM_ROW(190), MEDIA_ADPCM_ROW(209),
     MEDIA_ADPCM_ROW(230), MEDIA_ADPCM_ROW(253), MEDIA_ADPCM_ROW(279),
     MEDIA_ADPCM_ROW(307), MEDIA_ADPCM_ROW(337), MEDIA_ADPCM_ROW(371),
     MEDIA_ADPCM_ROW(408), MEDIA_ADPCM_ROW(449), MEDIA_ADPCM_ROW(494),
     MEDIA_ADPCM_ROW(544), MEDIA_ADPCM_ROW(598), MEDIA_ADPCM_ROW(658),
     MEDIA_ADPCM_ROW(724), MEDIA_ADPCM_ROW(796), MEDIA_ADPCM_ROW(876),
     MEDIA_ADPCM_ROW(963), MEDIA_ADPCM_ROW(1060), MEDIA_ADPCM_ROW(1166),
     MEDIA_ADPCM_ROW(1282), MEDIA_ADPCM_ROW(1411), MEDIA_ADPCM_ROW(1552),
     MEDIA_ADPCM_ROW(1707), MEDIA_ADPCM_ROW(1878), MEDIA_ADPCM_ROW(2066),
     MEDIA_ADPCM_ROW(2272), MEDIA_ADPCM_ROW(2499), MEDIA_ADPCM_ROW(2749),
     MEDIA_ADPCM_ROW(3024), MEDIA_ADPCM_ROW(3327), MEDIA_ADPCM_ROW(3660),
     MEDIA_ADPCM_ROW(4026), MEDIA_ADPCM_ROW(4428), MEDIA_ADPCM_ROW(4871),
     MEDIA_ADPCM_ROW(5358), MEDIA_ADPCM_ROW(5894), MEDIA_ADPCM_ROW(6484),
     MEDIA_ADPCM_ROW(7132), MEDIA_ADPCM_ROW(7845), MEDIA_ADPCM_ROW(8630),
     MEDIA_ADPCM_ROW(9493), MEDIA_ADPCM_ROW(10442), MEDIA_ADPCM_ROW(11487),
     MEDIA_ADPCM_ROW(12635), MEDIA_ADPCM_ROW(13899), MEDIA_ADPCM_ROW(15289),
     MEDIA_ADPCM_ROW(16818), MEDIA_ADPCM_ROW(18500), MEDIA_ADPCM_ROW(20350),
     MEDIA_ADPCM_ROW(22385), MEDIA_ADPCM_ROW(24623), MEDIA_ADPCM_ROW(27086),
     MEDIA_ADPCM_ROW(29794), MEDIA_ADPCM_ROW(32767)},
    {-64, -64, -64, -64, 128, 256, 384, 512}, 0, 0, 0, 0
};
#undef MEDIA_ADPCM_ROW
#undef MEDIA_ADPCM_MAG

// THE REST OF THE IMA ADPCM DECODER'S STATE, and the delta table. All four
// state words are zero in the shipped .data (they are decoder state, not
// data), so the evidence for the names is the arithmetic:
//   * 0x00694E14 and 0x00694E18 are filled from the two HALVES of one dword
//     the caller hands in - `(short)*param_6` and `(short)(*param_6 >> 16)` -
//     are clamped to [-32768, 32767] and written back as the two halves of
//     the caller's dword. That is a stereo predictor pair.
//   * 0x00694E1C and 0x00694E20 do the same with the second dword, are
//     adjusted by the eight-word index table and clamped to
//     [0, 0x1600] = [0, 88 * 64],
//     the IMA step index. That is the matching step-index pair.
//   * 0x006937B4 is indexed `(nibble * 4) + step_index`, i.e. [code][index],
//     and its first row reads 0,1,3,4,7,8,10,11 - exactly step 7 split by the
//     three magnitude bits of an IMA nibble. 89 rows of 16 dwords.
// Preserve the native byte-offset interpretation, including unaligned input
// offsets, without an unaligned int dereference. This is not a bounds waiver.

// THE MOVIE CODEC'S RUNTIME-FILLED LOOKUP TABLES. All four are zero in the
// shipped .data and filled before use, so image_data.py has nothing to read
// at any of them; the names come from how the bodies index them, which is the
// evidence the anonymous-global rule asks for.
//
// Three 512-entry word tables indexed by three DISJOINT 9-bit fields of one
// accumulated sum - sub_5d2761 forms `(sum >> 23)`, `(sum >> 11) & 0x1ff` and
// `sum & 0x1ff` and adds one entry from each - plus a 256-entry byte remap
// that sub_5ceb12 packs two at a time into each output word.

// A second tier of the same family, named from the lane each one indexes.
// sub_5d2834 / sub_5d2901 build a sum and pull one entry per BYTE lane out of
// it - `[sum >> 0x18]`, `[sum & 0xff]`, `[(sum >> 8) & 0xff]` - so each of
// these is a 256-entry-per-byte-value contribution table for one lane.
// sub_5d1b88 / sub_5d2037 index these three by three DIFFERENT coefficient
// streams rather than by byte lanes: `data[i]`, `tables[i]` and
// `tables[0x40 + i]` respectively.

// 0x005CEB12 is assembled from src/uv/movie_media_idct.asm: its eight
// `[ebp*1+disp32]` stores (89 04 2D) are a form VC6 inline asm rewrites as
// `[ebp+disp8]`. The declaration in general.h names the assembled symbol.

// Existing mapped product helpers share this decoder source owner.
// Keep one implementation of the pixel-lane decoding arithmetic.
extern "C" void __fastcall sub_5d2d20(BYTE *src, int mode, int stride,
                                      BYTE *dst, int adjust);
void __fastcall sub_5d2e00(BYTE *src, int byte_offset, int stride,
                           BYTE *dst, int adjust);

// The macroblock decoder 0x005D2E70 and its frame driver 0x005D35B0 (its
// only caller) follow 0x005D2E00 in the image and share this unit's non-/G6
// recipe: without /G6, 0x005D2E70 measures 515/517 against 388/517 with it,
// and 0x005D35B0's prologue defers `push edi` past the gate test as the
// non-/G6 compile does. 0x005D3980 onward prefers /G6
// (movie_media_decoder_g6.cpp).

// Hand-written 16.16 fixed multiply with carry rounding (imul; shl/shr; adc),
// the same asm helper movie_media.cpp defines (identical inline definition).
#pragma warning(disable : 4035)
inline int media_fixed_mul(int factor, int value) {
  __asm {
    push edx
    mov edx, factor
    mov eax, value
    imul edx
    shl edx, 16
    shr eax, 16
    adc eax, edx
    pop edx
  }
}
#pragma warning(default : 4035)

// The six-block decoder's shared bit reader, spelled as macros: every step
// reads and writes the three reader globals directly. The bit count compares
// unsigned (jae) in every refill.
#define MOVIE_BITS_REFILL()                                                  \
  if (static_cast<DWORD>(movie_media_frame_bit_count) < 0x10) {              \
    movie_media_frame_bit_accumulator |=                                     \
        static_cast<DWORD>(                                                  \
            *reinterpret_cast<const unsigned short *>(                       \
                movie_media_frame_bit_cursor))                               \
        << (0x10 - movie_media_frame_bit_count);                             \
    movie_media_frame_bit_count += 0x10;                                     \
    movie_media_frame_bit_cursor += 2;                                       \
  }
#define MOVIE_BITS_CONSUME(n)                                                \
  {                                                                          \
    movie_media_frame_bit_accumulator <<= (n);                               \
    movie_media_frame_bit_count -= (n);                                      \
    MOVIE_BITS_REFILL()                                                      \
  }
#define MOVIE_BLOCK_CODE(out)                                                \
  {                                                                          \
    code = movie_media_decoder_tables                                        \
               .block_prefix_words[movie_media_frame_bit_accumulator >> 26]; \
    count = code & 0xff;                                                     \
    movie_media_frame_bit_accumulator <<= count;                             \
    movie_media_frame_bit_count -= count;                                    \
    MOVIE_BITS_REFILL()                                                      \
    out = code >> 22;                                                        \
  }
#define MOVIE_FILL_BLOCK(block, row_words)                                   \
  {                                                                          \
    const int fill = movie_media_decoder_tables.decoded_coefficient_words[0];\
    int *row = reinterpret_cast<int *>(block);                               \
    for (int rows = 8; rows != 0; --rows) {                                  \
      row[0] = fill;                                                         \
      row[1] = fill;                                                         \
      row[2] = fill;                                                         \
      row[3] = fill;                                                         \
      row[4] = fill;                                                         \
      row[5] = fill;                                                         \
      row[6] = fill;                                                         \
      row[7] = fill;                                                         \
      row += (row_words);                                                    \
    }                                                                        \
  }
#define MOVIE_LUMA_BLOCK(bit, block, source)                                 \
  if ((flags & (bit)) == 0) {                                                \
    if (movie_decoder_huffman::decode_coefficients() == 1) {                                  \
      MOVIE_FILL_BLOCK(block, 0x10)                                          \
    } else {                                                                 \
      sub_5cef8a(block, 0x10);                                               \
    }                                                                        \
  } else {                                                                   \
    MOVIE_BLOCK_CODE(adjust)                                                 \
    sub_5d2d20(source, delta_mode, row_width, block, adjust - 0x40);         \
  }
#define MOVIE_CHROMA_BLOCK(bit, block, plane)                                \
  if ((flags & (bit)) == 0) {                                                \
    if (movie_decoder_huffman::decode_coefficients() == 1) {                                  \
      MOVIE_FILL_BLOCK(block, 8)                                             \
    } else {                                                                 \
      sub_5cef8a(block, 8);                                                  \
    }                                                                        \
  } else {                                                                   \
    MOVIE_BLOCK_CODE(adjust)                                                 \
    sub_5d2e00(coefficient_block, (plane), row_width, block, adjust - 0x40); \
  }

// ORIGINAL: 0x005D2D20 sub_5d2d20 0x005D2D20-0x005D2DF2 FILE BYTE_EXACT
// symbol    @sub_5d2d20@20
// TRIED: `extern "C" int __stdcall sub_5d2d20(int a1, int a2, int a3)` per the given def head - `test edx,edx` and `lea eax,[ecx+7]` read both registers with no matching stack loads, so two args (src ptr in ecx, mode in edx) are __fastcall register params, not part of a 3-int __stdcall; changed to `void __fastcall(char*,int,int,char*,char)` with 5 total params (2 register + 3 stack), void return (eax never set). `int step = stride * 4;` hoisted above the `if` (matching the unconditional `lea edi,[eax*4]` before the branch) gets close; best found is 83.6% mnemonic similarity (`--dir` picked /O1 framed over /O2 frameless) - remaining diff is a 4-instruction reorder of which register (edx vs ecx) holds `dst` while `adjust`/`i` are set up, which is register-allocation scheduling, not a control-flow gap.
// working copy - scaffold materialised by --work
// size      210 bytes
// prototype
// callers   1   call targets   0
// kind      game
// flags     hidden;sp_ready;purged_ok
// calls     (none)

typedef int int32_t;
typedef unsigned int uint32_t;
typedef short int16_t;
typedef unsigned short uint16_t;
typedef signed char int8_t;
typedef unsigned char uint8_t;
typedef int int32;
typedef unsigned int uint32;
typedef short int16;
typedef unsigned short uint16;
// `char`, NOT `signed char`. They are distinct MSVC types and mangle
// differently - D against C - and the catalogue's `int8` means the first:
// counted over every catalogued mangled name, `PAD` appears 508 times and
// `PAC` once. Spelling it `signed char` made 150 derived prototypes emit a
// symbol no target object holds. `int8_t` keeps its C meaning below; neither
// catalogue ever uses it.
typedef char int8;
typedef unsigned char uint8;
// `src` (ecx) and `mode` (edx) are __fastcall register args; `stride`,
// `dst` and `adjust` are the three stack args the `ret 0xc` pops - see
// TRIED above for the signature evidence.
extern "C" void __fastcall sub_5d2d20(BYTE *src, int mode, int stride,
                                      BYTE *dst, int adjust) {
    int step = stride * 4;
    BYTE *p;
    BYTE *q;
    int i;
    if (mode != 0) {
        // q, i, p: this initialisation order sets the image's registers.
        q = dst + 6;
        i = 8;
        p = src + 7;
        do {
            q[-4] = p[-5] + adjust;
            q[0] = p[0] + adjust;
            q[4] = p[-1] + adjust;
            q[8] = p[4] + adjust;
            q[0xc] = p[3] + adjust;
            q[0x10] = p[8] + adjust;
            q[0x14] = p[7] + adjust;
            q[0x18] = p[0xc] + adjust;
            p = p + step;
            --i;
            q = q + 0x40;
        } while (i != 0);
        return;
    }
    q = dst + 6;
    p = src + 2;
    i = 8;
    do {
        q[-4] = p[1] + adjust;
        q[0] = p[0] + adjust;
        q[4] = p[5] + adjust;
        q[8] = p[4] + adjust;
        q[0xc] = p[9] + adjust;
        q[0x10] = p[8] + adjust;
        q[0x14] = p[0xd] + adjust;
        q[0x18] = p[0xc] + adjust;
        p = p + step;
        --i;
        q = q + 0x40;
    } while (i != 0);
}

// ORIGINAL: 0x005D2E00 sub_5d2e00 0x005D2E00-0x005D2E6E FILE BYTE_EXACT
// symbol    ?sub_5d2e00@@YIXPAEHH0H@Z
// working copy - scaffold materialised by --work
// size      110 bytes
// prototype
// callers   1   call targets   0
// kind      game
// flags     hidden;sp_ready;purged_ok
// calls     (none)

typedef int int32_t;
typedef unsigned int uint32_t;
typedef short int16_t;
typedef unsigned short uint16_t;
typedef signed char int8_t;
typedef unsigned char uint8_t;
typedef int int32;
typedef unsigned int uint32;
typedef short int16;
typedef unsigned short uint16;
// `char`, NOT `signed char`. They are distinct MSVC types and mangle
// differently - D against C - and the catalogue's `int8` means the first:
// counted over every catalogued mangled name, `PAD` appears 508 times and
// `PAC` once. Spelling it `signed char` made 150 derived prototypes emit a
// symbol no target object holds. `int8_t` keeps its C meaning below; neither
// catalogue ever uses it.
typedef char int8;
typedef unsigned char uint8;
// `lea eax, [ecx+edx]` with no stack access for the first two operands is
// __fastcall (ecx=a1, edx=a2); three more come off the stack, the last a
// single byte - matches `ret 0xc` (3 stack slots popped by the callee).
// a1 and a4 are pointers the census's H was only guessing at; the body adds a
// byte offset to each, which is the proof.
void __fastcall sub_5d2e00(BYTE *a1, int a2, int a3, BYTE *a4, int a5) {
    BYTE *src = a1 + a2;
    int stride = a3 * 8;
    BYTE *dst = a4 + 6;
    int count = 8;
    do {
        dst[-4] = src[0] + a5;
        dst[0] = src[4] + a5;
        dst[4] = src[8] + a5;
        dst[8] = src[0xc] + a5;
        dst[0xc] = src[0x10] + a5;
        dst[0x10] = src[0x14] + a5;
        dst[0x14] = src[0x18] + a5;
        dst[0x18] = src[0x1c] + a5;
        src = src + stride;
        count = count - 1;
        dst = dst + 0x20;
    } while (count != 0);
}

// Mapped original owner 005D2E70: one 16x16 macroblock. The optional header
// (record mode) gives six block flags and a motion offset; each flagged block
// is a delta copy from the coefficient plane, each other block is decoded by
// 0x005CE85C and either filled with its DC value or inverse-transformed. The
// reader is three globals (movie_decoder_owner.h): while it was a member of
// movie_media_decoder_tables, the variable-index block-prefix read aliased
// it and VC6 kept four refill stores the image drops (521 vs 517).
// ORIGINAL: 0x005D2E70 sub_5d2e70 0x005D2E70-0x005D35A4 BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["recovery/tasks/movie-decoder-owner-oct5.json", "pinned caller/body and shared-storage review; fresh VC6 public symbol", "Seed extent is 0x734 bytes. Preserve the 12-byte interval [0x005D35A4,0x005D35B0) as unresolved; do not extend this binding to the next mapped function. Normalize the original ECX/EDX/stack flow to typed pointers and one stack width."], "reason": "Faithful semantic media decoder owner recovery with normalized custom-register helper interfaces. Original identities, spans and historical findings retained; no matching, runtime or game acceptance granted."}
// symbol    ?sub_5d2e70@@YIXPAE0H@Z
// TRIED: MISMATCH #0 'sub' vs 'push' (prologue itself diverges). JPEG- style Huffman bitstream decoder for 6 DCT-ish blocks (4 at stride-0x10, 2 at stride-8), each either memset from a fill value or decoded via a shared Huffman-table walk; factored the identical block body into decode_or_fill()/fill_block() and the repeated "refill bit buffer if count<0x10" idiom into a REFILL macro, both landed in this file (not a separate helper unit). Retargeted the signature from the emitter's own guessed `__stdcall(int)` to `void __fastcall(int,int,int)` to match Ghidra's ecx/edx/stack-arg reading and the `ret 4` epilogue (one stack-passed int, callee-cleaned) - did not close the prologue gap. `sub_5cef8a`/`sub_5cea09` are declared 0-arg/ unknown-arity in the scaffold but called with 2/4 args in the disassembly; bypassed via raw __stdcall function-pointer casts to the same addresses rather than editing the conflicting extern declarations.
void __fastcall sub_5d2e70(BYTE *coefficient_block,
                           BYTE *temporary_block, int row_width) {
  BYTE *const luma = movie_media_decoder_process_storage.wide_block_output_bytes;
  BYTE *const chroma =
      movie_media_decoder_process_storage.narrow_block_output_bytes;
  int flags;
  int delta_mode;
  int code;
  int count;
  int adjust;

  row_width >>= 1;
  if (movie_media_decoder_process_storage.selected_record_mode_3364 == 0) {
    flags = 0;
  } else if ((movie_media_frame_bit_accumulator & 0xc0000000) == 0) {
    flags = 0;
    MOVIE_BITS_CONSUME(2)
  } else {
    int horizontal;
    int vertical;
    if ((movie_media_frame_bit_accumulator & 0x80000000) != 0) {
      flags = 0x3ff;
      MOVIE_BITS_CONSUME(1)
    } else {
      flags = movie_media_frame_bit_accumulator >> 24;
      MOVIE_BITS_CONSUME(8)
    }
    MOVIE_BLOCK_CODE(horizontal)
    MOVIE_BLOCK_CODE(vertical)
    coefficient_block = reinterpret_cast<BYTE *>(
        reinterpret_cast<DWORD *>(coefficient_block) +
        (vertical * row_width + (horizontal >> 1)));
    delta_mode = horizontal & 1;
  }

  MOVIE_LUMA_BLOCK(1, luma, coefficient_block)
  MOVIE_LUMA_BLOCK(2, luma + 0x20, coefficient_block + 0x10)
  MOVIE_LUMA_BLOCK(4, luma + 0x200, coefficient_block + row_width * 0x20)
  MOVIE_LUMA_BLOCK(8, luma + 0x220,
                   coefficient_block + row_width * 0x20 + 0x10)
  MOVIE_CHROMA_BLOCK(0x10, chroma, 1)
  MOVIE_CHROMA_BLOCK(0x20, chroma + 0x100, 0)

  sub_5cea09(luma, chroma, temporary_block, row_width * 4);
}

// Earlier recovery replaced the mapped 005D35B0 sentinel in movie_media.cpp.
// Its argument roles come from the native call-site stack/register flow; the
// current provisional integer-pointer signature is not carried forward.
// ORIGINAL: 0x005D35B0 sub_5d35b0 0x005D35B0-0x005D3980 BYTE_EXACT
// RECOVERY_BINDING: v1 {"evidence": ["recovery/tasks/movie-decoder-owner-oct5.json", "pinned caller/body and shared-storage review; fresh VC6 public symbol", "Native caller supplies runtime in ECX, compressed packet in EDX, then destination, pitch, and record kind on stack; do not preserve provisional integer-pointer casts or emitted mangling as ABI evidence."], "reason": "Faithful semantic media decoder owner recovery with normalized custom-register helper interfaces. Original identities, spans and historical findings retained; no matching, runtime or game acceptance granted."}
// symbol    ?decode_mad_frame@@YIHPAUMediaRuntime@@PBEPAEKH@Z
// TRIED: __fastcall(param_1,param_2) + 3 stack args (IDA's 3-arg __stdcall guess missed the two register params); the imul/shl/shr/adc fixed-point-multiply idiom is written as `__int64` products (VC6 keyword, not the forbidden `long long`) rather than replicating the exact carry sequence. MISMATCH #7, not chased.
int __fastcall decode_mad_frame(MediaRuntime *runtime,
                                const BYTE *compressed, BYTE *output,
                                DWORD output_pitch, int record_kind) {
  if (movie_media_decoder_process_storage.plane_allocation_gate_3368 == 0) {
    movie_media_decoder_process_storage.plane_allocation_gate_3368 = 1;
    runtime->decoder_coefficient_plane_654 = static_cast<unsigned int *>(
        calloc(1, runtime->descriptor->output_width_64 *
                      runtime->descriptor->output_height_60 * sizeof(unsigned int)));
    runtime->decoder_temporary_plane_a_658 = static_cast<unsigned int *>(
        calloc(1, runtime->descriptor->output_width_64 *
                      runtime->descriptor->output_height_60 * sizeof(unsigned int)));
    runtime->decoder_temporary_plane_b_65c = static_cast<unsigned int *>(
        calloc(1, runtime->descriptor->output_width_64 *
                      runtime->descriptor->output_height_60 * sizeof(unsigned int)));
  }

  const MediaBlockFramePrefix *frame = reinterpret_cast<const MediaBlockFramePrefix *>(compressed);
  const int bias = frame->scale_bias;
  const int record_mode = record_kind != 5;
  if (movie_media_decoder_process_storage.decoder_table_init_gate_336c == 0) {
    uint32_t *const primary = movie_media_decoder_tables.primary_symbol_words;
    uint32_t *const secondary_a =
        movie_media_decoder_tables.secondary_symbol_words_a;
    uint32_t *const secondary_b =
        movie_media_decoder_tables.secondary_symbol_words_b;
    uint32_t *const block_prefix = movie_media_decoder_tables.block_prefix_words;
    int i;
    primary[0] = 0x0f;
    for (i = 1; i < 8; ++i) primary[i] = 0x1f;
    for (i = 8; i < 16; ++i) primary[i] = 0x2f;
    for (i = 256; i < 384; ++i) primary[i] = 0x3f;

    const int short_code_count = 94;
    const int extended_code_count = 128;
    int index;
    int r;
    for (r = 0; r < short_code_count; ++r) {
      const int length = static_cast<int>(
          movie_media_decoder_static_storage.codebook_records[r].word_before_cursor);
      const uint32_t code =
          movie_media_decoder_static_storage.codebook_records[r].word_at_cursor;
      const int selector = static_cast<int>(
          movie_media_decoder_static_storage.codebook_records[r].selector_word_at_plus8);
      if ((selector & 0xfc00) != 0) {
        index = selector >> 7;
        const int count = 1 << (9 - length);
        const uint32_t value = (((code & 0xfc00) | (code << 16)) << 6) | length;
        for (int j = 0; j < count; ++j) primary[index + j] = value;
      } else {
        index = selector >> 2;
        const int count = 1 << (0x0e - length);
        const uint32_t value =
            (((code & 0xfc00) | (code << 16)) << 6) | (length - 6);
        for (int j = 0; j < count; ++j) secondary_b[index + j] = value;
      }
    }
    for (r = 0; r < extended_code_count; ++r) {
      const int length = static_cast<int>(
          movie_media_decoder_static_storage.codebook_records[short_code_count + r].word_before_cursor) + 8;
      const uint32_t code =
          movie_media_decoder_static_storage.codebook_records[short_code_count + r].word_at_cursor;
      const int selector = static_cast<int>(
          movie_media_decoder_static_storage.codebook_records[short_code_count + r].selector_word_at_plus8);
      if ((selector & 0x8000) == 0) {
        index = selector >> 7;
        const int count = 1 << (0x11 - length);
        const uint32_t value =
            (((code & 0xfc00) | (code << 16)) << 6) | (length - 9);
        for (int j = 0; j < count; ++j) secondary_a[index + j] = value;
      } else {
        index = selector >> 10;
        const int count = 1 << (0x0e - length);
        const uint32_t value =
            (((code & 0xfc00) | (code << 16)) << 6) | (length - 6);
        for (int j = 0; j < count; ++j) secondary_b[index + j] = value;
      }
    }

    for (i = 0; i < 32; ++i) block_prefix[i] = 1;
    int entry;
    uint32_t *positive = block_prefix + 32;
    for (entry = 0; entry < 16; ++entry)
      *positive++ = (static_cast<uint32_t>(entry + 1) << 22) | 6u;
    // The standalone player fills all 16 negative entries. The game's VC6
    // build reduces this loop to the single store at 0x005D3814.
    uint32_t *negative = block_prefix + 48;
    for (entry = 0; entry < 16; ++entry)
      *negative++ = (static_cast<uint32_t>(entry - 16) << 22) | 6u;
    movie_media_decoder_process_storage.decoder_table_init_gate_336c = 1;
  }

  const DWORD accumulator =
      (static_cast<DWORD>(frame->bitstream_high) << 16) | frame->bitstream_low;
  compressed += sizeof(*frame);
  movie_media_frame_bit_count = 0x20;
  movie_media_frame_bit_accumulator = accumulator;
  movie_media_frame_bit_cursor = compressed;
  movie_media_decoder_process_storage.selected_record_mode_3364 = record_mode;
  int32_t *const scale_source = movie_media_decoder_tables.scale_source_words;
  int32_t *const scale_output =
      movie_media_decoder_tables.decoded_coefficient_scale_words;
  scale_output[0] = media_fixed_mul(
      static_cast<int32_t>(static_cast<uint32_t>(
          movie_media_decoder_static_storage.transform_product_words[0]) << 15),
      movie_media_decoder_tables.scale_source_words[0]);
  for (int k = 1; k < 64; ++k) {
    scale_output[k] = media_fixed_mul(
        static_cast<int32_t>(static_cast<uint32_t>(
            movie_media_decoder_static_storage.transform_product_words[k]) * bias << 12),
        scale_source[k]);
  }

  unsigned int *source = record_kind == 7
      ? runtime->decoder_temporary_plane_b_65c
      : runtime->decoder_temporary_plane_a_658;
  unsigned int *const row_plane = record_kind != 7
      ? runtime->decoder_temporary_plane_a_658
      : runtime->decoder_temporary_plane_b_65c;
  BYTE *destination = output;
  for (DWORD y = 0; y < runtime->descriptor->output_height_60; y += 16) {
    DWORD width = runtime->descriptor->output_width_64;
    for (DWORD x = 0; x < width; x += 16) {
      const DWORD half = (width * y + x) >> 1;
      sub_5d2e70(reinterpret_cast<BYTE *>(runtime->decoder_coefficient_plane_654 + half),
                 reinterpret_cast<BYTE *>(row_plane + half), width);
      width = runtime->descriptor->output_width_64;
    }
  }

  for (DWORD row = 0; row < runtime->descriptor->output_height_60 - 1; ++row) {
    sub_5d2761(source, reinterpret_cast<unsigned int *>(destination),
               runtime->descriptor->output_width_64 >> 1);
    destination += output_pitch;
    source += runtime->descriptor->output_width_64 >> 1;
  }

  if (record_kind != 7) {
    unsigned int *const coefficient = runtime->decoder_coefficient_plane_654;
    runtime->decoder_coefficient_plane_654 =
        runtime->decoder_temporary_plane_a_658;
    runtime->decoder_temporary_plane_a_658 = coefficient;
  }
  return 0;
}

#undef MOVIE_CHROMA_BLOCK
#undef MOVIE_LUMA_BLOCK
#undef MOVIE_FILL_BLOCK
#undef MOVIE_BLOCK_CODE
#undef MOVIE_BITS_CONSUME
#undef MOVIE_BITS_REFILL
