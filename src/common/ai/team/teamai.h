#ifndef TEAMAI_H
#define TEAMAI_H

#include "common/ai/general/aibase.h"
#include "gamelib/tunables.h"

class cAIManager;
class cPlayer;
class cTPScene;

// How good an idea a sacrifice bunt is.
enum eBuntOutlook {
    kBuntUnlikely,
    kBuntExpected,
    kBuntPossible
};

// The scene and manager shared by team AI roles. Layout follows the constructor and vtable at
// 0x801B5A44 and 0x8065FD38. The class name is inferred from its callers.
class cTeamAI : public cAIBase {
public:
    cTeamAI(cAIManager* manager, cTPScene* scene);
    virtual ~cTeamAI();

    // The scheduled innings after the current one.
    int GetScheduledInningsRemaining();
    // The same, less one when this side has no more turns in the field.
    int GetAdjustedInningsRemaining(int side, int endOfHalf);
    int GetFieldingSide();
    int GetOuts();
    // How many runs the side is ahead, negative when it trails. 3 is the side at bat and 4 the
    // side in the field.
    int GetLead(int side);
    // Whether the batter that GetOpposingBatter finds bats left-handed today.
    int IsOpposingBatterLeftHanded(int side);

protected:
    // Gets the other team's batter. Selector 2 always gets the live batter.
    cPlayer* GetOpposingBatter(int side);
    // Whether the batter is in a spot to bunt the runners over. Leaving either player out asks
    // about the live batter and the one after.
    int GetBuntOutlook(cPlayer* batter, cPlayer* next);
    bool CanPlayPosition(cPlayer* player, int position);
    bool CanPlayPrimaryPosition(cPlayer* player, int position);
    // The runs the side has scored in the current inning.
    int GetInningRuns(int side);
    // What the pitcher has given up in this game.
    int GetRunsAllowed(cPlayer* pitcher);
    unsigned int GetBasesAllowed(cPlayer* pitcher);
    // The runners on base against the side, 0 for the side at bat.
    int CountRunnersOnBase(int side);
    // Whether the score is further apart than this many runs, either way.
    int IsLeadBeyond(int side, int runs);
    // The runner who holds the base, or 0.
    cPlayer* GetRunnerOnBase(int base);

    cAIManager* mManager;  // 0x04 the AI manager coordinating the teams
    cTPScene* mScene;      // 0x08 the scene supplying players and game state
};

// The computer manager's chance to argue close or missed calls. Retail supplies the type name
// and registers the three float fields from the CPUArguments group at 0x801B64F4.
class cManagerArgumentTunables : public cTunables {
public:
    cManagerArgumentTunables();

    void Register();
    const char* GetName();
    unsigned int GetTypeId();
    cTunables* Create();
    // The arguments record has its own empty hook.
    void OnLoaded(unsigned int nameHash);
    static cManagerArgumentTunables* Get();

    void SetMinimumCloseCallTimeDelta(float seconds) { mMinimumCloseCallTimeDelta = seconds; }
    void SetProbabilityOnCloseCalls(float probability) { mProbabilityOnCloseCalls = probability; }

    float mMinimumCloseCallTimeDelta;
    float mProbabilityOnCloseCalls;
    float mProbabilityOnBlownCalls;
};

#endif
