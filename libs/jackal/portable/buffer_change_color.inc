{
    unsigned char *at = pixel;
    int row = area_height;
    do {
        int column = area_width;
        do {
            if (*at == (unsigned char)old_color) *at = (unsigned char)new_color;
            at++;
        } while (--column);
        at += remainder;
    } while (--row);
}
