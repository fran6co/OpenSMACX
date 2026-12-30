// Only where the light is below the threshold, or everything in one colour.
{
    const bool lit = true;
    const auto pixel = [&](const unsigned char *texel, const unsigned char *, unsigned char *to, unsigned char light) {
        if (!(TextureRasterDither & 1)) {
            *to = TextureRasterScratch494;
        } else if ((signed char)light < (signed char)TextureRasterLightThreshold) {
            *to = *texel + light;
        }
    };
    #include "texture_clip.h"
    if (visible) {
        #include "texture_row.h"
    }
}
