// liveplayai.cpp: runs the fielders while the ball is in play (EA's
// /mvp2004/source/common/ai/fielder/liveplayai.cpp). The functions from 0x801F1260 through
// 0x801F683C name this file. Its first function here is the class's constructor at 0x801E92C4, and
// the next file is first named at 0x802027B0. The exact edges are not in the binary.
#include "common/ai/fielder/liveplayai.h"
#include "common/ai/fielder/fielderaiprivate.h"
#include "common/ai/fielder/fieldersettings.h"
#include "common/ai/fielder/liveplaytasks.h"
#include "common/ai/general/gameevent.h"
#include "common/ai/physics/ball.h"
#include "common/ai/physics/collider.h"
#include "common/ai/pitcher/pitcherai.h"
#include "common/ai/player/player.h"
#include "common/ai/runner/runnerai.h"
#include "common/ai/umpire/umpireai.h"
#include "common/animation/actiongoal2.h"
#include "common/animation/actiongoal5.h"
#include "common/animation/catchgoal.h"
#include "common/animation/chooser.h"
#include "common/animation/movegoal.h"
#include "common/animation/sceneobject.h"
#include "common/animation/userpickupballgoal.h"
#include "common/replay/timelinesamples.h"
#include "gamelib/corelib/geometry.h"
#include "gc/exception/floatcolor.h"
#include "gc/exception/positioniterator.h"

extern const COORD3 gUnitX;
extern const COORD3 gUnitZ;
int CompareAssignmentOptions(const void* left, const void* right);
int CompareLivePlayScoresAndDistances(const void* left, const void* right);

// Brings the difference of two headings to within half a turn.
static inline float WrapTurn(float difference)
{
    float turn = difference;
    if (turn <= -3.1415927f)
        turn += 2.0f * 3.1415927f;
    else if (turn > 3.1415927f)
        turn -= 2.0f * 3.1415927f;
    return turn;
}

// The four fielders who usually cover each base, by slot.
static const int kBaseCoverSlots[NUM_BASES][4] = {
    { INFIELD_FIRSTBASE, INFIELD_PITCHER, INFIELD_SECONDBASE, NUM_INFIELDERS + OUTFIELD_RIGHT },
    { INFIELD_SECONDBASE, INFIELD_SHORTSTOP, INFIELD_PITCHER, NUM_INFIELDERS + OUTFIELD_CENTER },
    { INFIELD_THIRDBASE, INFIELD_PITCHER, INFIELD_SHORTSTOP, NUM_INFIELDERS + OUTFIELD_LEFT },
    { INFIELD_CATCHER, INFIELD_PITCHER, INFIELD_FIRSTBASE, INFIELD_THIRDBASE }
};

// How close, in inches, the ball has to pass each fielder, by slot, for them to go for it as well
// as the one who has the best option.
static const float kSecondCatchDistances[NUM_INFIELDERS + NUM_OUTFIELDERS] = {
    120.0f, 0.0f, 180.0f, 432.0f, 228.0f, 432.0f, 0.0f, 0.0f, 0.0f
};

// How the fielders cover each play, and the play's name.
void (cLivePlayAI::*gPlayCoverage[NUM_PLAYS])() = {
    &cLivePlayAI::DefaultPlayCoverage,
    &cLivePlayAI::StandardPitchCoverage,
    &cLivePlayAI::CoverLeftFieldSingleBasesEmpty,
    &cLivePlayAI::CoverLeftFieldSingleFirst,
    &cLivePlayAI::CoverLeftFieldSingleSecondOrLoaded,
    &cLivePlayAI::CoverLeftFieldSingleSecondAndThird,
    &cLivePlayAI::CoverLeftFieldFoulSingle,
    &cLivePlayAI::CoverCenterFieldSingleBasesEmpty,
    &cLivePlayAI::CoverCenterFieldSingleFirst,
    &cLivePlayAI::CoverCenterFieldSingleFirstAndThird,
    &cLivePlayAI::CoverCenterFieldSingleSecondOrLoaded,
    &cLivePlayAI::CoverRightFieldSingleBasesEmpty,
    &cLivePlayAI::CoverRightFieldSingleFirst,
    &cLivePlayAI::CoverRightFieldSingleSecondOrLoaded,
    &cLivePlayAI::CoverRightFieldSingleThird,
    &cLivePlayAI::CoverRightFieldSingleFirstAndThird,
    &cLivePlayAI::CoverRightFieldFoulSingle,
    &cLivePlayAI::CoverRightFieldSingleBasesLoaded,
    &cLivePlayAI::CoverLeftFieldDoubleBasesEmpty,
    &cLivePlayAI::CoverLeftFieldDoubleFirst,
    &cLivePlayAI::CoverLeftFieldDoubleSecond,
    &cLivePlayAI::CoverLeftFieldDoubleThird,
    &cLivePlayAI::CoverLeftFieldDoubleSecondAndThird,
    &cLivePlayAI::CoverLeftFieldDoubleWithRunners,
    &cLivePlayAI::CoverLeftFieldLineDoubleBasesEmpty,
    &cLivePlayAI::CoverLeftFieldLineDoubleWithRunners,
    &cLivePlayAI::CoverLeftFieldFoulDouble,
    &cLivePlayAI::CoverRightFieldDoubleBasesEmpty,
    &cLivePlayAI::CoverRightFieldDoubleWithRunners,
    &cLivePlayAI::CoverRightFieldLineDoubleBasesEmpty,
    &cLivePlayAI::CoverRightFieldLineDoubleWithRunners,
    &cLivePlayAI::CoverRightFieldFoulDouble,
    &cLivePlayAI::CoverLeftFieldFlyDoubleBasesEmpty,
    &cLivePlayAI::CoverLeftFieldFlyDoubleFirst,
    &cLivePlayAI::CoverLeftFieldFlyDoubleSecond,
    &cLivePlayAI::CoverLeftFieldFlyDoubleThird,
    &cLivePlayAI::CoverLeftFieldFlyDoubleSecondAndThird,
    &cLivePlayAI::CoverRightFieldFlyDoubleBasesEmpty,
    &cLivePlayAI::CoverRightFieldFlyDoubleFirst,
    &cLivePlayAI::CoverRightFieldFlyDoubleSecond,
    &cLivePlayAI::CoverRightFieldFlyDoubleThird,
    &cLivePlayAI::CoverRightFieldFlyDoubleFirstAndThird,
    &cLivePlayAI::CoverRightFieldFlyDoubleSecondAndThird,
    &cLivePlayAI::CoverLeftFieldPopFlyBasesEmpty,
    &cLivePlayAI::CoverLeftFieldPopFly,
    &cLivePlayAI::CoverLeftFieldPopFlyThird,
    &cLivePlayAI::CoverCenterFieldPopFly,
    &cLivePlayAI::CoverCenterFieldPopFlyAlternate,
    &cLivePlayAI::CoverRightFieldPopFlyBasesEmpty,
    &cLivePlayAI::CoverRightFieldPopFly,
    &cLivePlayAI::CoverRightFieldPopFlyThird,
    &cLivePlayAI::CoverOverWallLeft,
    &cLivePlayAI::CoverOverWallRight,
    &cLivePlayAI::SacrificeBuntFirstCoverage,
    &cLivePlayAI::SacrificeBuntSecondPlayFirstCoverage,
    &cLivePlayAI::SacrificeBuntSecondPlayThirdCoverage,
    &cLivePlayAI::SacrificeBuntThirdCoverage,
    &cLivePlayAI::CoverSecondStealFromCatcher,
    &cLivePlayAI::CoverThirdStealFromCatcher,
    &cLivePlayAI::CoverHomeStealFromCatcher,
    &cLivePlayAI::CoverSecondStealFromPitcher,
    &cLivePlayAI::CoverThirdStealFromPitcher,
    &cLivePlayAI::CoverHomeStealFromPitcher,
    &cLivePlayAI::CoverFirstBasePickoff,
    &cLivePlayAI::CoverSecondBasePickoff,
    &cLivePlayAI::CoverThirdBasePickoff,
    &cLivePlayAI::WildPitchCoverage,
    &cLivePlayAI::DroppedStrikeAtCatcherCoverage,
    &cLivePlayAI::LooseDroppedStrikeCoverage,
    &cLivePlayAI::ResetAssignmentOptions
};
const char* gPlayNames[NUM_PLAYS] = {
    "Default Play",
    "Standard Pitch",
    "Single to Left: Bases Empty",
    "Single to Left: Runner on 1st",
    "Single to Left: Runner on 2nd or Loaded",
    "Single to Left: Runner on 2nd and 3rd",
    "Foul Ball Single to Left",
    "Single to Center: Bases Empty",
    "Single to Center: Runner on 1st",
    "Single to Center: Runner on 1st and 3rd",
    "Single to Center: Runner on 2nd or Loaded",
    "Single to Right: Bases Empty",
    "Single to Right: Runner on 1st",
    "Single to Right: Runner on 2nd or Loaded",
    "Single to Right: Runner on 3rd",
    "Single to Right: Runner on 1st and 3rd",
    "Foul Ball Single to Right",
    "Single to Right: Bases Loaded",
    "Double to Left: Bases Empty",
    "Double to Left: 1st",
    "Double to Left: 2nd",
    "Double to Left: 3rd",
    "Double to Left: 2nd and 3rd",
    "Double to Left: Runners",
    "Double to Left Line: Bases Empty",
    "Double to Left Line: Runners",
    "Foul Ball Double to Left",
    "Double to Right: Bases Empty",
    "Double to Right: Runners",
    "Double to Right Line: Bases Empty",
    "Double to Right Line: Runners",
    "Foul Ball Double to Right",
    "Double Fly to Left: None",
    "Double Fly to Left: 1st",
    "Double Fly to Left: 2nd",
    "Double Fly to Left: 3rd",
    "Double Fly to Left: 2nd and 3rd",
    "Double Fly to Right: none",
    "Double Fly to Right: 1st",
    "Double Fly to Right: 2nd",
    "Double Fly to Right: 3rd",
    "Double Fly to Right: 1st and 3rd",
    "Double Fly to Right: 2nd and 3rd",
    "Pop-Fly To Left: Bases Empty",
    "Pop-Fly To Left",
    "Pop-Fly To Left: 3rd",
    "Pop-Fly To Center",
    "Pop-Fly To Center_3",
    "Pop-Fly To Right: Bases Empty",
    "Pop-Fly To Right",
    "Pop-Fly To Right: 3rd",
    "Over the wall to Left",
    "Over the wall to Right",
    "Sac. Bunt: Runner on 1st",
    "Sac. Bunt: Runner on 2nd, play-1st",
    "Sac. Bunt: Runner on 2nd, play-3rd",
    "Sac. Bunt: 3rd",
    "Stealing 2nd, from catcher",
    "Stealing 3rd, from catcher",
    "Stealing Home, from catcher",
    "Stealing 2nd, from pitcher",
    "Stealing 3rd, from pitcher",
    "Stealing Home, from pitcher",
    "Pickoff 1st",
    "Pickoff 2nd",
    "Pickoff 3rd",
    "Wild Pitch",
    "Wild Dropped3rdStrike_Catcher",
    "Dropped3rdStrike_Loose",
    "FieldingMiniGame"
};

// Starts with nobody on the ball.
cLivePlayAI::cLivePlayAI(cTPScene* scene) : cDefensiveAlignments(scene), mBaseControls(scene)
{
    Reset();
}

// Forgets the last play and who had the ball in it.
void cLivePlayAI::Reset()
{
    cLivePlayData::Reset();
    mUnkC0 = 0;
    mTimes.Reset();
    mAssistTime = 0.0f;
    mUnkEC = 0.0f;
    mPlayTimeLeft = 0.0f;
    mWindDownTime = 0.0f;
    mRecentFielders.Reset();
    mBaseControls.Reset(mScene);
    mUnkB8 = 0;
    mAssignmentResetWanted = 1;
}

// Starts defensive input tracking with no active fielder or base control.
cThrowControls::cThrowControls(cTPScene* scene)
{
    Reset(scene);
}

// Clears the defending side's previous input before processing the next assignment.
void cThrowControls::Reset(cTPScene* scene)
{
    mScene = scene;
    mUnk4 = 0;
    mPower = 0.0f;
    mShowTime = 0.0f;
    mGoal = 0.0f;
    mFullTime = 0.0f;
    mHeldTime = 0.0f;
    mControlledFielder = 0;
    mLastBaseControl = -1;
}

// Releases the previous base selection once all four defending controls are inactive.
void cThrowControls::ClearReleasedBaseControl()
{
    bool held = false;
    int controller = mScene->GetControllerSlot(4);
    if (IsControllerControlActive(controller, 192))
        held = true;
    else if (IsControllerControlActive(controller, 193))
        held = true;
    else if (IsControllerControlActive(controller, 194))
        held = true;
    else if (IsControllerControlActive(controller, 195))
        held = true;
    if (!held)
        mLastBaseControl = -1;
}

// Clears prior assignments and recent fielder slots when the roster changes.
void cLivePlayAI::ResetForRosterChange()
{
    ClearUpdateCounts();
    mAssignmentResetWanted = 1;
    ResetAssignments();
    mRecentFielders.Reset();
}

// Drops the play in progress once the fielders are to be assigned afresh.
void cLivePlayAI::ResetAssignments()
{
    if (mAssignmentResetWanted == 1) {
        mAssignmentResetWanted = 0;
        mUnkC0 = 0;
        mTaskFielderSlot = 0;
        mTaskFielder = 0;
        mPlay = 0;
        mPredictions.Reset();
        mPredictions.ClearStealTargets();
        mSituation.Reset();
        ClearUpdateCounts();
        ClearTasks();
        LoadDefensiveRoster();
        mSituation.mBaseTimes.Clear();
        mBaseControls.Reset(mBaseControls.mScene);
    }
}

// Starts the recent-fielder history with no slots selected.
void cLivePlayAI::ClearRecentFielderSlots()
{
    mRecentFielders.Reset();
    mAssignmentResetWanted = 1;
}

// Sets the same state flag restored when the recent-fielder slots are cleared.
void cLivePlayAI::RequestAssignmentReset()
{
    mAssignmentResetWanted = 1;
}

// How many seconds are left until the selected fielder has the ball: 0 when that time is not known
// or has gone by. Once it is past, and the user has had a fielder to move, it is worked out again
// from the fielder's own prediction, but it is never less than the time they need to run there. A
// fielder nobody controls, or a ball that somebody holds, makes it 0.
float cLivePlayAI::GetSelectedFielderTimeLeft()
{
    float time = mSituation.mUnk78 - mScene->GetFrameTime();
    if (mSituation.mUnk78 < 0.0f || mSituation.mUnk78 == 99.0f)
        time = 0.0f;
    if (mUnkC0 != 3)
        time = 0.0f;
    if (time < 0.0f) {
        if (!mFielderAI->mPrimaryFielderCount) {
            time = 0.0f;
        } else {
            int slot = GetSelectedFielderSlot();
            cPlayer* fielder = GetDefender(slot);
            cBallActor* ball = mScene->mBall;
            if (!fielder->HasNoController() && !ball->mAttachedPlayer) {
                if (mPredictions.mPositions[slot].mUnk0 == 1)
                    time = mPredictions.mPositions[slot].mUnk18 - mScene->GetFrameTime();
                else
                    time = mPredictions.mPositions[slot].mUnk44 - mScene->GetFrameTime();
                float run = fielder->GetRunTime(mSituation.mUnk7C, 4, 8);
                if (time < run)
                    time = run;
            } else {
                time = 0.0f;
            }
        }
    }
    return time;
}

// Falls back to the live ball's holder when this state has no explicit selection.
int cLivePlayAI::GetSelectedFielderSlot()
{
    if (mUnkC0 != 3)
        return -1;
    int slot = mSituation.mSelectedFielderSlot;
    if (slot == -1) {
        cPlayer* holder = mBall->mAttachedPlayer;
        if (holder != 0)
            slot = holder->mInt460;
    }
    return slot;
}

// Updates the runner checks and enables the live-play flag for this transition.
void cLivePlayAI::UpdateRunnerChecksForTransition()
{
    UpdateRunnerWatches();
    FinishRunnerWatches();
    mSituation.mUnk14 = 1;
}

// Updates the runner checks on the manager's player event.
void cLivePlayAI::UpdateRunnerChecks()
{
    UpdateRunnerWatches();
    FinishRunnerWatches();
}

// The check also passes for three outs when no live-play transition is active.
bool cLivePlayAI::CheckMode7LivePlayState()
{
    int code = mSituation.mUnk0;
    if ((code >= 5 && code <= 7) || mSituation.mUnk14 == 1)
        return true;
    return GetOutCount() > 2;
}

// Takes a live play through its stages until the fielders have their commands for this frame: it
// waits for the ball, starts the play, hands out the first assignments, then follows the play.
int cLivePlayAI::UpdateLivePlay(cFielderCommandSet* commands)
{
    bool again;
    do {
        again = false;
        switch (mUnkC0) {
        case 0:
            mAssignmentResetWanted = 1;
            again |= PreparePlay(commands);
            CheckPlayStart();
            break;
        case 1:
            AddPlay();
            again |= StartLivePlay(commands);
            break;
        case 2:
            again |= RestartLivePlay(commands);
            again |= ChoosePlay(commands);
            AssignFirstTasks(commands);
            break;
        case 3:
            UpdateTasks(commands);
            mUnk3A6C++;
            break;
        }
    } while (again == true);
    return 1;
}

// Gives the fielders their credit when a runner is put out: the put-out to the last one who had the
// ball, fielder when there is one, and an assist to the one who had it before. Nobody gets any for
// a strikeout. When the runner could be put out at a base without a tag, the fielders stop watching
// the runners.
void cLivePlayAI::CreditOut(cPlayer* runner, cPlayer* fielder, int kind)
{
    if (fielder)
        mRecentFielders.Record(fielder->mInt460);
    const int last = GetLastFielderSlot();
    if (last != -1 && kind != OUT_STRIKEOUT)
        GetDefender(last)->CreditPutOut(runner);
    const int previous = GetPreviousFielderSlot();
    if (previous != -1 && last != -1 && kind != OUT_STRIKEOUT)
        GetDefender(previous)->CreditAssist(runner, GetDefender(last));
    if (runner->mInt2C != -1)
        NotifyRunnerWatches(runner);
}

// Hands the user's control from a middle infielder to the pitcher, when the pitcher is the fielder
// given. Returns whether it changed.
bool cLivePlayAI::SwitchToPitcher(cBallActor*, cPlayer* fielder)
{
    if (IsUserFielding() && fielder->mInt460 == INFIELD_PITCHER
        && (mSituation.mSelectedFielderSlot == INFIELD_SECONDBASE
            || mSituation.mSelectedFielderSlot == INFIELD_SHORTSTOP)) {
        SelectTaskFielder(mSituation.mSelectedFielderSlot);
        ClearSelectedTasks(0, 0);
        QueueTask41();
        mFielderAI->ClearSecondaryFielderSlots();
        mFielderAI->ClearPrimaryFielderSlots();
        mFielderAI->AddSecondaryFielderSlot(INFIELD_PITCHER);
        mSituation.mSelectedFielderSlot = INFIELD_PITCHER;
        SelectTaskFielder(INFIELD_PITCHER);
        ClearSelectedTasks(0, 0);
        QueueTask42(0);
        SetAssistTime(0.4f);
        return true;
    }
    return false;
}

// Has the fielders react when the ball glances off a player, in the modes that play out live
// balls. For event 1 somebody goes after the ball, unless a user is in the field. For event 0
// during a live play the pitcher takes over from a middle infielder, or the selected fielder keeps
// after it. When it was the selected fielder it hit, within a fifth of a second of when they were
// to have it, nothing changes. Event 0 before the play is live is a pitch off the batter: the
// catcher starts after two seconds.
void cLivePlayAI::OnBallDeflected(int event, cBallActor* ball, cPlayer* player)
{
    if (!mScene->GetRules()->mUnk4)
        return;
    if (event == 1) {
        if (!IsUserFielding())
            ChaseLooseBall(-1);
    } else if (event == 0) {
        if (mSituation.mUnk0 != 0) {
            const float close = 0.2f;
            float now = mScene->GetFrameTime();
            if (player->mInt460 == mSituation.mSelectedFielderSlot) {
                float off = now - mSituation.mUnk78;
                if (fabsf(off) <= close)
                    return;
            }
            if (!SwitchToPitcher(ball, player))
                ChaseLooseBall(mSituation.mSelectedFielderSlot);
        } else if (player->mSlot == kSlotBatter) {
            cPlayer* catcher = mScene->mPlayers[kSlotCatcher];
            if (catcher)
                catcher->SetCatchWindow(2.0f, 1, 0);
        }
    }
}

// Sends a fielder after a loose ball.
void cLivePlayAI::SendAfterLooseBall(cBallActor*, cPlayer* fielder)
{
    ChaseLooseBall(fielder->mInt460);
}

// Has somebody else go after the ball once a fielder who was on it is hurt.
void cLivePlayAI::ReplaceHurtFielder(cPlayer* fielder, int kind)
{
    if (mSituation.mHurtFielder == 0) {
        mSituation.mHurtFielder = fielder;
        mSituation.mHurtKind = kind;
        int slot = -1;
        if (mFielderAI->mPrimaryFielderCount > 0)
            slot = mFielderAI->GetPrimaryFielderSlot(0);
        if (slot == mSituation.mHurtFielder->mInt460) {
            int next = gNextUserFielder;
            if (next == -1)
                next = FindNearestFielder(slot, 1, 0);
            SwitchFielder(next, mFielderAI->IsSceneOptionMode1() == 1);
        }
    }
}

// Whether either of the first two marks of the predictions is set, unless a user is in the field and
// the third one is too.
bool cLivePlayAI::HasPredictionMark()
{
    bool set = false;
    if (mPredictions.mUnk0 != 0 || mPredictions.mUnk4 != 0)
        set = true;
    if (set == true && IsUserFielding() == 1 && mPredictions.mUnk8 == 1)
        set = false;
    return set;
}

// Whether the fielder can still make the play on a hit ball. They can when HasPredictionMark says
// so, or when they reach either of two points, facing the ball, no more than a second after the
// time noted for it, unless the ball goes over the wall before the earlier of the two times. Failing
// that they can when a fielder has a catch that comes before the ball's next event.
bool cLivePlayAI::CanReachFieldingPlay(cPlayer* fielder)
{
    if (!fielder)
        return false;
    const float late = 1.0f;
    bool reaches = HasPredictionMark();
    if (!reaches) {
        float wallTime = mPredictions.mOverWallTime;
        bool overWall = wallTime > 0.0f && mPredictions.mHighCatchTime > wallTime;
        cBallActor* ball = mBall;
        FielderPositionRecord& record = mPredictions.mPositions[fielder->mInt460];
        COORD3 way =
            Scale(ball->GetVelocityAfter(mPredictions.mHighCatchTime - mScene->GetFrameTime()),
                  -1.0f);
        float heading = GetHeading(way);
        float time = mScene->GetFrameTime() + record.mUnk54
                     + fielder->GetFieldingTime(mPredictions.mLowCatchPoint,
                                                &mPredictions.mLowCatchPoint, 3, 10, 0, &heading)
                     - late;
        if (time <= mPredictions.mLowCatchTime && !overWall) {
            reaches = true;
        } else {
            COORD3 way = Scale(
                ball->GetVelocityAfter(mPredictions.mHighCatchTime - mScene->GetFrameTime()),
                -1.0f);
            float heading = GetHeading(way);
            float time = mScene->GetFrameTime() + record.mUnk54
                         + fielder->GetFieldingTime(mPredictions.mHighCatchPoint,
                                                    &mPredictions.mHighCatchPoint, 3, 10, 0,
                                                    &heading)
                         - late;
            if (time <= mPredictions.mHighCatchTime && !overWall)
                reaches = true;
        }
        if (!reaches) {
            cFielderAI* fielderAI = mScene->mUnk700->mFielderAI;
            cPlayer* catcher = fielderAI->GetSelectedFielder();
            cBallActor* ball = mScene->mBall;
            float left = ball->GetFirstSelectedEventTime(0) - ball->mFlightTime;
            COORD3 point;
            float catchTime;
            fielderAI->FindFirstCatch(&catcher, &point, &catchTime);
            if (catchTime - mScene->GetFrameTime() < left)
                reaches = true;
        }
    }
    return reaches;
}

// How long a fielder would take to run to the spot where the ball is expected, turning first.
float cLivePlayAI::EstimateFielderTravelTime(cPlayer* fielder)
{
    COORD3 from = Flatten(fielder->GetPosition());
    float heading = HeadingTo(from, mPredictions.mLowCatchPoint);
    float distance = Sqrt(FlatDistanceSquared(from, mPredictions.mLowCatchPoint));
    distance = distance >= 0.0f ? distance : 0.0f;
    float speed = fielder->GetFastRunSpeed();
    return fielder->GetRunTime(distance, 0, 3, 10, 1, &heading, &speed, 0);
}

// Gives the point where the ball is to be fielded, and says whether it is a good one: the time for
// it is at most eight frames ago and nobody has the ball. When it is not, a loose ball slower than
// 17.6 miles an hour gives its own place, which is always good.
bool cLivePlayAI::GetLiveBallCatchPoint(COORD3* position)
{
    cBallActor* ball = mBall;
    // FAKEMATCH: this first value is never read; it has the ball and the scene loaded first.
    bool found = mSituation.mInRundown;
    const float late = 8.0f / 60.0f;
    float left = mSituation.mUnk78 - mScene->GetFrameTime();
    found = left >= -late;
    if (ball->mAttachedPlayer)
        found = false;
    *position = mSituation.mUnk7C;
    if (!found && !ball->mAttachedPlayer) {
        float speed = Length(ball->GetVelocityAfter(0.0f));
        if (speed * (1.0f / 17.6f) < 17.6f) {
            found = true;
            *position = ball->mPosition;
        }
    }
    return found;
}

// Finds the fielder nearest a point who is not one of the players given, or 0.
cPlayer* cLivePlayAI::FindNearestOtherFielder(const COORD3& point, cPlayer** excluded, int count)
{
    FielderRanking ranking(this);
    cPlayer* result = 0;
    ranking.SortByDistance(point, 1);
    for (int i = 0; i < 9; i++) {
        if (ranking.mRanks[i].mSlot == -1)
            continue;
        bool skip = false;
        int j = 0;
        for (j = 0; j < count; j++) {
            if (ranking.mRanks[i].mSlot == excluded[j]->mInt460) {
                skip = true;
                break;
            }
        }
        if (!skip) {
            result = GetDefender(ranking.mRanks[i].mSlot);
            break;
        }
    }
    return result;
}

// Uses the first prediction while its index and time are valid, else uses the fallback.
void cLivePlayAI::GetFielderPrediction(int slot, COORD3* position, float* time)
{
    if (mPredictions.mPositions[slot].mUnk1C >= 0 &&
        !(mPredictions.mPositions[slot].mUnk18 < 0.0f)) {
        *position = mPredictions.mPositions[slot].mUnk8;
        *time = mPredictions.mPositions[slot].mUnk18;
        return;
    }
    *position = mPredictions.mPositions[slot].mUnk38;
    *time = mPredictions.mPositions[slot].mUnk44;
}

// Starts the play once the ball is in the air or loose, going by when the flight model says it
// will next touch something.
void cLivePlayAI::CheckPlayStart()
{
    cBallActor* ball = mBall;
    float remaining = ball->GetRemainingTime();
    float fourth = ball->FindNextEventTime(FLIGHT_CAUGHT_UP, ball->mFlightTime);
    float third = ball->FindNextEventTime(FLIGHT_OVER_WALL, ball->mFlightTime);
    float limit = 12.0f;
    if (!mScene->IsGameCannon() || ball->mAction == 1) {
        if (third != -1.0f && third < limit)
            limit = third + 0.5f;
        if (ball->IsPlayable()) {
            if (ball->mFlight->NeedsShortSteps(ball->mFlight->mPrediction) == 1) {
                mUnkC0 = 1;
            } else {
                if (fourth > 0.0f)
                    remaining = limit;
                if (remaining >= limit) {
                    mUnkC0 = 1;
                } else {
                    float first = ball->FindNextEventTime(FLIGHT_STOPPED, ball->mFlightTime);
                    if (first > 0.0f)
                        mUnkC0 = 1;
                }
            }
        }
        if (mSituation.mUnk4 >= 2 && mSituation.mUnk4 <= 4)
            mUnkC0 = 1;
    }
}

// Clears the last play and settles how the new one starts: with a batted ball, a ball loose from the
// catcher, or a ball in the pitcher's or the catcher's hands. Returns whether the play can start at
// once.
bool cLivePlayAI::PreparePlay(cFielderCommandSet* commands)
{
    mSituation.Reset();
    ClearUpdateCounts();
    mUnkB8 = 0;
    bool start = false;
    cBallActor* ball = mBall;
    cPlayer* holder = ball->mAttachedPlayer;
    cPlayer* pitcher = mDefenders[INFIELD_PITCHER];
    mAssistTime = -1.0f;
    mWindDownTime = -1.0f;
    mUnkEC = -1.0f;
    float limit = pitcher->GetFieldingTuning()->GetPlayTimeLimit();
    mPlayTimeLeft = limit;
    mTimes.Reset();
    mFielderAI->ClearPrimaryFielderSlots();
    mFielderAI->ClearSecondaryFielderSlots();
    int kind;
    if (holder == 0) {
        int catchCode = mScene->mUnk700->mCatchCode;
        if (ball->mAction != 1 && !mScene->IsGameCannon()) {
            if (catchCode == 10) {
                kind = 2;
                start = true;
            } else {
                kind = 4;
                start = true;
            }
        } else {
            kind = 1;
        }
    } else if (holder->mInt460 == INFIELD_PITCHER) {
        kind = 3;
        start = true;
    } else if (holder->mInt460 == INFIELD_CATCHER) {
        kind = 2;
        start = true;
    } else {
        kind = 1;
    }
    mSituation.mUnk4 = kind;
    return start;
}

// Starts a live play in the way its kind asks for. Returns whether the fielders are to act on it.
bool cLivePlayAI::StartLivePlay(cFielderCommandSet*)
{
    bool act = false;
    switch (mSituation.mUnk4) {
    case 0:
        break;
    case 1:
        PredictBattedBall();
        break;
    case 3:
        StartLivePlay3();
        act = true;
        break;
    case 2:
        StartLivePlay2();
        act = true;
        if (mScene->mUnk700->GetBatterRunning() != 0)
            PredictPickups(0, 1);
        break;
    case 4:
        StartLivePlay4();
        act = true;
        break;
    }
    mUnkC0 = 2;
    return act;
}

// Brings a live play up to date. Returns whether the fielders are to act on it.
bool cLivePlayAI::RestartLivePlay(cFielderCommandSet*)
{
    bool act = false;
    switch (mSituation.mUnk4) {
    case 1:
        PredictBallInPlay();
        break;
    case 0:
    case 2:
    case 3:
    case 4:
        act = true;
        break;
    }
    return act;
}

// Gives the fielders their first tasks for the play. On a batted ball it also sets how long the
// game runs the user's fielder for them.
void cLivePlayAI::AssignFirstTasks(cFielderCommandSet* commands)
{
    switch (mSituation.mUnk4) {
    case 0:
        break;
    case 1:
        if (IsUserFielding() == 1) {
            cPlayer* fielder = 0;
            for (cPositionIterator it(mScene, POSITIONS_FIELDERS);
                 it.GetPosition() != cPositionIterator::END; ++it) {
                fielder = GetDefender(it.GetPosition());
                if (fielder != 0)
                    break;
            }
            float time = -1.0f;
            if (mFielderAI->IsSceneOptionMode1())
                time = fielder->GetFieldingTuning()->GetAssistTimeScale() * fielder->GetUserAssistTime();
            if (IsSceneOptionMode2() == 1)
                time = 90.0f;
            SetAssistTime(time);
        }
        CoverPlay(mPlay);
        break;
    case 2:
    case 3:
    case 4:
        CoverPlay(mPlay);
        break;
    }
    FillCommands(commands);
    mUnkC0 = 3;
    mSituation.mBaseTimes.Clear();
}

// Runs every fielder's first task for one frame. A task that is over makes room for the next one,
// and a fielder with none left gets task 41. A hurt fielder who is over seven feet from the ball,
// or whose injury is of kind 1, drops out of the play.
void cLivePlayAI::UpdateTasks(cFielderCommandSet* commands)
{
    float now = mScene->GetFrameTime();
    OnTasksUpdating();
    UpdatePlayTimeLimit();
    UpdateFielderOnBall();
    const float interval = 29.0f / 60.0f;
    float last = mSituation.mOutCandidates.mWatchTime;
    if (last + interval < now && last > 0.0f) {
        UpdateRunnerWatches();
        FinishRunnerWatches();
        mSituation.mOutCandidates.SetWatchTime(mScene->GetFrameTime());
    }
    if (IsUserFielding() == 1)
        mBaseControls.ClearReleasedBaseControl();
    for (cPositionIterator it(mScene, POSITIONS_FIELDERS);
         it.GetPosition() != cPositionIterator::END; ++it) {
        cPlayer* fielder = GetDefender(it.GetPosition());
        FielderTaskRecord* record = GetTasks(it.GetPosition());
        cThrowControls* controls = &mBaseControls;
        if (fielder == controls->mControlledFielder && controls->mShowTime > 0.0f)
            controls->mShowTime -= gFrameStep * (1.0f / 60.0f);
        if (fielder->mFlag71C_1000)
            continue;
        if (mSituation.mHurtFielder == fielder && mSituation.mUnk64 == 0) {
            int base = mSituation.mBaseAssignments90.FindLastAssignedBase(it.GetPosition());
            if (base != -1) {
                mSituation.mBaseAssignments90.Clear(base);
                AssignBaseCover(base, 0);
            }
            int backup = mSituation.mBaseAssignmentsA4.FindLastAssignedBase(it.GetPosition());
            if (backup != -1)
                mSituation.mBaseAssignmentsA4.Clear(backup);
            cBallActor* ball = mScene->mBall;
            float distance = FlatDistanceSquared(fielder->mPosition, ball->mPosition);
            const float far = 84.0f * 84.0f;
            if (distance > far || mSituation.mHurtKind == 1) {
                mSituation.mUnk64 = 1;
                if (ball->mAttachedPlayer == 0 && ball->mAction != BALL_THROWN)
                    ChaseLooseBall(it.GetPosition());
                SelectTaskFielder(it.GetPosition());
                ClearBothBaseAssignments(it.GetPosition());
                ClearSelectedTasks(1, 1);
                QueueHurtTask(mSituation.mHurtKind);
            }
        }
        if (record->mList.mCount) {
            FielderTask& task = record->mList.mTasks[0];
            if (task.mUnk9C == 1) {
                switch (task.mCode) {
                case 0:
                    task.mUnk80 = 0.001f;
                    break;
                case 1:
                    break;
                case 2:
                    UpdateTask2(it.GetPosition(), record);
                    break;
                case 3:
                    RebuildBaseTaskWithTargetPlayer(it.GetPosition(), record);
                    break;
                case 7:
                    UpdateTask7(it.GetPosition(), record);
                    break;
                case 12:
                    UpdateTask12(it.GetPosition(), record);
                    break;
                case 8:
                    UpdateTimedFielderTask(it.GetPosition(), record);
                    break;
                case 5:
                    UpdateTask5(it.GetPosition(), record);
                    break;
                case 4:
                    ResetTaskOptionsForOtherHolder(it.GetPosition(), record);
                    break;
                case 13:
                    UpdateTask13(it.GetPosition(), record);
                    break;
                case 14:
                    UpdateTask14(it.GetPosition(), record);
                    break;
                case 15:
                    UpdateTask15(it.GetPosition(), record);
                    break;
                case 6:
                    UpdateTask6(it.GetPosition(), record);
                    break;
                case 9:
                    UpdateTask9(it.GetPosition(), record);
                    break;
                case 10:
                    UpdateTask10(it.GetPosition(), record);
                    break;
                case 11:
                    UpdateTask11(it.GetPosition(), record);
                    break;
                case 16:
                    UpdateTask16(it.GetPosition(), record);
                    break;
                case 17:
                    UpdateTask17(it.GetPosition(), record);
                    break;
                case 18:
                    UpdateTask18(it.GetPosition(), record);
                    break;
                case 19:
                    UpdateTask19(it.GetPosition(), record);
                    break;
                case 20:
                    UpdateTask20(it.GetPosition(), record);
                    break;
                case 21:
                    UpdateTask21(it.GetPosition(), record);
                    break;
                case 23:
                    UpdateTask23(it.GetPosition(), record);
                    break;
                case 24:
                    UpdateTask24(it.GetPosition(), record);
                    break;
                case 25:
                    UpdateTask25(it.GetPosition(), record);
                    break;
                case 26:
                    UpdateTask26(it.GetPosition(), record);
                    break;
                case 27:
                    UpdateTask27(it.GetPosition(), record);
                    break;
                case 28:
                    UpdateTask28(it.GetPosition(), record);
                    break;
                case 29:
                    UpdateTask29(it.GetPosition(), record);
                    break;
                case 30:
                    UpdateTask30(it.GetPosition(), record);
                    break;
                case 31:
                    UpdateTask31(it.GetPosition(), record);
                    break;
                case 32:
                    UpdateTask32(it.GetPosition(), record);
                    break;
                case 33:
                    UpdateTask33(it.GetPosition(), record);
                    break;
                case 34:
                    UpdateTask34(it.GetPosition(), record);
                    break;
                case 35:
                    UpdateTask35(it.GetPosition(), record);
                    break;
                case 36:
                    UpdateTask36(it.GetPosition(), record);
                    break;
                case 37:
                    UpdateTask37(it.GetPosition(), record);
                    break;
                case 38:
                    break;
                case 39:
                    UpdateTask39(it.GetPosition(), record);
                    break;
                case 41:
                    UpdateTask41(it.GetPosition(), record);
                    break;
                case 42:
                    UpdateTask42(it.GetPosition(), record);
                    break;
                case 43:
                    UpdateTask43(it.GetPosition(), record);
                    break;
                case 44:
                    ResetTaskOptionsAndRefreshAssignments(it.GetPosition(), record);
                    break;
                case 45:
                    UpdateTask45(it.GetPosition(), record);
                    break;
                case 46:
                    UpdateTask46(it.GetPosition(), record);
                    break;
                case 47:
                    UpdateTask47(it.GetPosition(), record);
                    break;
                case 48:
                    UpdateTask48(it.GetPosition(), record);
                    break;
                case 49:
                    UpdateTask49(it.GetPosition(), record);
                    break;
                }
            }
            if (task.mUnk80 >= 0.0f && now > task.mUnk80
                && EndTask(record, it.GetPosition()) == 1)
                record->mList.RemoveFirst();
        } else {
            SelectTaskFielder(it.GetPosition());
            ClearBothBaseAssignments(it.GetPosition());
            QueueTask41();
        }
    }
    FillCommands(commands);
    OnTasksUpdated();
}

