// Technical storage in the provisional object ending before 0x8052A208.
#include "unk/unk_8043FDB8.h"

#include "common/frontend/screens/fedraftconf.cpp"
#include "common/frontend/screens/fedraftorder.cpp"
#include "common/frontend/screens/fefantasydraft.cpp"
#include "common/frontend/screens/felineupbatting.cpp"
#include "common/frontend/screens/fefcontsignmenu.cpp"
#include "common/frontend/screens/fefrosteroff.cpp"
#include "common/frontend/screens/fedaysgames.cpp"
#include "common/frontend/screens/felineupdefense.cpp"
#include "common/frontend/screens/feposranking.cpp"
#include "common/frontend/screens/fefdisabledlist.cpp"
#include "common/frontend/screens/fefdraftplayer.cpp"
#include "common/frontend/screens/feffarmteam.cpp"
#include "common/frontend/screens/feffreeagentsign.cpp"
#include "common/frontend/screens/fefgameover.cpp"
#include "common/frontend/screens/fefleaguenews.cpp"
#include "common/frontend/screens/fefmgrdecision.cpp"
#include "common/frontend/screens/fefnewload.cpp"
#include "common/frontend/screens/fefofferstatus.cpp"
#include "common/frontend/screens/fefoffseasonmenu.cpp"
#include "common/frontend/screens/fefgenoptions.cpp"
#include "common/frontend/screens/fefoptions.cpp"
#include "common/frontend/screens/fefplayercontract.cpp"
#include "common/frontend/screens/fefplayorsim.cpp"
#include "common/frontend/screens/fefplayorsimmulti.cpp"
#include "common/frontend/screens/felineuppinchhitter.cpp"
#include "common/frontend/screens/felineuppinchrunner.cpp"
#include "common/frontend/screens/felineuppitching.cpp"
#include "common/frontend/screens/fefpromotedemote.cpp"
#include "common/frontend/screens/fefresults.cpp"
#include "common/frontend/screens/fefretirement.cpp"
#include "common/frontend/screens/fefrightbar.cpp"
#include "common/frontend/screens/fefsplash.cpp"
#include "common/frontend/screens/fefsplashb.cpp"
#include "common/frontend/screens/fefsuspendedlist.cpp"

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

// The count belongs to the allocation and is cleared when the buffer is released.
void NativeWordBufferOwner::ReleaseWords()
{
    if (mWords) {
        delete[] mWords;
        mWords = 0;
        mCount = 0;
    }
}

// Draws an index below the caller's nonzero bound.
unsigned int RangedRandInt(unsigned int upperBound)
{
    return random() % upperBound;
}
