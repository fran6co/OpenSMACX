{
    unsigned int groups = (unsigned int)width >> 2;
    if (width & 3) groups++;
    const unsigned int four_pixels = (unsigned char)color * 0x01010101u;
    unsigned char *at = (unsigned char *)pixels;
    for (unsigned int count = groups * height; count; count--) {
        memcpy(at, &four_pixels, 4);
        at += 4;
    }
}
