#ifndef VP6_TOKENENTROPY_H
#define VP6_TOKENENTROPY_H

#include "pb_globals.h"

// Odds that each probability is resent, for DC tokens, scan bands, zero runs and AC tokens.
extern const unsigned char lbl_80608F70[2][11];
extern const unsigned char lbl_80608F88[64];
extern const unsigned char lbl_80608FC8[2][14];
extern const unsigned char lbl_80609000[3][2][6][11];
// Starting values of the zero runs on a key frame.
extern const unsigned char lbl_80608FE4[2][14];

void VP6_ConfigureContexts(PB_INSTANCE *pbi);

#endif
