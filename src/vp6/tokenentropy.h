#ifndef VP6_TOKENENTROPY_H
#define VP6_TOKENENTROPY_H

#include "pb_globals.h"

// Odds that each probability is resent, for DC tokens, scan bands, zero runs and AC tokens.
extern const unsigned char VP6_DcUpdateProbs[2][11];
extern const unsigned char ScanBandUpdateProbs[64];
extern const unsigned char ZrlUpdateProbs[2][14];
extern const unsigned char VP6_AcUpdateProbs[3][2][6][11];
// Starting values of the zero runs on a key frame.
extern const unsigned char ZeroRunProbDefaults[2][14];

void VP6_ConfigureContexts(PB_INSTANCE *pbi);

#endif
