#ifndef UMPIREAI_H
#define UMPIREAI_H

#include "common/ai/general/aibase.h"

class cAIManager;
class cBallActor;
class cBlownCallTunables;
class cPlayer;
class cScene;
class cUmpireAI;

// In progress: the pitching and ball-call state allocated by the umpire AI's constructor.
class cUmpireDecision {
public:
    cUmpireDecision(cScene* scene, cUmpireAI* umpire);
    void Reset();
    bool IsBallCallTimerExpired();
    bool IsBallCallTimerRunning();
    bool IsRulingStateFour();
    bool IsRulingStateTwo();
    void UseLiveBallRuling(cBallActor* ball);
    void Unk801B9EC0();
    bool IsBallInFairTerritory(cBallActor* ball);

    int mBallRuling;           // 0x00 -1 until the umpire has ruled on the ball in play
    char mPad4[0x8];           // 0x04 scene and owner pointers used by other decision routines
    int mDecisionPhase;       // 0x0C phase accompanying the saved call
    char mPad10[0x8];          // 0x10 additional pitch state, layout unresolved
    int mPitchBounced;        // 0x18 tracks event 0xB, surface 3, during a pitch
    int mCatcherMissedPitch;  // 0x1C tracks the fielding callback before the take-pitch ruling
    char mPad20[0x4];          // 0x20 pitch-call flag used by other decision routines
    float mBallCallTimer;     // 0x24 seconds until the ball call is due
    int mRulingState;         // 0x28 distinguishes phases that need different ball handling
    int mPlayEndCode;         // 0x2C why play has ended, or 6 while there is no end code
    char mPad30[0x4];          // 0x30 pitch warning state, original declaration unresolved
};

// The umpire cues use the scene's umpire actors for their base assignments.
class cUmpireSignals {
public:
    cUmpireSignals(cScene* scene, cUmpireAI* umpire);
    ~cUmpireSignals();

private:
    cScene* mScene;            // 0x00 supplies the umpire actors
    cUmpireAI* mUmpire;        // 0x04 back reference to the umpire AI
};

// In progress: the AI manager's umpire role, with its two owned umpire helpers.
class cUmpireAI : public cAIBase {
public:
    cUmpireAI(cAIManager* manager, cScene* scene);
    void Update();
    virtual ~cUmpireAI();

    void Reset();
    void ResetForGame();
    void Unk801BA4AC();
    void OnPitchBounce();
    void OnBatterStartsRunning();
    void OnCatcherMissedPitch();
    void SetPlayEndCode(int code);
    bool HasBallRuling();
    bool HasDeadBallRuling();
    void Unk801BB520();
    void OnBallPutInPlay();
    void ClearBlownCall();
    bool IsBallCallTimerExpired();
    bool IsBallCallTimerRunning();
    bool IsRulingStateFour();
    bool IsRulingStateTwo();
    bool HasBallPutInPlayOrAwardedBase();
    int GetBallPutInPlay();
    int GetBatterAwardedFirst();
    int HasPitchBounced();
    int HasCatcherMissedPitch();
    int GetPlayEndCode();
    void ResolveBaseOut(int base, cPlayer* fielder);
    void Unk801BCFA8(int base, cPlayer* fielder);

private:
    char mPad4[0x4];            // 0x04 pitch-taking state, original declaration unresolved
    cUmpireDecision* mDecision; // 0x08 owned pitching and ball-call state
    cUmpireSignals* mSignals;   // 0x0C owned umpire actor cues
    cAIManager* mManager;       // 0x10 the AI manager that owns this role
    cScene* mScene;             // 0x14 the scene that owns the ball and players
    int mUnk18;                 // 0x18 reset state, original purpose unresolved
    int mBallPutInPlay;         // 0x1C the ball-in-play notification has run
    int mBatterAwardedFirst;    // 0x20 set when the batter is advanced without a hit
    int mBlownCall;             // 0x24 forced reversal of the pitch-location judgment
    float mStrikeZoneTop;       // 0x28 pitch target height upper bound
    float mStrikeZoneBottom;    // 0x2C pitch target height lower bound
    float mStrikeZoneLeft;      // 0x30 pitch target lateral lower bound
    float mStrikeZoneRight;     // 0x34 pitch target lateral upper bound
    char mPad38[0x30];           // 0x38 four 0xC-byte base-call records, layout unresolved
    cBlownCallTunables* mBlownCallTunables; // 0x68 the BaseUmpire tuning record
};

#endif
