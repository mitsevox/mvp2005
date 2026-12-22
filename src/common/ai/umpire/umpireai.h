#ifndef UMPIREAI_H
#define UMPIREAI_H

#include "common/ai/general/aibase.h"
#include "realcore/realmath.h"

class cAIManager;
class cBallActor;
class cBlownCallTunables;
class cPlayer;
class cTPScene;
class cUmpire;
class cUmpireAI;

// In progress: the pitching and ball-call state allocated by the umpire AI's constructor.
class cUmpireDecision {
public:
    cUmpireDecision(cTPScene* scene, cUmpireAI* umpire);
    void Reset();
    bool IsBallCallTimerExpired();
    bool IsBallCallTimerRunning();
    bool IsRulingStateFour();
    bool IsRulingStateTwo();
    void UseLiveBallRuling(cBallActor* ball);
    void CheckPitcherAfterHitByPitch(cPlayer* batter);
    void SignalDecisionCue();
    void CheckUnruledLiveBall(cBallActor* ball);
    void ResolveAttachedFielderPlay();
    void RuleDeadBall();
    void Unk801B9EC0();
    bool IsBallInFairTerritory(cBallActor* ball);

    int mBallRuling;           // 0x00 -1 until the umpire has ruled on the ball in play
    cTPScene* mScene;          // 0x04 the scene in which the decision is made
    cUmpireAI* mUmpire;        // 0x08 the AI role that owns this state
    int mDecisionPhase;       // 0x0C phase accompanying the saved call
    int mUnk10;               // 0x10 additional pitch state, reset to zero
    int mUnk14;               // 0x14 additional pitch state, reset to zero
    int mPitchBounced;        // 0x18 tracks event 0xB, surface 3, during a pitch
    int mCatcherMissedPitch;  // 0x1C tracks the fielding callback before the take-pitch ruling
    int mUnk20;               // 0x20 decision flag cleared on reset
    float mBallCallTimer;     // 0x24 seconds until the ball call is due
    int mRulingState;         // 0x28 distinguishes phases that need different ball handling
    int mPlayEndCode;         // 0x2C why play has ended, or 6 while there is no end code
    int mUnk30;               // 0x30 flag set before decision event 0x3C
};

// The umpire cues use the scene's umpire actors for their base assignments.
class cUmpireSignals {
public:
    cUmpireSignals(cTPScene* scene, cUmpireAI* umpire);
    ~cUmpireSignals();
    void SignalHitByPitch();
    void SignalStrike(int alternateCue);
    void SignalBall();
    void SignalDroppedThirdStrike();
    void SignalStrikeout(int alternateCue);
    void SignalWalk();
    void SignalFoulOut();
    void SignalOutAtBall(cBallActor* ball);
    void SignalOverWallRulingZero(cBallActor* ball);
    void SignalOverWallRulingOne(cBallActor* ball);
    void SignalOverWallRulingTwo(cBallActor* ball);

private:
    cUmpire* GetUmpireForBase(int base);
    cUmpire* FindNearestUmpire(COORD3 position);

    cTPScene* mScene;          // 0x00 supplies the umpire actors
    cUmpireAI* mUmpire;        // 0x04 back reference to the umpire AI
};

// In progress: the AI manager's umpire role, with its two owned umpire helpers.
class cUmpireAI : public cAIBase {
public:
    cUmpireAI(cAIManager* manager, cTPScene* scene);
    void EnterGame();
    virtual ~cUmpireAI();

    void Reset();
    void ResetForGame();
    void UseLiveBallStateFour();
    void StartWindup();
    void OnPitchBounce();
    void OnBatterStartsRunning();
    void OnCatcherMissedPitch();
    void SetPlayEndCode(int code);
    bool HasBallRuling();
    bool HasDeadBallRuling();
    void OnBatterChargesMound();
    void OnBallPutInPlay();
    void BeginLiveBall(cBallActor* ball);
    void SignalDroppedThirdStrike(cBallActor* ball);
    void ClearBlownCall();
    bool IsBallCallTimerExpired();
    bool IsBallCallTimerRunning();
    bool IsRulingStateFour();
    bool IsRulingStateTwo();
    bool HasBallPutInPlayOrAwardedBase();
    int GetBallPutInPlay();
    int GetBatterAwardedFirst();
    // Whether the umpire got the last pitch wrong.
    int GetBlownCall() const { return mBlownCall; }
    int HasPitchBounced();
    int HasCatcherMissedPitch();
    int GetPlayEndCode();
    int GetBlownCall() { return mBlownCall; }
    // The phase saved with the umpire's last call.
    int GetDecisionPhase();
    bool HasCallOrBallBeyondPlate(cBallActor* ball);
    void ResolveBaseOut(int base, cPlayer* fielder);
    void Unk801BCFA8(int base, cPlayer* fielder);

    void UpdateBattedBallTracking();
    void UpdateFieldUmpires();
    void UpdateLivePlayTracking();
    void StopPlateUmpireTracking();
    void RecordBaseCall(cPlayer* player, int base);
    void RecordBaseArrival(cPlayer* player, int base);

private:
    void ClearTeamPitchFlags();

    struct BaseCall {
        cPlayer* mPlayer;
        int mCallCode;
        float mTime;
    };

    char mPad4[0x4];            // 0x04 pitch-taking state, original declaration unresolved
    cUmpireDecision* mDecision; // 0x08 owned pitching and ball-call state
    cUmpireSignals* mSignals;   // 0x0C owned umpire actor cues
    cAIManager* mManager;       // 0x10 the AI manager that owns this role
    cTPScene* mScene;           // 0x14 the scene that owns the ball and players
    int mUnk18;                 // 0x18 reset state, original purpose unresolved
    int mBallPutInPlay;         // 0x1C the ball-in-play notification has run
    int mBatterAwardedFirst;    // 0x20 set when the batter is advanced without a hit
    int mBlownCall;             // 0x24 forced reversal of the pitch-location judgment
    float mStrikeZoneTop;       // 0x28 pitch target height upper bound
    float mStrikeZoneBottom;    // 0x2C pitch target height lower bound
    float mStrikeZoneLeft;      // 0x30 pitch target lateral lower bound
    float mStrikeZoneRight;     // 0x34 pitch target lateral upper bound
    BaseCall mBaseCalls[4];    // 0x38 latest play and scene time for each base
    cBlownCallTunables* mBlownCallTunables; // 0x68 blown-call settings for the umpire
};

#endif
