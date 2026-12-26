#include "postproc.h"
#include "scale.h"
#include "vp6decoder.h"
#include <string.h>

// Preserve the source line when no horizontal resampling is needed.
void HorizontalLine_Copy(const unsigned char *source, unsigned int width, unsigned char *dest,
                          unsigned int destWidth)
{
    memcpy(dest, source, width);
}

// Leave the band alone when no vertical resampling is needed.
void NullScale(unsigned char *band, unsigned int pitch, unsigned int width)
{
}

#define INTERPOLATE(a, b, weightA, weightB) (((a) * (weightA) + (b) * (weightB) + 128) >> 8)

// Expand groups of four pixels to five and extend the final source pixel.
void HorizontalLine_4_5_Scale_C(const unsigned char *source, unsigned int width, unsigned char *dest,
                                unsigned int destWidth)
{
    unsigned int i;
    unsigned int a, b, c;

    for (i = 0; i < width - 4; i += 4) {
        a = source[0];
        b = source[1];
        dest[0] = a;
        dest[1] = (a * 51 + 205 * b + 128) >> 8;
        c = source[2] * 154;
        a = source[3];
        dest[2] = (b * 102 + c + 128) >> 8;
        dest[3] = (c + 102 * a + 128) >> 8;
        b = source[4];
        dest[4] = (a * 205 + 51 * b + 128) >> 8;
        source += 4;
        dest += 5;
    }
    a = source[0];
    b = source[1];
    dest[0] = a;
    dest[1] = (a * 51 + 205 * b + 128) >> 8;
    c = source[2] * 154;
    a = source[3];
    dest[2] = (b * 102 + c + 128) >> 8;
    dest[3] = (c + 102 * a + 128) >> 8;
    dest[4] = a;
}

// Resample four source rows into five, using the next band's first row at the seam.
void VerticalBand_4_5_Scale_C(unsigned char *band, unsigned int pitch, unsigned int width)
{
    unsigned int i;
    unsigned int a, b, c, d;
    for (i = 0; i < width; ++i) {
        a = band[0];
        b = band[pitch];
        band[pitch] = INTERPOLATE(a, b, 51, 205);
        c = band[2 * pitch];
        d = band[3 * pitch];
        band[2 * pitch] = INTERPOLATE(b, c, 102, 154);
        band[3 * pitch] = INTERPOLATE(c, d, 154, 102);
        a = band[5 * pitch];
        band[4 * pitch] = INTERPOLATE(d, a, 205, 51);
        ++band;
    }
}

// Extend the bottom source row to finish the final 4:5 band.
void LastVerticalBand_4_5_Scale_C(unsigned char *band, unsigned int pitch, unsigned int width)
{
    unsigned int i;
    unsigned int a, b, c, d;
    for (i = 0; i < width; ++i) {
        a = band[0];
        b = band[pitch];
        band[pitch] = INTERPOLATE(a, b, 51, 205);
        c = band[2 * pitch];
        d = band[3 * pitch];
        band[2 * pitch] = INTERPOLATE(b, c, 102, 154);
        band[3 * pitch] = INTERPOLATE(c, d, 154, 102);
        band[4 * pitch] = d;
        ++band;
    }
}

// Expand groups of three pixels to five and extend the final source pixel.
void HorizontalLine_3_5_Scale_C(const unsigned char *source, unsigned int width, unsigned char *dest,
                                unsigned int destWidth)
{
    unsigned int i, a, b, c;
    for (i = 0; i < width - 3; i += 3) {
        b = source[1];
        a = source[0];
        dest[0] = a;
        dest[1] = INTERPOLATE(a, b, 102, 154);
        c = source[2];
        dest[2] = INTERPOLATE(b, c, 205, 51);
        dest[3] = INTERPOLATE(b, c, 51, 205);
        a = source[3];
        source += 3;
        dest[4] = INTERPOLATE(c, a, 154, 102);
        dest += 5;
    }
    b = source[1];
    a = source[0];
    dest[0] = a;
    dest[1] = INTERPOLATE(a, b, 102, 154);
    c = source[2];
    dest[2] = INTERPOLATE(b, c, 205, 51);
    dest[3] = INTERPOLATE(b, c, 51, 205);
    dest[4] = c;
}

// Resample three source rows into five, using the next band's first row at the seam.
void VerticalBand_3_5_Scale_C(unsigned char *band, unsigned int pitch, unsigned int width)
{
    unsigned int i;
    unsigned int a, b, c;
    for (i = 0; i < width; ++i) {
        a = band[0];
        b = band[pitch];
        band[pitch] = INTERPOLATE(a, b, 102, 154);
        c = band[2 * pitch];
        band[2 * pitch] = INTERPOLATE(b, c, 205, 51);
        band[3 * pitch] = INTERPOLATE(b, c, 51, 205);
        a = band[5 * pitch];
        band[4 * pitch] = INTERPOLATE(c, a, 154, 102);
        ++band;
    }
}

