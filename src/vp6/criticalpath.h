#ifndef VP6_CRITICALPATH_H
#define VP6_CRITICALPATH_H

#include "boolhuff.h"

struct PB_INSTANCE;

int VP6_DecodeBool(BOOL_CODER *br, unsigned int probability);
int VP6_DecodeBool128(BOOL_CODER *br);
int nDecodeBool(BOOL_CODER *br, unsigned int probability);

void fn_803A2DEC(struct PB_INSTANCE *pbi, short *dest, unsigned int block);
void VP6_ReconstructBlock(struct PB_INSTANCE *pbi, unsigned int block);

void IDct1_GC(const short *coefficients, const short *quant, unsigned int *output);
void fn_803A3998(const short *coefficients, const short *quant, unsigned int *output);
void fn_803A32CC(const short *coefficients, const short *quant, unsigned int *output);
void fn_803A31C0(short *block, unsigned char *dest, const short *residual, int pitch);
void fn_803A3214(short *block, unsigned char *dest, const unsigned char *reference,
                  const short *residual, int pitch);
void fn_803A3270(const short *prediction, const short *residual, unsigned char *dest, int pitch);
void fn_803A3D4C(const unsigned char *source, short *dest, int pitch);

void FilterBlock1dBil_GC(const unsigned char *source, short *dest, int pitch, int step,
                        const int *weights);
void FilterBlock2dBil_GC(const unsigned char *source, short *dest, int pitch,
                        const int *horizontal, const int *vertical);
void FilterBlock_GC(const unsigned char *first, const unsigned char *second, short *dest,
                    int pitch, unsigned int x, unsigned int y, int bicubic);

#endif
