// MOVIE_MEDIA_DECODER_UV.ASM in C++ - uV's kernels: the readers of coefficients, the inverse DCT and the pixel writers.
#include "stdafx.h"
#include "movie_media.h"
#include "movie_decoder_owner.h"
#include "movie_media_idct.h"

// Six 8x8 blocks, then the temporaries of rows and butterflies.
MediaTransformWorkspace movie_media_transform_workspace = {{0}, {0}};

// The first pass leaves the columns of a block nine words apart, behind its coefficients.
#define workspace_blocks movie_media_transform_workspace.block_and_intermediate_words
#define workspace_coefficients movie_media_transform_workspace.row_and_butterfly_words
#define workspace_columns (movie_media_transform_workspace.row_and_butterfly_words + 64)

#define ZERO_32 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0
MediaDecoderTableStorage movie_media_decoder_tables = {
    {0},    // decoded coefficients
    {       // round(8192 * a[x] * a[y]), where a[0] = 1 and a[k] = 1 / (sqrt(2) * cos(k * pi / 16)) for k = 1..7
        8192, 5906, 6270, 6967, 8192, 10426, 15137, 29692,
        5906, 4258, 4520, 5023, 5906, 7517, 10913, 21407,
        6270, 4520, 4799, 5332, 6270, 7980, 11585, 22725,
        6967, 5023, 5332, 5925, 6967, 8867, 12873, 25251,
        8192, 5906, 6270, 6967, 8192, 10426, 15137, 29692,
        10426, 7517, 7980, 8867, 10426, 13270, 19266, 37791,
        15137, 10913, 11585, 12873, 15137, 19266, 27969, 54864,
        29692, 21407, 22725, 25251, 29692, 37791, 54864, 107619,
    },
    {       // byte offsets of a column-first zigzag through an 8 by 8 DWORD block
        0, 32, 4, 8, 36, 64, 96, 68, 40, 12, 16, 44, 72, 100, 128, 160,
        132, 104, 76, 48, 20, 24, 52, 80, 108, 136, 164, 192, 224, 196, 168, 140,
        112, 84, 56, 28, 60, 88, 116, 144, 172, 200, 228, 232, 204, 176, 148, 120,
        92, 124, 152, 180, 208, 236, 240, 212, 184, 156, 188, 216, 244, 248, 220, 252,
    },
};

// MPEG DCT coefficient table zero (ISO/IEC 13818-2, B-14). The reader skips run + 1 coefficients and reads the sign
// separately. A short code repeats for every suffix it does not use.
#define AC(bits, run, magnitude) (bits) << 16 | ((run) + 1) << 8 | (magnitude)
#define AC2(bits, run, magnitude) AC(bits, run, magnitude), AC(bits, run, magnitude)
#define AC4(bits, run, magnitude) AC2(bits, run, magnitude), AC2(bits, run, magnitude)
#define AC8(bits, run, magnitude) AC4(bits, run, magnitude), AC4(bits, run, magnitude)

// DC size tables (B-12 and B-13), four entries in a word. The high half of a byte is the size of the difference, the
// low half counts the bits of the code. An index of only ones gives zero.
#define DC(size, bits) ((size) << 4 | (bits)) * 0x01010101u
#define DC2(size, bits) DC(size, bits), DC(size, bits)
#define DC4(size, bits) DC2(size, bits), DC2(size, bits)
#define DC8(size, bits) DC4(size, bits), DC4(size, bits)
#define DC16(size, bits) DC8(size, bits), DC8(size, bits)

