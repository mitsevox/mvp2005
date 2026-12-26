#ifndef VP6_LOOPFILTER_H
#define VP6_LOOPFILTER_H

#include "postproc.h"

extern unsigned char LimitVal_VP31[768];
extern const int *LoopFilterLimitValuesV2;

// How strongly each quantizer level smooths a block edge, by the version of the stream.
extern int LoopFilterLimitValuesVp4[64];
extern int LoopFilterLimitValuesVp5[64];
extern int LoopFilterLimitValuesVp6[64];

int *SetupBoundingValueArray_Generic(POSTPROC_INSTANCE *postProc, int limit);
void FilterHoriz_Generic(POSTPROC_INSTANCE *postProc, unsigned char *pixels, int pitch, const int *bounds);
void FilterVert_Generic(POSTPROC_INSTANCE *postProc, unsigned char *pixels, int pitch, const int *bounds);
void FilteringHoriz_8_C(int qIndex, unsigned char *pixels, int pitch);
void FilteringVert_8_C(int qIndex, unsigned char *pixels, int pitch);
void FilteringHoriz_12_C(int qIndex, unsigned char *pixels, int pitch);
void FilteringVert_12_C(int qIndex, unsigned char *pixels, int pitch);

extern void (*lbl_806EF3A0)(int qIndex, unsigned char *pixels, int pitch);
extern void (*lbl_806EF3A4)(int qIndex, unsigned char *pixels, int pitch);
extern void (*lbl_806EF3A8)(int qIndex, unsigned char *pixels, int pitch);
extern void (*lbl_806EF3AC)(int qIndex, unsigned char *pixels, int pitch);
extern void (*lbl_806EF3F8)(POSTPROC_INSTANCE *postProc, unsigned char *pixels, int pitch, const int *bounds);
extern void (*lbl_806EF3FC)(POSTPROC_INSTANCE *postProc, unsigned char *pixels, int pitch, const int *bounds);

#endif
