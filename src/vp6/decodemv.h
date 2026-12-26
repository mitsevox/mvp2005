#ifndef VP6_DECODEMV_H
#define VP6_DECODEMV_H

#include "pb_globals.h"

// The motion vector probabilities: the odds that each is resent, then their values on a key frame. The
// first set is for the vertical, the second for the horizontal part.
extern const unsigned char VP6_MvUpdateProbs[2][17];
extern const unsigned char kMvIsShortDefaults[2];
extern const unsigned char DefaultMvShortProbs[2][7];
extern const unsigned char kMvSignDefaults[2];
extern const unsigned char DefaultMvLongProbs[2][8];

void VP6_ConfigureMvEntropyDecoder(PB_INSTANCE *pbi, int frameType);

#endif
