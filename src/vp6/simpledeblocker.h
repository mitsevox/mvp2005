#ifndef VP6_SIMPLEDEBLOCKER_H
#define VP6_SIMPLEDEBLOCKER_H

#include "postproc.h"

void FilterHoriz_Simple_C(POSTPROC_INSTANCE *postProc, unsigned char *pixels, int pitch,
                          const int *bounds);
void FilterVert_Simple_C(POSTPROC_INSTANCE *postProc, unsigned char *pixels, int pitch,
                         const int *bounds);
void SimpleDeblockFrame(POSTPROC_INSTANCE *postProc, const unsigned char *source,
                        unsigned char *dest);

extern void (*lbl_806EF3D4)(POSTPROC_INSTANCE *postProc, unsigned char *pixels, int pitch,
                           const int *bounds);
extern void (*lbl_806EF3D8)(POSTPROC_INSTANCE *postProc, unsigned char *pixels, int pitch,
                           const int *bounds);

#endif