MediaCoefficientTableStorage movie_media_coefficient_tables = {{
    // The constants of the inverse DCT, as in movie_media_idct.cpp.
    0x5A82799A, 0x3F0A8BD4, 0x3FA73D75, 0x3EC3EF15, 0x59C00000,

    // DC stays at zero. The remaining indices consume the zigzag in reverse.
    0, 63, 55, 62, 61, 54, 47, 39, 46, 53, 60, 59, 52, 45, 38, 31,
    23, 30, 37, 44, 51, 58, 57, 50, 43, 36, 29, 22, 15, 7, 14, 21,
    28, 35, 42, 49, 56, 48, 41, 34, 27, 20, 13, 6, 5, 12, 19, 26,
    33, 40, 32, 25, 18, 11, 4, 3, 10, 17, 24, 16, 9, 2, 1, 8,

    // 4-bit lookup, indices 4..15
    AC(4, 0, 2), AC(4, 2, 1), AC2(3, 1, 1),
    AC4(2, 64, 0),      // end of block
    AC4(2, 0, 1),

    // 8-bit lookup, indices 4..63
    AC4(6, 65, 0),      // escape
    AC2(7, 2, 2), AC2(7, 9, 1), AC2(7, 0, 4), AC2(7, 8, 1),
    AC4(6, 7, 1), AC4(6, 6, 1), AC4(6, 1, 2), AC4(6, 5, 1),
    AC(8, 13, 1), AC(8, 0, 6), AC(8, 12, 1), AC(8, 11, 1), AC(8, 3, 2), AC(8, 1, 3), AC(8, 0, 5), AC(8, 10, 1),
    AC8(5, 0, 3), AC8(5, 4, 1), AC8(5, 3, 1),

    // 10-bit lookup, indices 8..15
    AC(10, 16, 1), AC(10, 5, 2), AC(10, 0, 7), AC(10, 2, 3), AC(10, 1, 4), AC(10, 15, 1), AC(10, 14, 1), AC(10, 4, 2),

    // 12-bit lookup, indices 16..31
    AC(12, 0, 11), AC(12, 8, 2), AC(12, 4, 3), AC(12, 0, 10), AC(12, 2, 4), AC(12, 7, 2), AC(12, 21, 1), AC(12, 20, 1),
    AC(12, 0, 9), AC(12, 19, 1), AC(12, 18, 1), AC(12, 1, 5), AC(12, 3, 3), AC(12, 0, 8), AC(12, 6, 2), AC(12, 17, 1),

    // 13-bit lookup, indices 16..31
    AC(13, 10, 2), AC(13, 9, 2), AC(13, 5, 3), AC(13, 3, 4), AC(13, 2, 5), AC(13, 1, 7), AC(13, 1, 6), AC(13, 0, 15),
    AC(13, 0, 14), AC(13, 0, 13), AC(13, 0, 12), AC(13, 26, 1),
    AC(13, 25, 1), AC(13, 24, 1), AC(13, 23, 1), AC(13, 22, 1),

    // 14-bit lookup, indices 16..31
    AC(14, 0, 31), AC(14, 0, 30), AC(14, 0, 29), AC(14, 0, 28),
    AC(14, 0, 27), AC(14, 0, 26), AC(14, 0, 25), AC(14, 0, 24),
    AC(14, 0, 23), AC(14, 0, 22), AC(14, 0, 21), AC(14, 0, 20),
    AC(14, 0, 19), AC(14, 0, 18), AC(14, 0, 17), AC(14, 0, 16),

    // 15-bit lookup, indices 16..31
    AC(15, 0, 40), AC(15, 0, 39), AC(15, 0, 38), AC(15, 0, 37),
    AC(15, 0, 36), AC(15, 0, 35), AC(15, 0, 34), AC(15, 0, 33),
    AC(15, 0, 32), AC(15, 1, 14), AC(15, 1, 13), AC(15, 1, 12),
    AC(15, 1, 11), AC(15, 1, 10), AC(15, 1, 9), AC(15, 1, 8),

    // 16-bit lookup, indices 16..31
    AC(16, 1, 18), AC(16, 1, 17), AC(16, 1, 16), AC(16, 1, 15),
    AC(16, 6, 3), AC(16, 16, 2), AC(16, 15, 2), AC(16, 14, 2),
    AC(16, 13, 2), AC(16, 12, 2), AC(16, 11, 2), AC(16, 31, 1),
    AC(16, 30, 1), AC(16, 29, 1), AC(16, 28, 1), AC(16, 27, 1),

    // Brightness: 7 bits. The last word is 6 bits, 6 bits, 7 bits and the zero.
    DC8(1, 2), DC8(2, 2), DC4(0, 3), DC4(3, 3), DC4(4, 3), DC2(5, 4), DC(6, 5), 0x00877676,
    // Colour: 8 bits. The last word is 7 bits, 7 bits, 8 bits and the zero.
    DC16(0, 2), DC16(1, 2), DC16(2, 2), DC8(3, 3), DC4(4, 4), DC2(5, 5), DC(6, 6), 0x00887777,
}};

