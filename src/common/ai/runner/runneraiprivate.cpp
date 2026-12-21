// runneraiprivate.cpp: the runner AI's private side.
// Name: EA's path string "/mvp2004/source/common/ai/runner/runneraiprivate.cpp" (the __FILE__ its
// asserts pass, first at 0x8025D9E0). Built inside runner_all.cpp (the runner folder is one unit).
// Its place there (the object's inner edges are open): cBaseSnapshot (0x8025C960..0x8025CDD8) sits
// just before the private object's constructor (0x8025CDFC), which builds it at +0x9C, and its
// constants follow the runner state names in .rodata (0x805DB110 on), before this file's path;
// where the file starts is not settled.
// Diagnostic __LINE__ values passed to the command setter are EA's, set with #line.
#include "common/ai/runner/runneraiprivate.h"
#include "common/ai/batter/batterai.h"
#include "common/ai/general/gameevent.h"
#include "common/ai/physics/ball.h"
#include "common/ai/pitcher/pitcherai.h"
#include "common/ai/scenes/sceneprivate.h"
#include "common/ai/umpire/umpireai.h"
#include "common/animation/actiongoal2.h"
#include "common/animation/animationevent.h"
#include "common/animation/catchgoal.h"
#include "gc/exception/basepositions.h"

#include <string.h>

float ReadControllerAngle(int slot, int control);
bool IsPadAngleWithinEighthTurn(float from, float to);
cPlayerAction* CreateTeleportAction(cScene* scene, cPlayer* runner, cRunnerCommand* command);
cPlayerAction* CreateFlyBallBatterRoundAction(cScene* scene, cPlayer* runner, cRunnerCommand* command);
cPlayerAction* CreateAdvanceAction(cScene* scene, cPlayer* runner, cRunnerCommand* command);
cPlayerAction* CreateRetreatAction(cScene* scene, cPlayer* runner, cRunnerCommand* command);
cPlayerAction* CreateLeadOffSecondaryAction(cScene* scene, cPlayer* runner, cRunnerCommand* command);
cPlayerAction* CreateLeadOffRetreatAction(cScene* scene, cPlayer* runner, cRunnerCommand* command);
cPlayerAction* CreateFlyBallAction(cScene* scene, cPlayer* runner, cRunnerCommand* command);

extern "C" {
void fn_8025F89C(cRunnerAIPrivate* owner, cPlayer* runner);
cPlayer* fn_801DC1CC(cFielderAI* fielder, COORD3* point, float* time);
void fn_801DC988(cFielderAI* fielder, cPlayer** selected, COORD3* point, float* time);
void InstallOwnedAction(cPlayerAction* action);
int fn_801A37D8(cScene* scene);
cPlayer* fn_802FDA84(cSceneUnk724* insets, int index);
void fn_80299B98(cPlayer* player, const COORD3& position, const float& heading);
void fn_8025D4A4(cRunnerAIPrivate* owner, int phase);
void fn_8025D738(cRunnerAIPrivate* owner, int phase);
void fn_8026A1D8(cRunnerAIPrivate* owner, int phase, cPlayer* runner);
float fn_8024796C(cPlayer* player, float distance, int, int, int, int, int, int, int);
float fn_80189D88(cBallActor* ball, cPlayer* fielder, const COORD3& from, const COORD3& to, float speed);
bool fn_802609E8(cRunnerAIPrivate* owner, cPlayer* runner, int base, float* allowance, int* unknown);
bool fn_80260D80(cRunnerAIPrivate* owner, cPlayer* runner, int base, float* runTime, float* fieldTime,
                 float* margin, int);
void fn_8025FDA4(cRunnerAIPrivate* owner, cRunnerCommand* command, float margin);
void fn_8026112C(cRunnerAIPrivate* owner, cPlayer* runner, cRunnerCommand* command);
bool fn_8025F474(cRunnerAIPrivate* owner, cPlayer* runner, cRunnerCommand* command, int);
void fn_80264378(cRunnerAIPrivate* owner, cRunnerCommands* commands, int);
void fn_8008801C(cSceneUnkUnkC* log, cPlayer* runner, cPlayer* catcher, int base, int safe);
extern int gForceRunnerLeadoffLength;
extern int gUmpireCall34Pending;
extern cStolenBaseEvent lbl_8068BEF0;
extern const float lbl_805E50AC;
extern const float lbl_805E50B4;
extern const float lbl_805E50BC;
extern const float lbl_805E50C4;
}

static inline float Max(float a, float b) {
    return a > b ? a : b;
}

static inline int Clamp(int value, int low, int high) {
    return value > high ? high : value < low ? low : value;
}

static inline void AddTo(COORD3& v, const COORD3& step) {
    v.x += step.x;
    v.y += step.y;
    v.z += step.z;
}

// The squared length of a vector's ground part (x and z).
static inline float FlatLengthSquared(COORD3 v) {
    return v.x * v.x + v.z * v.z;
}

// Uses the runner's target base when the action has no explicit base.
extern "C" void ConfigureRunnerAction10Direction(cActionGoalUnk2* goal, cPlayer* runner, int base)
{
    if (base == -1)
        base = runner->mTargetBase;

    COORD3 direction;
    switch (base) {
    case 0:
        direction = kFirstToSecond;
        break;
    case 1:
        direction = kSecondToThird;
        break;
    case 2:
        direction = kThirdToHome;
        break;
    default:
        direction = kThirdToHome;
        break;
    }
    fn_8027A898(goal, direction);
    fn_80287DB8(goal, 10);
}

// Chooses the movement direction for the runner's current destination base.
extern "C" void ConfigureRunnerBaseDirection(cActionGoalUnk2* goal, cPlayer* runner)
{
    COORD3 direction = gZeroCoord3;
    switch (runner->mTargetBase) {
    case 0:
        direction = kFirstToHome;
        break;
    case 1:
        direction = kSecondToFirst;
        break;
    case 2:
        direction = kThirdToSecond;
        break;
    default:
        direction = kThirdToHome;
        break;
    }
    fn_80287DB8(goal, 11)->mUnk38 = 3;
    fn_8027A898(goal, direction);
}

// An idle command leaves the runner's current action alone.
extern "C" cPlayerAction* NoRunnerCommandAction(cScene*, cPlayer*, cRunnerCommand*)
{
    return 0;
}

// Takes a single runner action for the command that selects animation key 10.
extern "C" cPlayerAction* CreateRunnerActionWithKey10(cScene*, cPlayer* runner, cRunnerCommand* command)
{
    cPlayerAction* action = runner->TakePooledActions(1);
    fn_80287DB8(action->StartStand(), 10);
    command->mUnk34 = 0;
    return action;
}

// Walks the runner back after a foul ball, then stands them there: a runner to their base, the batter
// to the box, where the batter's AI says to stand and face.
cPlayerAction* CreateFoulBallAction(cScene* scene, cPlayer* runner, cRunnerCommand* command)
{
    cPlayerAction* first = runner->TakePooledActions(2);
    cPlayerAction* action = first;
    cMoveGoal* goal = action->StartMove();
    goal->mUnk40 = 11;
    if (runner->mSlot == 9) {
        COORD3 destination;
        COORD3 direction;
        scene->mUnk700->mUnk3A4->Unk801C33B0(&destination, &direction);
        goal->SetDestination(destination);
        goal->mUnk38 = 1;
        action = action->mNext;
        cActionGoalUnk2* stand = action->StartStand();
        fn_8027A898(stand, direction);
        fn_80287DB8(stand, 10);
    } else {
        goal->SetBase(runner->mTargetBase);
        goal->mUnk38 = 1;
        action = action->mNext;
        ConfigureRunnerAction10Direction(action->StartStand(), runner, command->mBase);
    }
    command->mUnk34 = 0;
    return first;
}

// Takes a single action to follow the runner's destination base.
extern "C" cPlayerAction* CreateRunnerBaseDirectionAction(cScene*, cPlayer* runner,
                                                          cRunnerCommand* command)
{
    cPlayerAction* action = runner->TakePooledActions(1);
    ConfigureRunnerBaseDirection(action->StartStand(), runner);
    command->mUnk34 = 2;
    return action;
}

// Puts the runner at the first lead before a pitch, standing at the command's point and facing the
// base they are bound for. Does nothing when they stand within a foot of it already.
cPlayerAction* CreateLeadOffInitialAction(cScene*, cPlayer* runner, cRunnerCommand* command)
{
    if (((cPlayerNode618*)runner->mNodes618[0])->mKindId &&
        FlatLengthSquared(Subtract(runner->GetPosition(), command->GetTarget())) < 144.0f)
        return 0;

    cPlayerAction* action = runner->TakePooledActions(1);
    cActionGoalUnk2* stand = action->StartStand();
    ConfigureRunnerBaseDirection(stand, runner);
    COORD3 direction = stand->GetDirection();
    float heading = atan2f(direction.x, direction.z);
    command->mUnk34 = 2;
    fn_80299B98(runner, command->GetTarget(), heading);
    return action;
}

// Walks the runner back to the command's point at the end of a pitch, facing the base they are bound
// for.
cPlayerAction* CreateLeadOffEndPitchAction(cScene*, cPlayer* runner, cRunnerCommand* command)
{
    cPlayerAction* action = runner->TakePooledActions(2);
    cActionGoal12* goal = fn_80289B14(action->StartGoal12(), command->GetTarget(), -1.0f);
    goal->mUnk38 = 1;
    cActionGoalUnk2* stand = action->mNext->StartStand();
    ConfigureRunnerBaseDirection(stand, runner);
    COORD3 direction = stand->GetDirection();
    fn_8027A898(goal, direction);
    command->mUnk34 = 2;
    return action;
}

// Moves the runner a step further off the base, then stands them there, and tells the pitcher that
// the lead has grown.
cPlayerAction* CreateLeadOffAdvAction(cScene* scene, cPlayer* runner, cRunnerCommand* command)
{
    cPlayerAction* action = runner->TakePooledActions(2);
    COORD3 destination = command->GetTarget();
    cActionGoal12* goal = fn_802899E8(action->StartGoal12(), destination, -1.0f);
    fn_802898FC(goal, command->mUnk18);
    goal->mUnk38 = command->mUnk08;
    cActionGoalUnk2* stand = action->mNext->StartStand();
    ConfigureRunnerBaseDirection(stand, runner);
    if (stand->mHasDirection)
        fn_8027A898(goal, stand->GetDirection());
    command->mUnk34 = 2;
    scene->mUnk700->mPitcherAI->OnRunnerIncreasesLead();
    return action;
}

// Moves the runner a step back towards the base, then stands them there.
cPlayerAction* CreateLeadOffRetAction(cScene*, cPlayer* runner, cRunnerCommand* command)
{
    cPlayerAction* action = runner->TakePooledActions(2);
    COORD3 destination = command->GetTarget();
    cActionGoal12* goal = fn_80289AB0(action->StartGoal12(), destination, -1.0f);
    fn_802898FC(goal, command->mUnk18);
    goal->mUnk38 = command->mUnk08;
    cActionGoalUnk2* stand = action->mNext->StartStand();
    ConfigureRunnerBaseDirection(stand, runner);
    if (stand->mHasDirection)
        fn_8027A898(goal, stand->GetDirection());
    command->mUnk34 = 0;
    return action;
}

// Keeps the current approach unless there is already an eligible action to follow.
extern "C" cPlayerAction* CreateRunnerFollowupDirectionAction(cScene*, cPlayer* runner,
                                                              cRunnerCommand* command)
{
    cPlayerAction* action = 0;
    if (runner->mActions && !IsAnimationCode3_4_7Or16(runner, 0)) {
        action = runner->TakePooledActions(1);
        ConfigureRunnerBaseDirection(action->StartStand(), runner);
        command->mUnk34 = 2;
    }
    return action;
}

typedef cPlayerAction* (*cRunnerActionMaker)(cScene*, cPlayer*, cRunnerCommand*);

