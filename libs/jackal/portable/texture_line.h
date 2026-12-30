// Draws the row from (x, u, v) to (rx, ru, rv) and gets the steps by division. The file that includes this says what to
// do with a pixel, where the line of the picture is, whether to start in the middle of a texel, whether a carry goes
// ahead also backwards, and whether there is light.
const auto draw_line = [&](int x, int u, int v, int rx, int across, int down) {
    if (rx <= TextureRasterClipLeft || x >= TextureRasterClipRight || rx <= x) return;
    const int width = (rx - x) << 16;
    const int pitch = TextureRowPitchScratch;
    if (lit) {
        // BUG(original): a division of 64 bits, but nothing sets the upper half. It has the last value of the code
        // before.
        const __int64 change = (__int64)upper_half << 32
            | (unsigned int)((TextureRasterLightStepB - TextureRasterLightAccumB.dword) << 8);
        TextureRasterLightPackA.low_word = (unsigned short)(change / width);
    }
    // Rounds the steps towards zero and starts half a step on.
    int du = (int)((__int64)across * 0x10000 / width);
    const bool backwards = du < 0;
    const int u_rounded = backwards && (du & 0xffff) ? du + 0x10000 : du;
    u += u_rounded >> 1;
    int dv = (int)((__int64)down * 0x10000 / width);
    const int v_rounded = dv < 0 && (dv & 0xffff) ? dv + 0x10000 : dv;
    const int row_step = dv < 0 ? -pitch : pitch;
    v += v_rounded >> 1;
    const int move = (u_rounded >> 16) + (v_rounded >> 16) * pitch;
    const int end = rx < TextureRasterClipRight ? rx : TextureRasterClipRight;
    if (x < TextureRasterClipLeft) {
        const __int64 hidden = (TextureRasterClipLeft - x) << 16;
        u += (int)(du * hidden >> 16);
        v += (int)(dv * hidden >> 16);
        if (lit) TextureRasterLightAccumB.dword += (int)(TextureRasterLightPackA.low_word * hidden >> 16);
        x = TextureRasterClipLeft;
    }
    int count = end - x;
    u += middle;
    v += middle;
    // The product keeps only 16 bits.
    int offset = (unsigned short)((v >> 16) * pitch) + (unsigned short)(u >> 16);
    const unsigned char *const texture = (const unsigned char *)TextureRasterScratch544;
    const unsigned char *const mask = (const unsigned char *)TextureRasterScratch554;
    unsigned char *to = (unsigned char *)(line + x);
    if (row_step < 0) {
        dv = -dv;
        v = ~v;
    }
    if (backwards) {
        du = -du;
        u = ~u;
    }
    // Both fractions in one number: 16 bits of u, which carry, and 15 of v, which run over into bit 15.
    // BUG(original): backwards it halves v too late, so the row starts with twice the fraction of v.
    unsigned int fractions = (unsigned int)u << 16 | (unsigned short)v >> (backwards ? 0 : 1);
    const unsigned int step = (unsigned int)du << 16 | (unsigned short)dv >> 1;
    bool first = true;
    do {
        pixel(texture + offset, mask + offset, to, backwards, first, move);
        first = false;
        to++;
        fractions += step;
        const int carry = fractions < step;
        offset += move + (backwards && !carry_ahead ? -carry : carry);
        if (fractions & 0x8000) {
            fractions &= ~0x8000u;
            offset += row_step;
        }
    } while (--count);
};
