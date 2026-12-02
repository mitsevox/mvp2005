#include "loopfilter.h"
#include <stdlib.h>
#include <string.h>

// Center a signed lookup table that keeps weak edges and suppresses large jumps.
int *SetupBoundingValueArray_Generic(POSTPROC_INSTANCE *postProc, int limit)
{
    int *table = postProc->boundingValues;
    int *bounds = table + 256;
    int i;

    memset(table, 0, 512 * sizeof(*table));
    for (i = 0; i < limit; ++i) {
        bounds[-(limit + i)] = -limit + i;
        bounds[-i] = -i;
        bounds[i] = i;
        bounds[limit + i] = limit - i;
    }
    return bounds;
}

// Smooth the two inner samples on each of the eight rows across a block edge.
void FilterHoriz_Generic(POSTPROC_INSTANCE *postProc, unsigned char *pixels, int pitch, const int *bounds)
{
    int i;
    for (i = 0; i < 8; ++i) {
        int left = pixels[1];
        int right = pixels[2];
        int delta = (pixels[0] - 3 * left + 3 * right - pixels[3] + 4) >> 3;
        delta = bounds[delta];
        pixels[1] = (LimitVal_VP31 + 256)[left + delta];
        pixels[2] = (LimitVal_VP31 + 256)[right - delta];
        pixels += pitch;
    }
}

// Smooth the two inner samples on each of the eight columns across a block edge.
void FilterVert_Generic(POSTPROC_INSTANCE *postProc, unsigned char *pixels, int pitch, const int *bounds)
{
    int i;
    unsigned char *top = pixels - 2 * pitch;
    unsigned char *above = pixels - pitch;
    for (i = 0; i < 8; ++i) {
        int upper = *above;
        int lower = *pixels;
        int delta = (*top++ - 3 * upper + 3 * lower - pixels[pitch] + 4) >> 3;
        delta = bounds[delta];
        *above++ = (LimitVal_VP31 + 256)[upper + delta];
        *pixels = (LimitVal_VP31 + 256)[*pixels - delta];
        ++pixels;
    }
}

// Restore the edge's direction after folding its magnitude around the limit.
#define BOUND_DELTA(value, limit, magnitude) \
    (((limit) - abs((magnitude) - (limit)) + ((value) >> 31)) ^ ((value) >> 31))

// Apply the quantizer's edge limit while smoothing an eight-row block.
void FilteringHoriz_8_C(int qIndex, unsigned char *pixels, int pitch)
{
    int i;
    int limit = LoopFilterLimitValuesV2[qIndex];
    for (i = 0; i < 8; ++i) {
        int left = pixels[-1];
        int right = pixels[0];
        int difference = pixels[-2] - 3 * left + 3 * right - pixels[1] + 4;
        int magnitude = abs(difference >> 3);
        int delta = BOUND_DELTA(difference, limit, magnitude < 2 * limit ? magnitude : 0);
        pixels[-1] = (LimitVal_VP31 + 256)[left + delta];
        pixels[0] = (LimitVal_VP31 + 256)[right - delta];
        pixels += pitch;
    }
}

// Apply the quantizer's edge limit while smoothing an eight-column block.
void FilteringVert_8_C(int qIndex, unsigned char *pixels, int pitch)
{
    int i;
    unsigned char *top = pixels - 2 * pitch;
    unsigned char *above = pixels - pitch;
    int limit = LoopFilterLimitValuesV2[qIndex];
    for (i = 0; i < 8; ++i) {
        int upper = *above;
        int lower = *pixels;
        int difference = *top++ - 3 * upper + 3 * lower - pixels[pitch] + 4;
        int magnitude = abs(difference >> 3);
        int delta = BOUND_DELTA(difference, limit, magnitude < 2 * limit ? magnitude : 0);
        *above++ = (LimitVal_VP31 + 256)[upper + delta];
        *pixels = (LimitVal_VP31 + 256)[*pixels - delta];
        ++pixels;
    }
}

// Extend the same correction across the twelve rows used by motion prediction.
void FilteringHoriz_12_C(int qIndex, unsigned char *pixels, int pitch)
{
    int i;
    int limit = LoopFilterLimitValuesV2[qIndex];
    for (i = 0; i < 12; ++i) {
        int left = pixels[-1];
        int right = pixels[0];
        int difference = pixels[-2] - 3 * left + 3 * right - pixels[1] + 4;
        int magnitude = abs(difference >> 3);
        int delta = BOUND_DELTA(difference, limit, magnitude < 2 * limit ? magnitude : 0);
        pixels[-1] = (LimitVal_VP31 + 256)[left + delta];
        pixels[0] = (LimitVal_VP31 + 256)[right - delta];
        pixels += pitch;
    }
}

// Extend the same correction across the twelve columns used by motion prediction.
void FilteringVert_12_C(int qIndex, unsigned char *pixels, int pitch)
{
    int i;
    unsigned char *top = pixels - 2 * pitch;
    unsigned char *above = pixels - pitch;
    int limit = LoopFilterLimitValuesV2[qIndex];
    for (i = 0; i < 12; ++i) {
        int upper = *above;
        int lower = *pixels;
        int difference = *top++ - 3 * upper + 3 * lower - pixels[pitch] + 4;
        int magnitude = abs(difference >> 3);
        int delta = BOUND_DELTA(difference, limit, magnitude < 2 * limit ? magnitude : 0);
        *above++ = (LimitVal_VP31 + 256)[upper + delta];
        *pixels = (LimitVal_VP31 + 256)[*pixels - delta];
        ++pixels;
    }
}
