#ifndef VP6_CRITICALPATH_H
#define VP6_CRITICALPATH_H

#include "boolhuff.h"

int VP6_DecodeBool(BOOL_CODER *br, unsigned int probability);
int VP6_DecodeBool128(BOOL_CODER *br);
int nDecodeBool(BOOL_CODER *br, unsigned int probability);

void FilterBlock1dBil_GC(const unsigned char *source, short *dest, int pitch, int step,
                        const int *weights);
void FilterBlock2dBil_GC(const unsigned char *source, short *dest, int pitch,
                        const int *horizontal, const int *vertical);
void FilterBlock_GC(const unsigned char *first, const unsigned char *second, short *dest,
                    int pitch, unsigned int x, unsigned int y, int bicubic);

#endif
