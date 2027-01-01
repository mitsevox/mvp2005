// liveplayai.h: runs the fielders while the ball is in play. The header name is ours.
#ifndef LIVEPLAYAI_H
#define LIVEPLAYAI_H

#include "common/ai/fielder/defensivealignments.h"
#include "common/ai/fielder/liveplayenum.h"
#include "common/ai/fielder/liveplaydata.h"
#include "common/ai/fielder/liveplaytasks.h"
#include "common/ai/player/player.h"
#include "common/animation/movementgoal.h"

class cCameraView;
class cFielderAI;
class cFielderAIPrivate;
class cRunnerAI;
struct cFielderCommandSet;

// The heading of the way from one point to another.
static inline float HeadingTo(const COORD3& from, const COORD3& to)
{
    return atan2f(to.x - from.x, to.z - from.z);
}

// How far a throw goes wrong, in the words of the debug menu.
enum eThrowError {
    THROW_ERROR_NONE,
    THROW_ERROR_MINOR,
    THROW_ERROR_MAJOR,
    THROW_ERROR_EXTREME
};

// One step less wrong, down to none.
inline eThrowError& operator--(eThrowError& error)
{
    error = (eThrowError)(error - 1);
    error = MAX(error, THROW_ERROR_NONE);
    return error;
}

// What the user holds to make a fielder throw, and the throw meter that it fills.
struct cThrowControls {
    cThrowControls(cTPScene* scene);
    void Reset(cTPScene* scene);
    void ClearReleasedBaseControl();
    float GetPower() const { return mPower; }
    float GetGoal() const { return mGoal; }
    void SetPower(float value) { mPower = value; }
    void SetShowTime(float value) { mShowTime = value; }
    void SetGoal(float value) { mGoal = value; }
    void SetFullTime(float value) { mFullTime = value; }
    // Starts the throw meter of a fielder.
    void Start(cPlayer* fielder, int kind)
    {
        mControlledFielder = fielder;
        mUnk4 = kind;
        SetPower(0.0f);
        SetHeldTime(fielder, 0.0f);
    }
    void SetHeldTime(cPlayer*, float value) { mHeldTime = value; }

    cTPScene* mScene;            // 0x00 the scene that owns the defensive controller
    int mUnk4;                   // 0x04 word cleared on reset
    float mPower;                // 0x08 how far the throw meter is filled
    float mShowTime;             // 0x0C the seconds the meter stays after the throw
    float mGoal;                 // 0x10 where the good part of the meter begins
    float mFullTime;             // 0x14 the seconds it takes to fill the meter
    float mHeldTime;             // 0x18 the seconds the throw has been held
    int mLastBaseControl;        // 0x1C last base control index, -1 when released
    cPlayer* mControlledFielder; // 0x20 compared against the defending lineup
};

// The last two fielders who had the ball. The name is ours.
struct RecentFielders {
    RecentFielders() { Reset(); }
    virtual ~RecentFielders() {}
    void Reset()
    {
        mSlot = -1;
        mPreviousSlot = -1;
    }
    void Record(int slot)
    {
        if (slot != mSlot) {
            mPreviousSlot = mSlot;
            mSlot = slot;
        }
    }

    int mSlot;          // 0x00 -1 until a player is recorded
    int mPreviousSlot;  // 0x04 -1 until a second player is recorded
};

// Gives the fielders their options as a play begins. The name is ours.
class FieldingAssignmentOptions : public virtual cLivePlayData {
public:
    FieldingAssignmentOptions() {}
    virtual ~FieldingAssignmentOptions() {}

    void AddOption(int slot);
    void AddBuntOption(int slot);
    void AddCatchOption(int slot);
    void AddFoulOption(int slot);
    void EnableOptions(int mask);
    void Disable();
    void Begin();
    void ReportPlay(int play, const char* name);
    void RankOptions();
    AssignmentOption* SettleFirstOption();
    AssignmentOption* SettleNearTies();
    AssignmentOption* ChooseOption();
    void AssignOption(AssignmentOption* option);
    void AssignOthers(AssignmentOption* option);
    void AssignWaits();
    void OnOptionsSorted();
    void StartOptions();

    float GetScheduledTime() { return mScheduledTime; }
    void SetScheduledTime(float time) { mScheduledTime = time; }

    float mScheduledTime;  // 0x04 time updated when the option list is built
};

// Where and when a fielder can meet the ball. The name is ours.
struct BallMeetingPoint {
    BallMeetingPoint()
        : mPoint(gNoCoords), mTime(-1.0f), mMargin(-1.0f), mFound(0), mNearlyInTime(0),
          mNearlyInAir(0), mInAir(0) {}

    COORD3 mPoint;               // 0x00 in inches on the field
    float mTime;                 // 0x0C seconds from now
    float mMargin;               // 0x10 seconds the fielder has to spare, negative if late
    int mFound;                  // 0x14 1 once there is such a point
    int mNearlyInTime;           // 0x18 1 for a fielder less than a second late
    int mNearlyInAir;            // 0x1C 1 if a second quicker would catch it in the air
    int mInAir;                  // 0x20 1 if the ball has not come down by then
};

