// Technical storage in the provisional object ending before 0x8052A208.
#include "unk/unk_8043FDB8.h"

#include "gamelib/gamelib.h"
#include "realcore/realmath/random.h"

#include <string.h>

extern DiagnosticSample* lbl_806215DC;
extern int lbl_806215E0;

// Reuses the same buffer when starting another diagnostics capture.
void BeginDiagnosticSamples()
{
    if (!lbl_806215DC) {
        lbl_806215DC = new ((cMemHeap*)0x100) DiagnosticSample[1000];
    }
    lbl_806215E0 = 0;
}

// Clears the owned buffer pointer so another capture can allocate it again.
void ReleaseDiagnosticSamples()
{
    if (lbl_806215DC) {
        delete[] lbl_806215DC;
        lbl_806215DC = 0;
    }
}

// A null input keeps the existing name. The fixed-width copy can fill the entire field.
void NativeFixedName::SetName(const char* name)
{
    if (name) {
        strncpy(mName, name, sizeof(mName));
    }
}

// Stores one byte in the first range, using a slot selected by the caller.
void NativeByteRow::SetFirstByte(int index, unsigned char value)
{
    mFirst[index] = value;
}

// Reads an unsigned byte from the first range.
unsigned char NativeByteRow::GetFirstByte(int index) const
{
    return mFirst[index];
}

// Stores one byte in the second range, using a slot selected by the caller.
void NativeByteRow::SetSecondByte(int index, unsigned char value)
{
    mSecond[index] = value;
}

// Reads an unsigned byte from the second range.
unsigned char NativeByteRow::GetSecondByte(int index) const
{
    return mSecond[index];
}

// Releases the 16-bit storage and leaves the corresponding slot empty.
void NativeWideBufferOwner::ReleaseBuffer()
{
    if (mBuffer) {
        delete[] mBuffer;
        mBuffer = 0;
    }
}

// The count belongs to the allocated index array and is cleared when it is released.
void NativeIndexBufferOwner::ReleaseIndices()
{
    if (mIndices) {
        delete[] mIndices;
        mIndices = 0;
        mCount = 0;
    }
}

// Draws an index below the caller's nonzero bound.
unsigned int RangedRandInt(unsigned int upperBound)
{
    return random() % upperBound;
}
