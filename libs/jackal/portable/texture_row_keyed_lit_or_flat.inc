// All but one colour, with light or in one colour.
{
    const bool lit = true;
    const auto pixel = [&](const unsigned char *texel, const unsigned char *, unsigned char *to, unsigned char light) {
        if (*texel == (unsigned char)TextureRasterLightThreshold) return;
        *to = TextureRasterDither & 1 ? *texel + light : TextureRasterScratch494;
    };
    #include "texture_clip.h"
    if (visible) {
        #include "texture_row.h"
    }
}
