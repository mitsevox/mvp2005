// The public baserunning AI, built inside runner_all.cpp. Retail passes
// "/mvp2004/source/common/ai/runner/runnerai.cpp" at 0x802587BC, 0x802588D4 and 0x8025900C.
// The candidate text starts at the destructor at 0x80256F9C and reaches the runattrib.cpp
// routines at 0x80259E3C. The internal file edges are still open.
#include "common/ai/runner/runnerai.h"

#include "common/ai/fielder/fielderai.h"
#include "common/ai/physics/ball.h"
#include "common/ai/runner/runneraiprivate.h"
#include "common/ai/umpire/umpireai.h"
#include "common/animation/chooser.h"
#include "gamelib/gamelib.h"

namespace {

struct cRunnerSceneRules {
    char mPad0[0x18];
    int mHandleBatterRunDecision; // 0x18
};

}

extern "C" {
const cRunnerSceneRules* fn_801A6DB8(cScene* scene);
int fn_8027D390(cPlayerAction* firstAction, float* time, COORD3* position, COORD3* secondPosition, float* heading);
int fn_802574DC(cRunnerAI* owner, cPlayer* runner, int reason);
int fn_8035E630(cRunnerBaseCache* cache, cPlayer* runner);
int fn_8035E69C(cRunnerBaseCache* cache, int slot);
void fn_8025480C(cPlayerPart58C* movement, int base);
float fn_8014E40C(cPlayer* runner, int base);
float fn_80259A74(cRunnerAI* owner, int runnerSlot, int base);
extern float lbl_8061E4D4;
}

// Releases the private state allocated for this runner AI.
cRunnerAI::~cRunnerAI() {
    delete mPrivate;
}

// Builds the manager's runner AI with its own private state for this scene.
cRunnerAI::cRunnerAI(cAIManager* manager, cScene* scene) {
    mPrivate = new ((cMemHeap*)0) cRunnerAIPrivate(this, manager, scene);
    mManager = manager;
    Reset();
}

// Restores the public runner state before delegating to the private play reset.
void cRunnerAI::Reset() {
    mUnk1C = 0;
    mUnkC = 0;
    mUnk14 = 0;
    mUnk18 = 0;
    mUnk20 = -1;
    mUnk8 = 1;
    mPrivate->Reset();
    mUnk1C = 0;
}

// The scene that owns this baserunning AI.
cScene* cRunnerAI::GetScene() {
    return mPrivate->mScene;
}

// Carries the scene manager's update to its private runner hook.
void cRunnerAI::Unk802570E0() {
    mPrivate->Unk80265858();
}

// Updates the runner state and the current runners' movement.
void cRunnerAI::UpdateRunners() {
    mPrivate->Unk802649B4();
    mPrivate->Unk80265A80();
}

// Records the run flag and reconciles the runners already breaking to steal.
void cRunnerAI::SetRunFlag(int flag) {
    if (mPrivate->mFieldContext.IsCodeSixBallInPlay())
        mUnkC = 0;
    else
        mUnkC = flag;

    if (flag && HasStealStarted()) {
        for (int slot = 12; slot > 9; --slot) {
            cPlayer* runner = GetScene()->GetPlayer(slot);
            mPrivate->mSteals.UpdateTrailingSteal(runner);
            if (runner) {
                cPlayerPart58C& movement = *runner;
                movement.CanTrackBase();
                int target = movement.mTargetBase;
                if (target > movement.Unk8035E318())
                    mPrivate->mRunAssignments.ClearRunner(runner->mSlot - 9);
            }
        }
        mPrivate->mSteals.Reset();
    }
}

// Starts a fresh play phase for the baserunning AI.
void cRunnerAI::Update() {
    mPrivate->StartPlay();
}

// Removes every runner's current lead and assignment.
void cRunnerAI::ClearAssignments() {
    mPrivate->mRunAssignments.Clear();
}

