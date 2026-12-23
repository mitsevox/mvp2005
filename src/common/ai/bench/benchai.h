#ifndef BENCHAI_H
#define BENCHAI_H

#include "common/ai/general/aibase.h"
#include "common/ai/general/stadium.h"

class cAIManager;
class cPlayer;
class cTPScene;
struct TimelineEvent;

// In progress: one of the two team records constructed at +0xC of the bench AI. The name
// is inferred from the use of this 0x94-byte record with one scene team per side.
class cBenchTeam {
public:
    enum { NUM_PLAYER_IDS = 25 };

    cBenchTeam();
    void Init(int side, cTPScene* scene);
    void Clear();
    void Reset();
    bool HasPlayerID(cPlayer* player);
    void BuildPlayerIDs();
    void AddPlayerID(int playerID);
    int GetBenchLimit();
    void RefreshPlayers();
    int CanSitOnBench(int playerID);
    int TakeArgument(TimelineEvent* call, float heat);
    void RefreshBench();
    void ResetForPlay();
    void RefreshForPitch();
    cPlayer* GetPlayer(unsigned int slot);
    void PlacePlayer(cPlayer* player);
    int FindPlayer(cPlayer* player);
    bool HasPlayer(cPlayer* player) { return FindPlayer(player) != -1; }

    // Someone else takes the manager's place the next time that the manager is put on the bench.
    void ReplaceManager() { mReplaceManager = 1; }
    int IsManagerReplaced() { return mManagerReplaced; }

    cPlayer* mPlayers[NUM_BENCH_PLACES];  // 0x00 who sits in each place, the manager first
    int mPlayerIDs[NUM_PLAYER_IDS]; // 0x20 who may sit there, by roster identifier
    int mSide;             // 0x84 scene team index
    cTPScene* mScene;      // 0x88 scene supplying the roster and actors
    int mReplaceManager;   // 0x8C set by a script, until the next player is placed
    int mManagerReplaced;  // 0x90 the manager is gone: whoever sits in their place is nobody known
};

// The batter on deck of one side.
// Its name is ours and its 0xC-byte extent comes from the bench AI's constructor.
class cBenchPlayer {
public:
    cBenchPlayer();
    void Init(int side, cTPScene* scene);
    void Reset();
    void OnReset();
    void Assign(cPlayer* player);
    void Release();
    cPlayer* GetPlayer() { return mPlayer; }

    cPlayer* mPlayer;  // 0x00 waits on deck with the second bat, or 0
    int mSide;         // 0x04 scene team index
    cTPScene* mScene;  // 0x08 scene used to locate the actor's setup
};

// In progress: the bench AI, inferred from benchai.cpp, the 0x8065FBC8 role vtable and
// two independent per-side record arrays built by the constructor at 0x80178A98.
class cBenchAI : public cAIBase {
public:
    void EnterGame();
    cBenchAI(cAIManager* manager, cTPScene* scene);
    virtual ~cBenchAI();

    void RefreshBench();
    void OnBatterChange();
    void Restart();
    void ResetForPlay();
    void RefreshForPitch();
    void UpdateFrame();
    void DrawDebugText();
    int IsVisible();
    bool HasBenchPlayer(cPlayer* player);
    cPlayer* GetPlayer(unsigned int side, unsigned int slot);
    bool HasPlayerID(cPlayer* player);
    void PlacePlayer(cPlayer* player);
    void AssignOnDeckBatter(cPlayer* player);
    void ReleaseOnDeckBatter();
    cPlayer* GetOnDeckBatter();
    int ApplyArgumentRatingAdjustment(unsigned int side, float argumentValue,
                                      TimelineEvent* call);
    void ReplaceManager(int side);
    int IsManagerReplaced(int side);

    cAIManager* mManager;          // 0x04 the AI manager that owns this
    cTPScene* mScene;              // 0x08 scene supplying the batting side
    cBenchTeam mTeams[2];           // 0x0C one bench group per side
    cBenchPlayer mBenchPlayers[2];  // 0x134 one other role record per side
    int mEnabled;                  // 0x14C enables the roster/actor refresh callbacks
};

#endif