#define coefficient_words movie_media_coefficient_tables.words
#define coefficient_order (coefficient_words + 5)
#define dc_tables ((const MediaCoefficientPredictorViewLayout &)movie_media_coefficient_tables)
#define idct_constants (*(const MediaIdctConstants *)coefficient_words)
#define bit_state movie_media_conversion_tables.transform_bit_state

// Multiply the low byte, which has a sign, by a scale and round. The byte moves up to the high end and back by `down`.
static inline int scale_byte(DWORD value, int down, DWORD scale) {
    const long long product = (long long)((int)(value << 24) >> down) * (int)scale;
    return (int)(product >> 16) + (int)(product >> 15 & 1);
}

// The first pass: rows of coefficients become columns, nine words apart. A row with a DC value only fills its column.
extern "C" void __cdecl media_idct_first_pass(int *source, int *destination) {
    media_idct_columns(source, destination, idct_constants);
}

extern "C" void __cdecl media_idct_second_pass(int *destination, int *source) {
    media_idct_butterfly(source, destination, idct_constants);
}

extern "C" void __cdecl media_idct_second_pass_scaled(int *destination, int *source) {
    int row[8];
    media_idct_butterfly(source, row, idct_constants);
    for (int k = 0; k < 8; k++) destination[k] = row[k] >> 17;
}

// The next bits are the lowest ones of the accumulator.
struct TransformReader {
    const BYTE *cursor;
    DWORD accumulator;
    int available;

    void append() {
        accumulator |= *cursor++ << (available & 31);
        available += 8;
    }
    void next_byte() {
        accumulator >>= 8;
        available -= 8;
        append();
    }
};

// Read the 64 coefficients of a block. Every code has three bits: the low ones of the accumulator.
MediaTransformRegisterContinuation __cdecl media_load_block() {
    TransformReader reader = {bit_state.cursor, bit_state.accumulator, bit_state.available_bits};
    const DWORD *const scales = movie_media_conversion_tables.block_scale_entries;
    workspace_coefficients[0] = scale_byte(reader.accumulator, 8, scales[0]);
    reader.next_byte();
    int index = 63;
    do {
        DWORD at = coefficient_order[index];
        switch (reader.accumulator & 7) {
        case 2:     // one
            workspace_coefficients[at] = scales[at];
            break;
        case 6:     // minus one
            workspace_coefficients[at] = -(int)scales[at];
            break;
        case 0:     // zero
            workspace_coefficients[at] = 0;
            break;
        case 4:     // two zeros
            workspace_coefficients[at] = 0;
            at = coefficient_order[index - 1];
            index--;
            workspace_coefficients[at] = 0;
            break;
        case 5:     // a zero in front of the pairs
            workspace_coefficients[at] = 0;
            at = coefficient_order[index - 1];
            index--;
            // fall through
        case 1: {   // pairs of zeros; the count is in the next five bits
            DWORD pairs = (reader.accumulator & 0xff) >> 3;
            do {
                workspace_coefficients[at] = 0;
                at = coefficient_order[index - 1];
                workspace_coefficients[at] = 0;
                at = coefficient_order[index - 2];
                index -= 2;
            } while (--pairs);
            index++;
            reader.next_byte();
            continue;
        }
        default:    // 3 and 7: a number of six bits, or of eight behind a mark
            if ((reader.accumulator & 0xfc) != 0xfc) {
                workspace_coefficients[at] = scale_byte(reader.accumulator & 0xfc, 10, scales[at]);
            } else {
                reader.next_byte();
                workspace_coefficients[at] = scale_byte(reader.accumulator, 8, scales[at]);
            }
            reader.next_byte();
            continue;
        }
        reader.accumulator >>= 3;
        reader.available -= 3;
        if (reader.available < 8) reader.append();
    } while (--index > 0);
    bit_state.cursor = reader.cursor;
    bit_state.accumulator = reader.accumulator;
    bit_state.available_bits = reader.available;
    const MediaTransformRegisterContinuation registers = {
        reader.cursor, reader.accumulator, reader.available, index};
    return registers;
}

