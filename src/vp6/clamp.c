#include "postproc.h"

// Apply black and white margins to the visible luma plane.
void ClampLevels_C(const POSTPROC_INSTANCE *postProc, int black, int white,
                   unsigned char *dest, const unsigned char *source)
{
    unsigned char level[256];
    int row, column, i;
    int width = postProc->horizontalFragments * 8;
    int height = postProc->verticalFragments * 8;
    unsigned int pitch = postProc->yPitch;
    unsigned int offset = postProc->yOffset;

    dest += offset;
    source += offset;

    for (i = 0; i < 256; ++i) {
        level[i] = i;
        if (i < black)
            level[i] = black;
        if (i > 255 - white)
            level[i] = 255 - white;
    }

    for (row = 0; row < height; ++row) {
        for (column = 0; column < width; ++column)
            dest[column] = level[source[column]];
        dest += pitch;
        source += pitch;
    }
}
