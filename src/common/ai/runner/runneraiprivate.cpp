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
#include "common/ai/general/gameeventdata.h"
#include "common/ai/physics/ball.h"
#include "common/ai/scenes/sceneprivate.h"
#include "common/ai/umpire/umpireai.h"
#include "common/animation/actiongoal2.h"
#include "common/animation/animationevent.h"
#include "common/animation/catchgoal.h"

#include <string.h>

extern "C" {
void fn_8025F89C(cRunnerAIPrivate* owner, cPlayer* runner);
void fn_80267458(cRunnerFieldContext* context, cPlayer** fielder, float* estimate);
cPlayer* fn_801DC1CC(cFielderAI* fielder, COORD3* point, float* time);
int fn_80267B74(cRunnerFieldContext* context);
void fn_801DC988(cFielderAI* fielder, cPlayer** selected, COORD3* point, float* time);
extern const COORD3 lbl_805DBA34;
extern const COORD3 lbl_8068CDB4;
extern const COORD3 lbl_8068CDC0;
extern const COORD3 lbl_8068CDCC;
extern const COORD3 lbl_8068CDD8;
extern const COORD3 lbl_8068CDF0;
extern const COORD3 lbl_8068CE14;
}

enum {
    BASEBALLEVENT_POSSIBLE_PLAY_END = 0x37,
    BASEBALLEVENT_POSSIBLE_PLAY_RESTART = 0x38
};

