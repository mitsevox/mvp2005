#include "loopfilter.h"
#include "simpledeblocker.h"
#include <string.h>

// Smooth a seam between columns while preserving surrounding detail at a sharp edge.
void FilterHoriz_Simple_C(POSTPROC_INSTANCE *postProc, unsigned char *pixels, int pitch,
                          const int *bounds)
{
    const unsigned char *clamp = LimitVal_VP31 + 256;
    int row;
    int delta;
    int sharp;

    for (row = 0; row < 8; ++row) {
        delta = 3 * (pixels[2] - pixels[1]);
        sharp = abs(pixels[0] - pixels[1]) > 1 || abs(pixels[2] - pixels[3]) > 1;
        if (sharp) {
            delta += pixels[0] - pixels[3];
        }
        delta = bounds[(delta + 4) >> 3];
        pixels[1] = clamp[pixels[1] + delta];
        pixels[2] = clamp[pixels[2] - delta];
        if (!sharp) {
            delta >>= 1;
            pixels[0] = clamp[pixels[0] + delta];
            pixels[3] = clamp[pixels[3] - delta];
        }
        pixels += pitch;
    }
}

// Smooth a seam between rows; flat neighbors receive a smaller correction too.
void FilterVert_Simple_C(POSTPROC_INSTANCE *postProc, unsigned char *pixels, int pitch,
                         const int *bounds)
{
    const unsigned char *clamp = LimitVal_VP31 + 256;
    int column;
    int delta;
    int sharp;

    for (column = 0; column < 8; ++column) {
        delta = 3 * (pixels[0] - pixels[-pitch]);
        sharp = abs(pixels[-(2 * pitch)] - pixels[-pitch]) > 1 || abs(pixels[0] - pixels[pitch]) > 1;
        if (sharp) {
            delta += pixels[-(2 * pitch)] - pixels[pitch];
        }
        delta = bounds[(delta + 4) >> 3];
        pixels[-pitch] = clamp[pixels[-pitch] + delta];
        pixels[0] = clamp[pixels[0] - delta];
        if (!sharp) {
            delta >>= 1;
            pixels[-2 * pitch] = clamp[pixels[-2 * pitch] + delta];
            pixels[pitch] = clamp[pixels[pitch] - delta];
        }
        ++pixels;
    }
}

// How far the filter may move a pixel, by quality index.
const int lbl_80608390[64] = {
    30, 25, 20, 20, 15, 15, 14, 14, 13, 13, 12, 12, 11, 11, 10, 10,
     9,  9,  8,  8,  7,  7,  7,  7,  6,  6,  6,  6,  5,  5,  5,  5,
     4,  4,  4,  4,  3,  3,  3,  3,  2,  2,  2,  2,  2,  2,  2,  2,
     0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0
};

// Copy the visible planes while filtering the block boundaries within each plane.
void SimpleDeblockFrame(POSTPROC_INSTANCE *postProc, const unsigned char *source,
                        unsigned char *dest)
{
    int planeOffset = 0;
    int pitch = 0;
    int fragmentsAcross = postProc->horizontalFragments;
    int fragmentsDown = postProc->verticalFragments;
    int qIndex = postProc->frameQIndex;
    int limit;
    const int *bounds;
    int plane;
    int row, column;
    int rowBytes;

    if (postProc->version > 1) {
        limit = DeblockLimitValuesV2[qIndex];
    } else {
        limit = lbl_80608390[qIndex];
    }
    bounds = SetupDeblockValueArray(postProc, limit);

    for (plane = 0; plane < 3; ++plane) {
        switch (plane) {
        case 0:
            fragmentsAcross = postProc->horizontalFragments;
            fragmentsDown = postProc->verticalFragments;
            pitch = postProc->yPitch;
            planeOffset = postProc->yOffset;
            break;
        case 1:
            fragmentsAcross = postProc->horizontalFragments / 2;
            fragmentsDown = postProc->verticalFragments / 2;
            pitch = postProc->uvPitch;
            planeOffset = postProc->uOffset;
            break;
        case 2:
            fragmentsAcross = postProc->horizontalFragments / 2;
            fragmentsDown = postProc->verticalFragments / 2;
            pitch = postProc->uvPitch;
            planeOffset = postProc->vOffset;
            break;
        }
        rowBytes = 8 * pitch;

        // The top row has no block above it, so only its columns are filtered.
        memcpy(dest + planeOffset, source + planeOffset, 8 * pitch);
        for (column = 1; column < fragmentsAcross; ++column) {
            FilterHoriz_Simple(postProc, &dest[planeOffset + 8 * column - 2], pitch, bounds);
        }
        planeOffset += rowBytes;

        for (row = 1; row < fragmentsDown; ++row) {
            memcpy(dest + planeOffset, source + planeOffset, 8 * pitch);
            FilterVert_Simple(postProc, dest + planeOffset, pitch, bounds);
            for (column = 1; column < fragmentsAcross; ++column) {
                FilterHoriz_Simple(postProc, &dest[planeOffset + 8 * column - 2], pitch, bounds);
                FilterVert_Simple(postProc, dest + planeOffset + 8 * column, pitch, bounds);
            }
            planeOffset += rowBytes;
        }
    }
}
