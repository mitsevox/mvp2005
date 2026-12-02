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
