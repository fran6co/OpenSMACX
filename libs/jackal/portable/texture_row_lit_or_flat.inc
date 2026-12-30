// With light, or in one colour.
{
    const bool lit = true;
    // BUG(original): the next pixel is read before the step, so every texel comes one pixel late.
    const unsigned char *late = 0;
    const auto pixel = [&](const unsigned char *texel, const unsigned char *, unsigned char *to, unsigned char light) {
        *to = (late != 0 ? *late : *texel) + light;
        late = texel;
    };
    #include "texture_clip.h"
    if (visible && !(TextureRasterDither & 1)) {
        unsigned char *to = (unsigned char *)(TextureRasterSpanRight + TextureRasterRowOffset);
        do {
            *to = TextureRasterScratch494;
            to++;
        } while (--count);
    } else if (visible) {
        #include "texture_row.h"
    }
}
