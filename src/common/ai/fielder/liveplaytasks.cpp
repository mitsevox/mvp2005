// liveplaytasks.cpp: the fielders' live-play tasks (EA's
// /mvp2004/source/common/ai/fielder/liveplaytasks.cpp, first named at 0x802126B8). Its first edge
// is not in the binary.
#include "common/ai/fielder/liveplaytasks.h"
#include "common/ai/fielder/fielderaiprivate.h"
#include "common/ai/physics/ball.h"
#include "common/ai/player/player.h"
#include "common/animation/chooser.h"

extern "C" void fn_801EFC48(cLivePlayAI* ai, int slot);
extern "C" void fn_80201864(cLivePlayAI* ai);
extern "C" void fn_80212550(cLivePlayAI* fielder, const COORD3* point,
                             int taskMode, int taskOption, float first, float second);
extern "C" bool fn_80215E94(cLivePlayAI* fielder, const cPlayer* player, const COORD3* point, int wide);
extern "C" void fn_8021C24C(cLivePlayAI* fielder, cPlayer* player);
extern "C" void fn_8021D5D4(cLivePlayAI* fielder, int slot, FielderTaskRecord* record);
extern "C" int fn_80225970(cLivePlayAI* ai, float* time);
extern "C" bool fn_80226BC0(cLivePlayAI* fielder);
extern "C" bool fn_802280E0(cLivePlayAI* ai, int slot);
extern "C" int fn_802283E0(cLivePlayAI* ai, int check);
extern "C" void fn_802296D0(cLivePlayAI* ai, int option);
extern "C" void fn_80229EF8(cLivePlayAI* fielder, int slot, int base, int otherSlot, int option);

// Sorts candidate slots by the primary score alone.
int CompareLivePlayScores(const void* left, const void* right)
{
    const LivePlayRank* a = (const LivePlayRank*)left;
    const LivePlayRank* b = (const LivePlayRank*)right;
    float difference = a->mScore - b->mScore;
    if (difference < 0.0f)
        return -1;
    return difference > 0.0f;
}

// Sorts by score first and by distance only when the scores are equal.
int CompareLivePlayScoresAndDistances(const void* left, const void* right)
{
    const LivePlayRank* a = (const LivePlayRank*)left;
    const LivePlayRank* b = (const LivePlayRank*)right;
    float difference = a->mScore - b->mScore;
    if (difference < 0.0f)
        return -1;
    if (!(difference <= 0.0f))
        return 1;
    float distanceDifference = a->mDistance - b->mDistance;
    if (distanceDifference < 0.0f)
        return -1;
    return distanceDifference > 0.0f;
}

// Applies the same score-and-distance comparison in the opposite sort order.
int CompareLivePlayScoresAndDistancesDescending(const void* left, const void* right)
{
    return -CompareLivePlayScoresAndDistances(left, right);
}

// Sorts the four base trips by score and breaks ties with distance.
int CompareLivePlayBaseScoresAndDistances(const void* left, const void* right)
{
    const LivePlayRank* a = (const LivePlayRank*)left;
    const LivePlayRank* b = (const LivePlayRank*)right;
    float difference = a->mScore - b->mScore;
    if (difference < 0.0f)
        return -1;
    if (!(difference <= 0.0f))
        return 1;
    float distanceDifference = a->mDistance - b->mDistance;
    if (distanceDifference < 0.0f)
        return -1;
    return distanceDifference > 0.0f;
}

// Unassigns every base before the live-play AI rebuilds its assignments.
void BaseFielderAssignments::Reset()
{
    for (FieldBase base = BASE_FIRST; base < NUM_BASES; ++base)
        mSlots[base] = -1;
}

// Releases the fielder assigned to this base.
void BaseFielderAssignments::Clear(int base)
{
    mSlots[base] = -1;
}

// Returns the last base assigned to this slot, or -1 when no assignment uses it.
int BaseFielderAssignments::FindLastAssignedBase(int slot)
{
    int last = -1;
    for (FieldBase base = BASE_FIRST; base < NUM_BASES; ++base) {
        if (mSlots[base] == slot)
            last = base;
    }
    return last;
}