// Works out where and when each fielder meets the live ball. The name is ours.
class FieldingPredictor : public virtual cLivePlayData {
public:
    FieldingPredictor() {}
    virtual ~FieldingPredictor() {}

    void ResetPositions();
    void EvaluateNoOutsPlay(int mode);
    int FindUnassistedForce();
    int FindLastEligibleRunnerSlot();
    int ChooseMode4Action();
    void PredictBall();
    void RollReactionDelays();
    void PredictCatches();
    void RankByNearestPoint();
    void FindMeetingPoint(cBallActor* ball, cPlayer* fielder, const CatchWindows* windows,
                          BallMeetingPoint* meeting);
    void PredictPickups(int isNearHome, int ignoreUser);
    void UpdateEstimates(int option);
    bool ChoosePlay(cFielderCommandSet* commands);
    int ChooseHitPlay();
    int ChooseMode2Action();
    int GetHitDepth(int given, COORD3 point);
    int FindStealBase();
    int FindLeadingRunnerBase(int* occupied);
    int ChooseMode3Action();
    void ChooseOut(int, int again);
    int GetPlayPriority();
    bool IsWinningRun(int slot);
    void ChooseOutOrDoublePlay(int priority);
    void ChooseLastOut(int priority);
    void ChooseLikeliestOut();
    bool FindDoublePlay(OutPair* pair, int lenient);
    void ForecastRunners(int);
    void EstimateThrowTimes(int);
    void EstimateCoverTimes(int);
    void EstimateHolderRunTimes(int);
    void EstimateOutChances(int);
    float EstimateBallTime(int base, int* byRun, int* toPath);
    float EstimateNextThrowTime(int from, int to);
};

// Where and when a fielder picks up the ball. The name is ours.
struct PickupPlan {
    PickupPlan() : mTime(0.0f), mPace(kPaceSprint), mUnk14(3)
    {
        mPoint.x = 0.0f;
        mPoint.y = 0.0f;
        mPoint.z = 0.0f;
    }

    COORD3 mPoint;               // 0x00 in inches on the field
    float mTime;                 // 0x0C on the scene clock
    int mPace;                   // 0x10 an ePace, the task's mUnkC
    int mUnk14;                  // 0x14 passed on as the task's mUnk8
};

// The runner who is most in the way of a throw to a base. The name is ours.
struct RunnerInWay {
    RunnerInWay() : mRunner(0), mTestBase(-1), mBase(-1), mDistance(0.0f), mTurn(0.0f) {}

    cPlayer* mRunner;            // 0x00 0 when there is none
    int mTestBase;               // 0x04 the base HasBaseForRunnerTest gives for them, or -1
    int mBase;                   // 0x08 the base GetAdvanceBase gives for them
    float mDistance;             // 0x0C from the line of the throw, squared, in inches
    float mTurn;                 // 0x10 how many degrees the throw's way is turned from theirs
};

// A side of the line of a throw, as its receiver sees it who looks at the thrower.
enum eThrowSide {
    THROW_SIDE_NONE = 0,
    THROW_SIDE_LEFT = 1,
    THROW_SIDE_RIGHT = 2
};

// How far from the base a fielder stands to catch a throw.
enum eThrowStand {
    THROW_STAND_FRONT = 0,       // 30 inches toward the ball
    THROW_STAND_CLOSE = 1,       // 12 inches toward the ball
    THROW_STAND_BEHIND = 2       // 54 inches away from the ball
};

// On which side of a base a throw goes, and where its receiver stands. The name is ours.
struct ThrowSide {
    ThrowSide() : mSide(0), mStandSide(0), mStand(0) {}
    void SetSides(int side)
    {
        mStandSide = side;
        mSide = side;
    }
    void SetStand(int stand) { mStand = stand; }

    int mSide;                   // 0x00 an eThrowSide, the throw's
    int mStandSide;              // 0x04 an eThrowSide, the receiver's
    int mStand;                  // 0x08 an eThrowStand
};

// Where a fielder goes for a job at a base. The name is ours.
struct CoverageJobSpot {
    CoverageJobSpot() : mPoint(gZeroCoord3), mFrom(gZeroCoord3) {}

    COORD3 mPoint;               // 0x00 in inches on the field
    COORD3 mFrom;                // 0x0C from the base to where the ball is
    ThrowSide mSide;             // 0x18
};

// How long the fielders have had the play, and when the user may switch fielders. The name is ours.
struct FieldingTimes {
    void Reset()
    {
        mElapsed = 0.0f;
        mOutfieldSwitches = 0;
        mButtonWait = 0.0f;
        mNearestWait = 0.0f;
        mStickTime = 0.0f;
        mStickStart = 0.2f;
        mStickLength = 2.0f;
        mStickSwitches = 0;
        mUseOptions = 1;
    }

