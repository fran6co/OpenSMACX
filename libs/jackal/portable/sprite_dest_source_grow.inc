// The shape changes the colours that are there.
{
    const auto skip = [=](const unsigned char *from) { return *from == (unsigned char)transparent; };
    const auto shade = [=](const unsigned char *, unsigned char *to, int) -> unsigned char {
        return SpriteRasterRemapTable.single[*to];
    };
    #include "sprite_grow.h"
}
