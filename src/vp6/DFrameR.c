#include "criticalpath.h"
#include "dframer.h"

// Assemble a frame-header word without making an alignment assumption about the stream.
#define HEADER_WORD(p) (((unsigned int)(p)[0] << 24) + ((unsigned int)(p)[1] << 16) + \
    ((unsigned int)(p)[2] << 8) + (p)[3])

int LoadFrameHeader(PB_INSTANCE *pbi);

// Prime the frame-header reader with the first word.
void InitHeaderBuffer(HEADER_BUFFER *header, const unsigned char *buffer)
{
    header->buffer = buffer;
    header->value = HEADER_WORD(buffer);
    header->bitsRemaining = 32;
    header->offset = 4;
}

// Consume the requested high bits and carry an incomplete word across a refill.
unsigned int ReadHeaderBits(HEADER_BUFFER *header, unsigned int bits)
{
    unsigned int result = 0;
    const unsigned char *buffer = header->buffer;
    unsigned int offset = header->offset;
    unsigned int remaining = header->bitsRemaining;
    unsigned int value = header->value;
    const unsigned char *next = buffer + offset;

    if (remaining < bits) {
        // port: A PowerPC word shift by 32 yields zero when the old word is empty.
        result = value >> (32 - remaining);
        value = HEADER_WORD(next);
        bits -= remaining;
        result <<= bits;
        offset += 4;
        remaining = 32;
    }
    result |= value >> (32 - bits);
    header->value = value << bits;
    header->bitsRemaining = remaining - bits;
    header->offset = offset;
    return result;
}

// Reject frames whose header cannot initialize the decoder for playback.
int VP6_LoadFrame(PB_INSTANCE *pbi)
{
    int result = 1;
    if (!LoadFrameHeader(pbi)) {
        result = 0;
    }
    return result;
}

// Read a fixed-width field from successive equal-probability decisions.
unsigned int VP6_bitread(BOOL_CODER *br, int bits)
{
    unsigned int value = 0;
    int bit;
    for (bit = bits - 1; bit >= 0; --bit) {
        value |= VP6_DecodeBool128(br) << bit;
    }
    return value;
}