// Works out from scratch who can field a batted ball.
void cLivePlayAI::PredictBattedBall()
{
    ClearTasks();
    mPredictions.Reset();
    mSituation.mUnk0 = 1;
    PredictBall();
    RollReactionDelays();
    PredictCatches();
    RankByNearestPoint();
}

// Looks again at who can field the ball.
void cLivePlayAI::PredictBallInPlay()
{
    PredictPickups(0, 0);
}

// Clears the last play before live play of kind 2.
void cLivePlayAI::StartLivePlay2()
{
    ClearTasks();
    mPredictions.Reset();
    mSituation.mUnk0 = 4;
}

// Clears the last play before live play of kind 3, but keeps the play chosen at a base.
void cLivePlayAI::StartLivePlay3()
{
    LivePlayAction action = mPredictions.mAction;
    ClearTasks();
    mPredictions.Reset();
    mSituation.mUnk0 = 4;
    mPredictions.mAction = action;
}

// Clears the last play before live play of kind 4 and works out who can reach the ball.
void cLivePlayAI::StartLivePlay4()
{
    ClearTasks();
    mPredictions.Reset();
    mSituation.mUnk0 = 2;
    PredictPickups(0, 1);
}

// Sends the fielders to their places for a play and reports its name. Every play but 1
// also clears a mark of the pitcher's AI.
void cLivePlayAI::CoverPlay(int play)
{
    void (cLivePlayAI::*cover)() = gPlayCoverage[play];
    ReportPlay(play, gPlayNames[play]);
    (this->*cover)();
    if (play != 1)
        mScene->mUnk700->mPitcherAI->ReleasePitcherControl();
}

// Turns the first task of every fielder into the command they act on. A fielder without a task
// stands and faces the ball.
void cLivePlayAI::FillCommands(cFielderCommandSet* commands)
{
    COORD3 ballPosition = mBall->mPosition;
    for (cPositionIterator it(mScene, POSITIONS_FIELDERS);
         it.GetPosition() != cPositionIterator::END; ++it) {
        cPlayer* fielder = GetDefender(it.GetPosition());
        FielderTaskRecord* record = GetTasks(it.GetPosition());
        cFielderCommand* command = commands->Get(it.GetPosition());
        if (record->mList.mCount == 0) {
            COORD3 way = Subtract(ballPosition, fielder->mPosition);
            command->mCode = 3;
            command->SetDirection(way);
        } else {
            FielderTask& task = record->mList.mTasks[0];
            command->mCode = task.mUnk4;
            command->SetDestination(task.mUnk38);
            command->SetCatchPoint(task.mUnk44);
            command->SetVelocity(task.mUnk74);
            command->SetTime(task.mUnk84);
            command->mStartPace = task.mUnk8;
            command->mPace = task.mUnkC;
            command->mAllowance = task.mUnk10;
            command->mBase = task.mTargetBase;
            command->mTargetPlayer = task.mTargetPlayer;
            command->SetArrivalTime(task.mUnk88);
            command->SetRunSpeed(task.mUnk8C);
            command->mAnimation = task.mUnk14;
            command->mMoveMode = task.mUnk18;
            command->SetWallPoint(task.mUnk5C);
            command->SetOtherWallPoint(task.mUnk68);
            command->mUnk80 = task.mUnkA0;
            command->mStickPickup = task.mUnkB0;
            command->mTaskKind = task.mUnk20;
            command->mPlayKind = task.mUnk24;
            command->mUnk8C = task.mBobbles;
            command->mUnk90 = task.mDrops;
            command->mUnk94 = task.mFailsToCatch;
            command->mUnk98 = task.mUnkC0;
            if (task.mUnk94 == 1)
                command->SetDirection(task.mUnk50);
            if (task.mUnk98 == 1)
                fielder->SetThrowAimPoint(task.mUnk44);
            command->mUnk9C = task.mUnkC8;
            command->mUnkA0 = task.mUnkCC;
            command->mUnkA4 = task.mUnkD0;
            command->mUnkA8 = task.mUnkD4;
        }
    }
}

// Seconds that EndTask adds to the time a catch still has.
float gCatchTimeMargin = 1.0f / 12.0f;

// Called when a fielder's first task has run out of time. Returns whether it comes off their list.
// A catch gets more time while the ball will pass within 30 inches of where it is to be caught, and
// else somebody is sent after the ball. After a chase or a pickup the user's fielders are given out
// again, and the computer's fielder goes after the ball once more. Task 42 goes on.
bool cLivePlayAI::EndTask(FielderTaskRecord* record, int slot)
{
    FielderTask& task = record->mList.mTasks[0];
    if (task.UsesCatchAnimation() == 1) {
        float end = 0.0f;
        bool waiting = false;
        cPlayer* fielder = GetDefender(slot);
        cBallActor* ball = mBall;
        if (fielder->mActions) {
            cCatchGoal* goal = fielder->mActions->GetCatch();
            if (goal && goal->mStage == 4) {
                float left = goal->GetPlayTime();
                if (left > 0.0f) {
                    const float near = 30.0f * 30.0f;
                    COORD3 point = ball->GetPositionAfter(left);
                    COORD3 catchPoint = task.mUnk44;
                    if (LengthSquared(Subtract(point, catchPoint)) < near) {
                        waiting = true;
                        end = task.mUnk84 + left + gCatchTimeMargin;
                    }
                }
            }
        }
        if (waiting == 1)
            task.mUnk80 = end;
        else
            ChaseLooseBall(slot);
        return false;
    }
    if (task.mCode == 42)
        return false;
    if (task.mCode == 13 || task.mCode == 10 || task.mCode == 11) {
        if (task.mCode == 13) {
            cBallActor* ball = mBall;
            if (ball->mAttachedPlayer == 0
                && (ball->GetAction() == BALL_LOOSE || ball->GetAction() == BALL_THROWN)) {
                COORD3 position = ball->mPosition;
                COORD3 direction = Normalize(GetGroundPoint(ball->GetVelocityAfter(0.0f)));
                if (IsHeadedFor(position, direction, task.mUnk44, 0, 0) == false)
                    UpdateRunnerWatchForBallState(GetDefender(slot), ball);
            }
        }
        if (IsUserFielding() == 1) {
            ChaseLooseBallAsUser(slot);
        } else {
            record->Clear();
            ChaseLooseBall(slot);
        }
        return false;
    }
    if (task.mCode == 43) {
        cPlayer* fielder = GetDefender(slot);
        return true;
    }
    return true;
}

// Sends somebody after a ball that is loose. Slot is the fielder who lost it, or -1 for the one
// nearest to it. Returns the slot of the fielder who goes.
int cLivePlayAI::ChaseLooseBall(int slot)
{
    cBallActor* ball = mBall;
    float left = ball->GetRemainingTime();
    SetScheduledTime(left + mScene->GetFrameTime());
    if (IsUserFielding() == 1 && !IsSceneOptionMode2())
        return ChaseLooseBallAsUser(slot);
    if (slot == -1)
        slot = FindNearestDefender(Flatten(ball->mPosition), 0);
    if (ball->mAttachedPlayer) {
        int holder = ball->mAttachedPlayer->mInt460;
        if (holder != slot) {
            SelectTaskFielder(slot);
            ClearBothBaseAssignments(slot);
            ClearTrackedFielderSlot(slot);
            ClearSelectedTasks(1, 1);
            QueueTask41();
        }
        ClearBothBaseAssignments(holder);
        ClearTrackedFielderSlot(holder);
        RefreshFielderAssignments(holder, 0);
        mSituation.mSelectedFielderSlot = holder;
        return holder;
    }
    mSituation.mBaseTimes.Clear();
    ResetPositions();
    bool near = mSituation.mUnk0 == 1 && GetBallDistanceFromHome() < 1680.0f * 1680.0f;
    mSituation.mUnk0 = 2;
    mPredictions.mUnk0 = 0;
    mPredictions.mUnk4 = 0;
    mSituation.mUnk3C = 1;
    mSituation.mUnk2C = 0;
    mSituation.mUnk50 = 0;
    PredictBall();
    RollReactionDelays();
    PredictPickups(near, 0);
    mPredictions.mPositions[slot].mUnk54 = 0.0f;
    int next = -1;
    for (int i = 0; i <= 8; i++) {
        int candidate = mPredictions.mUnk448[i].mSlot;
        if (!FirstTaskUsesSelectedCatchPoint(candidate)) {
            next = candidate;
            break;
        }
    }
    if (next != slot) {
        SelectTaskFielder(slot);
        ClearSelectedTasks(0, 0);
        QueueTask41();
    }
    ClearBothBaseAssignments(next);
    ClearTrackedFielderSlot(next);
    SelectTaskFielder(next);
    ClearSelectedTasks(1, 1);
    FieldBall();
    AssignBaseCovers(0);
    AssignBackups(true);
    return next;
}

// Sends a fielder after a loose ball while a user plays the defense, and returns their slot. slot
// is the fielder the user has, or -1 for the one nearest to the ball. When no user plays the
// defense, ChaseLooseBall does it. When somebody holds the ball already, that fielder's assignments
// are worked out again, the user's fielder takes over their base, and -1 is returned. A planned
// catch in the air is given up once the ball is due on the ground, and for the pitcher also when
// the ball does not rise to 78 inches. On a foul ball, or with mUnk4C set, the user's fielder goes
// for it whoever is nearer. A ball slower than a mile an hour goes to the nearest fielder.
// Otherwise, except in automatic fielding, the user's fielder stays on it in two cases. The first
// is a catch planned within 30 feet of them, when the ball is headed for that point or, below 88
// miles an hour along the ground, is within 10 feet of them. The second is a ball headed for them
// from less than 20 feet away, or from less than 50 feet and within 20 degrees of them. When no
// catch is planned the second case only works out when they can meet the ball, and all the fielders
// are still ranked. After the ranking a first or third baseman stays on a ball that in a second
// will be in foul ground on their side and nearer home than their base. When the user has the
// pitcher, the ball goes slower than 85 miles an hour and an outfielder is ranked first, the best
// infielder in view goes whose nearest point on the ball's path is less than 0.95 seconds and 40
// feet away, if there is one. In the end the user's fielder still keeps the ball when the other one
// would be there no more than 0.3 seconds sooner, unless the way of the user's fielder is more than
// 1.2 times as long and the two ways differ by more than 15 feet, or unless the user has the hurt
// fielder and mUnk64 is set. When another fielder goes, the user gets that one, and the game runs
// them for the first 0.4 seconds, for 0.4 seconds past the pickup when that comes less than 0.6
// seconds later, or for 90 seconds in automatic fielding. When no catch is planned the others back
// up, and once the user's fielder has been in the animations of IsStandingAnimation for more than half a
// second, that includes the nearest two whatever they do. The bases are covered in any case.
int cLivePlayAI::ChaseLooseBallAsUser(int slot)
{
    cBallActor* ball = mBall;
    if (!IsUserFielding()) {
        mFielderAI->ClearSecondaryFielderSlots();
        mFielderAI->ClearPrimaryFielderSlots();
        return ChaseLooseBall(slot);
    }
    if (slot == -1)
        slot = FindNearestDefender(Flatten(ball->mPosition), 0);
    if (ball->mAttachedPlayer) {
        int holder = ball->mAttachedPlayer->mInt460;
        RefreshFielderAssignments(holder, 0);
        if (holder != slot) {
            SelectTaskFielder(slot);
            TradeBaseCover(holder);
        }
        mSituation.mSelectedFielderSlot = holder;
        return -1;
    }
    mSituation.mBaseTimes.Clear();
    bool early = mSituation.mUnk0 == 1;
    mSituation.mUnk0 = 2;
    mSituation.mUnk3C = 1;
    mSituation.mUnk50 = 0;
    if (mPredictions.mUnk0 == 1) {
        if (mScene->GetFrameTime() > mPredictions.mGroundTime) {
            mPredictions.mUnk0 = 0;
            mPredictions.mUnk4 = 0;
        } else if (slot == INFIELD_PITCHER) {
            const float low = 78.0f;
            if (ball->GetPeakHeight() < low) {
                mPredictions.mUnk0 = 0;
                mPredictions.mUnk4 = 0;
            }
        }
    }
    if (mSituation.mUnk4C == 1 || mSituation.mUnk18 == 1) {
        CatchWindows windows;
        windows.mBeforeBallpark = 1;
        BallMeetingPoint meeting;
        cPlayer* fielder = GetDefender(slot);
        FindCatchWindows(ball, mScene, &windows);
        FindEarliestMeeting(ball, fielder, &windows, &meeting);
        mPredictions.mPositions[slot].mUnk44 = mScene->GetFrameTime() + meeting.mTime;
        mPredictions.mPositions[slot].mUnk38 = ball->GetPositionAfter(meeting.mTime);
        mSituation.mSelectedFielderSlot = slot;
        mSituation.mUnk78 = mPredictions.mPositions[slot].mUnk44;
        mSituation.mUnk7C = mPredictions.mPositions[slot].mUnk38;
        SelectTaskFielder(slot);
        ClearBothBaseAssignments(slot);
        ClearTrackedFielderSlot(slot);
        ClearSelectedTasks(1, 1);
        QueueTask42(1);
        return slot;
    }
    COORD3 velocity = ball->GetVelocityAfter(0.0f);
    COORD3 position;
    int nearest = slot;
    bool choosing = true;
    float speed = Length(velocity) * (1.0f / 17.6f);
    position = ball->mPosition;
    if (speed < 1.0f) {
        nearest = FindNearestDefender(ball->mPosition, 0);
        choosing = false;
        float time = EstimateFielderArrivalTime(GetDefender(nearest), &position, 3);
        mPredictions.mPositions[nearest].mUnk44 = mScene->GetFrameTime() + time;
        mPredictions.mPositions[nearest].mUnk38 = ball->GetPositionAfter(time);
        if (nearest != slot) {
            float ownTime = EstimateFielderArrivalTime(GetDefender(slot), &position, 3);
            mPredictions.mPositions[slot].mUnk44 = mScene->GetFrameTime() + ownTime;
            mPredictions.mPositions[slot].mUnk38 = ball->GetPositionAfter(ownTime);
        }
    } else {
        cPlayer* fielder = GetDefender(nearest);
        if (mPredictions.mUnk0 == 1 && !IsSceneOptionMode2()) {
            const float close = 360.0f;
            float away = Length(Subtract(fielder->mPosition, mSituation.mUnk7C));
            if (away < close) {
                COORD3 direction = velocity;
                direction.y = 0.0f;
                const float slow = 88.0f;
                float groundSpeed = Length(direction) * (1.0f / 17.6f);
                direction = Normalize(direction);
                bool keeps = false;
                if (IsHeadedFor(ball->mPosition, direction, mSituation.mUnk7C, 0, 0) == 1) {
                    keeps = true;
                } else if (groundSpeed < slow) {
                    const float beside = 120.0f;
                    if (Length(Subtract(fielder->mPosition, position)) < beside)
                        keeps = true;
                }
                if (keeps == true) {
                    nearest = slot;
                    choosing = false;
                    mPredictions.mPositions[nearest].mUnk44 = mSituation.mUnk78;
                    mPredictions.mPositions[nearest].mUnk38 = mSituation.mUnk7C;
                    if (mPredictions.mPositions[nearest].mUnk44 < mScene->GetFrameTime())
                        mPredictions.mPositions[nearest].mUnk44 = mScene->GetFrameTime() + 0.1f;
                }
            }
        }
        if (choosing == true && !IsSceneOptionMode2()) {
            COORD3 direction = velocity;
            direction.y = 0.0f;
            direction = Normalize(direction);
            float distance;
            float cosine;
            if (IsHeadedFor(position, direction, fielder->mPosition, &distance, &cosine) == 1) {
                const float close = 240.0f;
                const float far = 600.0f;
                const float straight = 0.939692616f;
                bool stays = false;
                if (distance < close || (distance < far && cosine > straight))
                    stays = true;
                if (stays == true) {
                    nearest = slot;
                    if (mPredictions.mUnk0 == 1)
                        choosing = false;
                    CatchWindows windows;
                    windows.mBeforeBallpark = 1;
                    BallMeetingPoint meeting;
                    cPlayer* player = GetDefender(slot);
                    FindCatchWindows(ball, mScene, &windows);
                    FindEarliestMeeting(ball, player, &windows, &meeting);
                    mPredictions.mPositions[nearest].mUnk44 =
                        mScene->GetFrameTime() + meeting.mTime;
                    mPredictions.mPositions[nearest].mUnk38 =
                        ball->GetPositionAfter(meeting.mTime);
                }
            }
        }
    }
    if (choosing == true) {
        bool near = false;
        if (early == true)
            near = GetBallDistanceFromHome() < 1680.0f * 1680.0f;
        ResetPositions();
        PredictBall();
        if (IsSceneOptionMode2() == 1) {
            const float handicap = 0.25f;
            mPredictions.mPositions[slot].mUnk54 = handicap;
        }
        PredictPickups(near, 0);
        mPredictions.mPositions[slot].mUnk54 = 0.0f;
        nearest = mPredictions.mUnk448[0].mSlot;
        if (slot == INFIELD_FIRSTBASE) {
            COORD3 point = ball->GetPositionAfter(1.0f);
            COORD3 base = GetBasePosition(BASE_FIRST);
            if (point.x < 0.0f && point.z < base.z)
                nearest = INFIELD_FIRSTBASE;
        }
        if (slot == INFIELD_THIRDBASE) {
            COORD3 point = ball->GetPositionAfter(1.0f);
            COORD3 base = GetBasePosition(BASE_THIRD);
            if (point.z < 0.0f && point.x < base.x)
                nearest = INFIELD_THIRDBASE;
        }
        if (slot == INFIELD_PITCHER && !IsOutsideOutfield(nearest) && speed < 85.0f) {
            int i;
            for (i = 1; i < NUM_INFIELDERS + NUM_OUTFIELDERS; i++) {
                nearest = mPredictions.mUnk448[i].mSlot;
                if (IsOutsideOutfield(nearest) && IsFielderInView(nearest)) {
                    cPlayer* other = GetDefender(nearest);
                    float from = ball->mFlightTime;
                    float to = ball->GetRemainingTime();
                    COORD3 point = gZeroCoord3;
                    float time =
                        ball->FindNearestTime(Flatten(other->mPosition), from, to, &point, 0);
                    float distance = Length(Subtract(Flatten(other->mPosition), point));
                    if (time < 0.95f && distance < 480.0f)
                        break;
                }
            }
            if (i == NUM_INFIELDERS + NUM_OUTFIELDERS)
                nearest = mPredictions.mUnk448[0].mSlot;
        }
    }
    if (!(mSituation.mHurtFielder && mSituation.mHurtFielder->mInt460 == slot
          && mSituation.mUnk64 == 1)
        && nearest != slot) {
        cPlayer* own = GetDefender(slot);
        cPlayer* other = GetDefender(nearest);
        float ownDistance =
            Length(Subtract(own->mPosition, mPredictions.mPositions[slot].mUnk38));
        float otherDistance =
            Length(Subtract(other->mPosition, mPredictions.mPositions[nearest].mUnk38));
        DrawDebugSphere(mPredictions.mPositions[slot].mUnk38, cFloatColor(0, 250, 250, 255), 6.5f);
        DrawDebugSphere(mPredictions.mPositions[nearest].mUnk38, cFloatColor(0, 250, 250, 255),
                        6.5f);
        const float margin = 0.3f;
        float ownTime = mPredictions.mPositions[slot].mUnk44;
        float otherTime = mPredictions.mPositions[nearest].mUnk44;
        const float farther = 180.0f;
        const float times = 1.2f;
        bool keeps = otherTime >= ownTime - margin;
        float difference = Abs(ownDistance - otherDistance);
        float ratio = Abs(ownDistance / otherDistance);
        if (difference > farther && ratio > times)
            keeps = false;
        if (keeps == true)
            nearest = slot;
    }
    mSituation.mSelectedFielderSlot = nearest;
    mSituation.mUnk78 = mPredictions.mPositions[nearest].mUnk44;
    mSituation.mUnk7C = mPredictions.mPositions[nearest].mUnk38;
    if (nearest != slot) {
        SelectTaskFielder(slot);
        ClearSelectedTasks(0, 0);
        QueueTask41();
        SelectTaskFielder(nearest);
        ClearBothBaseAssignments(nearest);
        ClearTrackedFielderSlot(nearest);
        ClearSelectedTasks(1, 1);
        FieldBall();
        mFielderAI->ClearSecondaryFielderSlots();
        mFielderAI->ClearPrimaryFielderSlots();
        mFielderAI->AddSecondaryFielderSlot(nearest);
        mTimes.mOutfieldSwitches++;
        SetAssistTime(0.4f);
        const float longer = 0.6f;
        float left = mSituation.mUnk78 - mScene->GetFrameTime();
        if (left > mAssistTime && left - mAssistTime < longer)
            mAssistTime = left + 0.4f;
        if (IsSceneOptionMode2() == 1)
            mAssistTime = 90.0f;
    } else if (IsSceneOptionMode2() == 1) {
        ClearBothBaseAssignments(nearest);
        ClearTrackedFielderSlot(nearest);
        SelectTaskFielder(nearest);
        ClearSelectedTasks(1, 1);
        FieldBall();
        mSituation.mUnk0 = 2;
        mAssistTime = 90.0f;
    } else {
        mFielderAI->ClearSecondaryFielderSlots();
        mFielderAI->ClearPrimaryFielderSlots();
        mFielderAI->AddPrimaryFielderSlot(nearest);
        SelectTaskFielder(nearest);
        ClearSelectedTasks(0, 0);
        QueueTask42(0);
    }
    if (mPredictions.mUnk0 == 0) {
        cPlayer* fielder = GetDefender(nearest);
        bool exceptNearest = true;
        if (fielder->IsPrimaryFielder()) {
            if (IsStandingAnimation(fielder, 0)) {
                float now = mScene->GetFrameTime();
                if (mSituation.mUnk88 != nearest) {
                    mSituation.mUnk88 = nearest;
                    mSituation.mUnk8C = now;
                } else if (now - mSituation.mUnk8C > 0.5f) {
                    exceptNearest = false;
                }
            } else {
                mSituation.mUnk88 = -1;
                mSituation.mUnk8C = -1.0f;
            }
        }
        AssignBackups(exceptNearest);
    }
    AssignBaseCovers(1);
    return nearest;
}

// The player who holds the ball. With no holder it is the thrower of a thrown ball, until the time
// of the throw is known, or else 0.
cPlayer* cLivePlayAI::GetBallHolderOrThrower(cBallActor* ball)
{
    cPlayer* player = ball->mAttachedPlayer;
    if (player == 0 && ball->mAction == BALL_THROWN && ball->mThrowTimeKnown == 0)
        player = ball->mThrower;
    return player;
}

// Gives out the cover for each base, except in the throwing practice.
void cLivePlayAI::AssignBaseCovers(int option)
{
    if (!mScene->IsGameCannon()) {
        for (FieldBase base = BASE_FIRST; base < NUM_BASES; ++base)
            AssignBaseCover(base, option);
    }
}

// Gives out the cover for one base. When nobody covers it, somebody is found. A fielder who covers
// it already may be replaced by one who can be there sooner. The fielder that tasks are given to
// is the same after it as before.
void cLivePlayAI::AssignBaseCover(int base, int option)
{
    int previous = mTaskFielderSlot;
    BaseCoverNeeds needs(0, mScene->mUnk700->mFielderAI, mScene->mUnk700->mRunnerAI);
    needs.Find();
    int cover = mSituation.mBaseAssignments90.GetSlot(base);
    bool keep = needs.mBases[base].mNeeded == 0 && option == 0 && cover != -1;
    if (cover == -1 && !keep)
        FindBaseCover(base);
    else
        ImproveBaseCover(base, cover);
    SelectTaskFielder(previous);
}

// Finds a fielder to cover a base and sends them there. A free fielder whose play gives them that
// base comes first. Otherwise it is the nearest of the four who usually cover the base, and of
// the nine when none of those can. That search only takes the pitcher for second in a rundown, and
// then adds the square of 30 feet to their squared distance. Sent home with no runner bound for
// third or home, the pitcher watches the ball for 3 seconds first.
void cLivePlayAI::FindBaseCover(int base)
{
    cBallActor* ball = mBall;
    int cover = -1;
    for (cPositionIterator it(mScene, POSITIONS_FIELDERS);
         it.GetPosition() != cPositionIterator::END; ++it) {
        if (mSituation.mHurtFielder && mSituation.mHurtFielder->mInt460 == it.GetPosition())
            continue;
        if ((mPredictions.mAssignments + it.GetPosition())->mUnk0 == base
            && mSituation.mSelectedFielderSlot != it.GetPosition()
            && (mPredictions.mAssignments + it.GetPosition())->mOtherFlag == 0
            && mSituation.mBaseAssignments90.FindLastAssignedBase(it.GetPosition()) == -1
            && IsFreeToCover(it.GetPosition(), base) == 1) {
            if (mSituation.mBaseAssignmentsA4.GetSlot(base) == it.GetPosition())
                mSituation.mBaseAssignmentsA4.Clear(base);
            SelectTaskFielder(it.GetPosition());
            ClearTrackedFielderSlot(it.GetPosition());
            ClearSelectedTasks(0, 1);
            QueueBaseCoverTask(base, 1);
            cover = it.GetPosition();
        }
        if (cover != -1)
            break;
    }
    if (cover == -1) {
        float nearest = 0.0f;
        COORD3 point = GetBaseCoords(base);
        int found = -1;
        int slots[13];
        int i;
        for (i = 0; i < 13; i++) {
            if (i < 4)
                slots[i] = kBaseCoverSlots[base][i];
            else
                slots[i] = i - 4;
        }
        for (i = 0; i < 13; i++) {
            int slot = slots[i];
            if (i == 4 && found != -1)
                break;
            if (mSituation.mHurtFielder && mSituation.mHurtFielder->mInt460 == slot)
                continue;
            if (mSituation.mBaseAssignments90.FindLastAssignedBase(slot) != -1)
                continue;
            if (mPredictions.mAssignments[slot].mOtherFlag)
                continue;
            cPlayer* fielder = GetDefender(slot);
            if (ball->mAttachedPlayer == fielder)
                continue;
            if (mSituation.mInRundown != 1 && slot == INFIELD_PITCHER && base == BASE_SECOND)
                continue;
            float distance = FlatLengthSquared(Subtract(point, fielder->mPosition));
            if (slot == INFIELD_PITCHER && base == BASE_SECOND)
                distance += FEET_SQUARED(30.0f);
            if (found != -1 && distance >= nearest)
                continue;
            if (mSituation.mSelectedFielderSlot == slot || FirstTaskUsesSelectedCatchPoint(slot))
                continue;
            if (GetTasks(slot)->mList.IsForBase())
                continue;
            if (slot == INFIELD_PITCHER && mSituation.mUnk34 != 0)
                continue;
            nearest = distance;
            found = slot;
        }
        if (found != -1) {
            SelectTaskFielder(found);
            ClearBothBaseAssignments(found);
            ClearTrackedFielderSlot(found);
            ClearSelectedTasks(1, 1);
            if (found == INFIELD_PITCHER && base == BASE_HOME
                && !HasRunnerForBaseTest(5, BASE_THIRD, 0)
                && !HasRunnerForBaseTest(5, BASE_HOME, 0))
                QueueWatchTask(3.0f, 2, 3);
            QueueBaseCoverTask(base, 1);
        }
    }
}

// Keeps the fielder who covers a base going there, and gives the base to one who can run there
// sooner. Only a free fielder without the ball whose play has them cover that base can take over.
// Nobody does when the out to go for is at the base, or when the play of the one who covers it
// has them there as well.
void cLivePlayAI::ImproveBaseCover(int base, int slot)
{
    if (GetDefender(slot)->mHeldBall == 0) {
        bool idle = false;
        FielderTaskList& tasks = GetTasks(slot)->mList;
        if (tasks.mCount == 0 || tasks.mTasks[0].mCode == 23 || tasks.mTasks[0].mCode == 41
            || tasks.mTasks[0].mCode == 37 || tasks.mTasks[0].mCode == 14
            || tasks.mTasks[0].mCode == 18)
            idle = true;
        if (idle == true) {
            SelectTaskFielder(slot);
            ClearTrackedFielderSlot(slot);
            ClearSelectedTasks(0, 1);
            QueueBaseCoverTask(base, 1);
        }
    }
    if (mSituation.mOutCandidates.GetBase() == base)
        return;
    if (mPredictions.mAssignments[slot].mFlag && mPredictions.mAssignments[slot].mUnk0 == base)
        return;
    for (cPositionIterator it(mScene, POSITIONS_FIELDERS);
         it.GetPosition() != cPositionIterator::END; ++it) {
        if (it.GetPosition() == slot)
            continue;
        if ((mPredictions.mAssignments + it.GetPosition())->mFlag == 1
            && (mPredictions.mAssignments + it.GetPosition())->mUnk0 == base) {
            cPlayer* other = GetDefender(it.GetPosition());
            cPlayer* fielder = GetDefender(slot);
            if (mBall->mAttachedPlayer != other) {
                float time = fielder->GetRunTime(GetBasePosition(base), 3, 7);
                float otherTime = other->GetRunTime(GetBasePosition(base), 3, 7);
                if (time > otherTime && IsFreeToCover(it.GetPosition(), base) == 1) {
                    ClearBothBaseAssignments(it.GetPosition());
                    ClearBothBaseAssignments(slot);
                    mSituation.mBaseAssignments90.SetSlot(base, it.GetPosition());
                    SelectTaskFielder(it.GetPosition());
                    ClearTrackedFielderSlot(it.GetPosition());
                    ClearSelectedTasks(0, 1);
                    cPlayer* holder = mBall->mAttachedPlayer;
                    if (holder && slot != holder->mInt460) {
                        SelectTaskFielder(slot);
                        ClearSelectedTasks(1, 0);
                        QueueStepOffBaseTask(base, it.GetPosition());
                    }
                    SelectTaskFielder(it.GetPosition());
                    QueueBaseCoverTask(base, 1);
                }
            }
        }
    }
}

// Releases the fielder's last assignment from either live-play base list.
bool cLivePlayAI::ClearBothBaseAssignments(int slot)
{
    bool cleared = false;
    int base = mSituation.mBaseAssignments90.FindLastAssignedBase(slot);
    if (base != -1) {
        cleared = true;
        mSituation.mBaseAssignments90.Clear(base);
    }
    base = mSituation.mBaseAssignmentsA4.FindLastAssignedBase(slot);
    if (base != -1) {
        cleared = true;
        mSituation.mBaseAssignmentsA4.Clear(base);
    }
    return cleared;
}

// Whether a fielder can cover a base. One with no tasks can. One the user controls cannot, nor one
// whose tasks are all of the kind the ball task search skips, and a task that comes first rules it
// out unless it is to go to that base.
bool cLivePlayAI::IsFreeToCover(int slot, int base)
{
    FielderTaskList& tasks = GetTasks(slot)->mList;
    if (tasks.mCount > 0) {
        if (mFielderAI->HasActivePrimaryFielderSlot(slot) == 1
            || mFielderAI->HasActiveSecondaryFielderSlot(slot) == 1)
            return false;
        FielderTask* task = 0;
        int i;
        for (i = 0; i < tasks.mCount; i++) {
            task = &tasks.mTasks[i];
            if (task->IsSkippedInBallTaskSearch() != 1)
                break;
        }
        if (i < tasks.mCount
            && ((!task->HasPriorityAssignment() && task->mUnk4 != 31)
                || (task->mCode == 16 && task->mTargetBase == base)))
            return true;
    } else {
        return true;
    }
    return false;
}

// Whether the fielder at a base should get ready for the ball, and who has it for them. In a
// rundown that is so at both of its bases. Otherwise somebody else has to have the ball, be about
// to get a throw or be the one chosen to catch it, with a runner bound for the base. Then the ball
// has to come from within 20 feet of the base and be slower than 5 miles an hour, or come from
// within 100 feet of it and be held or about to be.
bool cLivePlayAI::ShouldAwaitBall(int slot, int base, cBallActor* ball, cPlayer** player)
{
    if (mSituation.mInRundown == 1
        && (mSituation.mRundown.mEntries[0].mUnk8 == base
            || mSituation.mRundown.mEntries[1].mUnk8 == base)) {
        *player = GetBallPlayerFor(ball, GetDefender(slot));
        return true;
    }
    *player = 0;
    if (ball->mAttachedPlayer && ball->mAttachedPlayer->mInt460 != slot)
        *player = ball->mAttachedPlayer;
    else if (ball->mAction == BALL_THROWN && ball->mReceiver && ball->mReceiver->mInt460 != slot)
        *player = ball->mReceiver;
    else if (mSituation.mSelectedFielderSlot != -1 && mSituation.mSelectedFielderSlot != slot)
        *player = GetDefender(mSituation.mSelectedFielderSlot);
    bool await = false;
    if (*player && HasRunnerForBaseTest(5, base, 0) == 1) {
        const float reach = FEET_SQUARED(100.0f);
        const float near = FEET_SQUARED(20.0f);
        const float slow = 5.0f;
        cBallActor* live = GetBall();
        COORD3 point = PredictThrowOrigin(live, GetDefender(slot), base, 0);
        float distance = FlatLengthSquared(Subtract(point, GetBasePosition(base)));
        float speed = Length(live->GetVelocityAfter(0.0f)) / 17.6f;
        if (distance < near && speed < slow)
            await = true;
        else if (distance < reach && IsBallHeldOrCatchImminent() == 1)
            await = true;
    }
    return await;
}

// Lets the user's fielder with the ball take over a base from the fielder who covers it, once they
// have been within eleven feet of it for 1.5 seconds, or at once with a runner close to it.
bool cLivePlayAI::GiveBaseToBallHolder(int base, int slot)
{
    bool given = false;
    if (IsUserFielding() == 1) {
        cPlayer* holder = mBall->mAttachedPlayer;
        if (holder) {
            int holderSlot = holder->mInt460;
            if (mFielderAI->HasActivePrimaryFielderSlot(holderSlot) == 1 && holderSlot != slot) {
                COORD3 basePoint = kBasePositions[base];
                COORD3 here = GetGroundPoint(holder->GetHipsAtTime(0.2f));
                float distance = FlatLengthSquared(Subtract(basePoint, here));
                if (distance < 360.0f * 360.0f) {
                    int near = -1;
                    if (distance < 132.0f * 132.0f)
                        near = base;
                    cPlayerRunnerWatch* watch = holder;
                    watch->SetNearBase(near);
                    float wait = 0.0f;
                    if (!mScene->mUnk700->mRunnerAI->FindClosestRunnerToBase(base))
                        wait = 1.5f;
                    if (watch->mInt9C == base
                        && mScene->GetFrameTime() - watch->mFloatA0 >= wait) {
                        mSituation.mBaseAssignments90.Clear(base);
                        mSituation.mBaseAssignments90.SetSlot(base, holderSlot);
                        given = true;
                        SelectTaskFielder(slot);
                        ClearSelectedTasks(1, 0);
                        QueueStepOffBaseTask(base, holderSlot);
                    }
                }
            }
        }
    }
    return given;
}

