#ifndef BENCHAI_H
#define BENCHAI_H

#include "common/ai/general/aibase.h"

class cPlayer;
class cScene;
// Argument state passed by the AI manager from its +0x3E8 record.
struct cManagerArgumentContext;

// In progress: one of the two team records constructed at +0xC of the bench AI. The name
// is inferred from the use of this 0x94-byte record with one scene team per side.
class cBenchTeam {
public:
    cBenchTeam();
    void Init(int side, cScene* scene);
    void Clear();
    void Reset();
    bool HasPlayerID(cPlayer* player);
    void BuildPlayerIDs();
    void AddPlayerID(int playerID);
    int GetBenchLimit();
    void RefreshPlayers();
    void RefreshBench();
    void ResetForPlay();
    void RefreshForPitch();
    cPlayer* GetPlayer(unsigned int slot);
    void PlacePlayer(cPlayer* player);
    int FindPlayer(cPlayer* player);

    // Latches the scene's request until placement consumes it.
    void RequestPlacementUpdate() { mUnk8C = 1; }
    // Carries a team event through to the role's animation setup.
    int GetPlacementFlag() { return mUnk90; }

    cPlayer* mPlayers[8];  // 0x00 bench actor slots; slot zero is assigned separately
    int mPlayerIDs[25];    // 0x20 roster identifiers considered for the bench
    int mSide;             // 0x84 scene team index
    cScene* mScene;        // 0x88 scene supplying the roster and actors
    int mUnk8C;            // 0x8C set by a scene request, purpose unresolved
    int mUnk90;            // 0x90 set from team state, purpose unresolved
};

// In progress: the second per-side record, with a current actor and the team/scene context.
// Its name is ours and its 0xC-byte extent comes from the bench AI's constructor.
class cBenchPlayer {
public:
    cBenchPlayer();
    void Init(int side, cScene* scene);
    void Reset();
    void OnReset();

    cPlayer* mPlayer;  // 0x00 the actor updated by the role-change handlers
    int mSide;         // 0x04 scene team index
    cScene* mScene;    // 0x08 scene used to locate the actor's setup
};

// In progress: the bench AI, inferred from benchai.cpp, the 0x8065FBC8 role vtable and
// two independent per-side record arrays built by the constructor at 0x80178A98.
class cBenchAI : public cAIBase {
public:
    void Update();
    virtual ~cBenchAI();

    void RefreshBench();
    void OnBatterChange();
    void Restart();
    void ResetForPlay();
    void RefreshForPitch();
    void UpdateFrame();
    bool HasBenchPlayer(cPlayer* player);
    cPlayer* GetPlayer(unsigned int side, unsigned int slot);
    bool HasPlayerID(cPlayer* player);
    void PlacePlayer(cPlayer* player);
    void AssignOnDeckBatter(cPlayer* player);
    void ReleaseOnDeckBatter();
    int ApplyArgumentRatingAdjustment(unsigned int side, float argumentValue,
                                      cManagerArgumentContext* context);
    void RequestPlacementUpdate(int side);
    int GetPlacementFlag(int side);

    char mPad4[4];                 // 0x04 AI manager link is unmodeled here
    cScene* mScene;                // 0x08 scene supplying the batting side
    cBenchTeam mTeams[2];           // 0x0C one bench group per side
    cBenchPlayer mBenchPlayers[2];  // 0x134 one other role record per side
    int mEnabled;                  // 0x14C enables the roster/actor refresh callbacks
};

#endif