    float mElapsed;              // 0x00 seconds the play has run
    int mOutfieldSwitches;       // 0x04 times the game switched from an infielder out of view to
                                 //      an outfielder
    float mButtonWait;           // 0x08 seconds until the button may switch fielders
    float mNearestWait;          // 0x0C counts down in seconds; from 0.1 on the game looks for the
                                 //      nearest fielder
    float mStickTime;            // 0x10 seconds counted for the stick, as mElapsed
    float mStickStart;           // 0x14 when the stick may pick a fielder
    float mStickLength;          // 0x18 for how many seconds after that
    int mStickSwitches;          // 0x1C counts what ended that time: a push of the stick, or a ball
                                 //      about to pass close to the fielder
    int mUseOptions;             // 0x20 1 while the play's options give the fielder to switch to
};

// Which bases need somebody to cover them, going by where the runners are bound. The name is ours.
class BaseCoverNeeds {
public:
    BaseCoverNeeds(int mode, cFielderAI* fielderAI, cRunnerAI* runnerAI)
        : mMode(mode), mFielderAI(fielderAI), mRunnerAI(runnerAI)
    {
        Reset();
    }
    void Reset()
    {
        for (FieldBase base = BASE_FIRST; base < NUM_BASES; ++base)
            mBases[base].Reset();
    }
    void Find();
    void SetNeeded(int base, int needed) { mBases[base].mNeeded = needed; }

    struct Base {
        void Reset()
        {
            mNeeded = 0;
            mMayBeNeeded = 0;
            mRunner = 0;
        }

        int mNeeded;       // 0x0 1 if somebody has to cover the base
        int mMayBeNeeded;  // 0x4 1 if somebody may have to, for a runner who can go on to it
        cPlayer* mRunner;  // 0x8 the runner it is for
    };

    int mMode;              // 0x00 how the runners count, 0 or 1
    cFielderAI* mFielderAI; // 0x04
    cRunnerAI* mRunnerAI;   // 0x08
    Base mBases[NUM_BASES]; // 0x0C
};

// A player the camera shows. The name is ours.
struct PlayerInView {
    float mScore;      // 0x0 higher the farther the player is from the middle of the view
    cPlayer* mPlayer;  // 0x4
};

// The slot of the fielder the user would switch to, or -1.
extern int gNextUserFielder;
inline void SetNextUserFielder(int slot) { gNextUserFielder = slot; }

