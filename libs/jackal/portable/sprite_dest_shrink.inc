// Colour 0 is a shadow: it changes the colour that is there.
{
    const auto skip = [=](const unsigned char *from, int place) { return *from == (unsigned char)transparent; };
    const auto shade = [=](const unsigned char *from, unsigned char *to) -> unsigned char {
        return *from == 0 ? table[*to] : *from;
    };
    #include "sprite_shrink.h"
}
