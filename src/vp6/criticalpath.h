#ifndef VP6_CRITICALPATH_H
#define VP6_CRITICALPATH_H

#include "boolhuff.h"

int VP6_DecodeBool(BOOL_CODER *br, unsigned int probability);
int VP6_DecodeBool128(BOOL_CODER *br);
int nDecodeBool(BOOL_CODER *br, unsigned int probability);

#endif
