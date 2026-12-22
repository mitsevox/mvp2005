// liveplayenum.cpp: chooses the play the fielders make (EA's
// /mvp2004/source/common/ai/fielder/liveplayenum.cpp, first named at 0x80207B00). Its edges are not
// in the binary.
#include "common/ai/fielder/liveplayenum.h"
#include "common/ai/fielder/fielderaiprivate.h"
#include "common/ai/player/player.h"
#include "common/ai/runner/runnerai.h"

extern "C" void fn_80205A5C(FielderPlaySelection* selection, int mode);
extern "C" int fn_802110F8(FielderPlaySelection* selection, int mode, cPlayer* runner, int base);
extern "C" int fn_80254BEC(cPlayerPart58C& runner);

// Uses the shared play evaluation for a half-inning with no outs.
void FielderPlaySelection::EvaluateNoOutsPlay(int mode)
{
    fn_80205A5C(this, mode);
}

// Returns the saved slot in the first qualifying entry, starting at the highest index.
int FielderPlaySelection::FindQualifyingSavedRunner()
{
    for (int slot = 12; slot >= 9; --slot) {
        SavedRunnerRecord* runner = mSituation.mRunnerSelection.GetSavedRunner(slot);
        if (runner->mKind == 2 && runner->mUnk14 == 1 && runner->mUnkC == 1 &&
            runner->mUnk8 < 14400.0f) {
            return runner->mSlot;
        }
    }
    return -1;
}

// Restarts the predictions for each fielder.
void FieldingPredictor::ResetPositions()
{
    for (cPositionIterator it(mScene, POSITIONS_FIELDERS);
         it.GetPosition() != cPositionIterator::END; ++it)
        mPredictions.mPositions[it.GetPosition()].Reset();
}

// The highest-numbered runner slot with an eligible player, or -1 when there is none.
int FielderPlaySelection::FindLastEligibleRunnerSlot()
{
    for (int slot = 12; slot >= 9; --slot) {
        if (mSituation.mRunnerSelection.GetRunner(slot)->mPlayer)
            return slot;
    }
    return -1;
}

// Sorts base choices by their evaluation rank.
int CompareLivePlayBaseRanks(const void* left, const void* right)
{
    const LivePlayBaseRank* a = (const LivePlayBaseRank*)left;
    const LivePlayBaseRank* b = (const LivePlayBaseRank*)right;
    int difference = a->mRank - b->mRank;
    if (difference < 0)
        return -1;
    if (difference > 0)
        return 1;
    return 0;
}

// Mode 4 always queues the same action code.
int FielderPlaySelection::ChooseMode4Action()
{
    return 0x42;
}

// Mode 3 selects an action by base, using the second base when none was recorded.
int FielderPlaySelection::ChooseMode3Action()
{
    int base = mPredictions.mAction.mBase;
    if (base == -1)
        base = 1;

    if (mPredictions.mAction.mStealing != 1) {
        const int choices[4] = {63, 64, 65, 1};
        return choices[base];
    }

    const int choices[4] = {1, 60, 61, 62};
    return choices[base];
}

// The three outfield positions occupy slots 6 through 8.
int FielderSlotRules::IsOutfieldSlot(int slot)
{
    return (unsigned int)slot - NUM_INFIELDERS < NUM_OUTFIELDERS;
}

// Includes every slot outside the three outfield positions.
bool FielderSlotRules::IsOutsideOutfield(int slot)
{
    return !IsOutfieldSlot(slot);
}

// Matches a base to its infield coverage slots. The shortstop also covers second.
bool FielderSlotRules::IsInfieldCoverageSlot(int base, int slot)
{
    bool covers = false;
    switch (base) {
    case 0:
        if (slot == INFIELD_FIRSTBASE)
            covers = true;
        break;
    case 1:
        if (slot == INFIELD_SECONDBASE || slot == INFIELD_SHORTSTOP)
            covers = true;
        break;
    case 2:
        if (slot == INFIELD_THIRDBASE)
            covers = true;
        break;
    case 3:
        if (slot == INFIELD_CATCHER)
            covers = true;
        break;
    }
    return covers;
}

