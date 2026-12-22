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

#endif
