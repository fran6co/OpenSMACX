// Like texture_row_mask_lit, or in one colour.
{
    const bool lit = true;
    const auto pixel = [&](const unsigned char *texel, const unsigned char *mask, unsigned char *to,
                           unsigned char light) {
        const unsigned char kind = ((const unsigned char *)TextureRasterScratch550)[*mask];
        if (kind == 0) return;
        if (!(TextureRasterDither & 1)) {
            *to = TextureRasterScratch494;
        } else {
            *to = kind == 1 ? *texel + light : kind;
        }
    };
    #include "texture_clip.h"
    if (visible) {
        #include "texture_row.h"
    }
}