// Takes a base back from the user's fielder once they have been away from it for half a second,
// and gives the bases out again. Away is over 25 feet, or over 15 feet while a runner needs the
// base covered. Returns whether the base was taken back.
bool cLivePlayAI::TakeBackLeftBase(int base, int slot)
{
    bool taken = false;
    if (IsUserFielding() == 1) {
        cPlayer* fielder = GetDefender(slot);
        COORD3 basePoint = kBasePositions[base];
        COORD3 here = GetGroundPoint(fielder->GetHipsAtTime(0.2f));
        float distance = FlatLengthSquared(Subtract(basePoint, here));
        BaseCoverNeeds needs(0, mScene->mUnk700->mFielderAI, mScene->mUnk700->mRunnerAI);
        needs.Find();
        float reach = needs.mBases[base].mNeeded == 1 ? FEET_SQUARED(15.0f) : FEET_SQUARED(25.0f);
        int at = distance < reach ? base : -1;
        cPlayerRunnerWatch& watch = *fielder;
        watch.SetNearBase(at);
        if (watch.mInt9C == -1 && mScene->GetFrameTime() - watch.mFloatA0 >= 0.5f) {
            mSituation.mBaseAssignments90.Clear(base);
            taken = true;
            AssignBaseCovers(1);
        }
    }
    return taken;
}

// Releases the last base assigned to the fielder and reports whether an assignment existed.
bool cLivePlayAI::ClearFielderBaseAssignment(int slot)
{
    bool cleared = false;
    int base = mSituation.mBaseAssignmentsA4.FindLastAssignedBase(slot);
    if (base != -1) {
        cleared = true;
        mSituation.mBaseAssignmentsA4.Clear(base);
    }
    return cleared;
}

// Finds a second fielder for each base of a rundown that has only its cover, and sends them to
// back it up. It is the nearest of the four who usually cover the base who has no base yet, and of
// the nine when none of those can. The square of 20 feet is added to the squared distance of an
// outfielder, and of the pitcher for second.
void cLivePlayAI::FindRundownBackups(int from, int to)
{
    cBallActor* ball = mBall;
    int previous = mTaskFielderSlot;
    for (int side = 0; side < 2; side++) {
        int base = side == 0 ? from : to;
        if (mSituation.mBaseAssignmentsA4.GetSlot(base) == -1) {
            float nearest = 0.0f;
            COORD3 point = GetBasePosition(base);
            int found = -1;
            int slots[13];
            int i;
            for (i = 0; i < 13; i++) {
                if (i < 4)
                    slots[i] = kBaseCoverSlots[base][i];
                else
                    slots[i] = i - 4;
            }
            for (i = 0; i < 13; i++) {
                int slot = slots[i];
                if (i == 4 && found != -1)
                    break;
                if (slot == INFIELD_PITCHER && base == BASE_SECOND && mSituation.mInRundown == 0)
                    continue;
                if (mSituation.mBaseAssignments90.FindLastAssignedBase(slot) != -1)
                    continue;
                int backup = mSituation.mBaseAssignmentsA4.FindLastAssignedBase(slot);
                bool taken = backup == from || backup == to;
                if (taken)
                    continue;
                cPlayer* fielder = GetDefender(slot);
                if (ball->mAttachedPlayer == fielder)
                    continue;
                float distance =
                    FlatLengthSquared(Subtract(point, Flatten(fielder->mPosition)));
                if ((slot == INFIELD_PITCHER && base == BASE_SECOND) || IsOutfieldSlot(slot) == 1)
                    distance += FEET_SQUARED(20.0f);
                if (found != -1 && distance >= nearest)
                    continue;
                nearest = distance;
                found = slot;
            }
            int old = mSituation.mBaseAssignmentsA4.FindLastAssignedBase(found);
            if (old != -1)
                mSituation.mBaseAssignmentsA4.Clear(old);
            SelectTaskFielder(found);
            ClearTrackedFielderSlot(found);
            ClearSelectedTasks(1, 1);
            QueueAlternateBaseTask(base, 2, 3);
        }
    }
    SelectTaskFielder(previous);
}

// Whether a fielder may take over a base: when they cover it already, or its coverer is after a ball
// that is to be caught over 12 feet from it.
bool cLivePlayAI::CanTakeBase(int base, int slot)
{
    bool can = false;
    int coverSlot = mSituation.mBaseAssignments90.GetSlot(base);
    if (coverSlot == slot) {
        can = true;
    } else if (coverSlot != -1) {
        FielderTaskList& tasks = GetTasks(coverSlot)->mList;
        FielderTask* task = 0;
        int i;
        for (i = 0; i < tasks.mCount; i++) {
            task = &tasks.mTasks[i];
            if (task->IsSkippedInBallTaskSearch() != 1)
                break;
        }
        if (i < tasks.mCount && task->HasBallTarget() == 1) {
            COORD3 point = gNoCoords;
            if (task->mUseSelectedCatchPoint == 1)
                point = mSituation.mUnk7C;
            else
                point = task->mUnk44;
            if (FlatDistanceSquared(point, GetBasePosition(base)) > 144.0f * 144.0f)
                can = true;
        }
    }
    return can;
}

// Sets the fielders up for a runner caught between two bases: a cover and a backup for each, and
// the outfielders closer in. With the computer in the field the bases stay as given out while the
// rundown is between the same two.
void cLivePlayAI::AssignRundownCovers(int from, int to)
{
    LivePlayRundown& rundown = mSituation.mRundown;
    bool same = (from == rundown.mEntries[0].mUnk8 || from == rundown.mEntries[1].mUnk8)
        && (to == rundown.mEntries[0].mUnk8 || to == rundown.mEntries[1].mUnk8);
    if (!same || IsUserFielding() == 1) {
        mSituation.mRundown.mEntries[0].mUnk8 = from;
        mSituation.mRundown.mEntries[1].mUnk8 = to;
        AssignBaseCovers(1);
        FindRundownBackups(from, to);
        mSituation.mRundown.mEntries[0].mUnk0 = mSituation.mBaseAssignments90.GetSlot(from);
        mSituation.mRundown.mEntries[0].mUnk4 = mSituation.mBaseAssignmentsA4.GetSlot(from);
        mSituation.mRundown.mEntries[1].mUnk0 = mSituation.mBaseAssignments90.GetSlot(to);
        mSituation.mRundown.mEntries[1].mUnk4 = mSituation.mBaseAssignmentsA4.GetSlot(to);
    }
    BringOutfieldersIn();
}

// Has the fielders near a loose ball back up the one who goes for it. They are ranked by how far
// they are from where the ball will be a second and a half after it is due to be fielded. An
// infielder counts as 30 feet farther on a batted ball, and the hurt fielder as 1000 feet. One who
// has no task or only watches the ball (task 23) backs up when they are among the nearest two, and
// one who backs up already (task 29) when they are among the nearest three. Both also do among the
// nearest six when they are less than 70 feet away. One whose remaining time is 1 gets a new task
// only when they are over 40 feet from its spot. The rest of these two groups face the ball and
// look for something to do. A fielder on any other task that is not a catch backs up when they are
// among the nearest two, unless exceptNearest is set, or when they are among the nearest three,
// less than 70 feet away and not on a task that goes first. When a user plays the defense and
// nobody was sent, the one nearest to the pickup point is, out of those who have no task, watch the
// ball or have task 14. The pitcher is left out of that.
void cLivePlayAI::AssignBackups(bool exceptNearest)
{
    const float near = 840.0f;
    LivePlayRank ranks[NUM_INFIELDERS + NUM_OUTFIELDERS];
    int places[NUM_INFIELDERS + NUM_OUTFIELDERS];
    cBallActor* ball = mBall;
    float time = mSituation.mUnk78 + 1.5f;
    COORD3 point = ball->GetPositionAfter(time - mScene->GetFrameTime());
    cPositionIterator it(mScene, POSITIONS_FIELDERS);
    for (; it.GetPosition() != cPositionIterator::END; ++it) {
        cPlayer* fielder = GetDefender(it.GetPosition());
        (ranks + it.GetPosition())->mSlot = it.GetPosition();
        (ranks + it.GetPosition())->mDistance = Length(Subtract(fielder->mPosition, point));
        if (IsOutsideOutfield(it.GetPosition()) == 1 && ball->mAction == BALL_HIT)
            (ranks + it.GetPosition())->mDistance += 360.0f;
        if (mSituation.mHurtFielder == fielder)
            (ranks + it.GetPosition())->mDistance += 12000.0f;
    }
    qsort(ranks, NUM_INFIELDERS + NUM_OUTFIELDERS, sizeof(LivePlayRank),
          CompareLivePlayScoresAndDistances);
    for (int i = 0; i < NUM_INFIELDERS + NUM_OUTFIELDERS; i++)
        places[ranks[i].mSlot] = i;
    int backups = 0;
    int nearest = -1;
    for (it.Restart(POSITIONS_FIELDERS); it.GetPosition() != cPositionIterator::END; ++it) {
        FielderTaskRecord* record = GetTasks(it.GetPosition());
        FielderTask* task = 0;
        int code = 23;
        int catches = 0;
        if (record->mList.mCount != 0) {
            task = &record->mList.mTasks[0];
            code = task->mCode;
            catches = task->mUseSelectedCatchPoint;
        }
        int place = *(places + it.GetPosition());
        if (code == 29 || code == 23) {
            bool backsUp = place <= (code == 29 ? 2 : 1)
                           || (place <= 5 && ranks[place].mDistance < near);
            if (backsUp == true) {
                if (nearest == -1 || place < places[nearest])
                    nearest = it.GetPosition();
                if (task && task->mRemainingTime == 1.0f) {
                    cPlayer* fielder = GetDefender(it.GetPosition());
                    COORD3 spot = task->mUnk38;
                    COORD3 position = fielder->mPosition;
                    float distance = GroundLengthSquared(Subtract(spot, position));
                    const float far = FEET_SQUARED(40.0f);
                    if (distance > far) {
                        backups++;
                        SelectTaskFielder(it.GetPosition());
                        ClearSelectedTasks(0, 0);
                        QueueTask29(3, 4);
                    }
                } else {
                    backups++;
                    SelectTaskFielder(it.GetPosition());
                    ClearSelectedTasks(0, 0);
                    QueueTask29(3, 4);
                }
            } else {
                SelectTaskFielder(it.GetPosition());
                ClearSelectedTasks(0, 0);
                QueueTask41();
            }
        } else if (!catches) {
            bool backsUp = false;
            int mode = 1;
            int option = 2;
            if (place <= 1 && !exceptNearest) {
                backsUp = true;
                mode = 3;
                option = 4;
            } else if (place <= 2 && ranks[place].mDistance < near
                       && (task == 0 || !task->HasPriorityAssignment())) {
                backsUp = true;
            }
            if (backsUp == true) {
                backups++;
                SelectTaskFielder(it.GetPosition());
                ClearSelectedTasks(0, 0);
                QueueTask29(mode, option);
            }
        }
    }
    if (IsUserFielding() == 1 && backups == 0) {
        COORD3 point = mSituation.mUnk7C;
        float best = 0.0f;
        int slot = -1;
        for (it.Restart(POSITIONS_BEHIND_PITCHER); it.GetPosition() != cPositionIterator::END;
             ++it) {
            FielderTaskRecord* record = GetTasks(it.GetPosition());
            bool isFree = false;
            if (record->mList.mCount == 0)
                isFree = true;
            else if (record->mList.mTasks[0].mCode == 23 || record->mList.mTasks[0].mCode == 14)
                isFree = true;
            if (isFree == true) {
                float distance = GroundLengthSquared(
                    Subtract(GetDefender(it.GetPosition())->mPosition, point));
                if (slot == -1 || distance < best) {
                    slot = it.GetPosition();
                    best = distance;
                }
            }
        }
        if (slot != -1) {
            SelectTaskFielder(slot);
            ClearSelectedTasks(0, 0);
            QueueTask29(3, 4);
        }
    }
}

// Notes when and where the fielder the user now controls meets the ball. When somebody has the ball
// it is where that player stands.
void cLivePlayAI::SelectFielderCatchPoint(int slot)
{
    cBallActor* ball = GetBall();
    if (ball->mAttachedPlayer) {
        mSituation.mUnk78 = 0.0f;
        mSituation.mUnk7C = ball->mAttachedPlayer->mPosition;
    } else {
        PredictBall();
        PredictCatches();
        RollReactionDelays();
        RankByNearestPoint();
        PredictPickups(0, 0);
        if (mPredictions.mPositions[slot].mUnk0 == 1) {
            mSituation.mUnk78 = mPredictions.mPositions[slot].mUnk18;
            mSituation.mUnk7C = mPredictions.mPositions[slot].mUnk8;
        } else {
            mSituation.mUnk78 = mPredictions.mPositions[slot].mUnk44;
            mSituation.mUnk7C = mPredictions.mPositions[slot].mUnk38;
        }
    }
}

// The first queued task can select the shared catch point for this fielder.
bool cLivePlayAI::FirstTaskUsesSelectedCatchPoint(int slot)
{
    FielderTaskRecord* records = mTasks.mRecords;
    FielderTaskRecord* record = records + slot;
    if (record->mList.mCount != 0 && record->mList.mTasks[0].mUseSelectedCatchPoint == 1)
        return true;
    return false;
}

// Starts a rundown when the fielder with the ball has a runner caught between bases, whom runner
// gets. The fielder has to be within 20 feet of a base, and unless a user is in the field they may
// have only one out to go for. Of the runners who are not safe, forced or done, the leading one who
// left that base for the next or comes back to the one before it is caught, if the out is on them
// and they have covered from 1.6 to 45 of the 90 feet. A runner on move 17 or in animation 14 or 19
// is not.
bool cLivePlayAI::StartRundown(cPlayer** runner)
{
    cPlayer* holder = mBall->mAttachedPlayer;
    if (!holder)
        return false;
    int nearBase = holder->GetNearestBase(0);
    if (!IsUserFielding() && mSituation.mOutCandidates.mCount > 1)
        return false;
    const float reach = 240.0f * 240.0f;
    if (FlatDistanceSquared(holder->mPosition, kBasePositions[nearBase]) > reach)
        return false;
    RunnerForecast* forecast;
    int from = -1;
    int to;
    bool found = false;
    for (ePlayerSlot slot = kSlotRunnerThird; slot >= kSlotBatter; --slot) {
        forecast = mSituation.mEstimates.GetRunner(slot);
        to = forecast->mBase;
        if (forecast->mPlayer && forecast->mForceBase == -1) {
            cPlayerRunner* movement = forecast->mPlayer;
            if (!movement->IsSafe() && !movement->mFlag04_2) {
                if ((forecast->mAdvancing == 1 && forecast->mLastBase == nearBase) ||
                    (forecast->mAdvancing == 0 && forecast->mLastBase == nearBase - 1))
                    found = true;
                if (found == true) {
                    int last = forecast->mLastBase;
                    from = last == to ? to + 1 : last;
                    break;
                }
            }
        }
    }
    if (!found)
        return false;
    cPlayer* caught = mSituation.mOutCandidates.GetRunner();
    if (caught != forecast->mPlayer)
        return false;
    float nearest = 1.6f / 90.0f;
    const float farthest = 0.5f;
    if (forecast->mProgress < nearest || forecast->mProgress > farthest || caught->mInt5B4 == 17 ||
        IsAnimationCode14Or19(caught, 0) == 1)
        return false;
    mSituation.mInRundown = 1;
    AssignRundownCovers(from, to);
    forecast->mPlayer->SetFlag04_3(1);
    RaiseChaseRunner(holder, forecast->mPlayer);
    *runner = forecast->mPlayer;
    return true;
}

// Whether the fielder with the ball looks the runner on third back before the play on another
// runner. With at most one out they do when that is the batter, forced to first, or a runner who has
// to tag up, and there are 0.6 seconds to spare, or 0.9 seconds in one kind of animation. For the
// batter they look only while the runner is off third. Gives the runner in selected.
bool cLivePlayAI::ShouldLookRunnerBack(cPlayer** selected)
{
    RunnerForecast& record =
        mSituation.mEstimates.mRunners[kSlotRunnerThird - kSlotBatter];
    if (record.mPlayer) {
        if (record.mPlayer == mSituation.mOutCandidates.GetRunner())
            return false;
        if (mScene->mBackend->mGame.mState->GetOuts() <= 1) {
            if (mSituation.mOutCandidates.IsFirstAndBatter() == 1)
                return false;
            if (mSituation.mEstimates.mOutChances[kSlotRunnerThird - kSlotBatter].mNotClose) {
                cPlayer* runner = mSituation.mOutCandidates.GetRunner();
                if (runner) {
                    cPlayerRunner* state = runner;
                    if (state->GetForceBase(0) == -1)
                        return false;
                    if (runner->mSlot != kSlotBatter && state->mTagUpBase == -1)
                        return false;
                    if (mSituation.mOutCandidates.GetRunner()->mSlot != kSlotBatter
                        || record.mPlayer->mInt3C != 2) {
                        const float usual = 0.6f;
                        const float slow = 0.9f;
                        cPlayer* holder = mScene->mBall->mAttachedPlayer;
                        float needed = usual;
                        if (IsRunningAnimation(holder, 0) == 1)
                            needed = slow;
                        if (mSituation.mOutCandidates.GetMargin() >= needed) {
                            *selected = record.mPlayer;
                            return true;
                        }
                    }
                }
            }
        }
    }
    return false;
}

// Rechecks a fielder's assignments after a live-play change.
void cLivePlayAI::RefreshFielderAssignments(int slot, int option)
{
    PlayBall(slot, option);
}

// Decides what the fielder with the ball does next. They go for the likeliest out: by a throw, by
// a relay, by running to the base or at the runner, or with a rundown. A backup over 15 feet
// nearer to the base than its cover takes the cover's place. With no out to go for the play winds
// down for the pitcher. Anyone else walks the ball in when it is within 140 feet of home or nobody
// is on base, and otherwise plays for the base the leading runner is bound for. They also walk it
// in when the out is not close, by over 0.75 seconds or under -0.1, unless it is an outfielder
// with the ball 185 feet or more from home. With the side out the play ends. A user's fielder does
// what the user asked for instead. Unless option is 1 the estimates of the outs are worked out
// again first.
void cLivePlayAI::PlayBall(int slot, int option)
{
    if (option != 1)
        UpdateEstimates(1);
    ChooseOut(1, 1);
    mSituation.mBaseTimes.Clear();
    mSituation.mUnk70 = 0;
    mSituation.mUnk88 = -1;
    mSituation.mUnk8C = 1.0f;
    if (mSituation.mSelectedFielderSlot != -1 && mSituation.mSelectedFielderSlot != slot) {
        FielderTaskRecord* record = GetTasks(mSituation.mSelectedFielderSlot);
        if (record->mList.mCount > 0 && record->mList.mTasks[0].HasBallTarget() == 1) {
            SelectTaskFielder(mSituation.mSelectedFielderSlot);
            ClearSelectedTasks(0, 0);
            QueueTask41();
        }
    }
    if (GetOutCount() > 2) {
        EndPlayForThirdOut(slot);
        return;
    }
    if (IsUserFielding() == 1 && mFielderAI->HasActivePrimaryFielderSlot(slot) == 1) {
        if (!ApplyUserBaseCommand(slot)) {
            SelectTaskFielder(slot);
            ClearTrackedFielderSlot(slot);
            ClearSelectedTasks(0, 1);
            QueueTask43(1);
        }
        return;
    }
    AssignBaseCovers(0);
    int cover;
    int leadCover = -1;
    int base = mSituation.mOutCandidates.GetBase();
    if (base != -1) {
        cover = mSituation.mBaseAssignments90.GetSlot(base);
        if (cover != -1) {
            int other = mSituation.mBaseAssignmentsA4.GetSlot(base);
            if (other != -1) {
                cPlayer* second = GetDefender(other);
                cPlayer* first = GetDefender(cover);
                const float lead = 180.0f;
                float secondDistance = Length(Subtract(kBasePositions[base], second->mPosition));
                float firstDistance = Length(Subtract(kBasePositions[base], first->mPosition));
                if (secondDistance + lead < firstDistance) {
                    mSituation.mBaseAssignments90.Clear(base);
                    mSituation.mBaseAssignmentsA4.Clear(base);
                    SelectTaskFielder(other);
                    ClearSelectedTasks(1, 1);
                    QueueBaseCoverTask(base, 1);
                    SelectTaskFielder(cover);
                    ClearSelectedTasks(1, 1);
                    QueueAlternateBaseTask(base, 2, 3);
                    cover = other;
                }
            }
        } else {
            AssignBaseCovers(0);
            cover = mSituation.mBaseAssignments90.GetSlot(base);
            if (cover == -1) {
                if (mPredictions.mAssignments[slot].mFlag == 1) {
                    if (mPredictions.mAssignments[slot].mUnk0 == base)
                        cover = slot;
                    else
                        cover = INFIELD_FIRSTBASE;
                } else {
                    cover = INFIELD_FIRSTBASE;
                }
            }
        }
    } else {
        if (slot == INFIELD_PITCHER) {
            StartPitcherTasks(0);
            return;
        }
        const float near = FEET_SQUARED(140.0f);
        if (GetBallDistanceFromHome() < near || !HasRunnerForTest(0)) {
            const float wait = 0.3f;
            SelectTaskFielder(slot);
            ClearSelectedTasks(0, 1);
            QueueTask34(wait, 0, 0);
            return;
        }
        cPlayer* runner = 0;
        int destination = FindLeadingRunnerDestination(&runner);
        if (destination == -1)
            destination = BASE_SECOND;
        mSituation.mOutCandidates.mNotClose = 1;
        mSituation.mOutCandidates.mCurrent = 0;
        mSituation.mOutCandidates.mEntries[0].mBase = destination;
        mSituation.mOutCandidates.mEntries[0].mKind = OUT_BY_THROW;
        mSituation.mOutCandidates.mEntries[0].mRunner = runner;
        base = destination;
        BaseFielderAssignments& covers = mSituation.mBaseAssignments90;
        if (base != -1)
            leadCover = covers.mSlots[base];
        cover = leadCover;
        if (cover == -1)
            cover = INFIELD_PITCHER;
    }
    if (mSituation.mUnk0 == 5)
        RaiseEvent(&mScene->mSceneEventNode, BASEBALLEVENT_POSSIBLE_PLAY_RESTART, 0, 0, 0);
    if (mSituation.mOutCandidates.IsByRelay() == 1) {
        int relay = PickRelayMan(base, slot, 0);
        if (relay != -1) {
            cover = relay;
            SelectTaskFielder(slot);
            ClearTrackedFielderSlot(slot);
            ClearSelectedTasks(0, 1);
            ThrowToFielder(slot, -1, cover, 0);
            QueueTask41();
            return;
        }
    } else if (mSituation.mOutCandidates.GetChancePlay() == 1) {
        SelectTaskFielder(slot);
        ClearAdditionalFielderSlot(slot);
        ClearSelectedTasks(0, 0);
        ThrowToFielder(slot, -1, GetAdditionalFielderSlot(), 0);
        QueueTask41();
        return;
    }
    cPlayer* caught = 0;
    if (StartRundown(&caught) == 1) {
        SelectTaskFielder(slot);
        ClearBothBaseAssignments(slot);
        ClearSelectedTasks(1, 1);
        QueueTask26(caught);
        mPredictions.mAssignments[slot].mFlag = 0;
        AssignBaseCovers(0);
        return;
    }
    cPlayer* held = 0;
    if (!mSituation.mUnk6C && ShouldLookRunnerBack(&held) == 1) {
        SelectTaskFielder(slot);
        ClearSelectedTasks(0, 0);
        QueueTask33(held);
        return;
    }
    bool run = slot == cover || mSituation.mOutCandidates.GetKind() == OUT_BY_RUN;
    bool doublePlay = false;
    int turn = 2;
    if (mSituation.mOutCandidates.GetBase() == BASE_SECOND
        && mSituation.mOutCandidates.GetRunner()->mSlot == kSlotRunnerFirst
        && !mSituation.mOutCandidates.GetRunner()->IsSafe()
        && mScene->mBackend->mGame.mState->GetOuts() <= 1
        && mSituation.mOutCandidates.GetRunner()->GetNextBase(false) == BASE_SECOND)
        doublePlay = true;
    if (doublePlay == true)
        turn = ChooseDoublePlayTurn(GetDefender(slot), mSituation.mOutCandidates.GetRunner());
    if (mSituation.mOutCandidates.GetRunner() && !mSituation.mOutCandidates.mNotClose) {
        float distance =
            FlatDistanceSquared(GetBasePosition(base), mSituation.mOutCandidates.GetPoint());
        cPlayer* runner = mSituation.mOutCandidates.GetRunner();
        if (mSituation.mUnk24 == 1 && IsAnimationCode16(runner, 0) == 1)
            run = false;
        if (run == true) {
            mSituation.mUnk30 = 0;
            if (mSituation.mOutCandidates.IsForced() == 1 && distance < FEET_SQUARED(3.0f)) {
                SelectTaskFielder(slot);
                ClearSelectedTasks(0, 1);
                QueueTask24(base, mSituation.mOutCandidates.GetRunner(), turn);
            } else {
                SelectTaskFielder(slot);
                ClearSelectedTasks(0, 1);
                COORD3 point = mSituation.mOutCandidates.GetPoint();
                if (Same(point, kBasePositions[BASE_HOME]))
                    point.x += 18.0f;
                QueueTask25(base, mSituation.mOutCandidates.GetRunner(), &point);
            }
            return;
        }
        if (ShouldChaseRunner(GetDefender(slot), runner, mSituation.mOutCandidates.GetBase())
            == 1) {
            mSituation.mUnk30 = 0;
            SelectTaskFielder(slot);
            ClearBothBaseAssignments(slot);
            ClearSelectedTasks(1, 1);
            QueueTask26(runner);
            return;
        }
    }
    float margin = mSituation.mOutCandidates.GetMargin();
    if (mSituation.mOutCandidates.mNotClose == 1) {
        const float deep = FEET_SQUARED(185.0f);
        float distance = GetBallDistanceFromHome();
        if (IsOutsideOutfield(slot) == 1 || distance < deep) {
            const float late = -0.1f;
            const float early = 0.75f;
            if (margin > early || margin < late) {
                cPlayer* runner = mSituation.mOutCandidates.GetRunner();
                mSituation.mUnk30 = 0;
                SelectTaskFielder(slot);
                ClearTrackedFielderSlot(slot);
                ClearSelectedTasks(0, 1);
                if (runner)
                    QueueTask34(-1.0f, 0, runner);
                else
                    QueueTask34(0.0f, 0, 0);
                return;
            }
        }
    }
    int target = mSituation.mOutCandidates.GetBase();
    SelectTaskFielder(slot);
    ClearSelectedTasks(0, 0);
    if (!mScene->mBall->IsLooseInHand())
        ThrowToFielder(slot, target, cover, 0);
    QueueTask41();
}

// Picks the fielder a throw to a base can go through: the one who is out to relay it. A play at
// first has nobody. Unless they are there for that base, relayBase gets the base they are there for.
int cLivePlayAI::PickRelayMan(int base, int slot, int* relayBase)
{
    if (base == BASE_FIRST)
        return -1;
    float nearest = 12000.0f * 12000.0f;
    int relaySlot = -1;
    if (GetTrackedFielderSlot() == -1)
        return -1;
    TrackedFielderSlots* tracked = &mSituation.mTracked;
    if (tracked->mAlternateValue == base || tracked->mTrackedValue == base) {
        if (relayBase)
            *relayBase = base;
        return tracked->mTrackedSlot;
    }
    float distance =
        FlatLengthSquared(Subtract(GetDefender(tracked->mTrackedSlot)->GetPosition(),
                                   GetDefender(slot)->GetPosition()));
    if (distance < nearest) {
        relaySlot = tracked->mTrackedSlot;
        nearest = distance;
        if (relayBase)
            *relayBase = tracked->mTrackedValue;
    }
    return relaySlot;
}

// Returns the extra value for the tracked slot, or -1 for any other slot.
int cLivePlayAI::GetTrackedFielderValue(int slot)
{
    int value = -1;
    if (slot == GetTrackedFielderSlot())
        value = mSituation.mTracked.mTrackedValue;
    return value;
}

// Gives the slot selected by the live-play assignment.
int cLivePlayAI::GetTrackedFielderSlot()
{
    return mSituation.mTracked.mTrackedSlot;
}

// Gives the alternate assignment slot.
int cLivePlayAI::GetAlternateFielderSlot()
{
    return mSituation.mTracked.mAlternateSlot;
}

// Assigns the live-play tracking slot.
void cLivePlayAI::SetTrackedFielderSlot(int slot)
{
    mSituation.mTracked.mTrackedSlot = slot;
}

// Records the alternate live-play assignment.
void cLivePlayAI::SetAlternateFielderSlot(int slot)
{
    mSituation.mTracked.mAlternateSlot = slot;
}

// Releases the tracking slot when it still refers to this assignment.
void cLivePlayAI::ClearTrackedFielderSlot(int slot)
{
    if (slot == GetTrackedFielderSlot())
        SetTrackedFielderSlot(-1);
}

// Releases the alternate slot when it still refers to this assignment.
void cLivePlayAI::ClearAlternateFielderSlot(int slot)
{
    if (slot == GetAlternateFielderSlot())
        SetAlternateFielderSlot(-1);
}

// Reads the separate assignment slot checked by the defensive decision routines.
int cLivePlayAI::GetAdditionalFielderSlot()
{
    return mSituation.mAdditional.mSlot;
}

// Updates the separate assignment slot.
void cLivePlayAI::SetAdditionalFielderSlot(int slot)
{
    mSituation.mAdditional.mSlot = slot;
}

// Clears the separate assignment slot if it still matches the one supplied.
void cLivePlayAI::ClearAdditionalFielderSlot(int slot)
{
    if (slot == GetAdditionalFielderSlot())
        SetAdditionalFielderSlot(-1);
}

// Writes the value recorded alongside the slot at +0x1CC.
void cLivePlayAI::SetAdditionalFielderValue(int value)
{
    mSituation.mAdditional.mValue = value;
}

// Whether the fielder with the ball should run at a runner bound for a base instead of throwing
// there. They do within 12 feet of the runner, or in a rundown the runner is in. Within 27 feet they
// do if they are less than 8 feet from the runner's path and nearer to the base than the runner. A
// runner forced to the base is not chased.
bool cLivePlayAI::ShouldChaseRunner(cPlayer* holder, cPlayer* runner, int base)
{
    cPlayerRunner& movement = *runner;
    if (!movement.CanBePutOut())
        return false;
    if (movement.GetForceBase(0) == base)
        return false;
    bool chase = false;
    const float reach = 324.0f * 324.0f;
    float distance = FlatLengthSquared(Subtract(holder->GetPosition(), runner->GetPosition()));
    if (mSituation.mInRundown == 1 && movement.mFlag04_3) {
        chase = true;
    } else if (distance < 144.0f * 144.0f) {
        chase = true;
    } else if (distance < reach) {
        int from = movement.mTargetBase;
        int to = movement.GetAdvanceBase();
        if (from == to)
            from = to + 1;
        if (from == -1)
            from = BASE_HOME;
        COORD3 point = holder->GetPosition();
        COORD3 nearest = gNoCoords;
        float pathDistance = FindNearestBaseLinePoint(from, to, point, &nearest);
        if (pathDistance < 96.0f * 96.0f) {
            float holderDistance =
                FlatLengthSquared(Subtract(holder->GetPosition(), GetBasePosition(base)));
            float runnerDistance =
                FlatLengthSquared(Subtract(runner->GetPosition(), GetBasePosition(base)));
            if (holderDistance < runnerDistance)
                chase = true;
        }
    }
    return chase;
}

// Winds a play down once the fielder with the ball has nobody to put out. When a throw to second
// would go to the relay man they get the ball thrown to them, and otherwise the fielder turns to
// the mound with it, walking closer if they are far off. The pitcher and everyone without a base
// that needs covering go back to their spots, the pitcher at once and the others after a wait of
// their own. When the side is out the play ends at once.
void cLivePlayAI::WindDownPlay(int slot)
{
    if (GetOutCount() > 2) {
        EndPlayForThirdOut(slot);
    } else {
        mSituation.mUnk0 = 5;
        mSituation.mUnk34 = 1;
        float shortest = 480.0f;
        int relay = -1;
        bool thrown = false;
        if (FindRelayMan(BASE_SECOND, slot, shortest, &relay, 0) == 1) {
            SelectTaskFielder(relay);
            ClearBothBaseAssignments(relay);
            ClearTrackedFielderSlot(relay);
            ClearSelectedTasks(1, 1);
            QueueTask6(3, 3, 0);
            SelectTaskFielder(slot);
            ThrowToFielder(slot, -1, relay, 0);
            QueueTask14(1, 1);
            QueueWatchTask(-1.0f, 1, 2);
            thrown = true;
        }
        if (!thrown) {
            if (mWindDownTime < 0.0f) {
                cPlayer* fielder = GetDefender(slot);
#line 4710 "/mvp2004/source/common/ai/fielder/liveplayai.cpp"
                float extra = mScene->RandomFloat(
                    fielder->GetFieldingTuning()->GetWindDownMost()
                        - fielder->GetFieldingTuning()->GetWindDownLeast(), __FILE__, __LINE__);
                SetWindDownTime(fielder->GetFieldingTuning()->GetWindDownLeast() + extra);
                RaiseEvent(&mScene->mSceneEventNode, BASEBALLEVENT_POSSIBLE_PLAY_END, 0, 0, 0);
            }
            SelectTaskFielder(slot);
            ClearTrackedFielderSlot(slot);
            ClearSelectedTasks(0, 1);
            QueueTask31(2.0f, -1);
            QueueTask14(1, 1);
            QueueWatchTask(-1.0f, 1, 2);
        }
        mSituation.mUnk0 = 5;
        BaseCoverNeeds needs(0, mScene->mUnk700->mFielderAI, mScene->mUnk700->mRunnerAI);
        needs.Find();
        for (cPositionIterator it(mScene, POSITIONS_FIELDERS);
             it.GetPosition() != cPositionIterator::END; ++it) {
            if (it.GetPosition() == slot || it.GetPosition() == relay)
                continue;
            int base = mSituation.mBaseAssignments90.FindLastAssignedBase(it.GetPosition());
            if (base != -1 && needs.mBases[base].mNeeded == 1)
                continue;
            if (it.GetPosition() == INFIELD_PITCHER) {
                SelectTaskFielder(it.GetPosition());
                ClearSelectedTasks(0, 1);
                QueueTask14(2, 1);
            } else {
                FielderTaskList& tasks = GetTasks(it.GetPosition())->mList;
                FielderTask* task = 0;
                int i;
                for (i = 0; i < tasks.mCount; i++) {
                    task = &tasks.mTasks[i];
                    if (task->IsSkippedInBallTaskSearch() != 1)
                        break;
                }
                bool send = true;
                if (i < tasks.mCount && task && task->mCode == 14)
                    send = false;
                if (send == true) {
                    const float longest = 2.0f;
#line 4857 "/mvp2004/source/common/ai/fielder/liveplayai.cpp"
                    float roll = mScene->RandomFloat(longest, __FILE__, __LINE__);
                    float wait = roll
                        * GetDefender(it.GetPosition())->GetFieldingTuning()->GetReturnWaitScale();
                    SelectTaskFielder(it.GetPosition());
                    ClearTrackedFielderSlot(it.GetPosition());
                    ClearSelectedTasks(0, 1);
                    QueueFacingTask(wait, 1, 0, 2, 3);
                    QueueTask14(2, 1);
                }
            }
        }
    }
}

// Gives the pitcher their first job of a play in which nobody else has one for them.
void cLivePlayAI::StartPitcherTasks(int state)
{
    SelectTaskFielder(INFIELD_PITCHER);
    ClearTrackedFielderSlot(INFIELD_PITCHER);
    ClearSelectedTasks(0, 1);
    if (state == 1) {
        QueueTask15();
        mSituation.mUnk0 = 7;
    } else {
        QueueTask37(3.0f);
        QueueTask14(2, 1);
        QueueTask15();
        mSituation.mUnk0 = 5;
    }
}

