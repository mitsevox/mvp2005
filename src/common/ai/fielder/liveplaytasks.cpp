// liveplaytasks.cpp: the fielders' live-play tasks (EA's
// /mvp2004/source/common/ai/fielder/liveplaytasks.cpp, first named at 0x802126B8). Its first edge
// is not in the binary.
#include "common/ai/fielder/liveplaytasks.h"
#include "common/ai/fielder/fielderaiprivate.h"
#include "common/ai/general/gameevent.h"
#include "common/ai/physics/ball.h"
#include "common/ai/player/player.h"
#include "common/ai/runner/runnerai.h"
#include "common/animation/animationmarkers.h"
#include "common/animation/chooser.h"

extern "C" int fn_801E8C1C(cFielderAIPrivate* ai, int slot, int* base, cPlayer** runner);
extern "C" int fn_801E8EF4(cFielderAIPrivate* ai, int slot, cPlayer** runner);
extern "C" void fn_801EFC48(cLivePlayAI* ai, int slot);
extern "C" void fn_80201864(cLivePlayAI* ai);
extern "C" void fn_802044A4(cLivePlayAI* ai, int slot, const COORD3* point, float time);
extern "C" void fn_80212550(cLivePlayAI* fielder, const COORD3* point,
                             int taskMode, int taskOption, float first, float second);
extern "C" float fn_80218DCC(cLivePlayAI* ai, cPlayer* fielder, cPlayer* receiver, int option);
extern "C" void fn_8021A53C(cLivePlayAI* ai, const COORD3* from, const COORD3* to);
extern "C" void fn_8021B430(cLivePlayAI* ai, float time, int first, int second, int, int);
extern "C" void fn_8021C24C(cLivePlayAI* fielder, cPlayer* player);
extern "C" void fn_8021D5D4(cLivePlayAI* fielder, int slot, FielderTaskRecord* record);
extern "C" int fn_80225970(cLivePlayAI* ai, float* time);
extern "C" bool fn_80226BC0(cLivePlayAI* fielder);
extern "C" bool fn_802280E0(cLivePlayAI* ai, int slot);
extern "C" int fn_802283E0(cLivePlayAI* ai, int check);
extern "C" void fn_8022A438(cLivePlayAI* ai, int base, cPlayer* runner);
extern "C" void fn_8022A580(cLivePlayAI* ai, cPlayer* runner);
extern "C" void fn_8022A71C(cLivePlayAI* ai, int base, cPlayer* player);
extern "C" void fn_8022AB14(cLivePlayAI* ai, int slot, FielderTaskRecord* record);
extern "C" void fn_802296D0(cLivePlayAI* ai, int option);
extern "C" void fn_80229EF8(cLivePlayAI* fielder, int slot, int base, int otherSlot, int option);
extern "C" int fn_80386110(cPlayerNode618* node, cAnimationState* state, unsigned int animation,
                           unsigned int event, float* time, int flags);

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

// Ranks the fielders in their slot order until they are sorted.
FielderRanking::FielderRanking(cLivePlayData* data) : LivePlayRanking(data)
{
    for (cPositionIterator it(mData->mScene, POSITIONS_FIELDERS);
         it.GetPosition() != cPositionIterator::END; ++it) {
        (mRanks + it.GetPosition())->mSlot = it.GetPosition();
        (mRanks + it.GetPosition())->mScore = 0.0f;
        (mRanks + it.GetPosition())->mDistance = 0.0f;
    }
}

// A point on the ground.
static inline COORD3 MakeGroundPoint(const float& x, const float& z)
{
    COORD3 ground = { 0.0f };
    ground.x = x;
    ground.z = z;
    return ground;
}

// The point on the ground below another.
static inline COORD3 GetGroundPoint(const COORD3& point)
{
    COORD3 ground;
    ground = MakeGroundPoint(point.x, point.z);
    return ground;
}

// Sorts by the distance to where the ball will be under control.
void FielderRanking::SortByBallDistance(int nearestFirst)
{
    COORD3 point;
    mData->mScene->mUnk700->mFielderAI->EstimateBallControlTime(&point);
    point = GetGroundPoint(point);
    SortByDistance(point, nearestFirst);
}

