#ifndef VP6_LOOPFILTER_H
#define VP6_LOOPFILTER_H

#include "postproc.h"

extern unsigned char LimitVal_VP31[768];
extern const int *LoopFilterLimitValuesV2;

int *SetupBoundingValueArray_Generic(POSTPROC_INSTANCE *postProc, int limit);
void FilterHoriz_Generic(POSTPROC_INSTANCE *postProc, unsigned char *pixels, int pitch, const int *bounds);
void FilterVert_Generic(POSTPROC_INSTANCE *postProc, unsigned char *pixels, int pitch, const int *bounds);
void FilteringHoriz_8_C(int qIndex, unsigned char *pixels, int pitch);
void FilteringVert_8_C(int qIndex, unsigned char *pixels, int pitch);
void FilteringHoriz_12_C(int qIndex, unsigned char *pixels, int pitch);
void FilteringVert_12_C(int qIndex, unsigned char *pixels, int pitch);

#endif