// Ends the play once the side is out: nobody covers a base any more and every fielder stops.
void cLivePlayAI::EndPlayForThirdOut(int slot)
{
    mSituation.mBaseAssignments90.Reset();
    mSituation.mBaseAssignmentsA4.Reset();
    ClearTrackedFielderSlot(slot);
    for (cPositionIterator it(mScene, POSITIONS_FIELDERS);
         it.GetPosition() != cPositionIterator::END; ++it) {
        SelectTaskFielder(it.GetPosition());
        ClearSelectedTasks(1, 1);
        QueueTask30();
    }
    mSituation.mUnk0 = 6;
}

// Whether at most one fielder has something to do.
bool cLivePlayAI::IsOneFielderBusyAtMost()
{
    int count = 0;
    for (cPositionIterator it(mScene, POSITIONS_FIELDERS);
         it.GetPosition() != cPositionIterator::END; ++it) {
        if (GetTaskCount(it.GetPosition()) != 0)
            count++;
    }
    bool few = true;
    if (count >= 2)
        few = false;
    return few;
}

// Brings each outfielder who is over 150 feet from the mound in to 130 feet from it, if their
// first task is one that can be dropped.
void cLivePlayAI::BringOutfieldersIn()
{
    int slots[NUM_OUTFIELDERS] = { NUM_INFIELDERS + OUTFIELD_LEFT, NUM_INFIELDERS + OUTFIELD_CENTER,
                                   NUM_INFIELDERS + OUTFIELD_RIGHT };
    int previous = mTaskFielderSlot;
    for (int i = 0; i < NUM_OUTFIELDERS; i++) {
        int slot = slots[i];
        cPlayer* fielder = GetDefender(slot);
        const float depth = 1560.0f;
        const float margin = 240.0f;
        float distance = Length(Subtract(fielder->mPosition, kMoundPosition));
        if (distance > depth + margin) {
            bool idle = false;
            FielderTaskList& tasks = GetTasks(slot)->mList;
            if (tasks.mCount == 0 || tasks.mTasks[0].mCode == 0 || tasks.mTasks[0].mCode == 14
                || tasks.mTasks[0].mCode == 23 || tasks.mTasks[0].mCode == 18
                || tasks.mTasks[0].mCode == 29)
                idle = true;
            if (idle == true) {
                COORD3 point =
                    Add(Scale(Normalize(Subtract(fielder->mPosition, kMoundPosition)), depth),
                        kMoundPosition);
                SelectTaskFielder(slot);
                ClearBothBaseAssignments(slot);
                ClearSelectedTasks(1, 1);
                QueueTask27(&point, -1.0f, -1.0f, 2, 2);
                QueueWatchTask(-1.0f, 1, 2);
            }
        }
    }
    SelectTaskFielder(previous);
}

// Runs after the fielders' tasks have been updated. The game does nothing here.
void cLivePlayAI::OnTasksUpdated()
{
}

// The base nearest a point, and how far it is, in inches.
int cLivePlayAI::FindNearestBase(const COORD3* point, float* distance)
{
    int nearest = -1;
    float best = 0.0f;
    for (FieldBase base = BASE_FIRST; base <= BASE_HOME; ++base) {
        float squared = FlatLengthSquared(Subtract(*point, kBasePositions[base]));
        if (nearest == -1 || squared < best) {
            best = squared;
            nearest = base;
        }
    }
    if (distance)
        *distance = Sqrt(best);
    return nearest;
}

// The fielder nearest to a point along the ground. distance, if given, gets how far away they are.
int cLivePlayAI::FindNearestDefender(const COORD3& point, float* distance)
{
    int nearest = -1;
    float nearestSquared = 0.0f;
    for (cPositionIterator it(mScene, POSITIONS_FIELDERS);
         it.GetPosition() != cPositionIterator::END; ++it) {
        int slot = it.GetPosition();
        float squared = FlatLengthSquared(Subtract(point, GetDefender(slot)->GetPosition()));
        if (nearest == -1 || squared < nearestSquared) {
            nearestSquared = squared;
            nearest = slot;
        }
    }
    if (distance)
        *distance = Sqrt(nearestSquared);
    return nearest;
}

// Estimates in how many seconds the ball can be at a base, for the runners. The two numbers it
// gives are always the same, and -1 for no base. slot is the fielder who would field a loose ball,
// or -1 for the one who is expected to. The time is the wait until somebody has the ball and then
// their throw to the base, or the two throws through the relay man when there is one to use and
// that is quicker. Nobody throws when the ball comes from within 15 feet of the base, or when it is
// on its way to the fielder who covers the base. From 3 to 15 feet the fielder runs there, and else
// only the wait counts. Without a slot the answer is kept for the base, and runs down by a sixtieth
// of a second with each update. It is worked out again after 7 updates, after 3 when no base has
// been worked out in this update, and at once when the umpire has seen the pitch bounce.
void cLivePlayAI::EstimateFieldingTimesAtBase(int base, float* first, float* second, int slot)
{
    *first = 1.0f;
    *second = 1.0f;
    if (base == -1 || !first || !second) {
        if (first)
            *first = -1.0f;
        if (second)
            *second = -1.0f;
        return;
    }
    unsigned int update = mUnk3A6C;
    const float lasts = 7.0f;
    const float lastsAlone = 3.0f;
    if (mSituation.mBaseTimes.Get(base)->mKnown) {
        unsigned int estimated = mSituation.mBaseTimes.Get(base)->mUpdate;
        if (estimated + lasts < update || mScene->mUnk700->mUmpireAI->HasPitchBounced())
            mSituation.mBaseTimes.Get(base)->Clear();
        else if (estimated + lastsAlone < update && mSituation.mBaseTimes.GetLastUpdate() != update)
            mSituation.mBaseTimes.Get(base)->Clear();
    }
    BaseTimeEstimate* entry = mSituation.mBaseTimes.Get(base);
    if (!entry->mKnown || slot != -1) {
        mSituation.mBaseTimes.SetLastUpdate(update);
        mSituation.mBaseTimes.mEntries[base].mUpdate = update;
        cBallActor* ball = mBall;
        cPlayer* holder = ball->mAttachedPlayer;
        COORD3 from = gZeroCoord3;
        float wait = 0.0f;
        float straight = 0.0f;
        float relayed = 0.0f;
        float carried = 0.0f;
        bool loose = holder == 0;
        if (loose == true) {
            if (ball->mAction == BALL_THROWN) {
                holder = ball->mReceiver;
                wait = MAX(0.0f, ball->GetThrowTimeLeft());
                from = ball->mThrower->mPosition;
            } else {
                wait = FindBallHolder(&holder, &from, slot);
            }
        } else {
            from = holder->mPosition;
            wait = 0.0f;
            holder = ball->mAttachedPlayer;
        }
        int holderSlot = holder->mInt460;
        int cover = mSituation.mBaseAssignments90.GetSlot(base);
        if (cover == -1)
            cover = FindNearestDefender(kBasePositions[base], 0);
        COORD3 target = GetBasePosition(base);
        bool covered = false;
        if (loose == true)
            covered = ball->mReceiver == GetDefender(cover);
        const float throwing = FEET_SQUARED(15.0f);
        float distance = GroundLengthSquared(Subtract(from, target));
        if (!covered && distance > throwing) {
            target.y += holder->GetFieldingTuning()->GetThrowTargetHeight();
            if (ball->mAttachedPlayer == holder)
                straight = PredictBallTransferTime(ball, holder, base, target, 0, 0);
            else
                straight = EstimateBallTransferTime(ball, holder, base, target, 0, 0, 0);
            int relaySlot = -1;
            float shortest = holder->GetFieldingTuning()->GetRelayMinimumDistance();
            if (mFielderAI->FindRelayMan(base, holderSlot, shortest, &relaySlot, 0) == 1) {
                cPlayer* relayMan = GetDefender(relaySlot);
                COORD3 relayPoint = relayMan->mPosition;
                relayPoint.y = holder->GetFieldingTuning()->GetThrowTargetHeight();
                if (ball->mAttachedPlayer == holder)
                    relayed = PredictBallTransferTime(ball, holder, base, relayPoint, 0, 0);
                else
                    relayed = EstimateBallTransferTime(ball, holder, base, relayPoint, 0, 0, 0);
                COORD3 release = gNoCoords;
                float throwSpeed = 0.0f;
                relayed += GetBaseTossTime(relayMan, base, &release, &throwSpeed);
                float speed = relayMan->GetHardestThrowSpeed(Length(Subtract(release, target)),
                                                             throwSpeed);
                relayed += ball->GetThrowTime(relayMan, release, target, speed);
            }
        } else {
            const float atBase = FEET_SQUARED(3.0f);
            if (distance < throwing && distance > atBase)
                carried = holder->GetRunTime(target, kPaceAllOut, 10);
        }
        float firstTime = 0.0f;
        float secondTime = 0.0f;
        if (carried != 0.0f)
            secondTime = firstTime = wait + carried;
        else if (relayed != 0.0f && relayed < straight)
            secondTime = firstTime = wait + relayed;
        else
            secondTime = firstTime = wait + straight;
        if (slot == -1) {
            entry->mKnown = 1;
            entry->mFirst = firstTime;
            entry->mSecond = secondTime;
        }
        *first = firstTime;
        *second = secondTime;
    } else {
        unsigned int age = update - entry->mUpdate;
        *first = entry->mFirst - age * (1.0f / 60.0f);
        *second = entry->mSecond - age * (1.0f / 60.0f);
    }
}

// Estimates when a fielder can control the ball and reports the corresponding field position.
float cLivePlayAI::EstimateBallControlTime(COORD3* position)
{
    cPlayer* player;
    return FindBallHolder(&player, position, -1);
}

// Finds who has the ball or will have it first, where that is, and how many seconds away it is.
// Somebody who holds the ball has it now, and so does its thrower until the time of the throw is
// known. Else it is the fielder chosen to catch it, or the one in slot when that is not -1. A thrown
// ball goes to its receiver. A loose one goes to the first of the primary fielders, else of the
// secondary ones, else to the fielder nearest to it, in about a second. position may be 0.
float cLivePlayAI::FindBallHolder(cPlayer** holder, COORD3* position, int slot)
{
    float time = 0.0f;
    cBallActor* ball = mBall;
    cPlayer* player = GetBallHolderOrThrower(ball);
    if (player) {
        *holder = player;
        if (position)
            *position = player->mPosition;
    } else if (mSituation.mSelectedFielderSlot != -1) {
        int fielder = mSituation.mSelectedFielderSlot;
        COORD3 point = mSituation.mUnk7C;
        float catchTime = mSituation.mUnk78;
        float wait = catchTime - mScene->GetFrameTime();
        if (slot != -1) {
            fielder = slot;
            GetFielderPrediction(fielder, &point, &catchTime);
        }
        *holder = GetDefender(fielder);
        if (position)
            *position = point;
        if (wait > 0.0f) {
            time += wait;
        } else {
            float run =
                (*holder)->GetFieldingTime(point, &mSituation.mUnk7C, kPaceSprint, 10, 0, 0);
            time += run;
        }
        time += 0.15f;
    } else if (ball->mAction == BALL_THROWN && ball->mReceiver) {
        float left = MAX(ball->GetThrowTimeLeft(), 0.0f);
        *holder = ball->mReceiver;
        if (position)
            *position = ball->mThrowTarget;
        const float control = 0.1f;
        time += left + control;
    } else {
        const float reach = 1.0f;
        if (mFielderAI->mPrimaryFielderCount > 0)
            *holder = GetDefender(mFielderAI->GetPrimaryFielderSlot(0));
        else if (mFielderAI->mSecondaryFielderCount > 0)
            *holder = GetDefender(mFielderAI->GetSecondaryFielderSlot(0));
        else
            *holder = GetDefender(FindNearestDefender(Flatten(ball->mPosition), 0));
        if (position)
            *position = ball->GetPositionAfter(reach);
        time += reach;
        time += 0.15f;
    }
    return time;
}

// The player the ball is with or on its way to. Never the player who asks: they get the pitcher or
// the thrower instead. A loose ball belongs to the fielder on it.
cPlayer* cLivePlayAI::GetBallPlayerFor(cBallActor* ball, cPlayer* player)
{
    cPlayer* target = GetBallHolderOrThrower(ball);
    if (target) {
        if (target == player)
            target = GetDefender(INFIELD_PITCHER);
    } else if (ball->mAction == 3) {
        cPlayer* receiver = ball->mReceiver;
        target = receiver == player ? ball->mThrower : receiver;
    } else if (mSituation.mSelectedFielderSlot != -1) {
        target = GetDefender(mSituation.mSelectedFielderSlot);
    } else {
        target = GetDefender(INFIELD_PITCHER);
    }
    return target;
}

// Where a throw to a base would leave from, and in how many seconds, which time gets when it is
// given. With no base the throw goes to where the holder of the ball stands. For a ball that
// somebody holds less than 45 feet from the base it is where and when their throw would leave the
// hand, and from farther it is the ball's place in half a second. When that point is the target
// itself, the holder's place is used, or when that is the target too, a point 3 feet from it, the
// way home lies from the mound; both are 5 feet up. While a throw is on its way, and the live play
// is not in state 2, it is where and when that throw started for its receiver, so the time is below
// zero. For anybody else it is the throw's target, 0.45 seconds after the ball gets there. For a
// ball a fielder goes for, outside state 2 too, it is the point where they are to have it, 0.45
// seconds after that, or once that time has passed the ball's own place, in 0.45 seconds. In all
// other cases it is where the ball will be in 5 seconds. These last three are 5 feet up as well.
COORD3 cLivePlayAI::PredictThrowOrigin(cBallActor* ball, cPlayer* player, int base, float* time)
{
    float seconds = 0.0f;
    COORD3 point = gNoCoords;
    float speed = 0.0f;
    cPlayer* holder = GetBallHolderOrThrower(ball);
    if (holder) {
        COORD3 target = base != -1 ? GetBasePosition(base) : Flatten(holder->mPosition);
        COORD3 from = ball->mPosition;
        COORD3 way = Subtract(target, from);
        if (Length(way) < 540.0f) {
            seconds = ApproximateThrowRelease(ball, holder, base, target, 1, 0, &point, &speed, 0);
        } else {
            point = from;
            seconds = 0.5f;
        }
        if (GroundLengthSquared(Subtract(point, target)) == 0.0f) {
            point = Flatten(holder->mPosition);
            if (GroundLengthSquared(Subtract(point, target)) == 0.0f) {
                const float back = 36.0f;
                point = Add(target, Scale(kMoundToHome, back));
            }
            point.y = 60.0f;
        }
    } else if (ball->mAction == BALL_THROWN && mSituation.mUnk0 != 2) {
        if (ball->mReceiver == player) {
            seconds = -ball->mFlightTime;
            point = ball->mThrowStart;
        } else {
            float left = MAX(ball->GetThrowTimeLeft(), 0.0f);
            seconds = left + (0.3f + 0.15f);
            point = ball->mThrowTarget;
        }
    } else if (mSituation.mSelectedFielderSlot != -1 && mSituation.mUnk0 != 2) {
        if (mSituation.mUnk78 >= mScene->GetFrameTime()) {
            seconds = mSituation.mUnk78 - mScene->GetFrameTime() + (0.3f + 0.15f);
            point = mSituation.mUnk7C;
            point.y = 60.0f;
        } else {
            seconds = 0.3f + 0.15f;
            point = Flatten(ball->GetPosition());
            point.y = 60.0f;
        }
    } else {
        seconds = 5.0f;
        point = ball->GetPositionAfter(seconds);
        point.y = 60.0f;
    }
    if (time)
        *time = seconds;
    return point;
}

// Where the player should stand for a job, judged by where the ball is or is going.
COORD3 cLivePlayAI::GetCoverageJobSpot(cBallActor* ball, cPlayer* player, int job, int team,
                                       int context)
{
    cPlayer* target = GetBallPlayerFor(ball, player);
    return GetThrowSpot(ball, target, player, job, team, Flatten(player->GetPosition()), context,
                        0).mPoint;
}

// Supplies the point where a fielder waits for a high ball and the seconds until the ball is
// there, until that time has come.
bool cLivePlayAI::GetTimedFieldingPoint(COORD3* point, float* secondsRemaining)
{
    if (mPredictions.mWaitTime > mScene->GetFrameTime()) {
        *point = mPredictions.mWaitPoint;
        if (secondsRemaining)
            *secondsRemaining = mPredictions.mWaitTime - mScene->GetFrameTime();
        return true;
    }
    return false;
}

// Whether a fielder will have the ball on the infield within a second and a half.
bool cLivePlayAI::IsBallControlImminent()
{
    const float imminent = 1.5f;
    bool result = false;
    COORD3 point = gNoCoords;
    float time = EstimateBallControlTime(&point);
    if (IsInInfield(point) == 1)
        result = time - mScene->GetFrameTime() < imminent;
    return result;
}

// Has the runner watch of the fielder on the ball follow the runners for an error, by where the
// ball is. Nothing happens on a foul ball. The catcher does nothing in the first fifth of a second
// after a hit or a ball that hits the batter. A fielder with a wild throw to them leaves the watch
// to the one who threw it, or takes it as it is while mUnk1C is on. The runners are only watched as
// they go when no steal is on and there is an out to be made with more than a fifth of a second to
// spare.
void cLivePlayAI::UpdateRunnerWatchForBallState(cPlayer* fielder, cBallActor* ball)
{
    if (mSituation.mUnk18 == 1)
        return;
    if ((ball->mAction == BALL_HIT || mScene->mUnk700->mUmpireAI->IsHitBatter() == 1)
        && fielder->mInt460 == INFIELD_CATCHER) {
        const float start = 0.2f;
        if (ball->mFlightTime < start)
            return;
    }
    if (fielder->HasWildThrower() == true) {
        if (mSituation.mUnk1C == 1) {
            fielder->cRunnerWatch::WatchAllRunners(1);
            return;
        }
        if (fielder->GetWildThrower() != -1)
            fielder = mScene->GetLineupPlayer(4, fielder->GetWildThrower());
    }
    mSituation.mOutCandidates.ResetSelection();
    UpdateEstimates(1);
    ChooseOut(1, 1);
    if (!mScene->mUnk700->mRunnerAI->HasStealStarted()
        && mSituation.mOutCandidates.GetBase() != -1
        && mSituation.mOutCandidates.GetMargin() > 0.2f)
        fielder->cRunnerWatch::WatchRunners(1, 0);
    else
        fielder->cRunnerWatch::WatchAllRunners(1);
}

// Has the thrower's runner watch follow the runner forced to the base a fielder is within six feet
// of, when the ball should have beaten them there by enough: 0.4 seconds, or 1.5 after a
// spectacular, diving or sliding catch. A wild throw that was not hard to make counts too.
void cLivePlayAI::UpdateRunnerWatchNearBase(cPlayer* fielder, cBallActor*)
{
    float distance = 0.0f;
    int base = fielder->GetNearestBase(&distance);
    if (base == -1 || distance > 72.0f * 72.0f)
        return;
    cPlayer* runner = 0;
    if (!HasRunnerForBaseTest(5, base, &runner))
        return;
    const cTimelineSamples& samples = mScene->mSamples;
    TimelineEvent first = samples.FindNextEvent(PLAYEREVENT_SUCCESSFUL_CATCH, -1.0f, 1);
    // FAKEMATCH: nothing reads this; it has the search's -1 set up before the scene is loaded.
    bool caughtHere = first.IsSet() && first.mBase == base;
    RunnerOutChance* chance = mSituation.mEstimates.GetOutChance(runner->mSlot);
    if (chance->mForced == 1 && chance->mMargin > 0.2f) {
        cPlayer* thrower = mBall->mThrower;
        float limit = 0.4f;
        TimelineEvent spectacular = samples.FindNextEvent(PLAYEREVENT_SPECTACULAR_CATCH, -1.0f, 1);
        TimelineEvent caught = samples.FindNextEvent(PLAYEREVENT_SUCCESSFUL_CATCH, -1.0f, 1);
        TimelineEvent wild = samples.FindNextEvent(PLAYEREVENT_WILD_THROW, -1.0f, 1);
        if (spectacular.IsSet() || (caught.IsSet() && IsDivingOrSlidingCatch(&caught, 0)))
            limit = 1.5f;
        if (chance->mMargin > limit || (wild.IsSet() && thrower->mThrowDifficulty <= 2)) {
            bool tracked = MatchesRunnerBaseTest(6, runner, base) == 1;
            thrower->cRunnerWatch::WatchRunner(1, base, runner->mSlot, tracked);
        }
    }
}

// Has the runner watch of a fielder who picks the ball up or catches it follow a runner to first.
// Nothing happens on a foul ball, or while the fielder is in animation 22, 23, 25, 26 or 27. An
// infielder must have a ball no faster than 90 miles an hour and be able to throw the batter out
// with more than 0.4 seconds to spare. For an outfielder any runner forced to first counts who the
// ball can beat by more than a fifth of a second.
void cLivePlayAI::UpdateRunnerWatchForAction(cPlayer* fielder, cBallActor* ball)
{
    if (mSituation.mUnk18 == 1)
        return;
    if (IsAnimationCode22Or25(fielder, 0) || IsAnimationCode23Or26(fielder, 0)
        || IsAnimationCode27(fielder, 0))
        return;
    cPlayerAction* action = fielder->GetFirstAction();
    cUserPickupBallGoal* pickup = action ? action->GetPickup() : 0;
    cCatchGoal* goal = action ? action->GetCatch() : 0;
    if (!pickup && (!goal || goal->GetFlag12()))
        return;
    cPlayer* runner = 0;
    if (fielder->IsInfieldSlot()) {
        const float fastest = 90.0f;
        COORD3 velocity = ball->GetVelocityAfter(0.0f);
        float speed = Length(GetGroundPoint(velocity)) * (1.0f / 17.6f);
        if (speed > fastest)
            return;
        runner = mScene->GetCurrentBatter();
        if (!runner)
            return;
        cPlayerRunner* movement = runner;
        if (movement->mFlag04_2 || movement->mTargetBase >= 0)
            return;
        float ballTime = mScene->mUnk700->mFielderAI->EstimateBallTransferTime(
            mScene->mBall, fielder, BASE_FIRST, GetBasePosition(BASE_FIRST), 0, 0, 0);
        float runnerTime = mScene->mUnk700->mRunnerAI->EstimateRunnerTime(kSlotBatter, BASE_FIRST);
        float margin = runnerTime - ballTime;
        if (margin > 0.4f)
            fielder->cRunnerWatch::WatchRunner(1, BASE_FIRST, runner->mSlot, 0);
    } else if (HasRunnerForBaseTest(5, BASE_FIRST, &runner)) {
        RunnerOutChance* chance = mSituation.mEstimates.GetOutChance(runner->mSlot);
        if (chance->mForced == 1 && chance->mMargin > 0.2f) {
            bool tracked = MatchesRunnerBaseTest(6, runner, BASE_FIRST) == 1;
            fielder->cRunnerWatch::WatchRunner(1, BASE_FIRST, runner->mSlot, tracked);
        }
    }
}

// Has the runner watch of a fielder who picks the ball up or catches it follow every runner.
// Nothing happens on a foul ball, or while the fielder makes an all-out play for the ball. Nor does
// it for a ball faster than 90 miles an hour, one caught up in something, or a hit that is over the
// wall or has struck a foul pole before it came down.
void cLivePlayAI::UpdateRunnerWatchForFlight(cPlayer* fielder, cBallActor* ball)
{
    if (mSituation.mUnk18 == 1)
        return;
    if (IsPlayingAllOut(fielder, ball))
        return;
    cPlayerAction* action = fielder->GetFirstAction();
    cUserPickupBallGoal* pickup = action ? action->GetPickup() : 0;
    cCatchGoal* goal = action ? action->GetCatch() : 0;
    if (!pickup && (!goal || goal->GetFlag12()))
        return;
    const float fastest = 90.0f;
    COORD3 velocity = ball->GetVelocityAfter(0.0f);
    float speed = Length(GetGroundPoint(velocity)) * (1.0f / 17.6f);
    if (speed > fastest)
        return;
    if (ball->mPoseState == BALL_CAUGHT_UP)
        return;
    float flight = ball->mFlightTime;
    float wall = ball->FindNextEventTime(FLIGHT_OVER_WALL, 0.0f);
    if (wall < 0.0f)
        wall = ball->FindNextEventTime(FLIGHT_FOUL_POLE, 0.0f);
    float ground = ball->FindNextEventTime(FLIGHT_GROUND, 0.0f);
    if (wall > 0.0f && (wall < ground || ground < 0.0f) && ball->mAction == BALL_HIT
        && wall < flight)
        return;
    fielder->cRunnerWatch::WatchRunners(1, 1);
}

// Both live-play flags must have the value 1.
bool cLivePlayAI::HasBothLivePlayFlags()
{
    bool ready = false;
    if (mSituation.mUnk24 == 1)
        ready = mSituation.mUnk2C == 1;
    return ready;
}

// Whether a runner who slides hard puts the fielder who throws from the base out of the play.
// Within 150 square feet they always do, and from 500 on they never do. In between it is a roll
// against the mean of the fielder's fielding and throwing accuracy, which better fielders lose
// less often.
bool cLivePlayAI::RollSlideTakesOutThrower(cPlayer* fielder)
{
    cPlayer* runner = fielder->mScene->GetPlayer(BaseToRunnerSlot(fielder->GetNearestBase(0) - 1));
    float distance = GroundLengthSquared(Subtract(fielder->GetPosition(), runner->GetPosition()));
    const float near = 150.0f * 144.0f;
    const float far = 500.0f * 144.0f;
    if (distance < near)
        return true;
    if (distance >= far)
        return false;
    float skill = (fielder->GetThrowAccuracy() + fielder->GetFielding()) * 0.5f;
#line 6076
    float roll = mScene->RandomFloat(1.0f, __FILE__, __LINE__);
    bool hurt = false;
    if (skill > 0.9f)
        hurt = roll < 0.2f;
    else if (skill > 0.8f)
        hurt = roll < 0.3f;
    else if (skill > 0.6f)
        hurt = roll < 0.4f;
    else if (skill > 0.0f)
        hurt = roll < 0.5f;
    return hurt;
}

// Whether the fielder is in one of the animations of an all-out play for the ball: a leap, a dive, a
// slide, a climb at the wall, or a catch at full pace.
bool cLivePlayAI::IsPlayingAllOut(cPlayer* fielder, cBallActor* ball)
{
    if (!fielder)
        return false;
    cAnimationNode* node = fielder->mNodes618[0];
    if (!node)
        return false;
    switch (node->mKindId) {
    case 0x0B0B3C8F:
    case 0x0E246B08:
    case 0x125671E2:
    case 0x1D2A62BD:
    case 0x5112B944:
    case 0x60075EEA:
    case 0x61469778:
    case 0x7BF65171:
    case 0x97DAA625:
    case 0xA68012D3:
    case 0xC3879806:
    case 0xFBBC2A99:
        return true;
    default:
        return false;
    }
}

// Whether an outfielder's throw to a base, or to home plate for no base, is to go to the relay man,
// whose slot relaySlot gets. A throw to first never does, nor does one by the relay man or one when
// nobody is out to relay. With anyDistance every other throw does. Without it the throw does not when
// it is under the shortest length given, when the relay man is less than 15 feet nearer to the
// thrower than the base is, or, with a shortest length over 50 feet, when they are less than 70 feet
// nearer to the base than the thrower is.
bool cLivePlayAI::FindRelayMan(int base, int slot, float shortest, int* relaySlot, int anyDistance)
{
    if (base != BASE_FIRST) {
        *relaySlot = -1;
        if (IsOutsideOutfield(slot) == true)
            return false;
        if (GetTrackedFielderSlot() == -1)
            return false;
        if (GetTrackedFielderValue(slot) != -1)
            return false;
        int target = base;
        if (target == -1)
            target = BASE_HOME;
        float distance = Length(Subtract(GetDefender(slot)->GetPosition(), kBasePositions[target]));
        int relayMan = PickRelayMan(base, slot, 0);
        if (anyDistance) {
            *relaySlot = relayMan;
            return true;
        }
        COORD3 from = GetDefender(relayMan)->GetPosition();
        float throwLength = Length(Subtract(from, kBasePositions[target]));
        const float nearBase = 840.0f;
        const float longThrow = 600.0f;
        if (throwLength + nearBase > distance && shortest > longThrow)
            return false;
        throwLength = Length(Subtract(from, GetDefender(slot)->GetPosition()));
        const float nearThrower = 180.0f;
        if (throwLength + nearThrower > distance || distance < shortest)
            return false;
        *relaySlot = relayMan;
        return true;
    }
    return false;
}

// Records the value that the tracked-slot query returns.
void cLivePlayAI::SetTrackedFielderValue(int value)
{
    mSituation.mTracked.mTrackedValue = value;
}

// Records the word supplied by the alternate assignment calculation.
void cLivePlayAI::SetAlternateFielderValue(int value)
{
    mSituation.mTracked.mAlternateValue = value;
}

// Chooses the base a cutoff man throws to, or -1 when the play needs none: while the ball is nearer
// to home plate than second base is or on its way to somebody, after end codes 0 to 2, and while
// the runner AI's mUnkC is set. A runner from third who can be put out at home comes first. A
// runner from second, and then one from first, draws the throw to their next base if they can be
// put out there, and else to the base after it. With no runners it is second base.
int cLivePlayAI::ChooseCutoffBase()
{
    if (mScene->mUnk700->mRunnerAI->mUnkC != 0)
        return -1;
    if ((unsigned int)mScene->mUnk700->mUmpireAI->GetPlayEndCode() <= 2)
        return -1;
    cBallActor* ball = mScene->mBall;
    COORD3 spot = gZeroCoord3;
    if (!GetLiveBallCatchPoint(&spot)) {
        if (mSituation.mUnk3C == 0)
            spot = ball->GetPositionAfter(ball->GetRemainingTime());
        else
            spot = ball->mPosition;
    }
    float ballDistance = FlatLengthSquared(Subtract(spot, GetBasePosition(BASE_HOME)));
    float secondDistance = FlatLengthSquared(
        Subtract(GetBasePosition(BASE_SECOND), GetBasePosition(BASE_HOME)));
    if (ballDistance < secondDistance || ball->mReceiver)
        return -1;
    cPlayer* first = 0;
    cPlayer* second = 0;
    cPlayer* third = 0;
    cPlayer* batter = mScene->GetCurrentBatter();
    cPlayer** players = mScene->mPlayers;
    cPlayer* runnerFirst = players[kSlotRunnerFirst];
    cPlayer* runnerSecond = players[kSlotRunnerSecond];
    cPlayer* runnerThird = players[kSlotRunnerThird];
    if (runnerFirst) {
        if (runnerFirst->mTargetBase == BASE_FIRST)
            first = runnerFirst;
        else if (runnerFirst->mTargetBase == BASE_SECOND)
            second = runnerFirst;
        else if (runnerFirst->mTargetBase == BASE_THIRD)
            third = runnerFirst;
    }
    if (runnerSecond) {
        if (runnerSecond->mTargetBase == BASE_SECOND)
            second = runnerSecond;
        else if (runnerSecond->mTargetBase == BASE_THIRD)
            third = runnerSecond;
    }
    if (runnerThird) {
        if (runnerThird->mTargetBase == BASE_THIRD)
            third = runnerThird;
    }
    if (batter) {
        if (batter->mTargetBase == BASE_FIRST)
            first = batter;
        else if (batter->mTargetBase == BASE_SECOND)
            second = batter;
        else if (batter->mTargetBase == BASE_THIRD)
            third = batter;
    }
    if (mPredictions.mGroundTime > 1.0f && ball && ball->mPoseState == 3 && ball->mAction == 1) {
        int tracked = GetTrackedFielderValue(GetTrackedFielderSlot());
        if (tracked != -1)
            return tracked;
    }
    int base = -1;
    if (third && CanPutOutAtBase(third, BASE_HOME))
        base = BASE_HOME;
    if (base == -1 && second) {
        if (CanPutOutAtBase(second, BASE_THIRD))
            base = BASE_THIRD;
        else
            base = BASE_HOME;
    }
    if (base == -1 && first) {
        if (CanPutOutAtBase(first, BASE_SECOND))
            base = BASE_SECOND;
        else
            base = BASE_THIRD;
    }
    if (base == -1) {
        base = BASE_SECOND;
        if (second)
            base = BASE_HOME;
    }
    return base;
}

// Whether the ball can be at a base before a runner, or less than 0.4 seconds after them: the time
// until it is fielded plus the time to throw it there, against the rest of the runner's way. It is
// always so for a hit ball still in the air while mGroundTime is over 1. It never is with nobody on
// the ball.
bool cLivePlayAI::CanPutOutAtBase(cPlayer* runner, int base)
{
    cBallActor* ball = mScene->mBall;
    if (mPredictions.mGroundTime > 1.0f && ball && ball->mPoseState == BALL_IN_AIR
        && ball->mAction == BALL_HIT)
        return true;
    float wait = mSituation.mUnk78 - mScene->GetFrameTime();
    if (wait < 0.0f || ball->mAttachedPlayer)
        wait = 0.0f;
    float runnerTime = mScene->mUnk700->mRunnerAI->EstimateRunnerTime(runner->mSlot, base);
    COORD3 point = gZeroCoord3;
    float time = 0.0f;
    cPlayer* fielder = mScene->mUnk700->mFielderAI->FindBallFielder(&point, &time);
    if (!fielder) {
        int slot = mSituation.mSelectedFielderSlot;
        if (slot == -1)
            return false;
        fielder = GetDefender(slot);
        if (!fielder)
            return false;
    }
    COORD3 offset = gZeroCoord3;
    if (!ball->mAttachedPlayer)
        Subtract(point, fielder->mPosition);
    float ballTime = mScene->mUnk700->mFielderAI->EstimateBallTransferTime(
        ball, fielder, base, GetBasePosition(base), &offset, 0, 0);
    float progress = 0.0f;
    int current = runner->mTargetBase;
    int next = current + 1;
    mScene->mUnk700->mRunnerAI->GetBaseProgress(runner->mSlot, &progress, &current, &next);
    runnerTime -= runnerTime * progress;
    const float spare = 0.4f;
    return ballTime + wait - spare < runnerTime;
}

// Finds the point nearest to another on the line between two bases. Returns the square of how far
// away it is.
float cLivePlayAI::FindNearestBaseLinePoint(int base, int nextBase, COORD3 point,
                                            COORD3* nearest)
{
    COORD3 from = GetBasePosition(base);
    COORD3 to = GetBasePosition(nextBase);
    *nearest = NearestPointOnSegment(from, to, point, 0.0f, 0.0f, 0);
    return LengthSquared(Subtract(*nearest, point));
}

// Moves a point away from each of the four base lines in turn.
COORD3 cLivePlayAI::KeepOffBaseLines(const COORD3& point, const COORD3* from, float distance)
{
    COORD3 result = point;
    for (FieldBase base = BASE_FIRST; base < NUM_BASES; ++base) {
        int next = base == BASE_HOME ? BASE_FIRST : base + 1;
        result = KeepOffBaseLine(base, next, &result, from, distance);
    }
    return result;
}

// Moves a point that is too near the line between two bases straight away from it, to the given
// distance. It goes to the side of the line that from is on. Both sides are told as seen from home
// plate, so the point only changes over when the two are on different sides of the line's
// direction taken from there.
COORD3 cLivePlayAI::KeepOffBaseLine(int base, int nextBase, const COORD3* point, const COORD3* from,
                                    float distance)
{
    COORD3 nearest = gZeroCoord3;
    float gap = FindNearestBaseLinePoint(base, nextBase, *point, &nearest);
    if (gap < distance * distance) {
        COORD3 line = Subtract(GetBasePosition(nextBase), GetBasePosition(base));
        float pointSide = GetSide(line, *point);
        float fromSide = GetSide(line, *from);
        COORD3 away = Subtract(*point, nearest);
        if (pointSide * fromSide < 0.0f) {
            float lineHeading = GetHeading(line);
            float awayHeading = GetHeading(away);
            float turn = WrapTurn(awayHeading - lineHeading);
            away = HeadingToDirection(lineHeading - turn);
        }
        COORD3 result = Add(nearest, Scale(Normalize(away), distance));
        return result;
    }
    return *point;
}

// The ground distance from the ball to home plate, squared, in inches.
float cLivePlayAI::GetBallDistanceFromHome()
{
    return FlatDistanceSquared(Flatten(mBall->mPosition), kBasePositions[BASE_HOME]);
}

// Whether a throw to a base may put a runner out. The throw from the fielder to the one who covers
// the base does not count.
int cLivePlayAI::MayRetireRunnerAt(int base, int slot)
{
    cBallActor* ball = GetScene()->mBall;
    int coverSlot = mSituation.mBaseAssignments90.GetSlot(base);
    if (coverSlot != -1 && ball->mThrower == GetDefender(slot) &&
        ball->mReceiver == GetDefender(coverSlot))
        return 0;
    if (base == 3 && slot != INFIELD_CATCHER)
        return CountRunnersForTest(3) > 1;
    return HasRunnerForTest(1);
}