// Selects the leading runner by field slot, with the live batter-runner as the last choice.
cPlayer* cRunnerAI::GetLeadingRunnerBySlot() {
    cPlayer* runner = GetScene()->GetPlayer(12);
    if (runner)
        return runner;
    runner = GetScene()->GetPlayer(11);
    if (runner)
        return runner;
    runner = GetScene()->GetPlayer(10);
    if (runner)
        return runner;
    runner = GetScene()->GetCurrentBatter();
    if (runner && runner->mSlot == 9)
        return runner;
    return 0;
}

// Whether the controlled runner has a pending cache entry during a live pitch or play.
bool cRunnerAI::HasLivePlayCacheFlag(cPlayer* runner) {
    if (GetScene()->GetControllerSlot(3) != -1) {
        int phase = mPrivate->mPhase;
        bool live = false;
        if (phase == RUNPHASE_BALLINPLAY || phase == RUNPHASE_WINDUP ||
            phase == RUNPHASE_PITCHINAIR || phase == RUNPHASE_PICKOFF)
            live = true;
        if (live) {
            cPlayerPart58C& movement = *runner;
            if (movement.CanTrackBase()) {
                if (fn_8035E69C(&mPrivate->mBaseCache, runner->mSlot) != 0)
                    return true;
            }
        }
    }
    return false;
}

// Whether the controlled runner is eligible and has a recorded base.
bool cRunnerAI::HasRunnerBaseCacheEntry(cPlayer* runner) {
    if (GetScene()->GetControllerSlot(3) != -1) {
        cPlayerPart58C& movement = *runner;
        if (movement.CanTrackBase()) {
            if (fn_8035E630(&mPrivate->mBaseCache, runner) != -1)
                return true;
        }
    }
    return false;
}

// Whether any runner can track a base before the third out.
bool cRunnerAI::HasRunnerTrackingBase() {
    if (GetScene()->mUnk6F8->mRoster->mState.mOuts == 3)
        return false;
    bool found = false;
    for (cPlayer* runner = GetLeadingRunnerBySlot(); runner;
         runner = GetRunnerBehind(runner, 0)) {
        cPlayerPart58C& movement = *runner;
        if (movement.CanTrackBase()) {
            found = true;
            break;
        }
    }
    return found;
}

// Whether a runner is available for a new base command in this half-inning.
bool cRunnerAI::HasRunnerAvailableForBaseCommand() {
    if (GetScene()->mUnk6F8->mRoster->mState.mOuts == 3)
        return false;
    bool found = false;
    for (cPlayer* runner = GetLeadingRunnerBySlot(); runner;
         runner = GetRunnerBehind(runner, 0)) {
        cPlayerPart58C& movement = *runner;
        if (movement.Unk80254B60()) {
            found = true;
            break;
        }
    }
    return found;
}

// Whether any runner meets the movement eligibility check before the third out.
bool cRunnerAI::HasRunnerEligibleForBasePlay() {
    if (GetScene()->mUnk6F8->mRoster->mState.mOuts == 3)
        return false;
    bool found = false;
    for (cPlayer* runner = GetLeadingRunnerBySlot(); runner;
         runner = GetRunnerBehind(runner, 0)) {
        cPlayerPart58C& movement = *runner;
        if (movement.Unk80254984()) {
            found = true;
            break;
        }
    }
    return found;
}

// Allows the boosted run speed when the fielding estimate threatens the batter at first base.
bool cRunnerAI::ShouldBoostBatterRunner() {
    bool boosted = false;
    if (mManager->mFielderAI->AllowsRunnerFieldingCheck()) {
        cPlayer* batter = GetScene()->GetCurrentBatter();
        if (batter && batter->mTargetBase == -1) {
            cBallActor* ball = GetScene()->mBall;
            if (ball && ball->mUnk38C == 1 && !ball->Unk8018B648()) {
                cPlayer* fielder = mPrivate->mFieldContext.GetSelectedFielder(0, 0);
                if (fielder && fielder->IsOutfieldSlot()) {
                    float runnerTime = fn_80259A74(this, 9, 0);
                    float fieldingTime = mPrivate->mFieldContext.GetFieldingEstimate(0);
                    if (runnerTime + lbl_8061E4D4 > fieldingTime) {
                        boosted = true;
                        Unk80303CA0("Runner Boosted!", 8.0f, 0.4f, 0.05f);
                    }
                }
            }
        }
    }
    return boosted;
}

