// bitfield.cpp: libeaglSNz.a(bitfield.o) in the FIFA 2005 and UEFA CL 04-05 maps; the file name
// is theirs. A packed array of flags.
#include "eagl/bitfield.h"

using namespace EAGLInternal;

// Whether the given bit is set; bit 0 is the low bit of the first byte.
bool BitField::GetBit(int bit) const {
    if ((mBits[bit / 8] >> (bit & 7)) & 1)
        return true;
    return false;
}

// How many bytes this bit field takes, its count included.
int BitField::GetMemoryImageSize() const {
    return GetMemoryImageSize(mNumBits);
}

// How many bytes a bit field of the given number of bits takes, its count included.
int BitField::GetMemoryImageSize(int numBits) {
    return (numBits + 7) / 8 + sizeof(unsigned short);
}