// A fresh candidate has no fielder or catch point and starts with the default score.
void cCatchCandidates::Candidate::Reset()
{
    mFielderSlot = -1;
    mUnk4 = 0;
    mUnk8 = 99.0f;
    mUnkC = 0;
    mUnk10 = 0;
    mUnk14 = 0;
    mUnk18 = 0;
    mUnk1C = 0;
    mFielder = 0;
    mUnk28 = -1;
    mCatchPoint = gNoCoords;
}

// Discards the previous selection and restores the defaults for a new play.
void cCatchCandidates::Reset()
{
    ResetSelection();
    float initialValue = -99.0f;
    mUnkC0 = 0;
    mUnk0 = initialValue;
}

// Leaves the candidate list empty and its saved slot unassigned.
void cCatchCandidates::ResetSelection()
{
    mCount = 0;
    mCurrent = 0;
    Candidate* entry = mEntries;
    for (int i = 0; i < 3; ++i, ++entry)
        entry->Reset();
    mUnkB4 = 0;
    mUnkB8 = 0;
    mUnkBC = 0;
    mUnkC4.Clear();
}

// Clears the per-candidate result used when reconsidering a catch.
void cCatchCandidates::ClearUnk20()
{
    Candidate* entry = mEntries;
    for (int i = 0; i < 3; i++, entry++)
        entry->mUnk20 = 0;
}

// Returns the player assigned to the current catch candidate.
cPlayer* cCatchCandidates::GetFielder()
{
    return mEntries[mCurrent].mFielder;
}

// Returns the current candidate's catch point in field coordinates.
COORD3 cCatchCandidates::GetCatchPoint()
{
    return mEntries[mCurrent].mCatchPoint;
}

// Returns the fielder slot selected by the current candidate.
int cCatchCandidates::GetFielderSlot()
{
    return mEntries[mCurrent].mFielderSlot;
}

// Returns the next fielder slot without advancing the current choice, or -1 at the end.
int cCatchCandidates::GetNextFielderSlot()
{
    int next = mCurrent + 1;
    if (next < mCount)
        return mEntries[next].mFielderSlot;
    return -1;
}

// Returns the category tested when selecting a fielding task.
int cCatchCandidates::GetUnk4()
{
    return mEntries[mCurrent].mUnk4;
}

// Returns one of the candidate results used to choose a fielding task.
int cCatchCandidates::GetUnk10()
{
    return mEntries[mCurrent].mUnk10;
}

// Returns the candidate value compared against the fielding threshold.
float cCatchCandidates::GetUnk8()
{
    return mEntries[mCurrent].mUnk8;
}

// Returns the result tested before choosing the first of two fielding paths.
int cCatchCandidates::GetUnk18()
{
    return mEntries[mCurrent].mUnk18;
}

// Returns the result tested before choosing the fallback fielding path.
int cCatchCandidates::GetUnk1C()
{
    return mEntries[mCurrent].mUnk1C;
}

// Returns the result cleared when the catch is reconsidered.
int cCatchCandidates::GetUnk20()
{
    return mEntries[mCurrent].mUnk20;
}

// Restores the empty record before the AI evaluates a base task.
void BaseTaskRecord2C::Reset()
{
    mUnk0 = -1;
    mUnk4 = -1;
    mUnk8 = -1;
    mUnkC = -1;
    mUnk10 = 0;
    mUnk14 = 0;
    mUnk18 = 99.0f;
    mUnk1C = 99.0f;
    mUnk20 = -1.0f;
    mPlayer = 0;
}

// Restores the base-task record before the next evaluation.
void BaseTaskRecord34::Reset()
{
    mUnk0 = 0;
    mUnk4 = 0;
    mUnk8 = 0;
    mUnkC = -99.0f;
    mUnk10 = mUnk14 = -99.0f;
    mUnk18 = -99.0f;
    mUnk1C = -99.0f;
    mUnk20 = -99.0f;
    mUnk24 = -99.0f;
    mUnk28 = -99.0f;
    mUnk2C = -99.0f;
}

// Leaves this base task without a position until the next evaluation.
void BaseTaskRecord1C::Reset()
{
    mUnk0 = -99.0f;
    mUnk4 = -99.0f;
    mPoint = gNoCoords;
    mUnk14 = -1.0f;
}

