{
    char *at = pixel;
    int count = y2 - y1 + 1;
    do {
        *at = (char)color;
        at += pitch;
    } while (--count);
}