// The bits of a frame, the first in the highest bit of a word.
static inline DWORD peek_bits(const BYTE *input, DWORD bit) {
    const DWORD *const words = (const DWORD *)input + (bit >> 5);
    const DWORD shift = bit & 31;
    return shift ? words[0] << shift | words[1] >> (32 - shift) : words[0];
}

// Read the difference to the DC value of the block before, and add it. `table_bits` is the longest code in the table.
static inline void read_dc_difference(const BYTE *input, DWORD &bit, const BYTE *table, int table_bits,
                                      DWORD &predictor) {
    const BYTE entry = table[peek_bits(input, bit) >> (32 - table_bits)];
    const int size = entry >> 4;
    int difference = 0;
    bit += entry & 0xf;
    if (size != 0) {
        difference = peek_bits(input, bit) >> ((32 - size) & 31);
        bit += size;
        if (!(difference >> (size - 1) & 1)) difference -= (1 << size) - 1;
    }
    predictor += difference;
}

// BUG(original): media_load_block overwrites the registers with the input, the bit position and the context, so all
// blocks after the first read from elsewhere. Nothing calls this function.
MediaTransformRegisterContinuation __cdecl media_load_macroblock(const BYTE *bit_buffer, DWORD bit_position,
                                                       MediaDecoderContext &context) {
    MediaDecoderContext *owner = &context;
    MediaTransformRegisterContinuation registers;
    int block = 0;
    do {
        if (block < 4)
            read_dc_difference(bit_buffer, bit_position, dc_tables.luma_delta_entries, 7, owner->predictor_4f8);
        else if (block == 4)
            read_dc_difference(bit_buffer, bit_position, dc_tables.chroma_delta_entries, 8, owner->predictor_4fc);
        else
            read_dc_difference(bit_buffer, bit_position, dc_tables.chroma_delta_entries, 8, owner->predictor_500);
        registers = media_load_block();
        bit_buffer = (const BYTE *)(size_t)registers.ebp_accumulator;
        bit_position = registers.edi_coefficient_index;
        owner = (MediaDecoderContext *)registers.esi_cursor;
    } while (++block < 6);
    return registers;
}

// The colour words of one pixel, from the high bits of its three numbers.
#define PACKED(bank, value) tables.packed_component_words[(bank) * 128 + ((value) >> 17 & 0x7f)]

// A row of sixteen pixels. Two pixels share a colour: the second one is 64 words behind the first.
void __cdecl OutputPixelRow(MediaConversionTableStorage &tables, int *destination, const unsigned int *component_source,
                    const unsigned int *chroma_source) {
    int k = 0;
    do {
        const DWORD first = PACKED(0, component_source[k * 2]), second = PACKED(0, component_source[k * 2 + 1]);
        const DWORD colour = PACKED(2, chroma_source[k]) + PACKED(1, chroma_source[k + 64]);
        destination[k * 2] = first + colour;
        destination[k * 2 + 1] = second + colour;
    } while (++k < 8);
}

