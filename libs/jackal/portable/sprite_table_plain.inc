// Other colours for the sprite.
{
    const auto skip = [=](const unsigned char *from) { return *from == (unsigned char)transparent; };
    const auto shade = [=](const unsigned char *from, unsigned char *) -> unsigned char { return table[*from]; };
    #include "sprite_plain.h"
}
