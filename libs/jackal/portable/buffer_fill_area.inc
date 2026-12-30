{
    const unsigned int four_pixels = (unsigned char)color * 0x01010101u;
    char *at = destination;
    int row = rows;
    do {
        unsigned int count;
        for (count = (unsigned int)width >> 2; count; count--) {
            memcpy(at, &four_pixels, 4);
            at += 4;
        }
        for (count = width & 3; count; count--) *at++ = (char)color;
        at += (int)BufferFillPitchGap;
    } while (--row);
}
