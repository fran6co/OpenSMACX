// Draws a sprite in its own size. The file that includes this says which pixels to skip and what to write.
//
// Four pixels in a group. The first group of a row is the one that can be shorter: the row starts inside it.
const unsigned char *from = source;
unsigned char *to = dest_ptr;
const auto pixel = [&] {
    if (!skip(from)) *to = shade(from, to);
    from++;
    to++;
};
if (SpriteRasterDestinationWidth & 3) SpriteRasterWholeGroups++;
do {
    int group = SpriteRasterWholeGroups;
    switch (SpriteRasterDestinationWidth & 3) {
        do {
        case 0: pixel();
        case 3: pixel();
        case 2: pixel();
        case 1: pixel();
        } while (--group);
    }
    from += SpriteRasterSrcRowTail;
    to += SpriteRasterDestinationRowSkip;
} while (--SpriteRasterOutputRowCount);