// Restores the empty record used for the next base-task evaluation.
void BaseTaskRecord14::Reset()
{
    mUnk0 = -99.0f;
    mUnk4 = -1;
    mUnk8 = 0;
    mUnkC = 0;
}

// Empties the entry: no runner saved.
void SavedRunnerRecord::Reset()
{
    mSlot = -1;
    mKind = 0;
    mUnkC = 0;
    mUnk28 = -99.0f;
    mUnk10 = 0;
    mUnk14 = 0;
    mUnk18 = 0;
    mUnk1C = 0;
    mUnk20 = 0;
    mUnk2C = -99.0f;
    mUnk8 = 100000000.0f;
    mUnk24 = 0;
    mPoint = gNoCoords;
}

// Empties every runner's records.
void FielderRunnerSelection::Reset()
{
    for (int i = 0; i < 4; i++) {
        mRunners[i].Reset();
        mUnk1C[i].Reset();
        mUnkEC[i].Reset();
        mUnk15C[i].Reset();
    }
    for (ePlayerSlot slot = kSlotBatter; slot <= kSlotRunnerThird; ++slot) {
        GetRunner(slot)->Reset();
        GetSavedRunner(slot)->Reset();
    }
    mUnk4 = 0;
    mUnk8 = 0;
    mUnk10 = -1;
    mUnkC = -1;
    mUnk14 = 0;
    mUnk18 = 0;
    mUnk2AC.Clear();
}

// Records a slot in one of the two task entries.
void TaskSlotPair::SetSlot(int index, int slot)
{
    mSlots[index] = slot;
}

// Clears both task entries when rebuilding the live-play assignments.
void TaskSlotPair::Reset()
{
    for (int i = 0; i < 2; ++i)
        SetSlot(i, -1);
    mUnk0 = 0;
}

// Goes back to the state before any play: nobody on the ball and no base covered.
void LivePlaySituation::Reset()
{
    mUnk0 = 0;
    mUnk4 = 0;
    mAssignmentOptionsActive = 0;
    mUnkC = -1;
    mUnk10 = 0;
    mUnk14 = 0;
    mUnk18 = 0;
    mUnk1C = 0;
    mUnk34 = 0;
    mUnk38 = 0;
    mUnk3C = 0;
    mUnk40 = 0;
    mUnk48 = 0;
    mUnk20 = 0;
    mUnk24 = 0;
    mUnk28 = 0;
    mUnk2C = 0;
    mUnk30 = 0;
    mUnk4C = 0;
    mUnk50 = 0;
    mUnk54 = 1.0f / 60.0f;
    mUnk58 = 0;
    mHurtFielder = 0;
    mHurtKind = 0;
    mUnk64 = 0;
    mUnk68 = 1;
    mUnk6C = 0;
    mUnk70 = 0;
    mSelectedFielderSlot = -1;
    mUnk78 = -1.0f;
    mUnk7C = gZeroCoord3;
    mUnk88 = -1;
    mUnk8C = -1.0f;
    mBaseAssignments90.Reset();
    mBaseAssignmentsA4.Reset();
    mOptions.Clear();
    mTracked.mTrackedSlot = -1;
    mRunnerSelection.Reset();
    mUnk5EC.Reset();
    mUnk654.Clear();
    mUnk44 = 0;
    mCatchCandidates.Reset();
    mUnk5FC.Clear();
    mAdditional.mSlot = -1;
    mTracked.mTrackedSlot = -1;
    mTracked.mAlternateSlot = -1;
}

// Empties the selected fielder's task list, and with clearCoverage takes back the bases they cover.
void cLivePlayAI::ClearSelectedTasks(int clearCoverage, int)
{
    mTaskFielder->Clear();
    if (clearCoverage == 1) {
        int slot = mTaskFielderSlot;
        int base = mSituation.mBaseAssignments90.FindLastAssignedBase(slot);
        if (base != -1)
            mSituation.mBaseAssignments90.Clear(base);
        base = mSituation.mBaseAssignmentsA4.FindLastAssignedBase(slot);
        if (base != -1)
            mSituation.mBaseAssignmentsA4.Clear(base);
    }
}

// Resets the options for the selected fielder's first active task.
void cLivePlayAI::ResetFirstTaskOptions()
{
    FielderTaskRecord* record = mTaskFielder;
    if (record->mList.mCount > 0) {
        record->mList.mTasks[0].ResetOptions();
    }
}

