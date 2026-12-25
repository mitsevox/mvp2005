#ifndef VP6_DECODEMODE_H
#define VP6_DECODEMODE_H

#include "pb_globals.h"

// Starting values of the coding modes on a key frame.
extern const unsigned char lbl_80608A38[4][2][10];

void VP6_BuildModeTree(PB_INSTANCE *pbi);
int VP6_decodeModeDiff(PB_INSTANCE *pbi);
void VP6_DecodeModeProbs(PB_INSTANCE *pbi);

#endif
