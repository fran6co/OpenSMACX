// One colour for the whole shape.
{
    const auto skip = [=](const unsigned char *from, int place) { return *from == (unsigned char)transparent; };
    const auto shade = [=](const unsigned char *, unsigned char *) -> unsigned char {
        return (unsigned char)SpriteRasterColorIndex;
    };
    #include "sprite_shrink.h"
}
