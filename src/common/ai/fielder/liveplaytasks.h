#ifndef LIVEPLAYTASKS_H
#define LIVEPLAYTASKS_H

#include "realcore/realmath.h"

class cPlayer;

// One candidate for fielding a live ball. The name is ours.
// In progress: the meanings of some result fields are unknown.
struct CatchCandidate {
    void Reset();

    int mFielderSlot;        // 0x00 -1 if there is no candidate
    int mUnk4;               // 0x04 candidate category
    float mUnk8;             // 0x08 result compared against a fielding threshold
    int mUnkC;               // 0x0C candidate result cleared on reset
    int mUnk10;              // 0x10 result value tested against 1
    int mUnk14;              // 0x14 candidate result cleared on reset
    int mUnk18;              // 0x18 result value tested against 1
    int mUnk1C;              // 0x1C result value tested against 1
    int mUnk20;              // 0x20 result value reset before reconsidering the catch
    cPlayer* mFielder;       // 0x24 0 until a player object is assigned
    int mUnk28;              // 0x28 candidate field cleared to -1 on reset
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

// Four slot-indexed player assignments. In progress: original type name is unknown.
struct BaseFielderAssignments {
    void Clear(int base);
    void Reset();
    int FindLastAssignedBase(int slot);

    int mSlots[4];               // 0x00 -1 for an unassigned base
};

// One fielder or base in a live-play ranking. The primary score depends on the sort's caller.
struct LivePlayRank {
    int mSlot;                   // 0x00 player or base slot
    float mScore;                // 0x04 primary sort value
    float mDistance;             // 0x08 distance used to break ties
};

// One base ranked by the discrete result of evaluating a play.
struct LivePlayBaseRank {
    int mBase;                   // 0x00 base index
    int mRank;                   // 0x04 ranking from the play evaluation
};

// Prefix of the two-slot task state. In progress: the dispatch pointer and tail are unmodeled.
struct TaskSlotPair {
    void SetSlot(int index, int slot);
    void Reset();

    int mUnk0;                   // 0x00 cleared by the pair reset
    int mSlots[2];               // 0x04 -1 for an empty entry
};

#endif