// The runner currently selected for baserunning control.
cPlayer* cRunnerAI::GetSelectedRunner() {
    return mPrivate->GetSelectedRunner();
}

// Releases eligible runners from manual control and moves selection to the leading runner.
void cRunnerAI::ReleaseRunnerControl(cPlayer* runner) {
    if (GetScene()->GetControllerSlot(3) != -1) {
        cBallActor* ball = GetScene()->mBall;
        cPlayerPart58C& movement = *runner;
        if (movement.mFlag04_2 || movement.mInt44 == 2 ||
            ((!ball || ball->mUnk38C != 1 || ball->mPoseState != 3) && movement.mInt44 == 1)) {
            mPrivate->Unk8025E55C(runner);
            cRunnerAIPrivate* state = mPrivate;
            if (state->mSelectedRunner == runner)
                state->mSelectedRunner = GetLeadingRunnerBySlot();
        }
    }
}

// Finds the runner behind this one, falling back to lower occupied slots when allowed.
cPlayer* cRunnerAI::GetRunnerBehind(cPlayer* runner, int adjacentOnly) {
    if (!runner || (unsigned int)runner->mSlot < 9)
        return 0;

    int slot = runner->mSlot;
    cPlayer* behind;
    if (adjacentOnly) {
        behind = mPrivate->GetRunnerBehind(slot);
    } else {
        behind = mPrivate->GetRunnerBehind(slot);
        while (!behind || !behind->cPlayerPart58C::Unk80254984()) {
            --slot;
            if ((unsigned int)(slot - 9) > 3)
                break;
            behind = GetScene()->GetPlayer(slot);
        }
    }
    if (behind && behind->mSlot == 9 && !behind->cPlayerPart58C::Unk80254984())
        behind = 0;
    return behind;
}

// Gets the next runner in play order, with a field-slot fallback when tracking gives no runner.
cPlayer* cRunnerAI::Unk80257DFC(cPlayer* runner, bool trackedOnly) {
    int slot = runner->mSlot;
    if ((unsigned int)(slot - 9) > 2)
        return 0;

    cPlayer* next;
    if (trackedOnly) {
        next = mPrivate->GetRunnerAhead(slot);
    } else {
        next = mPrivate->GetRunnerAhead(slot);
        while (!next) {
            ++slot;
            if ((unsigned int)(slot - 9) > 3)
                break;
            next = GetScene()->GetPlayer(slot);
        }
    }
    return next;
}

// Finds the first current runner whose movement lookup selects the requested base.
cPlayer* cRunnerAI::FindRunnerForMovementBase(int base) {
    if (base < 0)
        return 0;
    int slot = 9;
    do {
        cPlayer* runner = GetScene()->GetPlayer(slot);
        if (runner && runner->Unk80254EA4(0) == base)
            return runner;
    } while (++slot <= 12);
    return 0;
}

// Rolls the steal delays as the pitcher starts the windup.
void cRunnerAI::StartWindup() {
    mPrivate->mRunAssignments.mUnk4 = 0;
    mPrivate->SetPhase(RUNPHASE_WINDUP);
    mPrivate->RollStealDelays();
}

// The pitcher has released the ball.
void cRunnerAI::StartPitchInAir(const COORD3&) {
    mPrivate->SetPhase(RUNPHASE_PITCHINAIR);
}

// Reinitializes the runner at its current base after a runner event.
void cRunnerAI::ResetRunnerOnBase(cPlayer* runner) {
    mPrivate->ResetRunnerOnBase(runner, true);
}

