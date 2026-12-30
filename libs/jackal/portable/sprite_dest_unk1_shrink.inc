// Draws only the shadow, colour 0.
{
    const auto skip = [=](const unsigned char *from, int place) { return *from != 0; };
    const auto shade = [=](const unsigned char *, unsigned char *to) -> unsigned char { return table[*to]; };
    #include "sprite_shrink.h"
}
