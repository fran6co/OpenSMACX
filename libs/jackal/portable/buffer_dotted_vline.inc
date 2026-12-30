// BUG(original): a line of one pixel has no dot, and then the count wraps: it writes until the program stops.
{
    char *at = dest;
    unsigned int count = (unsigned int)(y2 - y1 + 1) >> 1;
    do {
        *at = (char)color;
        at += pitch * 2;
    } while (--count);
}
