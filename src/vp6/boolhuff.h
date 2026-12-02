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
} BOOL_CODER;

#endif