void __cdecl OutputPixelRow16(MediaConversionTableStorage &tables, short *destination,
                      const unsigned int *component_source, const unsigned int *chroma_source) {
    int k = 0;
    do {
        const DWORD first = PACKED(0, component_source[k * 2]), second = PACKED(0, component_source[k * 2 + 1]);
        const DWORD colour = PACKED(2, chroma_source[k]) + PACKED(1, chroma_source[k + 64]);
        destination[k * 2] = first + colour;
        destination[k * 2 + 1] = second + colour;
    } while (++k < 8);
}

// Where the six blocks of a macroblock lie: four of brightness, side by side in pairs, then two of colour.
static const struct {
    int offset, pitch;
} block_places[6] = {{0, 16}, {8, 16}, {128, 16}, {136, 16}, {256, 8}, {320, 8}};

// Decode the six blocks of a tile into the workspace.
//
// BUG(original): the first pass takes its destination in EDI, but the tiles pass it on the stack as they do for the
// second pass. EDI is zero then, so the original writes to address zero and crashes. This version writes to the
// workspace.
static void decode_tile_blocks(unsigned char *compressed) {
    bit_state.cursor = compressed + 1;
    bit_state.accumulator = *compressed;
    bit_state.available_bits = 8;
    for (int block = 0; block < 6; block++) {
        int k;
        media_load_block();
        for (k = 0; k < 8; k++) media_idct_first_pass(workspace_coefficients + k * 8, workspace_columns + k);
        for (k = 0; k < 8; k++)
            media_idct_second_pass(workspace_blocks + block_places[block].offset + k * block_places[block].pitch,
                                   workspace_columns + k * 9);
    }
}

void __cdecl media_decode_tile_32(unsigned char *compressed, BYTE *destination, int row_pitch_bytes) {
    decode_tile_blocks(compressed);
    for (int row = 0; row < 16; row++) {
        OutputPixelRow(movie_media_conversion_tables, (int *)destination,
                       (unsigned int *)workspace_blocks + row * 16,
                       (unsigned int *)workspace_blocks + 256 + row / 2 * 8);
        destination += row_pitch_bytes;
    }
}

void __cdecl media_decode_tile_16(unsigned char *compressed, void *destination, int row_pitch_bytes) {
    decode_tile_blocks(compressed);
    for (int row = 0; row < 16; row++) {
        OutputPixelRow16(movie_media_conversion_tables, (short *)destination,
                         (unsigned int *)workspace_blocks + row * 16,
                         (unsigned int *)workspace_blocks + 256 + row / 2 * 8);
        destination = (BYTE *)destination + row_pitch_bytes;
    }
}

// Read a macroblock into `scratch_words` and return the next bit.
DWORD __cdecl media_read_macroblock(MediaDecoderContext *context, DWORD *scratch_words, const BYTE *input,
                         DWORD bit_position) {
    for (int block = 0; block < 6; block++) {
        DWORD &predictor = block < 4 ? context->predictor_4f8
                           : block == 4 ? context->predictor_4fc : context->predictor_500;
        if (block < 4)
            read_dc_difference(input, bit_position, dc_tables.luma_delta_entries, 7, predictor);
        else
            read_dc_difference(input, bit_position, dc_tables.chroma_delta_entries, 8, predictor);
        bit_position = media_read_block(context, predictor, input,
                                        (BYTE *)(scratch_words + block_places[block].offset),
                                        block_places[block].pitch * 4, bit_position);
    }
    return bit_position;
}

