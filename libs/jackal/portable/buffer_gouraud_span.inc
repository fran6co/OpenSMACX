{
    int right = GouraudEndX;
    int left = BufferGouraudXStart;
    if (right > BufferGouraudClipLeft && left < BufferGouraudClipRight && right > left) {
        if (right >= BufferGouraudClipRight) right = BufferGouraudClipRight;
        if (left < BufferGouraudClipLeft) {
            const int skipped = BufferGouraudClipLeft - left;
            BufferGouraudIntensity += (int)((__int64)BufferGouraudDelta * skipped >> 8);
            left = BufferGouraudClipLeft;
            BufferGouraudXStart = left;
        }
        int count = right - left;
        unsigned char *at = (unsigned char *)GouraudLineY.coordinate + BufferGouraudXStart;
        unsigned short light = (unsigned short)((unsigned int)BufferGouraudIntensity >> 8);
        const unsigned short step = BufferGouraudDelta;
        // It draws the column `right` too.
        do {
            *at = (unsigned char)(light >> 8);
            light += step;
            at++;
        } while (--count >= 0);
    }
}
