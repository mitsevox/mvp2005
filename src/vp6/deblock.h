#ifndef VP6_DEBLOCK_H
#define VP6_DEBLOCK_H

#include "postproc.h"

int *SetupDeblockValueArray_Generic(POSTPROC_INSTANCE *postProc, int limit);
void DeblockPlane(POSTPROC_INSTANCE *postProc, const unsigned char *source,
                  unsigned char *dest, int plane);
void DeblockPlaneNew(POSTPROC_INSTANCE *postProc, unsigned int pitch,
                     unsigned int firstFragment, unsigned int fragmentsAcross,
                     unsigned int fragmentsDown, const unsigned char *source,
                     unsigned char *dest, const int *scale);
void DeblockFrame(POSTPROC_INSTANCE *postProc, const unsigned char *source, unsigned char *dest);
void DeblockFrameInterlaced(POSTPROC_INSTANCE *postProc, const unsigned char *source,
                            unsigned char *dest);

#endif
