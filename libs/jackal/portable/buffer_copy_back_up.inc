// Each row from right to left.
//
// BUG(original): the start is `width & 3` bytes too far to the right. Only a width that is a multiple of four comes out
// right; otherwise the row loses bytes at its left end and changes others outside of it.
{
    const int destination_gap = destination_stride - width;
    const int source_gap = source_stride - width;
    unsigned char *to = destination;
    const unsigned char *from = source;
    int row = height;
    BufferCopyRemainder = width & 3;
    from += BufferCopyRemainder;
    to += BufferCopyRemainder;
    do {
        // Four bytes at once also where the two overlap.
        unsigned int count;
        for (count = (unsigned int)width >> 2; count; count--) {
            unsigned int four_pixels;
            memcpy(&four_pixels, from, 4);
            memcpy(to, &four_pixels, 4);
            from -= 4;
            to -= 4;
        }
        for (count = BufferCopyRemainder; count; count--) *to-- = *from--;
        from -= source_gap;
        to -= destination_gap;
    } while (--row);
}
