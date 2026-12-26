#ifndef VP6_DERING_H
#define VP6_DERING_H

#include "postproc.h"

void DeringBlockStrong_C(const POSTPROC_INSTANCE *postProc, const unsigned char *source,
                         unsigned char *dest, unsigned int pitch, int qIndex, const int *scale);
void DeringBlockWeak_C(const POSTPROC_INSTANCE *postProc, const unsigned char *source,
                       unsigned char *dest, unsigned int pitch, int qIndex, const int *scale);

#endif
