// runneraiprivate.cpp: the runner AI's private side.
// Name: EA's path string "/mvp2004/source/common/ai/runner/runneraiprivate.cpp" (the __FILE__ its
// asserts pass, first at 0x8025D9E0). Built inside runner_all.cpp (the runner folder is one unit).
// Its place there (the object's inner edges are open): cBaseSnapshot (0x8025C960..0x8025CDD8) sits
// just before the private object's constructor (0x8025CDFC), which builds it at +0x9C, and its
// constants follow the runner state names in .rodata (0x805DB110 on), before this file's path;
// where the file starts is not settled. IsValid and the functions that take the bases
// (0x8025CB28, 0x8025CC54, 0x8025CD18) are still unwritten.
#include "common/ai/runner/runneraiprivate.h"

#include <string.h>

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

// No window started, no bases taken.
void cBaseSnapshot::Clear() {
    mTaken = 0;
    mStartTime = -1.0f;
    for (int i = 0; i < 4; i++)
        mBase[i] = -1;
}

// The runner's next base as taken, or -1 with no runner or outside the window (IsValid).
int cBaseSnapshot::GetBase(cPlayer* runner) {
    if (!runner || !IsValid())
        return -1;
    return mBase[runner->mSlot - 9];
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
    Unk8025E804();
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

// Whether a baserunner whose model has a pose has broken to steal.
bool cSteals::IsStealInProgress(cPlayer* runner) {
    if (!runner || runner->mModelNoPose || runner->mSlot == 9)
        return false;
    return mAnyBroke ? IsStealing(runner) : false;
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
    mUnk4 = 0;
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