// Read a block, transform it and write it, `row_pitch_bytes` from row to row. Returns the next bit.
DWORD __cdecl media_read_block(MediaDecoderContext *context, DWORD predictor_value, const BYTE *input,
                         BYTE *destination, int row_pitch_bytes, DWORD bit_position) {
    int coefficients[64];
    int columns[72];
    int k;
    const int dc_value = predictor_value * context->block_transform_weights[0];
    for (k = 1; k < 64; k++) coefficients[k] = 0;
    coefficients[0] = dc_value;
    BYTE left = 63;     // coefficients that are still to come
    for (;;) {
        const DWORD code = peek_bits(input, bit_position) >> 15;
        DWORD entry;
        if (code >= 0x8000) entry = coefficient_words[65 + (code >> 13)];
        else if (code >= 0x800) entry = coefficient_words[77 + (code >> 9)];
        else if (code >= 0x400) entry = coefficient_words[133 + (code >> 7)];
        else if (code >= 0x200) entry = coefficient_words[133 + (code >> 5)];
        else if (code >= 0x100) entry = coefficient_words[149 + (code >> 4)];
        else if (code >= 0x80) entry = coefficient_words[165 + (code >> 3)];
        else if (code >= 0x40) entry = coefficient_words[181 + (code >> 2)];
        else if (code >= 0x20) entry = coefficient_words[197 + (code >> 1)];
        else break;
        const int length = entry >> 16;
        const BYTE advance = entry >> 8;
        int level;
        bit_position += length;
        if (advance == 65) break;
        if (advance < 65) {
            left -= advance;
            level = entry & 0xff;
            bit_position++;
            if (code >> ((16 - length) & 31) & 1) level = -level;
        } else {
            // An escape: six bits of run, eight of level, and eight more for a large level.
            const DWORD escape = peek_bits(input, bit_position) >> 18;
            bit_position += 14;
            left -= (BYTE)(escape >> 8);
            left--;
            level = escape & 0xff;
            if (level == 0) {
                level = peek_bits(input, bit_position) >> 24;
                bit_position += 8;
            } else if (level == 0x80) {
                level = (peek_bits(input, bit_position) >> 24) - 0x100;
                bit_position += 8;
            } else if (level > 0x80) {
                level -= 0x100;
            }
        }
        const DWORD at = coefficient_order[left + 1];
        coefficients[at] = level * context->block_transform_weights[at];
    }
    if (left == 63) {
        // Only the DC value: the whole block has one colour.
        const int value = coefficients[0] >> 17;
        for (int row = 0; row < 8; row++) {
            for (k = 0; k < 8; k++) ((int *)destination)[k] = value;
            destination += row_pitch_bytes;
        }
        return bit_position;
    }
    for (k = 0; k < 8; k++) media_idct_first_pass(coefficients + k * 8, columns + k);
    for (k = 0; k < 8; k++) {
        media_idct_second_pass_scaled((int *)destination, columns + k * 9);
        destination += row_pitch_bytes;
    }
    return bit_position;
}

// Decode the next macroblock of the context and write its sixteen rows with `write_row`.
template <class WriteRow>
static inline void decode_macroblock(unsigned char *base, int stride, MediaDecoderContext *context,
                                     WriteRow write_row) {
    DWORD scratch[512];
    context->bit_position_204 =
        media_read_macroblock(context, scratch, context->compressed_input, context->bit_position_204);
    for (int row = 0; row < 16; row++) {
        write_row(base, scratch + row * 16, scratch + 256 + row / 2 * 8);
        base += stride;
    }
}

static inline void write_block_row_8(BYTE *base, DWORD *data, DWORD *colours) {
    media_write_row_8(data, colours, base);
}
static inline void write_block_row_16_table(BYTE *base, DWORD *data, DWORD *colours) {
    media_write_row_16_table((int *)data, (int *)colours, (unsigned int *)base);
}
static inline void write_block_row_32_table(BYTE *base, DWORD *data, DWORD *colours) {
    media_write_row_32_table((unsigned int *)base, (int *)data, (int *)colours);
}
static inline void write_block_row_16(BYTE *base, DWORD *data, DWORD *colours) {
    OutputPixelRow16(movie_media_conversion_tables, (short *)base, (unsigned int *)data, (unsigned int *)colours);
}

