#ifndef BULLPENAI_H
#define BULLPENAI_H

#include "common/ai/general/aibase.h"
#include "realcore/realmath.h"

class cAIManager;
class cBallActor;
class cPlayer;
class cPlayerAction;
class cTPScene;

// One pitcher/catcher pairing in the bullpen AI. In progress: its name is inferred from
// the five 0x48-byte records constructed by cBullpenAI; only the fields used here are known.
class cBullpenPair {
public:
    // The stages of one warm-up pitch.
    enum eState {
        WARMUP_IDLE,       // nobody to warm up
        WARMUP_GET_READY,  // until the pitcher stands at their spot with the ball
        WARMUP_WAIT,       // a moment before the pitch
        WARMUP_PITCH,      // until the catcher has the ball
        WARMUP_CAUGHT,
        WARMUP_RETURN      // until the pitcher has it back
    };

    // Starts without any actors or pending pitch.
    cBullpenPair()
        : mState(WARMUP_IDLE), mTimer(-1.0f), mScene(0), mPitcher(0), mCatcher(0), mBall(0) {}
    void Reset();
    void ClearPlayers();
    void ClearCatcher();
    void SetCatcher(cPlayer* catcher);
    void SetPitcher(cPlayer* pitcher);
    void SetCatcherIfPresent(cPlayer* catcher);
    void AssignPlayers(cPlayer* pitcher, cPlayer* catcher, int placePitcher);
    void StartPitcher(cPlayer* pitcher, int placePitcher);
    void PreparePitcher(int placePitcher);
    void PrepareCatcher();
    bool CanBeginPitch();
    void AdvancePitch();
    void QueuePitch();
    void QueueReturnThrow();
    void OnBallEvent(cBallActor* ball);
    void ClearPitcher();
    void SetState(int state);
    void ClearPlayerActions(cPlayer* player);
    void PrepareCatch();
    void PrepareReturnCatch();
    void SetUpSpots();
    void PrepareWalkToMound(cPlayerAction* walk);
    void SendPitcherToMound();
    void PlanReturnCatch(COORD3* point, float* time);
    void PlanReturnThrow(COORD3* point, float* time);

    // Whether this slot has a pitcher assigned to warm up.
    bool HasPitcher() const { return mPitcher != 0; }
    // Tells the pair which scene its players and ball are in.
    void SetScene(cTPScene* scene) { mScene = scene; }
    // The actor using this pair's pitching position.
    cPlayer* GetPitcher() const { return mPitcher; }

    int mState;                 // 0x00 an eState
    float mTimer;               // 0x04 seconds the state has left, -1 for none
    cTPScene* mScene;           // 0x08 scene owning the pairing
    cPlayer* mPitcher;          // 0x0C throws the bullpen pitch
    COORD3 mMound;              // 0x10 where the pitcher throws from
    COORD3 mPlate;              // 0x1C the plate they throw over
    COORD3 mPitchDirection;     // 0x28 from the mound to the plate, along the ground
    COORD3 mCatcherSpot;        // 0x34 where the catcher crouches, behind the plate
    cPlayer* mCatcher;          // 0x40 receives the bullpen pitch
    cBallActor* mBall;          // 0x44 the ball being thrown between the two players
};

// In progress: the bullpen AI has the layout established by the constructor at 0x80176654.
// The class name comes from the retail bullpenai.cpp path and the 0x8065FCF0 vtable family.
class cBullpenAI : public cAIBase {
public:
    // The home side's pairs are the first two and the visitors' the next two.
    enum { FIELD_PAIR = 4, NUM_PAIRS };

    cBullpenAI(cAIManager* manager, cTPScene* scene);
    void EnterGame();
    virtual ~cBullpenAI();

    void Reset();
    void ClearFieldPair();
    void ClearFieldPairForPlay();
    void SetUpHomeFieldPair();
    void SetUpFieldPair();
    void SetUp();
    void Update();
    void AdvancePitcherCounters();
    void RefreshPitchers();
    void RefreshPitchersForSide(int side);
    void AssignPitcher(cPlayer* pitcher, int pairIndex);
    void ResetForPlay();
    void ResetPairs();
    void OnBallEvent(cBallActor* ball);
    void UpdateSecondary();
    bool HasPitcher(int side);
    int CountPitchers(int side);
    cPlayer* GetFirstPitcher(int side);
    bool IsSecondPitcher(cPlayer* player);

    cAIManager* mManager;      // 0x04 provides the assigned warm-up pitchers
    cTPScene* mScene;          // 0x08 owns the players and pitching pairs
    cBullpenPair mPairs[NUM_PAIRS]; // 0x0C two pairs per side followed by the field's pair
    unsigned int mFrames;      // 0x174 how many frames the bullpens have run

    // The same in seconds: the clock that the warm-up throws are timed by.
    float GetTime() const { return mFrames * (1.0f / 60.0f); }
};

#endif