// Extend the bottom source row to finish the final 3:5 band.
void LastVerticalBand_3_5_Scale_C(unsigned char *band, unsigned int pitch, unsigned int width)
{
    unsigned int i;
    unsigned int a, b, c;
    for (i = 0; i < width; ++i) {
        a = band[0];
        b = band[pitch];
        band[pitch] = INTERPOLATE(a, b, 102, 154);
        c = band[2 * pitch];
        band[2 * pitch] = INTERPOLATE(b, c, 205, 51);
        band[3 * pitch] = INTERPOLATE(b, c, 51, 205);
        band[4 * pitch] = c;
        ++band;
    }
}

// Insert a rounded midpoint between pixels and repeat the final pixel.
void HorizontalLine_1_2_Scale_C(const unsigned char *source, unsigned int width, unsigned char *dest,
                                unsigned int destWidth)
{
    unsigned int i, a, b;

    for (i = 0; i < width - 1; ++i) {
        a = source[0];
        b = source[1];
        dest[0] = a;
        dest[1] = (a + b + 1) >> 1;
        source += 1;
        dest += 2;
    }
    a = source[0];
    dest[0] = a;
    dest[1] = a;
}

// Insert a rounded midpoint row between the two source rows in a band.
void VerticalBand_1_2_Scale_C(unsigned char *band, unsigned int pitch, unsigned int width)
{
    unsigned int i;
    for (i = 0; i < width; ++i) {
        band[pitch] = (band[0] + band[pitch * 2] + 1U) >> 1;
        ++band;
    }
}

// Repeat the bottom source row to finish a doubled frame.
void LastVerticalBand_1_2_Scale_C(unsigned char *band, unsigned int pitch, unsigned int width)
{
    unsigned int i;
    for (i = 0; i < width; ++i) {
        band[pitch] = band[0];
        ++band;
    }
}

// Stretch one plane into the output picture, one band of rows at a time. Only the ratios that the
// line and band scalers above cover work; the caller learns of any other by a result of zero.
int AnyRatio_2D_Scale(const POSTPROC_INSTANCE *postProc, const unsigned char *source, int sourcePitch,
                      unsigned int sourceWidth, unsigned int sourceHeight, unsigned char *dest,
                      unsigned int destPitch, unsigned int destWidth, unsigned int destHeight)
{
    unsigned int i, k;
    unsigned int sourceBandHeight = 0;
    unsigned int destBandHeight = 0;
    int horizontalScale = postProc->config.horizontalScale;
    int horizontalRatio = postProc->config.horizontalRatio;
    int verticalScale = postProc->config.verticalScale;
    int verticalRatio = postProc->config.verticalRatio;
    int scalable = 1;
    LINE_SCALE scaleLine = 0;
    BAND_SCALE scaleBand = 0;
    BAND_SCALE scaleLastBand = 0;

    switch (horizontalRatio * 10 / horizontalScale) {
    case 8:
        scaleLine = HorizontalLine_4_5_Scale;
        break;
    case 6:
        scaleLine = HorizontalLine_3_5_Scale;
        break;
    case 5:
        scaleLine = HorizontalLine_1_2_Scale;
        break;
    case 10:
        scaleLine = HorizontalLine_Copy;
        break;
    default:
        scalable = 0;
        break;
    }

    switch (verticalRatio * 10 / verticalScale) {
    case 8:
        scaleBand = VerticalBand_4_5_Scale;
        scaleLastBand = LastVerticalBand_4_5_Scale;
        sourceBandHeight = 4;
        destBandHeight = 5;
        break;
    case 6:
        scaleBand = VerticalBand_3_5_Scale;
        scaleLastBand = LastVerticalBand_3_5_Scale;
        sourceBandHeight = 3;
        destBandHeight = 5;
        break;
    case 5:
        scaleBand = VerticalBand_1_2_Scale;
        scaleLastBand = LastVerticalBand_1_2_Scale;
        sourceBandHeight = 1;
        destBandHeight = 2;
        break;
    case 10:
        scaleBand = NullScale;
        scaleLastBand = NullScale;
        sourceBandHeight = 4;
        destBandHeight = 4;
        break;
    default:
        scalable = 0;
        break;
    }

    if (scalable == 0) {
        return scalable;
    }

    scaleLine(source, sourceWidth, dest, destWidth);
    for (k = 0; k < (destHeight + destBandHeight - 1) / destBandHeight - 1; k++) {
        for (i = 1; i < sourceBandHeight; i++) {
            scaleLine(source + i * sourcePitch, sourceWidth, dest + i * destPitch, destWidth);
        }
        // The rows are blended with the first row of the next band, so that row has to be ready.
        scaleLine(source + sourceBandHeight * sourcePitch, sourceWidth, dest + destBandHeight * destPitch, destWidth);
        scaleBand(dest, destPitch, destWidth);

        source += sourceBandHeight * sourcePitch;
        dest += destBandHeight * destPitch;
    }

    for (i = 1; i < sourceBandHeight; i++) {
        scaleLine(source + i * sourcePitch, sourceWidth, dest + i * destPitch, destWidth);
    }
    scaleLastBand(dest, destPitch, destWidth);
    return scalable;
}

