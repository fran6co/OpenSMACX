{
    const char *at = buffer;
    unsigned int count = buffer_size;
    do {
        seed ^= *at++;
    } while (--count);
}
