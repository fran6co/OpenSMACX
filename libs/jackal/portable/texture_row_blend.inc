// The texture says how to change what is there: 0 leaves it, the others pick a table.
{
    const bool lit = false;
    const auto pixel = [&](const unsigned char *texel, const unsigned char *, unsigned char *to, unsigned char) {
        const unsigned char kind = ((const unsigned char *)TextureRasterScratch550)[*texel];
        if (kind != 0) *to = TextureRasterPalette[(kind - 1) << 8 | *to];
    };
    #include "texture_clip.h"
    if (visible) {
        #include "texture_row.h"
    }
}
