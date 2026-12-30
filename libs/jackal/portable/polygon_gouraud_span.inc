{
    int right = PolygonSpanRight;
    int left = PolygonSpanLeft;
    if (right > PolygonClipLeft && left < PolygonClipRight && right > left) {
        if (right >= PolygonClipRight) right = PolygonClipRight;
        if (left < PolygonClipLeft) {
            const int skipped = PolygonClipLeft - left;
            PolygonLight += (int)((__int64)PolygonLightStep * skipped >> 8);
            left = PolygonClipLeft;
            PolygonSpanLeft = left;
        }
        int count = right - left;
        unsigned char *at = (unsigned char *)PolygonY.coordinate + PolygonSpanLeft;
        unsigned short light = (unsigned short)((unsigned int)PolygonLight >> 8);
        const unsigned short step = PolygonLightStep;
        // It draws the column `right` too.
        do {
            *at = (unsigned char)(light >> 8);
            light += step;
            at++;
        } while (--count >= 0);
    }
}
