// Public fielding AI. The manager constructs it, and it forwards game events to its
// owned private AI. The name follows the private fielder source path and manager usage.
#ifndef FIELDERAI_H
#define FIELDERAI_H

#include "common/ai/general/aibase.h"
#include "realcore/realmath.h"

class cAIManager;
class cFielderAIPrivate;
class cBallActor;
class cGameEvent;
class cPlayer;
class cAIManager;
class cTPScene;

// What becomes of a pitch the batter lets by. The names are ours.
enum ePitchCatch {
    PITCH_CATCH_NONE = 10,          // no pitch has come yet
    PITCH_CATCH_HELD = 11,          // caught
    PITCH_CATCH_MISSED = 12,        // within reach, but it gets by
    PITCH_CATCH_HARMLESS = 13,      // it gets by with nobody on base and fewer than two strikes
    PITCH_CATCH_BLOCKED = 14,       // stopped in the dirt
    PITCH_CATCH_NOT_BLOCKED = 15,   // it gets by in the dirt
    PITCH_CATCH_OUT_OF_REACH = 16,  // it gets by too far away
    PITCH_CATCH_PITCHOUT = 17
};

// In progress: retail vtable 0x80660BF8. Only the owned private AI pointer is
// modeled here. Objects are supplied by the manager.
class cFielderAI : public cAIBase {
public:
    virtual void EnterGame();
    cFielderAI(cAIManager* manager, cTPScene* scene);
    virtual ~cFielderAI();

    void Reset();
    void Restart();
    void ResetForPlay();
    void ClearWindupState();
    void PreparePitch();
    void RefreshDefaultAssignments();
    void BeginMode4();
    void EnterMode7();
    void StartWindup();
    void EnterMode7Unless8(int);
    void EnterMode8UnlessRestricted(int event);
    void EnterMode8IfRequested(int first, int second);
    void StartBallInPlay(int);
    void OnBatterStartsRunning();
    void OnBallPutInPlay();
    void OnRunnerRemoved(cPlayer* runner, cPlayer* fielder, int reason);
    void OnBallDeflected(int event, cBallActor* ball, cPlayer* player);
    void OnEndOfPlay();
    void RestoreRecentFielderFlag();
    void EndHalfInning();
    void EndGame();
    void RefreshFielder(cPlayer* player);
    void RefreshRunnerChecksForPlayerEvent(cPlayer*, int, int);
    void OnFielderRosterChange(cPlayer*, cPlayer*);
    COORD3 GetCoverageJobSpot(cBallActor* ball, cPlayer* player, int job, int team, int context);
    float EstimateBallControlTime(COORD3* position);
    void EstimateFieldingTimesAtBase(int base, float* first, float* second, int slot);
    void GetPredictedBallControl(COORD3* position, float* time, int option);
    bool IsBallControlImminent();
    void ClearAssignmentsWithoutController();
    void ResetUnusedPickoffPlan();
    cPlayer* GetSelectedFielder();
    cPlayer* GetFirstPrimaryFielder();
    bool AllowsRunnerFieldingCheck();
    bool HasLivePlayState();
    bool PassesLivePlayModeCheck();
    bool HasBothLivePlayFlags();
    bool HasPickoffPlan();
    int GetMode();
    bool IsMode3_5Or6();
    float EstimatePickoffTime(int base);
    float GetFielderTimeLeft();
    int GetPitchCatch();
    bool KnowsFielderTime();
    bool PassesRunnerLivePlayCheck();
    float GetSelectedFielderTime();
    int GetTrackedFielderSlot();
    bool HasSceneFieldingSlot();
    bool IsLivePlaySceneState1();
    bool IsLivePlaySceneState2();
    COORD3 GetPredictedFielderPosition(int slot);
    float GetPredictedFielderArrivalTime(int slot);
    void RecordRecentFielder(cPlayer* player);
    void ForgetRecentFielders();
    void ReleaseThrow(cPlayer* player);
    void ForgetBaseTimes();
    void UpdateFielders();
    void OnGameEvent(int code, cGameEvent* event, int value);
    cTPScene* GetScene();
    float EstimateFielderTravelTime(cPlayer* fielder);
    cPlayer* FindBallFielder(COORD3* point, float* time);
    bool GetLiveBallCatchPoint(COORD3* position);
    // Supplies the cached point while its remaining time is positive.
    void FindFirstCatch(cPlayer** fielder, COORD3* point, float* time);
    bool GetTimedFieldingPoint(COORD3* point, float* secondsRemaining);
    bool CanReachFieldingPlay(cPlayer* fielder);
    COORD3 GetLivePlayCoveragePoint(cBallActor* ball, cPlayer* player, int base);
    float EstimateBallTransferTime(cBallActor* ball, cPlayer* fielder, int base,
                                   const COORD3& point, const COORD3* throwOffset,
                                   int hurry, int kind);
    bool HasTimelyFielderPrediction(int slot);
    void UpdateRunnerWatchForBallState(cPlayer* fielder, cBallActor* ball);
    void UpdateRunnerWatchNearBase(cPlayer* fielder, cBallActor* ball);
    void UpdateRunnerWatchForAction(cPlayer* fielder, cBallActor* ball);
    void UpdateRunnerWatchForFlight(cPlayer* fielder, cBallActor* ball);

    cFielderAIPrivate* GetPrivate() { return mPrivate; }

private:
    friend int ChooseStandPose(cPlayer* fielder, const COORD3&);
    friend class cDefStrategyMgr;

    cFielderAIPrivate* mPrivate;  // 0x04 owned fielding state
};

#endif
