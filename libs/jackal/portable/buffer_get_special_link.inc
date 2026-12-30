{
    char *at = text;
    int left = *remaining;
    if (left) {
        do {
            const char c = *at;
            if (c == '{' || c == '}' || c == '[' || c == ']' || c == '$' || c == '=') break;
            at++;
        } while (--left);
        *remaining = left;
        text = at;
    }
}