// Whether a point is on the infield, within 95 feet of the pitcher's rubber.
bool FielderSlotRules::IsInInfield(const COORD3& point)
{
    return FlatLengthSquared(Subtract(point, kMoundPosition)) < 1140.0f * 1140.0f;
}

// Estimates the fielder's arrival time when moving toward and facing the same point.
float cLivePlayAI::EstimateFielderArrivalTime(cPlayer* player, const COORD3* point, int mode)
{
    return fn_80248488(player, point, point, mode, 9, 0, 0);
}

// Stops at the first qualifying runner, starting with the lead runner.
int FielderPlaySelection::HasRunnerForTest(int mode)
{
    cRunnerAI* runners = mScene->mUnk700->mRunnerAI;
    bool result = false;
    for (cPlayer* runner = runners->GetLeadingRunnerBySlot(); runner; runner = runners->GetRunnerBehind(runner, 0)) {
        if (MatchesRunnerTest(mode, runner) == 1) {
            result = true;
            break;
        }
    }
    return result;
}

// Counts runners that satisfy the requested play test.
int FielderPlaySelection::CountRunnersForTest(int mode)
{
    cRunnerAI* runners = mScene->mUnk700->mRunnerAI;
    int count = 0;
    for (cPlayer* runner = runners->GetLeadingRunnerBySlot(); runner; runner = runners->GetRunnerBehind(runner, 0)) {
        if (MatchesRunnerTest(mode, runner) == 1)
            ++count;
    }
    return count;
}

// Selects the runner check that applies to the current play evaluation.
int FielderPlaySelection::MatchesRunnerTest(int mode, cPlayer* player)
{
    switch (mode) {
    case 0:
        return player->Unk80254984();
    case 1: {
        bool qualifies = false;
        if (player->Unk80254984() == 1 && player->mSlot != 9)
            qualifies = true;
        return qualifies;
    }
    case 2:
        return player->CanTrackBase();
    case 3:
        return player->Unk80254B60();
    case 4:
        return fn_80254BEC(*player);
    }
    return 0;
}

// Finds the first qualifying runner for a base and reports the runner when requested.
bool FielderPlaySelection::HasRunnerForBaseTest(int mode, int base, cPlayer** selected)
{
    cRunnerAI* runners = mScene->mUnk700->mRunnerAI;
    bool result = false;
    for (cPlayer* runner = runners->GetLeadingRunnerBySlot(); runner; runner = runners->GetRunnerBehind(runner, 0)) {
        if (fn_802110F8(this, mode, runner, base) == 1) {
            result = true;
            if (selected)
                *selected = runner;
            break;
        }
    }
    return result;
}

// Reports the first trackable runner and gives its destination base when available.
int FielderPlaySelection::FindLeadingRunnerDestination(cPlayer** selected)
{
    cRunnerAI* runners = mScene->mUnk700->mRunnerAI;
    cPlayer* result = 0;
    for (cPlayer* runner = runners->GetLeadingRunnerBySlot(); runner; runner = runners->GetRunnerBehind(runner, 0)) {
        if (runner->CanTrackBase() == 1) {
            result = runner;
            break;
        }
    }
    if (result == 0)
        return -1;
    *selected = result;
    cPlayerPart58C* state = result;
    if (state->Unk80254B60() == 1)
        return state->Unk80255028();
    if (state->mTargetBase <= 2)
        return state->mTargetBase + 1;
    return -1;
}

// Finds the first runner eligible for tracking without a base command.
cPlayer* FielderPlaySelection::FindLeadingRunnerWithoutBaseCommand()
{
    cRunnerAI* runners = mScene->mUnk700->mRunnerAI;
    cPlayer* result = 0;
    for (cPlayer* runner = runners->GetLeadingRunnerBySlot(); runner; runner = runners->GetRunnerBehind(runner, 0)) {
        if (runner->Unk80254B60() == 1) {
            result = runner;
            break;
        }
    }
    return result;
}
