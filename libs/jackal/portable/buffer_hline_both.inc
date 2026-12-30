{
    unsigned char *at = bits;
    int left = phase;
    int count = x2 - x1 + 1;
    do {
        if (left >= 0) {
            *at = (unsigned char)second_color;
            if (--left == 0) left = pattern_on;
        } else {
            *at = (unsigned char)first_color;
            if (++left == 0) left = pattern_off;
        }
        at++;
    } while (--count);
}