// Gives the headings, in degrees, of the ways that count as taken around a base: at first base
// toward home plate, past the base along the foul line and toward second base; at second base
// toward first base and third base; at third base toward second base and home plate; at home plate
// toward third base and straight away from it. Returns how many there are.
int cLivePlayAI::GetBasePathHeadings(int base, float* headings)
{
    int count = 0;
    switch (base) {
    case BASE_FIRST:
        headings[count++] = GetHeading(Negate(gUnitZ)) * (180.0f / 3.141593f);
        headings[count++] = GetHeading(gUnitZ) * (180.0f / 3.141593f);
        headings[count++] = GetHeading(gUnitX) * (180.0f / 3.141593f);
        break;
    case BASE_SECOND:
        headings[count++] = GetHeading(Negate(gUnitX)) * (180.0f / 3.141593f);
        headings[count++] = GetHeading(Negate(gUnitZ)) * (180.0f / 3.141593f);
        break;
    case BASE_THIRD:
        headings[count++] = GetHeading(gUnitZ) * (180.0f / 3.141593f);
        headings[count++] = GetHeading(Negate(gUnitX)) * (180.0f / 3.141593f);
        break;
    default:
        headings[count++] = GetHeading(gUnitX) * (180.0f / 3.141593f);
        headings[count++] = GetHeading(Negate(gUnitX)) * (180.0f / 3.141593f);
        break;
    }
    return count;
}

// The angle-sort callback reports whether the first angle is greater.
int CompareLivePlayAngles(const void* left, const void* right)
{
    return *(const float*)left > *(const float*)right;
}

// Whether a wall stands between two points, taken at least six inches off the ground. normal gets
// the way the wall faces, and hit where the way runs into it.
bool cLivePlayAI::FindWallBetween(const COORD3* from, const COORD3* to, COORD3* normal,
                                  COORD3* hit, float radius)
{
    cCollider* collider = mScene->mCollider;
    if (!collider) {
        *normal = gZeroCoord3;
        return false;
    }
    float share = 0.0f;
    COORD3 point = gZeroCoord3;
    int isOver = 0;
    float heightOver;
    COORD3 start = *from;
    start.y = MAX(from->y, 6.0f);
    COORD3 end = *to;
    end.y = MAX(to->y, 6.0f);
    bool found = collider->CastRay(&start, &end, &share, &point, normal, &isOver, &heightOver,
                                   radius) != -1;
    if (hit)
        *hit = point;
    return found;
}

// Would change the way a user's stick sends a fielder, and say whether it has. It never does, so the
// fielder goes where the stick points.
bool cLivePlayAI::AdjustStickMove(cPlayer* fielder, COORD3* move, float* push)
{
    COORD3 points[15];
    return false;
}

// Whether the way from one point to another is clear of the wall. It is meant to test the straight
// line, and then a line 18 inches to each side, and to give a direction away from the wall it hits:
// back, or back and to the other side. But it compares the length of a direction, which is 1 at
// most, with 10 feet. So no line is ever tested, and the way always counts as clear.
bool cLivePlayAI::FindWayPastWall(const COORD3* from, const COORD3* to, COORD3* normal,
                                  COORD3* way)
{
    COORD3 direction = Normalize(Subtract(*to, *from));
    float distance = GroundLengthSquared(direction);
    const float near = FEET_SQUARED(10.0f);
    if (distance > near) {
        if (FindWallBetween(from, to, normal, 0, 24.0f) == 1) {
            *way = Negate(direction);
            return false;
        }
        direction.y = 0.0f;
        direction = Normalize(direction);
        COORD3 side;
        side.x = direction.z;
        side.y = 0.0f;
        side.z = -direction.x;
        const float width = 18.0f;
        const float radius = 24.0f;
        COORD3 shift = Scale(side, width);
        COORD3 start = Add(*from, shift);
        COORD3 end = Subtract(Add(*to, shift), Scale(direction, radius));
        if (FindWallBetween(&start, &end, normal, 0, radius) == 1) {
            *way = Normalize(Subtract(Scale(side, -1.0f), direction));
            return false;
        }
        start = Subtract(*from, shift);
        end = Subtract(Subtract(*to, shift), Scale(direction, radius));
        if (FindWallBetween(&start, &end, normal, 0, radius) == 1) {
            *way = Normalize(Subtract(side, direction));
            return false;
        }
    }
    return true;
}

// Whether the runner from first slides into a fielder who throws from second base: 0 if not, 1 if
// they do and 2 if that also puts the fielder out of the play. The runner must not be safe yet,
// and the fielder must be within six feet of the base and in animation 20 or 32 for it. Every
// slide counts against a fielder on the bag, slides 13 and 15 against one past it, and 12 and 14
// against one short of it. The fielder's play is no longer flagged after that.
int cLivePlayAI::CheckSlideIntoThrower(cPlayer* fielder)
{
    int result = 0;
    cPlayer** players = fielder->mScene->mPlayers;
    cPlayer* batter = players[kSlotBatter];
    cPlayer* runner = players[kSlotRunnerFirst];
    if (batter && runner) {
        cPlayerRunner* movement = runner;
        if (movement->mSafeTime == 0.0f) {
            float distance = FlatDistanceSquared(kBasePositions[BASE_SECOND], fielder->mPosition);
            const float near = 72.0f * 72.0f;
            bool turning = false;
            if (fielder->mNodes618[0]->mKindId == 0xCA50EF74)
                turning = IsAnimationCode20(fielder, 0) == 1;
            if (!(IsAnimationCode32(fielder, 0) || turning) || distance > near)
                return 0;
            int move = 0;
            for (cPlayerAction* action = runner->mActions; action; action = action->GetNext()) {
                if (action->mKind == 10) {
                    move = movement->mInt5B4;
                    break;
                }
            }
            if (move >= 11 && move <= 16) {
                int side = fielder->GetPivotSide();
                if (side == 1 || (side == 3 && (move == 12 || move == 14))
                    || (side == 2 && (move == 13 || move == 15))) {
                    mPredictions.mAssignments[mTaskFielderSlot].mFlag = 0;
                    if (RollSlideTakesOutThrower(fielder) == 1) {
                        result = 2;
                        mScene->mUnk700->mRunnerAI->AddFielderPlayInjury(runner);
                    } else {
                        result = 1;
                    }
                }
            }
        }
    }
    return result;
}

// These task categories use a separate fielding path when the ball is being chased.
bool cLivePlayAI::IsTaskCategory17Through22(int category)
{
    if (category == 17 || category == 19 || category == 18
        || category == 20 || category == 22 || category == 21)
        return true;
    return false;
}

// Has every fielder's runner watch follow the runners. They count as stopped while the player with
// the ball is within 95 feet of the mound.
void cLivePlayAI::UpdateRunnerWatches()
{
    bool stopped = false;
    cPlayer* holder = mBall->mAttachedPlayer;
    if (holder) {
        float distance = FlatDistanceSquared(holder->mPosition, kMoundPosition);
        stopped = distance < 1140.0f * 1140.0f;
    }
    for (cPositionIterator it(mScene, POSITIONS_FIELDERS);
         it.GetPosition() != cPositionIterator::END; ++it) {
        cPlayer* fielder = GetDefender(it.GetPosition());
        if (fielder)
            fielder->cRunnerWatch::UpdateRunnerWatch(stopped);
    }
}

// Charges the misplays the fielders' runner watches have seen, once no runner is forced.
void cLivePlayAI::FinishRunnerWatches()
{
    bool forced = false;
    int slot = kSlotBatter;
    do {
        cPlayer* runner = mScene->GetPlayer(slot);
        if (runner && runner->GetForceBase(0) != -1) {
            forced = true;
            break;
        }
        slot++;
    } while (slot <= kSlotRunnerThird);
    if (!forced) {
        for (cPositionIterator it(mScene, POSITIONS_FIELDERS);
             it.GetPosition() != cPositionIterator::END; ++it) {
            cPlayer* fielder = GetDefender(it.GetPosition());
            if (fielder)
                fielder->cRunnerWatch::ChargeRunnerMisplay();
        }
    }
}

// Tells each fielder's runner watch that a runner is gone.
void cLivePlayAI::NotifyRunnerWatches(cPlayer* runner)
{
    for (cPositionIterator it(mScene, POSITIONS_FIELDERS);
         it.GetPosition() != cPositionIterator::END; ++it)
        GetDefender(it.GetPosition())->cRunnerWatch::EndRunnerWatch(runner);
}

// The debug menu's settings of the fielding page: every throw goes as wrong as this, and to this
// side.
bool gForceThrowErrorSeverity = false;
int gThrowErrorSeverity = 0;
bool gForceThrowErrorBias = false;
int gThrowErrorBias = 5;

// Rolls how far a throw goes wrong and to which side. meter is where the user let go on the throw
// meter, or for the game's players how pressing the throw is. Luck moves it, by about half at most
// for the worst fielder, and a throw from 120 to 400 feet adds up to 0.3. The mark it is held
// against is the user's own on the meter. For the game's players it lies between the worst and the
// best mark, by how good a throw can be expected. Past the fielder's three thresholds, each up to
// half below or above the mark, it is a minor, major or extreme error. The debug menu can force the
// severity and the side. Throwing animations 10 and 11 allow a minor error at most, and play 7 a
// major one. The side (bias) is a time on a clock face, rolled from twelve for any error and else
// -1: 0 to 4 are 1:30 to 5:00, 5 is 6:00, 6 to 10 are 7:00 to 10:30 and 11 is 12:00. Then an error
// to a side that sides names gets one step smaller, so a minor one ends as none and still has its
// side. An error on a throw over 150 feet pulls the receiver off their spot (pullsOff), in plays 2
// and 3 only when it is more than minor, and in play 7 never.
void cLivePlayAI::RollThrowError(cPlayer* fielder, COORD3 target, float meter, int animation,
                                 int play, int sides, int* bias, int* severity, int* pullsOff)
{
    cThrowControls* controls = &mBaseControls;
    float mark = 0.0f;
    int direction = -1;
    if (IsUserFielding() == 1) {
        mark = controls->mGoal;
    } else {
        float worst = fielder->GetThrowMeterTunables()->GetWorstThrowMeter();
        float best = fielder->GetThrowMeterTunables()->GetBestThrowMeter();
        mark = worst + (best - worst) * RateThrow(fielder, target, animation);
    }
    float blend = fielder->GetTuningBlend(TUNING_THROW_ERROR_MINOR_THRESHOLD);
    float minor = Interpolate(-0.5f, blend, 0.5f);
    blend = fielder->GetTuningBlend(TUNING_THROW_ERROR_MAJOR_THRESHOLD);
    float major = Interpolate(-0.5f, blend, 0.5f);
    blend = fielder->GetTuningBlend(TUNING_THROW_ERROR_EXTREME_THRESHOLD);
    float extreme = Interpolate(-0.5f, blend, 0.5f);
    float minorLimit = mark + minor;
    float majorLimit = mark + major;
    float extremeLimit = mark + extreme;
    blend = fielder->GetTuningBlend(TUNING_THROW_ERROR_RANDOM_ADJUST);
    float spread = Interpolate(0.0f, blend, 0.5f);
    const float deviations = 3.0f;
    float luck = mScene->RandomNormal(0.0f, spread / deviations);
    float distance = FlatDistanceSquared(target, fielder->mPosition);
    const float near = FEET_SQUARED(120.0f);
    const float far = FEET_SQUARED(400.0f);
    float share = RangePosition(near, distance, far);
    float penalty = Interpolate(0.0f, share, 0.3f);
    meter += luck + penalty;
    eThrowError error;
    if (meter > extremeLimit)
        error = THROW_ERROR_EXTREME;
    else if (meter > majorLimit)
        error = THROW_ERROR_MAJOR;
    else
        error = meter > minorLimit ? THROW_ERROR_MINOR : THROW_ERROR_NONE;
    if (gForceThrowErrorSeverity)
        error = (eThrowError)gThrowErrorSeverity;
    if (animation == 10 || animation == 11)
        error = MIN(THROW_ERROR_MINOR, error);
    if (play == 7)
        error = MIN(THROW_ERROR_MAJOR, error);
    if (error != THROW_ERROR_NONE)
#line 7278 "/mvp2004/source/common/ai/fielder/liveplayai.cpp"
        direction = fielder->mScene->mRandom->Random(12, __FILE__, __LINE__);
    switch (direction) {
    case 0:
    case 1:
    case 2:
    case 3:
    case 4:
        if (sides & THROW_ZONE_LEFT)
            --error;
        break;
    case 6:
    case 7:
    case 8:
    case 9:
    case 10:
        if (sides & THROW_ZONE_RIGHT)
            --error;
        break;
    }
    *pullsOff = 0;
    const float longThrow = FEET_SQUARED(150.0f);
    if (error != THROW_ERROR_NONE && distance > longThrow) {
        if (play == 2 || play == 3) {
            if (error > THROW_ERROR_MINOR)
                *pullsOff = 1;
        } else if (play != 7) {
            *pullsOff = 1;
        }
    }
    if (gForceThrowErrorBias)
        direction = gThrowErrorBias;
    *bias = direction;
    *severity = error;
}

// Whether the player catches the ball within a frame.
bool IsCatchDue(cPlayer* player)
{
    cPlayerAction* action = player->mActions;
    while (action != 0 && action->mSkip != 0)
        action = action->GetNext();
    if (action != 0) {
        cCatchGoal* goal = action->mKind == 6 ? (cCatchGoal*)action->mPayload : 0;
        if (goal != 0) {
            float time = goal->GetTimeToSpare();
            if (time < 1.0f / 60.0f)
                return true;
        }
    }
    return false;
}

// Whether an infielder should call off a throw. With a throw of kind 5 they do when a runner is on
// the way home, or none is on the way to the base they throw to. In animation 33 they do when the
// runner they play for cannot be chased and some other base is nearest to that runner.
bool cLivePlayAI::ShouldCancelThrow(cPlayer* fielder, FielderTask* task)
{
    if (IsTaskCategory17Through22(task->mUnk14) == 1)
        return false;
    if (fielder->IsInfieldSlot()) {
        if (task->mUnk20 == 5 && HasRunnerForBaseTest(2, BASE_HOME, 0) == 1)
            return true;
        if (task->mUnk20 == 5 && !HasRunnerForBaseTest(2, task->mTargetBase, 0))
            return true;
        if (IsAnimationCode33(fielder, 0) == 1
            && !MatchesRunnerTest(4, mSituation.mOutCandidates.GetRunner())
            && mSituation.mOutCandidates.GetRunner()->GetNearestBase(0) != task->mTargetBase)
            return true;
    }
    return false;
}

// Tells the game about a throw. When its error is major or extreme, the receiver keeps the
// thrower's position and the throw counts as wild. In the fielding mini game every throw is
// reported with how it was timed: 1 when it was let go too early on the throw meter, 3 for such an
// error and else 2.
void cLivePlayAI::RaiseThrowEvents(cPlayer* thrower, cPlayer* receiver, int severity, int bias)
{
    if (receiver && severity > THROW_ERROR_MINOR) {
        receiver->mWildThrower = thrower->mInt460;
        cWildThrowEvent event(bias, severity);
        RaiseEvent(&mScene->mSceneEventNode, event.GetCode(), &event, 0, 0);
    }
    bool fieldingGame = mScene->mMode == 9;
    if (fieldingGame == true) {
        cFieldingGameThrowEvent event;
        float meter = GetBaseControls()->GetPower();
        float release = GetBaseControls()->GetGoal();
        const float early = 0.1f;
        if (meter < release - early)
            event.SetTiming(1);
        else
            event.SetTiming(severity > THROW_ERROR_MINOR ? 3 : 2);
        RaiseEvent(&mScene->mSceneEventNode, event.GetCode(), &event, 0, 0);
    }
}

// Forgets when the ball can be at each base, so that it is worked out again.
void cLivePlayAI::ForgetBaseTimes()
{
    mSituation.mBaseTimes.Clear();
}

// Settles where a throw goes and when it gets there, as the fielder lets it go. A soft toss is one
// with animation 28 or 29 or for play 6, or one with animation 10, 11 or 12 over less than 30 feet.
// Nothing goes wrong with a soft toss, when the receiver is about to catch, or when fielding errors
// are switched off. Any other throw rolls for an error. When that pulls the receiver off their
// spot, and it is not play 8, the ball goes to one side of it: up to 6 feet for a minor error, 5 to
// 12 for a major one and 10 to 20 for an extreme one. A throw to nobody misses its target in any
// direction, by up to 0.8, 3 or 6 feet. The user's throw is as fast as the meter says, give or take
// a fifth. For the game's players the speed comes from how pressing the throw is, a fifth more at
// most, and they throw no slower than the fastest throw the throw table has, or than their own
// hardest one when the table goes past it. The ball is to be there when the receiver's glove is, or
// at the throw's own time when that is later, and no later than the slowest throw. A soft toss and
// play 7 keep to the glove's time as far as the speeds allow. The place and the time go to both
// players' tasks, and the thrower gets the speed that makes the time, or their hardest throw when
// none does.
void cLivePlayAI::ReleaseThrow(cPlayer* fielder)
{
    cBallActor* ball = mBall;
    FielderTask* task = &GetTasks(fielder->mInt460)->mList.mTasks[0];
    cPlayer* receiver = task->mTargetPlayer;
    FielderTask* catchTask = 0;
    if (receiver)
        catchTask = &GetTasks(receiver->mInt460)->mList.mTasks[0];
    cThrowControls* controls = &mBaseControls;
    bool user = IsUserFielding();
    bool isSoft = false;
    float catchTime = 0.0f;
    COORD3 glove = gNoCoords;
    COORD3 spot = gNoCoords;
    COORD3 release = gNoCoords;
    float throwSpeed = 0.0f;
    float releaseTime = PredictThrowRelease(ball, fielder, task->mUnk44, task->mUnk14, &release,
                                            &throwSpeed);
    if (task->mUnk14 == 10 || task->mUnk14 == 11 || task->mUnk14 == 28 || task->mUnk24 == 6
        || task->mUnk14 == 29 || task->mUnk14 == 12) {
        if (task->mUnk24 == 6 || task->mUnk14 == 28 || task->mUnk14 == 29) {
            isSoft = true;
        } else {
            float distance = FlatDistanceSquared(release, task->mUnk44);
            const float near = FEET_SQUARED(30.0f);
            if (distance < near)
                isSoft = true;
        }
    }
    float urgency = 0.0f;
    if (!user)
        urgency = GetThrowUrgency(fielder, receiver, task->mUnk20);
    int bias = -1;
    int severity = THROW_ERROR_NONE;
    int pullsOff = 0;
    bool canMiss = true;
    if (receiver && IsCatchDue(receiver) == 1)
        canMiss = false;
    else if (isSoft == true)
        canMiss = false;
    else if (mScene->mBackend->mSettings && mScene->mBackend->mSettings->mFieldingErrors == 0)
        canMiss = false;
    if (canMiss == true) {
        float meter = user ? controls->mPower : urgency;
        RollThrowError(fielder, task->mUnk44, meter, task->mUnk14, task->mUnk24, task->mUnkC8,
                       &bias, &severity, &pullsOff);
        if (receiver) {
            catchTask->mUnkD0 = severity;
            catchTask->mUnkCC = bias;
        }
        RaiseThrowEvents(fielder, receiver, severity, bias);
    }
    if (receiver) {
        if (task->mUnk24 == 7)
            spot = task->mUnk44;
        else
            spot = task->mUnk2C;
        if (pullsOff == 1 && task->mUnk24 != 8) {
            COORD3 ahead = Normalize(HeadingToDirection(receiver->mNodes618[0]->GetHeading()));
            COORD3 side = gNoCoords;
            switch (bias) {
            case 0:
            case 1:
            case 2:
            case 3:
            case 4:
            case 5:
                side = CrossProduct(ahead, MakeCoords(0.0f, 1.0f, 0.0f));
                break;
            case 6:
            case 7:
            case 8:
            case 9:
            case 10:
            case 11:
                side = CrossProduct(ahead, MakeCoords(0.0f, -1.0f, 0.0f));
                break;
            }
            float off = 0.0f;
            if (severity == THROW_ERROR_EXTREME)
#line 7661
                off = receiver->mScene->RandomFloat(120.0f, __FILE__, __LINE__) + 120.0f;
            else if (severity == THROW_ERROR_MAJOR)
#line 7666
                off = receiver->mScene->RandomFloat(84.0f, __FILE__, __LINE__) + 60.0f;
            else
#line 7670
                off = receiver->mScene->RandomFloat(72.0f, __FILE__, __LINE__);
            COORD3 shift = Scale(Normalize(side), off);
            spot = Add(task->mUnk2C, shift);
            task->mUnk24 = 1;
            catchTask->mUnk24 = 1;
        }
        PredictCatch(fielder, receiver, task->mTargetBase, task->mUnk24, task->mUnkC8, bias,
                     severity, spot, task->mUnk50, &catchTime, &glove, 1, 1);
    } else {
#line 7688
        float heading = mScene->RandomFloat(6.2831855f, __FILE__, __LINE__);
        COORD3 direction = Normalize(HeadingToDirection(heading));
        float off = 0.0f;
        if (severity == THROW_ERROR_MINOR)
#line 7694
            off = mScene->RandomFloat(9.6f, __FILE__, __LINE__);
        else if (severity == THROW_ERROR_MAJOR)
#line 7698
            off = mScene->RandomFloat(36.0f, __FILE__, __LINE__);
        else if (severity == THROW_ERROR_EXTREME)
#line 7702
            off = mScene->RandomFloat(72.0f, __FILE__, __LINE__);
        direction = Scale(direction, off);
        COORD3 miss = gNoCoords;
        EAGL::Transform turn;
        turn.BuildRotate(-90.0f, -1.0f, 0.0f, 1.0f);
        turn.TransformPoint(direction, miss);
        glove = Add(task->mUnk2C, miss);
    }
    float distance = Length(Subtract(release, glove));
    float softest = fielder->GetSoftestThrowSpeed(distance, throwSpeed);
    float hardest = fielder->GetHardestThrowSpeed(distance, throwSpeed);
    float speed = 0.0f;
    float arrival = 0.0f;
    float userSpeed = 0.0f;
    float userArrival = 0.0f;
    if (!isSoft) {
        if (!user) {
            speed = (hardest - softest) * urgency + softest;
            const float over = 0.2f;
            const float under = 0.2f;
            float low = speed * (1.0f - under);
            float high = speed * (1.0f + over);
            float most = ball->GetMaxThrowSpeed(release, glove);
            if (most < hardest)
                low = MAX(low, most);
            else
                low = hardest;
            softest = MAX(softest, low);
            hardest = MIN(high, hardest);
            arrival = releaseTime + ball->GetThrowTime(fielder, release, glove, speed);
        } else {
            const float over = 0.2f;
            const float under = 0.2f;
            float meter = controls->mPower;
            userSpeed = fielder->GetThrowSpeed(meter, distance, throwSpeed);
            float low = userSpeed * (1.0f - under);
            float high = userSpeed * (1.0f + over);
            softest = MAX(softest, low);
            hardest = MIN(high, hardest);
            userArrival = releaseTime + ball->GetThrowTime(fielder, release, glove, userSpeed);
        }
    }
    float earliest = releaseTime + ball->GetThrowTime(fielder, release, glove, hardest);
    float latest = releaseTime + ball->GetThrowTime(fielder, release, glove, softest);
    if (userArrival != 0.0f)
        userArrival = CLAMP(userArrival, earliest, latest);
    float time = 0.0f;
    if (!receiver) {
        time = userArrival + mScene->GetFrameTime();
    } else if (isSoft == true) {
        float wanted = CLAMP(catchTime, earliest, latest);
        time = wanted + mScene->GetFrameTime();
    } else if (latest < catchTime) {
        time = latest + mScene->GetFrameTime();
    } else if (task->mUnk24 == 7) {
        if (catchTime < earliest || catchTime > latest) {
            if (catchTime < earliest)
                time = earliest + mScene->GetFrameTime();
            else
                time = latest + mScene->GetFrameTime();
        } else {
            time = catchTime + mScene->GetFrameTime();
        }
    } else if (catchTime < earliest) {
        if (userArrival != 0.0f)
            time = userArrival + mScene->GetFrameTime();
        else
            time = arrival + mScene->GetFrameTime();
    } else if (userArrival != 0.0f) {
        if (catchTime < userArrival)
            time = userArrival + mScene->GetFrameTime();
        else
            time = catchTime + mScene->GetFrameTime();
    } else {
        if (catchTime < arrival)
            time = arrival + mScene->GetFrameTime();
        else
            time = catchTime + mScene->GetFrameTime();
    }
    task->mUnk44 = glove;
    task->mUnk84 = time;
    if (receiver) {
        catchTask->mUnk44 = glove;
        catchTask->mUnk84 = time;
        receiver->SetThrowAimPoint(glove);
    }
    float finalSpeed =
        ball->GetThrowSpeed(release, glove, time - mScene->GetFrameTime() - releaseTime);
    if (finalSpeed == -1.0f)
        finalSpeed = hardest;
    fielder->SetThrowSpeed(finalSpeed);
    fielder->mPos91C = task->mUnk44;
}

// Called each frame for a fielder who waits at a base for a throw. It does nothing any more.
void cLivePlayAI::UpdateBaseCatch(cPlayer* fielder, int base, FielderTask* task)
{
    float time;
}

// Checks a fielder's catch once, when the ball will fly as far as the point they are to catch it
// at. If it passes more than a foot and a half from that point and the fielder is not in animations
// 20 to 27, they catch it where it comes closest instead.
void cLivePlayAI::AdjustCatchPoint(cPlayer* fielder)
{
    cBallActor* ball = mBall;
    if (fielder == 0)
        return;
    FielderTask& task = GetTasks(fielder->mInt460)->mList.mTasks[0];
    if (task.mUnkC4 == 1)
        return;
    float passTime = 0.0f;
    float distance = 0.0f;
    float left = ball->GetRemainingTime();
    float start = 0.0f;
    float end = left;
    COORD3 now = ball->mPosition;
    COORD3 then = ball->GetPositionAfter(left);
    float moved = FlatDistanceSquared(now, then);
    float away = FlatDistanceSquared(now, task.mUnk44);
    if (moved < away)
        return;
    COORD3 nearest = gZeroCoord3;
    passTime = ball->FindNearestTime(task.mUnk44, start, end, &nearest, &distance);
    task.mUnkC4 = 1;
    const float reach = 18.0f;
    if (distance > reach && !IsAnimationCode20To27(fielder, 0)) {
        if (task.mUnk24 == 8) {
            float off = FlatDistanceSquared(nearest, task.mUnk44);
            const float near = 12.0f * 12.0f;
            if (off > near)
                task.mUnk24 = 1;
        }
        task.mUnk44 = nearest;
        task.mUnkC8 |= THROW_ZONE_NONE;
    }
    task.mUnk84 = passTime + mScene->GetFrameTime();
    mSituation.SelectFielder(fielder->mInt460, task.mUnk84, task.mUnk44);
}

// Counts down the time the game runs the user's fielder for them. When it runs out, the fielder is
// the user's to move.
void cLivePlayAI::UpdateAssistTime()
{
    if (mAssistTime > 0.0f) {
        mAssistTime -= gFrameStep * (1.0f / 60.0f);
        if (mAssistTime <= 0.0f) {
            mAssistTime = 0.0f;
            int slot = -1;
            if (mFielderAI->mPrimaryFielderCount > 0)
                slot = mFielderAI->GetPrimaryFielderSlot(0);
            else if (mFielderAI->mSecondaryFielderCount > 0)
                slot = mFielderAI->GetSecondaryFielderSlot(0);
            if (slot != -1)
                SwitchFielder(slot, 0);
        }
    }
}

// Runs before the fielders' tasks are updated. The game does nothing here.
void cLivePlayAI::OnTasksUpdating()
{
}

// Counts down the longest a play may last. When it runs out with nobody running and the CPU in the
// field, the play is over.
void cLivePlayAI::UpdatePlayTimeLimit()
{
    if (mPlayTimeLeft > 0.0f) {
        mPlayTimeLeft -= 1.0f / 60.0f;
        if (mPlayTimeLeft <= 0.0f) {
            bool over = false;
            if (mSituation.mUnk0 != 6)
                over = HasRunnerForTest(0) == 0;
            if (IsUserFielding() == 1)
                over = false;
            if (over == true)
                mSituation.mUnk14 = 1;
            else
                mPlayTimeLeft = 1.0f / 60.0f;
        }
    }
}

// Told which play the fielders cover, and its name. The game does nothing here.
void FieldingAssignmentOptions::ReportPlay(int, const char*)
{
}

// Drops the last play's options and turns the new ones on.
void FieldingAssignmentOptions::Begin()
{
    mSituation.mOptions.Clear();
    mSituation.mAssignmentOptionsActive = 1;
    mScheduledTime = -1.0f;
}

// Enables the selected live-play assignment options.
void FieldingAssignmentOptions::EnableOptions(int mask)
{
    if (mask & 1)
        mSituation.mUnk18 = 1;
    if (mask & 4) {
        mSituation.mUnk1C = 1;
        mSituation.mUnk30 = 1;
    }
    if (mask & 8)
        mSituation.mUnk20 = 1;
    if (mask & 0x10) {
        mSituation.mUnk24 = 1;
        mSituation.mUnk2C = 1;
    }
    if (mask & 0x20)
        mSituation.mUnk28 = 1;
}

// Adds the option of a fielder to go for the ball. A ball harder than 65 miles an hour that passes
// within five feet of the pitcher's chest is a comebacker. Anybody else, and the pitcher
// otherwise, catches the ball if they get to it in the air, with the later of their two places
// when only that one is in time, and picks it up off the ground if not.
void FieldingAssignmentOptions::AddOption(int slot)
{
    cPlayer* fielder = GetDefender(slot);
    if (!fielder)
        return;
    FielderPositionRecord& record = mPredictions.mPositions[slot];
    AssignmentOption* option = mSituation.mOptions.Add();
    option->mSlot = slot;
    if (slot == INFIELD_PITCHER) {
        cBallActor* ball = mBall;
        float left = record.mArrivalTime - mScene->GetFrameTime();
        COORD3 velocity = ball->GetVelocityAfter(left);
        float speed = Length(velocity) * (1.0f / 17.6f);
        float hard = 65.0f;
        COORD3 chest = fielder->mPosition;
        chest.y = 36.0f;
        float distance = Length(Subtract(chest, record.mPosition));
        float close = 60.0f;
        if (distance < close && speed > hard) {
            option->mKind = OPTION_COMEBACKER;
            option->mTime = record.mArrivalTime;
            option->mDistance = distance;
            return;
        }
    }
    if (record.mUnk0 == 1) {
        option->mKind = OPTION_CATCH;
        option->mTime = record.mUnk14;
        option->mDistance = Length(Subtract(fielder->mPosition, record.mUnk8));
    } else if (record.mUnk4C == 1) {
        record.mUnk8 = record.mUnk38;
        record.mUnk18 = record.mUnk44;
        option->mKind = OPTION_CATCH;
        option->mTime = record.mUnk18;
        option->mDistance = Length(Subtract(fielder->mPosition, record.mUnk8));
    } else {
        option->mKind = OPTION_PICK_UP;
        option->mTime = record.mUnk44;
        option->mDistance = Length(Subtract(fielder->mPosition, record.mUnk38));
    }
}

// Adds the option of a fielder on a bunt if the place where they get to the ball is near enough to
// home plate. The limits are the squares of 12 feet on the left side of the field and 8 feet on the
// right, but the distance is not squared, so in effect they are 1,728 and 768 feet.
void FieldingAssignmentOptions::AddBuntOption(int slot)
{
    COORD3 point = mPredictions.mPositions[slot].mUnk38;
    COORD3 middle = { 90.0f, 1.0f, 90.0f };
    float distance = Length(point);
    float limit = 0.0f;
    if (GetSide(middle, point) < 0.0f) {
        const float left = FEET_SQUARED(12.0f);
        limit = left;
    } else {
        const float right = FEET_SQUARED(8.0f);
        limit = right;
    }
    if (distance < limit)
        AddOption(slot);
}

// Adds the option of a fielder to catch the ball, for one who gets to it in the air.
void FieldingAssignmentOptions::AddCatchOption(int slot)
{
    cPlayer* fielder = GetDefender(slot);
    FielderPositionRecord& record = mPredictions.mPositions[slot];
    if (record.mUnk0 == 1) {
        AssignmentOption* option = mSituation.mOptions.Add();
        option->mSlot = slot;
        option->mKind = OPTION_CATCH;
        option->mTime = record.mUnk14;
        option->mDistance = Length(Subtract(fielder->mPosition, record.mUnk8));
    }
}

// Adds the option of a fielder on a foul ball. They catch it when they reach it in the air, at the
// first place they can unless that is at the wall, or else at the later one. With neither, they
// still catch it if they can be under it a tenth of a second before it comes down, with a dive
// where they can make one. If not, they pick it up with a user in the field, and go after it and
// miss without one.
void FieldingAssignmentOptions::AddFoulOption(int slot)
{
    cPlayer* fielder = GetDefender(slot);
    FielderPositionRecord& record = mPredictions.mPositions[slot];
    bool added = false;
    if (record.mUnk0 == 1 && record.mUnk4 == 0) {
        AssignmentOption* option = mSituation.mOptions.Add();
        option->mSlot = slot;
        option->mKind = OPTION_CATCH;
        option->mTime = record.mUnk14;
        added = true;
    } else if (record.mUnk4C == 1) {
        AssignmentOption* option = mSituation.mOptions.Add();
        option->mSlot = slot;
        option->mKind = OPTION_CATCH;
        record.mUnk8 = record.mUnk38;
        option->mTime = record.mUnk18 = record.mUnk44;
        added = true;
    } else if (mPredictions.mGroundTime > 0.0f) {
        cBallActor* ball = mBall;
        const float before = 0.1f;
        float time = mPredictions.mGroundTime - before;
        float left = time - mScene->GetFrameTime();
        if (left > 0.0f) {
            COORD3 point = ball->GetPositionAfter(left);
            COORD3 velocity = ball->GetVelocityAfter(left);
            float heading = GetHeading(Negate(velocity));
            float speedSquared = DotProduct(velocity, velocity);
            int mode = fielder->CanDive(0, &point, &heading, &speedSquared) ? 4 : 3;
            float arrival = mFielderAI->EstimateFielderArrivalTime(fielder, &point, mode);
            if (arrival < left) {
                AssignmentOption* option = mSituation.mOptions.Add();
                option->mSlot = slot;
                option->mKind = OPTION_CATCH;
                option->mTime = time;
                record.mUnk18 = time;
                record.mUnk8 = point;
                record.mUnk58 = mode;
                added = true;
            }
        }
    }
    if (!added) {
        if (IsUserFielding() == 1) {
            AssignmentOption* option = mSituation.mOptions.Add();
            option->mSlot = slot;
            option->mKind = OPTION_PICK_UP;
            option->mTime = record.mUnk44;
        } else {
            AssignmentOption* option = mSituation.mOptions.Add();
            option->mSlot = slot;
            option->mKind = OPTION_CHASE;
            option->mTime = record.mUnk44;
            option->mDistance = Length(Subtract(fielder->mPosition, record.mUnk8));
        }
    }
}

// Gives each fielder a place in the play from the options collected for it, the best ones first,
// and notes when the ball comes down.
void FieldingAssignmentOptions::StartOptions()
{
    int count = mSituation.mOptions.mCount;
    if (mSituation.mUnk18 == 1)
        mSituation.mUnk3C = 1;
    RankOptions();
    if (count > 1)
        qsort(mSituation.mOptions.mOptions, count, sizeof(AssignmentOption),
              CompareAssignmentOptions);
    OnOptionsSorted();
    SettleFirstOption();
    SettleNearTies();
    AssignmentOption* option = ChooseOption();
    AssignOption(option);
    AssignOthers(option);
    AssignWaits();
    float left = mScene->mBall->GetRemainingTime();
    SetScheduledTime(left + mScene->GetFrameTime());
}

// Clears the active flag after working through the options.
void FieldingAssignmentOptions::Disable()
{
    mSituation.mAssignmentOptionsActive = 0;
}

