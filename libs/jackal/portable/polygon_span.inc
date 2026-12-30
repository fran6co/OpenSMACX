if (right > PolygonClipLeft && left < PolygonClipRight && right > left) {
    if (right >= PolygonClipRight) right = PolygonClipRight;
    if (left < PolygonClipLeft) left = PolygonClipLeft;
    if (right > left) {
        int count = right - left;
        unsigned char *at = PolygonPixels + (PolygonY.coordinate * PolygonPitch + left);
        const unsigned char color = (unsigned char)PolygonColor;
        do {
            *at = color;
            at++;
        } while (--count);
    }
}
return 0;
