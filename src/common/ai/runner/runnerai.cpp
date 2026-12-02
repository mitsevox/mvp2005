// The public baserunning AI, built inside runner_all.cpp. Retail passes
// "/mvp2004/source/common/ai/runner/runnerai.cpp" at 0x802587BC, 0x802588D4 and 0x8025900C.
// The candidate text starts at the destructor at 0x80256F9C and reaches the runattrib.cpp
// routines at 0x80259E3C. The internal file edges are still open.
#include "common/ai/runner/runnerai.h"

#include "common/ai/runner/runneraiprivate.h"

// The scene that owns this baserunning AI.
cScene* cRunnerAI::GetScene() {
    return mPrivate->mScene;
}

// Updates the runner state and the current runners' movement.
void cRunnerAI::UpdateRunners() {
    mPrivate->Unk802649B4();
    mPrivate->Unk80265A80();
}

// Starts a fresh play phase for the baserunning AI.
void cRunnerAI::Update() {
    mPrivate->Unk8026BA30();
}

// Removes every runner's current lead and assignment.
void cRunnerAI::ClearAssignments() {
    mPrivate->mRunAssignments.Clear();
}

// The runner currently selected for baserunning control.
cPlayer* cRunnerAI::GetSelectedRunner() {
    return mPrivate->GetSelectedRunner();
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

// Clears the assignment word that also goes to zero when the windup starts.
void cRunnerAI::ClearWindupAssignment() {
    mPrivate->mRunAssignments.mUnk4 = 0;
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

// Changes the runner phase when the ball goes into play.
void cRunnerAI::StartBallInPlay() {
    mPrivate->SetPhase(RUNPHASE_BALLINPLAY);
}

// Ends the play unless it is already at the end of a pitch.
void cRunnerAI::EndPlay() {
    if (mPrivate->mPhase != RUNPHASE_ENDPITCH)
        mPrivate->SetPhase(RUNPHASE_ENDPLAY);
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

// Restores a runner to the base identified by its current slot.
void cRunnerAI::RestoreRunnerToBase(cPlayer* runner) {
    mPrivate->RestoreRunnerToBase(runner);
}
