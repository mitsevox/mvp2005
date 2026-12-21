// The public baserunning AI, built inside runner_all.cpp. Retail passes
// "/mvp2004/source/common/ai/runner/runnerai.cpp" at 0x802587BC, 0x802588D4 and 0x8025900C.
// The candidate text starts at the destructor at 0x80256F9C and reaches the runattrib.cpp
// routines at 0x80259E3C. The internal file edges are still open.
#include "common/ai/runner/runnerai.h"

#include "common/ai/fielder/fielderai.h"
#include "common/ai/physics/ball.h"
#include "common/ai/general/gameeventdata.h"
#include "common/ai/batter/batterai.h"
#include "common/ai/runner/runneraiprivate.h"
#include "common/ai/scenes/scene.h"
#include "common/ai/team/offstrategymgr.h"
#include "common/ai/umpire/umpireai.h"
#include "common/animation/chooser.h"
#include "common/animation/movegoal.h"
#include "common/animation/movementgoal.h"
#include "gamelib/gamelib.h"
#include "gc/exception/basepositions.h"

extern "C" {
void InstallOwnedAction(cPlayerAction* action);
float fn_801DBFA8(cFielderAI* fielder, int base);
cMovementRequest* fn_8027C67C(cPlayerAction* action);
cMoveGoal* fn_8028B260(cMoveGoal* goal, int side, const COORD3* point);
cMovementRequest* fn_802A2DC0(cMovementRequest* goal, float seconds);
void fn_8025480C(cPlayerPart58C* movement, int base);
extern float lbl_8061E4D4;
extern int* lbl_8061B9C4;
extern const COORD3 lbl_8068CDCC;
extern const COORD3 lbl_8068CE08;
extern const COORD3 lbl_805DBA04[4];
}

