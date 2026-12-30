{
    const char *at = data;
    unsigned int count = file_size;
    do {
        sum ^= *at++;
    } while (--count);
}