// Works out the time each option is ranked by: the time itself, half a second more for an
// infielder's catch and a second more for anything else an infielder does. A first baseman who
// does not catch the ball gets another 0.13 seconds, or 0.7 in automatic fielding or with nobody
// on the controller. Without a user in the field, or in automatic fielding, two options or more
// are then put in order. When the pitcher's comes first and the third baseman's second, for a ball
// headed for second base but more than 18 degrees off it, the pitcher's time gets another second.
void FieldingAssignmentOptions::RankOptions()
{
    int count = mSituation.mOptions.mCount;
    const float infielder = 1.0f;
    const float infielderCatch = 0.5f;
    const float firstBaseman = 0.13f;
    const float automaticFirstBaseman = 0.7f;
    AssignmentOption* option;
    for (int i = 0; i < count; i++) {
        option = mSituation.mOptions.Get(i);
        option->mRankTime = option->mTime;
        if (IsOutsideOutfield(option->mSlot) == 1) {
            if (option->mKind == OPTION_CATCH)
                option->mRankTime += infielderCatch;
            else
                option->mRankTime += infielder;
        }
        if (option->mSlot == INFIELD_FIRSTBASE && option->mKind != OPTION_CATCH) {
            if (mScene->mBackend->mSettings->mMode == FIELDING_MODE_AUTOMATIC
                || mScene->GetControllerSlot(4) == -1)
                option->mRankTime += automaticFirstBaseman;
            else
                option->mRankTime += firstBaseman;
        }
    }
    if ((!IsUserFielding() || IsSceneOptionMode2()) && count > 1) {
        qsort(mSituation.mOptions.mOptions, count, sizeof(AssignmentOption),
              CompareAssignmentOptions);
        option = mSituation.mOptions.Get(0);
        if (option->mSlot != INFIELD_PITCHER)
            return;
        AssignmentOption* second = mSituation.mOptions.Get(1);
        if (second && second->mSlot == INFIELD_THIRDBASE) {
            cBallActor* ball = mScene->mBall;
            COORD3 way = Normalize(GetGroundPoint(ball->GetVelocityAfter(ball->mFlightTime)));
            float distance;
            float cosine;
            if (IsHeadedFor(ball->mPosition, way, GetBasePosition(BASE_SECOND), &distance, &cosine)
                == 1) {
                if (cosine <= 0.95f) {
                    const float later = 1.0f;
                    option->mRankTime += later;
                }
            }
        }
    }
}

// Settles what the best option comes to, and returns it. For a user outside automatic fielding,
// two catches change places when the second fielder has less far to go for theirs. Unless it is a
// foul ball, a fielder who comes after the ball has gone over the wall has nothing to catch. If it
// goes over below 18 feet and they can be there before it, they catch it at the wall, as they do
// when their own place for the catch is there.
AssignmentOption* FieldingAssignmentOptions::SettleFirstOption()
{
    int count = mSituation.mOptions.mCount;
    AssignmentOption* first = mSituation.mOptions.Get(0);
    if (IsUserFielding() == 1 && !IsSceneOptionMode2() && count > 1
        && first->mKind == OPTION_CATCH) {
        AssignmentOption* second = mSituation.mOptions.Get(1);
        if (second->mKind == OPTION_CATCH) {
            float firstDistance = mPredictions.mPositions[first->mSlot].mUnk30;
            float secondDistance = mPredictions.mPositions[second->mSlot].mUnk30;
            if (secondDistance < firstDistance && secondDistance != -1.0f) {
                AssignmentOption swap = *first;
                *first = *second;
                *second = swap;
            }
        }
    }
    if (mPredictions.mOverWallTime > 0.0f && mSituation.mUnk18 == 0
        && first->mTime > mPredictions.mOverWallTime) {
        first->mKind = OPTION_OVER_WALL;
        if (mPredictions.mOverWallPoint.y < 216.0f) {
            float time = GetDefender(first->mSlot)->GetFieldingTime(mPredictions.mOverWallPoint,
                                                              &mPredictions.mOverWallPoint, 3, 10,
                                                              0, 0);
            time += mScene->GetFrameTime();
            if (time < mPredictions.mOverWallTime) {
                mPredictions.mPositions[first->mSlot].mUnk4 = 1;
                mPredictions.mPositions[first->mSlot].mUnk8 = mPredictions.mOverWallPoint;
                mPredictions.mPositions[first->mSlot].mUnk18 = mPredictions.mOverWallTime;
                first->mKind = OPTION_WALL_CATCH;
            }
        }
    }
    if (first->mKind == OPTION_CATCH && mSituation.mUnk18 == 0
        && mPredictions.mPositions[first->mSlot].mUnk4 == 1)
        first->mKind = OPTION_WALL_CATCH;
    return first;
}

// Puts another fielder first where the ranking is nearly a tie, for a user in the field, and
// returns the first option. An outfielder who picks up the ball ahead of an infielder is ranked
// again half a second later. An infielder's catch more than 5 seconds off goes to the outfielder
// ranked second, or else third, when the ball comes down farther from home than the infielder
// stands and more than 50 feet from them, or 80 feet after 7 seconds, or 110 after 8. On a pickup
// the second baseman goes before the first baseman when the ball does 70 miles an hour or more and
// their ways differ by less than 100 inches. On a catch the first baseman is meant to go before the
// second baseman when their times differ by less than a second and the first baseman's way is more
// than 100 inches shorter. That never happens, because the rule for an infielder's catch is tried
// first and takes them all. The catcher goes before a first or third baseman for a catch more than
// 3 seconds off and less than 40 feet from the catcher, and before the pitcher for a pickup when
// their ways differ by less than 8 feet. The third baseman goes before the pitcher for a pickup
// when their times differ by less than 0.8 seconds. For a pickup of a ball slower than 70 miles an
// hour, two from the same side of the infield less than half a second apart trade places when the
// second one is nearer to the ball's path over the next 2 seconds. A third or first baseman who is
// first gives way too when the two are within 145 inches of each other in that.
AssignmentOption* FieldingAssignmentOptions::SettleNearTies()
{
    int count = mSituation.mOptions.mCount;
    if (count <= 1 || !IsUserFielding())
        return mSituation.mOptions.Get(0);
    AssignmentOption* first = mSituation.mOptions.Get(0);
    AssignmentOption* second = mSituation.mOptions.Get(1);
    const float hardHit = 70.0f;
    if (first->mKind == OPTION_PICK_UP && !IsOutsideOutfield(first->mSlot)
        && IsOutsideOutfield(second->mSlot) == 1) {
        const float handicap = 0.5f;
        first->mRankTime += handicap;
        qsort(mSituation.mOptions.mOptions, count, sizeof(AssignmentOption),
              CompareAssignmentOptions);
        return mSituation.mOptions.Get(0);
    }
    if (first->mKind == OPTION_CATCH && IsOutsideOutfield(first->mSlot)) {
        if (first->mRankTime > 5.0f) {
            COORD3 point = gZeroCoord3;
            if (mScene->mUnk700->mFielderAI->GetTimedFieldingPoint(&point, 0) == 1) {
                cPlayer* fielder = GetDefender(first->mSlot);
                float ballDepth = LengthSquared(Subtract(kBasePositions[BASE_HOME], point));
                float fielderDepth = LengthSquared(Subtract(kBasePositions[BASE_HOME],
                                                            Flatten(fielder->mPosition)));
                float reach = 600.0f;
                if (first->mRankTime > 8.0f)
                    reach = 1320.0f;
                else if (first->mRankTime > 7.0f)
                    reach = 960.0f;
                if (ballDepth > fielderDepth
                    && Length(Subtract(Flatten(fielder->mPosition), point)) > reach) {
                    AssignmentOption swap = *first;
                    if (!IsOutsideOutfield(second->mSlot)) {
                        *first = *second;
                        *second = swap;
                    } else if (count > 2) {
                        AssignmentOption* third = mSituation.mOptions.Get(2);
                        if (!IsOutsideOutfield(third->mSlot)) {
                            *first = *third;
                            *third = swap;
                        }
                    }
                }
            }
        }
    } else if (first->mKind == OPTION_PICK_UP && first->mSlot == INFIELD_FIRSTBASE
               && second->mSlot == INFIELD_SECONDBASE) {
        float speed = Length(mBall->GetVelocityAfter(0.0f)) * (1.0f / 17.6f);
        float difference = Abs(first->mDistance - second->mDistance);
        if (speed >= hardHit && difference < 100.0f) {
            AssignmentOption swap = *first;
            *first = *second;
            *second = swap;
        }
    } else if (first->mKind == OPTION_CATCH && first->mSlot == INFIELD_SECONDBASE
               && second->mSlot == INFIELD_FIRSTBASE) {
        float later = Abs(second->mRankTime - first->mRankTime);
        float nearer = first->mDistance - second->mDistance;
        if (later < 1.0f && nearer > 100.0f) {
            AssignmentOption swap = *first;
            *first = *second;
            *second = swap;
        }
    }
    if (first->mKind == OPTION_CATCH
        && (first->mSlot == INFIELD_FIRSTBASE || first->mSlot == INFIELD_THIRDBASE)
        && second->mSlot == INFIELD_CATCHER && second->mRankTime > 3.0f) {
        COORD3 point = gZeroCoord3;
        if (mScene->mUnk700->mFielderAI->GetTimedFieldingPoint(&point, 0) == 1) {
            cPlayer* catcher = GetDefender(second->mSlot);
            float reach = 480.0f;
            if (Length(Subtract(Flatten(catcher->mPosition), point)) < reach) {
                AssignmentOption swap = *first;
                *first = *second;
                *second = swap;
            }
        }
    }
    if (first->mKind == OPTION_PICK_UP && first->mSlot == INFIELD_PITCHER
        && second->mSlot == INFIELD_CATCHER
        && Abs(second->mDistance - first->mDistance) < 96.0f) {
        AssignmentOption swap = *first;
        *first = *second;
        *second = swap;
    }
    if (first->mKind == OPTION_PICK_UP && first->mSlot == INFIELD_PITCHER
        && second->mSlot == INFIELD_THIRDBASE && Abs(second->mTime - first->mTime) < 0.8f) {
        AssignmentOption swap = *first;
        *first = *second;
        *second = swap;
    }
    if (first->mKind == OPTION_PICK_UP
        && (((first->mSlot == INFIELD_THIRDBASE || first->mSlot == INFIELD_SHORTSTOP)
             && (second->mSlot == INFIELD_THIRDBASE || second->mSlot == INFIELD_SHORTSTOP))
            || ((first->mSlot == INFIELD_FIRSTBASE || first->mSlot == INFIELD_SECONDBASE)
                && (second->mSlot == INFIELD_FIRSTBASE
                    || second->mSlot == INFIELD_SECONDBASE)))) {
        float later = Abs(second->mRankTime - first->mRankTime);
        float speed = Length(mBall->GetVelocityAfter(0.0f)) * (1.0f / 17.6f);
        if (later < 0.5f && speed < hardHit) {
            cPlayer* firstFielder = GetDefender(first->mSlot);
            cPlayer* secondFielder = GetDefender(second->mSlot);
            cBallActor* ball = mScene->mBall;
            FielderSlotRules rules;
            COORD3 from = ball->mPosition;
            const float ahead = 2.0f;
            COORD3 to = ball->GetPositionAfter(ahead);
            COORD3 firstPoint = rules.FindNearestPointOnPath(firstFielder, from, to);
            COORD3 secondPoint = rules.FindNearestPointOnPath(secondFielder, from, to);
            float firstDistance = Length(Subtract(Flatten(firstFielder->mPosition), firstPoint));
            float secondDistance =
                Length(Subtract(Flatten(secondFielder->mPosition), secondPoint));
            if (secondDistance < firstDistance
                || ((first->mSlot == INFIELD_THIRDBASE || first->mSlot == INFIELD_FIRSTBASE)
                    && Abs(firstDistance - secondDistance) < 145.0f)) {
                AssignmentOption swap = *first;
                *first = *second;
                *second = swap;
            }
        }
    }
    return first;
}

// Picks the option to give out, which is the first one but for the right fielder with a user in
// the field. When theirs is first and the first baseman's is not second, on a foul ball past the
// first base line, the second and third options change places. When the first baseman's is second
// and they are more than 20 feet nearer to the ball's spot, theirs is given out.
AssignmentOption* FieldingAssignmentOptions::ChooseOption()
{
    int count = mSituation.mOptions.mCount;
    if (count <= 1 || !IsUserFielding())
        return mSituation.mOptions.Get(0);
    COORD3 point = gZeroCoord3;
    AssignmentOption* first = mSituation.mOptions.Get(0);
    AssignmentOption* second = mSituation.mOptions.Get(1);
    bool found = mScene->mUnk700->mFielderAI->GetTimedFieldingPoint(&point, 0);
    if (first->mKind == OPTION_PICK_UP && !found)
        return mSituation.mOptions.Get(0);
    if (first->mSlot == kSlotRightFielder) {
        if (second->mSlot != INFIELD_FIRSTBASE) {
            const COORD3 line = { -2.0f, 1.0f, 90.0f };
            if (GetSide(line, point) >= 0.0f) {
                if (IsOutsideFoulLines(point) == 1 && count > 2) {
                    AssignmentOption* third = mSituation.mOptions.Get(2);
                    AssignmentOption swap = *second;
                    *second = *third;
                    *third = swap;
                }
            }
        }
        if (first->mSlot == kSlotRightFielder && second->mSlot == INFIELD_FIRSTBASE) {
            cPlayer* rightFielder = GetDefender(first->mSlot);
            cPlayer* firstBaseman = GetDefender(second->mSlot);
            float far = Length(Subtract(Flatten(rightFielder->mPosition), point));
            float near = Length(Subtract(Flatten(firstBaseman->mPosition), point));
            if (far > near) {
                const float margin = 240.0f;
                float difference = far - near;
                if (difference > margin) {
                    AssignmentOption swap = *first;
                    *first = *second;
                    *second = swap;
                }
            }
        }
    }
    return first;
}

// Gives the fielder of an assignment option the task the option stands for.
void FieldingAssignmentOptions::AssignOption(AssignmentOption* option)
{
    SelectTaskFielder(option->mSlot);
    switch (option->mKind) {
    case OPTION_CATCH:
        mFielderAI->CatchFly();
        break;
    case OPTION_PICK_UP:
        mFielderAI->FieldBall();
        break;
    case OPTION_WALL_CATCH:
        mFielderAI->LeapAtWall();
        break;
    case OPTION_OVER_WALL:
        mFielderAI->ChaseHomeRun(kPaceAllOut);
        break;
    case OPTION_CHASE:
        mFielderAI->FailToCatchBall();
        break;
    case OPTION_COMEBACKER:
        mFielderAI->CatchComebacker();
        break;
    }
}

// Sends other fielders after the ball, to miss it, along with the one who has the best option. A
// fielder goes when the ball is low enough where it passes nearest to them, and within
// kSecondCatchDistances there, and it gets there less than a second after they could first meet it
// or less than 30 feet from that place. Neighbours of the best fielder stay out of that, and most
// of them out of the rest. Anybody else goes for a ball that is still faster than 40 miles an hour
// when they get to it, if they are less than 1.5 seconds later and 40 feet farther off than the
// best fielder and can get to the place where they first meet it, with a dive, no later than the
// best one has the ball; the second baseman and the shortstop get 1.2 seconds more behind the
// pitcher. An infielder, or without a user a fielder who is in time for the ball's next event,
// dives if they can when they are about as far off as the best one and would be there at nearly the
// same time.
void FieldingAssignmentOptions::AssignOthers(AssignmentOption* option)
{
    if (mPredictions.mUnk0 != 0)
        return;
    int best = option->mSlot;
    float bestTime = option->mTime;
    float bestDistance = option->mDistance;
    int count = mSituation.mOptions.mCount;
    for (int i = 1; i < count; i++) {
        AssignmentOption* other = mSituation.mOptions.Get(i);
        int slot = other->mSlot;
        bool take = false;
        bool closeTogether = false;
        const float second = 1.0f;
        bool reaches = false;
        if (mPredictions.mPositions[slot].mArrivalTime >= 0.0f)
            reaches = true;
        float gain =
            mPredictions.mPositions[slot].mArrivalTime - mPredictions.mPositions[slot].mUnk44;
        if (reaches == true && gain > second) {
            DrawDebugSphere(mPredictions.mPositions[slot].mPosition, cFloatColor(124, 1, 230, 255),
                            7.0f);
            DrawDebugSphere(mPredictions.mPositions[slot].mUnk38, cFloatColor(124, 1, 230, 255),
                            7.0f);
            const float far = 360.0f;
            float distance = Length(Subtract(mPredictions.mPositions[slot].mPosition,
                                             mPredictions.mPositions[slot].mUnk38));
            closeTogether = distance < far;
        }
        bool partners = false;
        if (slot == INFIELD_SECONDBASE && best == INFIELD_SHORTSTOP)
            partners = true;
        if (slot == INFIELD_SHORTSTOP && best == INFIELD_SECONDBASE)
            partners = true;
        if (slot == INFIELD_THIRDBASE && best == INFIELD_SHORTSTOP)
            partners = true;
        if (slot == INFIELD_SHORTSTOP && best == INFIELD_THIRDBASE)
            partners = true;
        if (slot == INFIELD_FIRSTBASE && best == INFIELD_SECONDBASE)
            partners = true;
        if (slot == INFIELD_FIRSTBASE && best == INFIELD_PITCHER)
            partners = true;
        if (!partners && (closeTogether == true || (reaches == true && gain < second))) {
            if (mPredictions.mPositions[slot].mPosition.y
                < GetDefender(slot)->GetFieldingTuning()->GetSecondCatchHeight()) {
                float distance = mPredictions.mPositions[slot].mUnk30;
                if (distance < kSecondCatchDistances[slot])
                    take = true;
            }
        }
        if (!take) {
            bool allowed = true;
            if (slot == INFIELD_PITCHER && best == INFIELD_FIRSTBASE)
                allowed = false;
            if (slot == INFIELD_FIRSTBASE && best == INFIELD_SECONDBASE)
                allowed = false;
            if (slot == INFIELD_SECONDBASE && best == INFIELD_SHORTSTOP)
                allowed = false;
            if (slot == INFIELD_SHORTSTOP && best == INFIELD_SECONDBASE)
                allowed = false;
            if (slot == INFIELD_THIRDBASE && best == INFIELD_SHORTSTOP)
                allowed = false;
            if (slot == INFIELD_SHORTSTOP && best == INFIELD_THIRDBASE)
                allowed = false;
            bool middle = false;
            if (slot == INFIELD_SECONDBASE && best == INFIELD_PITCHER)
                middle = true;
            if (slot == INFIELD_SHORTSTOP && best == INFIELD_PITCHER)
                middle = true;
            if (allowed == true) {
                const float slow = 40.0f;
                float left = other->mTime - mScene->GetFrameTime();
                if (left > mBall->GetRemainingTime())
                    left = mBall->GetRemainingTime();
                float speed = Length(mBall->GetVelocityAfter(left)) * (1.0f / 17.6f);
                if (speed > slow) {
                    const float later = 1.5f;
                    const float farther = 480.0f;
                    if (other->mTime < bestTime + later
                        && other->mDistance < bestDistance + farther) {
                        COORD3 point = gZeroCoord3;
                        if (other->mKind == OPTION_PICK_UP
                            || mPredictions.mPositions[slot].mUnk4C) {
                            cPlayer* chaser = GetDefender(slot);
                            point = mPredictions.mPositions[slot].mUnk38;
                            float time =
                                chaser->GetFieldingTime(point, &point, kPaceAllOut, 10, 0, 0);
                            time += mScene->GetFrameTime();
                            float extra = 0.0f;
                            if (middle == true)
                                extra += 1.2f;
                            if (time <= bestTime + extra) {
                                take = true;
                                mPredictions.mPositions[slot].mArrivalTime =
                                    mPredictions.mPositions[slot].mUnk44;
                                mPredictions.mPositions[slot].mPosition = point;
                            }
                        }
                    }
                }
            }
        }
        if (take == true) {
            AssignmentOption chase = *other;
            bool dive = false;
            cPlayer* fielder = GetDefender(slot);
            FielderPositionRecord& record = mPredictions.mPositions[slot];
            chase.mKind = OPTION_CHASE;
            bool automatic = mScene->GetControllerSlot(4) == -1;
            if (IsOutsideOutfield(slot)
                || (automatic && HasTimeBeforeBallEvent(chase.mTime - mScene->GetFrameTime()))) {
                if (bestDistance > 0.0f) {
                    float near = 0.3f;
                    float ratio = chase.mDistance / bestDistance;
                    if (Abs(ratio - 1.0f) < near) {
                        COORD3 point = record.mPosition;
                        float time =
                            fielder->GetFieldingTime(point, &point, kPaceAllOut, 10, 0, 0);
                        time += mScene->GetFrameTime();
                        float wait = time - bestTime;
                        float early = 0.2f;
                        float late = 0.1f;
                        if (wait > -early && wait < late) {
                            float left = record.mUnk44 - mScene->GetFrameTime();
                            COORD3 velocity = mBall->GetVelocityAfter(left);
                            float speedSquared = DotProduct(velocity, velocity);
                            float heading = GetHeading(Negate(velocity));
                            dive = fielder->CanDive(0, &mPredictions.mPositions[slot].mUnk38,
                                                    &heading, &speedSquared);
                        }
                    }
                }
            }
            int mode = dive ? 4 : 3;
            mPredictions.mPositions[slot].mUnk58 = mode;
            AssignOption(&chase);
        }
    }
}

// Has every fielder with time to wait face the ball for that long.
void FieldingAssignmentOptions::AssignWaits()
{
    for (cPositionIterator it(mScene, POSITIONS_FIELDERS);
         it.GetPosition() != cPositionIterator::END; ++it) {
        FielderPositionRecord& record = mPredictions.mPositions[it.GetPosition()];
        if (record.mUnk50 > 0.0f) {
            SelectTaskFielder(it.GetPosition());
            mFielderAI->QueueFacingTaskIfReady(record.mUnk50, 1, 0, 2, 3);
        }
        record.mUnk50 = 0.0f;
    }
}

// Does nothing in this build.
void FieldingAssignmentOptions::OnOptionsSorted()
{
}

// Sets coverage for the default play, with the catcher at home and the corners at their bases.
void cLivePlayAI::DefaultPlayCoverage()
{
    Begin();
    AddOption(kSlotPitcher);
    AddOption(kSlotFirstBaseman);
    AddOption(kSlotSecondBaseman);
    AddOption(kSlotThirdBaseman);
    AddOption(kSlotShortStop);
    AddOption(kSlotLeftFielder);
    AddOption(kSlotCenterFielder);
    AddOption(kSlotRightFielder);
    StartOptions();

    SelectTaskFielder(INFIELD_PITCHER);
    QueueTask18(0);

    SelectTaskFielder(INFIELD_CATCHER);
    AssignSelectedFielderToBase(3);

    SelectTaskFielder(INFIELD_FIRSTBASE);
    AssignSelectedFielderToBase(0);

    SelectTaskFielder(INFIELD_SECONDBASE);
    AssignSelectedFielderToBase(1);

    SelectTaskFielder(INFIELD_THIRDBASE);
    AssignSelectedFielderToBase(2);

    SelectTaskFielder(INFIELD_SHORTSTOP);
    QueueTask18(1);

    SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_LEFT);
    QueueTask18(2);

    SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_CENTER);
    QueueTask29(3, 4);

    SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_RIGHT);
    QueueTask29(3, 4);

    Disable();
}

// Gives the pitcher and catcher their standard pitch tasks and keeps the other fielders in readiness.
void cLivePlayAI::StandardPitchCoverage()
{
    Begin();

    SelectTaskFielder(INFIELD_PITCHER);
    QueueTask1();

    SelectTaskFielder(INFIELD_CATCHER);
    QueueReturnToPitcher();

    SelectTaskFielder(INFIELD_FIRSTBASE);
    QueueTask14(2, 2);
    QueueWatchTask(-1.0f, 1, 2);

    SelectTaskFielder(INFIELD_SECONDBASE);
    QueueTask14(2, 2);
    QueueWatchTask(-1.0f, 1, 2);

    SelectTaskFielder(INFIELD_THIRDBASE);
    QueueTask14(2, 2);
    QueueWatchTask(-1.0f, 1, 2);

    SelectTaskFielder(INFIELD_SHORTSTOP);
    QueueTask14(2, 2);
    QueueWatchTask(-1.0f, 1, 2);

    SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_LEFT);
    QueueTask14(2, 2);
    QueueWatchTask(-1.0f, 1, 2);

    SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_CENTER);
    QueueTask14(2, 2);
    QueueWatchTask(-1.0f, 1, 2);

    SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_RIGHT);
    QueueTask14(2, 2);
    QueueWatchTask(-1.0f, 1, 2);

    Disable();
}

// Keeps the bases covered on a single to left with nobody on.
void cLivePlayAI::CoverLeftFieldSingleBasesEmpty()
{
    Begin();
    AddOption(kSlotPitcher);
    AddOption(kSlotThirdBaseman);
    AddOption(kSlotShortStop);
    AddOption(kSlotLeftFielder);
    AddOption(kSlotCenterFielder);
    StartOptions();

    SelectTaskFielder(INFIELD_PITCHER);
    QueueWatchTask(-1.0f, 1, 2);

    SelectTaskFielder(INFIELD_CATCHER);
    AssignSelectedFielderToBase(3);

    SelectTaskFielder(INFIELD_FIRSTBASE);
    AssignSelectedFielderToBase(0);

    SelectTaskFielder(INFIELD_SECONDBASE);
    AssignSelectedFielderToBase(1);

    SelectTaskFielder(INFIELD_THIRDBASE);
    AssignSelectedFielderToBase(2);

    SelectTaskFielder(INFIELD_SHORTSTOP);
    CoverBaseOrFallback(1, -1);

    SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_LEFT);
    QueueTask29(3, 4);

    SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_CENTER);
    QueueTask29(3, 4);

    SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_RIGHT);
    QueueOutfieldBackup(2, 2);

    Disable();
}

// Queues the extra pitcher task and shortstop fallback for a single to left with a runner on first.
void cLivePlayAI::CoverLeftFieldSingleFirst()
{
    Begin();
    AddOption(kSlotPitcher);
    AddOption(kSlotThirdBaseman);
    AddOption(kSlotShortStop);
    AddOption(kSlotLeftFielder);
    AddOption(kSlotCenterFielder);
    StartOptions();

    SelectTaskFielder(INFIELD_PITCHER);
    QueueWatchTask(1.2f, 2, 3);
    QueueTask41();

    SelectTaskFielder(INFIELD_CATCHER);
    AssignSelectedFielderToBase(3);

    SelectTaskFielder(INFIELD_FIRSTBASE);
    AssignSelectedFielderToBase(0);

    SelectTaskFielder(INFIELD_SECONDBASE);
    AssignSelectedFielderToBase(1);

    SelectTaskFielder(INFIELD_THIRDBASE);
    AssignSelectedFielderToBase(2);

    SelectTaskFielder(INFIELD_SHORTSTOP);
    CoverBaseOrFallback(1, 1);

    SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_LEFT);
    QueueTask29(3, 4);

    SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_CENTER);
    QueueTask29(3, 4);

    SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_RIGHT);
    QueueOutfieldBackup(1, 1);

    Disable();
}

// Assigns the shortstop and pitcher for a single to left with a runner on second or the bases loaded.
void cLivePlayAI::CoverLeftFieldSingleSecondOrLoaded()
{
    Begin();
    AddOption(kSlotPitcher);
    AddOption(kSlotThirdBaseman);
    AddOption(kSlotShortStop);
    AddOption(kSlotLeftFielder);
    AddOption(kSlotCenterFielder);
    StartOptions();

    SelectTaskFielder(INFIELD_PITCHER);
    QueueWatchTask(1.2f, 2, 2);
    QueueAlternateBaseTask(3, 2, 3);

    SelectTaskFielder(INFIELD_CATCHER);
    AssignSelectedFielderToBase(3);

    SelectTaskFielder(INFIELD_FIRSTBASE);
    AssignSelectedFielderToBase(0);

    SelectTaskFielder(INFIELD_SECONDBASE);
    AssignSelectedFielderToBase(1);

    SelectTaskFielder(INFIELD_THIRDBASE);
    AssignSelectedFielderToBase(2);

    SelectTaskFielder(INFIELD_SHORTSTOP);
    CoverBaseOrFallback(2, -1);

    SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_LEFT);
    QueueTask29(3, 4);

    SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_CENTER);
    QueueTask29(3, 4);

    SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_RIGHT);
    QueueOutfieldBackup(2, 2);

    Disable();
}

// Gives the shortstop a third-base option on a single to left with runners on second and third.
void cLivePlayAI::CoverLeftFieldSingleSecondAndThird()
{
    Begin();
    AddOption(kSlotThirdBaseman);
    AddOption(kSlotShortStop);
    AddOption(kSlotLeftFielder);
    AddOption(kSlotCenterFielder);
    StartOptions();

    SelectTaskFielder(INFIELD_PITCHER);
    QueueWatchTask(1.2f, 2, 2);
    QueueAlternateBaseTask(3, 2, 3);

    SelectTaskFielder(INFIELD_CATCHER);
    AssignSelectedFielderToBase(3);

    SelectTaskFielder(INFIELD_FIRSTBASE);
    AssignSelectedFielderToBase(0);

    SelectTaskFielder(INFIELD_SECONDBASE);
    AssignSelectedFielderToBase(1);

    SelectTaskFielder(INFIELD_THIRDBASE);
    AssignSelectedFielderToBase(2);

    SelectTaskFielder(INFIELD_SHORTSTOP);
    CoverBaseOrFallback(3, 2);

    SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_LEFT);
    QueueTask29(3, 4);

    SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_CENTER);
    QueueTask29(3, 4);

    SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_RIGHT);
    QueueOutfieldBackup(1, 1);

    Disable();
}

// Uses the left-side foul-ball options and keeps a defender at home.
void cLivePlayAI::CoverLeftFieldFoulSingle()
{
    Begin();
    EnableOptions(1);
    AddFoulOption(kSlotThirdBaseman);
    AddFoulOption(kSlotCatcher);
    AddFoulOption(kSlotLeftFielder);
    StartOptions();

    SelectTaskFielder(INFIELD_PITCHER);
    QueueWatchTask(-1.0f, 1, 2);

    SelectTaskFielder(INFIELD_CATCHER);
    AssignSelectedFielderToBase(3);

    SelectTaskFielder(INFIELD_FIRSTBASE);
    QueueWatchTask(-1.0f, 1, 2);

    SelectTaskFielder(INFIELD_SECONDBASE);
    QueueWatchTask(-1.0f, 1, 2);

    SelectTaskFielder(INFIELD_THIRDBASE);
    QueueWatchTask(-1.0f, 1, 2);

    SelectTaskFielder(INFIELD_SHORTSTOP);
    QueueWatchTask(-1.0f, 1, 2);

    SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_LEFT);
    QueueWatchTask(-1.0f, 1, 2);

    SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_CENTER);
    QueueWatchTask(-1.0f, 1, 2);

    SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_RIGHT);
    QueueWatchTask(-1.0f, 1, 2);

    Disable();
}

// Splits second-base coverage between the middle infielders on a single to center with nobody on.
void cLivePlayAI::CoverCenterFieldSingleBasesEmpty()
{
    Begin();
    AddOption(kSlotPitcher);
    AddOption(kSlotShortStop);
    AddOption(kSlotSecondBaseman);
    AddOption(kSlotCenterFielder);
    AddOption(kSlotLeftFielder);
    AddOption(kSlotRightFielder);
    AddOption(kSlotThirdBaseman);
    StartOptions();

    SelectTaskFielder(INFIELD_PITCHER);
    QueueWatchTask(-1.0f, 1, 2);

    SelectTaskFielder(INFIELD_CATCHER);
    AssignSelectedFielderToBase(3);

    SelectTaskFielder(INFIELD_FIRSTBASE);
    AssignSelectedFielderToBase(0);

    SelectTaskFielder(INFIELD_SECONDBASE);
    CoverSecondFromMiddle();

    SelectTaskFielder(INFIELD_THIRDBASE);
    AssignSelectedFielderToBase(2);

    SelectTaskFielder(INFIELD_SHORTSTOP);
    CoverSecondFromMiddle();

    SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_LEFT);
    QueueTask29(3, 4);

    SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_CENTER);
    QueueTask29(3, 4);

    SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_RIGHT);
    QueueTask29(3, 4);

    Disable();
}

// Adds a pitcher task and shortstop backup on a single to center with a runner on first.
void cLivePlayAI::CoverCenterFieldSingleFirst()
{
    Begin();
    AddOption(kSlotPitcher);
    AddOption(kSlotShortStop);
    AddOption(kSlotSecondBaseman);
    AddOption(kSlotCenterFielder);
    AddOption(kSlotLeftFielder);
    AddOption(kSlotRightFielder);
    AddOption(kSlotThirdBaseman);
    StartOptions();

    SelectTaskFielder(INFIELD_PITCHER);
    QueueWatchTask(1.2f, 2, 3);
    QueueAlternateBaseTask(2, 2, 3);

    SelectTaskFielder(INFIELD_CATCHER);
    AssignSelectedFielderToBase(3);

    SelectTaskFielder(INFIELD_FIRSTBASE);
    AssignSelectedFielderToBase(0);

    SelectTaskFielder(INFIELD_SECONDBASE);
    AssignSelectedFielderToBase(1);

    SelectTaskFielder(INFIELD_THIRDBASE);
    AssignSelectedFielderToBase(2);

    SelectTaskFielder(INFIELD_SHORTSTOP);
    CoverBaseOrFallback(2, 1);

    SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_LEFT);
    QueueTask29(3, 4);

    SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_CENTER);
    QueueTask29(3, 4);

    SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_RIGHT);
    QueueTask29(3, 4);

    Disable();
}

// Sets the pitcher and shortstop options on a single to center with runners at the corners.
void cLivePlayAI::CoverCenterFieldSingleFirstAndThird()
{
    Begin();
    AddOption(kSlotPitcher);
    AddOption(kSlotShortStop);
    AddOption(kSlotSecondBaseman);
    AddOption(kSlotCenterFielder);
    AddOption(kSlotLeftFielder);
    AddOption(kSlotRightFielder);
    AddOption(kSlotThirdBaseman);
    StartOptions();

    SelectTaskFielder(INFIELD_PITCHER);
    QueueWatchTask(1.2f, 2, 3);
    QueueAlternateBaseTask(2, 2, 3);

    SelectTaskFielder(INFIELD_CATCHER);
    AssignSelectedFielderToBase(3);

    SelectTaskFielder(INFIELD_FIRSTBASE);
    AssignSelectedFielderToBase(0);

    SelectTaskFielder(INFIELD_SECONDBASE);
    AssignSelectedFielderToBase(1);

    SelectTaskFielder(INFIELD_THIRDBASE);
    AssignSelectedFielderToBase(2);

    SelectTaskFielder(INFIELD_SHORTSTOP);
    CoverBaseOrFallback(2, 1);

    SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_LEFT);
    QueueTask29(3, 4);

    SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_CENTER);
    QueueTask29(3, 4);

    SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_RIGHT);
    QueueTask29(3, 4);

    Disable();
}

// Sends the shortstop home with second base as fallback on a single to center with a runner on second or the bases loaded.
void cLivePlayAI::CoverCenterFieldSingleSecondOrLoaded()
{
    Begin();
    AddOption(kSlotPitcher);
    AddOption(kSlotShortStop);
    AddOption(kSlotSecondBaseman);
    AddOption(kSlotCenterFielder);
    AddOption(kSlotLeftFielder);
    AddOption(kSlotRightFielder);
    StartOptions();

    SelectTaskFielder(INFIELD_PITCHER);
    QueueWatchTask(1.2f, 2, 2);
    QueueAlternateBaseTask(3, 2, 3);

    SelectTaskFielder(INFIELD_CATCHER);
    AssignSelectedFielderToBase(3);

    SelectTaskFielder(INFIELD_FIRSTBASE);
    AssignSelectedFielderToBase(0);

    SelectTaskFielder(INFIELD_SECONDBASE);
    AssignSelectedFielderToBase(1);

    SelectTaskFielder(INFIELD_THIRDBASE);
    AssignSelectedFielderToBase(2);

    SelectTaskFielder(INFIELD_SHORTSTOP);
    CoverBaseOrFallback(3, 1);

    SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_LEFT);
    QueueTask29(3, 4);

    SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_CENTER);
    QueueTask29(3, 4);

    SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_RIGHT);
    QueueTask29(3, 4);

    Disable();
}

