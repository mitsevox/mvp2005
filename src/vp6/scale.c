#include "postproc.h"
#include "vp6decoder.h"
#include <string.h>

// Preserve the source line when no horizontal resampling is needed.
void HorizontalLine_Copy(const unsigned char *source, unsigned int width, unsigned char *dest)
{
    memcpy(dest, source, width);
}

// Leave the band alone when no vertical resampling is needed.
void NullScale(unsigned char *band, unsigned int pitch, unsigned int width)
{
}

#define INTERPOLATE(a, b, weightA, weightB) (((a) * (weightA) + (b) * (weightB) + 128) >> 8)

// Expand groups of four pixels to five and extend the final source pixel.
void HorizontalLine_4_5_Scale_C(const unsigned char *source, unsigned int width, unsigned char *dest)
{
    unsigned int i, a, b, c, d;
    for (i = 0; i < width - 4; i += 4) {
        b = source[1];
        a = source[0];
        dest[0] = a;
        dest[1] = INTERPOLATE(a, b, 51, 205);
        c = source[2];
        d = source[3];
        dest[2] = INTERPOLATE(b, c, 102, 154);
        dest[3] = INTERPOLATE(c, d, 154, 102);
        b = source[4];
        source += 4;
        dest[4] = INTERPOLATE(d, b, 205, 51);
        dest += 5;
    }
    a = source[0];
    b = source[1];
    dest[0] = a;
    dest[1] = INTERPOLATE(a, b, 51, 205);
    c = source[2];
    d = source[3];
    dest[2] = INTERPOLATE(b, c, 102, 154);
    dest[3] = INTERPOLATE(c, d, 154, 102);
    dest[4] = d;
}

// Expand groups of three pixels to five and extend the final source pixel.
void HorizontalLine_3_5_Scale_C(const unsigned char *source, unsigned int width, unsigned char *dest)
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

// Resample four source rows into five, using the next band's first row at the seam.
void VerticalBand_4_5_Scale_C(unsigned char *band, unsigned int pitch, unsigned int width)
{
    unsigned int i;
    unsigned int a, b, c, d, e;
    for (i = 0; i < width; ++i) {
        a = band[0];
        b = band[pitch];
        band[pitch] = INTERPOLATE(a, b, 51, 205);
        c = band[2 * pitch];
        d = band[3 * pitch];
        band[2 * pitch] = INTERPOLATE(b, c, 102, 154);
        band[3 * pitch] = INTERPOLATE(c, d, 154, 102);
        e = band[5 * pitch];
        band[4 * pitch] = INTERPOLATE(d, e, 205, 51);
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

// Resample three source rows into five, using the next band's first row at the seam.
void VerticalBand_3_5_Scale_C(unsigned char *band, unsigned int pitch, unsigned int width)
{
    unsigned int i;
    unsigned int a, b, c, d;
    for (i = 0; i < width; ++i) {
        a = band[0];
        b = band[pitch];
        band[pitch] = INTERPOLATE(a, b, 102, 154);
        c = band[2 * pitch];
        band[2 * pitch] = INTERPOLATE(b, c, 205, 51);
        band[3 * pitch] = INTERPOLATE(b, c, 51, 205);
        d = band[5 * pitch];
        band[4 * pitch] = INTERPOLATE(c, d, 154, 102);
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
void HorizontalLine_1_2_Scale_C(const unsigned char *source, unsigned int width, unsigned char *dest)
{
    unsigned int i, a, b;
    for (i = 0; i < width - 1; ++i) {
        a = *source++;
        b = *source;
        dest[0] = a;
        dest[1] = (b + a + 1) >> 1;
        dest += 2;
    }
    dest[1] = dest[0] = source[0];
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

int AnyRatioFrameScale(POSTPROC_INSTANCE *postProc, const unsigned char *source,
                       const VP6_YUV_BUFFER *picture, unsigned int yOffset, int uvOffset);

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
