// Other colours for the sprite.
{
    const auto skip = [=](const unsigned char *from, int place) { return *from == (unsigned char)transparent; };
    const auto shade = [=](const unsigned char *from, unsigned char *) -> unsigned char { return table[*from]; };
    #include "sprite_shrink.h"
}
