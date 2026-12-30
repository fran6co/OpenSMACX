// BUG(original): draws one pixel more than the row has.
{
    const bool lit = false;
    const bool inclusive = true;
    const auto pixel = [&](const unsigned char *texel, const unsigned char *, unsigned char *to, unsigned char) {
        *to = *texel;
    };
    #include "texture_clip.h"
    if (visible) {
        #include "texture_page.h"
    }
}
