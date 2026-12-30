if (right > PolygonClipLeft && left < PolygonClipRight && right > left) {
    if (right >= PolygonClipRight) right = PolygonClipRight;
    if (left < PolygonClipLeft) left = PolygonClipLeft;
    if (right > left) {
        int count = right - left;
        unsigned char *at = PolygonPixels + (PolygonY.coordinate * PolygonPitch + left);
        const unsigned char *const remap = PolygonRemap;
        do {
            *at = remap[*at];
            at++;
        } while (--count);
    }
}
return 0;