// Scale all three planes into the output picture and black out the luma left over at its edges.
int AnyRatioFrameScale(POSTPROC_INSTANCE *postProc, const unsigned char *source,
                       const VP6_YUV_BUFFER *picture, unsigned int yOffset, int uvOffset)
{
    int i;
    int scaled;
    int paddedWidth, paddedHeight;
    int horizontalScale = postProc->config.horizontalScale;
    int horizontalRatio = postProc->config.horizontalRatio;
    int verticalScale = postProc->config.verticalScale;
    int verticalRatio = postProc->config.verticalRatio;
    int sourceWidth = (postProc->config.scaledWidth * horizontalRatio + horizontalScale - 1) / horizontalScale;
    int sourceHeight = (postProc->config.scaledHeight * verticalRatio + verticalScale - 1) / verticalScale;
    int destWidth = postProc->config.scaledWidth;
    int destHeight = postProc->config.scaledHeight;

    // The scalers finish whole groups of pixels, so they write past the visible size.
    if (horizontalRatio == 3) {
        paddedWidth = (sourceWidth + 2) / 3 * 3 * horizontalScale / horizontalRatio;
    } else {
        paddedWidth = (sourceWidth + 7) / 8 * 8 * horizontalScale / horizontalRatio;
    }
    if (verticalRatio == 3) {
        paddedHeight = (sourceHeight + 2) / 3 * 3 * verticalScale / verticalRatio;
    } else {
        paddedHeight = (sourceHeight + 7) / 8 * 8 * verticalScale / verticalRatio;
    }

    scaled = AnyRatio_2D_Scale(postProc, source + postProc->yOffset,
                               postProc->config.width + 2 * postProc->verticalBorder,
                               sourceWidth, sourceHeight, picture->yBuffer + yOffset,
                               picture->yStride, destWidth, destHeight);

    for (i = 0; i < paddedHeight; ++i) {
        memset(picture->yBuffer + yOffset + i * picture->yStride + destWidth, 0, paddedWidth - destWidth);
    }
    for (i = destHeight; i < paddedHeight; ++i) {
        memset(picture->yBuffer + yOffset + i * picture->yStride, 0, paddedWidth);
    }

    if (scaled == 0) {
        return 0;
    }

    sourceWidth = (sourceWidth + 1) >> 1;
    sourceHeight = (sourceHeight + 1) >> 1;
    destWidth = (destWidth + 1) >> 1;
    destHeight = (destHeight + 1) >> 1;
    AnyRatio_2D_Scale(postProc, source + postProc->uOffset,
                      postProc->config.width / 2 + postProc->verticalBorder,
                      sourceWidth, sourceHeight, picture->uBuffer + uvOffset,
                      picture->uvStride, destWidth, destHeight);
    AnyRatio_2D_Scale(postProc, source + postProc->vOffset,
                      postProc->config.width / 2 + postProc->verticalBorder,
                      sourceWidth, sourceHeight, picture->vBuffer + uvOffset,
                      picture->uvStride, destWidth, destHeight);
    return scaled;
}

// Copy the visible planes without resampling, centered on the output picture.
void CenterImage(const POSTPROC_INSTANCE *postProc, const unsigned char *source,
                 const VP6_YUV_BUFFER *picture)
{
    int top = (picture->yHeight - postProc->config.height) / 2;
    int left = (picture->yWidth - postProc->config.width) / 2;
    const unsigned char *row = source + postProc->yOffset;
    unsigned char *dest = picture->yBuffer + top * picture->yWidth + left;
    unsigned int i;

    for (i = 0; i < postProc->config.height; ++i) {
        memcpy(dest, row, postProc->config.width);
        dest += picture->yWidth;
        row += postProc->yPitch;
    }
    row = source + postProc->uOffset;
    dest = picture->uBuffer + (top / 2) * picture->uvWidth + left / 2;
    for (i = 0; i < postProc->config.height / 2; ++i) {
        memcpy(dest, row, postProc->config.width / 2);
        dest += picture->uvWidth;
        row += postProc->uvPitch;
    }
    row = source + postProc->vOffset;
    dest = picture->vBuffer + (top / 2) * picture->uvWidth + left / 2;
    for (i = 0; i < postProc->config.height / 2; ++i) {
        memcpy(dest, row, postProc->config.width / 2);
        dest += picture->uvWidth;
        row += postProc->uvPitch;
    }
}

// Place the padded picture according to the decoder's scaling mode.
void ScaleOrCenter(POSTPROC_INSTANCE *postProc, unsigned char *source,
                   const VP6_YUV_BUFFER *picture)
{
    if (postProc->level != 0) {
        UpdateUMVBorder(postProc, source);
    }
    switch (postProc->config.scaleMode) {
    case 0:
    case 1: {
        unsigned int top = (picture->yHeight - postProc->config.scaledHeight) / 2;
        unsigned int left = (picture->yWidth - postProc->config.scaledWidth) / 2;
        AnyRatioFrameScale(postProc, source, picture, top * picture->yWidth + left,
                           ((int)top >> 1) * picture->uvWidth + ((int)left >> 1));
        break;
    }
    case 2:
        CenterImage(postProc, source, picture);
        break;
    }
}