// The function that makes the action for each runner state.
struct cRunnerActionEntry {
    int mState;                 // 0x0 numbered by the runner state name table
    cRunnerActionMaker mMake;   // 0x4
};
static const cRunnerActionEntry kRunnerActions[] = {
    { RUNASSIGNMENT_NONE, NoRunnerCommandAction },
    { RUNASSIGNMENT_USERSTOP, CreateRunnerActionWithKey10 },
    { RUNASSIGNMENT_LEADOFFSTATIONARY, CreateRunnerBaseDirectionAction },
    { RUNASSIGNMENT_LEADOFFINITIAL, CreateLeadOffInitialAction },
    { RUNASSIGNMENT_LEADOFFSECONDARY, CreateLeadOffSecondaryAction },
    { RUNASSIGNMENT_LEADOFFRETREAT, CreateLeadOffRetreatAction },
    { RUNASSIGNMENT_LEADOFFENDPITCH, CreateLeadOffEndPitchAction },
    { RUNASSIGNMENT_LEADOFFRET, CreateLeadOffRetAction },
    { RUNASSIGNMENT_LEADOFFADV, CreateLeadOffAdvAction },
    { RUNASSIGNMENT_STATIONARY, CreateRunnerActionWithKey10 },
    { RUNASSIGNMENT_ADVANCE, CreateAdvanceAction },
    { RUNASSIGNMENT_RETREAT, CreateRetreatAction },
    { RUNASSIGNMENT_FOULBALL, CreateFoulBallAction },
    { RUNASSIGNMENT_FLYBALL, CreateFlyBallAction },
    { RUNASSIGNMENT_LINEDRIVE, CreateRunnerFollowupDirectionAction },
    { RUNASSIGNMENT_FLYBALLBATTERROUND, CreateFlyBallBatterRoundAction },
    { RUNASSIGNMENT_TAGUP, CreateRetreatAction },
    { RUNASSIGNMENT_TELEPORT, CreateTeleportAction }
};
static int sRunnerActionsReady = 0;
static cRunnerActionMaker sRunnerActionMakers[18];

// Makes the action for a command, unless it has one. The table by state is filled on the first call.
cPlayerAction* CreateRunnerCommandAction(cScene* scene, cPlayer* runner, cRunnerCommand* command)
{
    if (!sRunnerActionsReady) {
        sRunnerActionsReady = 1;
        for (int i = 0; i < 18; ++i)
            sRunnerActionMakers[i] = 0;
        for (int i = 0; i < 18; ++i)
            sRunnerActionMakers[kRunnerActions[i].mState] = kRunnerActions[i].mMake;
    }
    if (command->mAction)
        return command->mAction;
    return sRunnerActionMakers[command->mState](scene, runner, command);
}

// Applies the runner state after an update and ends the play when the half-inning is over.
extern "C" void UpdateRunnerPlayFlag(cRunnerAIPrivate* owner, int state)
{
    int outs = owner->mScene->mUnk6F8->mRoster->mState.mOuts;
    if (outs > 2) {
        owner->SetPhase(RUNPHASE_ENDPLAY);
        owner->mRunnerAI->SetRunFlag(1);
        owner->NotifyPossiblePlayEnd();
    } else {
        owner->mRunnerAI->SetRunFlag(state);
        if (state)
            owner->NotifyPossiblePlayEnd();
        else
            owner->NotifyPossiblePlayRestart();
    }
}

// Releases the private runner state, including the tracked attributes and steal records.
cRunnerAIPrivate::~cRunnerAIPrivate() {}

// Clears the runner history, active commands and pitch countdowns for a reset.
void cRunnerAIPrivate::Reset() {
    cInjuryChecks::Reset();
    cBaseSnapshot::Reset();
    mCommands.Reset(this);
    mBaseCache.Clear();
    mRunAssignments.Clear();
    mLeadTuning.ClearValues(-1);

    mPickoffBase = -1;
    mPlayFlags &= 0x07FFFFFFu;
    mUnk4C0 = 0.0f;
    mPreviousPhase = 0;
    mPhase = 0;
    mUnk41C = 0;
    mSelectedRunner = 0;
    mOuts = 0;
    mUnk4BC = 0;
    mRunnerCount = 0;
    for (int i = 0; i < 4; ++i) {
        mRunners[i] = 0;
        mUnk450[i] = 0;
    }

    ClearUnk4C4();
    mEndPitchDelay.Clear();
    mPickoffDelay.Clear();
    mSteals.Reset();
}

// Inserts the current batter in front of the active runners when the ball permits it.
void cRunnerAIPrivate::AddCurrentBatter() {
    cPlayer* batter = mScene->GetCurrentBatter();
    batter->RefreshRunRates();
    if ((mRunnerCount == 0 || mRunners[0] != batter) && !mScene->mBall->Unk8018AD20()) {
        if (mCommands.Get(9))
            mCommands.Clear(batter->mSlot);

        batter->Unk80242E28(1.0f);
        for (int i = mRunnerCount; i > 0; --i) {
            cPlayer* runner = mRunners[i - 1];
            mRunners[i] = runner;
            if (runner)
                runner->Unk80242E28(1.0f);
        }
        mRunners[0] = batter;
        ++mRunnerCount;
    }
}

// Starts all four cache entries at their unassigned base.
cRunnerBaseCache::cRunnerBaseCache() {
    Clear();
}

// Saves the new command state. The diagnostic source location has no retail side effects.
void cRunnerCommand::SetState(int state, const char*, int) {
    mState = state;
}

// Completes the lead action and updates the recorded command except for the hold style.
void cRunnerAIPrivate::CompleteLeadCommand(cPlayer* runner, int style) {
    mRunAssignments.CompleteLead(runner, style);
    cRunnerCommand* command = mCommands.Get(runner->mSlot);
    if (style == 2) {
#line 786 "/mvp2004/source/common/ai/runner/runneraiprivate.cpp"
        command->SetState(RUNASSIGNMENT_STATIONARY, __FILE__, __LINE__);
    } else if (style != 4) {
#line 790
        command->SetState(mRunAssignments.GetState(runner), __FILE__, __LINE__);
    }
}

// Clears the active runners' commands, carrying state 6 into the assignment where present.
void cRunnerAIPrivate::ResetActiveRunnerCommands() {
    for (int slot = 9; slot <= 12; ++slot) {
        cPlayer* runner = mScene->GetPlayer(slot);
        if (runner) {
            cRunnerCommand* command = mCommands.Get(slot);
            if (command->mState != RUNASSIGNMENT_LEADOFFENDPITCH)
                mCommands.Clear(slot);
            else
                mRunAssignments.SetState(runner, RUNASSIGNMENT_LEADOFFENDPITCH);
        }
    }
    mBaseCache.Clear();
}

cBaseSnapshot::cBaseSnapshot(cScene* scene, cRunnerAIPrivate* owner) {
    mScene = scene;
    mOwner = owner;
    Reset();
}

// Forgets the bases taken for the last play.
void cBaseSnapshot::Reset() {
    Clear();
}

// Starts the three-second window: the time now, in seconds of the scene's frame count.
void cBaseSnapshot::Start() {
    mStartTime = mScene->mFrameCount * (1.0f / 60.0f);
}

// Keeps a taken snapshot during its three-second window unless the play has invalidated it.
bool cBaseSnapshot::IsValid() {
    if (mStartTime < 0.0f || !mTaken)
        return false;
    if (mOwner->IsCodeSixBallInPlay() && mOwner->WillFlyBallBeCaught())
        return false;
    const cPlayerPart58C& batter = *mOwner->mScene->GetCurrentBatter();
    if (batter.mFlag04_2)
        return false;
    const float duration = 3.0f;
    float now = mScene->mFrameCount * (1.0f / 60.0f);
    float expiry = mStartTime + duration;
    return expiry > now;
}

// No window started, no bases taken.
void cBaseSnapshot::Clear() {
    mTaken = 0;
    mStartTime = -1.0f;
    for (int i = 0; i < 4; i++)
        mBase[i] = -1;
}

// Keeps the next base for each live runner who qualifies during this play.
void cBaseSnapshot::CaptureBases() {
    if (mTaken || !mOwner->mFieldingAI->AllowsRunnerFieldingCheck())
        return;

    cRunnerAI* runnerAI = mOwner->mRunnerAI;
    cPlayer* runner = runnerAI->GetLeadingRunnerBySlot();
    while (runner && runner->mSlot != 9) {
        int index = runner->mSlot - 9;
        int base = runner->GetNextBase(true);
        if (ShouldKeepUnblockedAdvance(runner) || ShouldKeepAdvance(runner))
            mBase[index] = base;
        runner = runnerAI->GetRunnerBehind(runner, 0);
    }
    mTaken = 1;
}

// The runner's next base as taken, or -1 with no runner or outside the window (IsValid).
int cBaseSnapshot::GetBase(cPlayer* runner) {
    if (!runner || !IsValid())
        return -1;
    return mBase[runner->mSlot - 9];
}

// Keeps an advance by the runner from first or second when no other runner covers their next base.
bool cBaseSnapshot::ShouldKeepUnblockedAdvance(cPlayer* runner) {
    cPlayerPart58C& movement = *runner;
    int nextBase = movement.GetNextBase(true);
    bool baseIsFree = mOwner->FindRunnerForBase(runner->mSlot, nextBase) == 0;
    int batterMode = mOwner->mManager->mUnk3A4->mUnk28C.Unk801D0314();
    bool keep = false;
    if (batterMode == 2 && baseIsFree) {
        cBallActor* ball = mOwner->mScene->mBall;
        if (runner->GetSlot() == 11 || runner->GetSlot() == 10) {
            if (ball->mUnk38C == 1 && movement.mTargetBase < nextBase)
                keep = true;
        }
    }
    return keep;
}

// Whether this move is among the base actions the runner AI preserves.
bool IsBaseMove(int move) {
    bool isBaseMove = false;
    if (move <= 16) {
        if (move >= 11)
            isBaseMove = true;
    }
    return isBaseMove;
}

// Saves the current play phase before setting the requested phase.
void cRunnerAIPrivate::SetPhase(int phase) {
    if (mPreviousPhase != mPhase)
        mPreviousPhase = mPhase;
    mPhase = phase;
}

// Gives the next two bases in order, stopping at home.
void cRunnerAIPrivate::GetNextTwoBases(int base, int* next, int* following) {
    *next = NextBase(base);
    *following = NextBase(*next);
}

// Finds a runner ahead of this slot for the requested base, or 0 if none qualifies.
cPlayer* cRunnerAIPrivate::FindRunnerForBase(int slot, int base) {
    return FindRunnerForBase(slot, base, slot);
}

// Whether the next runner in the list has come too close to this one while both make for the same
// base.
bool cRunnerAIPrivate::IsNextRunnerClose(int i) {
    cPlayer* runner = mRunners[i];
    cPlayerPart58C& movement = *runner;
    bool close = false;
    int next;
    int following;
    GetNextTwoBases(movement.mTargetBase, &next, &following);
    if (i + 1 < mRunnerCount) {
        cPlayer* other = mRunners[i + 1];
        float distance = FlatLengthSquared(Subtract(other->mPosition, runner->mPosition));
        if (other) {
            cPlayerPart58C& otherMovement = *other;
            if (movement.mTargetBase == otherMovement.mTargetBase) {
                if (distance < 3600.0f || otherMovement.mInt30 < next)
                    close = true;
                else if (otherMovement.mInt30 == next && distance < 57600.0f) {
                    cMovementGoal4* goal = other->mActions->GetMovement4();
                    if (goal && goal->HasUnkNodeKind())
                        close = true;
                }
            }
        }
    }
    return close;
}

// The same for the runner before this one in the list.
bool cRunnerAIPrivate::IsPreviousRunnerClose(int i) {
    cPlayer* runner = mRunners[i];
    cPlayerPart58C& movement = *runner;
    bool close = false;
    int next;
    int following;
    GetNextTwoBases(movement.mTargetBase, &next, &following);
    if (i - 1 >= 0) {
        cPlayer* other = mRunners[i - 1];
        if (other) {
            cPlayerPart58C& otherMovement = *other;
            if (movement.mTargetBase == otherMovement.mTargetBase) {
                float distance = FlatLengthSquared(Subtract(other->mPosition, runner->mPosition));
                if (distance < 3600.0f)
                    close = true;
                else if (otherMovement.mInt30 == movement.mInt30) {
                    cMovementGoal4* goal = other->mActions->GetMovement4();
                    if (distance < 14400.0f)
                        close = true;
                    else if (distance < 57600.0f && goal && goal->HasUnkNodeKind())
                        close = true;
                }
            }
        }
    }
    return close;
}

// Keeps a runner out of the base-occupancy search while the play or movement state precludes it.
bool cRunnerAIPrivate::IsRunnerExcludedFromBaseSearch(cPlayer* runner) {
    cPlayerPart58C& movement = *runner;
    if (movement.mFlag04_2)
        return true;
    int state = movement.mInt44;
    if (state == 2)
        return true;
    cScene* scene = mScene;
    int outs = scene->mUnk6F8->mRoster->mState.mOuts;
    if (outs > 2)
        return true;
    if (state == 1) {
        cBallActor* ball = scene->mBall;
        if (ball->mPoseState == 3 && ball->mUnk38C == 1 && outs <= 1)
            return false;
        return true;
    }
    return false;
}

