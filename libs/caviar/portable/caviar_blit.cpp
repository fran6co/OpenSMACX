// CAVIAR_BLIT.ASM in C++ - Caviar's colour fill and scaled sprite blitters.
//
// The game calls the fill only.
#include <stddef.h>
#include <string.h>

// The blitters share these: the original leaves its cursor and row steps here.
struct CaviarBlitStateCandidate {
    unsigned char *volatile destination_cursor_;
    unsigned int source_row_bytes_;
    unsigned int destination_stride_bytes_;
};
CaviarBlitStateCandidate CaviarBlitState = {0, 0, 0};

#define dest_row CaviarBlitState.destination_cursor_
#define source_pitch CaviarBlitState.source_row_bytes_
#define dest_pitch CaviarBlitState.destination_stride_bytes_

extern "C" {

// Fill a table with a 16-bit colour, `count` times.
void __cdecl vox_fill_colour_table(void *table, unsigned long value, unsigned long count) {
    unsigned char *at = (unsigned char *)table;
    unsigned int colours = (value & 0xFFFF) * 0x10001;
    unsigned int left = count;
    if ((size_t)at & 1) {
        left = left * 2 - 1;  // bytes from here on
        *at++ = colours;
        // BUG(original): this turns the colour by one bit, not by a byte.
        colours = colours >> 1 | colours << 31;
        const unsigned int bytes = left & 3;
        for (left >>= 2; left; left--, at += 4) memcpy(at, &colours, 4);
        if (bytes & 2) {
            memcpy(at, &colours, 2);
            at += 2;
        }
        if (bytes & 1) *at = colours;
        return;
    }
    if ((size_t)at & 2) {
        memcpy(at, &colours, 2);
        at += 2;
        left--;
    }
    const unsigned int words = left & 1;
    for (left >>= 1; left; left--, at += 4) memcpy(at, &colours, 4);
    if (words) memcpy(at, &colours, 2);
}

// Copy a scaled 16-bit picture without the pixels that have the key's colour. The step is 16.16.
void __cdecl vox_blit_transparent(
    unsigned char *dest, const unsigned short *source, int dest_x, int dest_y, int columns, int rows,
    unsigned int step, int source_w, int dest_w, unsigned short key) {
    if (columns <= 0 || rows <= 0) return;
    source_pitch = source_w * 2;
    dest_pitch = dest_w * 2;
    dest_row = dest + (dest_y * dest_w + dest_x) * 2;
    unsigned int y = 0;
    do {
        unsigned int x = 0;
        unsigned short *to = (unsigned short *)dest_row;
        int column = columns;
        do {
            const unsigned short pixel = source[x >> 16];
            if (pixel != key) *to = pixel;
            to++;
            x += step;
        } while (--column);
        dest_row = dest_row + (int)dest_pitch;
        y += step;
        source = (const unsigned short *)((const char *)source + (int)((y >> 16) * source_pitch));
        y &= 0xFFFF;
    } while (--rows);
}

// Change the 16-bit pixels under a scaled 8-bit picture with a table, except where the picture is 0.
void __cdecl vox_remap_16(
    unsigned char *dest, const unsigned char *source, int dest_x, int dest_y, int columns, int rows,
    unsigned int step_x, unsigned int step_y, int source_w, int dest_w, const unsigned short *table) {
    if (columns <= 0 || rows <= 0) return;
    dest_pitch = dest_w * 2;
    dest_row = dest + (dest_y * dest_w + dest_x) * 2;
    unsigned int y = 0;
    do {
        unsigned int x = 0;
        unsigned short *to = (unsigned short *)dest_row;
        int column = columns;
        do {
            if (source[x >> 16]) *to = table[*to];
            to++;
            x += step_x;
        } while (--column);
        dest_row = dest_row + (int)dest_pitch;
        y += step_y;
        source += (int)((y >> 16) * source_w);
        y &= 0xFFFF;
    } while (--rows);
}

// Copy a scaled 8-bit picture without the pixels that have the key's colour.
void __cdecl vox_blit_transparent_8(
    unsigned char *dest, const unsigned char *source, int dest_x, int dest_y, int columns, int rows,
    unsigned int step, int source_w, int dest_w, unsigned char key) {
    if (columns <= 0 || rows <= 0) return;
    dest_row = dest + dest_y * dest_w + dest_x;
    unsigned int y = 0;
    do {
        unsigned int x = 0;
        unsigned char *to = dest_row;
        int column = columns;
        do {
            const unsigned char pixel = source[x >> 16];
            if (pixel != key) *to = pixel;
            to++;
            x += step;
        } while (--column);
        dest_row = dest_row + dest_w;
        y += step;
        source += (int)((y >> 16) * source_w);
        y &= 0xFFFF;
    } while (--rows);
}

// Change the 8-bit pixels under a scaled 8-bit picture with a table, except where the picture is 0.
void __cdecl vox_remap_8(
    unsigned char *dest, const unsigned char *source, int dest_x, int dest_y, int columns, int rows,
    unsigned int step_x, unsigned int step_y, int source_w, int dest_w, const unsigned char *table) {
    if (columns <= 0 || rows <= 0) return;
    dest_row = dest + dest_y * dest_w + dest_x;
    unsigned int y = 0;
    do {
        unsigned int x = 0;
        unsigned char *to = dest_row;
        int column = columns;
        do {
            if (source[x >> 16]) *to = table[*to];
            to++;
            x += step_x;
        } while (--column);
        dest_row = dest_row + dest_w;
        y += step_y;
        source += (int)((y >> 16) * source_w);
        y &= 0xFFFF;
    } while (--rows);
}

}
