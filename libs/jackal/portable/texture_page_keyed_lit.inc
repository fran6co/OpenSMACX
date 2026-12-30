// All but one colour, with light.
{
    const bool lit = true;
    const bool inclusive = false;
    const auto pixel = [&](const unsigned char *texel, const unsigned char *, unsigned char *to, unsigned char light) {
        if (*texel != (unsigned char)TextureRasterLightThreshold) *to = *texel + light;
    };
    #include "texture_clip.h"
    if (visible) {
        #include "texture_page.h"
    }
}