// Updates the assignment as the runner finishes the lead.
void cRunnerAIPrivate::FinishLead(cPlayer* runner) {
    mRunAssignments.SetState(runner, RUNASSIGNMENT_LEADOFFINITIAL);
    mRunAssignments.CompleteLead(runner, 1);
}

// Sets how far each runner leads off: two steps for a runner told to steal, or the length forced by
// the debug menu. A runner standing at the base then moves up or back until their lead agrees.
void cRunnerAIPrivate::ApplyLeadSteps() {
    for (int i = 0; i < mRunnerCount; ++i) {
        cPlayer* runner = mRunners[i];
        if (runner) {
            cRunAssignments& assignments = mRunAssignments;
            cOffStrategyMgr* strategy = mScene->mUnk700->mOffStrategy;
            int slot = runner->mSlot;
            if ((strategy->HasStrategyFlag(1) && slot == 10) ||
                (strategy->HasStrategyFlag(2) && slot == 11))
                assignments.SetStartLeadSteps(slot, 2);
            if (gForceRunnerLeadoffLength)
                assignments.SetStartLeadSteps(runner->mSlot, gForceRunnerLeadoffLength - 1);

            int wanted = assignments.GetStartLeadSteps(assignments.GetIndex(slot));
            int taken = assignments.GetLeadSteps(assignments.GetIndex(slot));
            if (IsAnimationCode3_4_7Or16(runner, 0)) {
                if (wanted != taken) {
                    if (wanted < taken)
                        assignments.SetState(runner, RUNASSIGNMENT_LEADOFFRET);
                    else if (wanted > taken)
                        assignments.SetState(runner, RUNASSIGNMENT_LEADOFFADV);
                }
            }
        }
    }
}

// Reads the stick for the leads. Each direction is one order: the selected runner or all of them,
// a step off the base or a step back. Returns whether the stick is pushed at all.
bool cRunnerAIPrivate::ReadLeadControls(int* advanceSelected, int* retreatSelected,
                                        int* advanceAll, int* retreatAll) {
    *advanceSelected = 0;
    *retreatSelected = 0;
    *advanceAll = 0;
    *retreatAll = 0;
    int controller = mScene->GetControllerSlot(3);
    float push = ReadControllerValue(controller, 0xCA);
    if (push < 0.5f)
        return false;

    float angle = ReadControllerAngle(controller, 0xCA);
    *advanceSelected = IsPadAngleWithinEighthTurn(angle, lbl_805E50BC);
    *retreatSelected = IsPadAngleWithinEighthTurn(angle, lbl_805E50AC);
    *advanceAll = IsPadAngleWithinEighthTurn(angle, lbl_805E50B4);
    *retreatAll = IsPadAngleWithinEighthTurn(angle, lbl_805E50C4);
    return true;
}

// Steps the runners' leads out or back as the user pushes the stick, once each runner is standing.
void cRunnerAIPrivate::SteerLeads(cPlayer* selected) {
    if (!selected)
        return;

    int controller = mScene->GetControllerSlot(3);
    if (IsAnimationCode17(selected, 0))
        return;
    if (((cPlayerNode618*)selected->mNodes618[0])->mKindId != 0x8BE34829)
        return;
    if (IsControllerControlActive(controller, 0xB5) || IsControllerControlActive(controller, 0xB6))
        return;

    int advanceSelected;
    int retreatSelected;
    int advanceAll;
    int retreatAll;
    if (!ReadLeadControls(&advanceSelected, &retreatSelected, &advanceAll, &retreatAll))
        return;
    if (!advanceSelected && !retreatSelected && !advanceAll && !retreatAll)
        return;

    cPlayer* runner = mRunnerAI->GetLeadingRunnerBySlot();
    while (runner) {
        if (IsAnimationCode3_4_7Or16(runner, 0)) {
            bool moved = false;
            if (advanceAll || (advanceSelected && runner == selected))
                moved = mRunAssignments.SetState(runner, RUNASSIGNMENT_LEADOFFADV);
            else if (retreatAll || (retreatSelected && runner == selected))
                moved = mRunAssignments.SetState(runner, RUNASSIGNMENT_LEADOFFRET);
            if (moved && selected)
                mCommands.Clear(selected->mSlot);
        }
        runner = mRunnerAI->GetRunnerBehind(runner, 0);
    }
}

// Gives the user the runner shown in the inset window whose button is held.
void cRunnerAIPrivate::SelectRunnerFromInset() {
    cPlayer* runner = 0;
    int controller = mScene->GetControllerSlot(3);
    cSceneUnk724* insets = mScene->mUnk724;
    if (IsControllerControlActive(controller, 0xCC))
        runner = fn_802FDA84(insets, 0);
    if (IsControllerControlActive(controller, 0xCD))
        runner = fn_802FDA84(insets, 1);
    if (IsControllerControlActive(controller, 0xCE))
        runner = fn_802FDA84(insets, 2);
    if (runner)
        mSelectedRunner = runner;
}

// Sends the runners the offense has called to steal, then sets the leads.
void cRunnerAIPrivate::ApplyStealStrategy() {
    cOffStrategyMgr* strategy = mScene->mUnk700->mOffStrategy;
    cPlayer** players = mScene->mPlayers;
    bool onFirst = players[10] != 0;
    bool onSecond = players[11] != 0;
    if (strategy->HasStrategyFlag(1) && onFirst)
        mBaseCache.SetBase(10, 1);
    if (strategy->HasStrategyFlag(2)) {
        if (onSecond)
            mBaseCache.SetBase(11, 2);
    } else {
        onSecond = strategy->HasStrategyFlag(4);
    }
    ApplyLeadSteps();
}

// Removes the given runner and closes the gap in the active list.
void cRunnerAIPrivate::Unk8025E55C(cPlayer* runner) {
    bool removed = false;
    for (int i = 0; i < mRunnerCount; ++i) {
        if (!removed) {
            if (mRunners[i] == runner) {
                mRunners[i] = 0;
                removed = true;
            }
        } else {
            mRunners[i - 1] = mRunners[i];
            mRunners[i] = 0;
        }
    }
    if (removed)
        --mRunnerCount;
}

// Drops active-list entries whose players have moved out of the baserunning slots.
void cRunnerAIPrivate::PruneRunnerList() {
    for (int i = 0; i < mRunnerCount; ++i) {
        cPlayer* runner = mRunners[i];
        int slot = runner->mSlot;
        if (slot > 8) {
            if (slot <= 12)
                continue;
        }
        Unk8025E55C(runner);
    }
}

// Empties the list of runners being tracked for the play.
void cRunnerAIPrivate::ClearRunnerList() {
    mRunnerCount = 0;
    for (int i = 0; i < 4; i++)
        mRunners[i] = 0;
}

// Reinitializes the runners occupying bases in the scene.
void cRunnerAIPrivate::ResetRunnersOnBase() {
    RestoreRunnersFromRoster();
}

// Restores each occupied base from the batting club's recorded runners.
void cRunnerAIPrivate::RestoreRunnersFromRoster() {
    for (int base = 0; base < 3; ++base) {
        int rosterIndex = fn_80081CF8(mScene->mUnk6F8->mRoster, base)->mRosterIndex;
        if (rosterIndex == 0xFF)
            continue;
        int side = 0;
        if (mScene->mUnk6F8->mRoster->mState.mBattingSide)
            side = 1;
        cPlayer* runner = mScene->GetRosterPlayer(side, rosterIndex);
        if (!runner)
            continue;

        int slot = base + 10;
        bool changedSlot = runner->mSlot != slot;
        mScene->AssignPlayerSlot(runner, slot);
        int currentBase = RunnerSlotToBase(runner->mSlot);
        currentBase = currentBase > 2 ? 2 : currentBase < 0 ? 0 : currentBase;

        cPlayerPart58C& movement = *runner;
        movement.SaveCurrentBase(false);
        fn_802553BC(&movement, false);
        movement.mInt30 = currentBase;
        movement.mFlag04_3 = 0;
        SetRunnerTargetBaseAndNotify(&movement, currentBase, 0);
        ResetRunnerOnBase(runner, changedSlot);
    }
}

// Records a code for this runner during the play.
void cRunnerAIPrivate::SetUnk4C4(cPlayer* runner, int value) {
    mUnk4C4[runner->mSlot - 9] = value;
}

// Clears these per-runner values at the start of play.
void cRunnerAIPrivate::ClearUnk4C4() {
    for (int i = 0; i < 4; i++)
        mUnk4C4[i] = 0;
}

// The current runner selection, or 0 if none is selected.
cPlayer* cRunnerAIPrivate::GetSelectedRunner() {
    return mSelectedRunner;
}

// Runs the private scene-update hook during the manager's update.
void cRunnerAIPrivate::Unk80265858() {
    Unk80265EA4();
}

// The post-movement hook accepts the play-update packet and has no work in retail.
void cRunnerAIPrivate::Unk80265878(const void*) {}

// The opening hook of the runner movement pass has no work in retail.
void cRunnerAIPrivate::Unk8026587C() {}

// Stops a runner who was sent back when the new action takes them on past the base behind them,
// so that they do not finish the trip back first.
void cRunnerAIPrivate::CutOffTurn(cPlayerAction* action, cPlayer* runner) {
    if (action && runner) {
        cPlayerPart58C& movement = *runner;
        int next;
        int following;
        GetNextTwoBases(movement.mTargetBase, &next, &following);
        if (movement.mInt30 >= following) {
            cPlayerAction* current = runner->mActions;
            cMovementGoal4* goal = runner->GetMovement4();
            if (goal && current && current->mSkip) {
                float distance = 0.0f;
                int base = FindNearestBase(goal->GetDestination(), &distance);
                if (base < following &&
                    FlatLengthSquared(Subtract(GetBasePosition(base), runner->GetPosition())) >
                        14400.0f)
                    runner->SetActions(0, 0);
            }
        }
    }
}

// Starts the action a command asks for, or keeps the one the runner's slot already has.
void cRunnerAIPrivate::StartCommandAction(cRunnerCommand* command, cPlayer* runner) {
    cPlayerAction* action = CreateRunnerCommandAction(mScene, runner, command);
    if (action) {
        if (command->mState == RUNASSIGNMENT_LEADOFFRETREAT)
            runner->SetMoveId(0);
        command->mAction = action;
        CutOffTurn(action, runner);
        InstallOwnedAction(action);
    } else {
        command->mAction = mCommands.Get(runner->mSlot)->mAction;
    }
}

// Finds the fielder a throw is going to: the one the fielding code named or, on a throw in from the
// outfield, the infielder waiting to take it. Returns whether there is one.
bool cRunnerAIPrivate::GetThrowReceiver(cPlayer** receiver) {
    cBallActor* ball = mScene->mBall;
    int thrown = ball->mUnk374;
    cPlayer* thrower = ball->mUnk378;
    *receiver = mRunnerAI->mUnk18;
    if (!*receiver && thrown && thrower->IsOutfieldSlot() && !ball->mAttachedPlayer &&
        ball->mUnk38C == 3) {
        for (int i = 2; i <= 5; ++i) {
            cPlayer* infielder = mScene->GetLineupPlayer(4, i);
            if (infielder) {
                cPlayerRunnerWatch& watch = *infielder;
                if (watch.mInt78 || watch.mInt7C) {
                    *receiver = infielder;
                    break;
                }
            }
        }
    }
    return *receiver != 0;
}

// Clears the runner's command and places them at the base for their field slot.
void cRunnerAIPrivate::RestoreRunnerToBase(cPlayer* runner) {
    mCommands.Clear(runner->mSlot);
    cPlayerPart58C& movement = *runner;
    int base = RunnerSlotToBase(runner->mSlot);
    movement.mInt30 = base;
    fn_8025480C(&movement, -1);
    movement.mInt44 = 0;
    SetRunnerTargetBaseAndNotify(&movement, base, 0);
    runner->SetPosition(GetBasePosition(base));
    runner->Unk80242E28(1.0f);
    ClearRunnerList();
}

// Posts the possible play end only when first entering that state.
void cRunnerAIPrivate::NotifyPossiblePlayEnd() {
    if (!(mPlayFlags & 0x40000000u)) {
        mPlayFlags |= 0x40000000u;
        fn_8037893C(&mScene->mSceneEventNode, BASEBALLEVENT_POSSIBLE_PLAY_END, 0, 0, 0);
    }
    mPlayFlags &= ~0x20000000u;
}

