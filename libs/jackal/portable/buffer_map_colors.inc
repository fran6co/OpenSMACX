{
    unsigned char *at = pixel;
    int row = rows;
    do {
        int column = width;
        do {
            *at = table[*at];
            at++;
        } while (--column);
        at += row_gap;
    } while (--row);
}