void __cdecl media_decode_block_8(unsigned char *base, int stride, MediaDecoderContext *context) {
    decode_macroblock(base, stride, context, write_block_row_8);
}

void __cdecl media_decode_block_16_table(unsigned char *base, int stride, MediaDecoderContext *context) {
    decode_macroblock(base, stride, context, write_block_row_16_table);
}

void __cdecl media_decode_block_32_table(unsigned char *base, int stride, MediaDecoderContext *context) {
    decode_macroblock(base, stride, context, write_block_row_32_table);
}

void __cdecl media_decode_block_16(unsigned char *base, int stride, MediaDecoderContext *context) {
    decode_macroblock(base, stride, context, write_block_row_16);
}

// BUG(original): the macroblock is decoded over the caller's stack, because this function reserves no room for it, and
// the rows come from the workspace, which only the tiles fill. The original then crashes. This version has room, and
// shows what is in the workspace.
void __cdecl media_decode_block_32(unsigned char *base, int stride, MediaDecoderContext *context) {
    DWORD scratch[512];
    context->bit_position_204 =
        media_read_macroblock(context, scratch, context->compressed_input, context->bit_position_204);
    for (int row = 0; row < 16; row++) {
        OutputPixelRow(movie_media_conversion_tables, (int *)base,
                       (unsigned int *)workspace_blocks + row * 16,
                       (unsigned int *)workspace_blocks + 256 + row / 2 * 8);
        base += stride;
    }
}

#define conversion movie_media_conversion_tables

// A sum of the three contributions has the three colours in nine bits each. The tables limit them and move them into
// place.
#define BLEND_HIGH(sum) conversion.blend_high[(sum) >> 23]
#define BLEND_MID(sum) conversion.blend_mid[(sum) >> 11 & 0x1ff]
#define BLEND_LOW(sum) conversion.blend_low[(sum) & 0x1ff]

// These rows index the second half of each table: a number from -256 to 255 may come in.
void __cdecl media_write_row_32_table(unsigned int *packed_output, int *data_row, int *selector_pair) {
    int k = 0;
    do {
        DWORD first = (conversion.contribution_byte3 + 256)[data_row[k * 2]];
        DWORD colour = (conversion.contribution_byte1 + 256)[selector_pair[k]];
        const DWORD other = (conversion.contribution_byte0 + 256)[selector_pair[k + 64]];
        colour += other;
        first += colour;
        const int next = data_row[k * 2 + 1];
        packed_output[k * 2] = BLEND_MID(first) | BLEND_HIGH(first) | BLEND_LOW(first);
        const DWORD second = (conversion.contribution_byte3 + 256)[next] + colour;
        packed_output[k * 2 + 1] = BLEND_HIGH(second) | BLEND_LOW(second) | BLEND_MID(second);
    } while (++k < 8);
}

void __cdecl media_write_row_16_table(int *data_row, int *selector_pair, unsigned int *packed_output) {
    int k = 0;
    do {
        DWORD first = (conversion.contribution_byte3 + 256)[data_row[k * 2]];
        DWORD colour = (conversion.contribution_byte1 + 256)[selector_pair[k]];
        const DWORD other = (conversion.contribution_byte0 + 256)[selector_pair[k + 64]];
        colour += other;
        first += colour;
        const DWORD low = (BLEND_MID(first) | BLEND_HIGH(first) | BLEND_LOW(first)) & 0xffff;
        const DWORD second = (conversion.contribution_byte3 + 256)[data_row[k * 2 + 1]] + colour;
        const DWORD high = (BLEND_HIGH(second) | BLEND_LOW(second) | BLEND_MID(second)) & 0xffff0000;
        packed_output[k] = high | low;
    } while (++k < 8);
}

