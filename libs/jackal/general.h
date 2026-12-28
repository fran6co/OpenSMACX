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
#pragma once
#include "header_io.h"
#include "crt_random.h"

// Source-owned file checksum used by the network transfer protocol (538FE0).
unsigned char __cdecl checksum_file(char *file_path);
// Primitive utility: IDIV truncates, then increments the quotient if the remainder is nonzero.
int __stdcall divide_and_increment_quotient_if_remainder(
    int value, int *quotient_out, int *remainder_out, int divisor);
// Signed point-in-rectangle query with inclusive edges and x/y-first argument order.
int __cdecl point_in_inclusive_rect(
    int x, int y, int left, int top, int right, int bottom);


class Font;     // forward declaration
class Palette;  // forward declaration

 /*
  * General related objects, variables and functions.
  */
struct Filefind {
    char cd_path[256];
    char alt_path[256];
    char last_path[256];
    char exe_dir[256];
    char relative_path[256];
};
// The original takes the address of last_path as an immediate 0x009B8398
// in filefind_get: it belongs to this real object, not a fixed-address pointer.
extern Filefind FilefindPath;  // 0x009B8198

typedef struct char256 { char str[256]; } char256;
// Ten-entry parse tables in observed order: plurality 0x009BB570,
// numbers 0x009BB598, gender 0x009BB5C0, text 0x009BB5E8. The original
// family guards id > 9; the gender table is private to the parser.
const int MaxParseSlots = 10;
extern int ParseStrPlurality[MaxParseSlots];
extern int ParseNumTable[MaxParseSlots];
extern char256 ParseStrBuffer[MaxParseSlots];

extern int ScenEditorUndoPosition;

// THE DEFAULT NOUN FORMS, at 0x009BBFEC and 0x009BBFF0 in the shipped image -
// REAL OBJECTS, defined in general.cpp. They used to be
// `static T *const GenderDefault = (T *)0x009BBFEC` bindings: the address is
// a compile-time constant and always was, and the `*const` spelling folded the
// indirection into the image's own direct absolute access, which is what closed
// `parse_set` (measured 2026-08-15, three spellings scored together:
//
//   static int *const g = (int *)0x9BBFEC;   BYTE_EXACT, 22 of 22 bytes
//   extern int *g;                           MISMATCH #6, `pop` vs `mov`
//   extern int *const g;                     MISMATCH #6, `pop` vs `mov`
//
// - the two `extern` POINTER forms cost a pointer load per access; the object
// form keeps the direct access and only swaps the literal immediate for a
// relocated one, which is discounted like any data relocation). The addresses
// are terranx.exe's data, unmapped in a standalone build: every read and write
// through the binding corrupted live memory, so the objects now carry the
// storage and the call sites name it directly. `mov [0x9bbfec],eax` and
// `mov [GenderDefault],eax` are the same instruction; only the displacement's
// provenance differs.
//
// THE CENSUS SAID MISMATCH FOR TWO WEEKS, AND THE INSTRUMENT WAS WRONG. It
// does not include this header; `src_declarations.py` re-derived a declaration
// from it and dropped the initialiser (`statement.split("=", 1)[0]`), so the
// constant was hidden again in the unit the census measured, and a real
// improvement in the shipped object read as a defect in the body.
//
// Fixed 2026-08-15: `CONSTANT_ADDRESS` in that module carries a file-scope
// `static T *const NAME = (T *)0xLITERAL;` across verbatim, and `parse_set`
// measured BYTE_EXACT the moment it did. The narrowness is deliberate - an
// initialiser naming another symbol would demand that symbol's definition in
// a preamble built to have none - and both halves are held by
// `test_src_declarations.py`. The same fix is what closed the last
// instruction between `jackal_init_real` and its match, via `StringTable`.
extern int GenderDefault;       // 0x009BBFEC
extern BOOL PluralityDefault;   // 0x009BBFF0

// Advance past leading spaces without copying the remaining string.
LPSTR __cdecl purge_leading(LPSTR input);
void __cdecl purge_spaces(LPSTR input);
void __cdecl kill_lf(LPSTR str);
void __cdecl add_lf(LPSTR str);
LPVOID __cdecl mem_get(int size);
// The release half of mem_get: a null-testing free, inline in every build.
// The Mac build (CodeWarrior) shows it at each owned-pointer release: the
// idiom `if (p) { free_if_set(p); p = 0; }` tests the pointer twice
// (`cmplwi; beq; beq`: ~PullDown, Win::set_caption, Net::close, BasePop,
// MapWin ...), and under a compound guard the inner test survives in both
// builds (Net::join_session, Sprite::close). The name is not witnessed: no
// out-of-line copy exists in either image.
inline void free_if_set(void *memory) {
    if (memory != 0) free(memory);
}
FILE *__cdecl env_open(LPCSTR source, LPCSTR mode);
int __cdecl parse_num(int id, int value);
int __cdecl parse_say(int id, LPSTR input, int gender, int pluralality);
int __cdecl parse_says(int id, LPCSTR input, int gender, int pluralality);
int __cdecl stoi(LPCSTR str);
LPSTR __cdecl findnum(LPSTR str);
// The fixed-point trig table bring-up (0x0063B940, BYTE_EXACT - marker and
// body in general.cpp). Builds SinTable below, then exercises the image's
// own int sin(angle, scale) twice for its return value.
int __cdecl trig_init();

