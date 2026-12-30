// With the shade that the mask picks, and light for the colours in a table.
//
// BUG(original): u goes 256 times as far as it should. The table has bytes, but this reads four of them. Backwards the
// first pixel gets no shade, and a carry goes one texel ahead instead of back.
{
    const bool lit = true;
    const int upper_half = TextureRasterLightStepB;
    const int middle = 0;
    const bool carry_ahead = true;
    const int line = (int)TextureRasterPixelBase + TextureRasterRowOffset * TextureRasterBufferStride;
    const auto pixel = [&](const unsigned char *texel, const unsigned char *mask, unsigned char *to,
                           bool backwards, bool first, int) {
        int shade = 0;
        int has_light;
        memcpy(&has_light, (const char *)TextureRasterScratch55C + *texel, sizeof has_light);
        if (has_light) {
            if (!first) TextureRasterLightAccumB.words.low_word += TextureRasterLightPackA.low_word;
            shade = TextureRasterLightAccumB.dword >> 8;
        }
        if (!backwards || !first) shade += ((const int *)TextureRasterScratch550)[*mask];
        *to = *texel + (unsigned char)shade;
    };
    #include "texture_line.h"
    draw_line(start_row, acc_y, acc_x, end_row, (end_y - acc_y) << 8, end_x - acc_x);
}
