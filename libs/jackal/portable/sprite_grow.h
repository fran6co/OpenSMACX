// Draws a sprite larger. The file that includes this says which pixels to skip and what to write.
//
// The tables hold how many columns and lines a pixel fills. The groups are those of sprite_plain.h. The assembly has a
// copy of the loop for each number of lines; the copy for four also gets every number that the others do not take.
const unsigned char *from = source + (SpriteRasterSrcRowBytes * source_y + source_col);
unsigned char *to = dest_ptr;
const int *columns;
int lines;
int pitch;
const auto pixel = [&] {
    if (skip(from)) {
        to += *columns;
    } else {
        const unsigned char value = shade(from, to, lines);
        for (int line = 1;; line++) {
            int count = *columns;
            do {
                *to = value;
                to++;
            } while (--count);
            if (line == lines) break;
            to += pitch;
            to -= *columns;
        }
        to -= pitch * (lines - 1);
    }
    from++;
    columns++;
};
if (SpriteRasterSourceColumns & 3) SpriteRasterWholeGroups++;
do {
    lines = (unsigned char)*SpriteRasterYStepsCursor;
    if (lines != 1 && lines != 2 && lines != 3) lines = 4;
    SpriteRasterYStepsCursor++;
    columns = SpriteRasterColumnCursor;
    pitch = SpriteRasterDestinationRowPitch;
    int group = SpriteRasterWholeGroups;
    switch (SpriteRasterSourceColumns & 3) {
        do {
        case 0: pixel();
        case 3: pixel();
        case 2: pixel();
        case 1: pixel();
        } while (--group);
    }
    to += pitch * (lines - 1);
    from += SpriteRasterSrcRowTail;
    to += SpriteRasterDestinationRowSkip;
} while (--SpriteRasterSourceHeight);
