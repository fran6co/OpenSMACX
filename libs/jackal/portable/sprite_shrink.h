// Draws a sprite smaller. The file that includes this says which pixels to skip and what to write.
//
// The tables hold how far the next pixel and the next row to draw are away. The groups are those of sprite_plain.h.
const unsigned char *from = source + (SpriteRasterSrcRowBytes * source_y + source_col);
unsigned char *to = dest_ptr;
const int *step;
const auto pixel = [&](int place) {
    if (!skip(from, place)) *to = shade(from, to);
    from += *step;
    to++;
    step++;
};
if (SpriteRasterDestinationWidth & 3) SpriteRasterWholeGroups++;
do {
    step = SpriteRasterColumnCursor;
    int group = SpriteRasterWholeGroups;
    switch (SpriteRasterDestinationWidth & 3) {
        do {
        case 0: pixel(0);
        case 3: pixel(1);
        case 2: pixel(2);
        case 1: pixel(3);
        } while (--group);
    }
    int down = (unsigned char)*SpriteRasterYStepsCursor;
    SpriteRasterYStepsCursor++;
    while (--down) from += SpriteRasterSrcRowBytes;
    from += SpriteRasterSrcRowTail;
    to += SpriteRasterDestinationRowSkip;
} while (--SpriteRasterOutputRowCount);
