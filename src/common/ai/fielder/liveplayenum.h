#ifndef LIVEPLAYENUM_H
#define LIVEPLAYENUM_H

#include "common/ai/fielder/liveplaydata.h"

// Selects live-play action codes from the fielding state. The name is ours.
class FielderPlaySelection : public virtual cLivePlayData {
public:
    FielderPlaySelection() {}
    virtual ~FielderPlaySelection() {}

    int HasRunnerForTest(int mode);
    bool HasRunnerForBaseTest(int mode, int base, cPlayer** selected);
    bool HasBaseForRunnerTest(int mode, cPlayer* runner, int* base);
    int MatchesRunnerBaseTest(int mode, cPlayer* runner, int base);
    int IsRunnerNearBase(cPlayer* runner, int base);
    bool FindClosestRunnerInTime(float time, int base, cPlayer** closest, float* arrival);
    int CountRunnersForTest(int mode);
    int MatchesRunnerTest(int mode, cPlayer* player);
    cPlayer* FindLeadingRunnerWithoutBaseCommand();
    int FindLeadingRunnerDestination(cPlayer** selected);
};

// The plays that liveplayenum.cpp is named for, as a list that grows. Nothing in the game makes one
// any more: only its destructor and Clear are left. The name is ours, after the file. In progress:
// what a play held is unknown.
class LivePlayEnum {
public:
    virtual ~LivePlayEnum() { Clear(); }
    void Clear();

    int* mPlays;    // 0x00 the plays, 0 for none
    int mCount;     // 0x04 cleared with them
    int mUnk8[3];   // 0x08 unknown
};

#endif