// The squared distance between a and b on the ground (x and z).
static inline float GroundDistanceSquared(const COORD3& a, const COORD3& b) {
    return (a.x - b.x) * (a.x - b.x) + (a.z - b.z) * (a.z - b.z);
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
                if (mPrivate->mBaseCache.GetUnk10(runner->mSlot) != 0)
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
            if (mPrivate->mBaseCache.GetBase(runner) != -1)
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
                    float runnerTime = EstimateRunnerTime(9, 0);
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

inline void cPlayerAction::SetUnk38(int value) {
    fn_8027C67C(this)->mUnk38 = value;
    GetMovement()->mUnk38 = value;
}

inline cMoveGoal* cPlayerAction::SetDugoutGoal(int side) {
    mKind = 10;
    fn_8027C728(this);
    fn_8028B260((cMoveGoal*)mPayload, side, 0);
    return (cMoveGoal*)mPayload;
}

// Queues the way off the field for a runner whose play is over: to their team's dugout, then
// out of the scene's hands.
void cRunnerAI::SetDugoutExit(cPlayer* runner, cPlayerAction* action) {
    cMoveGoal* goal = action->SetDugoutGoal(runner->mInt708);
    if (HasRunnerTrackingBase() && runner->mScene->mMode != 3)
        goal->EnableFlag26();
    action->SetUnk38(1);
    action = action->mNext;
    action->mKind = 3;
    fn_8027C728(action);
}

// Releases eligible runners from manual control and moves selection to the leading runner.
void cRunnerAI::ReleaseRunnerControl(cPlayer* runner) {
    if (GetScene()->GetControllerSlot(3) != -1) {
        cBallActor* ball = GetScene()->mBall;
        cPlayerPart58C& movement = *runner;
        if (movement.mFlag04_2 || movement.IsOut() ||
            ((!ball || ball->mUnk38C != 1 || ball->mPoseState != 3) && runner->HasScored())) {
            mPrivate->Unk8025E55C(runner);
            cRunnerAIPrivate* state = mPrivate;
            if (state->mSelectedRunner == runner)
                state->mSelectedRunner = GetLeadingRunnerBySlot();
        }
    }
}

// Carries a runner forced out near second through the bag, then off the field.
int cRunnerAI::RunPastSecondForOut(cPlayer* runner, int) {
    bool running = IsAnimationCode14Or19(runner, 0);
    if (!running && runner->mActions && runner->mActions->GetMoveGoal())
        running = IsBaseMove(runner->mActions->GetMoveGoal()->GetMode());
    if (running) {
        if (runner->mFlag04_2) {
            cPlayerAction* actions = runner->TakePooledActions(2);
            SetDugoutExit(runner, actions);
            runner->AppendActions(actions, 0);
        }
    } else {
        int move = mPrivate->mFieldContext.GetRunnerMoveIdForFielder();
        if (GetScene()->GetControllerSlot(3) != -1)
            move = 11;
        cPlayerPart58C& movement = *runner;
        movement.SetMoveId(move);
        cPlayerAction* actions;
        if (movement.mFlag04_2)
            actions = runner->TakePooledActions(4);
        else
            actions = runner->TakePooledActions(2);
        cPlayerAction* action = actions;
        action->mKind = 10;
        fn_8027C728(action);
        cMoveGoal* goal = (cMoveGoal*)action->mPayload;
        goal->SetBase(1);
        goal->mUnk38 = 4;
        fn_8027A898(goal, lbl_8068CDCC);
        goal->SetRunningMode(move);

        action = action->mNext;
        action->mKind = 9;
        fn_8027C728(action);
        cMovementRequest* wait = fn_802A2DC0((cMovementRequest*)action->mPayload, 0.2f);
        wait->mUnk38 = 1;
        fn_8027A898(wait, lbl_8068CDCC);

        action = action->mNext;
        if (movement.mFlag04_2)
            SetDugoutExit(runner, action);
        InstallOwnedAction(actions);
        ReleaseRunnerControl(runner);
    }
    return 1;
}

// Takes a runner out of the play: past the base first when the play carries them there, then to
// the dugout.
void cRunnerAI::RemoveRunnerFromPlay(cPlayer* runner, int reason) {
    if (!runner || runner->mModelNoPose)
        return;
    cPlayerPart58C& movement = *runner;
    if (movement.mFlag04_1)
        return;
    movement.mFlag04_1 = 1;
    bool stand = false;
    bool pastFirst = false;
    mPrivate->Unk8025E55C(runner);
    bool pastSecond = false;
    if (!movement.HasScored() && !movement.IsOut() && reason != 6) {
        int base = movement.mInt30;
        if (base == -1 && runner->mSlot == 9)
            base = 3;
        stand = false;
        if (DistanceSquaredToBase(runner, base) < 90000.0f)
            stand = reason == 4;
        pastFirst = false;
        if (!stand && runner->mSlot == 9 && reason == 4 && movement.mTargetBase == -1 &&
            movement.mInt30 == 0)
            pastFirst = !movement.IsBatterAnimationAtHome();
        pastSecond = IsFirstRunnerNearSecondForOut(runner, reason);
    }

    cPlayerAction* actions;
    if (stand) {
        actions = runner->TakePooledActions(3);
        actions->mKind = 9;
        fn_8027C728(actions);
        fn_802A2DC0((cMovementRequest*)actions->mPayload, 0.2f)->mUnk38 = 1;
        SetDugoutExit(runner, actions->mNext);
        runner->AppendActions(actions, 0);
        return;
    }

    cPlayerAction* action;
    if (pastFirst) {
        actions = runner->TakePooledActions(4);
        actions->mKind = 10;
        fn_8027C728(actions);
        cMoveGoal* goal = (cMoveGoal*)actions->mPayload;
        COORD3 point = Add(GetBasePosition(0), Scale(Scale(lbl_8068CE08, 10.0f), 12.0f));
        goal->SetDestination(point);
        fn_8027A898(goal, lbl_8068CE08);
        goal->mUnk38 = 1;

        action = actions->mNext;
        action->mKind = 9;
        fn_8027C728(action);
        cMovementRequest* wait = fn_802A2DC0((cMovementRequest*)action->mPayload, 0.2f);
        fn_8027A898(wait, lbl_8068CE08);
        wait->mUnk38 = 1;
        action = action->mNext;
    } else if (pastSecond) {
        RunPastSecondForOut(runner, reason);
        return;
    } else if (reason == 1) {
        actions = runner->TakePooledActions(3);
        actions->mKind = 10;
        fn_8027C728(actions);
        action = actions->mNext;
    } else {
        actions = runner->TakePooledActions(2);
        action = actions;
    }
    SetDugoutExit(runner, action);
    InstallOwnedAction(actions);
    ReleaseRunnerControl(runner);
}

// Finds the runner behind this one, falling back to lower occupied slots when allowed.
cPlayer* cRunnerAI::GetRunnerBehind(cPlayer* runner, int adjacentOnly) {
    int slot = runner->mSlot;
    if (!runner || (unsigned int)slot < 9)
        return 0;

    cPlayer* behind;
    if (adjacentOnly) {
        behind = mPrivate->GetRunnerBehind(slot);
    } else {
        behind = mPrivate->GetRunnerBehind(slot);
        while (!behind || !((cPlayerPart58C&)*behind).Unk80254984()) {
            --slot;
            if (slot >= 9 && slot <= 12)
                behind = GetScene()->GetPlayer(slot);
            else
                break;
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
            if (slot >= 9 && slot <= 12)
                next = GetScene()->GetPlayer(slot);
            else
                break;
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
    mPrivate->mRunAssignments.mPickoffs = 0;
    mPrivate->SetPhase(RUNPHASE_WINDUP);
    mPrivate->RollStealDelays();
}

// The pitcher has released the ball.
void cRunnerAI::StartPitchInAir(const COORD3&) {
    mPrivate->SetPhase(RUNPHASE_PITCHINAIR);
}

// Settles the runners' phase once the pitch is over: live when a runner went or the batter is
// running, the end of the pitch otherwise.
void cRunnerAI::OnEvent8017B5F4(int event) {
    if (!GetScene())
        return;
    if (GetScene()->GetControllerSlot(3) != -1 && mManager->mUmpireAI->GetBatterAwardedFirst())
        return;
    if (HasStealStarted() || event) {
        if (GetScene()->mUnk700->mUmpireAI->GetDecisionPhase() == 2)
            mPrivate->SetPhase(RUNPHASE_BALLINPLAY);
        else
            mPrivate->SetPhase(RUNPHASE_BALLINPLAY);
    } else if (mManager->GetBatterRunning() || mPrivate->mFieldContext.HasRunnerPastSlotBase()) {
        mPrivate->SetPhase(RUNPHASE_BALLINPLAY);
    } else if (!mManager->mUmpireAI->GetBatterAwardedFirst()) {
        mPrivate->SetPhase(RUNPHASE_ENDPITCH);
    } else {
        mPrivate->SetPhase(RUNPHASE_BALLINPLAY);
    }
}

// Reinitializes the runner at its current base after a runner event.
void cRunnerAI::ResetRunnerOnBase(cPlayer* runner) {
    mPrivate->ResetRunnerOnBase(runner, true);
}

// Adds the batter when scene rules allow it and keeps play live for a steal already underway.
void cRunnerAI::OnBatterRunDecision(int finishPlay, int) {
    if (fn_801A6DB8(GetScene())->mEnableBatterProgression) {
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

// Winds the runners down when the play ends. A foul ball (code 5) sends them back to the bases
// they started from.
void cRunnerAI::EndPlay(int code) {
    if (mPrivate->mPhase == RUNPHASE_ENDPITCH)
        return;
    if (code == 5) {
        if (fn_801A6DB8(GetScene())->mUnk14) {
            mPrivate->SetPhase(RUNPHASE_FOULBALL);
        } else {
            for (int slot = 9; slot <= 12; ++slot) {
                cPlayer* runner = GetScene()->GetPlayer(slot);
                if (runner) {
                    int base = RunnerSlotToBase(runner->mSlot);
                    SetRunnerTargetBaseAndNotify(runner, base, 0);
                }
            }
        }
    } else if (code == 3) {
        mPrivate->ResetActiveRunnerCommands();
    } else {
        mPrivate->SetPhase(RUNPHASE_ENDPLAY);
        SetRunFlag(0);
    }
    mPrivate->SetFoulOrEndPlayPhase(code);
    mPrivate->mSteals.Reset();
}

// Sends the batter to first on a dropped third strike, when first is open or two are out.
void cRunnerAI::OnPitchBounce() {
    cAIManager* manager = mManager;
    if (manager->mUnk3A4->mUnk28C.Unk801D0294() &&
        manager->mUnk8.mStrikesBeforePitch == *lbl_8061B9C4 - 1) {
        bool firstTaken = GetScene()->GetPlayer(kSlotRunnerFirst) != 0;
        if (!firstTaken || GetScene()->mUnk6F8->mRoster->mState.mOuts == 2) {
            mPrivate->SetPhase(RUNPHASE_BALLINPLAY);
            mPrivate->AddCurrentBatter();
        }
    }
}

// Starts the runners on a batted ball: new reaction times, and a fresh decision for each runner
// who was already on the move.
void cRunnerAI::OnBallPutInPlay() {
    if (!GetScene()->mBall->Unk8018AD20())
        mPrivate->mRunAssignments.Clear();
    mPrivate->mBases.Start();
    if (fn_801A6DB8(GetScene())->mUnk14) {
        if (GetScene()->GetControllerSlot(3) == -1)
            mPrivate->mBaseCache.Clear();
        mPrivate->mRunAttrib.Roll(GetScene());
        mPrivate->mSteals.Reset();
        for (int i = 0; i < mPrivate->GetRunnerCount(); ++i) {
            cPlayer* runner = mPrivate->GetRunner(i);
            if (runner->mSlot != 9) {
                runner->Unk80242E28(1.0f);
                if (mPrivate->mSteals.IsStealInProgress(runner) ||
                    runner->IsPastSlotBase()) {
                    if (mPrivate->mCommands.Get(runner->mSlot))
                        mPrivate->mCommands.Clear(runner->mSlot);
                }
            }
        }
        if (GetScene()->mBall->Unk8018AD2C()) {
            mPrivate->SetPhase(RUNPHASE_BALLINPLAY);
            mPrivate->AddCurrentBatter();
        } else {
            mPrivate->SetPhase(RUNPHASE_ENDPITCH);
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
    mPrivate->mRunAssignments.mPickoffs = 0;
}

// Restarts the running AI and restores the default lead values for a new play.
void cRunnerAI::Restart() {
    Reset();
    mPrivate->Restart();
    mPrivate->SetPhase(RUNPHASE_STARTPLAY);
    mPrivate->mLeadTuning.SetDefaults();
}

// Readies every runner for the next pitch.
void cRunnerAI::StartOfPlay() {
    mPrivate->mRunAttrib.Reset();
    mUnk14 = 0;
    mUnk20 = -1;
    mUnk18 = 0;
    for (int slot = 9; slot <= 12; ++slot) {
        cPlayer* runner = GetScene()->GetPlayer(slot);
        if (runner) {
            if (runner->mSlot == 9)
                runner->ClearPooledPlayerActions();
            cPlayerPart58C& movement = *runner;
            movement.mInt44 = 0;
            fn_8025480C(&movement, -1);
            movement.SetFlag04_1(0);
            movement.ClearRunTimers();
        }
    }
    mPrivate->Restart();
    mUnk8 = 0;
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
        int next = target + 1;
        if (base <= target)
            next = target;
        return next;
    }
    if (difference < 0)
        base = target;
    return base;
}

// Rolls whether a runner leaning off the base breaks for the next one as the pitcher throws over.
// The runners' own base choices are dropped when nobody goes, or when the runner ahead is in the
// way.
int cRunnerAI::RollBreakOnPickoff(cPlayer* runner, int leaning) {
    int breaks = 0;
    if (!leaning) {
        mPrivate->mBaseCache.Clear();
    } else {
#line 1101 "/mvp2004/source/common/ai/runner/runnerai.cpp"
        int roll = RandomInt(GetScene()->mRandom, 100, __FILE__, __LINE__);
        if (GetScene()->GetControllerSlot(3) == -1) {
            cRunnerAIPrivate* state = mPrivate;
            if (roll > 1) {
                state->mBaseCache.Clear();
                mManager->mOffStrategy->ClearStrategy();
            } else {
                breaks = 1;
            }
        } else {
            cRunnerAIPrivate* state = mPrivate;
            if (roll > 25) {
                state->mBaseCache.Clear();
            } else {
                breaks = 1;
                int ahead = runner->mSlot + 1;
                if (ahead <= 12 && GetScene()->GetPlayer(ahead))
                    mPrivate->mBaseCache.Clear();
            }
        }
    }
    return breaks;
}

// Plays out a pickoff throw at a runner. The longer the lead, the likelier the runner is caught
// off the base; the delay before they react is timed against the throw. safe rules that out.
void cRunnerAI::PlayPickoff(cPlayer* runner, int safe, int leaning) {
    mPrivate->SetPhase(RUNPHASE_PICKOFF);
    int caught = 0;
    int alertOdds = 0;
#line 1141
    int alertRoll = RandomInt(GetScene()->mRandom, 100, __FILE__, __LINE__);
    int caughtRoll = RandomInt(GetScene()->mRandom, 100, __FILE__, __LINE__);
    int caughtOdds = 0;
    int steps = mPrivate->mRunAssignments.GetLeadSteps(runner);
    float delay = 0.0f;
    switch (steps) {
    case 0:
        if (leaning)
            caughtOdds = 8;
        break;
    case 1:
        caughtOdds = leaning ? 3 : 12;
        alertOdds = 60;
        break;
    case 2:
        alertOdds = 101;
        caughtOdds = leaning ? 20 : 6;
        break;
    }
    if (runner->HasNoController()) {
        float scale = 0.2f;
        caughtOdds = (int)(caughtOdds * scale);
    }
    if (caughtRoll < caughtOdds && !safe)
        caught = 1;
    if (alertRoll < alertOdds || caught)
        mPrivate->mRunAssignments.mUnk0 = 1;

    cPlayerPart58C& movement = *runner;
    int situation = mPrivate->mFieldContext.Unk802665DC(movement.Unk8035E318(), steps,
                                                       mPrivate->mRunAssignments.mUnk0);
    float runnerTime = mPrivate->mLeadTuning.GetDefault(situation);
    float throwTime = fn_801DBFA8(mManager->mFielderAI, mPrivate->mPickoffBase);
    if (caught) {
        if (RollBreakOnPickoff(runner, leaning)) {
            mPrivate->SetPhase(RUNPHASE_PICKOFF);
            mPrivate->mRunAttrib.RollLate(GetScene());
            mPrivate->SetPhase(RUNPHASE_BALLINPLAY);
            return;
        }
        delay = runner->BlendTuningValues(-0.08f, 0.92f, 0x46);
    } else {
        delay = runner->BlendTuningValues(0.25f, -0.75f, 0x47);
    }
    delay += throwTime - runnerTime;
    SceneGameOptions* options = GetScene()->mUnk6F8->mGameOptions;
    if (delay < 0.0f || (options && !options->mUnk10))
        delay = 0.0f;
    mPrivate->mPickoffDelay.Start(delay);
    mPrivate->mRunAssignments.CountPickoff();
}

// The pitcher throws over to a base. After one throw this plate appearance the runner there is
// ready for it.
void cRunnerAI::OnPickoffThrow(const cPickoffThrowEvent* event) {
    if (mManager->mUmpireAI->GetDecisionPhase() != 1)
        return;
    mPrivate->mPickoffBase = event->mBase;
    int slot = BaseToRunnerSlot(mPrivate->mPickoffBase);
    cPlayer* runner = mPrivate->GetPlayer(slot);
    if (!runner || mPrivate->mRunAssignments.GetPickoffs() > 1) {
        if (runner)
            PlayPickoff(runner, 1, 0);
        mPrivate->SetPhase(RUNPHASE_PICKOFF);
        mPrivate->mBaseCache.Clear();
    } else {
        int base = mPrivate->mBaseCache.GetBase(runner);
        cPlayerPart58C& movement = *runner;
        PlayPickoff(runner, 0, base > movement.Unk8035E318());
        mPrivate->mSelectedRunner = runner;
    }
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

// Turns a CPU runner around in a rundown: the nearest runner between bases, once the fielder with
// the ball is within 25 feet and running the same way. One chance in four.
void cRunnerAI::TurnRundownRunner() {
    if (GetScene()->GetControllerSlot(3) == -1) {
        cPlayer* fielder = GetScene()->mBall->mAttachedPlayer;
        if (fielder) {
            cPlayer* closest = 0;
            cPlayer* runner = GetLeadingRunnerBySlot();
            float closestDistance = 2073600.0f;
            for (; runner; runner = GetRunnerBehind(runner, 0)) {
                if (runner->mFlag04_3) {
                    float distance = GroundDistanceSquared(runner->mPosition, fielder->mPosition);
                    if (distance < closestDistance) {
                        closestDistance = distance;
                        closest = runner;
                    }
                }
            }
            const float range = 25.0f;
            if (fielder && closest && closestDistance < (range * 12.0f) * (range * 12.0f)) {
                COORD3 fielderHeading = fielder->GetHeadingVector();
                COORD3 runnerHeading = closest->GetHeadingVector();
                if (DotProduct(fielderHeading, runnerHeading) >= 0.0f) {
#line 1471
                    if (GetScene()->RandomFloat(1.0f, __FILE__, __LINE__) < 0.25f) {
                        int current;
                        int next;
                        GetBasePair(closest, &current, &next);
                        cPlayerPart58C& movement = *closest;
                        if (movement.mInt30 == current) {
                            mPrivate->mBaseCache.SetBase(closest->mSlot, next);
                            movement.mInt30 = next;
                        } else {
                            mPrivate->mBaseCache.SetBase(closest->mSlot, current);
                            movement.mInt30 = current;
                        }
                    }
                }
            }
        }
    }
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
                RunPastSecondForOut(runner, reason);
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
                movement.SetTargetBase(movement.Unk8035E318(), 0);
            }
            int target = runner->mTargetBase;
            if (target > RunnerSlotToBase(runner->mSlot) + 1)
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

// Updates the plan of a runner who has got to a base: whether they go on, and what the runners
// behind them may now do.
void cRunnerAI::OnRunnerAtBase(cPlayer* runner, int base) {
    cPlayerPart58C& movement = *runner;
    if (movement.mFlag04_2 || GetScene()->mMode || base == -1 ||
        mManager->mUmpireAI->GetPlayEndCode() == 5)
        return;
    int slot = runner->mSlot;
    mPrivate->mLeadTuning.ClearValues(slot);
    if (runner->mSlot == 9)
        mManager->mUnk3A4->mUnkE0.mUnk30 = base;
    if (!movement.HasRunnerAheadForBase(base)) {
        movement.SetFlag04_3(0);
        if (GetScene()->GetControllerSlot(3) != -1) {
            if (mPrivate->mBaseCache.GetBase(slot) == base)
                mPrivate->mBaseCache.SetBase(slot, base);
            bool special = ((cPlayerNode618*)runner->mNodes618[0])->mKindId == 0x998C3D11;
            if (movement.mInt30 < base && !special && movement.mInt34 == -1 &&
                !mPrivate->mFieldContext.IsCodeSixBallInPlay()) {
                movement.mInt30 = base;
                mPrivate->mBaseCache.SetBase(slot, base);
            }
        }
    }
    if (movement.mInt5B4 == 18) {
        bool there = false;
        if (runner->mActions) {
            cMoveGoal* goal = runner->mActions->GetMoveGoal();
            if (goal && goal->GetMode() == 9)
                there = true;
        } else if (movement.mTargetBase == base) {
            there = true;
        }
        if (there && mPrivate->mCommands.Get(runner->mSlot))
            mPrivate->mCommands.Clear(runner->mSlot);
    }
    mPrivate->mInjuries.AddByMove(runner);
    if (movement.mInt30 < base) {
        if (base != 3 || movement.mTargetBase != -1)
            movement.mTargetBase = base - 1;
    } else {
        runner->SetTargetBase(base, 1);
    }
    mPrivate->mSteals.SetDestination(runner, base);
    if (base == 3 && movement.mInt34 == -1 && !movement.IsOut() && !movement.HasScored())
        movement.mInt44 = 1;
    if (runner->HasNoController() == 1) {
        cOffStrategyMgr* strategy = GetScene()->mUnk700->mOffStrategy;
        if (strategy->HasStrategyFlag(1) && runner->Unk8035E318() == 0)
            mPrivate->mBaseCache.SetBase(10, -1);
        else if (strategy->HasStrategyFlag(2) && runner->Unk8035E318() == 1)
            mPrivate->mBaseCache.SetBase(11, -1);
    }
    mUnk20 = base;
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
    float distance = Length(Subtract(position, GetBasePosition(*current)));
    const float baseScale = 1.0f / 1080.0f;
    *progress = distance * baseScale;
    return true;
}

// Seconds the runner in a slot needs to reach a base, 0 when there is no throw to beat. With the
// pitcher holding the ball and a runner led off, the lead decides it.
float cRunnerAI::EstimateRunnerTime(int slot, int base) {
    cPlayer* runner = mPrivate->GetPlayer(slot);
    if (!runner)
        return 0.0f;
    cPlayerPart58C& movement = *runner;
    if (movement.HasScored() || movement.IsOut() || movement.mFlag04_2 ||
        (movement.mFloat08 != 0.0f && base == movement.mInt3C))
        return 0.0f;
    cPlayer* holder = GetScene()->mBall->mAttachedPlayer;
    float time;
    if (holder && holder->mInt460 == 0 && mPrivate->mPhase == RUNPHASE_PREPITCH) {
        if (mPrivate->mRunAssignments.GetLeadSteps(runner) <= 0 ||
            mPrivate->mRunAssignments.GetPickoffs() > 1)
            return 0.0f;
        time = -1.0f;
        int steps = mPrivate->mRunAssignments.GetLeadSteps(runner);
        int situation = mPrivate->mFieldContext.Unk802665DC(base, steps, 1);
        time = mPrivate->mLeadTuning.GetDefault(situation);
        if (time < 0.0f) {
            mPrivate->mLeadTuning.SetDefaults();
            time = mPrivate->mLeadTuning.GetDefault(situation);
        }
    } else {
        time = mPrivate->mLeadTuning.GetValue(base, slot, (unsigned int)runner, 0);
    }
    return time;
}

// The runner closest to a base among those heading there. A runner fewer bases along wins over a
// closer one.
cPlayer* cRunnerAI::FindClosestRunnerToBase(int base) {
    cPlayer* closest = 0;
    float closestDistance = 12000.0f;
    for (int slot = 9; slot <= 12; ++slot) {
        cPlayer* runner = mPrivate->GetPlayer(slot);
        if (runner) {
            cPlayerPart58C& movement = *runner;
            if (movement.mInt30 == base) {
                bool better = false;
                float distance = Length(Subtract(runner->mPosition, lbl_805DBA04[base]));
                if (!closest) {
                    better = true;
                } else if (movement.mTargetBase == closest->mTargetBase) {
                    if (distance < closestDistance)
                        better = true;
                } else if (movement.mTargetBase < closest->mTargetBase) {
                    better = true;
                }
                if (better) {
                    closest = runner;
                    closestDistance = distance;
                }
            }
        }
    }
    return closest;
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
            cRunnerCommand* command = mPrivate->mCommands.Get(runner->mSlot);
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
            !(DistanceSquaredToBase(runner, 1) >= 291600.0f) && mPrivate->mUnk464 != 2) {
            eligible = reason == 4;
        }
    }
    return eligible;
}

// Reconciles the occupied bases when the umpire updates the out state.
void cRunnerAI::SetRunOutState(int state) {
    for (int slot = 10; slot <= 12; ++slot) {
        cPlayer* runner = GetScene()->GetPlayer(slot);
        int base = RunnerSlotToBase(slot);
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
        Get(slot)->Clear();
    }
}