// The fielders' AI while the ball is in play. The class name follows EA's liveplayai.cpp, whose
// functions it covers. In progress: parts of its state are unmodeled.
class cLivePlayAI : public cDefensiveAlignments,
                    public FielderPlaySelection,
                    public FieldingAssignmentOptions,
                    public FieldingPredictor {
public:
    cLivePlayAI(cTPScene* scene);
    virtual ~cLivePlayAI() {}

    void Reset();
    float GetSelectedFielderTimeLeft();
    void ResetForRosterChange();
    void ResetAssignments();
    void UpdateRunnerChecksForTransition();
    void UpdateRunnerChecks();
    void ResetAssignmentOptions();
    void CoverCenterFieldSingleBasesEmpty();
    void CoverCenterFieldSingleFirst();
    void CoverCenterFieldSingleFirstAndThird();
    void CoverCenterFieldSingleSecondOrLoaded();
    void CoverRightFieldSingleBasesEmpty();
    void CoverRightFieldSingleFirst();
    void CoverRightFieldSingleSecondOrLoaded();
    void CoverRightFieldSingleThird();
    void CoverRightFieldSingleBasesLoaded();
    void CoverLeftFieldDoubleBasesEmpty();
    void CoverLeftFieldDoubleFirst();
    void CoverLeftFieldDoubleSecond();
    void CoverLeftFieldDoubleThird();
    void CoverLeftFieldDoubleSecondAndThird();
    void CoverLeftFieldDoubleWithRunners();
    void CoverLeftFieldLineDoubleBasesEmpty();
    void CoverRightFieldFoulDouble();
    void CoverLeftFieldFlyDoubleBasesEmpty();
    void CoverLeftFieldFlyDoubleFirst();
    void CoverLeftFieldFlyDoubleSecond();
    void CoverLeftFieldFlyDoubleThird();
    void CoverLeftFieldFlyDoubleSecondAndThird();
    void CoverRightFieldFlyDoubleBasesEmpty();
    void CoverRightFieldFlyDoubleFirst();
    void CoverRightFieldFlyDoubleSecond();
    void CoverRightFieldFlyDoubleThird();
    void CoverRightFieldFlyDoubleFirstAndThird();
    void CoverRightFieldFlyDoubleSecondAndThird();
    void CoverLeftFieldPopFly();
    void CoverLeftFieldPopFlyThird();
    void CoverCenterFieldPopFly();
    void CoverCenterFieldPopFlyAlternate();
    void CoverRightFieldPopFly();
    void CoverRightFieldPopFlyThird();
    void CoverOverWallLeft();
    void CoverOverWallRight();
    void DefaultPlayCoverage();
    void StandardPitchCoverage();
    void CoverLeftFieldSingleBasesEmpty();
    void CoverLeftFieldSingleFirst();
    void CoverLeftFieldSingleSecondOrLoaded();
    void CoverLeftFieldSingleSecondAndThird();
    void CoverLeftFieldLineDoubleWithRunners();
    void CoverLeftFieldFoulDouble();
    void CoverRightFieldDoubleBasesEmpty();
    void CoverRightFieldDoubleWithRunners();
    void CoverRightFieldLineDoubleBasesEmpty();
    void CoverRightFieldLineDoubleWithRunners();
    void WildPitchCoverage();
    void DroppedStrikeAtCatcherCoverage();
    void LooseDroppedStrikeCoverage();
    void SacrificeBuntFirstCoverage();
    void SacrificeBuntSecondPlayFirstCoverage();
    void SacrificeBuntSecondPlayThirdCoverage();
    void SacrificeBuntThirdCoverage();
    void CoverHomeStealFromCatcher();
    void CoverSecondStealFromCatcher();
    void CoverThirdStealFromCatcher();
    void CoverSecondStealFromPitcher();
    void CoverThirdStealFromPitcher();
    void CoverHomeStealFromPitcher();
    void CoverFirstBasePickoff();
    void CoverSecondBasePickoff();
    void CoverThirdBasePickoff();
    void CoverLeftFieldFoulSingle();
    void CoverRightFieldFoulSingle();
    void CoverRightFieldSingleFirstAndThird();
    void CoverLeftFieldPopFlyBasesEmpty();
    void CoverRightFieldPopFlyBasesEmpty();
    void RefreshFielderAssignments(int slot, int option);
    bool CheckMode7LivePlayState();
    bool IsTaskCategory17Through22(int category);
    bool ClearFielderBaseAssignment(int slot);
    bool ClearBothBaseAssignments(int slot);
    void GetFielderPrediction(int slot, COORD3* position, float* time);
    bool FirstTaskUsesSelectedCatchPoint(int slot);
    cPlayer* GetBallHolderOrThrower(cBallActor* ball);
    float FindBallHolder(cPlayer** holder, COORD3* position, int slot);
    bool StartRundown(cPlayer** runner);
    bool ShouldChaseRunner(cPlayer* holder, cPlayer* runner, int base);
    int FindNearestDefender(const COORD3& point, float* distance);
    void QueueTask25(int base, cPlayer* runner, const COORD3* point);
    int PickRelayMan(int base, int slot, int* relayBase);
    bool FindRelayMan(int base, int slot, float shortest, int* relaySlot, int anyDistance);
    void EstimateFieldingTimesAtBase(int base, float* first, float* second, int slot);
    float EstimateBallControlTime(COORD3* position);
    float EstimateFielderArrivalTime(cPlayer* player, const COORD3* point, int mode);
    float EstimateFielderTravelTime(cPlayer* fielder);
    float EstimateThrowRelease(cBallActor* ball, cPlayer* player, int base, const COORD3& target,
                               int hurry, int kind, COORD3* point, float* throwSpeed);
    float PredictThrowRelease(cBallActor* ball, cPlayer* player, const COORD3& target,
                              int animation, COORD3* point, float* throwSpeed);
    float ApproximateThrowRelease(cBallActor* ball, cPlayer* player, int base,
                                  const COORD3& target, int hurry, int kind, COORD3* point,
                                  float* throwSpeed, const COORD3* unused);
    float TabulateThrowRelease(cBallActor* ball, cPlayer* player, const COORD3& target,
                               int animation, COORD3* point, float* throwSpeed,
                               const COORD3* offset);
    float PredictBallTransferTime(cBallActor* ball, cPlayer* player, int base,
                                  const COORD3& target, int hurry, int kind);
    float PredictBallTransferTime(cBallActor* ball, cPlayer* player, const COORD3& target,
                                  int animation);
    float EstimateBallTransferTime(cBallActor* ball, cPlayer* player, int base,
                                   const COORD3& target, int hurry, int kind,
                                   const COORD3* offset);
    float EstimateBallTransferTime(cBallActor* ball, cPlayer* player, const COORD3& target,
                                   int animation, const COORD3* offset);
    float GetBaseTossTime(cPlayer* player, int base, COORD3* point, float* throwSpeed);
    float PredictPickoffTime(int base);
    float GetThrowTime(cBallActor* ball, cPlayer* player, const COORD3& from, const COORD3& to,
                       float* throwSpeed);
    float RateThrow(cPlayer* fielder, COORD3 target, int animation);
    int PredictCatch(cPlayer* thrower, cPlayer* fielder, int base, int play, int sides, int spot,
                     int miss, COORD3 point, COORD3 facing, float* time, COORD3* glove, int quick,
                     int unused);
    int ChooseThrowAnimation(cPlayer* player, COORD3 target, int base, int hurry, int kind);
    void PlanBaseCover(int slot, FielderTask* task);
    void PlanBaseBackup(int slot, FielderTask* task);
    void PredictBallControl(COORD3* point, float* time, int onTheWay);
    int ChooseCatchPlay(cPlayer* catcher, int base, cPlayer* runner, int animation,
                        float runnerTime, float ballTime);
    COORD3 GetThrowTarget(cPlayer* fielder, cPlayer* receiver, int base, int play, int* sides,
                          int kind);
    int PlanThrow(cPlayer* fielder, cPlayer* receiver, int base, int* animation, float* time,
                  int* sides, COORD3* catchPoint, COORD3* target, COORD3* facing, int kind);
    cPlayer* FindNearestOtherFielder(const COORD3& point, cPlayer** excluded, int count);
    void TrimOutfieldBackups();
    int ChooseFirstCatchSlot();
    bool CanReachFieldingPlay(cPlayer* fielder);
    bool GetLiveBallCatchPoint(COORD3* position);
    bool HasTimelyFielderPrediction(int slot);
    bool PassesControlledFielderCheck();
    void UpdateRunnerWatchForBallState(cPlayer* fielder, cBallActor* ball);
    void UpdateRunnerWatchNearBase(cPlayer* fielder, cBallActor* ball);
    void UpdateRunnerWatchForAction(cPlayer* fielder, cBallActor* ball);
    void UpdateRunnerWatchForFlight(cPlayer* fielder, cBallActor* ball);
    int UpdateLivePlay(cFielderCommandSet* commands);
    void OnBallDeflected(int event, cBallActor* ball, cPlayer* player);
    void ReplaceHurtFielder(cPlayer* fielder, int kind);
    void CreditOut(cPlayer* runner, cPlayer* fielder, int kind);
    bool HasPredictionMark();
    bool FindWayPastWall(const COORD3* from, const COORD3* to, COORD3* normal, COORD3* way);
    int CheckSlideIntoThrower(cPlayer* fielder);
    void RaiseThrowEvents(cPlayer* thrower, cPlayer* receiver, int severity, int bias);
    void EnterLivePlayState6(int, FielderTaskRecord*);
    void FieldBall();
    void CatchFly();
    void CatchComebacker();
    void FailToCatchBall();
    void ChaseHomeRun(int pace);
    void LeapAtWall();
    int GetSelectedFielderSlot();
    bool HasFieldingDisplayTimeExpired();
    float GetElapsedFieldingTime();
    // What the user does with the fielders' controls.
    cThrowControls* GetBaseControls() { return &mBaseControls; }
    void ClearRecentFielderSlots();
    // The slot of the last fielder who had the ball, or -1.
    int GetLastFielderSlot() const { return mRecentFielders.mSlot; }
    // The slot of the fielder who had the ball before the last one, or -1.
    int GetPreviousFielderSlot() const { return mRecentFielders.mPreviousSlot; }
    void RequestAssignmentReset();
    int GetTrackedFielderValue(int slot);
    int GetTrackedFielderSlot();
    int GetAlternateFielderSlot();
    void SetTrackedFielderSlot(int slot);
    void SetAlternateFielderSlot(int slot);
    void ClearTrackedFielderSlot(int slot);
    void ClearAlternateFielderSlot(int slot);
    int GetAdditionalFielderSlot();
    void SetAdditionalFielderSlot(int slot);
    void ClearAdditionalFielderSlot(int slot);
    void SetAdditionalFielderValue(int value);
    bool HasBothLivePlayFlags();
    void SetTrackedFielderValue(int value);
    void SetAlternateFielderValue(int value);
    void ReleaseThrow(cPlayer* fielder);
    void ForgetBaseTimes();
    COORD3 PredictThrowOrigin(cBallActor* ball, cPlayer* player, int base, float* time);
    COORD3 GetCoverageJobSpot(cBallActor* ball, cPlayer* player, int job, int team, int context);
    ThrowSide PlanThrowSide(cPlayer* thrower, cPlayer* player, cBallActor* ball,
                            const COORD3& from, int base, const COORD3& position, int steal,
                            int dodge);
    RunnerInWay FindRunnerInWay(int base, const COORD3& from, const COORD3& basePoint);
    ThrowSide ChooseThrowSide(cPlayer* thrower, cPlayer* player, int base, const COORD3& from,
                              const COORD3& basePoint, const COORD3& position,
                              const RunnerInWay& runner, int close, int dodge);
    bool IsBesideRunner(cPlayer* player, int base, const COORD3& from, const COORD3& basePoint,
                        const RunnerInWay& runner);
    CoverageJobSpot GetThrowSpot(cBallActor* ball, cPlayer* thrower, cPlayer* player, int base,
                                 int play, const COORD3& position, int kind, int dodge);
    bool GetTimedFieldingPoint(COORD3* point, float* secondsRemaining);
    bool IsBallControlImminent();
    void QueueFacingTaskIfReady(float time, int mode, const COORD3* point, int first,
                                int second);

protected:
    void SendAfterLooseBall(cBallActor* ball, cPlayer* fielder);
    bool PreparePlay(cFielderCommandSet* commands);
    void CheckPlayStart();
    bool StartLivePlay(cFielderCommandSet* commands);
    bool RestartLivePlay(cFielderCommandSet* commands);
    void AssignFirstTasks(cFielderCommandSet* commands);
    void CoverPlay(int play);
    void FillCommands(cFielderCommandSet* commands);
    void SetAssistTime(float time) { mAssistTime = time; }
    void SetWindDownTime(float time) { mWindDownTime = time; }
    void UpdateAssistTime();
    void PlayBall(int slot, int option);
    void StartPitcherTasks(int state);
    void EndPlayForThirdOut(int slot);
    cPlayer* GetBallPlayerFor(cBallActor* ball, cPlayer* player);
    bool RollSlideTakesOutThrower(cPlayer* fielder);
    bool IsPlayingAllOut(cPlayer* fielder, cBallActor* ball);
    bool CanPutOutAtBase(cPlayer* runner, int base);
    float FindNearestBaseLinePoint(int base, int nextBase, COORD3 point, COORD3* nearest);
    bool FindWallBetween(const COORD3* from, const COORD3* to, COORD3* normal, COORD3* hit,
                         float radius);
    bool AdjustStickMove(cPlayer* fielder, COORD3* move, float* push);
    COORD3 KeepOffBaseLines(const COORD3& point, const COORD3* from, float distance);
    COORD3 KeepOffBaseLine(int base, int nextBase, const COORD3* point, const COORD3* from,
                           float distance);
    int MayRetireRunnerAt(int base, int slot);
    int GetBasePathHeadings(int base, float* headings);
    void UpdatePlayTimeLimit();
    void ClearSelectedTasks(int clearCoverage, int);
    bool SwitchFielder(int slot, int assisted);
    bool UpdateFielderSwitch();
    int FindNearestFielder(int exceptSlot, int infielders, int check);
    void PredictBattedBall();
    void StartLivePlay3();
    void StartLivePlay2();
    void StartLivePlay4();
    void PredictBallInPlay();
    void AssignBaseCovers(int option);
    void AssignBaseCover(int base, int option);
    void FindBaseCover(int base);
    void ImproveBaseCover(int base, int slot);
    void FindRundownBackups(int from, int to);
    void AssignRundownCovers(int from, int to);
    void WindDownPlay(int slot);
    bool ShouldAwaitBall(int slot, int base, cBallActor* ball, cPlayer** player);
    bool TakeBackLeftBase(int base, int slot);
    void QueueTask6(int taskMode, int taskOption, int unk);
    void QueueTask14(int taskMode, int taskOption);
    void QueueTask31(float time, int slot);
    void QueueTask34(float time, const COORD3* point, cPlayer* runner);
    void QueuePickoffThrow(int base);
    bool IsFielderInView(int slot);
    void FindPlayersInView(PlayerInView* found, int* count, cCameraView* view);
    void BringOutfieldersIn();
    bool IsOneFielderBusyAtMost();
    void OnTasksUpdated();
    void OnTasksUpdating();
    void NotifyRunnerWatches(cPlayer* runner);
    void RollThrowError(cPlayer* fielder, COORD3 target, float meter, int animation, int play,
                        int sides, int* bias, int* severity, int* pullsOff);
    bool IsHardHitBall(cPlayer* unused, COORD3 velocity);
    float GetBallDistanceFromHome();
    bool IsAnyFielderInCode20To27();
    void QueueTask1();
    void QueueTask29IfNear(float distance, int mode, int option);
    bool CanLeaveBallForBase(int base);
    void CoverBaseOrFallback(int base, int fallbackBase);
    void QueueFacingTask(float time, int mode, const COORD3* point, int first, int second);
    void QueueWatchTask(float time, int first, int second);
    int GetThrowDepth(cPlayer* player, COORD3 point);
    bool IsWithinFieldingRange(const cPlayer* player, COORD3 target, int wide);
    int ChooseDoublePlayThrow(cPlayer* player, int user, int hurry, int kind, int* choice);
    bool CanFlipBall(cPlayer* player, COORD3 point, int depth, int user, int hurry, int wide);
    bool CanTossBall(cPlayer* player, COORD3 point, int depth, int user, int hurry, int wide);
    int GetUserThrowAnimation(cPlayer* player, int hurry, int depth, int wide);
    int GetComputerThrowAnimation(cPlayer* player, int hurry, int depth, int wide);
    bool CanTurnDoublePlay(cPlayer* player, int play);
    int ChooseDoublePlayTurn(cPlayer* player, cPlayer* runner);
    void RaiseChaseRunner(cPlayer* fielder, cPlayer* runner);
    bool IsMiddleInfielderReceiving(cPlayer* player, int wide);
    void QueueTask3(int slot, int base, int otherSlot);
    void ClearThrowLine(int base);
    void QueueHurtTask(int kind);
    void QueueTask38(float time);
    void QueueTask41();
    void QueueTask42(int later);
    void QueueTask43(int start);
    void ResetFirstTaskOptions();
    void AssignSelectedFielderToBase(int base);
    void AssignSelectedFielderToCoverBase(int base);
    void QueueBaseCoverTask(int base, int recordAssignment);
    void AssignSelectedFielderWithCoverageFallback(int base);
    void AssignSelectedFielderWithSecondaryCoverageFallback(int base);
    void QueueAlternateBaseTask(int base, int taskMode, int taskOption);
    void AssignSelectedFielderToSecondaryBase(int base);
    void AssignSelectedFielderToFirstBase(int value);
    void QueueTask19(int base);
    void QueueOutfieldBackup(int taskMode, int taskOption);
    void QueueLeftFieldBackup(int taskMode, int taskOption);
    void QueueRightFieldBackup(int taskMode, int taskOption);
    bool UsesWideFieldingRange(cPlayer* player);
    void ChooseCloseFieldingTask(cPlayer* player, COORD3 target, int* taskCode);
    bool PlanMovingCatch(cPlayer* fielder, cPlayer* receiver, int base, int play, int* animation,
                         float* catchTime, COORD3* glove, COORD3* facing, float* arrival,
                         COORD3* release);
    void RebuildBaseTaskWithTargetPlayer(int slot, FielderTaskRecord* record);
    void UpdateTask7(int slot, FielderTaskRecord* record);
    void UpdateTimedFielderTask(int slot, FielderTaskRecord* record);
    void ResetTaskOptionsForOtherHolder(int slot, FielderTaskRecord* record);
    bool QueuePitcherAlternateHomeTask();
    void UpdateWhenBallHolderNotPrimary();
    bool AssignBallHolderAsPrimary();
    void ResetTaskOptionsAndRefreshAssignments(int slot, FielderTaskRecord* record);
    void UpdateTask45(int slot, FielderTaskRecord* record);
    void UpdateTask5(int slot, FielderTaskRecord* record);
    void UpdateTask15(int slot, FielderTaskRecord* record);
    void UpdateTask21(int slot, FielderTaskRecord* record);
    void UpdateTask27(int slot, FielderTaskRecord* record);
    void UpdateTask28(int slot, FielderTaskRecord* record);
    void UpdateTask32(int slot, FielderTaskRecord* record);
    bool FollowThrowToBase(int slot);
    bool GiveBallHolderToUser(int start);
    bool ApplyUserBaseCommand(int slot);
    int ChooseHurry(int slot, int base, int receiver, int kind);
    float GetThrowUrgency(cPlayer* thrower, cPlayer* receiver, int kind);
    void UpdateTask31(int slot, FielderTaskRecord* record);
    void UpdateTask39(int slot, FielderTaskRecord* record);
    bool SwitchToPitcher(cBallActor*, cPlayer* fielder);
    int ChaseLooseBall(int slot);
    int ChaseLooseBallAsUser(int slot);
    bool IsFreeToCover(int slot, int base);
    void AssignBackups(bool exceptNearest);
    void SelectFielderCatchPoint(int slot);
    bool ShouldLookRunnerBack(cPlayer** selected);
    int FindNearestBase(const COORD3* point, float* distance);
    int ChooseCutoffBase();
    void UpdateRunnerWatches();
    void FinishRunnerWatches();
    bool ShouldCancelThrow(cPlayer* fielder, FielderTask* task);
    void UpdateBaseCatch(cPlayer* fielder, int base, FielderTask* task);
    void AdjustCatchPoint(cPlayer* fielder);
    void CoverBaseLeftForBall(int slot, float, const COORD3* point);
    void HaveFielderCoverFor(int slot, int base, int leavingSlot, const COORD3*);
    PickupPlan PlanPickup(cBallActor* ball, cPlayer* fielder, const FielderPositionRecord* record);
    PickupPlan PlanThrowToFirst(cBallActor* ball, cPlayer* fielder,
                                const FielderPositionRecord* record);
    float GuessBatterTime(cPlayer* fielder);
    int FindFielderNearSwitch(float* match);
    int FindFielderInDirection(int slot);
    bool IsSteeringToBall(int slot);
    bool IsSteeringAnyToBall();
    int FindSteeredFielder(LivePlayRank* ranks, int count, float least, int always);
    int FindNextUserFielder(int check);
    void UpdateUserFielder();
    void SwitchToNearestFielder();
    bool HasBallPassed(cPlayer* fielder, float distance, float speed);
    float GetThrowArrival(cPlayer* fielder, const PickupPlan* plan);
    void AimWallCatch(FielderTask* task);
    void FieldBallAtWall(const COORD3* hit, const COORD3* normal);
    void CatchFlyAtWall(const COORD3* hit, const COORD3* normal);
    void QueueTask27(const COORD3* point, float first, float second, int taskMode, int taskOption);
    void FindBackupSpot(COORD3* point, COORD3* facing);
    void QueueTask29(int taskMode, int taskOption);
    bool ShouldFirstBasemanCover(int base);
    void QueueTask32();
    void QueueCancelThrowTask(int kind);
    int QueueRelayTask(int slot);
    bool QueueTask18(int base);
    bool IsFreeToHelp(int slot);
    void QueueTask20(int base, cPlayer* thrower);
    void QueueTask13(float time, int first, int second, int third, int fourth);
    void QueueTask15();
    void QueueClearThrowTask(const COORD3* from, const COORD3* to);
    void QueueStepOffBaseTask(int base, int slot);
    COORD3 GetWayFromBase(int base, int slot, int otherSlot);
    void QueueTask24(int base, cPlayer* runner, int turn);
    void QueueTask26(cPlayer* runner);
    void QueueTask37(float time);
    void QueueTask39(const COORD3* point);
    void UpdateTask2(int slot, FielderTaskRecord* record);
    void UpdateTask12(int slot, FielderTaskRecord* record);
    void UpdateTask13(int slot, FielderTaskRecord*);
    void UpdateTask6(int slot, FielderTaskRecord* record);
    void UpdateTask35(int slot, FielderTaskRecord*);
    void UpdateTask36(int slot, FielderTaskRecord*);
    void UpdateTask14(int slot, FielderTaskRecord* record);
    bool CanRunnerBeatThrowHome();
    void UpdateTask23(int slot, FielderTaskRecord* record);
    void UpdateTask33(int slot, FielderTaskRecord* record);
    void UpdateTask37(int slot, FielderTaskRecord* record);
    void UpdateTask24(int slot, FielderTaskRecord* record);
    void UpdateTask25(int slot, FielderTaskRecord* record);
    bool IsBallAttended();
    void UpdateTask9(int slot, FielderTaskRecord* record);
    void UpdateTask10(int slot, FielderTaskRecord* record);
    void UpdateTask11(int slot, FielderTaskRecord* record);
    void UpdateTask30(int slot, FielderTaskRecord* record);
    void CoverTargetBase(int slot, FielderTask* task);
    bool FindSpotOffBaseLines(int slot, COORD3* spot);
    int ChooseNextUserFielder(int slot);
    void QueueTask46(int base, cPlayer* runner);
    void QueueTask47(cPlayer* runner);
    void QueueTask48(int base, cPlayer* thrower);
    void UpdateTasks(cFielderCommandSet* commands);
    bool EndTask(FielderTaskRecord* record, int slot);
    bool GiveBaseToBallHolder(int base, int slot);
    bool CanTakeBase(int base, int slot);
    void QueueTask35(const COORD3* point, int base, int first, int second);
    void QueueTask36(const COORD3* point, int base, int first, int second);
    void QueueTask30();
    void QueueTask33(cPlayer* runner);
    void UpdateTask16(int slot, FielderTaskRecord* record);
    void UpdateTask17(int slot, FielderTaskRecord* record);
    void UpdateTask18(int slot, FielderTaskRecord* record);
    void UpdateTask19(int slot, FielderTaskRecord* record);
    void UpdateTask20(int slot, FielderTaskRecord* record);
    void UpdateTask26(int slot, FielderTaskRecord* record);
    void UpdateTask29(int slot, FielderTaskRecord* record);
    void UpdateTask34(int slot, FielderTaskRecord* record);
    void UpdateTask41(int slot, FielderTaskRecord* record);
    void FindOutfielderJob(int slot, FielderTaskRecord* record);
    void FindCatcherJob(int slot, FielderTaskRecord* record);
    void FindInfielderJob(int slot, FielderTaskRecord* record);
    void StartThrowMeter(cPlayer* fielder, int animation, COORD3 target);
    void QueueThrow(int receiver, int base, int hurry, int kind);
    void QueueThrowToPoint(COORD3 target, int base, int hurry, int kind);
    void QueueThrowCatch(int play, int base, int sides, float time, int spot, int miss,
                         COORD3 point, COORD3 glove, COORD3 facing, int kind);
    void CoverSecondFromMiddle();
    void TradeBaseCover(int slot);
    void QueueReturnToPitcher();
    void ThrowOnSteal(int base);
    void QueueTask8(cPlayer* target);
    void ThrowToFielder(int slot, int base, int receiver, int fake);
    void UpdateTask42(int slot, FielderTaskRecord* record);
    void UpdateTask43(int slot, FielderTaskRecord* record);
    void UpdateTask46(int slot, FielderTaskRecord* record);
    void UpdateTask47(int slot, FielderTaskRecord* record);
    void UpdateTask48(int slot, FielderTaskRecord* record);
    void UpdateTask49(int slot, FielderTaskRecord* record);
    void QueueTask49(COORD3* point, int option, int mode);
    bool StartUserCatch(int slot, float time, COORD3* point);
    float GetCatchAssistTime(cPlayer* fielder);
    void UpdateSelectedCatchTime(int slot);
    void UpdateFielderOnBall();

    friend class cFielderAI;

    RecentFielders mRecentFielders; // 0x0AC the last two fielders on the ball
    int mUnkB8;                   // 0x0B8 cleared when processing the ball holder
    int mAssignmentResetWanted;   // 0x0BC ResetAssignments works only while it is set
    int mUnkC0;                   // 0x0C0 state code that gates the selected fielder
    cThrowControls mBaseControls;  // 0x0C4 what the user holds to throw, and the throw meter
    float mAssistTime;            // 0x0E8 seconds the game still runs the user's fielder for them
    float mUnkEC;                 // 0x0EC cleared on reset
    float mWindDownTime;          // 0x0F0 random seconds set as the play winds down, else -1
    float mPlayTimeLeft;          // 0x0F4 seconds before the play is called over
    FieldingTimes mTimes;         // 0x0F8
};

#endif
