// With light.
{
    const bool lit = true;
    const int upper_half = rx;
    const int middle = 0;
    const bool carry_ahead = false;
    const int line = TextureRasterRowOffset;
    const auto pixel = [&](const unsigned char *texel, const unsigned char *, unsigned char *to, bool, bool, int) {
        *to = *texel + (unsigned char)(TextureRasterLightAccumB.dword >> 8);
        TextureRasterLightAccumB.words.low_word += TextureRasterLightPackA.low_word;
    };
    #include "texture_line.h"
    draw_line(x, u, v, rx, ru - u, rv - v);
}