// The fixed-point sine table trig_init builds at 0x009BE6DC: 256 truncated
// int samples of sin(i * 2pi/1020) scaled to 65535. The game's own
// `int sin(int angle, int scale)` (0x0063B9B0) interpolates adjacent entries
// - `SinTable[i]` and `SinTable[i + 1]` - so nothing else may write it.
extern int SinTable[256]; // 0x009BE6DC

// The remaining free-function teardown callees are declared here;
// FileWin and BasePop cleanup use their real source-owned class operations.

int __cdecl filefind_cd_drive_letter();
void __cdecl filefind_set_alternative(LPCSTR path);
LPSTR __cdecl filefind_get(LPCSTR file_name);
int __cdecl bit_count(int bitfield);
int __cdecl bit_count_signed(int bitfield);
int __cdecl fixed_div(int numerator, int denominator);
const char *__cdecl memrchr(LPCSTR start, LPCSTR end, char value);
int __cdecl quick_root(int input);
unsigned char __cdecl checksum(char *input, int length, unsigned char seed);
unsigned int __cdecl checksum_password(LPCSTR password);
void __cdecl danger(LPCSTR msg1, LPCSTR msg2, int num1, int num2, int num3);
void __cdecl kill_auto_save();
void __cdecl auto_save();
void __cdecl load_undo(int type);
void __cdecl wipe_undo();
void __cdecl auto_undo();
void __cdecl sort(int count, int *id, int *value);

// WIP
int __cdecl filefind_init(LPCSTR file_check, BOOL is_complete);
// BYTE_EXACT in general.cpp, spelled `alternative` there: its `// symbol`
// fact records that this tree emits ?filefind_set_alternative@@YAXPBD@Z
// where the image's own mangled name spells set_alternate/PAD. control_game
// (game.cpp) feeds it the savegame name before each reload.
void __cdecl filefind_set_alternative(LPCSTR path);
int __cdecl parse_string(LPSTR input, LPSTR output);
int __cdecl X_text_open(char *file_name, const char *section);
void __cdecl parse_it(char *file_name, const char *section);

inline int __cdecl range(int input, int min, int max) {
    if (input < min || max < min) {
        return min;
    }
    if (input > max) {
        return max;
    }
    return input;
}

inline void __cdecl parse_set(int gender, BOOL plurality) {
    GenderDefault = gender;
    PluralityDefault = plurality;
}

void __cdecl swap(unsigned char *var1, unsigned char *var2);

void __cdecl swap(int *var1, int *var2);

// Original callers use this shared utility directly; retain its signed
// truncating division and ordered out-parameter writes in general.cpp.
void __cdecl bitmask(int input, int *offset, int *mask);

int __cdecl btoi(LPCSTR str);
int __cdecl htoi(LPCSTR str);

void __cdecl purge_trailing(LPSTR input);

// ---------------------------------------------------------------------------
// THE MOVIE CODEC FAMILY (0x005CE340..0x005D44FC), homed 2026-09-06.
//
// The image keeps the AVI decoder's own helpers in this range, immediately
// below `mem_get` (0x005D4510), and they call each other freely - the IDCT
// butterfly (media_idct_second_pass) is called from the macroblock loop (media_decode_tile_32), the
// bitstream reader (media_read_block) from the coefficient shuffler, and so on.
// Declaring them HERE, ahead of any of the definitions, is what lets each one
// be homed in its own commit: an artifact whose body calls a sibling that has
// not been homed yet would otherwise fail the link and be reverted whole.
// ---------------------------------------------------------------------------

// IMA ADPCM audio. media_decode_ima_mono decodes a run of 4-bit nibbles; its two state
// words (the predictor and the step index) live in the caller's frame and are
// read AND written, so they travel as pointers.
// Original access window 0x00693794..0x00694E24, not a claim that this was
// one original declaration. The coefficient views at +0 and +16 overlap;
// deltas start at +32. One array keeps those observed overlaps valid C++.
struct MediaAdpcmStorage {
    int lookup_and_delta_words[1432];
    int index_adjust[8];
    int predictor_left;
    int predictor_right;
    int step_index_left;
    int step_index_right;
};
extern MediaAdpcmStorage MediaAdpcmTables;