// Posts the possible restart when leaving the possible play end state.
void cRunnerAIPrivate::NotifyPossiblePlayRestart() {
    if (mPlayFlags & 0x40000000u) {
        mPlayFlags &= ~0x40000000u;
        fn_8037893C(&mScene->mSceneEventNode, BASEBALLEVENT_POSSIBLE_PLAY_RESTART, 0, 0, 0);
    }
    mPlayFlags |= 0x20000000u;
}

// The scene-update notification has no private runner-side work.
void cRunnerAIPrivate::Unk80265EA4() {}

// Extra time the computer allows for the batter-runner or the runner from first to get to base: more
// the slower they are and the further the base is. None for a user's runner.
float cRunnerAIPrivate::GetComputerAllowance(cPlayer* runner, int base) {
    float allowance = 0.0f;
    if (runner && runner->HasNoController() && (runner->GetSlot() == 9 || runner->GetSlot() == 10)) {
        float skill = runner->GetNormalized(PLAYERATTRIB_SPEED);
        float error = 1.0f - skill;
        float scales[4] = { 0.0f, 0.6f, 1.0f, 1.3f };
        int i = base - runner->Unk8035E318() - 1;
        float scale = scales[Clamp(i, 0, 4)];
        allowance += error * scale;
    }
    return allowance;
}

// cInjuryChecks sits further on (0x80266388..0x80266568), between functions that pass this file's
// path (0x80265A80 and 0x8026A630).

cInjuryChecks::cInjuryChecks() {
    Reset();
}

// Empties the lists; the constructor and the private object's reset call it.
void cInjuryChecks::Reset() {
    Clear();
}

// No runner queued; the phase goes back to 6.
void cInjuryChecks::Clear() {
    for (int i = 0; i < 4; i++) {
        mPastNextBase[i] = 0;
        mMoveLow[i] = 0;
        mMoveHigh[i] = 0;
        mFielderPlay[i] = 0;
    }
    mPhase = 6;
}

void cInjuryChecks::SetPhase(int phase) {
    mPhase = phase;
}

void cInjuryChecks::AddPastNextBase(cPlayer* runner) {
    mPastNextBase[runner->mSlot - 9] = runner;
}

// range is 1 for a move id of 14..16, 0 for 11..13.
void cInjuryChecks::AddMove(cPlayer* runner, int range) {
    int i = runner->mSlot - 9;
    if (range == 1)
        mMoveHigh[i] = runner;
    else
        mMoveLow[i] = runner;
}

void cInjuryChecks::AddFielderPlay(cPlayer* runner) {
    mFielderPlay[runner->mSlot - 9] = runner;
}

// Rolls injuries for each runner queued, with the extra-base check reserved for phase 6.
void cInjuryChecks::Roll() {
    for (int i = 0; i < 4; i++) {
        if (mMoveLow[i])
            mMoveLow[i]->RollFeetFirstSlideInjury();
        if (mMoveHigh[i])
            mMoveHigh[i]->RollHeadFirstSlideInjury();
        if (mFielderPlay[i])
            mFielderPlay[i]->RollFielderPlayInjury();
        if (mPastNextBase[i] && mPhase == 6)
            mPastNextBase[i]->RollBaseRunningInjury();
    }
}

// Queues the runner by its move id; other ids queue nothing.
void cInjuryChecks::AddByMove(cPlayer* runner) {
    switch (runner->mInt5B4) {
    case 14:
    case 15:
    case 16:
        AddMove(runner, 1);
        break;
    case 11:
    case 12:
    case 13:
        AddMove(runner, 0);
        break;
    }
}

// cSteals sits further on (0x80267F34..0x8026878C, partly written), between functions that pass
// this file's path (0x80265A80 and 0x8026A630).

// Clears the batter-runner's record, which Reset leaves alone, and the runners'.
cSteals::cSteals(cScene* scene) : mScene(scene), mAnyBroke(0) {
    mRecords[0].Clear();
    Reset();
}

// Whether the runner's jump delay has run out (or never started).
bool cSteals::IsDelayOver(cPlayer* runner) {
    int i = runner->mSlot - 9;
    return mRecords[i].mDelay.IsDone();
}

// Starts the runner's jump delay; the windup rolls seconds.
void cSteals::StartDelay(cPlayer* runner, float seconds) {
    if (runner) {
        int i = runner->mSlot - 9;
        mRecords[i].mDelay.Start(seconds);
    }
}

// One frame off the runner's jump delay.
void cSteals::UpdateDelay(cPlayer* runner) {
    int i = runner->mSlot - 9;
    mRecords[i].mDelay.Update();
}

// Clears runner i's record, and sets that runner's +0x8EC value back to 1.
void cSteals::ResetRunner(int i) {
    cPlayer* runner = mScene->GetPlayer(i + 9);
    if (runner)
        runner->Unk80242E28(1.0f);
    mRecords[i].Clear();
}

// No runner broke yet; clears the three runners' records (slots 10..12).
void cSteals::Reset() {
    mAnyBroke = 0;
    for (int i = 1; i <= 3; i++)
        ResetRunner(i);
}

// Whether the runner has broken to steal on this pitch.
bool cSteals::IsStealing(cPlayer* runner) {
    return mRecords[runner->mSlot - 9].mRunner != 0;
}

// Closes out runners who broke for the next base and clears steal state for the play.
void cSteals::EndPlay() {
    if (mAnyBroke) {
        for (int i = 1; i <= 3; ++i) {
            cPlayer* runner = mScene->GetPlayer(i + 9);
            if (runner && mRecords[i].mRunner == runner)
                FinishSteal(runner, runner->GetNextBase(true), false);
        }
    }
    Reset();
}

// Drops steal records once the player's movement reports a destination base.
void cSteals::RefreshActiveSteals() {
    int anyBroke = 0;
    for (int i = 1; i <= 3; ++i) {
        cPlayer* runner = mRecords[i].mRunner;
        if (runner) {
            if (runner->Unk80254EA4(1) != -1)
                ResetRunner(i);
            else
                anyBroke = 1;
        }
    }
    mAnyBroke = anyBroke;
}

// Records a new destination for a baserunner during a steal and restores their movement scale.
void cSteals::SetDestination(cPlayer* runner, int base) {
    if (mAnyBroke && runner->mSlot != 9) {
        const float scale = 1.0f;
        runner->Unk80242E28(scale);
        mRecords[runner->mSlot - 9].mUnkC = base;
    }
}

// Marks a runner's break and notifies the scene before storing the runner in the record.
void cSteals::RecordBreak(cPlayer* runner) {
    mAnyBroke = 1;
    mScene->mUnk700->mRunnerAI->SetRunFlag(0);
    NotifyBreak(runner);
    mRecords[runner->mSlot - 9].mRunner = runner;
}

// Ends the runner's steal of base: tells the game's log how it went, and when they are safe and past
// the base they started from, raises the stolen base event. While the catcher is in animation 33 or
// 34 the event is left for the umpire to raise.
void cSteals::FinishSteal(cPlayer* runner, int base, bool safe) {
    if (runner->mSlot != 9) {
        cPlayer* catcher = mScene->GetLineupPlayer(4, 1);
        fn_8008801C(mScene->mUnk6F8->mUnkC->mUnkC, runner, catcher, base, safe);
        if (!mRecords[runner->mSlot - 9].mStolen && safe) {
            cPlayerPart58C& movement = *runner;
            int targetBase = movement.mTargetBase;
            if (targetBase > movement.Unk8035E318()) {
                cStolenBaseEvent event;
                event.Set(base, (unsigned char)catcher->mByte70C, (unsigned char)runner->mByte70C);
                mRecords[runner->mSlot - 9].mStolen = 1;
                cPlayer* player = mScene->mPlayers[1];
                if ((player && IsAnimationCode33(player, 0) == true) ||
                    IsAnimationCode34(player, 0) == true) {
                    lbl_8068BEF0 = event;
                    gUmpireCall34Pending = 1;
                } else {
                    fn_8037893C(&mScene->mSceneEventNode, event.mCode, &event, 0, 0);
                }
            }
        }
    }
}

// Tells the scene, once per pitch, that the runner is trying to steal.
void cSteals::NotifyBreak(cPlayer* runner) {
    int i = runner->mSlot - 9;
    if (!mRecords[i].mNotified) {
        cStealAttemptEvent event(runner, runner->cPlayerPart58C::mInt30);
        fn_8037893C(&mScene->mSceneEventNode, event.mCode, &event, 0, 0);
        mRecords[i].mNotified = 1;
    }
}

// Whether a baserunner whose model has a pose has broken to steal.
bool cSteals::IsStealInProgress(cPlayer* runner) {
    if (!runner || runner->mModelNoPose || runner->mSlot == 9)
        return false;
    return mAnyBroke ? IsStealing(runner) : false;
}

// Updates a breaking runner when no other active steal blocks the next base.
void cSteals::UpdateTrailingSteal(cPlayer* runner) {
    if (runner && IsStealInProgress(runner)) {
        bool blocked = false;
        int i = 1;
        do {
            cPlayer* other = mRecords[i].mRunner;
            if (other && other != runner) {
                cPlayerPart58C& movement = *other;
                int slot = other->mSlot - 9;
                if (movement.mFlag04_2 && mRecords[slot].mUnkC <= movement.Unk8035E318()) {
                    blocked = true;
                    break;
                }
            }
        } while (++i <= 3);
        if (!blocked) {
            cPlayerPart58C& movement = *runner;
            int base = movement.GetNextBase(true);
            FinishSteal(runner, base, !movement.GetFlag04_2());
        }
    }
}

// The runner recorded as stealing to base, or 0 if there is none.
cPlayer* cSteals::GetRunnerStealingTo(int base) {
    return mRecords[BaseToRunnerSlot(base - 1) - 9].mRunner;
}

// The base situation's fallback lead value.
float cRunnerLeadTuning::GetDefault(int situation) {
    return mDefaults[situation];
}

// Restores lead values for the seven fallback situations.
void cRunnerLeadTuning::SetDefaults() {
    mDefaults[0] = 0.0f;
    mDefaults[1] = 0.94f;
    mDefaults[2] = 1.11f;
    mDefaults[3] = 1.21f;
    mDefaults[4] = 0.71f;
    mDefaults[5] = 0.81f;
    mDefaults[6] = 1.08f;
}

// Reads a lead value for a runner slot and kind.
float cRunnerLeadTuning::GetValue(int kind, int slot, unsigned int, int) {
    return mValues[slot - 9][kind];
}

// Clears lead values for the next play, or refreshes a single runner's values.
void cRunnerLeadTuning::ClearValues(int slot) {
    if (slot == -1) {
        for (int i = 0; i < 4; ++i) {
            for (int kind = 0; kind < 4; ++kind)
                mValues[i][kind] = 0.0f;
        }
    } else {
        int i = slot - 9;
        for (int kind = 0; kind < 4; ++kind)
            mValues[i][kind] = 0.0f;
        UpdateValues(slot, mOwner->mScene->GetPlayer(slot));
    }
}

// Recalculates lead values for the currently active baserunners.
void cRunnerLeadTuning::RefreshValues() {
    ClearValues(-1);
    for (int i = 0; i < mOwner->mRunnerCount; ++i) {
        cPlayer* runner = mOwner->mRunners[i];
        if (runner && (unsigned int)(runner->mSlot - 9) <= 3)
            UpdateValues(runner->mSlot, runner);
    }
}

// The lead table starts with the runner values and seven defaults cleared.
cRunnerLeadTuning::cRunnerLeadTuning(cRunnerAIPrivate* owner) {
    mOwner = owner;
    mUnk40 = 0;
    mUnk48 = -1;
    ClearValues(-1);
    memset(mDefaults, 0, sizeof(mDefaults));
}

// cRunAssignments sits further on (0x80269DCC..0x8026A10C, partly written), between the same two
// functions that pass this file's path.

cRunAssignments::cRunAssignments() {
}

// Sets the lead steps the runner in slot started the play with.
void cRunAssignments::SetStartLeadSteps(int slot, int steps) {
    mRunners[slot - 9].mStartLeadSteps = steps;
}

// No assignments, no leads.
void cRunAssignments::Clear() {
    for (int i = 0; i < 4; i++) {
        mRunners[i].mState = RUNASSIGNMENT_NONE;
        mRunners[i].mLeadSteps = 0;
        mRunners[i].mStartLeadSteps = 0;
    }
    mUnk0 = 0;
    mPickoffs = 0;
    mUnk8 = 0;
}

