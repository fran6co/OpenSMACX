// Four pixels in a group. The first group of a row is the one that can be shorter: the row starts inside it.
{
    const unsigned char *from = src_ptr;
    unsigned char *to = dest_pixels;
    int row = blit_lines;
    if (cols & 3) BufferMaskGroupCount++;
    do {
        int group = BufferMaskGroupCount;
        switch (cols & 3) {
            do {
            case 0:
                if (*to == (unsigned char)color) *to = *from;
                from++;
                to++;
            case 3:
                if (*to == (unsigned char)color) *to = *from;
                from++;
                to++;
            case 2:
                if (*to == (unsigned char)color) *to = *from;
                from++;
                to++;
            case 1:
                if (*to == (unsigned char)color) *to = *from;
                from++;
                to++;
            } while (--group);
        }
        from += BufferMaskSourceRowGap;
        to += MaskDestRowTail;
    } while (--row);
}
