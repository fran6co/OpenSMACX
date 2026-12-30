// One colour for the whole shape.
{
    const auto skip = [=](const unsigned char *from) { return *from == (unsigned char)transparent; };
    const auto shade = [=](const unsigned char *, unsigned char *, int) -> unsigned char {
        return (unsigned char)SpriteRasterColorIndex;
    };
    #include "sprite_grow.h"
}