void cRunAssignments::ClearRunner(int i) {
    mRunners[i].mState = RUNASSIGNMENT_NONE;
    mRunners[i].mLeadSteps = 0;
    mRunners[i].mStartLeadSteps = 0;
}

// A new play: no assignments, and each runner's lead so far is where they start.
void cRunAssignments::StartPlay() {
    for (int i = 0; i < 4; i++) {
        mRunners[i].mState = RUNASSIGNMENT_NONE;
        mRunners[i].mStartLeadSteps = mRunners[i].mLeadSteps;
    }
    mUnk0 = 0;
}

// A debug log; empty in this build.
void cRunAssignments::Log(int i, const char* text) {
}

// Accounts for a completed lead step and requests the runner's next assignment.
void cRunAssignments::CompleteLead(cPlayer* runner, int style) {
    int i = runner->mSlot - 9;
    if (style == 3) {
        mRunners[i].mLeadSteps++;
        Log(i, "Completing LEADSTYLE_ADVANCE");
    } else if (style == 5) {
        mRunners[i].mLeadSteps--;
        Log(i, "Completing LEADSTYLE_RETREAT");
    }
    if (style == 2 || style == 6) {
        SetState(runner, RUNASSIGNMENT_STATIONARY);
        Log(i, "Completing LEADSTYLE_RETREAT");
    } else if (style == 4) {
        SetState(runner, RUNASSIGNMENT_LEADOFFSECONDARY);
        Log(i, "Completing LEADSTYLE_RETREAT");
    } else {
        SetState(runner, RUNASSIGNMENT_LEADOFFSTATIONARY);
        Log(i, "Completing LEADSTYLE_RETREAT");
    }
}

// Gives the runner a new state. From no state or a finished lead, a first step off the base or a
// step back towards it also goes to the scene as a lead-off event. Returns whether it did.
bool cRunAssignments::SetState(cPlayer* runner, int state) {
    bool posted = false;
    cRunnerLeadoffEvent event;
    int i = runner->mSlot - 9;
    int current = GetState(runner);
    if (current == 2 || current == 3 || current == 0) {
        if (state == 7 && mRunners[i].mLeadSteps <= 1) {
            Log(i, "SetState RUNASSIGNMENT_LEADOFFADV");
            event.Set(runner, 0);
            posted = true;
        } else if (state == 8 && mRunners[i].mLeadSteps > 0) {
            Log(i, "SetState RUNASSIGNMENT_LEADOFFRET");
            event.Set(runner, 1);
            posted = true;
        }
    } else {
        mRunners[i].mState = state;
    }
    if (posted) {
        mRunners[i].mState = state;
        fn_8037893C(&runner->mScene->mSceneEventNode, event.mCode, &event, 0, 0);
    }
    return posted;
}

int cRunAssignments::GetState(cPlayer* runner) {
    return mRunners[runner->mSlot - 9].mState;
}

int cRunAssignments::GetLeadSteps(cPlayer* runner) {
    return mRunners[runner->mSlot - 9].mLeadSteps;
}

cRunnerUnkA10C::cRunnerUnkA10C() {
}

// Builds the parts of the private object and starts it afresh.
cRunnerAIPrivate::cRunnerAIPrivate(cRunnerAI* owner, cAIManager* manager, cScene* scene)
    : cRunnerFieldContext(scene, this), cBaseSnapshot(scene, this), mLeadTuning(this),
      mSteals(scene), mRunnerTable(scene) {
    mScene = scene;
    mRunnerAI = owner;
    mManager = manager;
    Reset();
}

// Lists the runners on the bases, the batter too once they have put the ball in play or been given
// first. When a pitch has just ended, puts them all at their first lead again.
void cRunnerAIPrivate::BuildRunnerList() {
    ClearRunnerList();
    int first = 10;
    if ((mManager && mManager->mUmpireAI->GetBallPutInPlay()) ||
        mManager->mUmpireAI->GetBatterAwardedFirst())
        first = 9;
    for (int slot = first; slot <= 12; ++slot) {
        cPlayer* runner = mScene->GetPlayer(slot);
        if (runner) {
            cPlayerPart58C& movement = *runner;
            movement.mFlag04_3 = 0;
            runner->Unk80242E28(1.0f);
            mRunners[mRunnerCount] = runner;
            ++mRunnerCount;
        }
    }
    if (mPhase == RUNPHASE_STARTPLAY && mPreviousPhase == RUNPHASE_ENDPITCH) {
        for (int i = 0; i < mRunnerCount; ++i) {
            cPlayer* runner = mRunners[i];
            mRunAssignments.SetState(runner, RUNASSIGNMENT_LEADOFFINITIAL);
            cRunnerCommand* command = mCommands.Get(runner->mSlot);
            if (command)
#line 1307
                command->SetState(RUNASSIGNMENT_LEADOFFINITIAL, __FILE__, __LINE__);
        }
    }
}

// Puts a runner back at their first lead off the base they stand for: after a move to another slot,
// once the batter runs or the ball is dead, when their model isn't shown, or when they are more than
// thirty feet away.
void cRunnerAIPrivate::ResetRunnerOnBase(cPlayer* runner, bool changedSlot) {
    int base = Clamp(RunnerSlotToBase(runner->mSlot), 0, 2);
    bool place = false;
    runner->SetModelNoPose(0);
    cPlayerPart58C& movement = *runner;
    movement.mFlag04_1 = 0;
    if (changedSlot)
        place = true;
    if (mScene->mUnk700->mUnk418 || mScene->mBall->Unk8018AD20())
        place = true;
    if (runner->mModelNoPose || !((cPlayerNode618*)runner->mNodes618[0])->mKindId ||
        Sqrt(GroundDistanceSquared(kBasePositions[base], runner->mPosition)) > 360.0f)
        place = true;
    if (!mScene->mBall->Unk8018AD2C())
        place = false;
    if (place) {
        cRunnerCommand command;
        StartInitialLead(&command, runner);
        StartCommandAction(&command, runner);
    }
}

// Whether the runner should keep going for the next base: they are forced to with two out, or the
// play there leaves them more time than the infield allows.
bool cBaseSnapshot::ShouldKeepAdvance(cPlayer* runner) {
    cPlayerPart58C& movement = *runner;
    bool twoOuts = mOwner->mOuts == 2;
    bool keep = false;
    if (movement.Unk8035E318() == movement.mTargetBase && twoOuts) {
        keep = true;
    } else {
        int next = movement.GetNextBase(true);
        float allowance;
        int unknown;
        fn_802609E8(mOwner, runner, next, &allowance, &unknown);
        float runTime;
        float fieldTime;
        float margin;
        fn_80260D80(mOwner, runner, next, &runTime, &fieldTime, &margin, 0);
        keep = margin > allowance;
    }
    return keep;
}

// Finds a runner in a slot past afterSlot who has base, other than the one in slot. Nobody blocks
// home.
cPlayer* cRunnerAIPrivate::FindRunnerForBase(int slot, int base, int afterSlot) {
    if (base == 3)
        return 0;
    for (int i = 12; i > afterSlot; --i) {
        cPlayer* other = mScene->GetPlayer(i);
        if (other && other->mSlot != 9 && slot != other->mSlot &&
            !IsRunnerExcludedFromBaseSearch(other)) {
            cRunnerCommand* command = mCommands.Get(other->mSlot);
            if (command) {
                if ((command->mState == RUNASSIGNMENT_FLYBALL ||
                     command->mState == RUNASSIGNMENT_TAGUP) &&
                    other->mTargetBase == base &&
                    mScene->mBall->mUnk3F0 - mScene->mBall->mFlightTime > 0.0f)
                    return other;
                if (other->cPlayerPart58C::mInt30 == base)
                    return other;
            }
        }
    }
    return 0;
}

// Sends the runner to the base asked for by the user, unless their play is over. Returns whether
// there was one.
bool cRunnerAIPrivate::StartRequestedAdvance(cPlayer* runner, cRunnerCommand* command) {
    cPlayerPart58C& movement = *runner;
    if (movement.IsOut() || movement.HasScored())
        movement.mInt40 = -1;
    int base = movement.mInt40;
    if (base != -1 && runner) {
        mBaseCache.SetBase(runner->mSlot, base);
        mBaseCache.SetUnk10(runner->mSlot, 0);
        movement.mInt30 = base;
        command->mBase = base;
#line 2066 "/mvp2004/source/common/ai/runner/runneraiprivate.cpp"
        command->SetState(RUNASSIGNMENT_ADVANCE, __FILE__, __LINE__);
        command->mUnk08 = 1;
        if (runner->mSlot == 9 && mManager->mUnk3A4->mUnk28C.Unk801D0368())
            command->mUnk08 = 2;
        return true;
    }
    return false;
}

// How late, in seconds, a runner may be for a base and still try for it.
static inline float GetTryAllowance() {
    return 1.0f;
}

// Works out how far the batter can get on this ball: the last base worth trying for and the last one
// they should make safely.
void cRunnerAIPrivate::UpdateBatterBases() {
    int lastTry = -1;
    int lastSafe = -1;
    int base = 0;
    cPlayer* batter = mScene->GetCurrentBatter();
    do {
        float margins[4] = { 0.0f, 1.0f, 2.5f, 3.0f };
        float fieldTime = 0.0f;
        float runTime = 0.0f;
        float margin = 0.0f;
        fn_80260D80(this, batter, base, &runTime, &fieldTime, &margin, 0);
        if (margin > 0.5f)
            lastSafe = base;
        if (margin <= -GetTryAllowance() - margins[base])
            break;
        lastTry = base;
    } while (++base <= 2);
    mManager->mUnk3A4->mUnkE0.mUnk24 = lastTry;
    mManager->mUnk3A4->mUnkE0.mUnk28 = lastSafe;
}

// Works out where the ball will be fielded: where the fielder on it can catch it, or where it comes
// down when nobody is. Returns whether the defense has a ball to field.
bool cRunnerFieldContext::GetBallFieldingPoint(COORD3* point) {
    if (mFielder->AllowsRunnerFieldingCheck()) {
        mFielder->GetLiveBallCatchPoint(point);
        cPlayer* fielder = mFielder->GetSelectedFielder();
        if (!fielder) {
            cBallActor* ball = mBall;
            float time = ball->GetFirstSelectedEventTime(0) - ball->mFlightTime;
            *point = mBall->Unk8018959C(time);
        } else if (!mScene->IsControllerAssigned(4, -1)) {
            COORD3 predicted;
            float time;
            mFielder->GetPredictedBallControl(&predicted, &time, 1);
            if (time >= 0.0f) {
                float reach = GetScaledRunnerSpeed(fielder, time);
                float distance = FlatLength(predicted);
                if (reach < distance) {
                    float current = point->x * point->x + point->z * point->z;
                    if (distance < current)
                        *point = predicted;
                }
            }
        }
        return true;
    }
    *point = gZeroCoord3;
    return false;
}

// How long the fielder on the ball needs to get to where they field it, which goes to point: none
// from within five yards, and a very long time when nobody is on it.
float cRunnerFieldContext::GetFielderTravelTime(COORD3* point) {
    cPlayer* fielder = mFielder->GetSelectedFielder();
    float time = 10000.0f;
    if (fielder) {
        time = 0.0f;
        GetBallFieldingPoint(point);
        float distance = Sqrt(FlatLengthSquared(Subtract(fielder->mPosition, *point)));
        if (distance > 180.0f)
            time = fn_8024796C(fielder, distance, 0, 4, 1, 0, 0, 0, 0);
    }
    return time;
}

// Whether a fly ball is going to be caught: the fielder on it gets to where it comes down in time.
int cRunnerFieldContext::WillFlyBallBeCaught() {
    int caught = 0;
    cPlayer* fielder = fn_801DC1CC(mFielder, 0, 0);
    if (mFielder->Unk801DC160()) {
        if (fielder)
            caught = mFielder->HasTimelyFielderPrediction(fielder->mInt460);
    } else {
        COORD3 point;
        if (!mScene->IsControllerAssigned(4, -1)) {
            float time;
            mFielder->GetPredictedBallControl(&point, &time, 1);
            cBallActor* ball = mBall;
            float landing = ball->GetFirstSelectedEventTime(0) - ball->mFlightTime;
            bool reaches = true;
            if (fielder) {
                float reach = GetScaledRunnerSpeed(fielder, time) + 144.0f;
                float distance = FlatLength(Subtract(point, fielder->mPosition));
                if (reach < distance) {
                    reaches = false;
                    COORD2 where = {0.18f, 0.08f};
                    Unk80303CA0("Derek says: Please Dump DebugHit if Flyball Caught #2", 4.0f, where.x,
                                where.y);
                }
            }
            if (reaches && landing >= 0.0f && time >= 0.0f && time < landing)
                caught = 1;
        }
        if (mBall->mUnk3F0 > 4.0f) {
            float travel = GetFielderTravelTime(&point);
            if (travel < mBall->mUnk3F0 - mBall->mFlightTime)
                caught = 1;
        }
    }
    return caught;
}

