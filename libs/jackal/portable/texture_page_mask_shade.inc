// The mask picks a shade. The first five add to the colour and the light, the others are the colour.
{
    const bool lit = true;
    const bool inclusive = false;
    const auto pixel = [&](const unsigned char *texel, const unsigned char *mask, unsigned char *to,
                           unsigned char light) {
        const unsigned char shade = ((const unsigned char *)TextureRasterScratch550)[*mask];
        *to = *mask < 5 ? *texel + light + shade : shade;
    };
    #include "texture_clip.h"
    if (visible) {
        #include "texture_page.h"
    }
}
