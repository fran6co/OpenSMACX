// All but one colour.
{
    const bool lit = false;
    const bool inclusive = false;
    const auto pixel = [&](const unsigned char *texel, const unsigned char *, unsigned char *to, unsigned char) {
        if (*texel != (unsigned char)TextureRasterLightThreshold) *to = *texel;
    };
    #include "texture_clip.h"
    if (visible) {
        #include "texture_page.h"
    }
}
