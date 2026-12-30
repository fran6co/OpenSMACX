// The shape changes the colours that are there, but not where it has its shadow, colour 0.
{
    const auto skip = [=](const unsigned char *from) { return *from == (unsigned char)transparent || *from == 0; };
    const auto shade = [=](const unsigned char *, unsigned char *to) -> unsigned char { return table[*to]; };
    #include "sprite_plain.h"
}
