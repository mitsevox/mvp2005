// The public fielding AI (0x801DB974 on). The file name is ours: EA's name for it is not in the
// binary.
#include "common/ai/fielder/fielderai.h"
#include "common/ai/fielder/fielderaiprivate.h"
#include "common/ai/general/gameevent.h"
#include "common/ai/physics/ball.h"
#include "common/ai/player/player.h"
#include "common/ai/umpire/umpireai.h"
#include "common/animation/chooser.h"

extern "C" void fn_801F1ED8(cLivePlayAI* fielder, int base, float* first, float* second, int slot);
extern "C" COORD3 fn_801F2A44(cLivePlayAI* ai, cBallActor* ball, cPlayer* player, int base,
                              float* time);
extern "C" void fn_80222084(cLivePlayAI* fielder, COORD3* position, float* time, int option);

// Makes the fielders' AI for a scene.
cFielderAI::cFielderAI(cAIManager*, cTPScene* scene) : mPrivate(0)
{
    mPrivate = new ((cMemHeap*)0) cFielderAIPrivate(scene, this);
    Reset();
}

cFielderAI::~cFielderAI()
{
    delete mPrivate;
}

// Restores the initial private state when the fielding AI is created.
void cFielderAI::Reset()
{
    mPrivate->Reset();
}

// Restores the initial state for the manager's restart.
void cFielderAI::Restart()
{
    Reset();
}

// Nothing to do when the game is entered.
void cFielderAI::EnterGame()
{
}

// Clears recent fielder assignments before preparing the new play.
void cFielderAI::ResetForPlay()
{
    mPrivate->ResetForPlay();
}

// Clears the fielding state that the manager resets with the runner's windup assignment.
void cFielderAI::ClearWindupState()
{
    mPrivate->ClearUnk120();
}

// Prepares the private fielding state for mode 2.
void cFielderAI::PreparePitch()
{
    mPrivate->PreparePitch();
}

// Refreshes fielding assignments on this manager event.
void cFielderAI::Unk801DBB08()
{
    mPrivate->RefreshDefaultDefensiveAssignments();
}

// Starts the timed fielding mode triggered by the manager.
void cFielderAI::BeginMode4()
{
    mPrivate->BeginMode4();
}

// Selects fielding mode 7 when the manager requests it.
void cFielderAI::EnterMode7()
{
    mPrivate->EnterMode7();
}

// Selects fielding mode 5 at the start of the pitcher's windup.
void cFielderAI::StartWindup()
{
    mPrivate->EnterMode5();
}

// Preserves mode 8 on this manager event and otherwise selects mode 7.
void cFielderAI::EnterMode7Unless8(int)
{
    mPrivate->EnterMode7Unless8();
}

// Ignores this mode-8 request during modes 3, 5 and 6.
void cFielderAI::EnterMode8UnlessRestricted(int event)
{
    if (!IsMode3_5Or6())
        mPrivate->EnterMode8(event);
}

// Passes the manager's two mode-8 requests to the private state.
void cFielderAI::EnterMode8IfRequested(int first, int second)
{
    mPrivate->EnterMode8IfRequested(first, second);
}

// Selects fielding mode 7 as the ball comes into play.
void cFielderAI::StartBallInPlay(int)
{
    mPrivate->Unk801DDDF8();
}

// Selects fielding mode 7 on this follow-up event.
void cFielderAI::Unk801DBC48()
{
    mPrivate->Unk801DDE04();
}

// Sets the transition code for the player in scene slot 1 to 10 when that player is present
// and the code is 10 through 17.
// The fielding AI switches to mode 7 in either case.
void cFielderAI::Unk801DBC6C()
{
    mPrivate->ResetCatcherWatchForLivePlay();
}

// Updates the fielding assignments after the manager removes a runner.
void cFielderAI::OnRunnerRemoved(cPlayer* runner, cPlayer* fielder, int reason)
{
    mPrivate->OnRunnerRemoved(runner, fielder, reason);
}

