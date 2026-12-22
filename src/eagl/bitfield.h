// bitfield.h: EAGL's bit field (libeaglSNz.a(bitfield.o) in the FIFA 2005 and UEFA CL 04-05
// maps). The file name is ours. In progress: the disc's DWARF does not define this class; its
// layout comes from the matched code.
#ifndef EAGL_BITFIELD_H
#define EAGL_BITFIELD_H

namespace EAGLInternal {

// A count of bits followed by the bits themselves, eight to a byte, in one allocation.
class BitField {
public:
    unsigned short mNumBits; // 0x0
    unsigned char mBits[1];  // 0x2; the allocation holds (mNumBits + 7) / 8 bytes here

    bool GetBit(int bit) const;
    int GetMemoryImageSize() const;
    static int GetMemoryImageSize(int numBits);
};

} // namespace EAGLInternal

#endif
