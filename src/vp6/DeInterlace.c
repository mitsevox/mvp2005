#include <string.h>

// Blend neighboring field lines while keeping the picture's boundary rows.
void CFastDeInterlace(const unsigned char *source, unsigned char *dest, int width, int height, int pitch)
{
    int x, y;
    memcpy(dest, source, width);
    for (y = 1; y < height - 1; ++y) {
        const unsigned char *above = source;
        const unsigned char *below;
        source += pitch;
        below = source + pitch;
        dest += pitch;
        for (x = 0; x < width; ++x) {
            dest[x] = (above[x] + (source[x] << 1) + below[x] + 2U) >> 2;
        }
    }
    memcpy(dest + pitch, source + pitch, width);
}
