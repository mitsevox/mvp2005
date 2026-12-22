#ifndef VP6_DECODEMV_H
#define VP6_DECODEMV_H

#include "pb_globals.h"

extern const unsigned char lbl_80608A88[2][17];

void VP6_ConfigureMvEntropyDecoder(PB_INSTANCE *pbi, int frameType);

#endif
