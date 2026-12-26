#ifndef VP6_SCALE_H
#define VP6_SCALE_H

#include "postproc.h"

void HorizontalLine_4_5_Scale_C(const unsigned char *source, unsigned int width, unsigned char *dest,
                                unsigned int destWidth);
void VerticalBand_4_5_Scale_C(unsigned char *band, unsigned int pitch, unsigned int width);
void LastVerticalBand_4_5_Scale_C(unsigned char *band, unsigned int pitch, unsigned int width);
void HorizontalLine_3_5_Scale_C(const unsigned char *source, unsigned int width, unsigned char *dest,
                                unsigned int destWidth);
void VerticalBand_3_5_Scale_C(unsigned char *band, unsigned int pitch, unsigned int width);
void LastVerticalBand_3_5_Scale_C(unsigned char *band, unsigned int pitch, unsigned int width);
void HorizontalLine_1_2_Scale_C(const unsigned char *source, unsigned int width, unsigned char *dest,
                                unsigned int destWidth);
void VerticalBand_1_2_Scale_C(unsigned char *band, unsigned int pitch, unsigned int width);
void LastVerticalBand_1_2_Scale_C(unsigned char *band, unsigned int pitch, unsigned int width);

#endif
