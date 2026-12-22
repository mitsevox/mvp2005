#ifndef VP6_DECODEMODE_H
#define VP6_DECODEMODE_H

#include "pb_globals.h"

void VP6_BuildModeTree(PB_INSTANCE *pbi);
int VP6_decodeModeDiff(PB_INSTANCE *pbi);
void VP6_DecodeModeProbs(PB_INSTANCE *pbi);

#endif
