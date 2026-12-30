// All but one colour, as it is or in one colour.
{
    const bool lit = false;
    const auto pixel = [&](const unsigned char *texel, const unsigned char *, unsigned char *to, unsigned char) {
        if (*texel == (unsigned char)TextureRasterLightThreshold) return;
        *to = TextureRasterDither & 1 ? *texel : TextureRasterScratch494;
    };
    #include "texture_clip.h"
    if (visible) {
        #include "texture_row.h"
    }
}
