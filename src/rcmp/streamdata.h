#ifndef RCMP_STREAMDATA_H
#define RCMP_STREAMDATA_H

// The numbers in a movie file are little-endian and need not be aligned.
static inline unsigned int GetShort(const unsigned char* data)
{
    return (data[1] << 8) | data[0];
}

static inline unsigned int GetLong(const unsigned char* data)
{
    return (data[3] << 24) | (data[2] << 16) | (data[1] << 8) | data[0];
}

#endif
