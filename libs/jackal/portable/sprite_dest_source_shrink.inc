// The shape changes the colours that are there.
{
    const auto skip = [=](const unsigned char *from, int place) { return *from == (unsigned char)transparent; };
    const auto shade = [=](const unsigned char *, unsigned char *to) -> unsigned char { return table[*to]; };
    #include "sprite_shrink.h"
}
