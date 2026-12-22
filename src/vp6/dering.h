#ifndef VP6_DERING_H
#define VP6_DERING_H

#include "postproc.h"

// Clean the ringing around the edges in one 8x8 block, copying it from the source picture.
typedef void (*DERING_BLOCK)(const POSTPROC_INSTANCE *postProc, const unsigned char *source,
                             unsigned char *dest, unsigned int pitch, int qIndex, const int *scale);

extern DERING_BLOCK lbl_806EF3DC;
extern DERING_BLOCK lbl_806EF3E0;

void DeringBlockStrong_C(const POSTPROC_INSTANCE *postProc, const unsigned char *source,
                         unsigned char *dest, unsigned int pitch, int qIndex, const int *scale);
void DeringBlockWeak_C(const POSTPROC_INSTANCE *postProc, const unsigned char *source,
                       unsigned char *dest, unsigned int pitch, int qIndex, const int *scale);

#endif
