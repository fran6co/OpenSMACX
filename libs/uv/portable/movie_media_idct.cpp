// MOVIE_MEDIA_IDCT.ASM in C++ - uV's MAD decoder: the coefficient reader, the inverse DCT and the 8-bit writer.
#include "stdafx.h"
#include "movie_media.h"
#include "movie_decoder_owner.h"
#include "movie_decoder_huffman.h"
#include "movie_media_idct.h"

MediaDecoderIdctStorage movie_media_idct_storage = {
    0, 0,           // output pitch and current destination
    {0, 0, 0, 0},   // floating-point scratch: local variables here
    {0x5A82799A,    // round(2^31 / sqrt(2))
     0x3F0A8BD4,    // 0.541196100146197
     0x3FA73D75,    // 1.3065629648763766
     0x3EC3EF15,    // 0.3826834323650898
     0x59C00000},   // 6755399441055744.0
    {0},            // butterfly intermediates
};

#define idct_constants (*(const MediaIdctConstants *)movie_media_idct_storage.constant_words)
#define tables movie_media_decoder_tables

namespace movie_decoder_huffman {

// The reader of the frame's bits. Its next bits are the highest ones of the accumulator.
struct Reader {
    const unsigned char *cursor;
    unsigned int accumulator;
    int count;

    void skip(int bits) {
        accumulator <<= bits & 31;
        count -= bits;
        if (count < 16) {
            accumulator |= *(const unsigned short *)cursor << ((16 - count) & 31);
            cursor += 2;
            count += 16;
        }
    }
};

// Read a block: its DC value, then pairs of a run of zeros and a coefficient, until the end mark. Returns the index
// after the last coefficient.
int decode_coefficients() {
    Reader reader = {movie_media_frame_bit_cursor, movie_media_frame_bit_accumulator, movie_media_frame_bit_count};
    tables.decoded_coefficient_words[0] =
        ((int)reader.accumulator >> 24) * tables.decoded_coefficient_scale_words[0];
    reader.skip(8);
    for (int clear = 1; clear < 64; clear++) tables.decoded_coefficient_words[clear] = 0;
    int index = 1;
    // dc_next_symbol
    for (;;) {
        unsigned int symbol = tables.primary_symbol_words[reader.accumulator >> 23];
        const unsigned char kind = symbol;
        if ((signed char)kind <= 9) {
            // The code is complete, and `kind` is its length.
        } else if (kind < 0x10) {
            reader.skip(9);
            symbol = tables.secondary_symbol_words_a[reader.accumulator >> 24];
        } else if (kind < 0x20) {
            // dc_secondary_b
            reader.skip(6);
            symbol = tables.secondary_symbol_words_b[reader.accumulator >> 24];
        } else if (kind < 0x30) {
            // dc_long_class: the run and the coefficient themselves
            reader.skip(6);
            symbol = (reader.accumulator & 0xffff0000) | 0x10;
        } else {
            // dc_terminal
            reader.skip(2);
            break;
        }
        // dc_store
        index += symbol >> 16 & 0x3f;
        reader.skip(symbol & 0xff);
        const int offset = tables.coefficient_position_byte_offsets[index];
        index++;
        *(int *)((BYTE *)tables.decoded_coefficient_words + offset) =
            ((int)symbol >> 22) * *(int *)((BYTE *)tables.decoded_coefficient_scale_words + offset);
    }
    // dc_done
    movie_media_frame_bit_cursor = reader.cursor;
    movie_media_frame_bit_accumulator = reader.accumulator;
    movie_media_frame_bit_count = reader.count;
    return index;
}

}  // namespace movie_decoder_huffman

// One row of a macroblock: sixteen brightness bytes of eight, and eight of each colour, through the remap table.
int __cdecl media_write_row_pair_8(const unsigned char *srcA, const unsigned char *srcB, unsigned int *dst) {
    const BYTE *const remap = (const BYTE *)movie_media_conversion_tables.remap_or_lookup_storage.words;
    unsigned int packed;
    int k = 0;
    do {
        const unsigned int high = remap[srcA[k * 8 + 2]] << 8 | remap[srcA[k * 8 + 6]];
        const unsigned int low = remap[srcB[k * 4 + 2]] << 8 | remap[srcB[k * 4 + 0x102]];
        packed = high << 16 | low;
        dst[k] = packed;
    } while (++k < 8);
    return packed;
}

void __cdecl media_write_macroblock_8(const BYTE *component_rows, const BYTE *chroma_rows, BYTE *destination,
                         int row_pitch_bytes) {
    for (int row = 0; row < 16; row++) {
        media_write_row_pair_8(component_rows, chroma_rows, (unsigned int *)destination);
        component_rows += 0x40;
        if (row & 1) chroma_rows += 0x20;
        destination += row_pitch_bytes;
    }
}

static void media_mad_idct_first_pass(const int *source) {
    media_idct_columns(source, movie_media_idct_storage.current_output_pointer, idct_constants);
}

static void media_mad_idct_second_pass(const int *source) {
    media_idct_butterfly(source, movie_media_idct_storage.current_output_pointer, idct_constants);
}

void __cdecl media_mad_idct_block(unsigned char *row_base, int stride_arg) {
    movie_media_idct_storage.output_pitch_bytes = stride_arg << 2;
    int k;
    for (k = 0; k < 8; k++) {
        movie_media_idct_storage.current_output_pointer = movie_media_idct_storage.intermediate_words + k;
        media_mad_idct_first_pass(tables.decoded_coefficient_words + k * 8);
    }
    movie_media_idct_storage.current_output_pointer = (int *)row_base;
    media_mad_idct_second_pass(movie_media_idct_storage.intermediate_words);
    for (k = 1; k < 8; k++) {
        movie_media_idct_storage.current_output_pointer = (int *)(
            (BYTE *)movie_media_idct_storage.current_output_pointer + movie_media_idct_storage.output_pitch_bytes);
        media_mad_idct_second_pass(movie_media_idct_storage.intermediate_words + k * 9);
    }
}