// Adds the batter when scene rules allow it and keeps play live for a steal already underway.
void cRunnerAI::OnBatterRunDecision(int finishPlay, int) {
    if (fn_801A6DB8(GetScene())->mHandleBatterRunDecision) {
        mPrivate->AddCurrentBatter();
        mPrivate->mSteals.RefreshActiveSteals();
        if (!finishPlay && HasStealStarted()) {
            mPrivate->SetPhase(RUNPHASE_BALLINPLAY);
        } else {
            mPrivate->SetPhase(RUNPHASE_ENDPLAY);
            mPrivate->ResetActiveRunnerCommands();
            if (GetScene()->mMode == 3)
                RemoveRunnerFromPlay(GetScene()->mPlayers[9], 0);
        }
    }
}

// Enters live play and includes the batter in the runners being tracked.
void cRunnerAI::StartBatterRunning() {
    mPrivate->SetPhase(RUNPHASE_BALLINPLAY);
    mPrivate->AddCurrentBatter();
}

// Clears the assignment word that also goes to zero when the windup starts.
void cRunnerAI::ClearWindupAssignment() {
    mPrivate->mRunAssignments.mUnk4 = 0;
}

// Restarts the running AI and restores the default lead values for a new play.
void cRunnerAI::Restart() {
    Reset();
    mPrivate->Restart();
    mPrivate->SetPhase(RUNPHASE_STARTPLAY);
    mPrivate->mLeadTuning.SetDefaults();
}

// Reinitializes the players who are occupying the bases.
void cRunnerAI::ResetRunnersOnBase() {
    mPrivate->ResetRunnersOnBase();
}

// Bounds the runner's base lookup to the target or the next base after it.
int cRunnerAI::GetAdvanceBase(cPlayer* runner) {
    cPlayerPart58C& movement = *runner;
    int target = movement.mTargetBase;
    int base = movement.mInt30;
    int difference = base - target;
    if (difference > 1) {
        if (base > target)
            return target + 1;
    } else if (difference >= 0) {
        return base;
    }
    return target;
}

// Whether the pitch was interrupted by a pickoff.
bool cRunnerAI::IsPickoff(cPlayer*) {
    return mPrivate->mPhase == RUNPHASE_PICKOFF;
}

// Takes the runner out of the private object's active runner list.
void cRunnerAI::RemoveRunner(cPlayer* runner, cPlayer*, int) {
    mPrivate->RemoveRunner(runner);
}

// The scene's notification alongside the pitcher reset has no runner-side work.
void cRunnerAI::Unk80258E64() {}

// Keeps the player supplied by the fielder for this stage of play.
void cRunnerAI::SetReferencePlayer(cPlayer* player) {
    mUnk18 = player;
}

// Changes the runner phase when the ball goes into play.
void cRunnerAI::StartBallInPlay() {
    mPrivate->SetPhase(RUNPHASE_BALLINPLAY);
}

// Forgets the fielder's reference player and its companion word.
void cRunnerAI::ClearReferencePlayer() {
    mUnk14 = 0;
    mUnk18 = 0;
}

// Checks the first-base runner against the fielding estimate before requesting the runner's out movement.
void cRunnerAI::CheckFirstRunnerForOut() {
    cPlayer* runner = GetScene()->mPlayers[10];
    if (runner && runner->Unk80254984()) {
        int reason = 1;
        if (runner->Unk80254EA4(0) == 1)
            reason = 4;
        if (IsFirstRunnerNearSecondForOut(runner, reason)) {
            float time = 0.0f;
            fn_8027D390(runner->GetFirstAction(), &time, 0, 0, 0);
            float estimate = mPrivate->mFieldContext.GetFieldingEstimate(1);
            if (time + 0.2f > estimate)
                fn_802574DC(this, runner, reason);
        }
    }
}

// The movement notification has no runner-side work.
void cRunnerAI::Unk802591CC(const void*) {}

