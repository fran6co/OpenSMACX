// MOVIE_MEDIA_OUTPUT.ASM in C++ - the kernels of uV's motion frames.
//
// media_set_vga_palette is not here: it writes to the ports of a VGA card with the interrupts off, which Windows does
// not allow, and nothing calls it.
#include "stdafx.h"
#include <string.h>
#include "movie_media.h"

static inline DWORD load_dword(const void *from) {
    DWORD value;
    memcpy(&value, from, 4);
    return value;
}

static inline void copy_dword(BYTE *to, const BYTE *from) {
    const DWORD value = load_dword(from);
    memcpy(to, &value, 4);
}

static inline DWORD rotate_right(DWORD value, DWORD bits) {
    return value >> (bits & 31) | value << (-bits & 31);
}

// Byte by byte from the start: a match may overlap what it writes.
static inline void copy_bytes(BYTE *&to, const BYTE *&from, DWORD count) {
    for (; count; count--) *to++ = *from++;
}

// Unpack Electronic Arts' RefPack: literal bytes and matches behind them.
//
// BUG(original): it ends by restoring all registers, which loses the unpacked size that it was going to return. The
// caller does not use the result; here it is the size.
extern "C" int __cdecl media_refpack_decode(unsigned short *samples, unsigned char *steps, int decode) {
    const BYTE *source = (const BYTE *)samples;
    BYTE *destination = steps;
    int size = 0;
    if (source == 0) return size;
    const BYTE flags = *source;
    source += 2;
    if (flags & 1) source += 3;
    size = source[0] << 16 | source[1] << 8 | source[2];
    source += 3;
    if (decode == 0) return size;
    for (;;) {
        const DWORD code = load_dword(source);
        const BYTE first = code, second = code >> 8, third = code >> 16, fourth = code >> 24;
        DWORD offset, count;
        if (!(first & 0x80)) {
            source += 2;
            copy_bytes(destination, source, first & 3);
            offset = first >> 5 << 8 | second;
            count = (first >> 2 & 7) + 3;
        } else if (!(first & 0x40)) {
            source += 3;
            copy_bytes(destination, source, second >> 6);
            offset = (second & 0x3f) << 8 | third;
            count = (first & 0x3f) + 4;
        } else if (!(first & 0x20)) {
            source += 4;
            copy_bytes(destination, source, first & 3);
            offset = (first & 0x10) << 12 | second << 8 | third;
            count = (first >> 2 & 3) << 8 | fourth;
            count += 5;
        } else if (first < 0xfc) {
            source += 1;
            for (count = (first & 0x1f) + 1; count; count--) {
                copy_dword(destination, source);
                destination += 4;
                source += 4;
            }
            continue;
        } else {
            source += 1;
            copy_bytes(destination, source, first & 3);
            return size;
        }
        const BYTE *match = destination - offset - 1;
        copy_bytes(destination, match, count);
    }
}

// Spread `count` numbers of `width` bits, the first in the lowest bits.
extern "C" void __cdecl media_unpack_block_indices(unsigned int *scratch_words, const unsigned char *compressed,
                                         int count, int width) {
    DWORD bit = 0;
    const DWORD mask = (1u << (width & 31)) - 1;
    for (; count >= 4; count -= 4) {
        DWORD value = rotate_right(load_dword(compressed + (bit >> 3)), bit & 7);
        scratch_words[0] = value & mask;
        scratch_words[1] = rotate_right(value, width) & mask;
        const DWORD half = bit + width * 2;
        value = rotate_right(load_dword(compressed + (half >> 3)), half & 7);
        scratch_words[2] = value & mask;
        scratch_words[3] = rotate_right(value, width) & mask;
        scratch_words += 4;
        bit += width * 4;
    }
    for (; count >= 1; count--) {
        *scratch_words++ = rotate_right(load_dword(compressed + (bit >> 3)), bit & 7) & mask;
        bit += width;
    }
}

// Put a frame together from blocks of 4 by 4 pixels. An index below the limit moves a block of the previous frame, any
// other takes one of the new blocks.
extern "C" void __cdecl media_compose_motion_frame(const unsigned int *index_words, unsigned char *previous_frame,
                                         unsigned char *current_frame, int run_limit, int *motion_offsets,
                                         MediaDecodedPixelBlock4x4 *block_scratch, int pitch, int run_count,
                                         int height_groups) {
    BYTE *destination = current_frame;
    do {
        int run = run_count;
        do {
            const int index = *index_words++;
            if (index < run_limit) {
                const BYTE *moved = motion_offsets[index] + (previous_frame - current_frame) + destination;
                copy_dword(destination, moved);
                copy_dword(destination + pitch, moved + pitch);
                copy_dword(destination + pitch * 2, moved + pitch * 2);
                copy_dword(destination + pitch * 3, moved + pitch * 3);
            } else {
                const BYTE *block = block_scratch[index - run_limit].pixels;
                copy_dword(destination, block);
                copy_dword(destination + pitch, block + 4);
                copy_dword(destination + pitch * 2, block + 8);
                copy_dword(destination + pitch * 3, block + 12);
            }
            destination += 4;
        } while (--run > 0);
        destination += pitch * 3;
    } while (--height_groups > 0);
}