// Sets the second baseman's coverage option on a single to right with nobody on.
void cLivePlayAI::CoverRightFieldSingleBasesEmpty()
{
    Begin();
    AddOption(kSlotPitcher);
    AddOption(kSlotFirstBaseman);
    AddOption(kSlotSecondBaseman);
    AddOption(kSlotRightFielder);
    AddOption(kSlotCenterFielder);
    StartOptions();

    SelectTaskFielder(INFIELD_PITCHER);
    QueueWatchTask(-1.0f, 1, 2);

    SelectTaskFielder(INFIELD_CATCHER);
    AssignSelectedFielderToBase(3);

    SelectTaskFielder(INFIELD_FIRSTBASE);
    AssignSelectedFielderToBase(0);

    SelectTaskFielder(INFIELD_SECONDBASE);
    CoverBaseOrFallback(1, 1);

    SelectTaskFielder(INFIELD_THIRDBASE);
    AssignSelectedFielderToBase(2);

    SelectTaskFielder(INFIELD_SHORTSTOP);
    AssignSelectedFielderToBase(1);

    SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_LEFT);
    QueueOutfieldBackup(2, 2);

    SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_CENTER);
    QueueTask29(3, 4);

    SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_RIGHT);
    QueueTask29(3, 4);

    Disable();
}

// Adds the pitcher's task on a single to right with a runner on first.
void cLivePlayAI::CoverRightFieldSingleFirst()
{
    Begin();
    AddOption(kSlotPitcher);
    AddOption(kSlotFirstBaseman);
    AddOption(kSlotSecondBaseman);
    AddOption(kSlotRightFielder);
    AddOption(kSlotCenterFielder);
    StartOptions();

    SelectTaskFielder(INFIELD_PITCHER);
    QueueWatchTask(1.2f, 2, 3);
    QueueTask41();

    SelectTaskFielder(INFIELD_CATCHER);
    AssignSelectedFielderToBase(3);

    SelectTaskFielder(INFIELD_FIRSTBASE);
    AssignSelectedFielderToBase(0);

    SelectTaskFielder(INFIELD_SECONDBASE);
    CoverBaseOrFallback(1, 1);

    SelectTaskFielder(INFIELD_THIRDBASE);
    AssignSelectedFielderToBase(2);

    SelectTaskFielder(INFIELD_SHORTSTOP);
    AssignSelectedFielderToBase(1);

    SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_LEFT);
    QueueOutfieldBackup(2, 2);

    SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_CENTER);
    QueueTask29(3, 4);

    SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_RIGHT);
    QueueTask29(3, 4);

    Disable();
}

// Sets the pitcher's alternate task on a single to right with a runner on second or the bases loaded.
void cLivePlayAI::CoverRightFieldSingleSecondOrLoaded()
{
    Begin();
    AddOption(kSlotPitcher);
    AddOption(kSlotFirstBaseman);
    AddOption(kSlotSecondBaseman);
    AddOption(kSlotRightFielder);
    AddOption(kSlotCenterFielder);
    StartOptions();

    SelectTaskFielder(INFIELD_PITCHER);
    QueueWatchTask(1.2f, 2, 2);
    QueueAlternateBaseTask(3, 2, 3);

    SelectTaskFielder(INFIELD_CATCHER);
    AssignSelectedFielderToBase(3);

    SelectTaskFielder(INFIELD_FIRSTBASE);
    AssignSelectedFielderToBase(0);

    SelectTaskFielder(INFIELD_SECONDBASE);
    CoverBaseOrFallback(1, 1);

    SelectTaskFielder(INFIELD_THIRDBASE);
    AssignSelectedFielderToBase(2);

    SelectTaskFielder(INFIELD_SHORTSTOP);
    AssignSelectedFielderToBase(1);

    SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_LEFT);
    QueueOutfieldBackup(2, 2);

    SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_CENTER);
    QueueTask29(3, 4);

    SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_RIGHT);
    QueueTask29(3, 4);

    Disable();
}

// Keeps home covered on a single to right with a runner on third.
void cLivePlayAI::CoverRightFieldSingleThird()
{
    Begin();
    AddOption(kSlotPitcher);
    AddOption(kSlotFirstBaseman);
    AddOption(kSlotSecondBaseman);
    AddOption(kSlotRightFielder);
    AddOption(kSlotCenterFielder);
    StartOptions();

    SelectTaskFielder(INFIELD_PITCHER);
    QueueWatchTask(1.2f, 2, 2);
    QueueAlternateBaseTask(3, 2, 3);

    SelectTaskFielder(INFIELD_CATCHER);
    AssignSelectedFielderToBase(3);

    SelectTaskFielder(INFIELD_FIRSTBASE);
    AssignSelectedFielderToBase(0);

    SelectTaskFielder(INFIELD_SECONDBASE);
    CoverBaseOrFallback(1, 1);

    SelectTaskFielder(INFIELD_THIRDBASE);
    AssignSelectedFielderToBase(2);

    SelectTaskFielder(INFIELD_SHORTSTOP);
    AssignSelectedFielderToBase(1);

    SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_LEFT);
    QueueOutfieldBackup(2, 2);

    SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_CENTER);
    QueueTask29(3, 4);

    SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_RIGHT);
    QueueTask29(3, 4);

    Disable();
}

// Covers all bases and sends the center and right fielders to the right-field play.
void cLivePlayAI::CoverRightFieldSingleFirstAndThird()
{
    Begin();
    AddOption(kSlotPitcher);
    AddOption(kSlotFirstBaseman);
    AddOption(kSlotSecondBaseman);
    AddOption(kSlotRightFielder);
    AddOption(kSlotCenterFielder);
    StartOptions();

    SelectTaskFielder(INFIELD_PITCHER);
    QueueAlternateBaseTask(0, 2, 3);

    SelectTaskFielder(INFIELD_CATCHER);
    AssignSelectedFielderToBase(3);

    SelectTaskFielder(INFIELD_FIRSTBASE);
    AssignSelectedFielderToBase(0);

    SelectTaskFielder(INFIELD_SECONDBASE);
    QueueAlternateBaseTask(0, 2, 3);

    SelectTaskFielder(INFIELD_THIRDBASE);
    AssignSelectedFielderToBase(2);

    SelectTaskFielder(INFIELD_SHORTSTOP);
    AssignSelectedFielderToBase(1);

    SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_LEFT);
    QueueOutfieldBackup(2, 2);

    SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_CENTER);
    QueueTask29(3, 4);

    SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_RIGHT);
    QueueTask29(3, 4);

    Disable();
}

// Sends the second baseman home with second base as fallback on a single to right with the bases loaded.
void cLivePlayAI::CoverRightFieldSingleBasesLoaded()
{
    Begin();
    AddOption(kSlotPitcher);
    AddOption(kSlotFirstBaseman);
    AddOption(kSlotSecondBaseman);
    AddOption(kSlotRightFielder);
    AddOption(kSlotCenterFielder);
    StartOptions();

    SelectTaskFielder(INFIELD_PITCHER);
    QueueAlternateBaseTask(0, 2, 3);

    SelectTaskFielder(INFIELD_CATCHER);
    AssignSelectedFielderToBase(3);

    SelectTaskFielder(INFIELD_FIRSTBASE);
    AssignSelectedFielderToBase(0);

    SelectTaskFielder(INFIELD_SECONDBASE);
    CoverBaseOrFallback(3, 1);

    SelectTaskFielder(INFIELD_THIRDBASE);
    AssignSelectedFielderToBase(2);

    SelectTaskFielder(INFIELD_SHORTSTOP);
    AssignSelectedFielderToBase(1);

    SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_LEFT);
    QueueOutfieldBackup(2, 2);

    SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_CENTER);
    QueueTask29(3, 4);

    SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_RIGHT);
    QueueTask29(3, 4);

    Disable();
}

// Uses the right-side foul-ball options and keeps a defender at home.
void cLivePlayAI::CoverRightFieldFoulSingle()
{
    Begin();
    EnableOptions(1);
    AddFoulOption(kSlotFirstBaseman);
    AddFoulOption(kSlotCatcher);
    AddFoulOption(kSlotRightFielder);
    StartOptions();

    SelectTaskFielder(INFIELD_PITCHER);
    QueueWatchTask(-1.0f, 1, 2);

    SelectTaskFielder(INFIELD_CATCHER);
    AssignSelectedFielderToBase(3);

    SelectTaskFielder(INFIELD_FIRSTBASE);
    QueueWatchTask(-1.0f, 1, 2);

    SelectTaskFielder(INFIELD_SECONDBASE);
    QueueWatchTask(-1.0f, 1, 2);

    SelectTaskFielder(INFIELD_THIRDBASE);
    QueueWatchTask(-1.0f, 1, 2);

    SelectTaskFielder(INFIELD_SHORTSTOP);
    QueueWatchTask(-1.0f, 1, 2);

    SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_LEFT);
    QueueWatchTask(-1.0f, 1, 2);

    SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_CENTER);
    QueueWatchTask(-1.0f, 1, 2);

    SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_RIGHT);
    QueueWatchTask(-1.0f, 1, 2);

    Disable();
}

// Gives the shortstop the second-base option on a double to left with nobody on.
void cLivePlayAI::CoverLeftFieldDoubleBasesEmpty()
{
    Begin();
    AddOption(kSlotShortStop);
    AddOption(kSlotLeftFielder);
    AddOption(kSlotCenterFielder);
    StartOptions();

    SelectTaskFielder(INFIELD_PITCHER);
    QueueWatchTask(1.2f, 2, 3);
    QueueAlternateBaseTask(2, 2, 2);

    SelectTaskFielder(INFIELD_CATCHER);
    AssignSelectedFielderToBase(3);

    SelectTaskFielder(INFIELD_FIRSTBASE);
    AssignSelectedFielderToBase(0);

    SelectTaskFielder(INFIELD_SECONDBASE);
    AssignSelectedFielderToBase(1);

    SelectTaskFielder(INFIELD_THIRDBASE);
    AssignSelectedFielderToBase(2);

    SelectTaskFielder(INFIELD_SHORTSTOP);
    QueueTask18(1);

    SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_LEFT);
    QueueTask29(3, 4);

    SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_CENTER);
    QueueTask29(3, 4);

    SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_RIGHT);
    QueueOutfieldBackup(2, 2);

    Disable();
}

// Sets both the first baseman's backup and the shortstop's home option on a double to left with a runner on first.
void cLivePlayAI::CoverLeftFieldDoubleFirst()
{
    Begin();
    AddOption(kSlotShortStop);
    AddOption(kSlotLeftFielder);
    AddOption(kSlotCenterFielder);
    AddOption(kSlotThirdBaseman);
    StartOptions();

    SelectTaskFielder(INFIELD_PITCHER);
    QueueWatchTask(1.2f, 2, 3);
    QueueAlternateBaseTask(2, 2, 2);

    SelectTaskFielder(INFIELD_CATCHER);
    AssignSelectedFielderToBase(3);

    SelectTaskFielder(INFIELD_FIRSTBASE);
    AssignSelectedFielderToFirstBase(3);

    SelectTaskFielder(INFIELD_SECONDBASE);
    AssignSelectedFielderToBase(1);

    SelectTaskFielder(INFIELD_THIRDBASE);
    AssignSelectedFielderToBase(2);

    SelectTaskFielder(INFIELD_SHORTSTOP);
    QueueTask18(3);

    SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_LEFT);
    QueueTask29(3, 4);

    SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_CENTER);
    QueueTask29(3, 4);

    SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_RIGHT);
    QueueOutfieldBackup(2, 2);

    Disable();
}

// Sets the first baseman's backup on a double to left with a runner on second.
void cLivePlayAI::CoverLeftFieldDoubleSecond()
{
    Begin();
    AddOption(kSlotShortStop);
    AddOption(kSlotLeftFielder);
    AddOption(kSlotCenterFielder);
    AddOption(kSlotPitcher);
    AddOption(kSlotThirdBaseman);
    StartOptions();

    SelectTaskFielder(INFIELD_PITCHER);
    QueueWatchTask(1.2f, 2, 3);
    QueueAlternateBaseTask(3, 2, 2);

    SelectTaskFielder(INFIELD_CATCHER);
    AssignSelectedFielderToBase(3);

    SelectTaskFielder(INFIELD_FIRSTBASE);
    AssignSelectedFielderToFirstBase(3);

    SelectTaskFielder(INFIELD_SECONDBASE);
    AssignSelectedFielderToBase(1);

    SelectTaskFielder(INFIELD_THIRDBASE);
    AssignSelectedFielderToBase(2);

    SelectTaskFielder(INFIELD_SHORTSTOP);
    QueueTask18(2);

    SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_LEFT);
    QueueTask29(3, 4);

    SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_CENTER);
    QueueTask29(3, 4);

    SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_RIGHT);
    QueueOutfieldBackup(2, 2);

    Disable();
}

// Keeps home covered and gives the shortstop the third-base option on a double to left with a runner on third.
void cLivePlayAI::CoverLeftFieldDoubleThird()
{
    Begin();
    AddOption(kSlotShortStop);
    AddOption(kSlotLeftFielder);
    AddOption(kSlotCenterFielder);
    AddOption(kSlotPitcher);
    AddOption(kSlotSecondBaseman);
    AddOption(kSlotThirdBaseman);
    StartOptions();

    SelectTaskFielder(INFIELD_PITCHER);
    QueueWatchTask(-1.0f, 1, 2);

    SelectTaskFielder(INFIELD_CATCHER);
    AssignSelectedFielderToBase(3);

    SelectTaskFielder(INFIELD_FIRSTBASE);
    AssignSelectedFielderToFirstBase(3);

    SelectTaskFielder(INFIELD_SECONDBASE);
    AssignSelectedFielderToBase(1);

    SelectTaskFielder(INFIELD_THIRDBASE);
    AssignSelectedFielderToBase(2);

    SelectTaskFielder(INFIELD_SHORTSTOP);
    QueueTask18(2);

    SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_LEFT);
    QueueTask29(3, 4);

    SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_CENTER);
    QueueTask29(3, 4);

    SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_RIGHT);
    QueueOutfieldBackup(2, 2);

    Disable();
}

// Covers the bases and adds the shortstop's third-base option on a double to left with runners on second and third.
void cLivePlayAI::CoverLeftFieldDoubleSecondAndThird()
{
    Begin();
    AddOption(kSlotShortStop);
    AddOption(kSlotLeftFielder);
    AddOption(kSlotCenterFielder);
    AddOption(kSlotPitcher);
    AddOption(kSlotSecondBaseman);
    AddOption(kSlotThirdBaseman);
    StartOptions();

    SelectTaskFielder(INFIELD_PITCHER);
    QueueWatchTask(1.2f, 2, 3);
    QueueAlternateBaseTask(3, 2, 2);

    SelectTaskFielder(INFIELD_CATCHER);
    AssignSelectedFielderToBase(3);

    SelectTaskFielder(INFIELD_FIRSTBASE);
    AssignSelectedFielderToBase(0);

    SelectTaskFielder(INFIELD_SECONDBASE);
    AssignSelectedFielderToBase(1);

    SelectTaskFielder(INFIELD_THIRDBASE);
    AssignSelectedFielderToBase(2);

    SelectTaskFielder(INFIELD_SHORTSTOP);
    QueueTask18(2);

    SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_LEFT);
    QueueTask29(3, 4);

    SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_CENTER);
    QueueTask29(3, 4);

    SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_RIGHT);
    QueueOutfieldBackup(2, 2);

    Disable();
}

// Keeps the outfield behind the base coverage on a double to left with runners on.
void cLivePlayAI::CoverLeftFieldDoubleWithRunners()
{
    Begin();
    AddOption(kSlotShortStop);
    AddOption(kSlotLeftFielder);
    AddOption(kSlotCenterFielder);
    AddOption(kSlotPitcher);
    AddOption(kSlotSecondBaseman);
    StartOptions();

    SelectTaskFielder(INFIELD_PITCHER);
    QueueWatchTask(1.2f, 2, 3);
    QueueAlternateBaseTask(3, 2, 2);

    SelectTaskFielder(INFIELD_CATCHER);
    AssignSelectedFielderToBase(3);

    SelectTaskFielder(INFIELD_FIRSTBASE);
    AssignSelectedFielderToBase(0);

    SelectTaskFielder(INFIELD_SECONDBASE);
    AssignSelectedFielderToBase(1);

    SelectTaskFielder(INFIELD_THIRDBASE);
    AssignSelectedFielderToBase(2);

    SelectTaskFielder(INFIELD_SHORTSTOP);
    QueueTask18(2);

    SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_LEFT);
    QueueTask29(3, 4);

    SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_CENTER);
    QueueTask29(3, 4);

    SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_RIGHT);
    QueueOutfieldBackup(2, 2);

    Disable();
}

// Sets base coverage and the shortstop's second-base option on a double down the left-field line with nobody on.
void cLivePlayAI::CoverLeftFieldLineDoubleBasesEmpty()
{
    Begin();
    AddOption(kSlotThirdBaseman);
    AddOption(kSlotShortStop);
    AddOption(kSlotLeftFielder);
    StartOptions();

    SelectTaskFielder(INFIELD_PITCHER);
    QueueWatchTask(1.2f, 2, 3);
    QueueAlternateBaseTask(2, 2, 2);

    SelectTaskFielder(INFIELD_CATCHER);
    AssignSelectedFielderToBase(3);

    SelectTaskFielder(INFIELD_FIRSTBASE);
    AssignSelectedFielderToBase(0);

    SelectTaskFielder(INFIELD_SECONDBASE);
    AssignSelectedFielderToBase(1);

    SelectTaskFielder(INFIELD_THIRDBASE);
    AssignSelectedFielderToBase(2);

    SelectTaskFielder(INFIELD_SHORTSTOP);
    QueueTask18(1);

    SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_LEFT);
    QueueTask29(3, 4);

    SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_CENTER);
    QueueTask29(3, 4);

    SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_RIGHT);
    QueueOutfieldBackup(2, 2);

    Disable();
}

// Gives the shortstop third base and uses the right fielder as backup on a double down the left-field line with runners on.
void cLivePlayAI::CoverLeftFieldLineDoubleWithRunners()
{
    Begin();
    AddOption(kSlotThirdBaseman);
    AddOption(kSlotShortStop);
    AddOption(kSlotLeftFielder);
    StartOptions();

    SelectTaskFielder(INFIELD_PITCHER);
    QueueWatchTask(1.2f, 2, 3);
    QueueAlternateBaseTask(3, 2, 2);

    SelectTaskFielder(INFIELD_CATCHER);
    AssignSelectedFielderToBase(3);

    SelectTaskFielder(INFIELD_FIRSTBASE);
    AssignSelectedFielderToBase(0);

    SelectTaskFielder(INFIELD_SECONDBASE);
    AssignSelectedFielderToBase(1);

    SelectTaskFielder(INFIELD_THIRDBASE);
    AssignSelectedFielderToBase(2);

    SelectTaskFielder(INFIELD_SHORTSTOP);
    QueueTask18(2);

    SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_LEFT);
    QueueTask29(3, 4);

    SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_CENTER);
    QueueTask29(3, 4);

    SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_RIGHT);
    QueueOutfieldBackup(2, 2);

    Disable();
}

// Enables foul-ball options and keeps the right side ready for a double to left in foul territory.
void cLivePlayAI::CoverLeftFieldFoulDouble()
{
    Begin();
    EnableOptions(1);
    AddFoulOption(kSlotThirdBaseman);
    AddFoulOption(kSlotLeftFielder);
    StartOptions();

    SelectTaskFielder(INFIELD_PITCHER);
    QueueWatchTask(-1.0f, 1, 2);

    SelectTaskFielder(INFIELD_CATCHER);
    AssignSelectedFielderToBase(3);

    SelectTaskFielder(INFIELD_FIRSTBASE);
    QueueWatchTask(-1.0f, 1, 2);

    SelectTaskFielder(INFIELD_SECONDBASE);
    AssignSelectedFielderToBase(1);

    SelectTaskFielder(INFIELD_THIRDBASE);
    AssignSelectedFielderToBase(2);

    SelectTaskFielder(INFIELD_SHORTSTOP);
    QueueAlternateBaseTask(2, 2, 3);

    SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_LEFT);
    QueueTask14(2, 2);
    QueueWatchTask(-1.0f, 1, 2);

    SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_CENTER);
    QueueTask14(2, 2);
    QueueWatchTask(-1.0f, 1, 2);

    SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_RIGHT);
    QueueTask14(2, 2);
    QueueWatchTask(-1.0f, 1, 2);

    Disable();
}

// Gives the second baseman third base on a double to right with nobody on.
void cLivePlayAI::CoverRightFieldDoubleBasesEmpty()
{
    Begin();
    AddOption(kSlotSecondBaseman);
    AddOption(kSlotRightFielder);
    AddOption(kSlotCenterFielder);
    StartOptions();

    SelectTaskFielder(INFIELD_PITCHER);
    QueueWatchTask(1.2f, 2, 3);
    QueueAlternateBaseTask(2, 2, 2);

    SelectTaskFielder(INFIELD_CATCHER);
    AssignSelectedFielderToBase(3);

    SelectTaskFielder(INFIELD_FIRSTBASE);
    AssignSelectedFielderToBase(0);

    SelectTaskFielder(INFIELD_SECONDBASE);
    QueueTask18(2);

    SelectTaskFielder(INFIELD_THIRDBASE);
    AssignSelectedFielderToBase(2);

    SelectTaskFielder(INFIELD_SHORTSTOP);
    AssignSelectedFielderToBase(1);

    SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_LEFT);
    QueueOutfieldBackup(2, 2);

    SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_CENTER);
    QueueTask29(3, 4);

    SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_RIGHT);
    QueueTask29(3, 4);

    Disable();
}

// Sends the second baseman home on a double to right with runners on.
void cLivePlayAI::CoverRightFieldDoubleWithRunners()
{
    Begin();
    AddOption(kSlotSecondBaseman);
    AddOption(kSlotRightFielder);
    AddOption(kSlotCenterFielder);
    AddOption(kSlotFirstBaseman);
    StartOptions();

    SelectTaskFielder(INFIELD_PITCHER);
    QueueWatchTask(1.2f, 2, 2);
    QueueAlternateBaseTask(3, 2, 2);

    SelectTaskFielder(INFIELD_CATCHER);
    AssignSelectedFielderToBase(3);

    SelectTaskFielder(INFIELD_FIRSTBASE);
    AssignSelectedFielderToBase(0);

    SelectTaskFielder(INFIELD_SECONDBASE);
    QueueTask18(3);

    SelectTaskFielder(INFIELD_THIRDBASE);
    AssignSelectedFielderToBase(2);

    SelectTaskFielder(INFIELD_SHORTSTOP);
    AssignSelectedFielderToBase(1);

    SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_LEFT);
    QueueOutfieldBackup(2, 2);

    SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_CENTER);
    QueueTask29(3, 4);

    SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_RIGHT);
    QueueTask29(3, 4);

    Disable();
}

// Uses the left fielder's backup position on a double down the right-field line with nobody on.
void cLivePlayAI::CoverRightFieldLineDoubleBasesEmpty()
{
    Begin();
    AddOption(kSlotSecondBaseman);
    AddOption(kSlotRightFielder);
    AddOption(kSlotCenterFielder);
    AddOption(kSlotFirstBaseman);
    StartOptions();

    SelectTaskFielder(INFIELD_PITCHER);
    QueueWatchTask(1.2f, 2, 3);
    QueueAlternateBaseTask(2, 2, 2);

    SelectTaskFielder(INFIELD_CATCHER);
    AssignSelectedFielderToBase(3);

    SelectTaskFielder(INFIELD_FIRSTBASE);
    AssignSelectedFielderToBase(0);

    SelectTaskFielder(INFIELD_SECONDBASE);
    QueueTask18(1);

    SelectTaskFielder(INFIELD_THIRDBASE);
    AssignSelectedFielderToBase(2);

    SelectTaskFielder(INFIELD_SHORTSTOP);
    AssignSelectedFielderToBase(1);

    SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_LEFT);
    QueueLeftFieldBackup(3, 3);

    SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_CENTER);
    QueueTask29(3, 4);

    SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_RIGHT);
    QueueTask29(3, 4);

    Disable();
}

// Sets the first baseman's coverage and sends the second baseman home on a double down the right-field line with runners on.
void cLivePlayAI::CoverRightFieldLineDoubleWithRunners()
{
    Begin();
    AddOption(kSlotSecondBaseman);
    AddOption(kSlotRightFielder);
    AddOption(kSlotCenterFielder);
    AddOption(kSlotFirstBaseman);
    StartOptions();

    SelectTaskFielder(INFIELD_PITCHER);
    QueueWatchTask(1.2f, 2, 2);
    QueueAlternateBaseTask(3, 2, 2);

    SelectTaskFielder(INFIELD_CATCHER);
    AssignSelectedFielderToBase(3);

    SelectTaskFielder(INFIELD_FIRSTBASE);
    AssignSelectedFielderToFirstBase(3);

    SelectTaskFielder(INFIELD_SECONDBASE);
    QueueTask18(3);

    SelectTaskFielder(INFIELD_THIRDBASE);
    AssignSelectedFielderToBase(2);

    SelectTaskFielder(INFIELD_SHORTSTOP);
    AssignSelectedFielderToBase(1);

    SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_LEFT);
    QueueOutfieldBackup(2, 2);

    SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_CENTER);
    QueueTask29(3, 4);

    SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_RIGHT);
    QueueTask29(3, 4);

    Disable();
}

// Uses foul-ball options on a double to right and keeps the outfield ready.
void cLivePlayAI::CoverRightFieldFoulDouble()
{
    Begin();
    EnableOptions(1);
    AddFoulOption(kSlotFirstBaseman);
    AddFoulOption(kSlotRightFielder);
    StartOptions();

    SelectTaskFielder(INFIELD_PITCHER);
    QueueWatchTask(-1.0f, 1, 2);

    SelectTaskFielder(INFIELD_CATCHER);
    AssignSelectedFielderToBase(3);

    SelectTaskFielder(INFIELD_FIRSTBASE);
    AssignSelectedFielderToBase(0);

    SelectTaskFielder(INFIELD_SECONDBASE);
    AssignSelectedFielderToBase(1);

    SelectTaskFielder(INFIELD_THIRDBASE);
    QueueWatchTask(-1.0f, 1, 2);

    SelectTaskFielder(INFIELD_SHORTSTOP);
    QueueAlternateBaseTask(1, 2, 3);

    SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_LEFT);
    QueueTask14(2, 2);
    QueueWatchTask(-1.0f, 1, 2);

    SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_CENTER);
    QueueTask14(2, 2);
    QueueWatchTask(-1.0f, 1, 2);

    SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_RIGHT);
    QueueTask14(2, 2);
    QueueWatchTask(-1.0f, 1, 2);

    Disable();
}

// Prepares base coverage and right-field backup on a fly double to left with nobody on.
void cLivePlayAI::CoverLeftFieldFlyDoubleBasesEmpty()
{
    Begin();
    AddOption(kSlotShortStop);
    AddOption(kSlotThirdBaseman);
    AddOption(kSlotLeftFielder);
    AddOption(kSlotCenterFielder);
    AddOption(kSlotPitcher);
    StartOptions();

    SelectTaskFielder(INFIELD_PITCHER);
    QueueWatchTask(-1.0f, 1, 2);

    SelectTaskFielder(INFIELD_CATCHER);
    AssignSelectedFielderToBase(3);

    SelectTaskFielder(INFIELD_FIRSTBASE);
    AssignSelectedFielderToBase(0);

    SelectTaskFielder(INFIELD_SECONDBASE);
    AssignSelectedFielderToBase(1);

    SelectTaskFielder(INFIELD_THIRDBASE);
    AssignSelectedFielderToBase(2);

    SelectTaskFielder(INFIELD_SHORTSTOP);
    QueueTask18(1);

    SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_LEFT);
    QueueTask29(3, 4);

    SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_CENTER);
    QueueTask29(3, 4);

    SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_RIGHT);
    QueueOutfieldBackup(1, 1);

    Disable();
}

// Gives the shortstop the third-base option on a fly double to left with a runner on first.
void cLivePlayAI::CoverLeftFieldFlyDoubleFirst()
{
    Begin();
    AddOption(kSlotShortStop);
    AddOption(kSlotThirdBaseman);
    AddOption(kSlotLeftFielder);
    AddOption(kSlotCenterFielder);
    AddOption(kSlotPitcher);
    StartOptions();

    SelectTaskFielder(INFIELD_PITCHER);
    QueueWatchTask(-1.0f, 1, 2);

    SelectTaskFielder(INFIELD_CATCHER);
    AssignSelectedFielderToBase(3);

    SelectTaskFielder(INFIELD_FIRSTBASE);
    AssignSelectedFielderToBase(0);

    SelectTaskFielder(INFIELD_SECONDBASE);
    AssignSelectedFielderToBase(1);

    SelectTaskFielder(INFIELD_THIRDBASE);
    AssignSelectedFielderToBase(2);

    SelectTaskFielder(INFIELD_SHORTSTOP);
    QueueTask18(2);

    SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_LEFT);
    QueueTask29(3, 4);

    SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_CENTER);
    QueueTask29(3, 4);

    SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_RIGHT);
    QueueOutfieldBackup(1, 1);

    Disable();
}

// Adds a first-base backup on a fly double to left with a runner on second.
void cLivePlayAI::CoverLeftFieldFlyDoubleSecond()
{
    Begin();
    AddOption(kSlotShortStop);
    AddOption(kSlotThirdBaseman);
    AddOption(kSlotLeftFielder);
    AddOption(kSlotCenterFielder);
    AddOption(kSlotPitcher);
    StartOptions();

    SelectTaskFielder(INFIELD_PITCHER);
    QueueWatchTask(1.2f, 2, 2);
    QueueAlternateBaseTask(2, 2, 3);

    SelectTaskFielder(INFIELD_CATCHER);
    AssignSelectedFielderToBase(3);

    SelectTaskFielder(INFIELD_FIRSTBASE);
    AssignSelectedFielderToFirstBase(3);

    SelectTaskFielder(INFIELD_SECONDBASE);
    AssignSelectedFielderToBase(1);

    SelectTaskFielder(INFIELD_THIRDBASE);
    AssignSelectedFielderToBase(2);

    SelectTaskFielder(INFIELD_SHORTSTOP);
    QueueTask18(1);

    SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_LEFT);
    QueueTask29(3, 4);

    SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_CENTER);
    QueueTask29(3, 4);

    SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_RIGHT);
    QueueOutfieldBackup(1, 1);

    Disable();
}

// Keeps home and first covered on a fly double to left with a runner on third.
void cLivePlayAI::CoverLeftFieldFlyDoubleThird()
{
    Begin();
    AddOption(kSlotShortStop);
    AddOption(kSlotThirdBaseman);
    AddOption(kSlotLeftFielder);
    AddOption(kSlotCenterFielder);
    AddOption(kSlotPitcher);
    StartOptions();

    SelectTaskFielder(INFIELD_PITCHER);
    QueueAlternateBaseTask(3, 2, 3);

    SelectTaskFielder(INFIELD_CATCHER);
    AssignSelectedFielderToBase(3);

    SelectTaskFielder(INFIELD_FIRSTBASE);
    AssignSelectedFielderToFirstBase(3);

    SelectTaskFielder(INFIELD_SECONDBASE);
    AssignSelectedFielderToBase(1);

    SelectTaskFielder(INFIELD_THIRDBASE);
    AssignSelectedFielderToBase(2);

    SelectTaskFielder(INFIELD_SHORTSTOP);
    QueueTask18(2);

    SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_LEFT);
    QueueTask29(3, 4);

    SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_CENTER);
    QueueTask29(3, 4);

    SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_RIGHT);
    QueueOutfieldBackup(1, 1);

    Disable();
}

// Adds the pitcher and first-base options on a fly double to left with runners on second and third.
void cLivePlayAI::CoverLeftFieldFlyDoubleSecondAndThird()
{
    Begin();
    AddOption(kSlotShortStop);
    AddOption(kSlotLeftFielder);
    AddOption(kSlotCenterFielder);
    AddOption(kSlotPitcher);
    AddOption(kSlotSecondBaseman);
    StartOptions();

    SelectTaskFielder(INFIELD_PITCHER);
    QueueWatchTask(1.2f, 2, 2);
    QueueAlternateBaseTask(3, 2, 3);

    SelectTaskFielder(INFIELD_CATCHER);
    AssignSelectedFielderToBase(3);

    SelectTaskFielder(INFIELD_FIRSTBASE);
    AssignSelectedFielderToFirstBase(3);

    SelectTaskFielder(INFIELD_SECONDBASE);
    AssignSelectedFielderToBase(1);

    SelectTaskFielder(INFIELD_THIRDBASE);
    AssignSelectedFielderToBase(2);

    SelectTaskFielder(INFIELD_SHORTSTOP);
    QueueTask18(2);

    SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_LEFT);
    QueueTask29(3, 4);

    SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_CENTER);
    QueueTask29(3, 4);

    SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_RIGHT);
    QueueOutfieldBackup(2, 2);

    Disable();
}

// Gives the second baseman the third-base option on a fly double to right with nobody on.
void cLivePlayAI::CoverRightFieldFlyDoubleBasesEmpty()
{
    Begin();
    AddOption(kSlotSecondBaseman);
    AddOption(kSlotRightFielder);
    AddOption(kSlotCenterFielder);
    AddOption(kSlotFirstBaseman);
    AddOption(kSlotPitcher);
    AddOption(kSlotShortStop);
    StartOptions();

    SelectTaskFielder(INFIELD_PITCHER);
    QueueWatchTask(-1.0f, 1, 2);

    SelectTaskFielder(INFIELD_CATCHER);
    AssignSelectedFielderToBase(3);

    SelectTaskFielder(INFIELD_FIRSTBASE);
    AssignSelectedFielderToBase(0);

    SelectTaskFielder(INFIELD_SECONDBASE);
    QueueTask18(2);

    SelectTaskFielder(INFIELD_THIRDBASE);
    AssignSelectedFielderToBase(2);

    SelectTaskFielder(INFIELD_SHORTSTOP);
    AssignSelectedFielderToBase(1);

    SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_LEFT);
    QueueOutfieldBackup(2, 2);

    SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_CENTER);
    QueueTask29(3, 4);

    SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_RIGHT);
    QueueTask29(3, 4);

    Disable();
}

// Queues the left-field backup on a fly double to right with a runner on first.
void cLivePlayAI::CoverRightFieldFlyDoubleFirst()
{
    Begin();
    AddOption(kSlotSecondBaseman);
    AddOption(kSlotRightFielder);
    AddOption(kSlotCenterFielder);
    AddOption(kSlotFirstBaseman);
    AddOption(kSlotPitcher);
    StartOptions();

    SelectTaskFielder(INFIELD_PITCHER);
    QueueWatchTask(-1.0f, 1, 2);

    SelectTaskFielder(INFIELD_CATCHER);
    AssignSelectedFielderToBase(3);

    SelectTaskFielder(INFIELD_FIRSTBASE);
    AssignSelectedFielderToBase(0);

    SelectTaskFielder(INFIELD_SECONDBASE);
    QueueTask18(2);

    SelectTaskFielder(INFIELD_THIRDBASE);
    AssignSelectedFielderToBase(2);

    SelectTaskFielder(INFIELD_SHORTSTOP);
    AssignSelectedFielderToBase(1);

    SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_LEFT);
    QueueOutfieldBackup(2, 2);

    SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_CENTER);
    QueueTask29(3, 4);

    SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_RIGHT);
    QueueTask29(3, 4);

    Disable();
}

// Adds pitcher support on a fly double to right with a runner on second.
void cLivePlayAI::CoverRightFieldFlyDoubleSecond()
{
    Begin();
    AddOption(kSlotSecondBaseman);
    AddOption(kSlotRightFielder);
    AddOption(kSlotCenterFielder);
    AddOption(kSlotFirstBaseman);
    AddOption(kSlotPitcher);
    StartOptions();

    SelectTaskFielder(INFIELD_PITCHER);
    QueueWatchTask(1.2f, 2, 3);
    QueueAlternateBaseTask(2, 2, 3);

    SelectTaskFielder(INFIELD_CATCHER);
    AssignSelectedFielderToBase(3);

    SelectTaskFielder(INFIELD_FIRSTBASE);
    AssignSelectedFielderToBase(0);

    SelectTaskFielder(INFIELD_SECONDBASE);
    QueueTask18(2);

    SelectTaskFielder(INFIELD_THIRDBASE);
    AssignSelectedFielderToBase(2);

    SelectTaskFielder(INFIELD_SHORTSTOP);
    AssignSelectedFielderToBase(1);

    SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_LEFT);
    QueueOutfieldBackup(2, 2);

    SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_CENTER);
    QueueTask29(3, 4);

    SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_RIGHT);
    QueueTask29(3, 4);

    Disable();
}