// Which base the ball is about to be at, within 25 feet: where it is being thrown, then where the
// player who has it or takes the throw is, then the ball's own spot. -1 for none.
int cRunnerFieldContext::GetBaseNearBall() {
    cBallActor* ball = mBall;
    if (ball) {
        cPlayer* player = ball->mAttachedPlayer;
        if (!player)
            player = (cPlayer*)ball->mUnk374;
        else
            player = player->mPlayer918;
        float distance;
        if (mBall->mAttachedPlayer) {
            cPlayerAction5Data* data = mBall->mAttachedPlayer->GetAction5Data();
            if (data && data->mUnk28) {
                int base = FindNearestBase(data->GetTarget(), &distance);
                if (distance < 90000.0f)
                    return base;
            }
        }
        if (player) {
            int base = player->GetNearestBase(&distance);
            if (distance < 90000.0f)
                return base;
            COORD3 position = mScene->mBall->mUnk3D0;
            distance = GroundDistanceSquared(position, GetBasePosition(base));
            if (distance < 90000.0f)
                return base;
        }
    }
    return -1;
}

// Who takes a throw at second, and how far they are from it: the second baseman or the shortstop, the
// one the ball is going to, or else the nearer one while the other is more than fifteen feet off.
void cRunnerFieldContext::GetSecondBaseCover(cPlayer** fielder, float* distanceSquared) {
    cPlayer* secondBaseman = mScene->GetPlayer(3);
    cPlayer* shortstop = mScene->GetPlayer(5);
    float shortstopDistance =
        FlatLengthSquared(Subtract(shortstop->mPosition, GetBasePosition(1)));
    float secondBasemanDistance =
        FlatLengthSquared(Subtract(secondBaseman->mPosition, GetBasePosition(1)));
    cBallActor* ball = mScene->mBall;
    cPlayer* receiver = ball->mAttachedPlayer;
    if (!receiver) {
        if (ball->mUnk38C == 3)
            receiver = (cPlayer*)ball->mUnk374;
    } else if (receiver->GetAction5Data()) {
        receiver = receiver->GetAction5Data()->mReceiver;
    }
    if (!receiver) {
        const float far = 32400.0f;
        if (shortstopDistance < secondBasemanDistance && secondBasemanDistance > far)
            receiver = shortstop;
        else if (secondBasemanDistance < shortstopDistance && shortstopDistance > far)
            receiver = secondBaseman;
    }
    if (receiver == shortstop) {
        *distanceSquared = shortstopDistance;
        *fielder = shortstop;
    } else if (receiver == secondBaseman) {
        *distanceSquared = secondBasemanDistance;
        *fielder = secondBaseman;
    } else {
        *distanceSquared = secondBasemanDistance;
        *fielder = secondBaseman;
    }
}

// Notes that the runner in slot was given base for a reason at a time, unless that is what their last
// entry says. The oldest entry goes when all six are used. The test for a runner is the wrong way
// round, so nothing is noted for a slot that has one.
void cRunnerTable::Add(int slot, int reason, float time, int base) {
    cPlayer* runner = mScene->GetPlayer(slot);
    if (!runner) {
        int i = runner->mSlot - 9;
        int count = mCount[i];
        if (i >= 0) {
            if (count && base == mEntries[i][count - 1].mBase &&
                reason == mEntries[i][count - 1].mReason)
                return;
            if (count > 5) {
                for (int j = 1; j < 6; ++j)
                    mEntries[i][j - 1] = mEntries[i][j];
                count = 5;
                mCount[i] = count;
            }
            mEntries[i][count].mBase = base;
            mEntries[i][count].mReason = reason;
            mEntries[i][count].mTime = time;
            mCount[i]++;
        }
    }
}

// Brings a runner back to their base when the user asks for it between pitches. Returns whether they
// did.
bool cRunnerAIPrivate::StartUserRetreat(cRunnerCommand* command) {
    int advanceSelected;
    int retreatSelected;
    int advanceAll;
    int retreatAll;
    if (ReadLeadControls(&advanceSelected, &retreatSelected, &advanceAll, &retreatAll) &&
        (retreatAll || retreatSelected)) {
        cPlayer* runner = command->mRunner;
        cPlayerPart58C& movement = *runner;
        int steps = mRunAssignments.GetLeadSteps(runner);
        int base = movement.Unk8035E318();
        int situation = Unk802665DC(base, steps, 1);
        if (movement.mInt3C != mPickoffBase)
            mBaseCache.SetBase(runner, -1);
#line 3927
        command->SetState(RUNASSIGNMENT_LEADOFFRETREAT, __FILE__, __LINE__);
        command->mUnk08 = 4;
        command->mUnk0 = 3;
        command->mBase = movement.mTargetBase;
        command->SetSpeed(steps);
        command->mUnk20 = situation;
        return true;
    }
    return false;
}

// Whether the runner beats the throw to the option's base by enough: receiver has the ball, or is
// about to, and throws from where they stand. The three times go to the option.
bool cRunnerBaseOptions::IsThrowSlower(Option* option, cPlayer* runner, cPlayer* receiver) {
    bool slower;
    if (option->mBase != -1) {
        cBallActor* ball = mRunner->mScene->mBall;
        float throwTime =
            fn_80189D88(ball, receiver, receiver->mPosition, GetBasePosition(option->mBase), 1320.0f);
        option->mEstimates[1] += throwTime;
        option->mEstimates[0] = mRunner->mScene->mUnk700->mRunnerAI->EstimateRunnerTime(
            mRunner->mSlot, option->mBase);
        option->mEstimates[2] = option->mEstimates[0] - option->mEstimates[1];
        const float allowance = 0.25f;
        slower = option->mEstimates[2] > allowance;
    } else {
        slower = false;
    }
    return slower;
}

// Rules out the bases a throw would beat the runner to, once a fielder is known to be getting the
// ball back. The leading runner and one who is forced keep all theirs.
void cRunnerBaseOptions::ApplyThrowReceiver() {
    cPlayer* receiver = 0;
    if (!mOwner->GetThrowReceiver(&receiver))
        return;
    if (mRunner->Unk80254EA4(0) != -1)
        return;
    if (mRunner == mOwner->mRunnerAI->GetLeadingRunnerBySlot())
        return;
    if (mRunner->cPlayerPart58C::mInt30 > 2 || !receiver)
        return;
    int beaten[3] = { 0 };
    float time = mOwner->EstimateBallTravelTime(receiver);
    for (int i = 0; i < 3; ++i) {
        mOptions[i].mEstimates[1] = time;
        if (mOptions[i].mEnabled == 1 && IsThrowSlower(&mOptions[i], mRunner, receiver)) {
            beaten[i] = 1;
            mOptions[i].Set(0, 4);
        }
    }
}

// Puts the runner at their first lead of the play.
void cRunnerAIPrivate::StartInitialLead(cRunnerCommand* command, cPlayer* runner) {
#line 1629
    command->Clear(runner, __FILE__, __LINE__);
    command->mUnk0 = 1;
#line 1629
    command->SetState(RUNASSIGNMENT_LEADOFFINITIAL, __FILE__, __LINE__);
    command->mBase = runner->mTargetBase;
    mRunAssignments.SetState(runner, RUNASSIGNMENT_LEADOFFINITIAL);
    SetLeadTarget(command, RUNPHASE_PREPITCH, runner->mSlot);
}

// Keeps the runner the user controls: none while nobody plays the batting side, and to begin with the
// one furthest along the bases. While the stick is at rest that runner takes over again once the
// chosen one is out, has scored or has their +0x4 flag 2 set. A runner from first with that flag
// stays chosen as long as the batter is forced to first, unless their animation is code 14 or 19.
void cRunnerAIPrivate::UpdateSelectedRunner() {
    if (mSelectedRunner && !(mSelectedRunner->mSlot >= 9 && mSelectedRunner->mSlot <= 12))
        mSelectedRunner = 0;
    if (mScene->GetControllerSlot(3) != -1) {
        if (mSelectedRunner) {
            float push = ReadControllerValue(mScene->GetControllerSlot(3), 0xC9);
            if (push <= 0.4f) {
                cPlayer* batter = mScene->GetCurrentBatter();
                if (mSelectedRunner->mSlot != 10 || !mSelectedRunner->mFlag04_2 || !batter ||
                    batter->Unk80254EA4(0) || IsAnimationCode14Or19(mSelectedRunner, 0)) {
                    cPlayerPart58C& movement = *mSelectedRunner;
                    if (movement.IsOut() || movement.HasScored() || movement.mFlag04_2 ||
                        mSelectedRunner->mSlot == 13) {
                        if (mRunnerCount > 0)
                            mSelectedRunner = mRunners[mRunnerCount - 1];
                        else
                            mSelectedRunner = 0;
                    }
                }
            }
        } else {
            if (mRunnerCount > 0)
                mSelectedRunner = mRunners[mRunnerCount - 1];
            else
                mSelectedRunner = 0;
        }
    } else {
        mSelectedRunner = 0;
    }
}

// Starts or stops each runner watching the ball, as their command asks. A batter-runner who has put
// the ball in play doesn't watch it within ten feet of home.
void cRunnerAIPrivate::UpdateBallWatch() {
    cUmpireAI* umpire = mManager->mUmpireAI;
    for (int i = 0; i < mRunnerCount; i++) {
        cPlayer* runner = mRunners[i];
        if (runner) {
            cRunnerCommand* command = mCommands.Get(runner->mSlot);
            bool watch = true;
            bool isBatter = runner->mSlot == 9;
            if (isBatter && umpire->HasBallPutInPlayOrAwardedBase()) {
                float distance = DistanceSquaredToBase(runner, 3);
                if (distance < 14400.0f)
                    runner->Unk80249D64(0);
            }
            int mode = command->mUnk34;
            if (mode == 0) {
                runner->Unk80249D64(0);
            } else if (watch && !(mode == 2 && runner->IsModeB0CInRange())) {
                if (mode == 2) {
                    runner->SetSceneBallTransition(0.2f, 1);
                    command->mUnk34 = 2;
                    runner->Unk80249D64(1);
                }
            } else if (command->mUnk34 == 2 && IsCodeSixBallInPlay()) {
                int state = command->GetState();
                if (!isBatter && state != RUNASSIGNMENT_FLYBALL && state != RUNASSIGNMENT_TAGUP &&
                    state != RUNASSIGNMENT_FLYBALLBATTERROUND && state != RUNASSIGNMENT_LINEDRIVE)
                    watch = false;
            }
        }
    }
}

// Where the runner in slot stands for their lead: near their base between pitches, further off as the
// pitcher throws. Zero for the batter-runner and in other phases.
COORD3 cRunnerAIPrivate::GetLeadSpot(int phase, int slot) {
    COORD3 spot = gZeroCoord3;
    if (slot == 10) {
        if (phase == RUNPHASE_PREPITCH || phase == RUNPHASE_ENDPITCH)
            spot = Add(kInitialLeads[0], kBasePositions[0]);
        else if (phase == RUNPHASE_WINDUP || phase == RUNPHASE_PITCHINAIR)
            spot = Add(kSecondaryLeads[0], kBasePositions[0]);
    } else if (slot == 11) {
        if (phase == RUNPHASE_PREPITCH || phase == RUNPHASE_ENDPITCH)
            spot = Add(kInitialLeads[1], kBasePositions[1]);
        else if (phase == RUNPHASE_WINDUP || phase == RUNPHASE_PITCHINAIR)
            spot = Add(kSecondaryLeads[1], kBasePositions[1]);
    } else if (slot == 12) {
        if (phase == RUNPHASE_PREPITCH || phase == RUNPHASE_ENDPITCH)
            spot = Add(kInitialLeads[2], kBasePositions[2]);
        else if (phase == RUNPHASE_WINDUP || phase == RUNPHASE_PITCHINAIR)
            spot = Add(kSecondaryLeads[2], kBasePositions[2]);
    }
    return spot;
}

