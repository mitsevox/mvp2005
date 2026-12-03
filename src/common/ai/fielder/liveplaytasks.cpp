// The fielders' live-play tasks. The catch-candidate initializer uses the constants at
// 0x805D5C64 and 0x805D5C68, immediately before the task constants and EA's liveplaytasks.cpp
// path at 0x805D5CA0. The first function to refer to the path starts at 0x802126B8.
// The file boundary is provisional.
#include "common/ai/fielder/liveplaytasks.h"
#include "common/ai/fielder/fielderaiprivate.h"

extern "C" bool fn_80226BC0(cFielderAIPrivate* fielder);

// Applies the extra fielding check only when a controlled defender has an assignment.
bool cFielderAIPrivate::PassesControlledFielderCheck()
{
    if (mLivePlay->Unk802055F4() == 1 && !mLivePlay->IsSceneOptionMode2()) {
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
    for (int base = 0; base < 4; ++base)
        mSlots[base] = -1;
}

// Returns the last base assigned to this slot, or -1 when no assignment uses it.
int BaseFielderAssignments::FindLastAssignedBase(int slot)
{
    int last = -1;
    for (int base = 0; base < 4; ++base) {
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
    int difference = (int)((unsigned int)a->mRank - (unsigned int)b->mRank);
    if (difference < 0)
        return -1;
    return difference > 0;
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
        FielderTask& task = record->mTasks[0];
        task.mUnkA4 = 1;
        task.mUnkAC = 0;
        task.mUnk80 = 0.0f;
        task.mUnk9C = 0;
    }
}

// Marks the selected fielder and queues the task for the given base.
void cFielderAIPrivate::AssignSelectedFielderToBase(int base)
{
    mLivePlay->mAssignments[mLivePlay->mTaskFielderSlot].mFlag = 1;
    QueueBaseCoverTask(base, 1);
}

// Records the selected fielder in the coverage table before queuing the task.
void cFielderAIPrivate::AssignSelectedFielderToCoverBase(int base)
{
    mLivePlay->mAssignments[mLivePlay->mTaskFielderSlot].mFlag = 1;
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