// The ball was knocked off its path by a player (event 0), by a bag (1) or by one of the mini
// game's targets (3), or dropped (2). It no longer matters once the umpire has recorded play-end
// code 4.
void cFielderAI::OnBallDeflected(int event, cBallActor* ball, cPlayer* player)
{
    if (GetScene()->mUnk700->mUmpireAI->GetPlayEndCode() != 4)
        mPrivate->OnBallDeflected(event, ball, player);
}

// Prepares defensive assignments in mode 8.
void cFielderAI::Unk801DBD14()
{
    mPrivate->ClearPlay();
}

// Restores the flag associated with recent fielder slots.
void cFielderAI::RestoreRecentFielderFlag()
{
    mPrivate->RestoreRecentFielderFlag();
}

// Refreshes fielding state after the manager clears the pitcher's transient values.
void cFielderAI::Unk801DBD5C()
{
    mPrivate->Unk801DDF04();
}

// Lets the private AI update its defensive assignments in the manager's final hook.
void cFielderAI::Unk801DBD80()
{
    mPrivate->Unk801DE028();
}

// Refreshes the private assignment for the fielder supplied by the manager.
void cFielderAI::RefreshFielder(cPlayer* player)
{
    mPrivate->PlaceFielder(player, true, 0);
}

// Moves the fielders on by one frame.
void cFielderAI::UpdateFielders()
{
    cBallActor* ball = GetScene()->mBall;
    if (!HasLivePlayState() || ball->mAttachedPlayer != 0)
        SetNextUserFielder(-1);
    mPrivate->UpdateFielders();
}

// Has the fielders react when the batted ball hurts the pitcher.
void cFielderAI::OnGameEvent(int code, cGameEvent* event, int)
{
    if (code == PLAYEREVENT_EXTREME_INJURY) {
        cExtremeInjuryEvent* injury = (cExtremeInjuryEvent*)event;
        cPlayer* player = injury->mPlayer;
        int kind = injury->mUnkC != 0 ? 1 : 2;
        mPrivate->OnFielderHurt(player, kind);
    }
}

// Refreshes the private runner checks during the manager's paired player event.
void cFielderAI::RefreshRunnerChecksForPlayerEvent(cPlayer*, int, int)
{
    mPrivate->UpdateRunnerChecks();
}

// Resets the private assignment state after a defensive roster change.
void cFielderAI::OnFielderRosterChange(cPlayer*, cPlayer*)
{
    mPrivate->ResetForRosterChange();
}

// Reports whether the live-play code is active.
bool cFielderAI::HasLivePlayState()
{
    if (mPrivate->mSituation.mUnk0 != 0)
        return true;
    return false;
}

// Accepts modes 3 and 8 and asks the private live-play predicate in mode 7.
bool cFielderAI::PassesLivePlayModeCheck()
{
    cFielderAIPrivate* state = mPrivate;
    int mode = state->mMode;
    if (mode == 3 || mode == 8)
        return true;
    if (mode == 7)
        return state->PassesMode7Check();
    return false;
}

// Gives scene and fielding callers the current fielding mode.
int cFielderAI::GetMode()
{
    return mPrivate->mMode;
}

// Groups the three modes that defer a mode-8 request.
bool cFielderAI::IsMode3_5Or6()
{
    int mode = mPrivate->mMode;
    return mode == 3 || mode == 5 || mode == 6;
}

// Gives other AI callers the private live-play flag check.
bool cFielderAI::HasBothLivePlayFlags()
{
    return mPrivate->HasBothLivePlayFlags();
}

// The pitcher skips its pending update when this fielding state is active.
bool cFielderAI::HasPickoffPlan()
{
    if (mPrivate->mBase != -1)
        return true;
    return false;
}