void __cdecl media_decode_ima_mono(int first_sample, unsigned char *codes, short *samples,
                        int sample_total, int *predictor, int *step_index);
void __cdecl media_decode_ima_stereo(unsigned char *param_3, short *param_4, int param_5,
                        int *param_6, int *param_7);
void __cdecl media_mad_idct_first_pass(int *esi_ptr);
void __cdecl media_mad_idct_second_pass(int *src);
int __cdecl enemy_veh(int faction);
void __cdecl enemy_turn(int faction);
int __cdecl enemy_move(int veh_id);
// netdaemon.h owns synch_veh and veh.cpp defines action without declaring it;
// this TU cannot include netdaemon.h (see general.cpp), so both are restated
// here. Repeating a free-function declaration is legal, unlike a class's.
void __cdecl synch_veh(int veh_id);
int __cdecl action(int veh_id);
void __cdecl media_mad_idct_block(unsigned char *row_base, int stride_arg);
int __cdecl media_write_row_pair_8(const unsigned char *srcA,
                       const unsigned char *srcB, unsigned int *dst);
void __cdecl media_decode_tile_32(unsigned char *compressed, unsigned char *destination,
                        int row_pitch_bytes);
void __cdecl media_decode_tile_16(unsigned char *, void *, int);
struct MediaRuntime;
struct MediaDecodedPixelBlock4x4;
struct MediaDecoderContext;
void __cdecl media_decode_block_8(unsigned char *base, int stride, MediaDecoderContext *context);
void __cdecl media_decode_block_16_table(unsigned char *base, int stride, MediaDecoderContext *context);
void __cdecl media_decode_block_32_table(unsigned char *base, int stride, MediaDecoderContext *context);
void __cdecl media_decode_block_16(unsigned char *base, int stride, MediaDecoderContext *context);
void __cdecl media_decode_block_32(unsigned char *base, int stride, MediaDecoderContext *context);
// Normalized from pinned caller reaching definitions: ESI is data/coefficient
// row, EDI is the paired selector row (streams at DWORD offsets 0 and 64),
// and EBP is packed output. These are semantic C++ contracts, not the
// original register-only internal ABI.
void __cdecl media_write_row_32_table(unsigned int *packed_output, int *data_row,
                        int *selector_pair);
void __cdecl media_write_row_16_table(int *data_row, int *selector_pair,
                        unsigned int *packed_output);
void __cdecl media_convert_pixels(unsigned int *src, unsigned int *dst, int count);
int __cdecl media_convert_pixels_doubled(unsigned int *param_1, int *param_2, int param_3);
int __cdecl media_convert_pixels_averaged(int *param_1, int *param_2, int *param_3, int param_4);
void __fastcall media_decode_macroblock(unsigned char *coefficient_block,
                           unsigned char *temporary_block, int row_width);
int __fastcall decode_mad_frame(MediaRuntime *runtime,
                                const unsigned char *compressed,
                                unsigned char *destination,
                                unsigned long output_pitch, int record_kind);
int __fastcall media_decode_motion_packet(MediaRuntime *runtime, unsigned char *packet);
int __fastcall media_start_motion_frame(MediaRuntime *runtime, unsigned char *frame_base);
void __fastcall media_write_motion_frame(MediaRuntime *runtime, unsigned char *dest,
                           unsigned char *unusedStackArg, int destStride);
extern "C" void __cdecl media_unpack_block_indices(unsigned int *scratch_words,
                        const unsigned char *compressed, int count, int width);
extern "C" void __cdecl media_compose_motion_frame(const unsigned int *index_words, unsigned char *previous_frame,
                        unsigned char *current_frame, int run_limit,
                        int *motion_offsets, MediaDecodedPixelBlock4x4 *block_scratch,
                        int pitch, int run_count, int height_groups);
void __cdecl media_set_vga_palette(unsigned char *);

// DirectSound/DirectDraw bring-up and teardown for the movie window.
int __cdecl init_direct_draw(int bit_depth);
HDC __cdecl get_direct_draw_dc();
void __cdecl release_direct_draw_dc();
int __cdecl choose_direct_draw_device();
void __cdecl set_back_buffer_clip(RECT *rect);
void __cdecl reset_back_buffer_clip();

// Source-owned original helper; identity and behavior evidence are in its TU.
void __cdecl read_and_parse_text_line();

int __cdecl set_scale_adjustment(int value);
int __cdecl apply_scale_adjustment(int value);

// Fixed-point companion to sin(angle, scale), recovered at 0x0063BAC0.
int __cdecl cos(int angle, int scale);
