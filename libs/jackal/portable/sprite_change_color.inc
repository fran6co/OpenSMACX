// BUG(original): fewer than four pixels in all stay as they are.
if (group_count) {
    const auto pixel = [&] {
        if (*pixels == (unsigned char)old_color) *pixels = (unsigned char)new_color;
        pixels++;
    };
    do {
        pixel();
        pixel();
        pixel();
        pixel();
    } while (--group_count);
    if (tail_count) {
        do {
            pixel();
        } while (--tail_count);
    }
}