// How long the pitcher's pickoff throw takes to reach a base, from the start of the throw.
float cFielderAI::EstimatePickoffTime(int base)
{
    cPlayer* pitcher = GetScene()->GetPlayer(kSlotPitcher);
    const COORD3& from = pitcher->mPosition;
    COORD3 target = GetBasePosition(base);
    target.y += pitcher->GetFieldingTuning()->GetThrowTargetHeight();
    float release = mPrivate->PredictPickoffTime(base);
    const float throwSpeed = 70.0f;
    float speed = pitcher->GetHardestThrowSpeed(Length(Subtract(from, target)), throwSpeed);
    float flight = GetScene()->mBall->GetThrowTime(pitcher, from, target, speed);
    return release + flight;
}

// How many seconds are left until the selected fielder has the ball.
float cFielderAI::GetFielderTimeLeft()
{
    return mPrivate->GetFielderTimeLeft();
}

// What becomes of the pitch, as worked out for the catcher.
int cFielderAI::GetPitchCatch()
{
    return mPrivate->mPitchCatch;
}

// Supplies both fielding estimates used to decide whether a runner can advance to a base.
void cFielderAI::EstimateFieldingTimesAtBase(int base, float* first, float* second, int slot)
{
    fn_801F1ED8(mPrivate, base, first, second, slot);
}

// Whether it is known when the selected fielder has the ball.
bool cFielderAI::KnowsFielderTime()
{
    return mPrivate->KnowsFielderTime();
}

// Supplies the private fielding test used during base-running decisions.
bool cFielderAI::Unk801DC160()
{
    return mPrivate->PassesRunnerLivePlayCheck();
}

// Checks the selected fielder's timing against the live play.
bool cFielderAI::CanReachFieldingPlay(cPlayer* fielder)
{
    return mPrivate->CanReachFieldingPlay(fielder);
}

// Estimates how long the defender needs to reach the predicted spot.
float cFielderAI::EstimateFielderTravelTime(cPlayer* fielder)
{
    return mPrivate->EstimateFielderTravelTime(fielder);
}

// Finds the fielder who gets to the ball: the one who holds it, or else the sooner of the selected
// fielder and the first one who can catch it. An infielder other than the catcher is passed over
// once the ball is 60 inches farther from home plate than they are. When the catch comes no sooner
// than the selected fielder's time, the one nearer to their own spot is taken. There is none
// before the fielders react to the hit, or when the catch is already over. Gives the spot and the
// seconds left if the caller wants them.
cPlayer* cFielderAI::FindBallFielder(COORD3* point, float* time)
{
    cPlayer* catcher = 0;
    cPlayer* found = 0;
    if (point)
        *point = gZeroCoord3;
    if (time)
        *time = -1.0f;
    if (AllowsRunnerFieldingCheck()) {
        found = GetScene()->mBall->mAttachedPlayer;
        if (!found) {
            float catchTime;
            COORD3 catchPoint;
            float selectedTime = 10000.0f;
            COORD3 ballPoint;
            cPlayer* selected = GetSelectedFielder();
            if (selected) {
                if (selected->IsInfieldSlot() && selected->mSlot != INFIELD_CATCHER
                    && GetLiveBallCatchPoint(&ballPoint)) {
                    float fielderDistance = FlatLength(selected->mPosition);
                    float ballDistance = FlatLength(GetScene()->mBall->mPosition);
                    if (ballDistance > fielderDistance + 60.0f)
                        selected = 0;
                }
                if (selected)
                    selectedTime = GetFielderTimeLeft();
            }
            FindFirstCatch(&catcher, &catchPoint, &catchTime);
            float left = catchTime - GetScene()->GetFrameTime();
            if (left >= 0.0f) {
                float difference = Abs(left < selectedTime);
                if (difference < 0.2f && catcher && selected) {
                    GetLiveBallCatchPoint(&ballPoint);
                    float catcherDistance = FlatLength(Subtract(catcher->mPosition, catchPoint));
                    float selectedDistance = FlatLength(Subtract(selected->mPosition, ballPoint));
                    found = catcherDistance < selectedDistance ? catcher : selected;
                } else {
                    found = left < selectedTime ? catcher : selected;
                }
            }
            if (time)
                *time = MIN(selectedTime, left);
            if (point) {
                if (left < selectedTime)
                    *point = catchPoint;
                else
                    GetLiveBallCatchPoint(point);
            }
        }
    }
    return found;
}