// Adds the first-base backup on a fly double to right with a runner on third.
void cLivePlayAI::CoverRightFieldFlyDoubleThird()
{
    Begin();
    AddOption(kSlotSecondBaseman);
    AddOption(kSlotRightFielder);
    AddOption(kSlotCenterFielder);
    AddOption(kSlotFirstBaseman);
    AddOption(kSlotPitcher);
    StartOptions();

    SelectTaskFielder(INFIELD_PITCHER);
    QueueWatchTask(-1.0f, 1, 2);

    SelectTaskFielder(INFIELD_CATCHER);
    AssignSelectedFielderToBase(3);

    SelectTaskFielder(INFIELD_FIRSTBASE);
    AssignSelectedFielderToFirstBase(3);

    SelectTaskFielder(INFIELD_SECONDBASE);
    QueueTask18(2);

    SelectTaskFielder(INFIELD_THIRDBASE);
    AssignSelectedFielderToBase(2);

    SelectTaskFielder(INFIELD_SHORTSTOP);
    AssignSelectedFielderToBase(1);

    SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_LEFT);
    QueueOutfieldBackup(2, 2);

    SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_CENTER);
    QueueTask29(3, 4);

    SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_RIGHT);
    QueueTask29(3, 4);

    Disable();
}

// Sets the second baseman's home option on a fly double to right with runners at the corners.
void cLivePlayAI::CoverRightFieldFlyDoubleFirstAndThird()
{
    Begin();
    AddOption(kSlotSecondBaseman);
    AddOption(kSlotRightFielder);
    AddOption(kSlotCenterFielder);
    AddOption(kSlotFirstBaseman);
    AddOption(kSlotPitcher);
    StartOptions();

    SelectTaskFielder(INFIELD_PITCHER);
    QueueWatchTask(1.2f, 2, 3);
    QueueAlternateBaseTask(3, 2, 3);

    SelectTaskFielder(INFIELD_CATCHER);
    AssignSelectedFielderToBase(3);

    SelectTaskFielder(INFIELD_FIRSTBASE);
    AssignSelectedFielderToFirstBase(3);

    SelectTaskFielder(INFIELD_SECONDBASE);
    QueueTask18(3);

    SelectTaskFielder(INFIELD_THIRDBASE);
    AssignSelectedFielderToBase(2);

    SelectTaskFielder(INFIELD_SHORTSTOP);
    AssignSelectedFielderToBase(1);

    SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_LEFT);
    QueueOutfieldBackup(2, 2);

    SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_CENTER);
    QueueTask29(3, 4);

    SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_RIGHT);
    QueueTask29(3, 4);

    Disable();
}

// Keeps home covered and adds the pitcher option on a fly double to right with runners on second and third.
void cLivePlayAI::CoverRightFieldFlyDoubleSecondAndThird()
{
    Begin();
    AddOption(kSlotSecondBaseman);
    AddOption(kSlotRightFielder);
    AddOption(kSlotCenterFielder);
    AddOption(kSlotFirstBaseman);
    AddOption(kSlotPitcher);
    StartOptions();

    SelectTaskFielder(INFIELD_PITCHER);
    QueueWatchTask(1.2f, 2, 2);
    QueueAlternateBaseTask(3, 2, 3);

    SelectTaskFielder(INFIELD_CATCHER);
    AssignSelectedFielderToBase(3);

    SelectTaskFielder(INFIELD_FIRSTBASE);
    AssignSelectedFielderToFirstBase(3);

    SelectTaskFielder(INFIELD_SECONDBASE);
    QueueTask18(3);

    SelectTaskFielder(INFIELD_THIRDBASE);
    AssignSelectedFielderToBase(2);

    SelectTaskFielder(INFIELD_SHORTSTOP);
    AssignSelectedFielderToBase(1);

    SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_LEFT);
    QueueOutfieldBackup(2, 2);

    SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_CENTER);
    QueueTask29(3, 4);

    SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_RIGHT);
    QueueTask29(3, 4);

    Disable();
}

// Sets the left-field pop-fly options and covers all four bases.
void cLivePlayAI::CoverLeftFieldPopFlyBasesEmpty()
{
    Begin();
    AddOption(kSlotThirdBaseman);
    AddOption(kSlotShortStop);
    AddOption(kSlotLeftFielder);
    AddOption(kSlotCenterFielder);
    AddOption(kSlotPitcher);
    StartOptions();

    SelectTaskFielder(INFIELD_PITCHER);
    QueueWatchTask(-1.0f, 1, 2);

    SelectTaskFielder(INFIELD_CATCHER);
    AssignSelectedFielderToBase(3);

    SelectTaskFielder(INFIELD_FIRSTBASE);
    AssignSelectedFielderToBase(0);

    SelectTaskFielder(INFIELD_SECONDBASE);
    AssignSelectedFielderToBase(1);

    SelectTaskFielder(INFIELD_THIRDBASE);
    AssignSelectedFielderToBase(2);

    SelectTaskFielder(INFIELD_SHORTSTOP);
    QueueWatchTask(-1.0f, 1, 2);

    SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_LEFT);
    QueueTask29(3, 4);

    SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_CENTER);
    QueueTask29(3, 4);

    SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_RIGHT);
    QueueOutfieldBackup(1, 1);

    Disable();
}

// Keeps the catcher at home on a pop fly to left with a runner on third.
void cLivePlayAI::CoverLeftFieldPopFlyThird()
{
    Begin();
    AddOption(kSlotThirdBaseman);
    AddOption(kSlotShortStop);
    AddOption(kSlotLeftFielder);
    AddOption(kSlotCenterFielder);
    AddOption(kSlotPitcher);
    StartOptions();

    SelectTaskFielder(INFIELD_PITCHER);
    QueueWatchTask(1.2f, 2, 2);
    QueueAlternateBaseTask(2, 2, 3);

    SelectTaskFielder(INFIELD_CATCHER);
    AssignSelectedFielderToBase(3);

    SelectTaskFielder(INFIELD_FIRSTBASE);
    AssignSelectedFielderToBase(0);

    SelectTaskFielder(INFIELD_SECONDBASE);
    AssignSelectedFielderToBase(1);

    SelectTaskFielder(INFIELD_THIRDBASE);
    AssignSelectedFielderToBase(2);

    SelectTaskFielder(INFIELD_SHORTSTOP);
    QueueTask29(3, 4);

    SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_LEFT);
    QueueTask29(3, 4);

    SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_CENTER);
    QueueTask29(3, 4);

    SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_RIGHT);
    QueueOutfieldBackup(1, 1);

    Disable();
}

// Assigns the shortstop and outfield on a pop fly to left.
void cLivePlayAI::CoverLeftFieldPopFly()
{
    Begin();
    AddOption(kSlotThirdBaseman);
    AddOption(kSlotShortStop);
    AddOption(kSlotLeftFielder);
    AddOption(kSlotCenterFielder);
    AddOption(kSlotPitcher);
    StartOptions();

    SelectTaskFielder(INFIELD_PITCHER);
    QueueWatchTask(1.2f, 2, 2);
    QueueAlternateBaseTask(2, 2, 3);

    SelectTaskFielder(INFIELD_CATCHER);
    AssignSelectedFielderToBase(3);

    SelectTaskFielder(INFIELD_FIRSTBASE);
    AssignSelectedFielderToBase(0);

    SelectTaskFielder(INFIELD_SECONDBASE);
    AssignSelectedFielderToBase(1);

    SelectTaskFielder(INFIELD_THIRDBASE);
    AssignSelectedFielderToBase(2);

    SelectTaskFielder(INFIELD_SHORTSTOP);
    QueueTask29(3, 4);

    SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_LEFT);
    QueueTask29(3, 4);

    SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_CENTER);
    QueueTask29(3, 4);

    SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_RIGHT);
    QueueOutfieldBackup(1, 1);

    Disable();
}

// Applies a distance limit to the shortstop's assignment on a pop fly to center.
void cLivePlayAI::CoverCenterFieldPopFly()
{
    Begin();
    AddOption(kSlotSecondBaseman);
    AddOption(kSlotShortStop);
    AddOption(kSlotCenterFielder);
    AddOption(kSlotLeftFielder);
    AddOption(kSlotRightFielder);
    AddOption(kSlotPitcher);
    StartOptions();

    SelectTaskFielder(INFIELD_PITCHER);
    QueueWatchTask(-1.0f, 1, 2);

    SelectTaskFielder(INFIELD_CATCHER);
    AssignSelectedFielderToBase(3);

    SelectTaskFielder(INFIELD_FIRSTBASE);
    AssignSelectedFielderToBase(0);

    SelectTaskFielder(INFIELD_SECONDBASE);
    AssignSelectedFielderToBase(1);

    SelectTaskFielder(INFIELD_THIRDBASE);
    AssignSelectedFielderToBase(2);

    SelectTaskFielder(INFIELD_SHORTSTOP);
    QueueTask29IfNear(480.0f, 3, 4);

    SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_LEFT);
    QueueTask29(3, 4);

    SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_CENTER);
    QueueTask29(3, 4);

    SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_RIGHT);
    QueueTask29(3, 4);

    Disable();
}

// Keeps home covered during the alternate pop-fly assignment to center.
void cLivePlayAI::CoverCenterFieldPopFlyAlternate()
{
    Begin();
    AddOption(kSlotSecondBaseman);
    AddOption(kSlotShortStop);
    AddOption(kSlotCenterFielder);
    AddOption(kSlotLeftFielder);
    AddOption(kSlotRightFielder);
    AddOption(kSlotPitcher);
    StartOptions();

    SelectTaskFielder(INFIELD_PITCHER);
    QueueWatchTask(-1.0f, 1, 2);

    SelectTaskFielder(INFIELD_CATCHER);
    AssignSelectedFielderToBase(3);

    SelectTaskFielder(INFIELD_FIRSTBASE);
    AssignSelectedFielderToBase(0);

    SelectTaskFielder(INFIELD_SECONDBASE);
    AssignSelectedFielderToBase(1);

    SelectTaskFielder(INFIELD_THIRDBASE);
    AssignSelectedFielderToBase(2);

    SelectTaskFielder(INFIELD_SHORTSTOP);
    QueueTask29IfNear(480.0f, 3, 4);

    SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_LEFT);
    QueueTask29(3, 4);

    SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_CENTER);
    QueueTask29(3, 4);

    SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_RIGHT);
    QueueTask29(3, 4);

    Disable();
}

// Sets the right-field pop-fly options and backs up the infield.
void cLivePlayAI::CoverRightFieldPopFlyBasesEmpty()
{
    Begin();
    AddOption(kSlotFirstBaseman);
    AddOption(kSlotSecondBaseman);
    AddOption(kSlotRightFielder);
    AddOption(kSlotCenterFielder);
    AddOption(kSlotPitcher);
    StartOptions();

    SelectTaskFielder(INFIELD_PITCHER);
    QueueWatchTask(-1.0f, 1, 2);

    SelectTaskFielder(INFIELD_CATCHER);
    AssignSelectedFielderToBase(3);

    SelectTaskFielder(INFIELD_FIRSTBASE);
    AssignSelectedFielderToBase(0);

    SelectTaskFielder(INFIELD_SECONDBASE);
    QueueAlternateBaseTask(1, 2, 3);

    SelectTaskFielder(INFIELD_THIRDBASE);
    AssignSelectedFielderToBase(2);

    SelectTaskFielder(INFIELD_SHORTSTOP);
    AssignSelectedFielderToBase(1);

    SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_LEFT);
    QueueOutfieldBackup(2, 2);

    SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_CENTER);
    QueueTask29(3, 4);

    SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_RIGHT);
    QueueTask29(3, 4);

    Disable();
}

// Queues a shortstop fallback and left-field backup on a pop fly to right.
void cLivePlayAI::CoverRightFieldPopFly()
{
    Begin();
    AddOption(kSlotFirstBaseman);
    AddOption(kSlotSecondBaseman);
    AddOption(kSlotRightFielder);
    AddOption(kSlotCenterFielder);
    AddOption(kSlotPitcher);
    StartOptions();

    SelectTaskFielder(INFIELD_PITCHER);
    QueueWatchTask(1.2f, 2, 3);
    QueueTask41();

    SelectTaskFielder(INFIELD_CATCHER);
    AssignSelectedFielderToBase(3);

    SelectTaskFielder(INFIELD_FIRSTBASE);
    AssignSelectedFielderToBase(0);

    SelectTaskFielder(INFIELD_SECONDBASE);
    AssignSelectedFielderToBase(1);

    SelectTaskFielder(INFIELD_THIRDBASE);
    AssignSelectedFielderToBase(2);

    SelectTaskFielder(INFIELD_SHORTSTOP);
    QueueAlternateBaseTask(1, 2, 3);

    SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_LEFT);
    QueueOutfieldBackup(2, 2);

    SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_CENTER);
    QueueTask29(3, 4);

    SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_RIGHT);
    QueueTask29(3, 4);

    Disable();
}

// Sets the second baseman's home option on a pop fly to right with a runner on third.
void cLivePlayAI::CoverRightFieldPopFlyThird()
{
    Begin();
    AddOption(kSlotFirstBaseman);
    AddOption(kSlotSecondBaseman);
    AddOption(kSlotRightFielder);
    AddOption(kSlotCenterFielder);
    AddOption(kSlotPitcher);
    StartOptions();

    SelectTaskFielder(INFIELD_PITCHER);
    QueueWatchTask(1.2f, 2, 2);
    QueueAlternateBaseTask(3, 2, 3);

    SelectTaskFielder(INFIELD_CATCHER);
    AssignSelectedFielderToBase(3);

    SelectTaskFielder(INFIELD_FIRSTBASE);
    AssignSelectedFielderToBase(0);

    SelectTaskFielder(INFIELD_SECONDBASE);
    QueueTask18(3);

    SelectTaskFielder(INFIELD_THIRDBASE);
    AssignSelectedFielderToBase(2);

    SelectTaskFielder(INFIELD_SHORTSTOP);
    AssignSelectedFielderToBase(1);

    SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_LEFT);
    QueueOutfieldBackup(2, 2);

    SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_CENTER);
    QueueTask29(3, 4);

    SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_RIGHT);
    QueueTask29(3, 4);

    Disable();
}

// Keeps home covered and sets outfield assignments when the ball goes over the left-field wall.
void cLivePlayAI::CoverOverWallLeft()
{
    Begin();
    AddOption(kSlotShortStop);
    AddOption(kSlotThirdBaseman);
    AddOption(kSlotLeftFielder);
    AddOption(kSlotCenterFielder);
    AddOption(kSlotSecondBaseman);
    StartOptions();

    SelectTaskFielder(INFIELD_PITCHER);
    QueueWatchTask(-1.0f, 1, 2);

    SelectTaskFielder(INFIELD_CATCHER);
    AssignSelectedFielderToBase(3);

    SelectTaskFielder(INFIELD_FIRSTBASE);
    QueueWatchTask(-1.0f, 1, 2);

    SelectTaskFielder(INFIELD_SECONDBASE);
    QueueWatchTask(-1.0f, 1, 2);

    SelectTaskFielder(INFIELD_THIRDBASE);
    QueueWatchTask(-1.0f, 1, 2);

    SelectTaskFielder(INFIELD_SHORTSTOP);
    QueueTask18(1);

    SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_LEFT);
    QueueTask29(3, 4);

    SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_CENTER);
    QueueTask29(3, 4);

    SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_RIGHT);
    QueueTask14(2, 2);
    QueueWatchTask(-1.0f, 1, 2);

    Disable();
}

// Keeps home covered and sets outfield assignments when the ball goes over the right-field wall.
void cLivePlayAI::CoverOverWallRight()
{
    Begin();
    AddOption(kSlotSecondBaseman);
    AddOption(kSlotRightFielder);
    AddOption(kSlotCenterFielder);
    AddOption(kSlotFirstBaseman);
    AddOption(kSlotShortStop);
    StartOptions();

    SelectTaskFielder(INFIELD_PITCHER);
    QueueWatchTask(-1.0f, 1, 2);

    SelectTaskFielder(INFIELD_CATCHER);
    AssignSelectedFielderToBase(3);

    SelectTaskFielder(INFIELD_FIRSTBASE);
    QueueWatchTask(-1.0f, 1, 2);

    SelectTaskFielder(INFIELD_SECONDBASE);
    QueueWatchTask(-1.0f, 1, 2);

    SelectTaskFielder(INFIELD_THIRDBASE);
    QueueWatchTask(-1.0f, 1, 2);

    SelectTaskFielder(INFIELD_SHORTSTOP);
    AssignSelectedFielderToBase(1);

    SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_LEFT);
    QueueTask14(2, 2);
    QueueWatchTask(-1.0f, 1, 2);

    SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_CENTER);
    QueueTask29(3, 4);

    SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_RIGHT);
    QueueTask29(3, 4);

    Disable();
}

// Prepares bunt coverage with a runner on first.
void cLivePlayAI::SacrificeBuntFirstCoverage()
{
    Begin();
    EnableOptions(8);
    AddOption(kSlotPitcher);
    AddOption(kSlotCatcher);
    AddOption(kSlotFirstBaseman);
    AddOption(kSlotThirdBaseman);
    StartOptions();

    SelectTaskFielder(INFIELD_PITCHER);
    QueueWatchTask(-1.0f, 1, 2);

    SelectTaskFielder(INFIELD_CATCHER);
    AssignSelectedFielderToBase(3);

    SelectTaskFielder(INFIELD_FIRSTBASE);
    AssignSelectedFielderToBase(0);

    SelectTaskFielder(INFIELD_SECONDBASE);
    AssignSelectedFielderToBase(1);

    SelectTaskFielder(INFIELD_THIRDBASE);
    AssignSelectedFielderToBase(2);

    SelectTaskFielder(INFIELD_SHORTSTOP);
    QueueAlternateBaseTask(1, 2, 3);

    SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_LEFT);
    QueueOutfieldBackup(2, 2);

    SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_CENTER);
    QueueAlternateBaseTask(1, 2, 3);

    SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_RIGHT);
    QueueRightFieldBackup(3, 3);

    Disable();
}

// Prepares a play at first when the sacrifice bunt comes with a runner on second.
void cLivePlayAI::SacrificeBuntSecondPlayFirstCoverage()
{
    Begin();
    EnableOptions(8);
    AddOption(kSlotPitcher);
    AddOption(kSlotThirdBaseman);
    AddOption(kSlotCatcher);
    StartOptions();

    SelectTaskFielder(INFIELD_PITCHER);
    QueueAlternateBaseTask(3, 2, 2);

    SelectTaskFielder(INFIELD_CATCHER);
    AssignSelectedFielderToBase(3);

    SelectTaskFielder(INFIELD_FIRSTBASE);
    AssignSelectedFielderToBase(0);

    SelectTaskFielder(INFIELD_SECONDBASE);
    AssignSelectedFielderToBase(1);

    SelectTaskFielder(INFIELD_THIRDBASE);
    AssignSelectedFielderToBase(2);

    SelectTaskFielder(INFIELD_SHORTSTOP);
    QueueWatchTask(-1.0f, 1, 2);

    SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_LEFT);
    QueueOutfieldBackup(2, 2);

    SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_CENTER);
    QueueOutfieldBackup(2, 2);

    SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_RIGHT);
    QueueRightFieldBackup(3, 3);

    Disable();
}

// Prepares a play at third when the sacrifice bunt comes with a runner on second.
void cLivePlayAI::SacrificeBuntSecondPlayThirdCoverage()
{
    Begin();
    EnableOptions(8);
    AddOption(kSlotPitcher);
    AddOption(kSlotCatcher);
    AddCatchOption(kSlotFirstBaseman);
    StartOptions();

    SelectTaskFielder(INFIELD_PITCHER);
    QueueAlternateBaseTask(3, 2, 2);

    SelectTaskFielder(INFIELD_CATCHER);
    AssignSelectedFielderToBase(3);

    SelectTaskFielder(INFIELD_FIRSTBASE);
    AssignSelectedFielderToBase(0);

    SelectTaskFielder(INFIELD_SECONDBASE);
    QueueAlternateBaseTask(0, 2, 3);

    SelectTaskFielder(INFIELD_THIRDBASE);
    AssignSelectedFielderToBase(2);

    SelectTaskFielder(INFIELD_SHORTSTOP);
    AssignSelectedFielderToBase(1);

    SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_LEFT);
    QueueLeftFieldBackup(3, 3);

    SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_CENTER);
    QueueOutfieldBackup(2, 2);

    SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_RIGHT);
    QueueRightFieldBackup(3, 3);

    Disable();
}

// Prepares the bunt responses with a runner on third.
void cLivePlayAI::SacrificeBuntThirdCoverage()
{
    Begin();
    EnableOptions(8);
    AddOption(kSlotPitcher);
    AddOption(kSlotThirdBaseman);
    AddBuntOption(kSlotCatcher);
    AddCatchOption(kSlotFirstBaseman);
    StartOptions();

    SelectTaskFielder(INFIELD_PITCHER);
    QueueWatchTask(-1.0f, 1, 2);

    SelectTaskFielder(INFIELD_CATCHER);
    AssignSelectedFielderToBase(3);

    SelectTaskFielder(INFIELD_FIRSTBASE);
    AssignSelectedFielderToBase(0);

    SelectTaskFielder(INFIELD_SECONDBASE);
    AssignSelectedFielderToBase(1);

    SelectTaskFielder(INFIELD_THIRDBASE);
    AssignSelectedFielderToBase(2);

    SelectTaskFielder(INFIELD_SHORTSTOP);
    QueueWatchTask(-1.0f, 1, 2);

    SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_LEFT);
    QueueOutfieldBackup(2, 2);

    SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_CENTER);
    QueueOutfieldBackup(2, 2);

    SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_RIGHT);
    QueueOutfieldBackup(1, 1);

    Disable();
}

// Has the pitcher get out of the way of a throw to second and the catcher cover home after it.
void cLivePlayAI::CoverSecondStealFromCatcher()
{
    Begin();
    EnableOptions(4);

    SelectTaskFielder(INFIELD_PITCHER);
    ClearThrowLine(1);
    QueueWatchTask(-1.0f, 1, 2);

    SelectTaskFielder(INFIELD_FIRSTBASE);
    AssignSelectedFielderToBase(0);

    SelectTaskFielder(INFIELD_SECONDBASE);
    AssignSelectedFielderWithCoverageFallback(1);

    SelectTaskFielder(INFIELD_THIRDBASE);
    AssignSelectedFielderToBase(2);

    SelectTaskFielder(INFIELD_SHORTSTOP);
    AssignSelectedFielderWithCoverageFallback(1);

    SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_LEFT);
    QueueTask14(2, 2);
    QueueWatchTask(-1.0f, 1, 2);

    SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_CENTER);
    QueueOutfieldBackup(1, 1);

    SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_RIGHT);
    QueueTask14(2, 2);
    QueueWatchTask(-1.0f, 1, 2);

    SelectTaskFielder(INFIELD_CATCHER);
    ThrowOnSteal(BASE_SECOND);
    AssignSelectedFielderToBase(3);

    Disable();
}

// Routes the shortstop to third-base backup and has the catcher cover home.
void cLivePlayAI::CoverThirdStealFromCatcher()
{
    Begin();
    EnableOptions(4);

    SelectTaskFielder(INFIELD_PITCHER);
    QueueWatchTask(-1.0f, 1, 2);

    SelectTaskFielder(INFIELD_FIRSTBASE);
    AssignSelectedFielderToBase(0);

    SelectTaskFielder(INFIELD_SECONDBASE);
    AssignSelectedFielderToBase(1);

    SelectTaskFielder(INFIELD_THIRDBASE);
    AssignSelectedFielderToBase(2);

    SelectTaskFielder(INFIELD_SHORTSTOP);
    QueueAlternateBaseTask(2, 2, 3);

    SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_LEFT);
    QueueLeftFieldBackup(3, 3);

    SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_CENTER);
    QueueTask14(2, 2);
    QueueWatchTask(-1.0f, 1, 2);

    SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_RIGHT);
    QueueTask14(2, 2);
    QueueWatchTask(-1.0f, 1, 2);

    SelectTaskFielder(INFIELD_CATCHER);
    ThrowOnSteal(BASE_THIRD);
    AssignSelectedFielderToBase(3);

    Disable();
}

// Assigns the catcher to home and covers the bases during the steal.
void cLivePlayAI::CoverHomeStealFromCatcher()
{
    Begin();
    EnableOptions(4);

    SelectTaskFielder(INFIELD_PITCHER);
    QueueWatchTask(-1.0f, 1, 2);

    SelectTaskFielder(INFIELD_CATCHER);
    AssignSelectedFielderToBase(3);

    SelectTaskFielder(INFIELD_FIRSTBASE);
    AssignSelectedFielderToBase(0);

    SelectTaskFielder(INFIELD_SECONDBASE);
    AssignSelectedFielderToBase(1);

    SelectTaskFielder(INFIELD_THIRDBASE);
    AssignSelectedFielderToBase(2);

    SelectTaskFielder(INFIELD_SHORTSTOP);
    QueueAlternateBaseTask(2, 2, 3);

    SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_LEFT);
    QueueLeftFieldBackup(3, 3);

    SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_CENTER);
    QueueTask14(2, 2);
    QueueWatchTask(-1.0f, 1, 2);

    SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_RIGHT);
    QueueTask14(2, 2);
    QueueWatchTask(-1.0f, 1, 2);

    Disable();
}

// Covers the bases and puts the pitcher into the second-base running-play setup.
void cLivePlayAI::CoverSecondStealFromPitcher()
{
    Begin();
    EnableOptions(4);

    SelectTaskFielder(INFIELD_CATCHER);
    AssignSelectedFielderToBase(3);

    SelectTaskFielder(INFIELD_FIRSTBASE);
    AssignSelectedFielderToBase(0);

    SelectTaskFielder(INFIELD_SECONDBASE);
    AssignSelectedFielderWithCoverageFallback(1);

    SelectTaskFielder(INFIELD_THIRDBASE);
    AssignSelectedFielderToBase(2);

    SelectTaskFielder(INFIELD_SHORTSTOP);
    AssignSelectedFielderWithCoverageFallback(1);

    SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_LEFT);
    QueueTask14(2, 2);
    QueueWatchTask(-1.0f, 1, 2);

    SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_CENTER);
    QueueOutfieldBackup(1, 1);

    SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_RIGHT);
    QueueTask14(2, 2);
    QueueWatchTask(-1.0f, 1, 2);

    SelectTaskFielder(INFIELD_PITCHER);
    QueuePickoffThrow(1);
    QueueWatchTask(-1.0f, 1, 2);

    Disable();
}

// Covers the bases and places the pitcher for the throw to third.
void cLivePlayAI::CoverThirdStealFromPitcher()
{
    Begin();
    EnableOptions(4);

    SelectTaskFielder(INFIELD_CATCHER);
    AssignSelectedFielderToBase(3);

    SelectTaskFielder(INFIELD_FIRSTBASE);
    AssignSelectedFielderToBase(0);

    SelectTaskFielder(INFIELD_SECONDBASE);
    AssignSelectedFielderToBase(1);

    SelectTaskFielder(INFIELD_THIRDBASE);
    AssignSelectedFielderToBase(2);

    SelectTaskFielder(INFIELD_SHORTSTOP);
    QueueAlternateBaseTask(2, 2, 3);

    SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_LEFT);
    QueueOutfieldBackup(1, 1);

    SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_CENTER);
    QueueTask14(2, 2);
    QueueWatchTask(-1.0f, 1, 2);

    SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_RIGHT);
    QueueTask14(2, 2);
    QueueWatchTask(-1.0f, 1, 2);

    SelectTaskFielder(INFIELD_PITCHER);
    QueuePickoffThrow(2);
    QueueWatchTask(-1.0f, 1, 2);

    Disable();
}

// Keeps the catcher at home and readies the pitcher and outfield for the steal.
void cLivePlayAI::CoverHomeStealFromPitcher()
{
    Begin();
    EnableOptions(4);

    SelectTaskFielder(INFIELD_CATCHER);
    AssignSelectedFielderToBase(3);

    SelectTaskFielder(INFIELD_FIRSTBASE);
    AssignSelectedFielderToBase(0);

    SelectTaskFielder(INFIELD_SECONDBASE);
    AssignSelectedFielderWithCoverageFallback(1);

    SelectTaskFielder(INFIELD_THIRDBASE);
    AssignSelectedFielderToBase(2);

    SelectTaskFielder(INFIELD_SHORTSTOP);
    AssignSelectedFielderWithCoverageFallback(1);

    SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_LEFT);
    QueueTask14(2, 2);
    QueueWatchTask(-1.0f, 1, 2);

    SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_CENTER);
    QueueTask14(2, 2);
    QueueWatchTask(-1.0f, 1, 2);

    SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_RIGHT);
    QueueTask14(2, 2);
    QueueWatchTask(-1.0f, 1, 2);

    SelectTaskFielder(INFIELD_PITCHER);
    QueuePickoffThrow(3);
    QueueWatchTask(-1.0f, 1, 2);

    Disable();
}

// Queues the catcher's timed task and sets the coverage for a pickoff at first.
void cLivePlayAI::CoverFirstBasePickoff()
{
    Begin();
    EnableOptions(16);

    SelectTaskFielder(INFIELD_CATCHER);
    QueueFacingTask(1.0f, 1, 0, 2, 3);
    AssignSelectedFielderToCoverBase(3);

    SelectTaskFielder(INFIELD_FIRSTBASE);
    AssignSelectedFielderToBase(0);

    SelectTaskFielder(INFIELD_SECONDBASE);
    AssignSelectedFielderWithSecondaryCoverageFallback(1);

    SelectTaskFielder(INFIELD_THIRDBASE);
    AssignSelectedFielderToCoverBase(2);

    SelectTaskFielder(INFIELD_SHORTSTOP);
    AssignSelectedFielderWithSecondaryCoverageFallback(1);

    SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_LEFT);
    QueueWatchTask(-1.0f, 1, 2);

    SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_CENTER);
    QueueWatchTask(-1.0f, 1, 2);

    SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_RIGHT);
    QueueOutfieldBackup(1, 1);

    SelectTaskFielder(INFIELD_PITCHER);
    QueuePickoffThrow(0);
    QueueWatchTask(-1.0f, 1, 2);

    Disable();
}

// Queues the catcher's timed task and prepares a pickoff at second.
void cLivePlayAI::CoverSecondBasePickoff()
{
    Begin();
    EnableOptions(16);

    SelectTaskFielder(INFIELD_CATCHER);
    QueueFacingTask(1.0f, 1, 0, 2, 3);
    AssignSelectedFielderToCoverBase(3);

    SelectTaskFielder(INFIELD_FIRSTBASE);
    AssignSelectedFielderToCoverBase(0);

    SelectTaskFielder(INFIELD_SECONDBASE);
    AssignSelectedFielderWithCoverageFallback(1);

    SelectTaskFielder(INFIELD_THIRDBASE);
    AssignSelectedFielderToBase(2);

    SelectTaskFielder(INFIELD_SHORTSTOP);
    AssignSelectedFielderWithCoverageFallback(1);

    SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_LEFT);
    QueueWatchTask(-1.0f, 1, 2);

    SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_CENTER);
    QueueOutfieldBackup(1, 1);

    SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_RIGHT);
    QueueWatchTask(-1.0f, 1, 2);

    SelectTaskFielder(INFIELD_PITCHER);
    QueuePickoffThrow(1);
    QueueWatchTask(-1.0f, 1, 2);

    Disable();
}

// Queues the catcher's timed task and prepares a pickoff at third.
void cLivePlayAI::CoverThirdBasePickoff()
{
    Begin();
    EnableOptions(16);

    SelectTaskFielder(INFIELD_CATCHER);
    QueueFacingTask(1.0f, 1, 0, 2, 3);
    AssignSelectedFielderToCoverBase(3);

    SelectTaskFielder(INFIELD_FIRSTBASE);
    AssignSelectedFielderToCoverBase(0);

    SelectTaskFielder(INFIELD_SECONDBASE);
    AssignSelectedFielderWithSecondaryCoverageFallback(1);

    SelectTaskFielder(INFIELD_THIRDBASE);
    AssignSelectedFielderToBase(2);

    SelectTaskFielder(INFIELD_SHORTSTOP);
    AssignSelectedFielderWithSecondaryCoverageFallback(1);

    SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_LEFT);
    QueueOutfieldBackup(1, 1);

    SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_CENTER);
    QueueWatchTask(-1.0f, 1, 2);

    SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_RIGHT);
    QueueWatchTask(-1.0f, 1, 2);

    SelectTaskFielder(INFIELD_PITCHER);
    QueuePickoffThrow(2);
    QueueWatchTask(-1.0f, 1, 2);

    Disable();
}

// Has the catcher cover home and holds the outfield behind the other bases.
void cLivePlayAI::WildPitchCoverage()
{
    Begin();
    AddOption(kSlotCatcher);
    StartOptions();

    SelectTaskFielder(INFIELD_PITCHER);
    QueueAlternateBaseTask(3, 3, 3);

    SelectTaskFielder(INFIELD_CATCHER);
    AssignSelectedFielderToBase(3);

    SelectTaskFielder(INFIELD_FIRSTBASE);
    AssignSelectedFielderToBase(0);

    SelectTaskFielder(INFIELD_SECONDBASE);
    AssignSelectedFielderToBase(1);

    SelectTaskFielder(INFIELD_THIRDBASE);
    AssignSelectedFielderToBase(2);

    SelectTaskFielder(INFIELD_SHORTSTOP);
    QueueAlternateBaseTask(1, 2, 3);

    SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_LEFT);
    QueueOutfieldBackup(1, 1);

    SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_CENTER);
    QueueOutfieldBackup(1, 1);

    SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_RIGHT);
    QueueOutfieldBackup(1, 1);

    Disable();
}

// Keeps the catcher at home and gives second base a coverage fallback.
void cLivePlayAI::DroppedStrikeAtCatcherCoverage()
{
    Begin();

    SelectTaskFielder(INFIELD_PITCHER);
    QueueWatchTask(-1.0f, 1, 2);

    SelectTaskFielder(INFIELD_CATCHER);
    AssignSelectedFielderToBase(3);

    SelectTaskFielder(INFIELD_FIRSTBASE);
    AssignSelectedFielderToBase(0);

    SelectTaskFielder(INFIELD_SECONDBASE);
    AssignSelectedFielderWithCoverageFallback(1);

    SelectTaskFielder(INFIELD_THIRDBASE);
    AssignSelectedFielderToBase(2);

    SelectTaskFielder(INFIELD_SHORTSTOP);
    AssignSelectedFielderWithCoverageFallback(1);

    SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_LEFT);
    QueueLeftFieldBackup(3, 3);

    SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_CENTER);
    QueueOutfieldBackup(2, 2);

    SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_RIGHT);
    QueueRightFieldBackup(3, 3);

    Disable();
}

// Builds the loose-ball options before assigning the dropped-strike coverage.
void cLivePlayAI::LooseDroppedStrikeCoverage()
{
    Begin();
    AddOption(kSlotCatcher);
    StartOptions();

    SelectTaskFielder(INFIELD_PITCHER);
    QueueWatchTask(-1.0f, 1, 2);

    SelectTaskFielder(INFIELD_CATCHER);
    AssignSelectedFielderToBase(3);

    SelectTaskFielder(INFIELD_FIRSTBASE);
    AssignSelectedFielderToBase(0);

    SelectTaskFielder(INFIELD_SECONDBASE);
    AssignSelectedFielderWithCoverageFallback(1);

    SelectTaskFielder(INFIELD_THIRDBASE);
    AssignSelectedFielderToBase(2);

    SelectTaskFielder(INFIELD_SHORTSTOP);
    AssignSelectedFielderWithCoverageFallback(1);

    SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_LEFT);
    QueueLeftFieldBackup(3, 3);

    SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_CENTER);
    QueueOutfieldBackup(2, 2);

    SelectTaskFielder(NUM_INFIELDERS + OUTFIELD_RIGHT);
    QueueRightFieldBackup(3, 3);

    Disable();
}

// Prepares the fielding drill with the assignment options for fielder slot five.
void cLivePlayAI::ResetAssignmentOptions()
{
    Begin();
    AddOption(kSlotShortStop);
    StartOptions();
}

// Drops the cached ball and all nine player pointers while rebuilding the defense.
void cDefensiveLineup::ResetDefensiveRoster()
{
    mBall = 0;
    for (int slot = 0; slot < 9; ++slot)
        mDefenders[slot] = 0;
}

// Points live play at the ball and at the nine fielders on the field.
void cDefensiveLineup::LoadDefensiveRoster()
{
    mBall = mScene->mBall;
    for (cPositionIterator it(mScene, POSITIONS_FIELDERS);
         it.GetPosition() != cPositionIterator::END; ++it)
        SetDefender(it.GetPosition(), mScene->GetLineupPlayer(4, it.GetPosition()));
}

// Whether a batted ball comes off the bat at 65 miles an hour or more.
bool cLivePlayAI::IsHardHitBall(cPlayer*, COORD3 velocity)
{
    bool hard;
    if (mBall->mAction == 1) {
        float speed = Length(velocity) * (1.0f / 17.6f);
        const float hardHitSpeed = 65.0f;
        hard = speed >= hardHitSpeed;
    } else {
        hard = false;
    }
    return hard;
}
