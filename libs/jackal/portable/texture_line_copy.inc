// BUG(original): backwards it adds a byte of the step to the colour.
{
    const bool lit = false;
    const int upper_half = 0;
    const int middle = 0;
    const bool carry_ahead = false;
    const int line = (int)TextureRasterPixelBase + TextureRasterRowOffset * TextureRasterBufferStride;
    const auto pixel = [&](const unsigned char *texel, const unsigned char *, unsigned char *to,
                           bool backwards, bool, int move) {
        *to = *texel + (backwards ? (unsigned char)(move >> 8) : 0);
    };
    #include "texture_line.h"
    draw_line(start_row, acc_y, acc_x, end_row, end_y - acc_y, end_x - acc_x);
}
