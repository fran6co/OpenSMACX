// Mixes the colour of the sprite with the one that is there.
{
    const auto skip = [=](const unsigned char *from) { return *from == (unsigned char)transparent; };
    const auto shade = [=](const unsigned char *from, unsigned char *to) -> unsigned char {
        return ((const unsigned char *)multi_table)[*from << 8 | *to];
    };
    #include "sprite_plain.h"
}
