#ifndef BULLPENAI_H
#define BULLPENAI_H

#include "common/ai/general/aibase.h"
#include "realcore/realmath.h"

class cAIManager;
class cBallActor;
class cPlayer;
class cTPScene;

// One pitcher/catcher pairing in the bullpen AI. In progress: its name is inferred from
// the five 0x48-byte records constructed by cBullpenAI; only the fields used here are known.
class cBullpenPair {
public:
    // Starts without any actors or pending pitch.
    cBullpenPair() : mState(0), mUnk4(-1.0f), mScene(0), mPitcher(0), mCatcher(0), mBall(0) {}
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
    void Unk80177C74(int state);
    void ClearPlayerActions(cPlayer* player);
    void Unk80178720();
    void Unk80178944();

    // Whether this slot has a pitcher assigned to warm up.
    bool HasPitcher() const { return mPitcher != 0; }
    // The actor using this pair's pitching position.
    cPlayer* GetPitcher() const { return mPitcher; }

    int mState;                 // 0x00 pitching sequence state
    float mUnk4;                // 0x04 timer initialized to -1
    cTPScene* mScene;           // 0x08 scene owning the pairing
    cPlayer* mPitcher;          // 0x0C throws the bullpen pitch
    COORD3 mUnk10;              // 0x10 point used by the bullpen sequence
    COORD3 mUnk1C;              // 0x1C point used by the bullpen sequence
    COORD3 mUnk28;              // 0x28 point used by the bullpen sequence
    COORD3 mUnk34;              // 0x34 point used by the bullpen sequence
    cPlayer* mCatcher;          // 0x40 receives the bullpen pitch
    cBallActor* mBall;          // 0x44 the ball being thrown between the two players
};

// In progress: the bullpen AI has the layout established by the constructor at 0x80176654.
// The class name comes from the retail bullpenai.cpp path and the 0x8065FCF0 vtable family.
class cBullpenAI : public cAIBase {
public:
    cBullpenAI(cAIManager* manager, cTPScene* scene);
    void EnterGame();
    virtual ~cBullpenAI();

    void Reset();
    void ClearFieldPair();
    void ClearFieldPairForPlay();
    void SetUpFieldPair();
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
    cBullpenPair mPairs[5];     // 0x0C two pairs per side followed by the field's pair
    unsigned int mThrowFrame;  // 0x174 the frame a warm-up throw counts from
};

#endif
