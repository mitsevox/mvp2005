#ifndef LIVEPLAYENUM_H
#define LIVEPLAYENUM_H

#include "common/ai/fielder/liveplaydata.h"

// Selects live-play action codes from the fielding state. The name is ours.
class FielderPlaySelection : public virtual cLivePlayData {
public:
    FielderPlaySelection() {}
    virtual ~FielderPlaySelection() {}

    int FindQualifyingSavedRunner();
    int FindLastEligibleRunnerSlot();
    int ChooseMode3Action();
    int ChooseMode4Action();
    void EvaluateNoOutsPlay(int mode);
    int HasRunnerForTest(int mode);
    bool HasRunnerForBaseTest(int mode, int base, cPlayer** selected);
    int CountRunnersForTest(int mode);
    int MatchesRunnerTest(int mode, cPlayer* player);
    cPlayer* FindLeadingRunnerWithoutBaseCommand();
    int FindLeadingRunnerDestination(cPlayer** selected);
};

#endif
