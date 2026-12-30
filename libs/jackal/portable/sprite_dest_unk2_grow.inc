// The shape without its shadow, colour 0. Sprite::draw with a table does the same, though its other sizes
// draw colour 0.
//
// BUG(original): with four lines for a pixel the colour comes from what is there, with fewer from the sprite.
{
    const auto skip = [=](const unsigned char *from) { return *from == (unsigned char)transparent || *from == 0; };
    const auto shade = [=](const unsigned char *from, unsigned char *to, int lines) -> unsigned char {
        return SpriteRasterRemapTable.single[lines == 4 ? *to : *from];
    };
    #include "sprite_grow.h"
}
