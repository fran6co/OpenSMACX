result = 0;
if (str) {
    for (char *at = str; *at; at++) {
        const signed char c = *at;
        if (c >= findnum_digits[0] && c <= findnum_digits[1]) {
            result = at;
            break;
        }
    }
}
