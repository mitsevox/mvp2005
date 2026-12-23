// screens_all.h: small classes whose code stands at the end of screens_all.cpp. The file name is ours.
#ifndef SCREENS_ALL_H
#define SCREENS_ALL_H

// In progress. The receiver takes ownership of its 16-bit buffer.
class NativeWideBufferOwner {
public:
    void ReleaseBuffer();

private:
    char mPad00[0x32C]; // Other state before the buffer slot.
    unsigned short* mBuffer;
};

// In progress. The record retains a copied word array and its element count.
class NativeWordBufferOwner {
public:
    void ReleaseWords();

private:
    char mPad00[0x998]; // Other state before the array and its count.
    unsigned int* mWords;
    unsigned int mCount;
};

// A random number from 0 up to, but not including, the given one.
unsigned int RangedRandInt(unsigned int upperBound);

#endif