// Sorts by the distance along the ground to a point.
void FielderRanking::SortByDistance(const COORD3& point, int nearestFirst)
{
    for (cPositionIterator it(mData->mScene, POSITIONS_FIELDERS);
         it.GetPosition() != cPositionIterator::END; ++it) {
        int slot = it.GetPosition();
        (mRanks + slot)->mDistance =
            Sqrt(FlatDistanceSquared(Flatten(mData->GetDefender(slot)->GetPosition()), point));
    }
    if (nearestFirst)
        qsort(mRanks, 9, sizeof(LivePlayRank), CompareLivePlayScoresAndDistances);
    else
        qsort(mRanks, 9, sizeof(LivePlayRank), CompareLivePlayScoresAndDistancesDescending);
    mSorted = 1;
}

// Ranks the bases in their own order until they are sorted.
BaseRanking::BaseRanking(cLivePlayData* data) : LivePlayRanking(data)
{
    for (FieldBase base = BASE_FIRST; base <= BASE_HOME; ++base) {
        mRanks[base].mBase = base;
        mRanks[base].mScore = 0.0f;
        mRanks[base].mDistance = 0.0f;
    }
}

// Sorts by the distance from a fielder.
void BaseRanking::SortByDistance(int slot)
{
    COORD3 position = Flatten(mData->mDefenders[slot]->GetPosition());
    for (FieldBase base = BASE_FIRST; base <= BASE_HOME; ++base)
        mRanks[base].mDistance = Length(Subtract(kBasePositions[base], position));
    qsort(mRanks, NUM_BASES, sizeof(BaseRank), CompareLivePlayBaseScoresAndDistances);
    mSorted = 1;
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

// Sorts the assignment options: 7 always first, then 1, then the rest. The last two go by time, or
// by distance when the times are within a hundredth of a second of each other.
int CompareAssignmentOptions(const void* left, const void* right)
{
    const AssignmentOption* a = (const AssignmentOption*)left;
    const AssignmentOption* b = (const AssignmentOption*)right;
    if (a->mUnk4 == 7)
        return -1;
    if (b->mUnk4 == 7)
        return 1;
    bool close = Abs(a->mUnkC - b->mUnkC) < 0.01f;
    if (a->mUnk4 == 1) {
        if (b->mUnk4 != 1)
            return -1;
        if (close) {
            if (a->mUnk10 > b->mUnk10)
                return 1;
            if (a->mUnk10 < b->mUnk10)
                return -1;
            return 0;
        }
        if (a->mUnkC > b->mUnkC)
            return 1;
        return -1;
    }
    if (b->mUnk4 == 1)
        return 1;
    if (!close) {
        if (a->mUnkC > b->mUnkC)
            return 1;
        return -1;
    }
    if (a->mUnk10 > b->mUnk10)
        return 1;
    if (a->mUnk10 < b->mUnk10)
        return -1;
    return 0;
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

// Puts a fielder on the ball: which one, when they get to it and where.
void LivePlaySituation::SelectFielder(int slot, float time, const COORD3& point)
{
    mSelectedFielderSlot = slot;
    mUnk78 = time;
    mUnk7C = point;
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

// Gives the selected fielder task 1, which the pitcher starts each pitch with.
void cLivePlayAI::QueueTask1()
{
    mTaskFielder->Add()->SetCode(1, 1);
}

// Gives a fielder who has no task yet, and is still in their stance, a task before the play is up.
void cLivePlayAI::QueueFacingTaskIfReady(float time, int mode, const COORD3* point, int first,
                                         int second)
{
    if (mSituation.mUnk0 == 1 && mTaskFielder->mList.mCount <= 0
        && IsAnimationCode3_4_7Or16(GetDefender(mTaskFielderSlot), 0))
        QueueFacingTask(time, mode, point, first, second);
}

// Queues the task when the ball will be caught within a distance of the selected fielder.
void cLivePlayAI::Unk802138AC(float distance, int mode, int option)
{
    cPlayer* fielder = GetDefender(mTaskFielderSlot);
    float away = Length(Subtract(fielder->mPosition, mSituation.mUnk7C));
    if (away < distance)
        fn_8021354C(this, mode, option);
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
        QueueWatchTask(-1.0f, 1, 2);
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

// Whether the selected fielder can leave the ball to cover a base: the tracked fielder is on it, or
// it will be caught over 115 feet from the base and over 175 feet from home.
bool cLivePlayAI::Unk802142C8(int base)
{
    const float nearBase = 1380.0f * 1380.0f;
    const float nearHome = 2100.0f * 2100.0f;
    if (mTaskFielderSlot == INFIELD_PITCHER || mTaskFielderSlot == INFIELD_FIRSTBASE)
        return false;
    if (base == 0)
        return false;
    bool tracked = GetTrackedFielderSlot() != -1;
    if (tracked)
        return true;
    float baseDistance = GroundLengthSquared(Subtract(mSituation.mUnk7C, kBasePositions[base]));
    const float homeDistance = base == 3 ? baseDistance
        : GroundLengthSquared(Subtract(mSituation.mUnk7C, kBasePositions[3]));
    if (homeDistance > nearHome && baseDistance > nearBase)
        return true;
    return false;
}

// Covers a base if the ball is far enough from it, and otherwise backs up the other base.
void cLivePlayAI::CoverBaseOrFallback(int base, int fallbackBase)
{
    if (Unk802142C8(base) == 1 && GetTrackedFielderSlot() == -1)
        fn_80219B8C(this, base);
    else if (fallbackBase != -1)
        QueueAlternateBaseTask(fallbackBase, 2, 3);
    else
        QueueWatchTask(-1.0f, 1, 2);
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
    QueueWatchTask(-1.0f, 1, 2);
}

// Gives the left fielder a deep backup point near the foul line.
void cLivePlayAI::QueueLeftFieldBackup(int taskMode, int taskOption)
{
    COORD3 point = { 2496.0f, 0.0f, 108.0f };
    fn_80212550(this, &point, taskMode, taskOption, -1.0f, -1.0f);
    QueueWatchTask(-1.0f, 1, 2);
}

// Gives the right fielder a deep backup point near the foul line.
void cLivePlayAI::QueueRightFieldBackup(int taskMode, int taskOption)
{
    COORD3 point = { 84.0f, 0.0f, 2388.0f };
    fn_80212550(this, &point, taskMode, taskOption, -1.0f, -1.0f);
    QueueWatchTask(-1.0f, 1, 2);
}

// Has the selected fielder stand for so many seconds, facing the ball in mode 1 or else the point.
void cLivePlayAI::QueueFacingTask(float time, int mode, const COORD3* point, int first, int second)
{
    if (time > 0.0f) {
        FielderTask* task = mTaskFielder->Add();
        task->SetCode(1, 3);
        task->mUnkC = second;
        task->mUnk8 = first;
        task->mUnk80 = mScene->GetFrameTime() + time;
        cPlayer* fielder = GetDefender(mTaskFielderSlot);
        if (mode == 1) {
            task->mUnk50 = Subtract(mBall->mPosition, fielder->mPosition);
            task->mUnk50.y = 0.0f;
            task->mUnk94 = 1;
        } else if (point) {
            task->mUnk50 = Subtract(*point, fielder->mPosition);
            task->mUnk50.y = 0.0f;
            task->mUnk94 = 1;
        }
    }
}

// Has the selected fielder stand and watch the play, for so many seconds when time is not negative.
// They face the ball, or whoever its holder is about to throw to.
void cLivePlayAI::QueueWatchTask(float time, int first, int second)
{
    cPlayer* fielder = GetTaskPlayer();
    cBallActor* ball = mBall;
    FielderTask* task = mTaskFielder->Add();
    task->SetCode(23, 3);
    task->mUnk9C = 1;
    if (time > 0.0f)
        task->mUnk80 = mScene->GetFrameTime() + time;
    else
        task->mUnk80 = -1.0f;
    task->mUnkC = second;
    task->mUnk8 = first;
    task->mUnk94 = 1;
    cPlayer* holder = ball->mAttachedPlayer;
    if (holder == fielder) {
        task->mUnk50 = Subtract(gZeroCoord3, kMoundPosition);
    } else if (holder) {
        if (IsAnimationCode28Or29(holder, 0) == 1) {
            cPlayer* other = holder->mPlayer918;
            if (other)
                task->mUnk50 = Subtract(other->mPosition, fielder->mPosition);
        }
    } else {
        task->mUnk50 = Subtract(ball->mPosition, fielder->mPosition);
    }
    task->mUnk50.y = 0.0f;
}

// The square of the distance between two points.
static inline float DistanceSquared(const COORD3& a, const COORD3& b)
{
    return LengthSquared(Subtract(a, b));
}

// How far a fielder deep in the field has to throw: 1 for a throw within 170 feet, 2 for a longer
// one, 0 for a fielder within 160 feet of home plate.
int cLivePlayAI::GetThrowDepth(cPlayer* player, COORD3 point)
{
    if (mScene->mMode == 9)
        return 0;
    const float nearHome = 1920.0f * 1920.0f;
    COORD3 position = player->mPosition;
    float homeDistance = DistanceSquared(kBasePositions[BASE_HOME], position);
    if (homeDistance < nearHome)
        return 0;
    float distance = DistanceSquared(point, position);
    const float longThrow = 2040.0f * 2040.0f;
    if (distance > longThrow)
        return 2;
    return 1;
}

// Queries the current animation for the range used by the close-fielding check.
bool cLivePlayAI::UsesWideFieldingRange(cPlayer* player)
{
    return Unk8026DC5C(player, 0);
}

// Whether the target is within 25 feet of a player, or 30 feet with wide.
bool cLivePlayAI::IsWithinFieldingRange(const cPlayer* player, COORD3 target, int wide)
{
    COORD3 position = player->mPosition;
    COORD3 point = target;
    const float normalLimit = 300.0f * 300.0f;
    const float wideLimit = 360.0f * 360.0f;
    float limit;
    if (wide == 1)
        limit = wideLimit;
    else
        limit = normalLimit;
    float distance = FlatDistanceSquared(point, position);
    return distance < limit;
}

// Picks how a fielder throws on a play with the runner from first still coming. Returns 0 when it
// is some other play.
int cLivePlayAI::Unk80215F40(cPlayer* player, int, int, int kind, int* choice)
{
    *choice = 0;
    cPlayer* runner = mScene->mPlayers[kSlotRunnerFirst];
    if (runner == 0 || runner->mSafeTime != 0.0f || (kind != 1 && kind != 2))
        return 0;
    bool code32 = IsAnimationCode32(player, 0);
    if (Unk8026DB3C(player, 0) == 1 && ChooseDoublePlayTurn(player, runner) == 23)
        *choice = 4;
    else if (kind == 1)
        *choice = 1;
    else
        *choice = 2;
    return 1;
}

// Whether a fielder can flip the ball to a point within 120 feet.
bool cLivePlayAI::Unk80216014(cPlayer* player, COORD3 point, int depth, int user, int hurry,
                              int wide)
{
    if (wide == 1 || depth != 0)
        return false;
    if (user == 0 && hurry != 0)
        return false;
    COORD3 position = player->mPosition;
    COORD3 target = point;
    const float reach = 1440.0f * 1440.0f;
    if (!IsAnimationCode22Or25(player, 0))
        return false;
    return DistanceSquared(target, position) <= reach;
}

// Whether a fielder within 125 feet of the target can toss the ball without a full throw, going by
// the animation they are in.
bool cLivePlayAI::Unk80216134(cPlayer* player, COORD3 point, int depth, int user, int hurry,
                              int wide)
{
    if (depth != 0)
        return false;
    if (hurry != 0 && player->mInt460 != INFIELD_PITCHER)
        return false;
    cPlayerNode618* node = (cPlayerNode618*)player->mNodes618[0];
    unsigned int animation = node->mKindId;
    COORD3 position = player->mPosition;
    COORD3 target = point;
    if (!IsAnimationCode24(player, 0))
        return false;
    if (mScene->mBall->mPosition.y > 36.0f)
        return false;
    float distance = DistanceSquared(target, position);
    const float reach = 1500.0f * 1500.0f;
    const float pitcherReach = 600.0f * 600.0f;
    if (distance > reach)
        return false;
    if (player->mSlot == INFIELD_PITCHER && distance > pitcherReach)
        return false;
    float time = 0.0f;
    cChooseTarget start;
    start.Set(player);
    if (!(fn_80386110(node, &start, animation, 0xFF18E0CC, &time, 0) & 0x10000))
        return false;
    return true;
}

// Whether a middle infielder with no base to cover has just caught a throw, or is about to.
bool cLivePlayAI::IsMiddleInfielderReceiving(cPlayer* player, int wide)
{
    int slot = player->mInt460;
    if (wide == 1)
        return false;
    if (slot != INFIELD_SHORTSTOP && slot != INFIELD_SECONDBASE)
        return false;
    if (mSituation.mBaseAssignments90.FindLastAssignedBase(slot) != -1)
        return false;
    cBallActor* ball = player->mScene->mBall;
    if (ball->mAttachedPlayer == player) {
        if (ball->mUnk390 != 3)
            return false;
    } else if (ball->mUnk38C != 3 || (cPlayer*)ball->mUnk374 != player) {
        return false;
    }
    return true;
}

// Looks up the throwing animation the user's fielder makes, by their hurry, the depth and how far
// they can reach.
int cLivePlayAI::Unk8021638C(cPlayer*, int hurry, int depth, int wide)
{
    int animations[2][3][2] = {
        { { 5, 3 }, { 4, 2 }, { 8, 6 } },
        { { 5, 3 }, { 4, 2 }, { 9, 7 } }
    };
    int hand = wide == 1;
    int column = 0;
    int row = 0;
    switch (depth) {
    case 2:
        column = 0;
        break;
    case 1:
        column = 1;
        break;
    case 0:
        column = 2;
        break;
    }
    switch (hurry) {
    case 0:
        row = 0;
        break;
    case 1:
        row = 1;
        break;
    }
    return animations[row][column][hand];
}

// The same lookup for a fielder the computer moves. The pitcher and the catcher have some of
// their own.
int cLivePlayAI::Unk8021646C(cPlayer* player, int hurry, int depth, int wide)
{
    int animations[3][3][2] = {
        { { 5, 3 }, { 4, 2 }, { 8, 6 } },
        { { 5, 3 }, { 4, 2 }, { 9, 7 } },
        { { 5, 5 }, { 4, 4 }, { 9, 9 } }
    };
    int hand = wide == 1;
    int column = 0;
    int row = 0;
    switch (depth) {
    case 2:
        column = 0;
        break;
    case 1:
        column = 1;
        break;
    case 0:
        column = 2;
        break;
    }
    switch (hurry) {
    case 0:
        row = 0;
        break;
    case 1:
        row = 1;
        break;
    case 2:
        row = 2;
        break;
    }
    int animation = animations[row][column][hand];
    if (player->mSlot == INFIELD_PITCHER && animation == 6)
        animation = 7;
    if (player->mSlot == INFIELD_CATCHER && animation == 8)
        animation = 9;
    return animation;
}

// Chooses how a fielder throws to a point. A pickoff and a few other kinds of throw have their own
// animations, and the rest go by the distance and the time there is.
int cLivePlayAI::ChooseThrowAnimation(cPlayer* player, COORD3 target, int base, int hurry,
                                      int kind)
{
    int choice = 0;
    int animation = 1;
    if (kind == 10 || kind == 11) {
        bool step = kind == 11;
        cPlayer* runner = mScene->mUnk700->mRunnerAI->GetLeadingRunnerBySlot();
        if (runner == 0 || runner->mSlot == kSlotBatter)
            animation = 9;
        else if (base == BASE_FIRST)
            animation = step == 1 ? 20 : 17;
        else if (base == BASE_SECOND)
            animation = step == 1 ? 22 : 19;
        else
            animation = step == 1 ? 21 : 18;
    } else if (kind == 5) {
        animation = 9;
        if (player->mSlot == INFIELD_CATCHER &&
            ((cPlayerNode618*)player->mNodes618[0])->mKindId == 0xC3FB7E21)
            animation = 27;
    } else if (kind == 6) {
        animation = 30;
    } else if (kind == 3) {
        animation = 28;
    } else if (kind == 4) {
        animation = 29;
    }
    if (animation == 1) {
        int user = IsUserFielding() == 1;
        int depth = GetThrowDepth(player, target);
        int wide = UsesWideFieldingRange(player);
        if (Unk80216014(player, target, depth, user, hurry, wide) == 1) {
            animation = 12;
        } else if (IsWithinFieldingRange(player, target, wide) == 1) {
            animation = wide == 1 ? 11 : 10;
        } else if (Unk80215F40(player, user, hurry, kind, &choice) == 1) {
            if (choice == 1)
                animation = 23;
            else
                animation = choice == 4 ? 26 : 24;
        } else if (Unk80216134(player, target, depth, user, hurry, wide) == 1) {
            animation = 13;
        } else if (IsMiddleInfielderReceiving(player, wide) == 1) {
            animation = hurry == 0 ? 8 : 9;
        } else if (user == 1) {
            animation = Unk8021638C(player, hurry, depth, wide);
        } else {
            animation = Unk8021646C(player, hurry, depth, wide);
        }
    }
    return animation;
}

// Replaces the planned task with a close-range choice if the target is within reach.
void cLivePlayAI::ChooseCloseFieldingTask(cPlayer* player, const COORD3* target, int* taskCode)
{
    int wide = UsesWideFieldingRange(player);
    if (IsWithinFieldingRange(player, *target, wide) == 1)
        *taskCode = wide == 1 ? 11 : 10;
}

// Whether the fielder covering second can turn a double play on the runner from first.
bool cLivePlayAI::CanTurnDoublePlay(cPlayer* player, int play)
{
    int coverSlot = mSituation.mBaseAssignments90.mSlots[BASE_SECOND];
    cPlayer** players = player->mScene->mPlayers;
    cPlayer* batter = players[kSlotBatter];
    cPlayer* runner = players[kSlotRunnerFirst];
    int outs = mScene->mBackend->mGame.mState->mState.mOuts;
    if (play == 7 && outs <= 1 && batter && runner && !runner->IsSafe()
        && runner->GetInt30() == 1 && player->mInt460 == coverSlot)
        return true;
    return false;
}

// Picks how a fielder turns a double play at second: 23 when they have over 0.8 seconds on the
// runner, else 22.
int cLivePlayAI::ChooseDoublePlayTurn(cPlayer* player, cPlayer* runner)
{
    float runnerTime = runner->GetRunTime(kBasePositions[BASE_SECOND], 3, 6);
    float playerTime = 0.0f;
    if (FlatDistanceSquared(player->mPosition, kBasePositions[BASE_SECOND]) > 36.0f * 36.0f)
        playerTime = player->GetRunTime(kBasePositions[BASE_SECOND], 3, 6);
    float lead = runnerTime - playerTime;
    const float needed = 0.8f;
    if (lead > needed)
        return 23;
    return 22;
}

// Has the selected fielder hold the ball for a throw to another fielder at a base.
void cLivePlayAI::QueueTask3(int slot, int base, int otherSlot)
{
    FielderTask* task = mTaskFielder->Add();
    task->SetCode(3, 0);
    task->mTargetPlayer = GetDefender(otherSlot);
    task->mTargetBase = base;
    task->mUnk9C = 1;
}

// Backs up the base on the line of a throw from the ball holder.
void cLivePlayAI::Unk8021A4A0(int base)
{
    COORD3 from = Flatten(mBall->mAttachedPlayer->mPosition);
    COORD3 to = kBasePositions[base];
    fn_8021A53C(this, &from, &to);
}

// Has the selected fielder react to the batted ball that hurt them.
void cLivePlayAI::QueueHurtTask(int kind)
{
    FielderTask* task = mTaskFielder->Add();
    task->SetCode(40, 47);
    task->mUnk9C = 0;
    task->mUnk88 = -1.0f;
    task->mUnk80 = -1.0f;
    task->mUnkD4 = kind;
}

// Holds a fielder with nothing to do for so many seconds.
void cLivePlayAI::QueueTask38(float time)
{
    if (mTaskFielder->mList.mCount == 0) {
        FielderTask* task = mTaskFielder->Add();
        task->SetCode(38, 0);
        task->mUnk9C = 0;
        task->mUnk80 = mScene->GetFrameTime() + time;
    }
}

// Has the selected fielder keep facing the ball and look out for something to do.
void cLivePlayAI::QueueTask41()
{
    FielderTask* task = mTaskFielder->Add();
    task->SetCode(41, 0);
    task->mUnk9C = 1;
}

// Replaces the selected fielder's tasks using the first task's base and target player.
void cLivePlayAI::RebuildBaseTaskWithTargetPlayer(int slot, FielderTaskRecord* record)
{
    FielderTask& task = record->mList.mTasks[0];
    SelectTaskFielder(slot);
    ClearSelectedTasks(0, 1);
    fn_80229EF8(this, slot, task.mTargetBase, task.mTargetPlayer->mInt460, 0);
    QueueTask41();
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

// Task 32 holds until the fielder's throw is on its way, or they have the ball.
void cLivePlayAI::UpdateTask32(int slot, FielderTaskRecord* record)
{
    cPlayer* fielder = GetDefender(slot);
    bool thrown = mBall->mUnk38C == 3;
    if (thrown == 1) {
        record->mList.mTasks[0].ResetOptions();
        ClearBothBaseAssignments(slot);
        SelectTaskFielder(slot);
        ClearSelectedTasks(1, 1);
        fn_8021B430(this, 1.0f, 1, 1, 0, 0);
    } else if (mBall->mAttachedPlayer == fielder) {
        ClearBothBaseAssignments(slot);
        RefreshFielderAssignments(slot, 0);
    }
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

// Tells the game that a fielder has begun to chase a runner, once a play.
void cLivePlayAI::RaiseChaseRunner(cPlayer* fielder, cPlayer* runner)
{
    if (mSituation.mUnk44 == 0 && mSituation.mUnk40 == 1 && runner->GetFlag04_3() == 1) {
        cChaseRunnerEvent event;
        event.SetRunner(runner);
        event.SetFielder(fielder);
        fn_8037893C(&mScene->mSceneEventNode, event.mCode, &event, 0, 0);
        mSituation.mUnk44 = 1;
    }
}

// Task 27 works out when the fielder will be done with their part of the play.
void cLivePlayAI::UpdateTask27(int slot, FielderTaskRecord* record)
{
    FielderTask& task = record->mList.mTasks[0];
    cPlayer* fielder = GetDefender(slot);
    if (task.mUnkA4 == 1) {
        if (task.mUnk80 < 0.0f)
            task.mUnk80 = fielder->GetActionTime(task.mUnk38, task.mUnkC, task.mUnk10)
                + mScene->GetFrameTime() + 1.0f / 30.0f;
        task.mUnkA4 = 0;
    }
}

// Task 28 lasts until a fielder has the ball. If it is this one, they get a new task at once.
void cLivePlayAI::UpdateTask28(int slot, FielderTaskRecord* record)
{
    FielderTask& task = record->mList.mTasks[0];
    cBallActor* ball = mBall;
    if (task.mUnkA4 == 1) {
        fn_802044A4(this, slot, &task.mUnk44, task.mUnk84);
        task.mUnkA4 = 0;
    }
    if (ball->mAttachedPlayer) {
        if (ball->mAttachedPlayer == GetDefender(slot)) {
            mSituation.mSelectedFielderSlot = -1;
            mSituation.mUnk0 = 4;
            ClearTrackedFielderSlot(slot);
            RefreshFielderAssignments(slot, 0);
        } else {
            task.ResetOptions();
        }
    }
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

// Moves the outfielders backing up the play that it can do without to the backup points, farthest
// first.
void cLivePlayAI::TrimOutfieldBackups()
{
    int count = 0;
    int limit = 2;
    if (!IsOutsideOutfield(mSituation.mSelectedFielderSlot) || mScene->GetControllerSlot(4) == -1)
        limit = 1;
    for (cPositionIterator it(mScene, POSITIONS_OUTFIELD);
         it.GetPosition() != cPositionIterator::END; ++it) {
        cPlayer* player = GetDefender(it.GetPosition());
        FielderTaskRecord* record = GetTasks(it.GetPosition());
        if (player->mFlag71C_1000)
            continue;
        if (record->mList.mCount && record->mList.mTasks[0].mCode == 29) {
            count++;
            if (count > limit) {
                FielderRanking ranking(this);
                ranking.SortByBallDistance(1);
                for (int i = 8; i >= 0; i--) {
                    int slot = ranking.mRanks[i].mSlot;
                    FielderTaskRecord* other = GetTasks(slot);
                    if (other->mList.mCount > 0 && other->mList.mTasks[0].mCode == 29) {
                        SelectTaskFielder(slot);
                        count--;
                        ClearSelectedTasks(1, 1);
                        QueueOutfieldBackup(2, 2);
                        break;
                    }
                }
            }
        }
    }
}

// Picks the fielder other than the one on the ball who could get to it first, or -1.
int cLivePlayAI::ChooseFirstCatchSlot()
{
    int best = -1;
    int bestIndex = 10;
    FielderRanking ranking(this);
    ranking.SortByBallDistance(0);
    int current = mSituation.mSelectedFielderSlot;
    bool currentOutfield =
        current >= NUM_INFIELDERS && current <= NUM_INFIELDERS + OUTFIELD_RIGHT;
    float now = mScene->GetFrameTime();
    for (int i = 0; i < 9; i++) {
        int slot = ranking.mRanks[i].mSlot;
        bool outfield = slot >= NUM_INFIELDERS && slot <= NUM_INFIELDERS + OUTFIELD_RIGHT;
        if (slot == current)
            continue;
        if (currentOutfield && !outfield)
            continue;
        if (current == INFIELD_SECONDBASE && slot == INFIELD_FIRSTBASE)
            continue;
        if (current == INFIELD_SHORTSTOP && slot == INFIELD_THIRDBASE)
            continue;
        COORD3 point = gZeroCoord3;
        float time = 10000.0f;
        int index = -1;
        if (mPredictions.mPositions[slot].mUnk18 > 0.0f) {
            point = mPredictions.mPositions[slot].mUnk8;
            time = mPredictions.mPositions[slot].mUnk18;
            index = mPredictions.mPositions[slot].mUnk1C;
        }
        if (index < 0 || index > mPredictions.mPositions[slot].mUnk48) {
            point = mPredictions.mPositions[slot].mUnk38;
            time = mPredictions.mPositions[slot].mUnk44;
            index = mPredictions.mPositions[slot].mUnk48;
        }
        time -= now;
        if (index < bestIndex) {
            float arrival = GetDefender(slot)->GetFieldingTime(point, &point, 3, 10, 0, 0);
            float slack = 0.75f;
            if (arrival <= time + slack) {
                best = slot;
                bestIndex = index;
            } else {
                time -= now;
            }
        }
    }
    return best;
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

// Lets the user's fielder go to help at the base a throw is on its way to. Returns whether they go.
bool cLivePlayAI::FollowThrowToBase(int slot)
{
    cBallActor* ball = mScene->mBall;
    cPlayer* receiver = (cPlayer*)ball->mUnk374;
    if (ball->mAttachedPlayer == 0 && receiver) {
        int base = mSituation.mBaseAssignments90.FindLastAssignedBase(receiver->mInt460);
        SelectTaskFielder(slot);
        if (IsUserFielding() == 1 && (base != 3 || GetAdditionalFielderSlot() == -1)) {
            ClearSelectedTasks(0, 0);
            fn_8022A71C(this, base, ball->mUnk378);
            QueueTask41();
            return true;
        }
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
                QueueTask41();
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

// Hands the ball holder to the user. Returns false when the user is not in the field.
bool cLivePlayAI::GiveBallHolderToUser(int start)
{
    if (!IsUserFielding())
        return false;
    int slot = mBall->mAttachedPlayer->mInt460;
    mFielderAI->ClearSecondaryFielderSlots();
    mFielderAI->ClearPrimaryFielderSlots();
    mFielderAI->AddPrimaryFielderSlot(slot);
    SelectTaskFielder(slot);
    ClearSelectedTasks(1, 1);
    QueueTask43(start);
    return true;
}

// Carries out the throw or the chase the user has asked of a fielder. Returns whether they asked.
bool cLivePlayAI::ApplyUserBaseCommand(int slot)
{
    bool applied = false;
    int base = -1;
    cPlayer* runner = 0;
    if (fn_801E8C1C(mFielderAI, slot, &base, &runner) == 1) {
        applied = true;
        SelectTaskFielder(slot);
        ClearSelectedTasks(0, 0);
        fn_8022A438(this, base, runner);
    } else if (fn_801E8EF4(mFielderAI, slot, &runner) == 1) {
        applied = true;
        SelectTaskFielder(slot);
        ClearSelectedTasks(0, 0);
        fn_8022A580(this, runner);
    }
    return applied;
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

// Puts the selected fielder on the user's catch point, and with start sets them off at once.
void cLivePlayAI::QueueTask43(int start)
{
    FielderTask* task = mTaskFielder->Add();
    task->SetCode(43, 3);
    task->mUnk9C = 1;
    task->mUseSelectedCatchPoint = 1;
    task->mUnk80 = -1.0f;
    if (start == 1)
        fn_8022AB14(this, mTaskFielderSlot, mTaskFielder);
}

// Rates how pressing a throw to another fielder is: 2 for an outfielder with little on it, 1 or 0
// for the rest.
int cLivePlayAI::Unk80229E50(int slot, int, int otherSlot, int option)
{
    cPlayer* fielder = GetDefender(slot);
    float chance = fn_80218DCC(this, fielder, GetDefender(otherSlot), option);
    const float low = 0.4f;
    const float high = 0.85f;
    if (chance < low && fielder->IsOutfieldSlot() == 1)
        return 2;
    return chance <= high;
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