void __cdecl media_write_row_8(DWORD *coefficient_row, DWORD *selector_pair, BYTE *packed_output) {
    const DWORD *const remap = conversion.remap_or_lookup_storage.words + 512;
    int k = 0;
    do {
        const DWORD high = remap[(int)selector_pair[k + 64] * 2] << 8 | remap[(int)coefficient_row[k * 2 + 1] * 2];
        const DWORD low = remap[(int)selector_pair[k] * 2] << 8 | remap[(int)coefficient_row[k * 2] * 2];
        ((DWORD *)packed_output)[k] = high << 16 | low;
    } while (++k < 8);
}

// Write every byte twice.
extern "C" void __cdecl media_double_pixels(unsigned int *src, unsigned char *dst, int count) {
    do {
        const DWORD pixels = *src++;
        const DWORD low = pixels & 0xffff, high = pixels >> 16;
        ((DWORD *)dst)[0] = (low >> 8) * 0x01010000 | (low & 0xff) * 0x0101;
        ((DWORD *)dst)[1] = (high >> 8) * 0x01010000 | (high & 0xff) * 0x0101;
        dst += 8;
        count -= 4;
    } while (count != 0);
}

// A source word holds two pixels: two of brightness in the high bytes, and the two colours that they share.
void __cdecl media_convert_pixels(unsigned int *src, unsigned int *dst, int count) {
    do {
        const DWORD pixels = *src++;
        DWORD colour = conversion.contribution_byte0[pixels & 0xff];
        const DWORD other = conversion.contribution_byte1[pixels >> 8 & 0xff];
        colour += other;
        const DWORD first = conversion.contribution_byte3[pixels >> 24] + colour;
        const DWORD second = conversion.contribution_byte3[pixels >> 16 & 0xff] + colour;
        const DWORD low = BLEND_HIGH(first) + BLEND_MID(first) + BLEND_LOW(first);
        const DWORD high = BLEND_HIGH(second) + BLEND_LOW(second) + BLEND_MID(second);
        *dst++ = (high & 0xffff0000) | (low & 0xffff);
    } while (--count != 0);
}

int __cdecl media_convert_pixels_doubled(unsigned int *param_1, int *param_2, int param_3) {
    DWORD high;
    do {
        const DWORD pixels = *param_1++;
        DWORD colour = conversion.contribution_byte0[pixels & 0xff];
        const DWORD other = conversion.contribution_byte1[pixels >> 8 & 0xff];
        colour += other;
        const DWORD first = conversion.contribution_byte3[pixels >> 24] + colour;
        const DWORD second = conversion.contribution_byte3[pixels >> 16 & 0xff] + colour;
        param_2[0] = BLEND_HIGH(first) + BLEND_MID(first) + BLEND_LOW(first);
        high = BLEND_HIGH(second) + BLEND_LOW(second) + BLEND_MID(second);
        param_2[1] = high;
        param_2 += 2;
    } while (--param_3 != 0);
    return high;
}

// The same with the mean of two rows.
int __cdecl media_convert_pixels_averaged(int *param_1, int *param_2, int *param_3, int param_4) {
    DWORD high;
    do {
        // BUG(original): the sum of the two words can overflow, so the highest byte loses its highest bit.
        const DWORD pixels = ((DWORD)*param_1++ + (DWORD)*param_2++) >> 1 & 0x7f7f7f7f;
        DWORD colour = conversion.contribution_byte0[pixels & 0xff];
        colour += conversion.contribution_byte1[pixels >> 8 & 0xff];
        const DWORD first = conversion.contribution_byte3[pixels >> 24] + colour;
        const DWORD second = conversion.contribution_byte3[pixels >> 16 & 0xff] + colour;
        param_3[0] = BLEND_LOW(first) + BLEND_HIGH(first) + BLEND_MID(first);
        high = BLEND_MID(second) + BLEND_HIGH(second) + BLEND_LOW(second);
        param_3[1] = high;
        param_3 += 2;
    } while (--param_4 != 0);
    return high;
}
