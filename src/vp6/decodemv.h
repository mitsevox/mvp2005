#ifndef VP6_DECODEMV_H
#define VP6_DECODEMV_H

#include "pb_globals.h"

// The motion vector probabilities: the odds that each is resent, then their values on a key frame. The
// first set is for the vertical, the second for the horizontal part.
extern const unsigned char lbl_80608A88[2][17];
extern const unsigned char lbl_806EFC50[2];
extern const unsigned char lbl_80608AAA[2][7];
extern const unsigned char lbl_806EFC54[2];
extern const unsigned char lbl_80608AB8[2][8];

void VP6_ConfigureMvEntropyDecoder(PB_INSTANCE *pbi, int frameType);

#endif
