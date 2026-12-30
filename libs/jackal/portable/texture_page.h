// Draws a row from a texture that has 64 KB to itself, with 256 bytes in a row: the offset is one byte for the row and
// one for the column, and both wrap. The file that includes this says what to do with a pixel.
const unsigned char *const texture =
    (const unsigned char *)((size_t)TextureRasterScratch544 & ~(size_t)0xffff);
const unsigned char *const mask = (const unsigned char *)((size_t)TextureRasterScratch554 & ~(size_t)0xffff);
unsigned char column = (unsigned char)((size_t)TextureRasterScratch544 + TextureRasterUAccumulator.bytes[2]);
unsigned char row = TextureRasterVAccumulator.bytes[2];
unsigned char *to = (unsigned char *)(TextureRasterRowOffset + TextureRasterSpanRight);
unsigned short light = 0;
if (lit) {
    TextureRasterScratch498 >>= 8;
    light = (unsigned short)TextureRasterScratch498;
}
// The fractions are in the upper half, so that they carry into the whole part.
unsigned int u_fraction = (unsigned int)TextureRasterUAccumulator.dword << 16;
unsigned int v_fraction = (unsigned int)TextureRasterVAccumulator.dword << 16;
const unsigned int u_step = (unsigned int)TextureRasterScratch4E4.dword << 16;
const unsigned int v_step = (unsigned int)TextureRasterScratch4C8.dword << 16;
int left = inclusive ? count & 0xffff : count - 1;
do {
    const int offset = row << 8 | column;
    pixel(texture + offset, mask + offset, to, (unsigned char)(light >> 8));
    u_fraction += u_step;
    column += TextureRasterScratch4E4.bytes[2] + (u_fraction < u_step);
    v_fraction += v_step;
    row += TextureRasterScratch4C8.bytes[2] + (v_fraction < v_step);
    if (lit) light += TextureRasterLightPackA.low_word;
    to++;
    left--;
} while (inclusive ? left >= 0 : (short)left >= 0);