// Ends the play unless it is already at the end of a pitch.
void cRunnerAI::EndPlay() {
    if (mPrivate->mPhase != RUNPHASE_ENDPITCH)
        mPrivate->SetPhase(RUNPHASE_ENDPLAY);
}

// Finishes the occupied bases and rolls injuries after the umpire ends the play.
void cRunnerAI::FinishPlay() {
    if (mPrivate->mPhase != RUNPHASE_ENDPITCH)
        mPrivate->SetPhase(RUNPHASE_ENDPLAY);

    for (int slot = 12; slot >= 9; --slot) {
        cPlayer* runner = GetScene()->GetPlayer(slot);
        if (runner) {
            if (mManager->mUmpireAI->GetPlayEndCode() == 5) {
                cPlayerPart58C& movement = *runner;
                fn_80255314(&movement, movement.Unk8035E318(), 0);
            }
            int target = runner->mTargetBase;
            if (target > Unk8014E310(runner->mSlot) + 1)
                mPrivate->mInjuries.AddPastNextBase(runner);
        }
    }
    mPrivate->mInjuries.Roll();
}

// Finishes steals and clears the runners and their rolled delays for the completed play.
void cRunnerAI::ClearPlay() {
    mPrivate->mSteals.EndPlay();
    mPrivate->ClearPlay();
    mPrivate->mRunAttrib.Reset();
}

// Whether any runner has broken to steal on this pitch.
int cRunnerAI::HasStealStarted() {
    return mPrivate->mSteals.mAnyBroke;
}

// The current phase of the baserunning play.
int cRunnerAI::GetPhase() {
    return mPrivate->mPhase;
}

// Queues the runner for an injury check requested by the fielding AI.
void cRunnerAI::AddFielderPlayInjury(cPlayer* runner) {
    mPrivate->mInjuries.AddFielderPlay(runner);
}

// Finds the runner's base and its successor. An unset base pairs home with first.
void cRunnerAI::GetBasePair(cPlayer* runner, int* current, int* next) {
    *current = runner->mTargetBase;
    if (*current == -1) {
        *current = 3;
        *next = 0;
    } else {
        *next = *current + 1;
    }
    if (*next > 2)
        *next = 3;
}

// Reports distance from the current base anchor in nominal base-path lengths.
bool cRunnerAI::GetBaseProgress(int slot, float* progress, int* current, int* next) {
    cPlayer* runner = mPrivate->GetPlayer(slot);
    if (!runner || runner->mFlag04_2) {
        *progress = 0.0f;
        *current = -1;
        *next = -1;
        return false;
    }

    GetBasePair(runner, current, next);
    const COORD3& position = runner->mPosition;
    COORD3 base = Unk8014E388(*current);
    COORD3 offset;
    offset.x = position.x - base.x;
    offset.y = position.y - base.y;
    offset.z = position.z - base.z;
    float distance = Sqrt(offset.x * offset.x + offset.y * offset.y + offset.z * offset.z);
    float baseScale = 1.0f / 1080.0f;
    *progress = distance * baseScale;
    return true;
}

// How many lead-off steps the runner has completed.
int cRunnerAI::GetLeadSteps(cPlayer* runner) {
    return mPrivate->mRunAssignments.GetLeadSteps(runner);
}

// Whether this runner has broken to steal on the current pitch.
bool cRunnerAI::IsStealInProgress(cPlayer* runner) {
    return mPrivate->mSteals.IsStealInProgress(runner);
}

// The runner stealing to the requested base, or 0 when none is recorded.
cPlayer* cRunnerAI::GetRunnerStealingTo(int base) {
    return mPrivate->mSteals.GetRunnerStealingTo(base);
}

// Seconds from the current play until this runner can start moving.
float cRunnerAI::GetRunDelay(cPlayer* runner) {
    float seconds = mPrivate->mRunAttrib.GetValue(0, runner, -1);
    return seconds;
}