// Marks the selected fielder and queues the task for the given base.
void cLivePlayAI::AssignSelectedFielderToBase(int base)
{
    mPredictions.mAssignments[mTaskFielderSlot].mFlag = 1;
    QueueBaseCoverTask(base, 1);
}

// Records the selected fielder in the coverage table before queuing the task.
void cLivePlayAI::AssignSelectedFielderToCoverBase(int base)
{
    mPredictions.mAssignments[mTaskFielderSlot].mFlag = 1;
    mSituation.mBaseAssignments90.mSlots[base] = mTaskFielderSlot;
    QueueBaseCoverTask(base, 1);
}

// Sends the selected fielder to help at a base, and to back it up when a runner is near it.
void cLivePlayAI::AssignSelectedFielderToSecondaryBase(int base)
{
    mSituation.mBaseAssignmentsA4.mSlots[base] = mTaskFielderSlot;
    if (HasRunnerForBaseTest(5, base, 0) == 1)
        QueueAlternateBaseTask(base, 2, 3);
    else
        fn_80214F1C(this, 1, 2, -1.0f);
}

// Routes the selected fielder to the base task if it owns coverage there.
void cLivePlayAI::AssignSelectedFielderWithCoverageFallback(int base)
{
    int coverSlot = mSituation.mBaseAssignments90.GetSlot(base);
    if (coverSlot == -1)
        coverSlot = mScene->mUnk700->mDefStrategy->GetCoverageFielder(base);

    if (mTaskFielderSlot == coverSlot)
        AssignSelectedFielderToBase(base);
    else
        QueueAlternateBaseTask(base, 2, 3);
}

// Records coverage if the selected fielder owns the base and assigns backup otherwise.
void cLivePlayAI::AssignSelectedFielderWithSecondaryCoverageFallback(int base)
{
    int coverSlot = mSituation.mBaseAssignments90.GetSlot(base);
    if (coverSlot == -1)
        coverSlot = mScene->mUnk700->mDefStrategy->GetCoverageFielder(base);

    if (mTaskFielderSlot == coverSlot)
        AssignSelectedFielderToCoverBase(base);
    else
        AssignSelectedFielderToSecondaryBase(base);
}

// Assigns the selected fielder to first base before considering additional coverage.
void cLivePlayAI::AssignSelectedFielderToFirstBase(int value)
{
    mSituation.mBaseAssignments90.mSlots[0] = mTaskFielderSlot;
    EvaluateAdditionalFielderTask(value);
}

// Sends the selected outfielder to the backup point for its lineup position.
void cLivePlayAI::QueueOutfieldBackup(int taskMode, int taskOption)
{
    COORD3 points[NUM_OUTFIELDERS] = {
        { 1860.0f, 0.0f, 120.0f },
        { 1860.0f, 0.0f, 1860.0f },
        { 120.0f, 0.0f, 1860.0f }
    };
    fn_80212550(this, &points[mTaskFielderSlot - NUM_INFIELDERS],
                taskMode, taskOption, -1.0f, -1.0f);
    fn_80214F1C(this, 1, 2, -1.0f);
}

// Gives the left fielder a deep backup point near the foul line.
void cLivePlayAI::QueueLeftFieldBackup(int taskMode, int taskOption)
{
    COORD3 point = { 2496.0f, 0.0f, 108.0f };
    fn_80212550(this, &point, taskMode, taskOption, -1.0f, -1.0f);
    fn_80214F1C(this, 1, 2, -1.0f);
}

// Gives the right fielder a deep backup point near the foul line.
void cLivePlayAI::QueueRightFieldBackup(int taskMode, int taskOption)
{
    COORD3 point = { 84.0f, 0.0f, 2388.0f };
    fn_80212550(this, &point, taskMode, taskOption, -1.0f, -1.0f);
    fn_80214F1C(this, 1, 2, -1.0f);
}

// Queries the current animation for the range used by the close-fielding check.
bool cLivePlayAI::UsesWideFieldingRange(cPlayer* player)
{
    return Unk8026DC5C(player, 0);
}

