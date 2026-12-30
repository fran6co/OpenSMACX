// The mask says which pixels to leave out (0), to copy (1) or to give a colour of their own.
{
    const bool lit = false;
    const bool inclusive = false;
    const auto pixel = [&](const unsigned char *texel, const unsigned char *mask, unsigned char *to, unsigned char) {
        const unsigned char kind = ((const unsigned char *)TextureRasterScratch550)[*mask];
        if (kind != 0) *to = kind == 1 ? *texel : kind;
    };
    #include "texture_clip.h"
    if (visible) {
        #include "texture_page.h"
    }
}
