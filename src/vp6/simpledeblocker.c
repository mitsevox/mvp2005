#include "loopfilter.h"
#include "simpledeblocker.h"
#include <stdlib.h>
#include <string.h>

// Smooth a seam between columns while preserving surrounding detail at a sharp edge.
void FilterHoriz_Simple_C(POSTPROC_INSTANCE *postProc, unsigned char *pixels, int pitch,
                          const int *bounds)
{
    const unsigned char *clamp = LimitVal_VP31 + 256;
    int row;

    for (row = 0; row < 8; ++row) {
        unsigned char left = pixels[1];
        int right = pixels[2];
        int outerLeft = pixels[0];
        int delta = 3 * (right - left);
        int sharp = abs(outerLeft - left) > 1 || abs(right - pixels[3]) > 1;

        if (sharp) {
            delta += outerLeft - pixels[3];
        }
        delta = bounds[(delta + 4) >> 3];
        pixels[1] = clamp[left + delta];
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
    unsigned char *above = pixels - pitch;
    unsigned char *outerAbove = pixels - 2 * pitch;
    int column;

    for (column = 0; column < 8; ++column) {
        int upper = *above;
        int lower = *pixels;
        int delta = 3 * (lower - upper);
        int sharp = abs(*outerAbove - upper) > 1 || abs(lower - pixels[pitch]) > 1;

        if (sharp) {
            delta += *outerAbove - pixels[pitch];
        }
        delta = bounds[(delta + 4) >> 3];
        *above = clamp[*above + delta];
        ++above;
        *pixels = clamp[*pixels - delta];
        if (!sharp) {
            delta >>= 1;
            pixels[-2 * pitch] = clamp[pixels[-2 * pitch] + delta];
            pixels[pitch] = clamp[pixels[pitch] - delta];
        }
        ++outerAbove;
        ++pixels;
    }
}

extern const int lbl_80608390[64];

// Copy the visible planes while filtering the block boundaries within each plane.
void SimpleDeblockFrame(POSTPROC_INSTANCE *postProc, const unsigned char *source,
                        unsigned char *dest)
{
    int fragmentsAcross = postProc->horizontalFragments;
    int fragmentsDown = postProc->verticalFragments;
    int planeOffset = 0;
    int pitch = 0;
    int level = postProc->frameQIndex;
    const int *bounds;
    int plane;

    if (postProc->version > 1) {
        level = lbl_806EF454[level];
    } else {
        level = lbl_80608390[level];
    }
    bounds = lbl_806EF3F4(postProc, level);
    for (plane = 0; plane < 3; ++plane) {
        int row, column, rowBytes;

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
        rowBytes = pitch * 8;
        memcpy(dest + planeOffset, source + planeOffset, rowBytes);
        for (column = 1; column < fragmentsAcross; ++column) {
            lbl_806EF3D4(postProc, dest + planeOffset + column * 8 - 2, pitch, bounds);
        }
        planeOffset += rowBytes;
        for (row = 1; row < fragmentsDown; ++row) {
            memcpy(dest + planeOffset, source + planeOffset, rowBytes);
            lbl_806EF3D8(postProc, dest + planeOffset, pitch, bounds);
            for (column = 1; column < fragmentsAcross; ++column) {
                lbl_806EF3D4(postProc, dest + planeOffset + column * 8 - 2, pitch, bounds);
                lbl_806EF3D8(postProc, dest + planeOffset + column * 8, pitch, bounds);
            }
            planeOffset += rowBytes;
        }
    }
}
