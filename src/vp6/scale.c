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
