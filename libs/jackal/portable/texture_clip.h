// Cuts the part of a row that is outside the clip rectangle. The file that includes this says whether the row has
// light. Despite its name, SpanRight is where the row starts and SpanLeft is where it ends.
int count = 0;
const bool visible = TextureRasterSpanLeft > TextureRasterClipLeft && TextureRasterSpanRight < TextureRasterClipRight
    && TextureRasterSpanLeft > TextureRasterSpanRight;
if (visible) {
    const int end = TextureRasterSpanLeft < TextureRasterClipRight ? TextureRasterSpanLeft : TextureRasterClipRight;
    if (TextureRasterSpanRight < TextureRasterClipLeft) {
        const __int64 hidden = (TextureRasterClipLeft - TextureRasterSpanRight) << 16;
        TextureRasterUAccumulator.dword += (int)(TextureRasterScratch4E4.dword * hidden >> 16);
        TextureRasterVAccumulator.dword += (int)(TextureRasterScratch4C8.dword * hidden >> 16);
        if (lit) TextureRasterScratch498 += (int)(TextureRasterLightPackA.low_word * hidden >> 8);
        TextureRasterSpanRight = TextureRasterClipLeft;
    }
    count = end - TextureRasterSpanRight;
}
