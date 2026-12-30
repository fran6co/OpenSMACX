// Colour 0 is a shadow: it changes the colour that is there.
{
    const auto skip = [=](const unsigned char *from) { return *from == (unsigned char)transparent; };
    const auto shade = [=](const unsigned char *from, unsigned char *to, int) -> unsigned char {
        return *from == 0 ? SpriteRasterRemapTable.single[*to] : *from;
    };
    #include "sprite_grow.h"
}
