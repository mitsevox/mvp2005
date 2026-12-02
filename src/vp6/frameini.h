#ifndef VP6_FRAMEINI_H
#define VP6_FRAMEINI_H

#include "pb_globals.h"

void VP6_DeleteFragmentInfo(PB_INSTANCE *pbi);
int VP6_AllocateFragmentInfo(PB_INSTANCE *pbi);
void VP6_DeleteFrameInfo(PB_INSTANCE *pbi);
int VP6_AllocateFrameInfo(PB_INSTANCE *pbi, unsigned int frameBytes);
int VP6_InitFrameDetails(PB_INSTANCE *pbi);
void VP6_InitialiseConfiguration(PB_INSTANCE *pbi);

#endif
