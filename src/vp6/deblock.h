#ifndef VP6_DEBLOCK_H
#define VP6_DEBLOCK_H

#include "postproc.h"

// Filter one band beginning at the indicated fragment in the current picture.
typedef void (*DEBLOCK_BAND)(POSTPROC_INSTANCE *postProc, const unsigned char *source,
                             unsigned char *dest, unsigned int pitch, unsigned int fragmentsAcross,
                             unsigned int firstFragment, const int *scale);

// How strongly each quantizer level is deblocked, by the version of the stream.
extern int DeblockLimitValuesVp4[64];
extern int DeblockLimitValuesVp5[64];
extern int DeblockLimitValuesVp6[64];

extern DEBLOCK_BAND lbl_806EF3E4;
extern DEBLOCK_BAND lbl_806EF3E8;
extern DEBLOCK_BAND lbl_806EF3EC;

void DeblockLoopFilteredBand_C(POSTPROC_INSTANCE *postProc, const unsigned char *source,
     unsigned char *dest, unsigned int pitch, unsigned int fragmentsAcross,
     unsigned int firstFragment, const int *scale);
void DeblockVerticalEdgesInLoopFilteredBand(POSTPROC_INSTANCE *postProc, const unsigned char *source,
     unsigned char *dest, unsigned int pitch, unsigned int fragmentsAcross,
     unsigned int firstFragment, const int *scale);
void DeblockNonFilteredBand_C(POSTPROC_INSTANCE *postProc, const unsigned char *source,
     unsigned char *dest, unsigned int pitch, unsigned int fragmentsAcross,
     unsigned int firstFragment, const int *scale);
void DeblockVerticalEdgesInNonFilteredBand(POSTPROC_INSTANCE *postProc, const unsigned char *source,
     unsigned char *dest, unsigned int pitch, unsigned int fragmentsAcross,
     unsigned int firstFragment, const int *scale);
void DeblockNonFilteredBandNewFilter_C(POSTPROC_INSTANCE *postProc, const unsigned char *source,
     unsigned char *dest, unsigned int pitch, unsigned int fragmentsAcross,
     unsigned int firstFragment, const int *scale);
void DeblockVerticalEdgesInNonFilteredBandNewFilter(
    POSTPROC_INSTANCE *postProc, const unsigned char *source, unsigned char *dest,
    unsigned int pitch, unsigned int fragmentsAcross, unsigned int firstFragment,
    const int *scale);

int *SetupDeblockValueArray_Generic(POSTPROC_INSTANCE *postProc, int limit);
void DeblockPlane(POSTPROC_INSTANCE *postProc, const unsigned char *source,
                  unsigned char *dest, unsigned int plane);
void DeblockPlaneNew(POSTPROC_INSTANCE *postProc, unsigned int pitch,
                     unsigned int firstFragment, unsigned int fragmentsAcross,
                     unsigned int fragmentsDown, const unsigned char *source,
                     unsigned char *dest, const int *scale);
void DeblockFrame(POSTPROC_INSTANCE *postProc, const unsigned char *source, unsigned char *dest);
void DeblockFrameInterlaced(POSTPROC_INSTANCE *postProc, const unsigned char *source,
                            unsigned char *dest);

#endif
