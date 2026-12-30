{
    const auto skip = [=](const unsigned char *from) { return *from == (unsigned char)transparent; };
    const auto shade = [=](const unsigned char *from, unsigned char *, int) -> unsigned char { return *from; };
    #include "sprite_grow.h"
}
