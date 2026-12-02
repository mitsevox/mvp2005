// The UEFA build places this decoder initializer in boolhuff.c.
// The retail boundary with the preceding Duck allocation wrappers remains provisional.
#include "boolhuff.h"

// Seed the boolean decoder with the first four bytes of the compressed stream.
void VP6_StartDecode(BOOL_CODER *br, const unsigned char *source)
{
    br->pos = 0;
    br->range = 255;
    br->count = 8;
    br->unknown_00 = 0;
    br->buffer = source;
    br->value = ((unsigned int)source[0] << 24) + (source[1] << 16) + (source[2] << 8) + source[3];
    br->pos = 4;
}
