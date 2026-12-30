// Draws only the shadow, colour 0.
{
    const auto skip = [=](const unsigned char *from) { return *from != 0; };
    const auto shade = [=](const unsigned char *, unsigned char *to, int) -> unsigned char {
        return SpriteRasterRemapTable.single[*to];
    };
    #include "sprite_grow.h"
}