// Replaces the planned task with a close-range choice if the target is within reach.
void cLivePlayAI::ChooseCloseFieldingTask(cPlayer* player, const COORD3* target, int* taskCode)
{
    int wide = UsesWideFieldingRange(player);
    COORD3 point = *target;
    if (fn_80215E94(this, player, &point, wide) == 1)
        *taskCode = wide == 1 ? 11 : 10;
}

// Replaces the selected fielder's tasks using the first task's base and target player.
void cLivePlayAI::RebuildBaseTaskWithTargetPlayer(int slot, FielderTaskRecord* record)
{
    FielderTask& task = record->mList.mTasks[0];
    SelectTaskFielder(slot);
    ClearSelectedTasks(0, 1);
    fn_80229EF8(this, slot, task.mTargetBase, task.mTargetPlayer->mInt460, 0);
    fn_8021D4A4(this);
}

// Task 7 uses the same update as task 2.
void cLivePlayAI::UpdateTask7(int slot, FielderTaskRecord* record)
{
    fn_8021D5D4(this, slot, record);
}

// Task 5 lasts until the fielder's runner watch ends.
void cLivePlayAI::UpdateTask5(int slot, FielderTaskRecord* record)
{
    FielderTask& task = record->mList.mTasks[0];
    cPlayer* fielder = GetDefender(slot);
    if (IsUserFielding() == 1)
        mFielderAI->WatchBaseControl(slot, -1);
    if (fielder->mInt98 == 0)
        task.ResetOptions();
}

// Waits for the task timer before rebuilding the selected fielder's assignments.
void cLivePlayAI::UpdateTimedFielderTask(int slot, FielderTaskRecord* record)
{
    FielderTask& task = record->mList.mTasks[0];
    if (!(task.mRemainingTime < 0.0f)) {
        task.mRemainingTime -= 1.0f / 60.0f;
    } else {
        task.mUnkA4 = 1;
        task.mUnk80 = 0.0f;
        task.mUnk9C = 0;
        task.mUnkAC = 0;
        SelectTaskFielder(slot);
        ClearSelectedTasks(0, 1);
        if (task.mTargetPlayer)
            fn_8021C24C(this, task.mTargetPlayer);
        else
            RefreshFielderAssignments(slot, 0);
    }
}

// Keeps the current options only while the assigned fielder still holds the ball for this slot.
void cLivePlayAI::ResetTaskOptionsForOtherHolder(int slot, FielderTaskRecord* record)
{
    cPlayer* defender = GetDefender(slot);
    cPlayer* holder = mBall->mAttachedPlayer;
    if (holder != defender)
        record->mList.mTasks[0].ResetOptions();
    else if (holder->mInt460 != slot)
        record->mList.mTasks[0].ResetOptions();
}

// Task 21 ends once a player other than its target has the ball.
void cLivePlayAI::UpdateTask21(int, FielderTaskRecord* record)
{
    FielderTask& task = record->mList.mTasks[0];
    cBallActor* ball = mBall;
    if (task.mUnkA4 == 1)
        task.mUnkA4 = 0;
    if (task.mTargetPlayer != 0 && ball->mAttachedPlayer != 0
        && ball->mAttachedPlayer != task.mTargetPlayer)
        task.ResetOptions();
}

// Applies the extra fielding check only when a controlled defender has an assignment.
bool cLivePlayAI::PassesControlledFielderCheck()
{
    if (IsUserFielding() == 1 && !IsSceneOptionMode2()) {
        cFielderAIPrivate* fielderAI = mFielderAI;
        if (fielderAI->mPrimaryFielderCount != 0 || fielderAI->mSecondaryFielderCount != 0)
            return fn_80226BC0(this);
    }
    return true;
}

// Whether any fielder is in one of the animations 20 to 27.
bool cLivePlayAI::IsAnyFielderInCode20To27()
{
    for (cPositionIterator it(mScene, POSITIONS_FIELDERS);
         it.GetPosition() != cPositionIterator::END; ++it) {
        if (IsAnimationCode20To27(GetDefender(it.GetPosition()), 0))
            return true;
    }
    return false;
}

// Task 31 waits for a runner who can be put out, and then plans the bases again.
void cLivePlayAI::UpdateTask31(int slot, FielderTaskRecord* record)
{
    FielderTask& task = record->mList.mTasks[0];
    if (task.mUnkA4 == 1)
        task.mUnkA4 = 0;
    if (HasRunnerForTest(3) == 1) {
        AssignBaseCovers(1);
        RefreshFielderAssignments(slot, 0);
    }
}

