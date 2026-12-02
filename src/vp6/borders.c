#include "postproc.h"
#include "vp6decoder.h"
#include <string.h>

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
