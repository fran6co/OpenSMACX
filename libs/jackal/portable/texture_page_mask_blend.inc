// Like texture_page_mask_lit, but in weak light the pixel mixes with what is there.
{
    const bool lit = true;
    const bool inclusive = false;
    const auto pixel = [&](const unsigned char *texel, const unsigned char *mask, unsigned char *to,
                           unsigned char light) {
        const unsigned char kind = ((const unsigned char *)TextureRasterScratch550)[*mask];
        if (kind == 0) return;
        if (kind != 1) {
            *to = kind;
        } else if ((signed char)light < (signed char)TextureRasterScratch560) {
            *to = TextureRasterPalette[light << 8 | *to];
        } else {
            *to = *texel + light;
        }
    };
    #include "texture_clip.h"
    if (visible) {
        #include "texture_page.h"
    }
}
