// The fielders' live-play tasks. The catch-candidate initializer uses the constants at
// 0x805D5C64 and 0x805D5C68, immediately before the task constants and EA's liveplaytasks.cpp
// path at 0x805D5CA0. The first function to refer to the path starts at 0x802126B8.
// The file boundary is provisional.
#include "common/ai/fielder/liveplaytasks.h"
#include "common/ai/fielder/fielderaiprivate.h"
#include "common/ai/physics/ball.h"
#include "common/ai/player/player.h"
#include "common/animation/chooser.h"

extern "C" void fn_802123D4(cFielderAIPrivate* fielder, int clearCoverage, int option);
extern "C" void fn_80212550(cFielderAIPrivate* fielder, const COORD3* point,
                             int taskMode, int taskOption, float first, float second);
extern "C" bool fn_80215E94(cFielderAIPrivate* fielder, const cPlayer* player, const COORD3* point, int wide);
extern "C" void fn_801E8A3C(cFielderAIPrivate* fielder, int slot, int option);
extern "C" void fn_8021C24C(cFielderAIPrivate* fielder, cPlayer* player);
extern "C" void fn_8021D5D4(cFielderAIPrivate* fielder, int slot, FielderTaskRecord* record);
extern "C" bool fn_80226BC0(cFielderAIPrivate* fielder);
extern "C" void fn_80229EF8(cFielderAIPrivate* fielder, int slot, int base, int otherSlot, int option);

// Applies the extra fielding check only when a controlled defender has an assignment.
bool cFielderAIPrivate::PassesControlledFielderCheck()
{
    if (mLivePlay->IsUserFielding() == 1 && !mLivePlay->IsSceneOptionMode2()) {
        cFielderAIPrivate* fielderAI = mLivePlay->mFielderAI;
        if (fielderAI->mPrimaryFielderCount != 0 || fielderAI->mSecondaryFielderCount != 0)
            return fn_80226BC0(this);
    }
    return true;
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
    CatchCandidate* entry = mEntries;
    for (int i = 0; i < 3; ++i, ++entry)
        entry->Reset();
    mUnkB4 = 0;
    mUnkB8 = 0;
    mUnkBC = 0;
    mUnkC4.SetSlot(-1);
}

