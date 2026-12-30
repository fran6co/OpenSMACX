// Mixes the colour of the sprite with the one that is there.
{
    const auto skip = [=](const unsigned char *from) { return *from == (unsigned char)transparent; };
    const auto shade = [=](const unsigned char *from, unsigned char *to, int) -> unsigned char {
        return SpriteRasterRemapTable.single[*from << 8 | *to];
    };
    #include "sprite_grow.h"
}
