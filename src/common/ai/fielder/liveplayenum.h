#ifndef LIVEPLAYENUM_H
#define LIVEPLAYENUM_H

class cLivePlayAI;
class cPlayer;

// Selects live-play action codes from the fielding state. In progress: only the leading pointer
// has been identified. The type name follows the observed selection calls.
class FielderPlaySelection {
public:
    int FindQualifyingSavedRunner();
    int FindLastEligibleRunnerSlot();
    int ChooseMode3Action();
    int ChooseMode4Action();
    void EvaluateNoOutsPlay(int mode);
    bool HasRunnerForTest(int mode);
    bool HasRunnerForBaseTest(int mode, int base, cPlayer** selected);
    int CountRunnersForTest(int mode);
    int MatchesRunnerTest(int mode, cPlayer* player);
    cPlayer* FindLeadingRunnerWithoutBaseCommand();
    int FindLeadingRunnerDestination(cPlayer** selected);

protected:
    cLivePlayAI* mLivePlay; // 0x00 live play shared with the private fielder AI
};

#endif
