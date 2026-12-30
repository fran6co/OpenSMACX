{
    unsigned int bits = bitfield;
    bitfield = 0;
    do {
        bitfield += bits & 1;
        bits >>= 1;
    } while (bits);
}
