#ifndef VP6_CRITICALPATH_H
#define VP6_CRITICALPATH_H

#include "pb_globals.h"

// The scan band of each coefficient position on a key frame: a normal and an interlaced picture.
extern const unsigned char DefaultNonInterlacedScanBands[64];
extern const unsigned char DefaultInterlacedScanBands[64];

int VP6_DecodeBool(BOOL_CODER *br, unsigned int probability);
int VP6_DecodeBool128(BOOL_CODER *br);
int nDecodeBool(BOOL_CODER *br, unsigned int probability);

int VP6_DecodeBlockMode(PB_INSTANCE *pbi);
int VP6_DecodeMode(PB_INSTANCE *pbi, int lastMode, int context);
void VP6_decodeModeAndMotionVector(PB_INSTANCE *pbi, unsigned int row, unsigned int column);
void VP6_decodeMotionVector(PB_INSTANCE *pbi, MOTION_VECTOR *motion, int mode);
void VP6_FindNearestandNextNearest(PB_INSTANCE *pbi, unsigned int row, unsigned int column, int frame, int *type);
void VP6_PredictFilteredBlock(PB_INSTANCE *pbi, short *dest, unsigned int block);
void VP6_DecodeBlock(PB_INSTANCE *pbi, unsigned int row, unsigned int column, unsigned int block);
void VP6_DecodeMacroBlock(PB_INSTANCE *pbi, unsigned int row, unsigned int column);
void VP6_ReconstructBlock(PB_INSTANCE *pbi, unsigned int block);

unsigned int Var16Point(const unsigned char *pixels, int pitch);
void VP6_PredictFiltered(PB_INSTANCE *pbi, const unsigned char *reference, int motionX, int motionY);

void IDct1_GC(const short *coefficients, const short *quant, short *residual);
void IDct10_GC(const short *coefficients, const short *quant, short *residual);
void IDctSlow_GC(const short *coefficients, const short *quant, short *residual);
void ScalarReconIntra_GC(short *block, unsigned char *dest, const short *residual, int pitch);
void ScalarReconInter_GC(short *block, unsigned char *dest, const unsigned char *reference,
                  const short *residual, int pitch);
void ReconBlock_GC(const short *prediction, const short *residual, unsigned char *dest, int pitch);
void UnpackBlock_GC(const unsigned char *source, short *dest, int pitch);

void FilterBlock1dBil_GC(const unsigned char *source, short *dest, int pitch, int step,
                        const int *weights);
void FilterBlock2dBil_GC(const unsigned char *source, short *dest, int pitch,
                        const int *horizontal, const int *vertical);
void FilterBlock_GC(const unsigned char *first, const unsigned char *second, short *dest,
                    int pitch, unsigned int x, unsigned int y, int bicubic);

#endif