// Uses the runner's target base when the action has no explicit base.
extern "C" void ConfigureRunnerAction10Direction(cActionGoalUnk2* goal, cPlayer* runner, int base)
{
    if (base == -1)
        base = runner->mTargetBase;

    COORD3 direction;
    switch (base) {
    case 0:
        direction = lbl_8068CDCC;
        break;
    case 1:
        direction = lbl_8068CDB4;
        break;
    case 2:
        direction = lbl_8068CDF0;
        break;
    default:
        direction = lbl_8068CDF0;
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
        direction = lbl_8068CE14;
        break;
    case 1:
        direction = lbl_8068CDD8;
        break;
    case 2:
        direction = lbl_8068CDC0;
        break;
    default:
        direction = lbl_8068CDF0;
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
    action->mKind = 2;
    fn_8027C728(action);
    fn_80287DB8((cActionGoalUnk2*)action->mPayload, 10);
    command->mUnk34 = 0;
    return action;
}

// Takes a single action to follow the runner's destination base.
extern "C" cPlayerAction* CreateRunnerBaseDirectionAction(cScene*, cPlayer* runner,
                                                          cRunnerCommand* command)
{
    cPlayerAction* action = runner->TakePooledActions(1);
    action->mKind = 2;
    fn_8027C728(action);
    ConfigureRunnerBaseDirection((cActionGoalUnk2*)action->mPayload, runner);
    command->mUnk34 = 2;
    return action;
}

// Keeps the current approach unless there is already an eligible action to follow.
extern "C" cPlayerAction* CreateRunnerFollowupDirectionAction(cScene*, cPlayer* runner,
                                                              cRunnerCommand* command)
{
    cPlayerAction* action = 0;
    if (runner->mActions && !IsAnimationCode3_4_7Or16(runner, 0)) {
        action = runner->TakePooledActions(1);
        action->mKind = 2;
        fn_8027C728(action);
        ConfigureRunnerBaseDirection((cActionGoalUnk2*)action->mPayload, runner);
        command->mUnk34 = 2;
    }
    return action;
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
    mInjuries.Reset();
    mBases.Reset();
    mCommands.Reset(this);
    mBaseCache.Clear();
    mRunAssignments.Clear();
    mLeadTuning.ClearValues(-1);

    mPlayFlags &= 0x07FFFFFFu;
    mPickoffBase = -1;
    mUnk4C0 = 0.0f;
    mRunnerCount = 0;
    mPreviousPhase = 0;
    mPhase = 0;
    mUnk41C = 0;
    mSelectedRunner = 0;
    mUnk464 = 0;
    mUnk4BC = 0;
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
        command->SetState(9, __FILE__, __LINE__);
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
            if (command->mState != 6)
                mCommands.Clear(slot);
            else
                mRunAssignments.SetState(runner, 6);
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
    if (mOwner->mFieldContext.IsCodeSixBallInPlay() && fn_80267B74(&mOwner->mFieldContext))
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
        int slot = runner->mSlot;
        cBallActor* ball = mOwner->mScene->mBall;
        switch (slot) {
        case 11:
        case 10:
            if (ball->mUnk38C == 1 && movement.mTargetBase < nextBase)
                keep = true;
            break;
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
    mRunAssignments.SetState(runner, 3);
    mRunAssignments.CompleteLead(runner, 1);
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
            mMoveLow[i]->RollLowMoveInjury();
        if (mMoveHigh[i])
            mMoveHigh[i]->RollHighMoveInjury();
        if (mFielderPlay[i])
            mFielderPlay[i]->RollFielderPlayInjury();
        if (mPastNextBase[i] && mPhase == 6)
            mPastNextBase[i]->RollPastNextBaseInjury();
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
                Unk80268228(runner, runner->GetNextBase(true), false);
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

// Tells the scene, once per pitch, that the runner is trying to steal.
void cSteals::NotifyBreak(cPlayer* runner) {
    int i = runner->mSlot - 9;
    if (!mRecords[i].mNotified) {
        cStealAttemptEvent event(runner, runner->cPlayerPart58C::mInt30);
        fn_8037893C(&mScene->mSceneEventNode, event.mEvent, &event, 0, 0);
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
            Unk80268228(runner, base, !movement.mFlag04_2);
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
        mRunners[i].mState = 0;
        mRunners[i].mLeadSteps = 0;
        mRunners[i].mStartLeadSteps = 0;
    }
    mUnk0 = 0;
    mPickoffs = 0;
    mUnk8 = 0;
}

void cRunAssignments::ClearRunner(int i) {
    mRunners[i].mState = 0;
    mRunners[i].mLeadSteps = 0;
    mRunners[i].mStartLeadSteps = 0;
}

// A new play: no assignments, and each runner's lead so far is where they start.
void cRunAssignments::StartPlay() {
    for (int i = 0; i < 4; i++) {
        mRunners[i].mState = 0;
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
        SetState(runner, 9);
        Log(i, "Completing LEADSTYLE_RETREAT");
    } else if (style == 4) {
        SetState(runner, 4);
        Log(i, "Completing LEADSTYLE_RETREAT");
    } else {
        SetState(runner, 2);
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
        fn_8037893C(&runner->mScene->mSceneEventNode, event.mEvent, &event, 0, 0);
    }
    return posted;
}

int cRunAssignments::GetState(cPlayer* runner) {
    return mRunners[runner->mSlot - 9].mState;
}

int cRunAssignments::GetLeadSteps(cPlayer* runner) {
    return mRunners[runner->mSlot - 9].mLeadSteps;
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
    mUnk50 = 0;
    mUnk38 = 0;
    mUnk3C = 0;
    mUnk40 = gZeroCoord3;
    mUnk4C = 0.0f;
    mBaseEstimates[3].mReady = 0;
    mBaseEstimates[0].mReady = 0;
    mBaseEstimates[1].mReady = 0;
    mBaseEstimates[2].mReady = 0;
    if (mFielder && !mFielder->AllowsRunnerFieldingCheck()) {
        mBaseEstimates[3].mTime = 100.0f;
        mBaseEstimates[0].mTime = 100.0f;
        mBaseEstimates[1].mTime = 100.0f;
        mBaseEstimates[2].mTime = 100.0f;
    }
}

// Reuses the fielding-time estimate for a base until the runner AI clears the cache.
float cRunnerFieldContext::GetFieldingEstimate(int base) {
    if (!mFielder || !mFielder->AllowsRunnerFieldingCheck())
        return 100.0f;
    if (!mBaseEstimates[base].mReady) {
        float minimum = 0.0f;
        float time = ComputeFieldingEstimate(base);
        mBaseEstimates[base].mTime = time >= minimum ? time : minimum;
        mBaseEstimates[base].mReady = 1;
    }
    return mBaseEstimates[base].mTime;
}

// Caches the alternate fielder estimate when the current catch request uses flag 12.
void cRunnerFieldContext::UpdateFieldingEstimateContext() {
    mUnk38 = 1;
    if (mScene->mBall->mUnk38C == 3 || !mFielder)
        return;

    cPlayer* selected = mFielder->GetSelectedFielder();
    if (!selected)
        return;
    cCatchGoal* catchGoal = (cCatchGoal*)selected->FindAction6Data();
    if (!catchGoal || !catchGoal->HasFlag12())
        return;

    fn_801DC988(mFielder, &mUnk3C, &mUnk40, &mUnk4C);
    if (mUnk3C) {
        cCatchGoal* alternateCatch = (cCatchGoal*)mUnk3C->FindAction6Data();
        if (!alternateCatch || !alternateCatch->HasFlag12())
            mUnk50 = 1;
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
    COORD3 position = ball->Unk80189618(0.0f);
    float speed = Sqrt(position.x * position.x + position.y * position.y + position.z * position.z);
    position = runner->mPosition;
    float distance = Sqrt((position.x - ball->mPosition.x) * (position.x - ball->mPosition.x) +
                          (position.z - ball->mPosition.z) * (position.z - ball->mPosition.z));
    float time = speed > 0.0f ? distance / speed : 0.0f;
    const float allowance = 1.0f;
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
    if (situation) {
        if (lead == 1) {
            switch (runners) {
                case 0:
                    return 4;
                case 1:
                    return 5;
            }
        } else {
            switch (runners) {
                case 0:
                case 1:
                    return 4;
                case 2:
                    return 5;
            }
        }
    } else if (lead == 1) {
        switch (runners) {
            case 0:
                return 2;
            case 1:
                return 3;
        }
    } else {
        switch (runners) {
            case 0:
                return 1;
            case 1:
                return 2;
            case 2:
                return 3;
        }
    }
    return 6;
}

// The field-context hook at the end of the runner assignment update is empty.
void cRunnerFieldContext::FinishRunnerAssignmentUpdate() {}

// Chooses the runner move for the fielder picked by the distance estimate.
int cRunnerFieldContext::GetRunnerMoveIdForFielder() {
    cPlayer* fielder = 0;
    float estimate;
    fn_80267458(this, &fielder, &estimate);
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
    return (position.x - lbl_805DBA34.x) * (position.x - lbl_805DBA34.x) +
           (position.z - lbl_805DBA34.z) * (position.z - lbl_805DBA34.z) <
           (distance * 144.0f) * distance;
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
            mEntries[i][j].mUnk0 = -1;
            mEntries[i][j].mUnk8 = 0;
            mEntries[i][j].mUnk4 = -1.0f;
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
    mFieldContext.RefreshScenePointers();
}

// Sets up the current destination and up to two farther bases for the runner's next command.
cRunnerBaseOptions::cRunnerBaseOptions(cRunnerAIPrivate* owner, cPlayer* runner, cRunnerCommand* command) {
    mOwner = owner;
    for (int i = 0; i < 3; ++i) {
        Option& option = mOptions[i];
        option.mEnabled = 1;
        option.mState = 0;
        option.mUnk08 = 0;
        option.mEstimates[0] = -1.0f;
        option.mEstimates[1] = -1.0f;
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
        mOptions[0].mEnabled = 0;
        mOptions[0].mState = 7;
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
        mOwner->mBases.GetBase(mRunner) == mOptions[1].mBase) {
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
    mInjuries.SetPhase(phase);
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
    Get(slot)->Clear();
}

// The command of the runner in slot, or 0 when slot is not a runner's.
inline cRunnerCommand* cRunnerCommands::Get(int slot) {
    if (slot >= 9 && slot <= 12)
        return &mRecords[slot - 9];
    return 0;
}
