#ifndef VP6_DFRAMER_H
#define VP6_DFRAMER_H

#include "boolhuff.h"
#include "pb_globals.h"

void InitHeaderBuffer(HEADER_BUFFER *header, const unsigned char *buffer);
unsigned int ReadHeaderBits(HEADER_BUFFER *header, unsigned int bits);
int VP6_LoadFrame(PB_INSTANCE *pbi);
unsigned int VP6_bitread(BOOL_CODER *br, int bits);

#endif
