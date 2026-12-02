// The fielders' live-play tasks. The catch-candidate initializer uses the constants at
// 0x805D5C64 and 0x805D5C68, immediately before the task constants and EA's liveplaytasks.cpp
// path at 0x805D5CA0. The first function to refer to the path starts at 0x802126B8.
// The file boundary is provisional.
#include "common/ai/fielder/liveplaytasks.h"
#include "common/ai/fielder/fielderaiprivate.h"

// Clears the per-candidate result used when reconsidering a catch.
void cCatchCandidates::ClearUnk20()
{
    CatchCandidate* entry = mEntries;
    for (int i = 0; i < 3; i++, entry++)
        entry->mUnk20 = 0;
}

// Returns the player assigned to the current catch candidate.
cPlayer* cCatchCandidates::GetFielder()
{
    return mEntries[mCurrent].mFielder;
}

// Returns the current candidate's catch point in field coordinates.
COORD3 cCatchCandidates::GetCatchPoint()
{
    return mEntries[mCurrent].mCatchPoint;
}

// Returns the fielder slot selected by the current candidate.
int cCatchCandidates::GetFielderSlot()
{
    return mEntries[mCurrent].mFielderSlot;
}

// Returns the next fielder slot without advancing the current choice, or -1 at the end.
int cCatchCandidates::GetNextFielderSlot()
{
    int next = mCurrent + 1;
    if (next < mCount)
        return mEntries[next].mFielderSlot;
    return -1;
}

// Returns the category tested when selecting a fielding task.
int cCatchCandidates::GetUnk4()
{
    return mEntries[mCurrent].mUnk4;
}

// Returns one of the candidate results used to choose a fielding task.
int cCatchCandidates::GetUnk10()
{
    return mEntries[mCurrent].mUnk10;
}

// Returns the candidate value compared against the fielding threshold.
float cCatchCandidates::GetUnk8()
{
    return mEntries[mCurrent].mUnk8;
}

// Returns the result tested before choosing the first of two fielding paths.
int cCatchCandidates::GetUnk18()
{
    return mEntries[mCurrent].mUnk18;
}

// Returns the result tested before choosing the fallback fielding path.
int cCatchCandidates::GetUnk1C()
{
    return mEntries[mCurrent].mUnk1C;
}

// Returns the result cleared when the catch is reconsidered.
int cCatchCandidates::GetUnk20()
{
    return mEntries[mCurrent].mUnk20;
}

// A fresh candidate has no fielder or catch point and starts with the default score.
void CatchCandidate::Reset()
{
    mFielderSlot = -1;
    mUnk4 = 0;
    mUnk8 = 99.0f;
    mUnkC = 0;
    mUnk10 = 0;
    mUnk14 = 0;
    mUnk18 = 0;
    mUnk1C = 0;
    mFielder = 0;
    mUnk28 = -1;
    mCatchPoint = gNoCoords;
}

// Releases the fielder assigned to this base.
void BaseFielderAssignments::Clear(int base)
{
    mSlots[base] = -1;
}

// Records a slot in one of the two task entries.
void TaskSlotPair::SetSlot(int index, int slot)
{
    mSlots[index] = slot;
}

// Clears both task entries when rebuilding the live-play assignments.
void TaskSlotPair::Reset()
{
    for (int i = 0; i < 2; ++i)
        SetSlot(i, -1);
    mUnk0 = 0;
}

// Stores the fielder, field position and time as one prediction.
void LivePlayTaskState::SetFielderPrediction(int slot, const COORD3* position, float time)
{
    mFielderSlot = slot;
    mFielderTime = time;
    mFielderPosition = *position;
}
