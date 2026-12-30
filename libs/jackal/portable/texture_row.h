// Draws a row from a texture with rows of any length. The file that includes this says what to do with a pixel.
const unsigned char *const texture = (const unsigned char *)TextureRasterScratch544;
const unsigned char *const mask = (const unsigned char *)TextureRasterScratch554;
int offset = TextureRasterVAccumulator.words.high_word * TextureRasterTextureWidth
    + TextureRasterUAccumulator.words.high_word;
unsigned char *to = (unsigned char *)(TextureRasterSpanRight + TextureRasterRowOffset);
unsigned short light = 0;
if (lit) {
    TextureRasterScratch498 >>= 8;
    light = (unsigned short)TextureRasterScratch498;
}
const int step = (TextureRasterScratch4C8.dword >> 16) * TextureRasterTextureWidth
    + (TextureRasterScratch4E4.dword >> 16);
const int step_and_row = step + TextureRasterTextureWidth;
unsigned short u_fraction = TextureRasterUAccumulator.words.low_word;
unsigned short v_fraction = TextureRasterVAccumulator.words.low_word;
const unsigned short u_step = TextureRasterScratch4E4.words.low_word;
const unsigned short v_step = TextureRasterScratch4C8.words.low_word;
short left = (short)(count - 1);
do {
    pixel(texture + offset, mask + offset, to, (unsigned char)(light >> 8));
    v_fraction += v_step;
    u_fraction += u_step;
    offset += (v_fraction < v_step ? step_and_row : step) + (u_fraction < u_step);
    if (lit) light += TextureRasterLightPackA.low_word;
    to++;
    left--;
} while (left >= 0);
