#include "loopfilter.h"
#include <string.h>

// The limits of the stream's version.
const int *LoopFilterLimitValuesV2;

// Limits that nothing reads: those for version 4, but with 0 at the highest quantizer levels.
int LoopFilterLimitValuesUnread[64] = {
    30, 25, 20, 20, 15, 15, 14, 14, 13, 13, 12, 12, 11, 11, 10, 10,
    9, 9, 8, 8, 7, 7, 7, 7, 6, 6, 6, 6, 5, 5, 5, 5,
    4, 4, 4, 4, 3, 3, 3, 3, 2, 2, 2, 2, 2, 2, 2, 2,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
};

// The limits for streams up to version 4.
int LoopFilterLimitValuesVp4[64] = {
    30, 25, 20, 20, 15, 15, 14, 14, 13, 13, 12, 12, 11, 11, 10, 10,
    9, 9, 8, 8, 7, 7, 7, 7, 6, 6, 6, 6, 5, 5, 5, 5,
    4, 4, 4, 4, 3, 3, 3, 3, 2, 2, 2, 2, 2, 2, 2, 2,
    2, 2, 2, 2, 2, 2, 2, 2, 1, 1, 1, 1, 1, 1, 1, 1,
};

// The limits for version 5.
int LoopFilterLimitValuesVp5[64] = {
    14, 14, 13, 13, 12, 12, 10, 10, 10, 10, 8, 8, 8, 8, 8, 8,
    8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8,
    8, 8, 8, 8, 7, 7, 7, 7, 7, 7, 6, 6, 6, 6, 6, 6,
    5, 5, 5, 5, 4, 4, 4, 4, 4, 4, 4, 3, 3, 3, 3, 2,
};

// The limits for version 6 and later.
int LoopFilterLimitValuesVp6[64] = {
    14, 14, 13, 13, 12, 12, 10, 10, 10, 10, 8, 8, 8, 8, 8, 8,
    8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8,
    8, 8, 8, 8, 7, 7, 7, 7, 7, 7, 6, 6, 6, 6, 6, 6,
    5, 5, 5, 5, 4, 4, 4, 4, 4, 4, 4, 3, 3, 3, 3, 2,
};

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
    const unsigned char *clamp = LimitVal_VP31 + 256;
    int i;
    int delta;

    for (i = 0; i < 8; ++i) {
        delta = pixels[0] - pixels[1] * 3 + pixels[2] * 3 - pixels[3];
        delta = bounds[(delta + 4) >> 3];
        pixels[1] = clamp[pixels[1] + delta];
        pixels[2] = clamp[pixels[2] - delta];
        pixels += pitch;
    }
}

// Smooth the two inner samples on each of the eight columns across a block edge.
void FilterVert_Generic(POSTPROC_INSTANCE *postProc, unsigned char *pixels, int pitch, const int *bounds)
{
    const unsigned char *clamp = LimitVal_VP31 + 256;
    int i;
    int delta;

    for (i = 0; i < 8; ++i) {
        delta = pixels[-(2 * pitch)] - pixels[-pitch] * 3 + pixels[0] * 3 - pixels[pitch];
        delta = bounds[(delta + 4) >> 3];
        pixels[-pitch] = clamp[pixels[-pitch] + delta];
        pixels[0] = clamp[pixels[0] - delta];
        ++pixels;
    }
}

// Let small corrections through, fold larger ones back toward zero, and drop any past twice the limit.
static inline int BoundCorrection(int limit, int delta)
{
    int sign = delta >> 31;
    int foldSign;
    int size;

    size = delta ^ sign;
    size -= sign;
    size = size < 2 * limit ? size : 0;

    size -= limit;
    foldSign = size >> 31;
    size ^= foldSign;
    size -= foldSign;
    size = limit - size;

    size += sign;
    return size ^ sign;
}

// Apply the quantizer's edge limit while smoothing an eight-row block.
void FilteringHoriz_8_C(int qIndex, unsigned char *pixels, int pitch)
{
    const unsigned char *clamp = LimitVal_VP31 + 256;
    int i;
    int limit = LoopFilterLimitValuesV2[qIndex];
    int delta;

    for (i = 0; i < 8; ++i) {
        delta = (pixels[-2] - pixels[-1] * 3 + pixels[0] * 3 - pixels[1] + 4) >> 3;
        delta = BoundCorrection(limit, delta);
        pixels[-1] = clamp[pixels[-1] + delta];
        pixels[0] = clamp[pixels[0] - delta];
        pixels += pitch;
    }
}

// Apply the quantizer's edge limit while smoothing an eight-column block.
void FilteringVert_8_C(int qIndex, unsigned char *pixels, int pitch)
{
    const unsigned char *clamp = LimitVal_VP31 + 256;
    int i;
    int limit = LoopFilterLimitValuesV2[qIndex];
    int delta;

    for (i = 0; i < 8; ++i) {
        delta = (pixels[-(2 * pitch)] - pixels[-pitch] * 3 + pixels[0] * 3 - pixels[pitch] + 4) >> 3;
        delta = BoundCorrection(limit, delta);
        pixels[-pitch] = clamp[pixels[-pitch] + delta];
        pixels[0] = clamp[pixels[0] - delta];
        ++pixels;
    }
}

// Extend the same correction across the twelve rows used by motion prediction.
void FilteringHoriz_12_C(int qIndex, unsigned char *pixels, int pitch)
{
    const unsigned char *clamp = LimitVal_VP31 + 256;
    int i;
    int limit = LoopFilterLimitValuesV2[qIndex];
    int delta;

    for (i = 0; i < 12; ++i) {
        delta = (pixels[-2] - pixels[-1] * 3 + pixels[0] * 3 - pixels[1] + 4) >> 3;
        delta = BoundCorrection(limit, delta);
        pixels[-1] = clamp[pixels[-1] + delta];
        pixels[0] = clamp[pixels[0] - delta];
        pixels += pitch;
    }
}

// Extend the same correction across the twelve columns used by motion prediction.
void FilteringVert_12_C(int qIndex, unsigned char *pixels, int pitch)
{
    const unsigned char *clamp = LimitVal_VP31 + 256;
    int i;
    int limit = LoopFilterLimitValuesV2[qIndex];
    int delta;

    for (i = 0; i < 12; ++i) {
        delta = (pixels[-(2 * pitch)] - pixels[-pitch] * 3 + pixels[0] * 3 - pixels[pitch] + 4) >> 3;
        delta = BoundCorrection(limit, delta);
        pixels[-pitch] = clamp[pixels[-pitch] + delta];
        pixels[0] = clamp[pixels[0] - delta];
        ++pixels;
    }
}