// Returns the selected defensive player, or zero until the selection is available.
cPlayer* cFielderAI::GetSelectedFielder()
{
    int slot = mPrivate->GetSelectedFielderSlot();
    if (slot != -1)
        return GetScene()->GetLineupPlayer(4, slot);
    return 0;
}

// Supplies the selected fielder's time for the catch goal's timing window.
float cFielderAI::GetSelectedFielderTime()
{
    return mPrivate->mSituation.mUnk78;
}

// Destroys the private AI it owns.
// Returns the defending player at the head of the primary list, or 0 for an empty list.
cPlayer* cFielderAI::GetFirstPrimaryFielder()
{
    if (mPrivate->mPrimaryFielderCount == 0)
        return 0;
    int slot = mPrivate->GetPrimaryFielderSlot(0);
    return GetScene()->GetLineupPlayer(4, slot);
}

// Supplies the live ball's catch point and whether the defense can use it.
bool cFielderAI::GetLiveBallCatchPoint(COORD3* position)
{
    return mPrivate->GetLiveBallCatchPoint(position);
}

// Supplies the cached point while its remaining time is positive.
bool cFielderAI::GetTimedFieldingPoint(COORD3* point, float* secondsRemaining)
{
    return mPrivate->GetTimedFieldingPoint(point, secondsRemaining);
}

// While the ball is in state 1, the runner's fielding check requires fielding state 3.
bool cFielderAI::AllowsRunnerFieldingCheck()
{
    bool allowed = false;
    if (GetScene()->mBall->mAction != 1 || mPrivate->mUnkC0 == 3)
        allowed = true;
    return allowed;
}

// Gives player and animation code the slot currently tracked in live play.
int cFielderAI::GetTrackedFielderSlot()
{
    return mPrivate->mSituation.mTracked.mTrackedSlot;
}

// Lets the ball state update the defender's runner watch during mode 7.
void cFielderAI::UpdateRunnerWatchForBallState(cPlayer* fielder, cBallActor* ball)
{
    if (GetMode() == 7)
        mPrivate->UpdateRunnerWatchForBallState(fielder, ball);
}

// Checks the fielder's nearby base for the runner watch during mode 7.
void cFielderAI::UpdateRunnerWatchNearBase(cPlayer* fielder, cBallActor* ball)
{
    if (GetMode() == 7)
        mPrivate->UpdateRunnerWatchNearBase(fielder, ball);
}

// Lets the defender's action update the runner watch during mode 7.
void cFielderAI::UpdateRunnerWatchForAction(cPlayer* fielder, cBallActor* ball)
{
    if (GetMode() == 7)
        mPrivate->UpdateRunnerWatchForAction(fielder, ball);
}

// Lets upcoming ball-flight events update the runner watch during mode 7.
void cFielderAI::UpdateRunnerWatchForFlight(cPlayer* fielder, cBallActor* ball)
{
    if (GetMode() == 7)
        mPrivate->UpdateRunnerWatchForFlight(fielder, ball);
}

// Uses the computed fielding point during live play and the ball position otherwise.
COORD3 cFielderAI::GetLivePlayCoveragePoint(cBallActor* ball, cPlayer* player, int base)
{
    bool inPlay = mPrivate->mSituation.mUnk0 != 0;
    if (inPlay == 1)
        return fn_801F2A44(mPrivate, ball, player, base, 0);
    return ball->mPosition;
}

// Computes the defensive alignment spot for a coverage job.
COORD3 cFielderAI::GetCoverageJobSpot(cBallActor* ball, cPlayer* player, int job, int team,
                                     int context)
{
    return mPrivate->GetCoverageJobSpot(ball, player, job, team, context);
}

// Gives the runner AI the expected time and position for control of the ball.
float cFielderAI::EstimateBallControlTime(COORD3* position)
{
    return mPrivate->EstimateBallControlTime(position);
}

