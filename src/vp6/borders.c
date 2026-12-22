#include "postproc.h"
#include "vp6decoder.h"
#include <string.h>

// Repeat the edge pixels of one frame out into its border, so that motion vectors can point outside it.
void UpdateUMVBorder(const POSTPROC_INSTANCE *postProc, unsigned char *frame)
{
    unsigned int border = postProc->verticalBorder;
    int pitch = postProc->yPitch;
    int height = 8 * postProc->verticalFragments;
    int row;
    unsigned char *source1, *source2;
    unsigned char *dest1, *dest2;

    source1 = frame + postProc->yOffset;
    source2 = source1 + 8 * postProc->horizontalFragments - 1;
    dest1 = source1 - border;
    dest2 = source2 + 1;
    for (row = 0; row < height; ++row) {
        memset(dest1, source1[0], border);
        memset(dest2, source2[0], border);
        source1 += pitch;
        source2 += pitch;
        dest1 += pitch;
        dest2 += pitch;
    }
    source1 = frame + border * pitch;
    source2 = source1 + postProc->verticalFragments * 8 * pitch - pitch;
    dest1 = frame;
    dest2 = source2 + pitch;
    for (row = 0; row < (int)border; ++row) {
        memcpy(dest1, source1, pitch);
        memcpy(dest2, source2, pitch);
        dest1 += pitch;
        dest2 += pitch;
    }

    pitch = postProc->uvPitch;
    height = 4 * postProc->verticalFragments;

    source1 = frame + postProc->uOffset;
    source2 = source1 + 4 * postProc->horizontalFragments - 1;
    dest1 = source1 - border / 2;
    dest2 = source2 + 1;
    for (row = 0; row < height; ++row) {
        memset(dest1, source1[0], border / 2);
        memset(dest2, source2[0], border / 2);
        source1 += pitch;
        source2 += pitch;
        dest1 += pitch;
        dest2 += pitch;
    }
    source1 = frame + postProc->uOffset - border / 2;
    source2 = source1 + postProc->verticalFragments * 4 * pitch - pitch;
    dest1 = source1 - border / 2 * pitch;
    dest2 = source2 + pitch;
    for (row = 0; row < (int)(border / 2); ++row) {
        memcpy(dest1, source1, pitch);
        memcpy(dest2, source2, pitch);
        dest1 += pitch;
        dest2 += pitch;
    }

    source1 = frame + postProc->vOffset;
    source2 = source1 + 4 * postProc->horizontalFragments - 1;
    dest1 = source1 - border / 2;
    dest2 = source2 + 1;
    for (row = 0; row < height; ++row) {
        memset(dest1, source1[0], border / 2);
        memset(dest2, source2[0], border / 2);
        source1 += pitch;
        source2 += pitch;
        dest1 += pitch;
        dest2 += pitch;
    }
    source1 = frame + postProc->vOffset - border / 2;
    source2 = source1 + postProc->verticalFragments * 4 * pitch - pitch;
    dest1 = source1 - border / 2 * pitch;
    dest2 = source2 + pitch;
    for (row = 0; row < (int)(border / 2); ++row) {
        memcpy(dest1, source1, pitch);
        memcpy(dest2, source2, pitch);
        dest1 += pitch;
        dest2 += pitch;
    }
}

// Copy the visible YUV planes into bordered playback storage for later prediction.
void CopyFrame(const POSTPROC_INSTANCE *postProc, const VP6_YUV_BUFFER *picture, unsigned char *frame)
{
    unsigned char *dest = frame + postProc->yOffset;
    const unsigned char *source = picture->yBuffer;
    int row;
    for (row = 0; row < picture->yHeight; ++row) {
        memcpy(dest, source, picture->yWidth);
        source += picture->yStride;
        dest += postProc->yPitch;
    }

    dest = frame + postProc->uOffset;
    source = picture->uBuffer;
    for (row = 0; row < picture->uvHeight; ++row) {
        memcpy(dest, source, picture->uvWidth);
        source += picture->uvStride;
        dest += postProc->uvPitch;
    }

    dest = frame + postProc->vOffset;
    source = picture->vBuffer;
    for (row = 0; row < picture->uvHeight; ++row) {
        memcpy(dest, source, picture->uvWidth);
        source += picture->uvStride;
        dest += postProc->uvPitch;
    }
    UpdateUMVBorder(postProc, frame);
}