// Task 39 starts over while the fielder is in one of two kinds of animation.
void cLivePlayAI::UpdateTask39(int slot, FielderTaskRecord* record)
{
    FielderTask& task = record->mList.mTasks[0];
    cPlayer* fielder = GetDefender(slot);
    if (IsAnimationCode13To15(fielder, 0) == 1 || Unk8026DB3C(fielder, 0) == 1)
        task.ResetOptions();
}

// Task 15 counts how long it has run until a runner can be put out, and then plans the bases again.
void cLivePlayAI::UpdateTask15(int slot, FielderTaskRecord* record)
{
    FielderTask& task = record->mList.mTasks[0];
    task.mRemainingTime += 1.0f / 60.0f;
    mSituation.mUnk0 = 7;
    if (HasRunnerForTest(3) == 1) {
        mSituation.mCatchCandidates.ClearUnkB4();
        AssignBaseCovers(1);
        RefreshFielderAssignments(slot, 0);
    }
}

// Queues alternate home-plate coverage when the pitcher is in the accepted animation states.
bool cLivePlayAI::QueuePitcherAlternateHomeTask()
{
    if (IsAnimationCode3_4_7Or16(mDefenders[INFIELD_PITCHER], 0)) {
        SelectTaskFielder(INFIELD_PITCHER);
        ClearSelectedTasks(0, 0);
        QueueAlternateBaseTask(3, 2, 3);
        return true;
    }
    return false;
}

// Updates assignments when the ball holder lacks an active primary fielding slot.
void cLivePlayAI::UpdateWhenBallHolderNotPrimary()
{
    cFielderAIPrivate* ai = mFielderAI;
    cBallActor* ball = mScene->mBall;
    bool refresh = false;
    if (ball->mAttachedPlayer) {
        mUnkB8 = 0;
        int active = ai->HasActivePrimaryFielderSlot(ball->mAttachedPlayer->mInt460);
        refresh = active == 0;
    }
    if (refresh)
        AssignBallHolderAsPrimary();
}

// Puts another fielder on a loose ball, picked by the game when slot is -1, and gives the one who
// was on it something else to do. With manual the user moves the fielder, else the game does.
// Returns false when the fielders may not switch.
bool cLivePlayAI::SwitchFielder(int slot, int manual)
{
    mSituation.mUnk3C = 1;
    if (!IsUserFielding() || (mSituation.mUnk18 == 1 && mSituation.mUnk78 == -1.0f))
        return false;
    if (mBall->mAttachedPlayer == 0) {
        if (slot == -1) {
            float time;
            slot = fn_80225970(this, &time);
            if (slot == -1) {
                slot = mSituation.mSelectedFielderSlot;
                if (slot == -1) {
                    slot = mSituation.mUnkC;
                    if (slot == -1)
                        slot = INFIELD_SECONDBASE;
                }
            }
        }
        int previous = mSituation.mSelectedFielderSlot;
        mFielderAI->ClearSecondaryFielderSlots();
        mFielderAI->ClearPrimaryFielderSlots();
        mSituation.mSelectedFielderSlot = slot;
        fn_801EFC48(this, slot);
        if (manual == 0) {
            mFielderAI->AddPrimaryFielderSlot(slot);
            SelectTaskFielder(slot);
            ClearSelectedTasks(0, 0);
            fn_802296D0(this, 0);
        } else {
            mFielderAI->AddSecondaryFielderSlot(slot);
            SelectTaskFielder(slot);
            ClearSelectedTasks(0, 0);
            fn_80201864(this);
        }
        if (previous != -1 && previous != mSituation.mSelectedFielderSlot) {
            SelectTaskFielder(previous);
            if (IsOutfieldSlot(previous) == 1) {
                ClearBothBaseAssignments(previous);
                ClearTrackedFielderSlot(previous);
                ClearSelectedTasks(1, 1);
                fn_8021354C(this, 3, 4);
            } else {
                ClearSelectedTasks(0, 0);
                fn_8021D4A4(this);
            }
        }
        AssignBaseCovers(0);
    }
    return true;
}

