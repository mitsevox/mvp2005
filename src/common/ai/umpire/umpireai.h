#ifndef UMPIREAI_H
#define UMPIREAI_H

#include "common/ai/general/aibase.h"
#include "common/ai/general/gameevent.h"
#include "realcore/realmath.h"

class cAIManager;
class cBallActor;
class cBlownCallTunables;
class cPlayer;
class cTPScene;
class cThrowEvent;
class cUmpire;
class cUmpireAI;
struct TimelineEvent;

// Whether the ball is fair, or foul or dead for another reason.
enum eBallRuling {
    RULING_NONE = -1,
    RULING_LIVE = 0,
    RULING_DEAD = 1
};

// How far the play has got.
enum ePlayPhase {
    PLAY_PHASE_BEFORE = 0,
    PLAY_PHASE_LIVE = 1,
    PLAY_PHASE_OVER = 2
};

// What the play began with.
enum eRulingState {
    RULING_STATE_NONE = 0,
    RULING_STATE_BATTED_BALL = 1,
    RULING_STATE_HIT_BATTER = 2,
    RULING_STATE_PITCH = 3,         // that nobody hit
    RULING_STATE_PICKOFF = 4
};

// The umpire's judgments about the ball and the players, and when the play ends.
class cUmpireDecision {
public:
    cUmpireDecision(cTPScene* scene, cUmpireAI* umpire);
    void Reset();
    bool IsBallCallTimerExpired();
    bool IsBallCallTimerRunning();
    bool IsPickoff();
    bool IsHitBatter();
    void UseLiveBallRuling(cBallActor* ball);
    void CheckPitcherAfterHitByPitch(cPlayer* batter);
    void WarnTeams();
    void CheckUnruledLiveBall(cBallActor* ball);
    void ResolveAttachedFielderPlay();
    void RuleDeadBall(cBallActor* ball);
    bool IsBallInFairTerritory(cBallActor* ball);

    void StartInfieldFlyCheck(cBallActor* ball);
    void CheckInfieldFly();
    int CanReplace(cPlayer* player);
    void ConsiderWarning(cPlayer* pitcher, cPlayer* batter);
    void ConsiderEjection(cPlayer* pitcher, cPlayer* batter);
    bool LooksLikeRevenge();
    bool HasTwoStrikes();
    void OnBatterChargesMound();
    void Eject(cPlayer* player);
    int EndArgument(int side, float heat, TimelineEvent* call);
    void EjectManager(int side);
    void UpdateEndPlayTimer();
    void RuleFairOrFoul(cBallActor* ball, int settled, int hasPosition, COORD3 at);
    void CallFoul(cBallActor* ball, int caught);
    void SettleRuns();

    int mBallRuling;           // 0x00 an eBallRuling
    cTPScene* mScene;          // 0x04 the scene in which the decision is made
    cUmpireAI* mUmpire;        // 0x08 the AI role that owns this state
    int mDecisionPhase;       // 0x0C an ePlayPhase
    int mUnk10;               // 0x10 unknown use: 1 after a home run by the home team
    int mMayBeInfieldFly;     // 0x14 the batted ball can still be an infield fly
    int mPitchBounced;        // 0x18 tracks event 0xB, surface 3, during a pitch
    int mCatcherMissedPitch;  // 0x1C tracks the fielding callback before the take-pitch ruling
    int mOwnZoneCall;         // 0x20 the umpire's own strike zone has changed the call
    float mBallCallTimer;     // 0x24 seconds until the play ends
    int mRulingState;         // 0x28 an eRulingState
    int mPlayEndCode;         // 0x2C an ePlayEnd
    int mTeamsWarned;         // 0x30 both teams have been warned about hitting batters
};

// The umpire cues use the scene's umpire actors for their base assignments.
class cUmpireSignals {
public:
    cUmpireSignals(cTPScene* scene, cUmpireAI* umpire);
    ~cUmpireSignals();
    void SignalHitByPitch();
    void SignalStrike(int swung);
    void SignalBall();
    void SignalDroppedThirdStrike();
    void SignalStrikeout(int swung);
    void SignalWalk();
    void SignalFoulOut();
    void SignalOutAtBall(cBallActor* ball);
    void SignalHomeRun(cBallActor* ball);
    void SignalGroundRuleDouble(cBallActor* ball);
    void SignalThrownAway(cBallActor* ball);
    void SignalBaseCall(cPlayer* runner, int base, int isOut);
    void SignalTagCall(cPlayer* runner, int isOut);
    void SignalFoul(cBallActor* ball);

private:
    cUmpire* GetUmpireForBase(int base);
    cUmpire* FindNearestUmpire(COORD3 position);

    cTPScene* mScene;          // 0x00 supplies the umpire actors
    cUmpireAI* mUmpire;        // 0x04 back reference to the umpire AI
};

