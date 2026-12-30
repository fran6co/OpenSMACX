result = 0;
if (start && end) {
    const char *at = end;
    int count = end - start;
    if (count) {
        do {
            if (*at == value) {
                result = at;
                break;
            }
            at--;
        } while (--count);
    }
}