// Refreshes lead values for the runners in play.
void cRunnerAI::RefreshLeadTuning() {
    mPrivate->mLeadTuning.RefreshValues();
}

// Restores a runner to the base identified by its current slot.
void cRunnerAI::RestoreRunnerToBase(cPlayer* runner) {
    mPrivate->RestoreRunnerToBase(runner);
}

// Clears the batter-runner's move for the umpire, with a model-kind exception.
void cRunnerAI::ClearBatterMove(cPlayer* runner, int) {
    if (runner->mSlot == 9 && ((cPlayerNode618*)runner->mNodes618[0])->mKindId != 0x1463E9BA)
        runner->SetMoveId(0);
}

// Completes the runner's lead and requests a fielding reset for nonzero styles.
void cRunnerAI::CompleteLead(cPlayer* runner, int style) {
    mPrivate->CompleteLeadCommand(runner, style);
    if (style != 0)
        mManager->mFielderAI->ResetInactiveFieldingState();
}

// Ends the active play for each occupied baserunning slot, from third back to the batter.
void cRunnerAI::RemoveRunnersFromPlay() {
    for (int slot = 12; slot >= 9; --slot) {
        cPlayer* runner = GetScene()->GetPlayer(slot);
        if (runner)
            RemoveRunnerFromPlay(runner, 0);
    }
}

// Checks the outstanding base command of a runner whose two movement bases agree.
bool cRunnerAI::HasBaseCommand(cPlayer* runner) {
    bool queued = false;
    if (runner) {
        const cPlayerPart58C& movement = *runner;
        if (movement.mTargetBase == movement.mInt30) {
            cRunnerCommand* command = fn_8035E8CC(&mPrivate->mCommands, runner->mSlot);
            if (command && command->mUnk0 != 3) {
                if (command->mUnk20 == 2)
                    queued = true;
                else if (command->mUnk20 == 3)
                    queued = true;
            }
        }
    }
    return queued;
}

// Checks whether the runner from first qualifies for the out handling near second.
bool cRunnerAI::IsFirstRunnerNearSecondForOut(cPlayer* runner, int reason) {
    bool eligible = false;
    if (runner->mSlot == 10) {
        cPlayerPart58C& movement = *runner;
        if (movement.mTargetBase == 0 && movement.mInt30 == 1 &&
            !(fn_8014E40C(runner, 1) >= 291600.0f) && mPrivate->mUnk464 != 2) {
            eligible = reason == 4;
        }
    }
    return eligible;
}

// Reconciles the occupied bases when the umpire updates the out state.
void cRunnerAI::SetRunOutState(int state) {
    for (int slot = 10; slot <= 12; ++slot) {
        cPlayer* runner = GetScene()->GetPlayer(slot);
        int base = Unk8014E310(slot);
        if (runner) {
            cPlayerPart58C& movement = *runner;
            int running = movement.mFlag04_2;
            if (!running) {
                if (movement.mInt3C == base) {
                    fn_8025480C(&movement, -1);
                } else {
                    fn_8025480C(&movement, base);
                    if (movement.mInt44 == 1)
                        movement.mInt44 = running;
                }
            }
        }
    }
    mUnk8 = state;
}

// Starts each baserunning slot with an empty movement command.
void cRunnerCommands::Reset(cRunnerAIPrivate* owner) {
    mOwner = owner;
    for (int slot = 9; slot <= 12; ++slot) {
        cRunnerCommand* command = fn_8035E8CC(this, slot);
        command->mUnk08 = 4;
        command->mBase = -1;
        command->mState = 0;
        command->mAction = 0;
        command->mUnk20 = 6;
        command->mUnk1C = -1.0f;
        command->mUnk18 = -1.0f;
        command->mUnk24 = 0;
        command->mTarget = gZeroCoord3;
        command->mUnk34 = 0;
        command->mRunner = 0;
        command->mUnk0 = 0;
    }
}
