// With light and the shade that the mask picks.
//
// BUG(original): backwards the first pixel gets no shade, and a carry goes one texel ahead instead of back.
{
    const bool lit = true;
    const int upper_half = end_row;
    const int middle = 0;
    const bool carry_ahead = true;
    const int line = (int)TextureRasterPixelBase + TextureRasterRowOffset * TextureRasterBufferStride;
    const auto pixel = [&](const unsigned char *texel, const unsigned char *mask, unsigned char *to,
                           bool backwards, bool first, int) {
        int shade = TextureRasterLightAccumB.dword >> 8;
        if (!backwards || !first) shade += ((const int *)TextureRasterScratch550)[*mask];
        *to = *texel + (unsigned char)shade;
        TextureRasterLightAccumB.words.low_word += TextureRasterLightPackA.low_word;
    };
    #include "texture_line.h"
    draw_line(start_row, acc_y, acc_x, end_row, end_y - acc_y, end_x - acc_x);
}