// Clears the per-candidate result used when reconsidering a catch.
void cCatchCandidates::ClearUnk20()
{
    CatchCandidate* entry = mEntries;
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

// A fresh candidate has no fielder or catch point and starts with the default score.
void CatchCandidate::Reset()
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

// Releases the fielder assigned to this base.
void BaseFielderAssignments::Clear(int base)
{
    mSlots[base] = -1;
}

// Unassigns every base before the live-play AI rebuilds its assignments.
void BaseFielderAssignments::Reset()
{
    for (FieldBase base = BASE_FIRST; base < NUM_BASES; ++base)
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

// Identifies the task codes for which the fielding AI checks a catch animation.
bool FielderTask::UsesCatchAnimation()
{
    switch (mCode) {
    case 9:
    case 10:
    case 11:
    case 49:
        return true;
    default:
        return false;
    }
}

// Identifies tasks that supply a target for the live ball.
bool FielderTask::HasBallTarget()
{
    switch (mCode) {
    case 9:
    case 10:
    case 11:
    case 28:
    case 29:
    case 42:
    case 44:
    case 45:
    case 49:
        return true;
    default:
        return false;
    }
}

// Identifies the entries skipped before the AI examines the next ball task.
bool FielderTask::IsSkippedInBallTaskSearch()
{
    switch (mCode) {
    case 0:
    case 1:
    case 23:
    case 37:
    case 38:
    case 41:
        return true;
    default:
        return false;
    }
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

// The angle-sort callback reports whether the first angle is greater.
int CompareLivePlayAngles(const void* left, const void* right)
{
    return *(const float*)left > *(const float*)right;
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

// Resets the options for the selected fielder's first active task.
void cFielderAIPrivate::ResetFirstTaskOptions()
{
    FielderTaskRecord* record = mLivePlay->mTaskFielder;
    if (record->mTaskCount > 0) {
        record->mTasks[0].ResetOptions();
    }
}

// Marks the selected fielder and queues the task for the given base.
void cFielderAIPrivate::AssignSelectedFielderToBase(int base)
{
    mLivePlay->mPredictions.mAssignments[mLivePlay->mTaskFielderSlot].mFlag = 1;
    QueueBaseCoverTask(base, 1);
}

// Records the selected fielder in the coverage table before queuing the task.
void cFielderAIPrivate::AssignSelectedFielderToCoverBase(int base)
{
    mLivePlay->mPredictions.mAssignments[mLivePlay->mTaskFielderSlot].mFlag = 1;
    mLivePlay->mBaseAssignmentsC0.mSlots[base] = mLivePlay->mTaskFielderSlot;
    QueueBaseCoverTask(base, 1);
}

// Routes the selected fielder to the base task if it owns coverage there.
void cFielderAIPrivate::AssignSelectedFielderWithCoverageFallback(int base)
{
    cLivePlayAI* livePlay = mLivePlay;
    int coverSlot = livePlay->mBaseAssignmentsC0.GetSlot(base);
    if (coverSlot == -1)
        coverSlot = livePlay->mScene->mUnk700->mDefStrategy->GetCoverageFielder(base);

    if (mLivePlay->mTaskFielderSlot == coverSlot)
        AssignSelectedFielderToBase(base);
    else
        QueueAlternateBaseTask(base, 2, 3);
}

// Records coverage if the selected fielder owns the base and assigns backup otherwise.
void cFielderAIPrivate::AssignSelectedFielderWithSecondaryCoverageFallback(int base)
{
    cLivePlayAI* livePlay = mLivePlay;
    int coverSlot = livePlay->mBaseAssignmentsC0.GetSlot(base);
    if (coverSlot == -1)
        coverSlot = livePlay->mScene->mUnk700->mDefStrategy->GetCoverageFielder(base);

    if (mLivePlay->mTaskFielderSlot == coverSlot)
        AssignSelectedFielderToCoverBase(base);
    else
        AssignSelectedFielderToSecondaryBase(base);
}

// Assigns the selected fielder to first base before considering additional coverage.
void cFielderAIPrivate::AssignSelectedFielderToFirstBase(int value)
{
    mLivePlay->mBaseAssignmentsC0.mSlots[0] = mLivePlay->mTaskFielderSlot;
    EvaluateAdditionalFielderTask(value);
}

// Sends the selected fielder to help at a base, and to back it up when a runner is near it.
void cFielderAIPrivate::AssignSelectedFielderToSecondaryBase(int base)
{
    mLivePlay->mBaseAssignmentsD4.mSlots[base] = mLivePlay->mTaskFielderSlot;
    if (HasRunnerForBaseTest(5, base, 0) == 1)
        QueueAlternateBaseTask(base, 2, 3);
    else
        fn_80214F1C(this, 1, 2, -1.0f);
}

// Sends the selected outfielder to the backup point for its lineup position.
void cFielderAIPrivate::QueueOutfieldBackup(int taskMode, int taskOption)
{
    COORD3 points[NUM_OUTFIELDERS] = {
        { 1860.0f, 0.0f, 120.0f },
        { 1860.0f, 0.0f, 1860.0f },
        { 120.0f, 0.0f, 1860.0f }
    };
    fn_80212550(this, &points[mLivePlay->mTaskFielderSlot - NUM_INFIELDERS],
                taskMode, taskOption, -1.0f, -1.0f);
    fn_80214F1C(this, 1, 2, -1.0f);
}

// Gives the left fielder a deep backup point near the foul line.
void cFielderAIPrivate::QueueLeftFieldBackup(int taskMode, int taskOption)
{
    COORD3 point = { 2496.0f, 0.0f, 108.0f };
    fn_80212550(this, &point, taskMode, taskOption, -1.0f, -1.0f);
    fn_80214F1C(this, 1, 2, -1.0f);
}

// Gives the right fielder a deep backup point near the foul line.
void cFielderAIPrivate::QueueRightFieldBackup(int taskMode, int taskOption)
{
    COORD3 point = { 84.0f, 0.0f, 2388.0f };
    fn_80212550(this, &point, taskMode, taskOption, -1.0f, -1.0f);
    fn_80214F1C(this, 1, 2, -1.0f);
}

// Queries the current animation for the range used by the close-fielding check.
bool cFielderAIPrivate::UsesWideFieldingRange(cPlayer* player)
{
    return Unk8026DC5C(player, 0);
}

// Replaces the planned task with a close-range choice if the target is within reach.
void cFielderAIPrivate::ChooseCloseFieldingTask(cPlayer* player, const COORD3* target, int* taskCode)
{
    int wide = UsesWideFieldingRange(player);
    COORD3 point = *target;
    if (fn_80215E94(this, player, &point, wide) == 1)
        *taskCode = wide == 1 ? 11 : 10;
}

// Replaces the selected fielder's tasks using the first task's base and target player.
void cFielderAIPrivate::RebuildBaseTaskWithTargetPlayer(int slot, FielderTaskRecord* record)
{
    FielderTask& task = record->mTasks[0];
    mLivePlay->SelectTaskFielder(slot);
    fn_802123D4(this, 0, 1);
    fn_80229EF8(this, slot, task.mTargetBase, task.mTargetPlayer->mInt460, 0);
    fn_8021D4A4(this);
}

// Task 7 uses the same update as task 2.
void cFielderAIPrivate::UpdateTask7(int slot, FielderTaskRecord* record)
{
    fn_8021D5D4(this, slot, record);
}

// Waits for the task timer before rebuilding the selected fielder's assignments.
void cFielderAIPrivate::UpdateTimedFielderTask(int slot, FielderTaskRecord* record)
{
    FielderTask& task = record->mTasks[0];
    if (!(task.mRemainingTime < 0.0f)) {
        task.mRemainingTime -= 1.0f / 60.0f;
    } else {
        task.mUnkA4 = 1;
        task.mUnk80 = 0.0f;
        task.mUnk9C = 0;
        task.mUnkAC = 0;
        mLivePlay->SelectTaskFielder(slot);
        fn_802123D4(this, 0, 1);
        if (task.mTargetPlayer)
            fn_8021C24C(this, task.mTargetPlayer);
        else
            RefreshFielderAssignments(slot, 0);
    }
}

// Keeps the current options only while the assigned fielder still holds the ball for this slot.
void cFielderAIPrivate::ResetTaskOptionsForOtherHolder(int slot, FielderTaskRecord* record)
{
    cPlayer* defender = mLivePlay->GetDefender(slot);
    cPlayer* holder = mLivePlay->mBall->mAttachedPlayer;
    if (holder != defender)
        record->mTasks[0].ResetOptions();
    else if (holder->mInt460 != slot)
        record->mTasks[0].ResetOptions();
}

// Queues alternate home-plate coverage when the pitcher is in the accepted animation states.
bool cFielderAIPrivate::QueuePitcherAlternateHomeTask()
{
    if (IsAnimationCode3_4_7Or16(mLivePlay->mDefenders[INFIELD_PITCHER], 0)) {
        mLivePlay->SelectTaskFielder(INFIELD_PITCHER);
        fn_802123D4(this, 0, 0);
        QueueAlternateBaseTask(3, 2, 3);
        return true;
    }
    return false;
}

// Updates assignments when the ball holder lacks an active primary fielding slot.
void cFielderAIPrivate::UpdateWhenBallHolderNotPrimary()
{
    cFielderAIPrivate* ai = mLivePlay->mFielderAI;
    cBallActor* ball = mLivePlay->mScene->mBall;
    bool refresh = false;
    if (ball->mAttachedPlayer) {
        mUnkB8 = 0;
        int active = ai->HasActivePrimaryFielderSlot(ball->mAttachedPlayer->mInt460);
        refresh = active == 0;
    }
    if (refresh)
        AssignBallHolderAsPrimary();
}

// Clears the prior selections and gives the ball holder the primary assignment.
bool cFielderAIPrivate::AssignBallHolderAsPrimary()
{
    if (!mLivePlay->IsUserFielding())
        return false;

    float resetTime = -1.0f;
    cLivePlayAI* play = mLivePlay;
    mUnkE8 = resetTime;
    play->mUnk80 = 0;
    mLivePlay->mUnk40 = 0;
    int slot = mLivePlay->mBall->mAttachedPlayer->mInt460;
    mLivePlay->mFielderAI->ClearSecondaryFielderSlots();
    mLivePlay->mFielderAI->ClearPrimaryFielderSlots();
    mLivePlay->mFielderAI->AddPrimaryFielderSlot(slot);
    return true;
}

// Starts a fresh evaluation of the task before refreshing assignments for its fielder.
void cFielderAIPrivate::ResetTaskOptionsAndRefreshAssignments(int slot, FielderTaskRecord* record)
{
    record->mTasks[0].ResetOptions();
    RefreshFielderAssignments(slot, 0);
}

// Task 5 lasts until the fielder's runner watch ends.
void cFielderAIPrivate::UpdateTask5(int slot, FielderTaskRecord* record)
{
    FielderTask& task = record->mTasks[0];
    cPlayer* fielder = mLivePlay->GetDefender(slot);
    if (mLivePlay->IsUserFielding() == 1)
        fn_801E8A3C(mLivePlay->mFielderAI, slot, -1);
    if (fielder->mInt98 == 0)
        task.ResetOptions();
}

// Task 15 counts how long it has run until a runner can be put out, and then plans the bases again.
void cFielderAIPrivate::UpdateTask15(int slot, FielderTaskRecord* record)
{
    FielderTask& task = record->mTasks[0];
    task.mRemainingTime += 1.0f / 60.0f;
    mLivePlay->mUnk30 = 7;
    if (HasRunnerForTest(3) == 1) {
        mLivePlay->mUnk19C = 0;
        AssignBaseCovers(1);
        RefreshFielderAssignments(slot, 0);
    }
}

// Task 21 ends once a player other than its target has the ball.
void cFielderAIPrivate::UpdateTask21(int, FielderTaskRecord* record)
{
    FielderTask& task = record->mTasks[0];
    cBallActor* ball = mLivePlay->mBall;
    if (task.mUnkA4 == 1)
        task.mUnkA4 = 0;
    if (task.mTargetPlayer != 0 && ball->mAttachedPlayer != 0
        && ball->mAttachedPlayer != task.mTargetPlayer)
        task.ResetOptions();
}

// Task 31 waits for a runner who can be put out, and then plans the bases again.
void cFielderAIPrivate::UpdateTask31(int slot, FielderTaskRecord* record)
{
    FielderTask& task = record->mTasks[0];
    if (task.mUnkA4 == 1)
        task.mUnkA4 = 0;
    if (HasRunnerForTest(3) == 1) {
        AssignBaseCovers(1);
        RefreshFielderAssignments(slot, 0);
    }
}

// Task 39 starts over while the fielder is in one of two kinds of animation.
void cFielderAIPrivate::UpdateTask39(int slot, FielderTaskRecord* record)
{
    FielderTask& task = record->mTasks[0];
    cPlayer* fielder = mLivePlay->GetDefender(slot);
    if (IsAnimationCode13To15(fielder, 0) == 1 || Unk8026DB3C(fielder, 0) == 1)
        task.ResetOptions();
}

// Whether any fielder is in one of the animations 20 to 27.
bool cFielderAIPrivate::IsAnyFielderInCode20To27()
{
    for (cPositionIterator it(mLivePlay->mScene, POSITIONS_FIELDERS);
         it.GetPosition() != cPositionIterator::END; ++it) {
        if (IsAnimationCode20To27(mLivePlay->GetDefender(it.GetPosition()), 0))
            return true;
    }
    return false;
}

// Task 45 leaves the fielder's current assignments in place.
void cFielderAIPrivate::UpdateTask45(int, FielderTaskRecord*)
{
}
