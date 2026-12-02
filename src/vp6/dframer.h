#ifndef VP6_DFRAMER_H
#define VP6_DFRAMER_H

#include "boolhuff.h"
#include "pb_globals.h"

// The frame-header reader loads big-endian words from an unaligned stream.
typedef struct {
    const unsigned char *buffer;
    unsigned int value;
    unsigned int bitsRemaining;
    unsigned int offset;
} HEADER_BUFFER;

void InitHeaderBuffer(HEADER_BUFFER *header, const unsigned char *buffer);
unsigned int ReadHeaderBits(HEADER_BUFFER *header, unsigned int bits);
int VP6_LoadFrame(PB_INSTANCE *pbi);
unsigned int VP6_bitread(BOOL_CODER *br, int bits);

#endif