// A completed lead command clears the pending fielding values while the slot is inactive.
void cFielderAI::ResetUnusedPickoffPlan()
{
    PickoffPlan& plan = *mPrivate;
    if (plan.mBase == -1)
        plan.Reset();
}

// With no controller assigned to the defense, clear both controlled-fielder lists.
void cFielderAI::ClearAssignmentsWithoutController()
{
    if (GetScene()->GetControllerSlot(4) == -1) {
        mPrivate->ClearSecondaryFielderSlots();
        mPrivate->ClearPrimaryFielderSlots();
    }
}

// Tests whether the slot's fielding prediction fits the live ball's event window.
bool cFielderAI::HasTimelyFielderPrediction(int slot)
{
    return mPrivate->HasTimelyFielderPrediction(slot);
}

// The fielder who can catch the ball first, where, and in how many seconds. Gives no fielder while
// somebody holds the ball.
void cFielderAI::FindFirstCatch(cPlayer** fielder, COORD3* point, float* time)
{
    if (fielder != 0 && point != 0 && time != 0) {
        *fielder = 0;
        *point = gNoCoords;
        *time = 120000.0f;
        if (GetScene()->mBall->mAttachedPlayer == 0) {
            int slot = mPrivate->ChooseFirstCatchSlot();
            if (slot != -1) {
                *fielder = GetScene()->GetLineupPlayer(4, slot);
                mPrivate->GetFielderPrediction(slot, point, time);
            }
        }
    }
}

// Sends the predicted play position and time to the runner's race calculation.
void cFielderAI::GetPredictedBallControl(COORD3* position, float* time, int option)
{
    fn_80222084(mPrivate, position, time, option);
}

// Estimates the fielding action and subsequent ball travel as one duration.
float cFielderAI::EstimateBallTransferTime(cBallActor* ball, cPlayer* fielder, int base,
                                          const COORD3& point, const COORD3* throwOffset,
                                          int hurry, int kind)
{
    return mPrivate->EstimateBallTransferTime(ball, fielder, base, point, hurry, kind,
                                              throwOffset);
}

// Checks whether the predicted play is valid and close enough in time.
bool cFielderAI::IsBallControlImminent()
{
    return mPrivate->IsBallControlImminent();
}

// The predicted spot used to measure how far the fielder still has to travel.
COORD3 cFielderAI::GetPredictedFielderPosition(int slot)
{
    return mPrivate->mPredictions.mPositions[slot].mPosition;
}

// The predicted arrival time compared with the player and ball clocks.
float cFielderAI::GetPredictedFielderArrivalTime(int slot)
{
    return mPrivate->mPredictions.mPositions[slot].mArrivalTime;
}

// Checks whether the scene has a fielding slot for its current team and state.
bool cFielderAI::HasSceneFieldingSlot()
{
    return mPrivate->IsUserFielding();
}

// Tests the scene option used for live-play mode 1.
bool cFielderAI::IsLivePlaySceneState1()
{
    return mPrivate->IsSceneOptionMode1();
}

// Tests the scene option used for live-play mode 2.
bool cFielderAI::IsLivePlaySceneState2()
{
    return mPrivate->IsSceneOptionMode2();
}

// The ball actor records the new fielder, preserving the previous distinct slot.
void cFielderAI::RecordRecentFielder(cPlayer* player)
{
    if (player != 0)
        mPrivate->mRecentFielders.Record(player->mInt460);
}

// Refreshes the private live-play entries for the player stepping through this state.
void cFielderAI::RefreshPlayerFieldingRecords(cPlayer* player)
{
    mPrivate->Unk801F683C(player);
}

// Clears the four private live-play records after the player update.
void cFielderAI::ClearPlayerFieldingRecords()
{
    mPrivate->Unk801F67E0();
}

// Returns the scene used by the live-play AI.
cTPScene* cFielderAI::GetScene()
{
    return mPrivate->mScene;
}
