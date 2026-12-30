// All but one colour.
//
// BUG(original): the place of the line is an address already, and this makes one of it again.
{
    const bool lit = false;
    const int upper_half = 0;
    const int middle = 0x8000;
    const bool carry_ahead = false;
    const int line = (int)TextureRasterPixelBase + TextureRasterRowOffset * TextureRasterBufferStride;
    const auto pixel = [&](const unsigned char *texel, const unsigned char *, unsigned char *to, bool, bool, int) {
        if (*texel != (unsigned char)TextureRasterLightThreshold) *to = *texel;
    };
    #include "texture_line.h"
    draw_line(x, u, v, rx, ru - u, rv - v);
}