// The umpires' part of the AI: it makes every call of the game, and has the umpires on the field
// show it.
class cUmpireAI : public cAIBase {
public:
    cUmpireAI(cAIManager* manager, cTPScene* scene);
    void EnterGame();
    virtual ~cUmpireAI();

    void Reset();
    void ResetForGame();
    void OnPickoffThrow();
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
    bool IsPickoff();
    bool IsHitBatter();
    bool HasBallPutInPlayOrAwardedBase();
    int GetBallPutInPlay();
    int GetBatterAwardedFirst();
    // Whether the umpire got the last pitch wrong.
    int GetBlownCall() const { return mBlownCall; }
    int HasPitchBounced();
    int HasCatcherMissedPitch();
    int GetPlayEndCode();
    // Whether the umpire has stopped the play, for one of ePlayEnd.
    bool HasPlayEnded()
    {
        return GetPlayEndCode() != PLAY_END_NONE;
    }
    int GetBlownCall() { return mBlownCall; }
    // The phase saved with the umpire's last call.
    int GetDecisionPhase();
    bool HasCallOrBallBeyondPlate(cBallActor* ball);
    void ResolveBaseOut(int base, cPlayer* fielder);

    // Runs the calls for a frame.
    void Update();
    void OnBatterChange();
    void StartPlay();
    void FinishPlay();
    void EndHalfInning();
    int EndArgument(int side, float heat, TimelineEvent* call);
    void OnThrow(const cThrowEvent* event);
    void OnFieldingEvent();

    // The calls on a pitch.
    void JudgePitch(int stealing);
    void CallStrike(cBallActor* ball);
    void CallBall(cBallActor* ball);
    void CallHitByPitch(cPlayer* batter);
    void WalkBatter(int hitByPitch, int intentional);

    // The calls on the ball in play.
    void OnBallPlayEvent(int event, cBallActor* ball, cPlayer* player, int detail);
    void OnBallHitBallpark(cBallActor* ball, int kind, const COORD3& position);
    void OnBallLeftField(cBallActor* ball);
    void CallOverWall(cBallActor* ball, int playEnd, int unk0C, int grandSlam);
    int OnBallCaught(cBallActor* ball, cPlayer* fielder, int* base);

    // The calls on the runners.
    int PutOut(cPlayer* runner, cPlayer* fielder, int kind, int force);
    int GetTouchedBase(cPlayer* player);
    void RuleBaseOut(int base, cPlayer* fielder);
    void RuleTagOut(cPlayer* fielder, cPlayer* runner);

    void UpdateBattedBallTracking();
    void UpdateFieldUmpires();
    void UpdateLivePlayTracking();
    void StopPlateUmpireTracking();
    void RecordBaseCall(cPlayer* player, int base);
    void RecordBaseArrival(cPlayer* player, int base);

    // The strike zone that this umpire calls by.
    float GetStrikeZoneTop() const { return mStrikeZoneTop; }
    float GetStrikeZoneBottom() const { return mStrikeZoneBottom; }
    float GetStrikeZoneLeft() const { return mStrikeZoneLeft; }
    float GetStrikeZoneRight() const { return mStrikeZoneRight; }

private:
    friend class cUmpireDecision;

    void ClearTeamPitchFlags();
    void RollBlownCall(int stealing, int isStrike);
    void JudgeLocation(int* isStrike);
    void WatchSteal();
    void CallHitByBattedBall(cPlayer* runner);
    void AwardHomeRun();
    void AwardGroundRuleDouble();
    void AwardThrowError();
    void UpdateRunner(cPlayer* runner);
    void CheckPassedRunners();
    void CheckTag(cPlayer* runner);
    void MeasureLateRunner(cPlayer* runner, int base);
    void MeasureLateTag(cPlayer* runner, int base);
    void MeasureLateThrow(int base);

    enum eBaseCall {
        BASE_CALL_NONE = -1,
        BASE_CALL_OUT = 0,
        BASE_CALL_SAFE_FORCED = 1,  // a runner who was forced to the base
        BASE_CALL_SAFE = 2
    };

    // The last call at a base.
    struct BaseCall {
        bool IsSet() const { return mCallCode != BASE_CALL_NONE; }
        void Set(cPlayer* player, int callCode, float time) {
            mPlayer = player;
            mCallCode = callCode;
            mTime = time;
        }
        void Clear() {
            mPlayer = 0;
            mCallCode = BASE_CALL_NONE;
            mTime = 0.0f;
        }

        cPlayer* mPlayer;
        int mCallCode;  // an eBaseCall
        float mTime;
    };

    int mStealing;              // 0x04 a runner is stealing on the pitch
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

// Whether a point is on the foul side of either line from home plate.
bool IsOutsideFoulLines(const COORD3& position);

#endif