// Sends the runner in slot to their lead spot, moved toward the next base by each lead step taken and
// by the one the command asks for, at a walk, or faster for a step.
void cRunnerAIPrivate::SetLeadTarget(cRunnerCommand* command, int phase, int slot) {
    const float stepLength = 41.725f;
    COORD3 spot = GetLeadSpot(phase, slot);
    COORD3 direction = gZeroCoord3;
    switch (command->mBase) {
    case 2:
        direction = kThirdToHome;
        break;
    case 1:
        direction = kSecondToThird;
        break;
    case 0:
        direction = kFirstToSecond;
        break;
    }
    int steps = mRunAssignments.GetLeadSteps(command->mRunner);
    float speed = 0.0f;
    if (command->mState == RUNASSIGNMENT_LEADOFFRET) {
        steps--;
        speed = 1.6f;
    } else if (command->mState == RUNASSIGNMENT_LEADOFFADV) {
        steps++;
        speed = 1.6f;
    }
    speed = Max(0.5f, speed);
    command->SetSpeed(speed);
    ScaleBy(direction, stepLength);
    ScaleBy(direction, steps);
    AddTo(spot, direction);
    command->SetTarget(spot);
}

// Runs the runners between pitches: a user retreat first, then the lead controls, a steal and the
// moves already asked for. A runner who sets off starts the live play.
void cRunnerAIPrivate::UpdateLeadOff(cPlayer* runner, cRunnerCommand* command, int unknown) {
    if (!StartUserRetreat(command)) {
        SelectRunnerFromInset();
        fn_8025D738(this, RUNPHASE_PICKOFF);
        SteerLeads(runner);
        fn_8025D4A4(this, RUNPHASE_PICKOFF);
        int base = mBaseCache.GetBase(runner);
        if (mBaseCache.GetUnk10(runner->mSlot) == 1) {
#line 3898
            command->SetState(RUNASSIGNMENT_USERSTOP, __FILE__, __LINE__);
            mRunnerTable.Add(runner->mSlot, RUNREASON_USERSTOP,
                         mScene->mFrameCount * (1.0f / 60.0f), command->mBase);
        } else {
            command->mBase = base;
        }
        fn_8025F474(this, runner, command, unknown);
        if (command->GetState() == RUNASSIGNMENT_ADVANCE ||
            command->GetState() == RUNASSIGNMENT_RETREAT)
            SetPhase(RUNPHASE_BALLINPLAY);
    }
}

// Decides where a runner goes on a ball in play: back to tag up, to the base they are forced to, to
// the one the user picked, or wherever the timing of the play allows.
void cRunnerAIPrivate::UpdateTagUp(cPlayer* runner, cRunnerCommand* command) {
    cPlayerPart58C& movement = *runner;
    int forced = movement.Unk80254EA4(0);
    if (mSteals.mAnyBroke)
        forced = -1;
    int base = movement.mInt34;
    if (base != -1) {
        command->mBase = base;
#line 3130
        command->SetState(RUNASSIGNMENT_RETREAT, __FILE__, __LINE__);
        float runTime = mRunnerAI->EstimateRunnerTime(runner->mSlot, base);
        float fieldTime = GetFieldingEstimate(base);
        cPlayer* fielder;
        if (!IsFielderNearBase(base, &fielder, 57600.0f))
            fieldTime += 1.0f;
        float margin = fieldTime - runTime;
        fn_8025FDA4(this, command, margin);
        mRunnerTable.Add(runner->mSlot, RUNREASON_TAGUP,
                         mScene->mFrameCount * (1.0f / 60.0f), command->mBase);
        return;
    }
    if (forced != -1) {
        if (movement.mInt30 < forced) {
            command->mBase = forced;
            movement.mInt30 = forced;
        } else {
            command->mBase = movement.mInt30;
        }
    }
    if (mSelectedRunner != runner || mBaseCache.GetBase(runner) == -1) {
        if (!mFieldingAI->AllowsRunnerFieldingCheck() && forced == -1) {
#line 3159
            command->SetState(RUNASSIGNMENT_STATIONARY, __FILE__, __LINE__);
            command->mBase = movement.mTargetBase;
        } else {
            fn_8026112C(this, runner, command);
        }
    } else {
        if (mBaseCache.GetBase(runner) != -1)
            command->mBase = mBaseCache.GetBase(runner);
        else if (forced == -1)
            command->mBase = movement.mInt30;
        mRunnerTable.Add(runner->mSlot, RUNREASON_USER,
                         mScene->mFrameCount * (1.0f / 60.0f), command->mBase);
    }
}

// Once every runner has reacted, turns back any runner bound past the one ahead of them, then
// carries out the commands.
void cRunnerAIPrivate::UpdateFollowingRunners(cRunnerCommands* commands, int unknown, int unknown2) {
    if (!mRunAttrib.AnyDelayLeft()) {
        for (int i = 0; i < mRunnerCount; ++i) {
            cPlayer* runner = mRunners[i];
            for (cPlayer* ahead = mRunnerAI->Unk80257DFC(runner, false); ahead;
                 ahead = mRunnerAI->Unk80257DFC(ahead, false)) {
                if (runner && ahead) {
                    cPlayerPart58C& movement = *runner;
                    if (movement.Unk80254984()) {
                        cPlayerPart58C& aheadMovement = *ahead;
                        if (aheadMovement.Unk80254984()) {
                            int base = aheadMovement.mInt30;
                            if (movement.mInt30 > base && mRunnerAI->GetAdvanceBase(runner) >= base) {
                                movement.mInt30 = base;
                                mBaseCache.SetBase(runner, base);
                                cRunnerCommand* command = commands->Get(runner->mSlot);
                                command->mBase = movement.mInt30;
                                fn_8025F474(this, runner, command, unknown);
                            }
                        }
                    }
                }
            }
        }
        fn_80264378(this, commands, unknown2);
    }
}

// Which record is the runner's in slot.
inline int cRunAssignments::GetIndex(int slot) {
    return slot - 9;
}

// The lead of runner i in steps as the play began.
inline int cRunAssignments::GetStartLeadSteps(int i) {
    return mRunners[i].mStartLeadSteps;
}

// The lead of runner i in steps.
inline int cRunAssignments::GetLeadSteps(int i) {
    return mRunners[i].mLeadSteps;
}

// Lets the user pick a runner and move the leads, unless the scene has taken control away. The
// leads can be moved only before the pitch and while it is on its way.
void cRunnerAIPrivate::UpdateUserControl(int phase, cPlayer* runner) {
    if (fn_801A37D8(mScene))
        return;

    bool leads =
        phase == RUNPHASE_PREPITCH || phase == RUNPHASE_WINDUP || phase == RUNPHASE_PITCHINAIR;
    SelectRunnerFromInset();
    fn_8025D738(this, phase);
    if (leads)
        SteerLeads(mSelectedRunner);
    fn_8026A1D8(this, phase, runner);
    fn_8025D4A4(this, phase);
    if (phase != RUNPHASE_PREPITCH)
        AfterRunnerEventUpdate(runner);
}

// The private object's player lookups (0x8026B8C0..0x8026B94C), between functions that pass this
// file's path (0x8026A630 and 0x8026BAD8).

// The player in a field slot, or 0 outside slots 0..12.
cPlayer* cRunnerAIPrivate::GetPlayer(int slot) {
    return mScene->GetPlayer(slot);
}

// The runner one base ahead of the one in slot (slot + 1), or 0 when slot + 1 is not a runner's.
cPlayer* cRunnerAIPrivate::GetRunnerAhead(int slot) {
    int ahead = slot + 1;
    cPlayer* runner = 0;
    if (ahead >= 9 && ahead <= 12)
        runner = mScene->GetPlayer(ahead);
    return runner;
}

// The runner one base behind the one in slot (slot - 1), or 0 when slot - 1 is not a runner's.
cPlayer* cRunnerAIPrivate::GetRunnerBehind(int slot) {
    int behind = slot - 1;
    cPlayer* runner = 0;
    if (behind >= 9 && behind <= 12)
        runner = mScene->GetPlayer(behind);
    return runner;
}

// Takes one runner out of the active list.
void cRunnerAIPrivate::RemoveRunner(cPlayer* runner) {
    Unk8025E55C(runner);
}

// Returns the saved code for this runner, or 0 when none has been assigned.
int cRunnerAIPrivate::GetUnk4C4(cPlayer* runner) {
    return mUnk4C4[runner->mSlot - 9];
}

// Computes the runner's per-play value on its first request and returns whether it was set.
bool cRunnerAIPrivate::HasRunnerPlayValue(cPlayer* runner) {
    if (!runner)
        return false;
    if (!GetUnk4C4(runner))
        fn_8025F89C(this, runner);
    return GetUnk4C4(runner) != 0;
}

// Builds the private field estimates before there are any cached scene actors.
cRunnerFieldContext::cRunnerFieldContext(cScene* scene, cRunnerAIPrivate* owner) {
    mScene = scene;
    mOwner = owner;
    mManager = 0;
    mRunnerAI = 0;
    mFielder = 0;
    mBall = 0;
    ClearFieldingEstimates();
}

// Invalidates each base's estimate and restores the default when fielding checks are disabled.
void cRunnerFieldContext::ClearFieldingEstimates() {
    mCatch.Clear();
    mBaseEstimates[0].mReady = 0;
    mBaseEstimates[1].mReady = 0;
    mBaseEstimates[2].mReady = 0;
    mBaseEstimates[3].mReady = 0;
    if (mFielder && !mFielder->AllowsRunnerFieldingCheck()) {
        mBaseEstimates[0].mTime = 100.0f;
        mBaseEstimates[1].mTime = 100.0f;
        mBaseEstimates[2].mTime = 100.0f;
        mBaseEstimates[3].mTime = 100.0f;
    }
}

// Reuses the fielding-time estimate for a base until the runner AI clears the cache.
float cRunnerFieldContext::GetFieldingEstimate(int base) {
    if (!mFielder || !mFielder->AllowsRunnerFieldingCheck())
        return 100.0f;
    if (!mBaseEstimates[base].mReady) {
        mBaseEstimates[base].mTime = Max(0.0f, ComputeFieldingEstimate(base));
        mBaseEstimates[base].mReady = 1;
    }
    return mBaseEstimates[base].mTime;
}

// Whether the fielder is making a catch with request flag 12.
static inline bool HasFlag12Catch(cPlayer* fielder) {
    cCatchGoal* goal = (cCatchGoal*)fielder->FindAction6Data();
    return goal ? goal->GetFlag12() != 0 : false;
}

// Caches the alternate fielder estimate when the current catch request uses flag 12.
void cRunnerFieldContext::UpdateFieldingEstimateContext() {
    mCatch.mReady = 1;
    if (mScene->mBall->mUnk38C == 3 || !mFielder)
        return;

    cPlayer* selected = mFielder->GetSelectedFielder();
    if (selected && HasFlag12Catch(selected)) {
        fn_801DC988(mFielder, &mCatch.mFielder, &mCatch.mPoint, &mCatch.mTime);
        if (mCatch.mFielder && !HasFlag12Catch(mCatch.mFielder))
            mCatch.mUnk18 = 1;
    }
}

// Takes the current ball and AI pointers from the scene at the start of the play.
void cRunnerFieldContext::RefreshScenePointers() {
    cScene* scene = mScene;
    mBall = scene->mBall;
    mManager = scene->mUnk700;
    mRunnerAI = mManager->mRunnerAI;
    mFielder = mManager->mFielderAI;
}

// Recognizes a deep hit through the minimum speed, distance and travel ratio.
bool cRunnerFieldContext::IsLongHit() {
    cBallActor* ball = mScene->mBall;
    float azimuth;
    float elevation;
    float speed;
    ball->GetLaunchParameters(azimuth, elevation, speed);
    if (speed < 60.0 * 17.6f)
        return false;

    COORD3 position = ball->Unk8018959C(ball->GetFirstSelectedEventTime(0) - ball->mFlightTime);
    float scale = ball->Unk8018CBA4();
    float distance = Sqrt(position.x * position.x + position.y * position.y + position.z * position.z);
    if (distance < 60.0 * 12.0)
        return false;
    float travelRatio = distance / scale;
    const float minimumTravelRatio = 11.0f;
    return travelRatio > minimumTravelRatio;
}

