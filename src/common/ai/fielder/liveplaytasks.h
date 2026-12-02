#ifndef LIVEPLAYTASKS_H
#define LIVEPLAYTASKS_H

#include "realcore/realmath.h"

class cPlayer;

// One candidate for fielding a live ball. The name is ours.
// In progress: the meanings of some result fields are unknown.
struct CatchCandidate {
    int mFielderSlot;        // 0x00 -1 if there is no candidate
    int mUnk4;               // 0x04 candidate category
    float mUnk8;             // 0x08 result compared against a fielding threshold
    char mPadC[4];           // 0x0C unmodeled candidate result
    int mUnk10;              // 0x10 result value tested against 1
    char mPad14[4];          // 0x14 unmodeled candidate result
    int mUnk18;              // 0x18 result value tested against 1
    int mUnk1C;              // 0x1C result value tested against 1
    int mUnk20;              // 0x20 result value reset before reconsidering the catch
    cPlayer* mFielder;       // 0x24 0 until a player object is assigned
    char mPad28[4];          // 0x28 unmodeled candidate result
    COORD3 mCatchPoint;      // 0x2C in inches, gNoCoords when unset
};

// Up to three catch candidates and the index of the one the live-play AI is considering.
// The name is ours. In progress: the rest of the collection's state is unmodeled.
class cCatchCandidates {
public:
    void ClearUnk20();
    cPlayer* GetFielder();
    COORD3 GetCatchPoint();
    int GetFielderSlot();
    int GetNextFielderSlot();
    int GetUnk4();
    int GetUnk10();
    float GetUnk8();
    int GetUnk18();
    int GetUnk1C();
    int GetUnk20();

private:
    char mPad0[4];               // 0x00 unmodeled collection state
    int mCount;                  // 0x04 number of current candidates
    int mCurrent;                // 0x08 index of the chosen candidate
    CatchCandidate mEntries[3];  // 0x0C
};

#endif
