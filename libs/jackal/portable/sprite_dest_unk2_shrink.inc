// BUG(original): only the first pixel of a group leaves out the shadow. The other three draw nothing else. The
// colour comes from the sprite, not from what is there as in the other two sizes.
{
    const auto skip = [=](const unsigned char *from, int place) {
        return *from == (unsigned char)transparent || (place == 0 ? *from == 0 : *from != 0);
    };
    const auto shade = [=](const unsigned char *from, unsigned char *) -> unsigned char { return table[*from]; };
    #include "sprite_shrink.h"
}
