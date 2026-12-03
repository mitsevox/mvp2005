#ifndef LIVEPLAYENUM_H
#define LIVEPLAYENUM_H

class cLivePlayAI;

// Selects live-play action codes from the fielding state. In progress: only the leading pointer
// has been identified. The type name follows the observed selection calls.
class FielderPlaySelection {
public:
    int FindLastEligibleRunnerSlot();
    int ChooseMode3Action();
    int ChooseMode4Action();

private:
    cLivePlayAI* mPlay; // 0x00 live play shared with the private fielder AI
};

#endif
