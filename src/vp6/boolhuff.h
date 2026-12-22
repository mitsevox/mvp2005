#ifndef VP6_BOOLHUFF_H
#define VP6_BOOLHUFF_H

// In progress. The decoder's startup and refill accesses establish these fields.
typedef struct {
    unsigned int unknown_00; // Reset for a new stream, with no use established by the refill paths.
    unsigned int range;
    unsigned int value;
    int count;
    unsigned int pos;
    const unsigned char *buffer;
    unsigned int unknown_18[2]; // Unused by the refill paths; the decoder's two coders sit 0x20 apart.
} BOOL_CODER;

// The Huffman-coded partition is read bit by bit from its own position in the frame.
typedef struct {
    int bitsRemaining;
    unsigned int bits;
    const unsigned char *position;
} BIT_READER;

void VP6_StartDecode(BOOL_CODER *br, const unsigned char *source);

#endif
