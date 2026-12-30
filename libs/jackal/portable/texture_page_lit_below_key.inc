// Only where the light is below the threshold.
{
    const bool lit = true;
    const bool inclusive = false;
    const auto pixel = [&](const unsigned char *texel, const unsigned char *, unsigned char *to, unsigned char light) {
        if ((signed char)light < (signed char)TextureRasterLightThreshold) *to = *texel + light;
    };
    #include "texture_clip.h"
    if (visible) {
        #include "texture_page.h"
    }
}