// Estimates flight time from the ball's current speed and horizontal separation.
float cRunnerFieldContext::EstimateBallTravelTime(cPlayer* runner) {
    if (!runner)
        return 0.0f;

    cBallActor* ball = runner->mScene->mBall;
    float speed = Length(ball->Unk80189618(0.0f));
    COORD3 position = runner->mPosition;
    float distance = Sqrt(GroundDistanceSquared(position, ball->mPosition));
    float time = speed > 0.0f ? distance / speed : 0.0f;
    float allowance = 1.0f;
    return time + allowance;
}

// Recognizes an umpire code-six transition while the ball has the expected pose and state.
bool cRunnerFieldContext::IsCodeSixBallInPlay() {
    bool otherCode = mScene->mUnk700->mUmpireAI->GetPlayEndCode() != 6;
    if (otherCode)
        return false;
    cBallActor* ball = mBall;
    return ball && ball->mPoseState == 3 && ball->mUnk38C == 1;
}

// Checks the attached player first, then the player recorded by the throw.
bool cRunnerFieldContext::HasBallHandlerInSlots6To8() {
    cBallActor* ball = mBall;
    if (!ball)
        return false;
    cPlayer* handler = ball->mAttachedPlayer;
    if (!handler) {
        handler = ball->mUnk378;
        if (!handler)
            return false;
    }
    return (unsigned int)handler->mInt460 - 6u <= 2u;
}

// Chooses the fallback lead-tuning entry for the current lead and runner situation.
int cRunnerFieldContext::Unk802665DC(int lead, int runners, int situation) {
    int entry = 6;
    if (situation) {
        if (lead == 1) {
            switch (runners) {
            case 0:
                entry = 4;
                break;
            case 1:
                entry = 5;
                break;
            case 2:
                entry = 6;
                break;
            }
        } else {
            switch (runners) {
            case 0:
                entry = 4;
                break;
            case 1:
                entry = 4;
                break;
            case 2:
                entry = 5;
                break;
            }
        }
    } else if (lead == 1) {
        switch (runners) {
        case 0:
            entry = 2;
            break;
        case 1:
            entry = 3;
            break;
        case 2:
            entry = 6;
            break;
        }
    } else {
        switch (runners) {
        case 0:
            entry = 1;
            break;
        case 1:
            entry = 2;
            break;
        case 2:
            entry = 3;
            break;
        }
    }
    return entry;
}

// The field-context hook at the end of the runner assignment update is empty.
void cRunnerFieldContext::FinishRunnerAssignmentUpdate() {}

// Chooses the runner move for the fielder picked by the distance estimate.
int cRunnerFieldContext::GetRunnerMoveIdForFielder() {
    cPlayer* fielder = 0;
    float estimate;
    GetSecondBaseCover(&fielder, &estimate);
    int move = 12;
    if (fielder->mSlot == 5)
        move = 13;
    return move;
}

// Whether the selected fielder is close enough to the requested base.
bool cRunnerFieldContext::IsFielderNearBase(int base, cPlayer** fielder, float distanceSquared) {
    bool inRange = false;
    *fielder = GetSelectedFielder(0, 0);
    if (*fielder) {
        float fielderDistance = 0.0f;
        if ((*fielder)->GetNearestBase(&fielderDistance) == base)
            inRange = fielderDistance < distanceSquared;
    }
    return inRange;
}

// Whether any active runner's movement base is past the base for their field slot.
bool cRunnerFieldContext::HasRunnerPastSlotBase() {
    bool advanced = false;
    int i = 0;
    do {
        cPlayer* runner = mScene->GetPlayer(i + 9);
        if (runner) {
            cPlayerPart58C& movement = *runner;
            int base = movement.mInt30;
            int slotBase = movement.Unk8035E318();
            advanced = base > slotBase;
            if (advanced)
                break;
        }
    } while (++i < 4);
    return advanced;
}

// Tests whether the ball's horizontal position is in range of the fielding reference point.
bool cRunnerFieldContext::Unk8026774C(const COORD3& position, float distance) {
    return GroundDistanceSquared(position, kMoundPosition) < 144.0f * distance * distance;
}

// Scales the runner's speed for the field estimate, using the default for a missing runner.
float cRunnerFieldContext::GetScaledRunnerSpeed(cPlayer* runner, float scale) {
    float value = 12000.0f;
    if (runner) {
        float speed = runner->Unk80249070();
        value = speed * scale;
    }
    return value;
}

// Gets the fielder already chosen to play the ball, with optional intercept point and time.
cPlayer* cRunnerFieldContext::GetSelectedFielder(COORD3* point, float* time) {
    return fn_801DC1CC(mFielder, point, time);
}

// Reports the base closest to the chosen fielder when within the allowed range.
int cRunnerFieldContext::FindFielderBaseInRange(float distance) {
    int base = -1;
    cPlayer* fielder = GetSelectedFielder(0, 0);
    if (fielder) {
        float distanceSquared;
        int closest = fielder->GetNearestBase(&distanceSquared);
        if (distanceSquared < (144.0f * distance) * distance)
            base = closest;
    }
    return base;
}

// Clears all four groups of the runner table. Both callers supply a time that this reset ignores.
void cRunnerTable::ClearRunnerRecords(float) {
    for (int i = 0; i < 4; ++i) {
        mCount[i] = 0;
        for (int j = 0; j < 6; ++j) {
            mEntries[i][j].mBase = -1;
            mEntries[i][j].mReason = 0;
            mEntries[i][j].mTime = -1.0f;
        }
    }
}

// The post-event hook receives the affected player and has an empty implementation.
void cRunnerAIPrivate::AfterRunnerEventUpdate(cPlayer*) {}

// Drops the active runner list and remembers if the umpire put the ball in play.
void cRunnerAIPrivate::ClearPlay() {
    ResetActiveRunnerCommands();
    ClearRunnerList();
    if (mScene->mUnk700->mUmpireAI->GetBallPutInPlay())
        mPlayFlags |= 0x80000000;
}

// Restores the start-of-play state and refreshes the pointers used by the field estimates.
void cRunnerAIPrivate::StartPlay() {
    ResetActiveRunnerCommands();
    ClearRunnerList();
    if (mScene->mUnk700->mUmpireAI->GetBallPutInPlay())
        mPlayFlags |= 0x80000000;
    mPhase = RUNPHASE_STARTPLAY;
    mSelectedRunner = 0;
    mPlayFlags &= ~0x60000000u;
    mFieldingAI = mManager->mFielderAI;
    RefreshScenePointers();
}

// Sets up the current destination and up to two farther bases for the runner's next command.
cRunnerBaseOptions::cRunnerBaseOptions(cRunnerAIPrivate* owner, cPlayer* runner, cRunnerCommand* command) {
    mOwner = owner;
    for (int i = 0; i < 3; ++i) {
        mOptions[i].Set(1, 0);
        mOptions[i].mUnk08 = 0;
        mOptions[i].mEstimates[0] = -1.0f;
        mOptions[i].mEstimates[1] = -1.0f;
    }

    cPlayerPart58C& movement = *runner;
    int base = movement.mTargetBase;
    if (base < 0)
        base = 0;
    mOptions[2].mBase = base + 2;
    mOptions[0].mBase = base;
    mOptions[1].mBase = base + 1;
    if (mOptions[1].mBase > 3)
        mOptions[1].mBase = 3;
    if (mOptions[2].mBase > 3)
        mOptions[2].mBase = 3;

    if (movement.Unk80254EA4(0) != -1 &&
        (mOptions[0].mBase != 0 || !runner || runner->mSlot != 9)) {
        mOptions[0].Set(0, 7);
    }

    mRunner = runner;
    mCommand = command;
}

// Disables destinations taken by another runner and preserves a controlled return to the current base.
void cRunnerBaseOptions::ExcludeOccupiedBases() {
    cPlayer* behind = mOwner->mRunnerAI->GetRunnerBehind(mRunner, 0);
    bool currentBaseFree = true;
    if (behind) {
        cPlayerPart58C& movement = *behind;
        int currentBase = mOptions[0].mBase;
        float distance;
        if (movement.mTargetBase == currentBase ||
            (currentBase == behind->GetNearestBase(&distance) &&
             !(distance >= 129600.0f) && movement.mInt34 == -1)) {
            currentBaseFree = false;
        }
    }

    if (!currentBaseFree && IsAnimationCode3_4_7Or16(mRunner, 0)) {
        cPlayerPart58C& movement = *mRunner;
        if (movement.mInt3C == mOptions[0].mBase && movement.Unk80254EA4(0) == -1 &&
            mRunner->HasController()) {
            currentBaseFree = true;
        }
    }

    bool nextBaseFree = mOwner->FindRunnerForBase(mRunner->mSlot, mOptions[1].mBase) == 0;
    bool farBaseFree = false;
    if (nextBaseFree && mOptions[1].mBase != mOptions[2].mBase)
        farBaseFree = mOwner->FindRunnerForBase(mRunner->mSlot, mOptions[2].mBase) == 0;

    if (!currentBaseFree) {
        mOptions[0].mEnabled = 0;
        mOptions[0].mState = 1;
    }
    if (!nextBaseFree) {
        mOptions[1].mEnabled = 0;
        mOptions[1].mState = 1;
    }
    if (!farBaseFree || !nextBaseFree) {
        mOptions[2].mEnabled = 0;
        mOptions[2].mState = 1;
    }
}

// Returns the estimate's slot for a base, or -1 when no option covers it.
int cRunnerBaseOptions::FindOption(int base) {
    int result = -1;
    for (int i = 0; i < 3; ++i) {
        if (mOptions[i].mBase == base) {
            result = i;
            break;
        }
    }
    return result;
}

// Gives the second option priority when it is the non-batter's snapshotted destination.
void cRunnerBaseOptions::ApplyBaseSnapshot() {
    Option& next = mOptions[1];
    if (next.mEnabled && mRunner && mRunner->mSlot != 9 &&
        mOwner->cBaseSnapshot::GetBase(mRunner) == mOptions[1].mBase) {
        mOptions[0].mEnabled = 0;
        next.mEnabled = 1;
        mOptions[0].mState = 2;
        next.mState = 2;
    }
}

// Returns the controller-dependent scale used to set a runner's speed when they break.
float cRunnerAIPrivate::GetStealSpeedTuning(cPlayer* runner) {
    const float low = 0.75f;
    const float high = 1.25f;
    if (!runner)
        return InterpolateSceneValue(low, 0.5f, high);
    float scale = runner->BlendControlTuningValues(0x25, 0x24, low, high);
    return scale;
}

// Starts the one-second foul-ball phase after an in-flight pitch, or ends play otherwise.
void cRunnerAIPrivate::SetFoulOrEndPlayPhase(int phase) {
    if (phase == RUNPHASE_PITCHINAIR) {
        mEndPitchDelay.Start(1.0f);
        SetPhase(RUNPHASE_FOULBALL);
    } else {
        SetPhase(RUNPHASE_ENDPLAY);
    }
    cInjuryChecks::SetPhase(phase);
}

// No base chosen for any runner.
inline void cRunnerBaseCache::Clear() {
    for (int i = 0; i < 4; ++i) {
        mBase[i] = -1;
        mUnk10[i] = 0;
    }
}

// The base chosen for a runner, or -1.
inline int cRunnerBaseCache::GetBase(cPlayer* runner) {
    return GetBase(runner->mSlot);
}

inline int cRunnerBaseCache::GetBase(int slot) {
    return mBase[slot - 9];
}

inline void cRunnerBaseCache::SetBase(cPlayer* runner, int base) {
    SetBase(runner->mSlot, base);
}

inline void cRunnerBaseCache::SetUnk10(int slot, int value) {
    mUnk10[slot - 9] = value;
}

inline int cRunnerBaseCache::GetUnk10(int slot) {
    return mUnk10[slot - 9];
}

// Chooses a base for the runner in slot. Pulling the runners behind back to it is switched off.
inline void cRunnerBaseCache::SetBase(int slot, int base) {
    int runner = slot - 9;
    int hold = 0;
    mUnk10[runner] = hold;
    mBase[runner] = base;
    for (int i = 0; i < runner; ++i) {
        if (mBase[i] > mBase[runner] && hold)
            mBase[i] = mBase[runner];
    }
}

// Empties the command of the runner in slot.
inline void cRunnerCommands::Clear(int slot) {
    Get(slot)->Clear(0, __FILE__, __LINE__);
}

// The command of the runner in slot, or 0 when slot is not a runner's.
inline cRunnerCommand* cRunnerCommands::Get(int slot) {
    if (slot >= 9 && slot <= 12)
        return &mRecords[slot - 9];
    return 0;
}