// Works out which fielder the user would switch to, and switches when they press the button. A
// switch cannot follow another within half a second. Returns whether it switched.
bool cLivePlayAI::UpdateFielderSwitch()
{
    int current = -1;
    if (mFielderAI->mPrimaryFielderCount > 0)
        current = mFielderAI->GetPrimaryFielderSlot(0);
    else if (mFielderAI->mSecondaryFielderCount > 0)
        current = mFielderAI->GetSecondaryFielderSlot(0);
    SetNextUserFielder(fn_802283E0(this, 0));
    mTimes.mUnk8 -= gFrameStep * (1.0f / 60.0f);
    if (mTimes.mUnk8 > 0.0f)
        return false;
    if (IsUserFielding() == 1 && !IsSceneOptionMode2()
        && mFielderAI->IsLivePlayControl196Active()) {
        mTimes.mUnk20 = 0;
        if (current != -1) {
            if (gNextUserFielder != -1) {
                mTimes.mUnkC = 2.0f;
                mTimes.mUnk8 = 0.5f;
                SetAssistTime(0.1f);
                SwitchFielder(gNextUserFielder, mFielderAI->IsSceneOptionMode1() == 1);
                mTimes.mUnk20 = 0;
                return true;
            }
        }
    }
    return false;
}

// Clears the prior selections and gives the ball holder the primary assignment.
bool cLivePlayAI::AssignBallHolderAsPrimary()
{
    if (!IsUserFielding())
        return false;

    float resetTime = -1.0f;
    mAssistTime = resetTime;
    mSituation.mUnk50 = 0;
    mSituation.mUnk10 = 0;
    int slot = mBall->mAttachedPlayer->mInt460;
    mFielderAI->ClearSecondaryFielderSlots();
    mFielderAI->ClearPrimaryFielderSlots();
    mFielderAI->AddPrimaryFielderSlot(slot);
    return true;
}

// The fielder nearest where the ball will be, leaving out exceptSlot and a hurt fielder. The
// infielders count only when asked for. With check set a fielder also has to pass a test of their
// own.
int cLivePlayAI::FindNearestFielder(int exceptSlot, int infielders, int check)
{
    LivePlayRank ranks[9];
    COORD3 point = gZeroCoord3;
    int count = 0;
    bool timed = mScene->mUnk700->mFielderAI->GetTimedFieldingPoint(&point, 0);
    cBallActor* ball = mScene->mBall;
    if (!timed) {
        const float ahead = 1.5f;
        point = ball->Unk8018959C(ahead);
    }
    for (int slot = 0; slot < 9; slot++) {
        if (slot == exceptSlot)
            continue;
        cPlayer* fielder = mDefenders[slot];
        if (mSituation.mHurtFielder != 0 && mSituation.mUnk64 == 1
            && mSituation.mHurtFielder == fielder)
            continue;
        if (fielder->IsInfieldSlot() && !infielders)
            continue;
        if (check && !fn_802280E0(this, slot))
            continue;
        ranks[count].mSlot = slot;
        COORD3 position = fielder->GetPosition();
        ranks[count].mScore = GroundLengthSquared(Subtract(position, point));
        count++;
    }
    qsort(ranks, count, sizeof(LivePlayRank), CompareLivePlayScores);
    return ranks[0].mSlot;
}

// The two-second fielding display window has ended.
bool cLivePlayAI::HasFieldingDisplayTimeExpired()
{
    return mTimes.mElapsed >= 2.0f;
}

// Elapsed fielding time, in seconds.
float cLivePlayAI::GetElapsedFieldingTime()
{
    return mTimes.mElapsed;
}

// Gives the three task handlers the same live-play state transition.
void cLivePlayAI::EnterLivePlayState6(int, FielderTaskRecord*)
{
    mSituation.mUnk0 = 6;
}

// Starts a fresh evaluation of the task before refreshing assignments for its fielder.
void cLivePlayAI::ResetTaskOptionsAndRefreshAssignments(int slot, FielderTaskRecord* record)
{
    record->mList.mTasks[0].ResetOptions();
    RefreshFielderAssignments(slot, 0);
}

// Task 45 leaves the fielder's current assignments in place.
void cLivePlayAI::UpdateTask45(int, FielderTaskRecord*)
{
}
