// liveplaytasks.cpp: the fielders' live-play tasks (EA's
// /mvp2004/source/common/ai/fielder/liveplaytasks.cpp, first named at 0x802126B8). Its first edge
// is not in the binary. The __LINE__ values are EA's, set with #line.
#include "common/ai/fielder/liveplaytasks.h"
#include "common/ai/fielder/fielderaiprivate.h"
#include "common/ai/fielder/fieldergamecannon.h"
#include "common/ai/general/gameevent.h"
#include "common/ai/physics/ball.h"
#include "common/ai/player/player.h"
#include "common/ai/runner/runnerai.h"
#include "common/ai/scenes/scenestates.h"
#include "common/ai/umpire/umpireai.h"
#include "common/animation/actiongoal2.h"
#include "common/animation/animationmarkers.h"
#include "common/animation/catchgoal.h"
#include "common/animation/chooser.h"
#include "common/animation/userpickupballgoal.h"
#include "common/camera/camerasettings.h"
#include "common/camera/cameraview.h"
#include "common/camera/presentationcamera.h"
#include "common/clamp.h"
#include "common/interface/pitchmeter.h"
#include "gamelib/corelib/geometry.h"
#include "gc/exception/floatcolor.h"
#include "gc/exception/positioniterator.h"

int CompareLivePlayAngles(const void* left, const void* right);
float AngleBetweenVectors(const COORD3& first, const COORD3& second);
extern bool gDisableEndPlayTimer;

// The play time at which a player's action picks the ball up, or -1 when they are not picking it up.
static inline float GetPickupTime(cPlayer* player)
{
    cPlayerAction* action = player->GetFirstAction();
    cUserPickupBallGoal* goal = action ? action->GetPickup() : 0;
    if (goal != 0)
        return goal->GetPickupTime();
    return -1.0f;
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

// An empty candidate has no base, runner or point, and 99 seconds to spare.
void cOutCandidates::Candidate::Reset()
{
    mBase = -1;
    mKind = 0;
    mMargin = 99.0f;
    mInTime = 0;
    mForced = 0;
    mUnk14 = 0;
    mByRelay = 0;
    mChancePlay = 0;
    mRunner = 0;
    mUnk28 = -1;
    mPoint = gNoCoords;
}

// Discards the previous selection and restores the defaults for a new play.
void cOutCandidates::Reset()
{
    ResetSelection();
    float initialValue = -99.0f;
    mUnkC0 = 0;
    mWatchTime = initialValue;
}

// Empties the list of candidates and forgets which update chose them.
void cOutCandidates::ResetSelection()
{
    mCount = 0;
    mCurrent = 0;
    Candidate* entry = mEntries;
    for (int i = 0; i < 3; ++i, ++entry)
        entry->Reset();
    mNoOut = 0;
    mNotClose = 0;
    mUnkBC = 0;
    mUnkC4.Clear();
}

// Forgets which candidates are the runner from first and the batter.
void cOutCandidates::ClearFirstAndBatter()
{
    Candidate* entry = mEntries;
    for (int i = 0; i < 3; i++, entry++)
        entry->mFirstAndBatter = 0;
}

// The runner of the current candidate, or 0.
cPlayer* cOutCandidates::GetRunner()
{
    return mEntries[mCurrent].mRunner;
}

// The point of the current candidate, in field coordinates.
COORD3 cOutCandidates::GetPoint()
{
    return mEntries[mCurrent].mPoint;
}

// The base where the fielders may get the current candidate, or -1.
int cOutCandidates::GetBase()
{
    return mEntries[mCurrent].mBase;
}

// The base of the candidate after the current one, or -1 at the end.
int cOutCandidates::GetNextBase()
{
    int next = mCurrent + 1;
    if (next < mCount)
        return mEntries[next].mBase;
    return -1;
}

// How the fielders may get the current candidate, an eOutKind.
int cOutCandidates::GetKind()
{
    return mEntries[mCurrent].mKind;
}

// Whether the runner of the current candidate is forced to the base.
int cOutCandidates::IsForced()
{
    return mEntries[mCurrent].mForced;
}

// How many seconds before the runner the ball is at the base.
float cOutCandidates::GetMargin()
{
    return mEntries[mCurrent].mMargin;
}

// Whether the throw for the current candidate goes by way of another fielder.
int cOutCandidates::IsByRelay()
{
    return mEntries[mCurrent].mByRelay;
}

// Returns the result tested before choosing the fallback fielding path.
int cOutCandidates::GetChancePlay()
{
    return mEntries[mCurrent].mChancePlay;
}

// Whether the current candidate is part of a double play on the runner from first and the batter.
int cOutCandidates::IsFirstAndBatter()
{
    return mEntries[mCurrent].mFirstAndBatter;
}

// Sorts the assignment options: 7 always first, then 1, then the rest. The last two go by time, or
// by distance when the times are within a hundredth of a second of each other.
int CompareAssignmentOptions(const void* left, const void* right)
{
    const AssignmentOption* a = (const AssignmentOption*)left;
    const AssignmentOption* b = (const AssignmentOption*)right;
    if (a->mKind == OPTION_COMEBACKER)
        return -1;
    if (b->mKind == OPTION_COMEBACKER)
        return 1;
    bool close = Abs(a->mRankTime - b->mRankTime) < 0.01f;
    if (a->mKind == OPTION_CATCH) {
        if (b->mKind != OPTION_CATCH)
            return -1;
        if (close) {
            if (a->mDistance > b->mDistance)
                return 1;
            if (a->mDistance < b->mDistance)
                return -1;
            return 0;
        }
        if (a->mRankTime > b->mRankTime)
            return 1;
        return -1;
    }
    if (b->mKind == OPTION_CATCH)
        return 1;
    if (!close) {
        if (a->mRankTime > b->mRankTime)
            return 1;
        return -1;
    }
    if (a->mDistance > b->mDistance)
        return 1;
    if (a->mDistance < b->mDistance)
        return -1;
    return 0;
}

// Empties the forecast: nobody runs.
void RunnerForecast::Reset()
{
    mBase = -1;
    mLastBase = -1;
    mNextBase = -1;
    mForceBase = -1;
    mAdvancing = 0;
    mOffBase = 0;
    mTime = 99.0f;
    mNextTime = 99.0f;
    mProgress = -1.0f;
    mPlayer = 0;
}

// Forgets the throws to the base.
void BaseThrowTimes::Reset()
{
    mByRelay = 0;
    mUnk4 = 0;
    mDirect = 0;
    mTime = -99.0f;
    mDirectTime = mRelayTime = -99.0f;
    mFirstRelease = -99.0f;
    mFirstFlight = -99.0f;
    mSecondRelease = -99.0f;
    mSecondFlight = -99.0f;
    mDirectRelease = -99.0f;
    mDirectFlight = -99.0f;
}

// Forgets the run to the base.
void BaseRunTimes::Reset()
{
    mBaseTime = -99.0f;
    mPathTime = -99.0f;
    mPathPoint = gNoCoords;
    mPathShare = -1.0f;
}

// Nobody covers the base.
void BaseCoverTimes::Reset()
{
    mTime = -99.0f;
    mSlot = -1;
    mInTime = 0;
    mLate = 0;
}

// No out to be made on the runner.
void RunnerOutChance::Reset()
{
    mBase = -1;
    mKind = 0;
    mInTime = 0;
    mTime = -99.0f;
    mRunner = 0;
    mForced = 0;
    mClose = 0;
    mNotClose = 0;
    mByRelay = 0;
    mMargin = -99.0f;
    mBallDistance = 100000000.0f;
    mUnk24 = 0;
    mPoint = gNoCoords;
}

// Forgets every base and every runner.
void LivePlayEstimates::Reset()
{
    for (int i = 0; i < 4; i++) {
        mRunners[i].Reset();
        mThrowTimes[i].Reset();
        mRunTimes[i].Reset();
        mCoverTimes[i].Reset();
    }
    for (ePlayerSlot slot = kSlotBatter; slot <= kSlotRunnerThird; ++slot) {
        GetRunner(slot)->Reset();
        GetOutChance(slot)->Reset();
    }
    mForceChance = 0;
    mOutInTime = 0;
    mUnk10 = -1;
    mUnkC = -1;
    mRunnerCount = 0;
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
    mInRundown = 0;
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
    mPlayPriority = PRIORITY_NORMAL;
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
    mEstimates.Reset();
    mUnk5EC.Reset();
    mRundown.Clear();
    mUnk44 = 0;
    mOutCandidates.Reset();
    mBaseTimes.Clear();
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

// Has the selected fielder go to a point and face it.
void cLivePlayAI::QueueTask27(const COORD3* point, float first, float second, int taskMode,
                              int taskOption)
{
    cPlayer* fielder = GetDefender(mTaskFielderSlot);
    FielderTask* task = mTaskFielder->Add();
    task->SetCode(27, 5);
    task->mUnkC = taskOption;
    task->mUnk8 = taskMode;
    task->mUnk9C = 1;
    task->mUnk38 = *point;
    task->mUnk88 = first;
    task->mUnk80 = second;
    task->mUnk94 = 1;
    task->mUnk50 = Subtract(*point, fielder->mPosition);
}

// Has the selected fielder run after a home run. They go to a point ten feet short of where the
// ball is 0.2 seconds before it goes over the wall, and then watch it for two to three seconds.
// For a ball more than 60 feet up as it goes over the wall they only jog. When the user takes the
// fielder over, nothing is queued.
void cLivePlayAI::ChaseHomeRun(int pace)
{
    cBallActor* ball = mBall;
    const float high = 720.0f;
    if (mPredictions.mOverWallPoint.y > high)
        pace = kPaceJog;
    const float before = 0.2f;
    float left = mPredictions.mOverWallTime - mScene->GetFrameTime();
    float time = left - before;
    COORD3 point = ball->GetPositionAfter(time);
    SubtractFrom(point, Scale(
        Normalize(Subtract(point, GetDefender(mTaskFielderSlot)->mPosition)), 120.0f));
    mSituation.mUnk7C = ball->GetPositionAfter(time);
    if (StartUserCatch(mTaskFielderSlot, mPredictions.mOverWallTime, &mSituation.mUnk7C) == 1)
        return;
    point.y = 0.0f;
    int mode = pace > kPaceRun ? 3 : 2;
#line 222 "/mvp2004/source/common/ai/fielder/liveplaytasks.cpp"
    float wait = mScene->RandomFloat(1.0f, __FILE__, __LINE__) + 2.0f;
    ClearSelectedTasks(0, 0);
    QueueTask27(&point, -1.0f, -1.0f, mode, pace);
    QueueWatchTask(wait, 2, 2);
}

// Gives a fielder who has no task yet, and is still in their stance, a task before the play is up.
void cLivePlayAI::QueueFacingTaskIfReady(float time, int mode, const COORD3* point, int first,
                                         int second)
{
    if (mSituation.mUnk0 == 1 && mTaskFielder->mList.mCount <= 0
        && IsAnimationCode3_4_7Or16(GetDefender(mTaskFielderSlot), 0))
        QueueFacingTask(time, mode, point, first, second);
}

// Finds where the selected fielder backs up the one who is to get the ball, and the way they face
// there, to that catch. It is on the ground below where the ball would be 1.5 seconds after the
// catch, or two when it is too high for this fielder at 1.5, but not where it is before they can
// get to it themselves. A spot less than eight feet from the catch moves out to eight feet, along
// the ball's way or, when the ball hardly moves, toward the fielder. When a wall stands between
// second base and 12 feet behind the spot, it is 12 feet in front of the wall.
void cLivePlayAI::FindBackupSpot(COORD3* point, COORD3* facing)
{
    const float later = 0.5f;
    const float near = 96.0f;
    const float behind = 144.0f;
    cPlayer* fielder = GetTaskPlayer();
    float time = mSituation.mUnk78 + 1.5f;
    cBallActor* ball = mBall;
    FielderPositionRecord& record = mPredictions.mPositions[mTaskFielderSlot];
    COORD3 ballPoint = ball->GetPositionAfter(time - mScene->GetFrameTime());
    if (ballPoint.y > fielder->GetFieldingTuning()->GetReachHeight())
        time += later;
    time = MAX(record.mUnk44, time);
    float left = time - mScene->GetFrameTime();
    COORD3 spot = GetGroundPoint(ball->GetPositionAfter(left));
    if (FlatDistanceSquared(spot, mSituation.mUnk7C) < near * near) {
        COORD3 way = Normalize(GetGroundPoint(Subtract(spot, mSituation.mUnk7C)));
        if (DotProduct(way, way) <= 0.01f)
            way = Normalize(
                GetGroundPoint(Subtract(Flatten(fielder->mPosition), mSituation.mUnk7C)));
        spot = Add(mSituation.mUnk7C, Scale(way, near));
    }
    COORD3 second = GetBasePosition(BASE_SECOND);
    COORD3 way = Normalize(GetGroundPoint(Subtract(spot, second)));
    COORD3 end = Add(spot, Scale(way, behind));
    COORD3 hit = gNoCoords;
    COORD3 normal = gNoCoords;
    if (FindWallBetween(&second, &end, &normal, &hit, 24.0f) == 1)
        spot = Add(hit, Scale(Negate(way), behind));
    COORD3 look = Normalize(GetGroundPoint(Subtract(mSituation.mUnk7C, spot)));
    *point = spot;
    *facing = look;
}

// Has the selected fielder back up the play, unless they cover a base. On an obvious home run or an
// obvious foul they only watch it.
void cLivePlayAI::QueueTask29(int taskMode, int taskOption)
{
    cBallActor* ball = mBall;
    FielderPositionRecord* record = &mPredictions.mPositions[mTaskFielderSlot];
    const float share = 0.7f;
    int held = 0;
    COORD3 facing = gZeroCoord3;
    COORD3 point = gZeroCoord3;
    if (ball->IsHomeRun() == 1 || ball->IsFoul() == 1) {
        QueueWatchTask(-1.0f, 1, 2);
        return;
    }
    if (mSituation.mBaseAssignments90.FindLastAssignedBase(mTaskFielderSlot) != -1)
        return;
    if (mTaskFielderSlot == INFIELD_SHORTSTOP && QueueRelayTask(INFIELD_SHORTSTOP) == 1)
        return;
    if (record->mUnk54 > 0.0f && !IsUserFielding())
        QueueFacingTaskIfReady(record->mUnk54, 1, 0, 3, 3);
    if (ball->mAttachedPlayer) {
        ResetFirstTaskOptions();
        QueueTask41();
    } else {
        FindBackupSpot(&point, &facing);
    }
    float delay = mSituation.mUnk78;
    if (mSituation.mUnk0 == 1) {
#line 422 "/mvp2004/source/common/ai/fielder/liveplaytasks.cpp"
        float roll = mScene->RandomFloat(1.0f, __FILE__, __LINE__);
        delay += roll * share;
    }
    if (IsOutfieldSlot(mTaskFielderSlot) == 1) {
        taskOption = 3;
        taskMode = 3;
    }
    FielderTask* task = mTaskFielder->Add();
    task->SetCode(29, 22);
    task->mUnkC = taskOption;
    task->mUnk8 = taskMode;
    task->mUnk9C = 1;
    task->mUnk38 = point;
    task->mUnk94 = 1;
    task->mUnk50 = facing;
    task->mUnk88 = delay;
    task->mUnk80 = -1.0f;
    if (held == 1) {
        task->mUnk88 = -1.0f;
        task->mUnkC = 4;
        task->mRemainingTime = 1.0f;
    } else {
        task->mRemainingTime = 0.0f;
    }
    DrawDebugSphere(point, cFloatColor(0, 255, 255, 255), 3.0f);
}

// Queues the task when the ball will be caught within a distance of the selected fielder.
void cLivePlayAI::QueueTask29IfNear(float distance, int mode, int option)
{
    cPlayer* fielder = GetDefender(mTaskFielderSlot);
    float away = Length(Subtract(fielder->mPosition, mSituation.mUnk7C));
    if (away < distance)
        QueueTask29(mode, option);
}

// Has the selected fielder cover a base, and records them as the one who does when recordAssignment
// is 1. Once the play is over, or the ball is a home run, they just watch.
void cLivePlayAI::QueueBaseCoverTask(int base, int recordAssignment)
{
    cBallActor* ball = mBall;
    if ((mSituation.mUnk0 == 5 || mSituation.mUnk0 == 6 || ball->IsHomeRun())
        && !gDisableEndPlayTimer && mSituation.mUnk34 == 1) {
        QueueWatchTask(-1.0f, 1, 2);
        return;
    }
    bool slide = false;
    FielderAssignmentState* assignment = &mPredictions.mAssignments[mTaskFielderSlot];
    if (recordAssignment == 1)
        mSituation.mBaseAssignments90.SetSlot(base, mTaskFielderSlot);
    FielderTask* task = mTaskFielder->Add();
    task->SetCode(16, 33);
    task->mUnk9C = 1;
    task->mUnk38 = gNoCoords;
    task->mUnk80 = -1.0f;
    task->mUnkC = 2;
    task->mTargetBase = base;
    if (slide == true)
        task->mUnk8 = 1;
    else
        task->mUnk8 = 3;
    task->mUnk10 = 11;
    task->mUnk94 = 1;
    task->mUnk20 = 0;
    task->mUnk24 = 0;
    task->mUnk50 = gNoCoords;
    task->mUnk8C = 0.0f;
    assignment->mUnk0 = base;
    assignment->mOtherFlag = 0;
    PlanBaseCover(mTaskFielderSlot, task);
}

// Has the selected fielder back a base up, or cover it when they can take it. They look for another
// job when somebody else backs it up already, or when it is second base and no steal has started.
// Once the play is over they just watch.
void cLivePlayAI::QueueAlternateBaseTask(int base, int taskMode, int taskOption)
{
    if ((mSituation.mUnk0 == 5 || mSituation.mUnk0 == 6) && mSituation.mUnk34 == 1) {
        QueueWatchTask(-1.0f, 1, 2);
        return;
    }
    if ((mSituation.mBaseAssignmentsA4.GetSlot(base) != -1
         && mSituation.mBaseAssignmentsA4.GetSlot(base) != mTaskFielderSlot)
        || (base == BASE_SECOND && !mScene->mUnk700->mRunnerAI->HasStealStarted())) {
        QueueTask41();
        return;
    }
    if (CanTakeBase(base, mTaskFielderSlot) == 1) {
        mSituation.mBaseAssignments90.Clear(base);
        SelectTaskFielder(mTaskFielderSlot);
        ClearBothBaseAssignments(mTaskFielderSlot);
        ClearTrackedFielderSlot(mTaskFielderSlot);
        QueueBaseCoverTask(base, 1);
        return;
    }
    FielderAssignmentState* assignment = &mPredictions.mAssignments[mTaskFielderSlot];
    FielderTask* task = mTaskFielder->Add();
    task->SetCode(17, 34);
    task->mUnkC = taskOption;
    task->mUnk8 = taskMode;
    task->mUnk9C = 1;
    task->mUnk10 = 1;
    task->mTargetBase = base;
    task->mUnk38 = gNoCoords;
    task->mUnk50 = gNoCoords;
    task->mUnk94 = 1;
    task->mUnk88 = -1.0f;
    task->mUnk80 = -1.0f;
    mSituation.mBaseAssignmentsA4.SetSlot(base, mTaskFielderSlot);
    assignment->mUnk0 = base;
    assignment->mOtherFlag = 0;
    PlanBaseBackup(mTaskFielderSlot, task);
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

// Has the selected middle infielder cover second base, or help near it when the other one covers.
// Whoever is within 17 feet of the base covers it, the nearer one when both are. When neither is,
// the ball decides: the second baseman covers one hit to the left of the line from home through
// second, and the shortstop any other.
void cLivePlayAI::CoverSecondFromMiddle()
{
    int cover = -1;
    int backup = -1;
    float shortstopDistance = GroundLengthSquared(Subtract(kBasePositions[BASE_SECOND],
        mScene->GetLineupPlayer(4, INFIELD_SHORTSTOP)->mPosition));
    float secondDistance = GroundLengthSquared(Subtract(kBasePositions[BASE_SECOND],
        mScene->GetLineupPlayer(4, INFIELD_SECONDBASE)->mPosition));
    const COORD3 middle = { 90.0f, 1.0f, 90.0f };
    COORD3 point = mSituation.mUnk7C;
    bool left = GetSide(middle, point) < 0.0f;
    const float near = FEET_SQUARED(17.0f);
    if (shortstopDistance < near) {
        cover = INFIELD_SHORTSTOP;
        backup = INFIELD_SECONDBASE;
    }
    if (secondDistance < near
        && (cover != INFIELD_SHORTSTOP || secondDistance < shortstopDistance)) {
        cover = INFIELD_SECONDBASE;
        backup = INFIELD_SHORTSTOP;
    }
    if (cover == -1) {
        if (left == 1) {
            backup = INFIELD_SHORTSTOP;
            cover = INFIELD_SECONDBASE;
        } else {
            backup = INFIELD_SECONDBASE;
            cover = INFIELD_SHORTSTOP;
        }
    }
    if (cover == mTaskFielderSlot)
        AssignSelectedFielderToBase(BASE_SECOND);
    if (backup == mTaskFielderSlot) {
        ClearTrackedFielderSlot(backup);
        CoverBaseOrFallback(BASE_SECOND, BASE_SECOND);
    }
}

// Whether the selected fielder can leave the ball to cover a base: the tracked fielder is on it, or
// it will be caught over 115 feet from the base and over 175 feet from home.
bool cLivePlayAI::CanLeaveBallForBase(int base)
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

// Whether the first baseman, chosen for the next task, runs to home plate to cover it. Third has to
// be some runner's next base, the ball met more than 160 feet from home, and nobody may have the
// ball unless its mAction is 1.
bool cLivePlayAI::ShouldFirstBasemanCover(int base)
{
    if (mTaskFielderSlot != INFIELD_FIRSTBASE || base != BASE_HOME)
        return false;
    const float far = 1920.0f * 1920.0f;
    if (!HasRunnerForBaseTest(3, BASE_THIRD, 0))
        return false;
    if (mScene->mBall->mAttachedPlayer && mScene->mBall->mAction != 1)
        return false;
    float distance = GroundLengthSquared(Subtract(mSituation.mUnk7C, kBasePositions[base]));
    return distance > far;
}

// Covers a base if the ball is far enough from it, and otherwise backs up the other base.
void cLivePlayAI::CoverBaseOrFallback(int base, int fallbackBase)
{
    if (CanLeaveBallForBase(base) == 1 && GetTrackedFielderSlot() == -1)
        QueueTask18(base);
    else if (fallbackBase != -1)
        QueueAlternateBaseTask(fallbackBase, 2, 3);
    else
        QueueWatchTask(-1.0f, 1, 2);
}

// Assigns the selected fielder to first base before considering additional coverage.
void cLivePlayAI::AssignSelectedFielderToFirstBase(int value)
{
    mSituation.mBaseAssignments90.mSlots[0] = mTaskFielderSlot;
    QueueTask19(value);
}

// Has the selected fielder take over the base of another one, who is needed elsewhere. They take
// the base the other one covers when that one is over 10 feet from it and they are less than 10
// feet further away. Failing that, they take the base the other one backs up when that one is over
// 20 feet from it, with the same 10 feet. When they take neither they look for another job, and a
// base they covered or backed up before stays recorded as one they cover. The task they get for
// that base never lasts: the list is emptied again on every path.
void cLivePlayAI::TradeBaseCover(int slot)
{
    cPlayer* fielder = GetDefender(mTaskFielderSlot);
    cPlayer* other = GetDefender(slot);
    int base = mSituation.mBaseAssignments90.FindLastAssignedBase(mTaskFielderSlot);
    if (base != -1) {
        ClearTrackedFielderSlot(mTaskFielderSlot);
        ClearSelectedTasks(0, 1);
        QueueBaseCoverTask(base, 1);
    }
    int otherBase = mSituation.mBaseAssignments90.FindLastAssignedBase(slot);
    if (otherBase != -1) {
        float distance = Length(Subtract(Flatten(fielder->mPosition), kBasePositions[otherBase]));
        float otherDistance =
            Length(Subtract(Flatten(other->mPosition), kBasePositions[otherBase]));
        if (otherDistance > 10.0f * 12.0f && distance < otherDistance + 10.0f * 12.0f) {
            ClearBothBaseAssignments(slot);
            ClearBothBaseAssignments(mTaskFielderSlot);
            ClearTrackedFielderSlot(mTaskFielderSlot);
            ClearSelectedTasks(1, 1);
            QueueBaseCoverTask(otherBase, 1);
            return;
        }
    }
    int backup = mSituation.mBaseAssignmentsA4.FindLastAssignedBase(mTaskFielderSlot);
    if (backup != -1) {
        ClearTrackedFielderSlot(mTaskFielderSlot);
        ClearSelectedTasks(0, 1);
        QueueBaseCoverTask(backup, 1);
    }
    int otherBackup = mSituation.mBaseAssignmentsA4.FindLastAssignedBase(slot);
    if (otherBackup != -1) {
        float distance =
            Length(Subtract(Flatten(fielder->mPosition), kBasePositions[otherBackup]));
        float otherDistance =
            Length(Subtract(Flatten(other->mPosition), kBasePositions[otherBackup]));
        if (otherDistance > 20.0f * 12.0f && distance < otherDistance + 10.0f * 12.0f) {
            ClearBothBaseAssignments(slot);
            ClearBothBaseAssignments(mTaskFielderSlot);
            ClearTrackedFielderSlot(mTaskFielderSlot);
            ClearSelectedTasks(1, 1);
            QueueAlternateBaseTask(otherBackup, 2, 3);
            return;
        }
    }
    ClearSelectedTasks(0, 0);
    QueueTask41();
}

// Sends the selected outfielder to the backup point for its lineup position.
void cLivePlayAI::QueueOutfieldBackup(int taskMode, int taskOption)
{
    COORD3 points[NUM_OUTFIELDERS] = {
        { 1860.0f, 0.0f, 120.0f },
        { 1860.0f, 0.0f, 1860.0f },
        { 120.0f, 0.0f, 1860.0f }
    };
    QueueTask27(&points[mTaskFielderSlot - NUM_INFIELDERS],
                -1.0f, -1.0f, taskMode, taskOption);
    QueueWatchTask(-1.0f, 1, 2);
}

// Gives the left fielder a deep backup point near the foul line.
void cLivePlayAI::QueueLeftFieldBackup(int taskMode, int taskOption)
{
    COORD3 point = { 2496.0f, 0.0f, 108.0f };
    QueueTask27(&point, -1.0f, -1.0f, taskMode, taskOption);
    QueueWatchTask(-1.0f, 1, 2);
}

// Gives the right fielder a deep backup point near the foul line.
void cLivePlayAI::QueueRightFieldBackup(int taskMode, int taskOption)
{
    COORD3 point = { 84.0f, 0.0f, 2388.0f };
    QueueTask27(&point, -1.0f, -1.0f, taskMode, taskOption);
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
            cPlayer* other = holder->mThrowReceiver;
            if (other)
                task->mUnk50 = Subtract(other->mPosition, fielder->mPosition);
        }
    } else {
        task->mUnk50 = Subtract(ball->mPosition, fielder->mPosition);
    }
    task->mUnk50.y = 0.0f;
}

// Has the selected fielder stand still, facing the way from the mound to home plate. In states 5
// and 6 of a play whose +0x34 is 1 they watch the play instead.
void cLivePlayAI::QueueTask32()
{
    if ((mSituation.mUnk0 == 5 || mSituation.mUnk0 == 6) && mSituation.mUnk34 == 1) {
        QueueWatchTask(-1.0f, 1, 2);
        return;
    }
    FielderTask* task = mTaskFielder->Add();
    task->SetCode(32, 1);
    task->mUnk80 = -1.0f;
    task->mUnk9C = 1;
    task->mUnk94 = 1;
    task->mUnk50 = kMoundToHome;
}

// Has the selected fielder wait where they are for a throw, facing the ball or whoever holds it.
// When the play is over they just watch.
void cLivePlayAI::QueueTask6(int taskMode, int taskOption, int unk)
{
    if ((mSituation.mUnk0 == 5 || mSituation.mUnk0 == 6) && mSituation.mUnk34 == 1) {
        QueueWatchTask(-1.0f, 1, 2);
        return;
    }
    cBallActor* ball = mBall;
    cPlayer* fielder = GetDefender(mTaskFielderSlot);
    FielderTask* task = mTaskFielder->Add();
    task->mCode = 6;
    task->mUnk80 = -1.0f;
    task->mUnk4 = 11;
    task->mUnkC = taskOption;
    task->mUnk8 = taskMode;
    task->mUnk9C = 1;
    task->mUnk8C = 1.0f;
    task->mUnk38 = fielder->mPosition;
    task->mUnk44 = fielder->mPosition;
    task->mUnk44.y = fielder->GetFieldingTuning()->GetThrowTargetHeight();
    task->mUnk20 = unk;
    task->mUnk24 = 1;
    task->mUnk94 = 1;
    cPlayer* holder = ball->mAttachedPlayer;
    if (holder)
        task->mUnk50 = Subtract(holder->mPosition, fielder->mPosition);
    else
        task->mUnk50 = Subtract(ball->mPosition, fielder->mPosition);
    task->mUnk50.y = 0.0f;
    task->mUnk84 = -1.0f;
}

// Has the selected fielder wait at a spot, facing it, to relay the throw to a base.
void cLivePlayAI::QueueTask35(const COORD3* point, int base, int first, int second)
{
    cPlayer* fielder = GetDefender(mTaskFielderSlot);
    FielderTask* task = mTaskFielder->Add();
    task->mCode = 35;
    task->mUnk80 = -1.0f;
    task->mUnk4 = 12;
    task->mUnkC = second;
    task->mUnk8 = first;
    task->mTargetBase = base;
    task->mUnk9C = 1;
    task->mUnk8C = 0.0f;
    task->mUnk24 = 1;
    task->mUnk38 = *point;
    task->mUnk38.y = 0.0f;
    task->mUnk44 = *point;
    task->mUnk94 = 1;
    task->mUnk50 = Subtract(*point, fielder->mPosition);
    task->mUnk50.y = 0.0f;
    task->mRemainingTime = 0.0f;
}

// Has the selected fielder wait at a spot, facing it, behind the one who relays the throw to a base.
void cLivePlayAI::QueueTask36(const COORD3* point, int base, int first, int second)
{
    cPlayer* fielder = GetDefender(mTaskFielderSlot);
    FielderTask* task = mTaskFielder->Add();
    task->mCode = 36;
    task->mUnk80 = -1.0f;
    task->mUnk4 = 13;
    task->mUnkC = second;
    task->mUnk8 = first;
    task->mTargetBase = base;
    task->mUnk9C = 1;
    task->mUnk8C = 0.0f;
    task->mUnk24 = 1;
    task->mUnk38 = *point;
    task->mUnk38.y = 0.0f;
    task->mUnk44 = *point;
    task->mUnk94 = 1;
    task->mUnk50 = Subtract(*point, fielder->mPosition);
    task->mUnk50.y = 0.0f;
    task->mRemainingTime = 0.0f;
}

// Has the selected fielder face another one, or the mound when slot is -1, for so many seconds. If
// they are over 95 feet from there they also walk to 95 feet from it, unless they are within 8
// feet of that spot. When the play is over they just watch, and with no time given they get no
// task.
void cLivePlayAI::QueueTask31(float time, int slot)
{
    if ((mSituation.mUnk0 == 5 || mSituation.mUnk0 == 6) && mSituation.mUnk34 == 1) {
        QueueWatchTask(-1.0f, 1, 2);
        return;
    }
    if (time > 0.0f) {
        COORD3 here = GetDefender(mTaskFielderSlot)->GetHipsAtTime(0.3f);
        COORD3 target = slot == -1 ? kMoundPosition : Flatten(GetDefender(slot)->mPosition);
        FielderTask* task = mTaskFielder->Add();
        task->mCode = 31;
        task->mUnk9C = 1;
        task->mUnk80 = mScene->GetFrameTime() + time;
        task->mUnk94 = 1;
        task->mUnk50 = Subtract(target, here);
        task->mUnk4 = 3;
        task->mUnkC = 2;
        task->mUnk8 = 1;
        const float depth = 1140.0f;
        float distance = LengthSquared(Subtract(target, here));
        if (distance > depth * depth) {
            COORD3 away = Subtract(here, target);
            COORD3 spot = Add(target, Scale(Normalize(away), depth));
            const float near = FEET_SQUARED(8.0f);
            float left = FlatDistanceSquared(here, spot);
            if (left > near) {
                task->mUnk4 = 5;
                task->mUnk38 = spot;
            }
        }
    }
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
    return IsRunningAnimation(player, 0);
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
int cLivePlayAI::ChooseDoublePlayThrow(cPlayer* player, int, int, int kind, int* choice)
{
    *choice = 0;
    cPlayer* runner = mScene->mPlayers[kSlotRunnerFirst];
    if (runner == 0 || runner->mSafeTime != 0.0f || (kind != 1 && kind != 2))
        return 0;
    bool code32 = IsAnimationCode32(player, 0);
    if (IsStandingAnimation(player, 0) == 1 && ChooseDoublePlayTurn(player, runner) == 23)
        *choice = 4;
    else if (kind == 1)
        *choice = 1;
    else
        *choice = 2;
    return 1;
}

// Whether a fielder can flip the ball to a point within 120 feet.
bool cLivePlayAI::CanFlipBall(cPlayer* player, COORD3 point, int depth, int user, int hurry,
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
bool cLivePlayAI::CanTossBall(cPlayer* player, COORD3 point, int depth, int user, int hurry,
                              int wide)
{
    if (depth != 0)
        return false;
    if (hurry != 0 && player->mInt460 != INFIELD_PITCHER)
        return false;
    cAnimationNode* node = player->mNodes618[0];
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
    if (!(node->PlayAhead(&start, animation, 0xFF18E0CC, &time, 0) & cAnimationNode::kReached))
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
        if (ball->mLastAction != 3)
            return false;
    } else if (ball->mAction != 3 || ball->mReceiver != player) {
        return false;
    }
    return true;
}

// Looks up the throwing animation the user's fielder makes, by their hurry, the depth and how far
// they can reach.
int cLivePlayAI::GetUserThrowAnimation(cPlayer*, int hurry, int depth, int wide)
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
int cLivePlayAI::GetComputerThrowAnimation(cPlayer* player, int hurry, int depth, int wide)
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
            player->mNodes618[0]->mKindId == 0xC3FB7E21)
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
        if (CanFlipBall(player, target, depth, user, hurry, wide) == 1) {
            animation = 12;
        } else if (IsWithinFieldingRange(player, target, wide) == 1) {
            animation = wide == 1 ? 11 : 10;
        } else if (ChooseDoublePlayThrow(player, user, hurry, kind, &choice) == 1) {
            if (choice == 1)
                animation = 23;
            else
                animation = choice == 4 ? 26 : 24;
        } else if (CanTossBall(player, target, depth, user, hurry, wide) == 1) {
            animation = 13;
        } else if (IsMiddleInfielderReceiving(player, wide) == 1) {
            animation = hurry == 0 ? 8 : 9;
        } else if (user == 1) {
            animation = GetUserThrowAnimation(player, hurry, depth, wide);
        } else {
            animation = GetComputerThrowAnimation(player, hurry, depth, wide);
        }
    }
    return animation;
}

// Replaces the planned task with a close-range choice if the target is within reach.
void cLivePlayAI::ChooseCloseFieldingTask(cPlayer* player, COORD3 target, int* taskCode)
{
    int wide = UsesWideFieldingRange(player);
    if (IsWithinFieldingRange(player, target, wide) == 1)
        *taskCode = wide == 1 ? 11 : 10;
}

// The kind of catch a fielder makes of a throw to a base, by who is running there and how close
// the play is. With no base, 8 when the fielder is the one tracked on the ball, else 1. With no
// runner, 4.
// With a runner who is not forced to the base, in a rundown or on the throw animation 28, 4 when
// they are about to slide, else 6. For the others it goes by how much later than the runner the
// ball comes: more than 0.75 seconds before them 3 with a force, else 4; up to 0.35 seconds after
// them 2 with a force at first, 3 with a force elsewhere, else 5; later than that 4.
int cLivePlayAI::ChooseCatchPlay(cPlayer* catcher, int base, cPlayer* runner, int animation,
                                 float runnerTime, float ballTime)
{
    int play = 0;
    if (base == -1) {
        if (GetTrackedFielderSlot() == catcher->mInt460) {
            play = 8;
        } else {
            GetAdditionalFielderSlot();
            play = 1;
        }
    } else if (runner) {
        bool forced = runner->GetForceBase(0) == base;
        const float close = 0.35f;
        const float early = -0.75f;
        float behind = ballTime - runnerTime;
        if (!forced && (animation == 28 || mSituation.mInRundown == 1)) {
            if (runner->IsHeadingIntoSlide() == 1)
                play = 4;
            else
                play = 6;
        } else if (behind < early) {
            if (forced == true)
                play = 3;
            else
                play = 4;
        } else if (behind < close) {
            if (forced == true) {
                if (base == BASE_FIRST)
                    play = 2;
                else
                    play = 3;
            } else {
                play = 5;
            }
        } else {
            play = 4;
        }
    } else {
        play = 4;
    }
    return play;
}

// Where a throw should go, and to which part of the zone in front of the fielder who catches it.
// For play 8, a relay, that is the spot a relay man was sent to (tasks 18 and 19) or where the
// fielder is; for play 1 there is no point.
COORD3 cLivePlayAI::GetThrowTarget(cPlayer* fielder, cPlayer* receiver, int base, int play,
                                   int* sides, int kind)
{
    COORD3 target = gNoCoords;
    if (play == 8) {
        FielderTask* task = mTasks.Get(receiver->mInt460)->mList.mTasks;
        if (task->GetCode() == 18 || task->GetCode() == 19)
            target = task->mUnk38;
        else if (task->GetCode() == 35 || task->GetCode() == 36 || task->GetCode() == 12
                 || task->GetCode() == 23)
            target = receiver->mPosition;
        else
            target = receiver->mPosition;
        *sides = THROW_ZONE_CENTER;
        return target;
    } else if (play == 1) {
        target = gNoCoords;
        *sides = THROW_ZONE_CENTER;
        return target;
    } else {
        cBallActor* ball = mScene->mBall;
        CoverageJobSpot spot = GetThrowSpot(ball, fielder, receiver, base, play,
                                            Flatten(receiver->GetPosition()), kind, 1);
        target = spot.mPoint;
        int side = spot.mSide.mSide;
        if (kind == 10 || kind == 11)
            side = 2;
        else if (kind == 5 || kind == 6)
            side = 1;
        else if (kind == 3)
            side = fielder->IsLeftHanded() == 1 ? 2 : 1;
        if (side == 1)
            *sides = THROW_ZONE_LEFT;
        else if (side == 2)
            *sides = THROW_ZONE_RIGHT;
        else
            *sides = THROW_ZONE_MIDDLE;
        if (play == 5)
            *sides |= THROW_ZONE_LOW;
        else
            *sides |= THROW_ZONE_CHEST;
        return target;
    }
}

// Plans a throw that the receiver catches on the move, on the way to where it should go (play 7).
// The catch is looked for between where they will be in half a second and that target, or a point
// four feet short of it when it is more than four feet away. The point is halved up to ten times,
// farther along while the glove is there before the ball and back while it is not, until they are
// within 0.1 seconds of each other. The closest try is the plan, and it counts when they are within
// 0.3 seconds. The first try is meant to be the point nearest to the thrower, but the share of the
// way is taken for inches, so it is next to where the receiver starts.
//
// Returns false, and plans nothing, when there is less than a foot to go, when there are less than
// four and a runner comes to the base, and, for the throwing animations 17 to 22, for a receiver in
// animation 13 within 15 feet of the base. animation may get another throw, for a close target.
bool cLivePlayAI::PlanMovingCatch(cPlayer* fielder, cPlayer* receiver, int base, int,
                                  int* animation, float* catchTime, COORD3* glove,
                                  COORD3* facing, float* arrival, COORD3* release)
{
    if (IsTaskCategory17Through22(*animation) && IsAnimationCode13(receiver, 0)
        && FlatDistanceSquared(Flatten(receiver->GetPosition()), kBasePositions[base])
               < FEET_SQUARED(15.0f))
        return false;
    bool found = false;
    COORD3 middle = gNoCoords;
    COORD3 target = kBasePositions[base];
    cBallActor* ball = mScene->mBall;
    float height = fielder->GetFieldingTuning()->GetThrowTargetHeight();
    if (base == -1) {
        int sides;
        target = GetThrowTarget(fielder, receiver, base, 8, &sides, 7);
    }
    COORD3 far = target;
    far.y = height;
    const float ahead = 0.5f;
    COORD3 near = receiver->GetHipsAtTime(ahead);
    near.y = height;
    COORD3 way = Normalize(Subtract(far, near));
    if (DistanceSquared(near, far) < FEET_SQUARED(1.0f))
        return false;
    float reach = 48.0f;
    if (DistanceSquared(near, far) > reach * reach)
        far = Subtract(far, Scale(way, reach));
    else if (base != -1 && HasRunnerForBaseTest(4, base, 0) == 1)
        return false;
    COORD3 from = Flatten(fielder->mPosition);
    float share = DotProduct(Subtract(from, near), Subtract(far, near));
    share /= FlatDistanceSquared(near, far);
    share = CLAMP(share, 0.0f, 1.0f);
    middle = Add(near, Scale(way, share));
    middle.y = height;
    from.y = height;
    float ballTime = 0.0f;
    const float close = 0.1f;
    DrawDebugCylinder(Subtract(near, MakeCoords(0.0f, height * 0.5f, 0.0f)),
                      cFloatColor(0, 0, 0, 255), 2.0f, 12.0f);
    DrawDebugCylinder(Subtract(far, MakeCoords(0.0f, height * 0.5f, 0.0f)),
                      cFloatColor(0, 0, 0, 255), 2.0f, 12.0f);
    COORD3 aim = Divide(Add(near, far), 2.0f);
    ChooseCloseFieldingTask(fielder, aim, animation);
    float throwSpeed = 0.0f;
    float releaseTime = PredictThrowRelease(ball, fielder, aim, *animation, release, &throwSpeed);
    float gloveTime = 0.0f;
    COORD3 caught = gNoCoords;
    COORD3 look = gNoCoords;
    *catchTime = 99.0f;
    *arrival = 999.0f;
    for (int i = 0; i < 10; i++) {
        look = Subtract(*release, middle);
        PredictCatch(fielder, receiver, base, 7, THROW_ZONE_CENTER, -1, 0, middle, look,
                     &gloveTime, &caught, 0, 0);
        const float soft = 0.4f;
        const float hard = 0.8f;
        float strength = *animation == 10 || *animation == 11 ? soft : hard;
        float speed =
            fielder->GetThrowSpeed(strength, Length(Subtract(caught, *release)), throwSpeed);
        ballTime = releaseTime + ball->GetThrowTime(fielder, *release, caught, speed);
        DrawDebugCylinder(caught, cFloatColor(249, 226, 76, 255), 2.0f, 12.0f);
        DrawDebugCylinder(middle, cFloatColor(255, 255, 255, 255), 2.0f, 12.0f);
        COORD3 above = { middle.x, middle.y + 6.0f, middle.z };
        DrawDebugSphere(above, cFloatColor(255, 255, 255, 255), 2.0f);
        if (Abs(gloveTime - ballTime) < close) {
            *catchTime = gloveTime;
            *arrival = ballTime;
            *glove = caught;
            *facing = look;
            found = true;
            break;
        }
        if (gloveTime < ballTime)
            near = middle;
        else
            far = middle;
        if (Abs(gloveTime - ballTime) < Abs(*catchTime - *arrival)) {
            *catchTime = gloveTime;
            *arrival = ballTime;
            *glove = caught;
            *facing = look;
        }
        middle = Divide(Add(near, far), 2.0f);
    }
    COORD3 lastGlove;
    float lastTime;
    PredictCatch(fielder, receiver, base, 7, THROW_ZONE_CENTER, -1, 0, *glove, *facing, &lastTime,
                 &lastGlove, 0, 1);
    if (!found) {
        const float limit = 0.3f;
        if (Abs(*catchTime - *arrival) < limit)
            found = true;
    }
    return found;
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

// Plans a throw from one fielder to another: how the receiver catches it, where the ball leaves
// the thrower's hand and where it is caught, and when. When the ball would be there before the
// glove, the receiver catches it on the move instead (play 7), if that brings the ball and the
// fielder closer together in time. Returns the kind of catch, or 0 when the throw would go less
// than six feet.
int cLivePlayAI::PlanThrow(cPlayer* fielder, cPlayer* receiver, int base, int* animation,
                           float* time, int* sides, COORD3* catchPoint, COORD3* target,
                           COORD3* facing, int kind)
{
    cBallActor* ball = mBall;
    cPlayer* runner = 0;
    float ballTime = 0.0f;
    float runnerTime = 0.0f;
    if (base != -1) {
        COORD3 point = gNoCoords;
        point = kBasePositions[base];
        point.y += receiver->GetFieldingTuning()->GetThrowTargetHeight();
        ballTime = PredictBallTransferTime(ball, fielder, point, *animation);
        FindClosestRunnerInTime(ballTime, base, &runner, &runnerTime);
    }
    int play = ChooseCatchPlay(receiver, base, runner, *animation, runnerTime, ballTime);
    *target = GetThrowTarget(fielder, receiver, base, play, sides, kind);
    COORD3 release = gNoCoords;
    COORD3 aim = *target;
    aim.y = fielder->GetFieldingTuning()->GetThrowTargetHeight();
    float throwSpeed = 0.0f;
    float releaseTime = PredictThrowRelease(ball, fielder, aim, *animation, &release, &throwSpeed);
    *facing = Subtract(release, *target);
    facing->y = 0.0f;
    float catchTime = 0.0f;
    COORD3 glove = gNoCoords;
    PredictCatch(fielder, receiver, base, play, *sides, -1, 0, *target, *facing, &catchTime,
                 &glove, 0, 1);
    const float soft = 0.4f;
    const float hard = 0.8f;
    float strength = *animation == 10 || *animation == 11 ? soft : hard;
    float speed =
        fielder->GetThrowSpeed(strength, Length(Subtract(glove, release)), throwSpeed);
    float flight = ball->GetThrowTime(fielder, release, glove, speed);
    float arrival = flight + releaseTime;
    float spare = arrival - catchTime;
    if (spare < 0.0f) {
        COORD3 movingFacing = gNoCoords;
        float movingCatchTime = 0.0f;
        float movingArrival = 0.0f;
        COORD3 movingRelease = gNoCoords;
        COORD3 movingGlove = gNoCoords;
        bool found = PlanMovingCatch(fielder, receiver, base, 7, animation, &movingCatchTime,
                                     &movingGlove, &movingFacing, &movingArrival, &movingRelease);
        float movingSpare = movingArrival - movingCatchTime;
        if (found == true && Abs(movingSpare) < Abs(spare)) {
            play = 7;
            arrival = movingArrival;
            *sides = THROW_ZONE_CENTER;
            *catchPoint = movingGlove;
            *target = gNoCoords;
            *facing = movingFacing;
            release = movingRelease;
        }
    }
    if (play != 7)
        *time = MAX(catchTime, arrival);
    else
        *time = arrival;
    if (play != 7)
        *catchPoint = glove;
    float distance = FlatDistanceSquared(*catchPoint, release);
    const float nearest = FEET_SQUARED(6.0f);
    if (distance < nearest)
        play = 0;
    return play;
}

// Has the selected fielder throw to another fielder, who covers the given base or, with -1, stands
// where they are, and has that fielder catch the ball. Does nothing for a throw of less than six
// feet.
// The throw meter starts when the user has the fielding team, or when the throw's animation is one
// of the kinds 17 to 22 and the defense is on a controller. The animation 28 has no meter.
void cLivePlayAI::QueueThrow(int receiver, int base, int hurry, int kind)
{
    cPlayer* fielder = GetDefender(mTaskFielderSlot);
    cPlayer* other = GetDefender(receiver);
    COORD3 point = gNoCoords;
    if (base != -1)
        point = kBasePositions[base];
    else
        point = other->mPosition;
    int animation = ChooseThrowAnimation(fielder, point, base, hurry, kind);
    float time = 0.0f;
    COORD3 catchPoint = gNoCoords;
    COORD3 facing = gNoCoords;
    COORD3 target = gNoCoords;
    int sides = THROW_ZONE_CENTER;
    int play = PlanThrow(fielder, other, base, &animation, &time, &sides, &catchPoint, &target,
                         &facing, kind);
    if (play != 0) {
        FielderTask* task = mTaskFielder->Add();
        cPlayerRunnerWatch& watch = *fielder;
        task->SetCode(2, 25);
        task->mUnk9C = 1;
        task->mUnkC = 3;
        task->mUnk8 = 3;
        task->mTargetBase = base;
        task->mUnk14 = animation;
        task->mUnk10 = 10;
        task->mUnk84 = mScene->GetFrameTime() + time;
        task->mUnk80 = -1.0f;
        task->mTargetPlayer = other;
        task->mUnk2C = target;
        task->mUnk94 = 1;
        task->mUnk50 = facing;
        task->mUnk44 = catchPoint;
        task->mUnk24 = play;
        task->mUnkC8 = sides;
        task->mUnkCC = -1;
        task->mUnkD0 = 0;
        task->mUnk20 = kind;
        mSituation.mUnk0 = 3;
        watch.SetThrowSpeed(0.0f);
        SelectTaskFielder(receiver);
        ClearSelectedTasks(0, 0);
        QueueThrowCatch(play, base, sides, time, -1, 0, target, catchPoint, facing, kind);
        QueueTask41();
        bool meter = false;
        if (IsUserFielding() == 1)
            meter = true;
        else if (IsTaskCategory17Through22(task->mUnk14) == 1
                 && mScene->GetControllerSlot(4) != -1)
            meter = true;
        if (meter == true && animation != 28)
            StartThrowMeter(fielder, animation, task->mUnk44);
        watch.mInt98 = 0;
        SelectTaskFielder(fielder->mInt460);
    }
}

// Has the selected fielder throw to a point.
void cLivePlayAI::QueueThrowToPoint(COORD3 target, int base, int hurry, int kind)
{
    cPlayer* fielder = GetDefender(mTaskFielderSlot);
    int animation = ChooseThrowAnimation(fielder, target, -1, hurry, kind);
    cPlayerRunnerWatch& watch = *fielder;
    StartThrowMeter(fielder, animation, target);
    watch.mInt98 = 0;
    FielderTask* task = mTaskFielder->Add();
    task->SetCode(7, 26);
    task->mUnk9C = 1;
    task->mUnkC = 3;
    task->mUnk8 = 3;
    task->mUnk10 = 10;
    task->mUnk84 = -1.0f;
    task->mUnk80 = -1.0f;
    task->mTargetPlayer = 0;
    task->mTargetBase = base;
    task->mUnk14 = animation;
    task->mUnk2C = target;
    task->mUnk94 = 1;
    task->mUnk50 = Normalize(Subtract(target, Flatten(fielder->mPosition)));
    task->mUnk44 = target;
    task->mUnk24 = 0;
    task->mUnkC8 = THROW_ZONE_NONE;
    task->mUnkCC = -1;
    task->mUnkD0 = 0;
    task->mUnk20 = kind;
    mSituation.mUnk0 = 3;
    watch.SetThrowSpeed(0.0f);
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

// Has the selected fielder catch a throw that comes to a point so many seconds from now.
void cLivePlayAI::QueueThrowCatch(int play, int base, int sides, float time, int spot, int miss,
                                  COORD3 point, COORD3 glove, COORD3 facing, int kind)
{
    cPlayer* fielder = GetDefender(mTaskFielderSlot);
    FielderTask* task = mTaskFielder->Add();
    task->SetCode(12, 27);
    task->mUnk9C = 1;
    task->mUnkC = 3;
    task->mUnk8 = 3;
    task->mTargetBase = base;
    task->mUnk10 = 10;
    task->mUnk24 = play;
    task->mUnk84 = mScene->GetFrameTime() + time;
    task->mUnk80 = -1.0f;
    task->mTargetPlayer = fielder;
    task->mUnk44 = glove;
    task->mUnk38 = point;
    task->mUnk94 = 1;
    task->mUnk50 = facing;
    task->mUnk50.y = 0.0f;
    task->mUnk20 = kind;
    task->mUnk24 = play;
    task->mUnkC8 = sides;
    task->mUnkCC = spot;
    task->mUnkD0 = miss;
    mSituation.SelectFielder(mTaskFielderSlot, task->mUnk84, task->mUnk44);
}

// Has the selected fielder call off a throw, and tells the game.
void cLivePlayAI::QueueCancelThrowTask(int kind)
{
    FielderTask* task = mTaskFielder->Add();
    task->SetCode(5, 28);
    task->mUnk14 = kind;
    task->mUnk9C = 1;
    cCancelThrowEvent event;
    RaiseEvent(&mScene->mSceneEventNode, event.mCode, &event, 0, 0);
}

// How pressing a throw from one fielder to another is, 1 at most. A short toss and a throw to no
// base on a steal or a pickoff rate 1.
// On a steal or a pickoff the margin is how much sooner the ball gets to the base than the runner,
// and the throw rates 0.8 when the runner has another base in mind. For the rest it is the margin
// of the out they go for. An out that is not close rates 0.3 with no runners left, 0.65 with one
// or with two out, else 0.7. A relay rates 0.9. A force falls from 1 with no margin to 0.2, 0.7 or,
// in a double play on the batter, 0.85 with 3.5 seconds, and a tag to 0.4 or 0.7 with 2 seconds;
// the lower figure is for one runner or two out. It keeps falling past those times. A tag on a
// steal adds 0.02.
float cLivePlayAI::GetThrowUrgency(cPlayer* thrower, cPlayer* receiver, int kind)
{
    int runners = CountRunnersForTest(0);
    bool toss = kind == 3;
    int notClose = mSituation.mOutCandidates.mNotClose;
    int outs = mScene->mBackend->mGame.mState->GetOuts();
    cPlayer* runner = 0;
    float urgency = 1.0f;
    int forced = mSituation.mOutCandidates.IsForced();
    int byRelay = mSituation.mOutCandidates.IsByRelay();
    int firstAndBatter = mSituation.mOutCandidates.IsFirstAndBatter();
    float margin = mSituation.mOutCandidates.GetMargin();
    int base = mSituation.mBaseAssignments90.FindLastAssignedBase(receiver->mInt460);
    bool steal = false;
    if (kind == 5 || kind == 6)
        steal = true;
    bool pickoff = false;
    if (kind == 10 || kind == 11)
        pickoff = true;
    if (steal == true || pickoff == true) {
        int slot = -1;
        if (base == -1)
            return 1.0f;
        if (steal) {
            if (base == BASE_SECOND) {
                slot = kSlotRunnerFirst;
            } else if (base == BASE_THIRD) {
                slot = kSlotRunnerSecond;
            } else if (base == BASE_HOME) {
                slot = kSlotRunnerThird;
            } else {
                runner = mScene->mUnk700->mRunnerAI->FindClosestRunnerToBase(base);
                if (runner)
                    slot = runner->mSlot;
            }
        } else {
            slot = base + kSlotRunnerFirst;
        }
        runner = mScene->GetPlayer(slot);
        if (!runner) {
            runner = mScene->mUnk700->mRunnerAI->FindClosestRunnerToBase(base);
            if (!runner)
                return 1.0f;
        }
        float runnerTime = mScene->mUnk700->mRunnerAI->EstimateRunnerTime(runner->mSlot, base);
        cBallActor* ball = mScene->mBall;
        COORD3 target = kBasePositions[base];
        target.y = thrower->GetFieldingTuning()->GetThrowTargetHeight();
        float throwTime = PredictBallTransferTime(ball, thrower, base, target, 1, kind);
        margin = runnerTime - throwTime;
    }
    const float easyEmpty = 0.3f;
    const float easyLast = 0.65f;
    const float easy = 0.7f;
    const float forceLast = 0.2f;
    const float force = 0.7f;
    const float doublePlay = 0.85f;
    const float relay = 0.9f;
    const float tagLast = 0.4f;
    const float tag = 0.7f;
    const float late = 0.8f;
    const float most = 1.0f;
    const float extra = 0.02f;
    if ((steal == true || pickoff == true) && runner->GetAdvanceBase() != base)
        return late;
    if (toss == true)
        return 1.0f;
    if (notClose == 1) {
        if (runners == 0)
            urgency = easyEmpty;
        else if (runners == 1 || outs == 2)
            urgency = easyLast;
        else
            urgency = easy;
    } else if (forced == 1) {
        const float low = 0.0f;
        const float high = 3.5f;
        float ease = RangePosition(low, margin, high);
        if (firstAndBatter == 1)
            urgency = Interpolate(most, ease, doublePlay);
        else if (runners == 1 || outs == 2)
            urgency = Interpolate(most, ease, forceLast);
        else
            urgency = Interpolate(most, ease, force);
    } else if (byRelay == 1) {
        urgency = relay;
    } else {
        const float low = 0.0f;
        const float high = 2.0f;
        float ease = RangePosition(low, margin, high);
        if (runners == 1 || outs == 2)
            urgency = Interpolate(most, ease, tagLast);
        else
            urgency = Interpolate(most, ease, tag);
        if (steal == true)
            urgency += extra;
    }
    urgency = MIN(urgency, most);
    return urgency;
}

// Has the catcher, chosen for the next task, throw the ball back to the pitcher, who waits for it
// on the mound.
void cLivePlayAI::QueueReturnToPitcher()
{
    mSituation.mUnk0 = 6;
    mSituation.mUnk38 = 1;
    int slot = mTaskFielderSlot;
    cPlayer* pitcher = GetDefender(INFIELD_PITCHER);
    cPlayer* fielder = GetDefender(slot);
    COORD3 target = GetSpot(INFIELD_PITCHER, 1).Coords;
    target.y += fielder->GetFieldingTuning()->GetThrowTargetHeight()
        + fielder->GetFieldingTuning()->GetReturnExtraHeight();
    SelectTaskFielder(INFIELD_PITCHER);
    ClearSelectedTasks(1, 1);
    QueueTask32();
    const float time = 2.4f;
    COORD3 point = target;
    SelectTaskFielder(slot);
    QueueFacingTask(time, 0, &point, 2, 3);
    FielderTask* task = mTaskFielder->Add();
    task->SetCode(4, 24);
    task->mUnk9C = 1;
    task->mUnk10 = 10;
    task->mUnkC = 2;
    task->mUnk14 = 16;
    task->mUnk8 = 2;
    task->mUnk84 = 0.0f;
    task->mUnk80 = -1.0f;
    task->mTargetPlayer = pitcher;
    task->mUnk44 = target;
    task->mUnk94 = 1;
    task->mUnk50 = Subtract(target, fielder->mPosition);
    QueueTask14(1, 1);
    QueueWatchTask(-1.0f, 1, 2);
}

// Has the selected fielder, the catcher, throw to a base a runner is stealing, and tells the game.
// The user makes the throw on their own. With no runner stealing it, or three outs, they wait for
// one frame.
void cLivePlayAI::ThrowOnSteal(int base)
{
    if (IsUserFielding() == 1) {
        GiveBallHolderToUser(0);
        cStealThrowEvent event;
        event.SetBase(base);
        RaiseEvent(&mScene->mSceneEventNode, event.mCode, &event, 0, 0);
        return;
    }
    if (!HasRunnerForBaseTest(2, base, 0)
        || mScene->mBackend->mGame.mState->GetOuts() > 2) {
        QueueTask37(1.0f / 60.0f);
        return;
    }
    int cover = mScene->mUnk700->mDefStrategy->GetCoverageFielder(base);
    int kind = 5;
    if (mScene->mUnk700->mCatchCode == PITCH_CATCH_PITCHOUT)
        kind = 6;
    mSituation.mUnk30 = 0;
    mScene->mUnk700->mCatchCode = PITCH_CATCH_NONE;
    SelectTaskFielder(mTaskFielderSlot);
    ClearSelectedTasks(0, 1);
    QueueThrow(cover, base, 1, kind);
    QueueTask41();
    cStealThrowEvent event;
    event.SetBase(base);
    RaiseEvent(&mScene->mSceneEventNode, event.mCode, &event, 0, 0);
}

// Has the selected fielder throw to a base to pick a runner off, and tells the game. The fielder
// the defense has covering the base gets it. The throw is of another kind when the runner is to
// beat it.
void cLivePlayAI::QueuePickoffThrow(int base)
{
    int cover = mScene->mUnk700->mDefStrategy->GetCoverageFielder(base);
    mSituation.mBaseAssignments90.SetSlot(base, cover);
    cPickoffThrowEvent event;
    event.SetBase(base);
    mScene->mUnk700->OnPickoffThrow(&event);
    RaiseEvent(&mScene->mSceneEventNode, event.mCode, &event, 0, 0);
    SelectTaskFielder(mTaskFielderSlot);
    ClearSelectedTasks(0, 1);
    QueueThrow(cover, base, 1, mPredictions.mAction.mSafe ? 11 : 10);
    QueueTask41();
}

// Has the selected fielder go through the motion of a throw to another player.
void cLivePlayAI::QueueTask8(cPlayer* target)
{
    FielderTask* task = mTaskFielder->Add();
    task->SetCode(8, 25);
    task->mUnk9C = 1;
    task->mUnk10 = 10;
    task->mUnkC = 2;
    task->mUnk8 = 2;
    task->mUnk14 = 29;
    task->mUnk84 = 0.0f;
    task->mUnk80 = -1.0f;
    task->mTargetPlayer = target;
    task->mUnk44 = gZeroCoord3;
    task->mUnk50 = gZeroCoord3;
    task->mUnk20 = 4;
    task->mRemainingTime = 1.0f / 6.0f;
}

// Has a fielder the user does not control come out to relay a ball hit past the infield, when
// nobody is doing so yet. Returns whether they go.
int cLivePlayAI::QueueRelayTask(int slot)
{
    int current = -1;
    if (mFielderAI->mPrimaryFielderCount > 0)
        current = mFielderAI->GetPrimaryFielderSlot(0);
    else if (mFielderAI->mSecondaryFielderCount > 0)
        current = mFielderAI->GetSecondaryFielderSlot(0);
    if (current == slot || mScene->mBall->mContactOffset <= 0.0f || mSituation.mUnk18 != 0
        || slot == INFIELD_PITCHER || slot == INFIELD_FIRSTBASE)
        return 0;
    int previous = mTaskFielderSlot;
    ClearTrackedFielderSlot(slot);
    FielderTaskRecord* record = GetTasks(slot);
    FielderTask* task = 0;
    int i;
    for (i = 0; i < record->mList.mCount; i++) {
        task = &record->mList.mTasks[i];
        if (task->IsSkippedInBallTaskSearch() != 1)
            break;
    }
    if (i < record->mList.mCount && task && task->UsesCatchAnimation() == 1)
        return 0;
    if (GetTrackedFielderSlot() == -1 && GetAlternateFielderSlot() == -1) {
        SelectTaskFielder(slot);
        int base = ChooseCutoffBase();
        if (base != -1) {
            ClearSelectedTasks(0, 0);
            if (QueueTask18(base)) {
                mTaskFielderSlot = previous;
                return 1;
            }
        }
    }
    mTaskFielderSlot = previous;
    return 0;
}

// Has the selected fielder come out to relay a throw to a base, if the ball is past the infield.
// Returns whether they go.
bool cLivePlayAI::QueueTask18(int base)
{
    int tracked = GetTrackedFielderSlot();
    int current = -1;
    if (mFielderAI->mPrimaryFielderCount > 0)
        current = mFielderAI->GetPrimaryFielderSlot(0);
    else if (mFielderAI->mSecondaryFielderCount > 0)
        current = mFielderAI->GetSecondaryFielderSlot(0);
    if (current == mTaskFielderSlot) {
        QueueTask41();
        return false;
    }
    cBallActor* ball = mBall;
    cPlayer* fielder = GetDefender(mTaskFielderSlot);
    if (ball == 0 || fielder == 0)
        return false;
    if (ball->mAttachedPlayer && ball->mAttachedPlayer->IsInfieldSlot()) {
        QueueTask41();
        return false;
    }
    COORD3 point = gZeroCoord3;
    if (!GetLiveBallCatchPoint(&point)) {
        if (mSituation.mUnk3C == 0)
            point = ball->GetPositionAfter(ball->GetRemainingTime());
        else
            point = ball->mPosition;
    }
    if (IsInInfield(point)) {
        QueueTask41();
        return false;
    }
    SetAlternateFielderSlot(mTaskFielderSlot);
    SetAlternateFielderValue(base);
    SetTrackedFielderValue(base);
    COORD3 spot = GetCutoffSpot(base, mTaskFielderSlot, point);
    FielderTask* task = mTaskFielder->Add();
    task->SetCode(18, 35);
    task->mUnk9C = 1;
    task->mUnkC = 3;
    task->mUnk8 = 3;
    task->mUnk10 = 2;
    task->mUnk38 = spot;
    task->mTargetBase = base;
    task->mUnk44 = point;
    task->mUnk88 = -1.0f;
    task->mUnk80 = -1.0f;
    task->mUnk94 = 1;
    task->mUnk50 = Subtract(point, fielder->mPosition);
    return true;
}

// Has the selected fielder follow the cutoff man and stand in line behind him for a throw to a
// base, facing the ball. The base they leave is covered by the pitcher or, when the pitcher is not
// free, the right fielder: the first of the two who is free covers first.
void cLivePlayAI::QueueTask19(int base)
{
    cPlayer* fielder = GetTaskPlayer();
    cBallActor* ball = mBall;
    SetAdditionalFielderSlot(mTaskFielderSlot);
    SetAdditionalFielderValue(base);
    COORD3 point;
    if (!GetLiveBallCatchPoint(&point)) {
        if (mSituation.mUnk3C == 0)
            point = ball->GetPositionAfter(ball->GetRemainingTime());
        else
            point = ball->mPosition;
    }
    COORD3 spot = GetTrailSpot(base, mTaskFielderSlot, point);
    FielderTask* task = mTaskFielder->Add();
    task->SetCode(19, 36);
    task->mUnk9C = 1;
    task->mUnkC = 3;
    task->mUnk8 = 3;
    task->mUnk10 = 3;
    task->mUnk38 = spot;
    task->mTargetBase = base;
    task->mUnk44 = point;
    task->mUnk88 = -1.0f;
    task->mUnk80 = -1.0f;
    task->mUnk94 = 1;
    task->mUnk50 = Subtract(point, fielder->mPosition);
    int helper = -1;
    if (IsFreeToHelp(INFIELD_PITCHER))
        helper = INFIELD_PITCHER;
    else if (IsFreeToHelp(NUM_INFIELDERS + OUTFIELD_RIGHT))
        helper = NUM_INFIELDERS + OUTFIELD_RIGHT;
    if (helper != -1) {
        ClearBothBaseAssignments(mTaskFielderSlot);
        int slot = mTaskFielderSlot;
        SelectTaskFielder(helper);
        ClearSelectedTasks(0, 0);
        QueueBaseCoverTask(BASE_FIRST, 1);
        SelectTaskFielder(slot);
    }
}

// Whether a fielder is free to take another job: they have no task that counts, or one that is not
// after the ball while they are not the selected fielder and cover no base.
bool cLivePlayAI::IsFreeToHelp(int slot)
{
    cPlayer* fielder = GetDefender(slot);
    FielderTaskRecord* record = GetTasks(slot);
    if (fielder == 0 || record == 0)
        return false;
    int base = mSituation.mBaseAssignments90.FindLastAssignedBase(slot);
    bool free = false;
    FielderTaskList& tasks = record->mList;
    FielderTask* task = 0;
    int i;
    for (i = 0; i < tasks.mCount; i++) {
        task = &tasks.mTasks[i];
        if (task->IsSkippedInBallTaskSearch() != 1)
            break;
    }
    if (i >= tasks.mCount)
        free = true;
    else if (!task->HasBallTarget() && mSituation.mSelectedFielderSlot != slot
             && !fielder->mFlag71C_4000) {
        if (!fielder->mFlag71C_2000 && base == -1)
            free = true;
    }
    return free;
}

// Has the selected fielder back up a base on the line from the ball.
void cLivePlayAI::QueueTask20(int base, cPlayer* thrower)
{
    cPlayer* fielder = GetTaskPlayer();
    cBallActor* ball = mBall;
    FielderTask* task = mTaskFielder->Add();
    COORD3 spot = gNoCoords;
    DistanceToLine(kBasePositions[base], Flatten(ball->mPosition), Flatten(fielder->mPosition),
                   spot);
    task->SetCode(20, 6);
    task->mUnkC = 4;
    task->mUnk8 = 3;
    task->mUnk9C = 1;
    task->mUnk38 = spot;
    task->mTargetBase = base;
    task->mTargetPlayer = thrower;
    task->mUnk88 = -1.0f;
    task->mUnk80 = -1.0f;
    task->mUnk94 = 1;
    task->mUnk50 = Subtract(ball->mPosition, fielder->mPosition);
}

// Has the selected fielder get out of the way of a throw from the ball holder to a base.
void cLivePlayAI::ClearThrowLine(int base)
{
    COORD3 from = Flatten(mBall->mAttachedPlayer->mPosition);
    COORD3 to = kBasePositions[base];
    QueueClearThrowTask(&from, &to);
}

// Has the selected fielder step off the line of a throw when they are within four feet of it: to
// six feet from it, on their side, facing the target. One who stands on the line goes to the left
// of it, as the thrower sees it.
void cLivePlayAI::QueueClearThrowTask(const COORD3* from, const COORD3* to)
{
    cPlayer* fielder = GetTaskPlayer();
    cBallActor* ball = mBall;
    const float near = 48.0f * 48.0f;
    const float gap = 72.0f;
    COORD3 nearest = FindNearestPointOnPath(fielder, *from, *to);
    COORD3 way = Subtract(Flatten(fielder->mPosition), nearest);
    if (DotProduct(way, way) < near) {
        COORD3 side = Normalize(way);
        if (DotProduct(side, side) <= 0.0f) {
            COORD3 line = Subtract(*to, *from);
            side.x = line.z;
            side.y = 0.0f;
            side.z = -line.x;
            side = Normalize(side);
        }
        COORD3 point = Add(nearest, Scale(side, gap));
        FielderTask* task = mTaskFielder->Add();
        task->SetCode(21, 37);
        task->mUnk9C = 1;
        task->mUnkC = kPaceRun;
        task->mUnk8 = 2;
        task->mUnk10 = 10;
        task->mUnk38 = point;
        task->mTargetPlayer = ball->mAttachedPlayer;
        task->mUnk88 = -1.0f;
        task->mUnk80 = -1.0f;
        task->mUnk94 = 1;
        task->mUnk50 = Subtract(*to, point);
    }
}

// Has the selected fielder give a base up to another: they step ten feet off it and stay half a
// second, or just watch the play for that long when they are not within ten feet. Then they back
// the base up, unless somebody else who may cover it does so already. The first baseman never
// backs up first.
void cLivePlayAI::QueueStepOffBaseTask(int base, int slot)
{
    cPlayer* fielder = GetDefender(mTaskFielderSlot);
    const float ahead = 0.2f;
    const float pause = 0.5f;
    const float gap = 120.0f;
    COORD3 hips = fielder->GetHipsAtTime(ahead);
    COORD3 spot = GetBasePosition(base);
    if (FlatDistanceSquared(hips, spot) > FEET_SQUARED(10.0f)) {
        QueueWatchTask(pause, 2, 2);
    } else {
        COORD3 way = GetWayFromBase(base, mTaskFielderSlot, slot);
        COORD3 point = Add(spot, Scale(way, gap));
        float time = fielder->GetRunTime(point, 3, 4) + pause;
        FielderTask* task = mTaskFielder->Add();
        task->mCode = 22;
        task->mUnk4 = 6;
        task->mUnkC = kPaceSprint;
        task->mUnk8 = 3;
        task->mUnk10 = 4;
        task->mUnk38 = point;
        task->mUnk94 = 1;
        task->mUnk50 = Subtract(spot, point);
        task->mUnk80 = time + mScene->GetFrameTime();
    }
    int cover = mSituation.mBaseAssignmentsA4.GetSlot(base);
    bool free = cover == -1 || cover == mTaskFielderSlot || cover == slot
        || !IsInfieldCoverageSlot(base, cover);
    if (free && mTaskFielderSlot == INFIELD_FIRSTBASE && base == BASE_FIRST)
        free = false;
    if (free == true)
        QueueAlternateBaseTask(base, 2, 3);
    else
        QueueTask41();
}

// Which way the selected fielder steps off a base that another takes over. When they stand without
// the glove held out it is where they will be from the base in a second, if that is more than 30
// degrees from where the other comes. When they are more than six feet off the base already it is
// the way they are. Otherwise it is the middle of the widest gap between the base paths and the
// other fielder.
COORD3 cLivePlayAI::GetWayFromBase(int base, int, int otherSlot)
{
    cPlayer* fielder = GetDefender(mTaskFielderSlot);
    cPlayer* other = GetDefender(otherSlot);
    COORD3 spot = GetBasePosition(base);
    COORD3 position = GetGroundPoint(other->GetHipsAtTime(0.2f));
    cStandGoal* stand = GetStandGoal(fielder->GetFirstAction());
    float angle = GetHeading(Subtract(position, spot)) * 57.295773f;
    if (stand && !stand->IsHoldingGlove()) {
        const float ahead = 1.0f;
        COORD3 next = GetGroundPoint(fielder->GetHipsAtTime(ahead));
        COORD3 later = Subtract(next, spot);
        float laterAngle = GetHeading(later) * 57.295773f;
        if (Abs(WrapDegrees(angle - laterAngle)) > 30.0f)
            return Normalize(later);
    }
    const float far = FEET_SQUARED(6.0f);
    COORD3 soon = GetGroundPoint(fielder->GetHipsAtTime(0.2f));
    COORD3 now = Subtract(soon, spot);
    if (GroundLengthSquared(now) > far)
        return Normalize(now);
    float angles[4];
    int count = GetBasePathHeadings(base, angles);
    angles[count++] = angle;
    qsort(angles, count, sizeof(float), CompareLivePlayAngles);
    float widest = 0.0f;
    float best = 360.0f;
    for (int i = 0; i < count; i++) {
        const float start = angles[i];
        const float end = i < count - 1 ? angles[i + 1] : angles[0] + 360.0f;
        const float gap = end - start;
        if (widest < gap) {
            widest = gap;
            best = WrapDegrees(start + gap * 0.5f);
        }
    }
    return HeadingDirection(best * 0.017453294f);
}

// Sends the selected fielder after a throw or a loose ball, to where it will be once it has flown.
void cLivePlayAI::QueueTask13(float time, int first, int second, int third, int fourth)
{
    cBallActor* ball = mBall;
    float left = ball->mLandingTime - ball->mFlightTime;
    if (left < 0.0f)
        left = 0.0f;
    COORD3 facing = Scale(ball->GetVelocityAfter(left), -1.0f);
    COORD3 point = ball->GetPositionAfter(left);
    FielderTask* task = mTaskFielder->Add();
    task->mCode = 13;
    task->mUnk9C = 1;
    task->mUnk98 = 1;
    task->mUnk8C = time;
    task->mUnk4 = 15;
    task->mUnk10 = 9;
    task->mUnkC = second;
    task->mUnk20 = fourth;
    task->mUnk8 = first;
    task->mUnk44 = point;
    task->mUnk38 = task->mUnk44;
    task->mUnk38.y = 0.0f;
    task->mUnk84 = mScene->GetFrameTime() + left;
    task->mUnk94 = 1;
    task->mUnk50 = facing;
    task->mUnk80 = task->mUnk84 + 1.0f / 12.0f;
    task->mUnk24 = third;
    mSituation.SelectFielder(mTaskFielderSlot, task->mUnk84, task->mUnk44);
    DrawDebugSphere(task->mUnk44, cFloatColor(245, 56, 112, 255), 4.0f);
    COORD3 ground = task->mUnk44;
    DrawDebugCylinder(ground, cFloatColor(225, 30, 115, 255), 4.0f, 6.0f);
}

// Walks the selected infielder back to their spot, to face home plate there. The pitcher's task
// ends when they should have arrived, and the others stay until they get another one. An
// outfielder within 150 feet of home goes to their backup point instead, and one farther out gets
// no task. When the play is over the fielder just watches.
void cLivePlayAI::QueueTask14(int taskMode, int taskOption)
{
    cPlayer* fielder = GetDefender(mTaskFielderSlot);
    COORD3 spot = gNoCoords;
    if ((mSituation.mUnk0 == 5 || mSituation.mUnk0 == 6) && mSituation.mUnk34 == 1) {
        QueueWatchTask(-1.0f, 1, 2);
        return;
    }
    if (IsOutfieldSlot(mTaskFielderSlot)) {
        const float near = FEET_SQUARED(150.0f);
        float distance = FlatLengthSquared(
            Subtract(Flatten(fielder->mPosition), GetBasePosition(BASE_HOME)));
        if (distance < near)
            QueueOutfieldBackup(2, 2);
    } else {
        spot = GetStandardSpot(mTaskFielderSlot, 0).Coords;
        taskMode = 1;
        taskOption = 1;
        FielderTask* task = mTaskFielder->Add();
        task->SetCode(14, 9);
        task->mUnkC = taskOption;
        task->mUnk8 = taskMode;
        task->mUnk9C = 1;
        task->mUnk10 = 1;
        task->mUnk38 = spot;
        task->mUnk94 = 1;
        task->mUnk50 = Subtract(gZeroCoord3, task->mUnk38);
        if (mTaskFielderSlot == INFIELD_PITCHER)
            task->mUnk80 = mScene->GetFrameTime() + fielder->GetActionTime(task->mUnk38, 1, 10)
                + 1.0f / 30.0f;
        else
            task->mUnk80 = -1.0f;
    }
}

// Has the selected fielder stand and face the leading runner.
void cLivePlayAI::QueueTask15()
{
    cPlayer* fielder = GetDefender(mTaskFielderSlot);
    COORD3 facing = gNoCoords;
    cPlayer* runner = 0;
    FindLeadingRunnerDestination(&runner);
    if (runner)
        facing = Subtract(Flatten(runner->mPosition), Flatten(fielder->mPosition));
    FielderTask* task = mTaskFielder->Add();
    task->SetCode(15, 3);
    task->mUnk9C = 1;
    task->mUnkC = 1;
    task->mUnk8 = 1;
    task->mUnk80 = -1.0f;
    if (facing != gNoCoords) {
        task->mUnk94 = 1;
        task->mUnk50 = facing;
    }
}

// Has the selected fielder tag a runner or step on a base, turning towards first for a throw on a
// double play.
void cLivePlayAI::QueueTask24(int base, cPlayer* runner, int turn)
{
    cPlayer* fielder = GetDefender(mTaskFielderSlot);
    if (runner)
        fielder->mTagRunner = runner;
    FielderTask* task = mTaskFielder->Add();
    task->SetCode(24, 32);
    task->mTargetPlayer = runner;
    task->mUnk9C = 1;
    task->mUnkC = 4;
    task->mUnk8 = 3;
    task->mUnk10 = 6;
    task->mUnk38 = GetBaseCoords(base);
    task->mUnk80 = -1.0f;
    task->mTargetBase = base;
    task->mUnk18 = turn;
    if (turn == 22 || turn == 23) {
        task->mUnk94 = 1;
        task->mUnk50 = Normalize(Subtract(kBasePositions[BASE_FIRST], kBasePositions[BASE_SECOND]));
    } else {
        task->mUnk94 = 1;
        task->mUnk50 = Normalize(Subtract(kMoundPosition, task->mUnk38));
    }
    if (mSituation.mBaseAssignments90.GetSlot(base) == -1)
        mSituation.mBaseAssignments90.SetSlot(base, mTaskFielderSlot);
}

// Has the current fielder, who has the ball, run at a runner. They run to the point given, or to no
// point for gNoCoords. The base is the one the runner is to be put out at.
void cLivePlayAI::QueueTask25(int base, cPlayer* runner, const COORD3* point)
{
    cPlayer* fielder = GetDefender(mTaskFielderSlot);
    FielderTask* task = mTaskFielder->Add();
    fielder->mTagRunner = runner;
    cPlayerRunner& movement = *runner;
    bool advancing;
    if (movement.GetAdvanceBase() != movement.mTargetBase)
        advancing = true;
    else
        advancing = false;
    COORD3 target = gNoCoords;
    if (*point != gNoCoords)
        target = *point;
    else
        GetOffsetBaseCoords(base, advancing);
    task->mUnk4 = 30;
    task->mCode = 25;
    task->mTargetPlayer = runner;
    task->mTargetBase = base;
    task->mUnk9C = 1;
    task->mUnk38 = target;
    task->mUnk80 = -1.0f;
    task->mUnkC = 4;
    task->mUnk8 = 3;
    task->mUnk10 = 6;
    task->mRemainingTime = 15.0f;
    task->mUnk94 = 1;
    task->mUnk50 = Subtract(gZeroCoord3, fielder->GetPosition());
    mSituation.mUnk30 = 0;
}

// Sends the selected fielder after a runner to tag them. Whoever covered a base leaves it to
// someone else.
void cLivePlayAI::QueueTask26(cPlayer* runner)
{
    cPlayer* fielder = GetDefender(mTaskFielderSlot);
    FielderTask* task = mTaskFielder->Add();
    FielderAssignmentState* assignment = &mPredictions.mAssignments[mTaskFielderSlot];
    fielder->mTagRunner = runner;
    int base = mSituation.mBaseAssignments90.FindLastAssignedBase(mTaskFielderSlot);
    if (base != -1) {
        mSituation.mBaseAssignments90.Clear(base);
        assignment->mOtherFlag = 1;
        AssignBaseCovers(0);
    }
    if (IsAnimationCode15(runner, 0) == 1)
        task->mUnk4 = 3;
    else
        task->mUnk4 = 31;
    task->mCode = 26;
    task->mUnkC = 4;
    task->mUnk8 = 3;
    task->mTargetPlayer = runner;
    task->mUnk80 = -1.0f;
    task->mUnk9C = 1;
    task->mUnk94 = 1;
    task->mUnk50 = Subtract(gZeroCoord3, fielder->mPosition);
    if (base != -1)
        assignment->mUnk4 = base;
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

// Sends the selected fielder to the dugout when the half inning is over. One who still has the ball
// holds it for three seconds first. They walk when the game is over or they are within 140 feet of
// home plate.
void cLivePlayAI::QueueTask30()
{
    cBallActor* ball = mScene->mBall;
    cPlayer* fielder = GetTaskPlayer();
    if (ball && fielder == ball->mAttachedPlayer)
        QueueTask37(3.0f);
    COORD3 dugout = mScene->mStadium->GetDugoutEntrance(fielder->mInt708);
    FielderTask* task = mTaskFielder->Add();
    task->SetCode(30, 38);
    task->mUnk9C = 1;
    task->mUnk38 = dugout;
    task->mUnk88 = -1.0f;
    task->mUnk80 = -1.0f;
    task->mUnk50 = Subtract(dugout, fielder->mPosition);
    task->mUnk94 = 1;
    task->mUnk8 = 1;
    if (mScene->mBackend->IsGameOver() != 1
        && GroundLengthSquared(Flatten(fielder->mPosition)) > FEET_SQUARED(140.0f))
        task->mUnkC = 1;
    else
        task->mUnkC = 0;
}

// Has the selected fielder stand and look a runner back to their base.
void cLivePlayAI::QueueTask33(cPlayer* runner)
{
    cPlayer* fielder = GetDefender(mTaskFielderSlot);
    FielderTask* task = mTaskFielder->Add();
    task->SetCode(33, 4);
    task->mUnk9C = 1;
    task->mUnk88 = -1.0f;
    task->mUnk80 = -1.0f;
    task->mUnkC = 2;
    task->mUnk8 = 1;
    task->mUnk10 = 4;
    task->mUnk38 = Flatten(fielder->GetPosition());
    task->mRemainingTime = 99.0f;
    task->mUnk94 = 1;
    task->mTargetPlayer = runner;
    task->mUnk50 = Subtract(Flatten(runner->GetPosition()), Flatten(fielder->GetPosition()));
}

// Has the selected fielder walk the ball to a point, else to where a runner is, else to 10 feet
// short of the mound, or nowhere when they are nearer to it than that. When a time is given they
// face that way for so many seconds first.
void cLivePlayAI::QueueTask34(float time, const COORD3* point, cPlayer* runner)
{
    COORD3 target = { 0.0f };
    cPlayer* fielder = GetDefender(mTaskFielderSlot);
    if (point) {
        target = *point;
    } else if (runner) {
        target = Flatten(runner->GetPosition());
    } else {
        const float near = 120.0f;
        COORD3 toMound = Subtract(kMoundPosition, Flatten(fielder->mPosition));
        float distance = Length(toMound);
        if (distance > near) {
            distance -= near;
            target = Add(Flatten(fielder->mPosition), Scale(Normalize(toMound), distance));
        } else {
            target = Flatten(fielder->mPosition);
        }
    }
    if (time > 0.0f) {
        COORD3 facing = target;
        QueueFacingTask(time, 0, &facing, 2, 2);
    }
    FielderTask* task = mTaskFielder->Add();
    task->SetCode(34, 0);
    task->mUnk9C = 1;
    task->mUnk88 = -1.0f;
    task->mUnk80 = -1.0f;
    task->mUnkC = 2;
    task->mUnk8 = 1;
    task->mUnk10 = 4;
    task->mUnk38 = target;
    task->mRemainingTime = 99.0f;
    task->mTargetPlayer = runner;
    task->mUnk94 = 1;
    task->mUnk50 = Subtract(target, Flatten(fielder->mPosition));
}

// Has the selected fielder hold still for so many seconds, facing the ball, or second base when
// they have it. With no time to wait they get a new job at once.
void cLivePlayAI::QueueTask37(float time)
{
    if (time <= 0.0f) {
        RefreshFielderAssignments(mTaskFielderSlot, 0);
        return;
    }
    cPlayer* fielder = GetTaskPlayer();
    cBallActor* ball = mBall;
    COORD3 facing = Subtract(GetBasePosition(BASE_SECOND), fielder->mPosition);
    if (ball->mAttachedPlayer != fielder)
        facing = Subtract(Flatten(ball->mPosition), Flatten(fielder->mPosition));
    FielderTask* task = mTaskFielder->Add();
    task->SetCode(37, 3);
    task->mUnk9C = 1;
    task->mUnkC = 3;
    task->mUnk8 = 3;
    task->mUnk80 = mScene->GetFrameTime() + time + 1.0f / 30.0f;
    task->mRemainingTime = time;
    task->mUnk94 = 1;
    task->mUnk50 = facing;
    task->mUnk50.y = 0.0f;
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

// Has the selected fielder finish what they are doing and face a point, unless it is gNoCoords.
void cLivePlayAI::QueueTask39(const COORD3* point)
{
    cPlayer* fielder = GetDefender(mTaskFielderSlot);
    FielderTask* task = mTaskFielder->Add();
    task->SetCode(39, 4);
    task->mUnk9C = 1;
    if (IsAnimationCode24(fielder, 0) == 1)
        task->mUnk18 = 24;
    else
        task->mUnk18 = 0;
    if (*point != gNoCoords) {
        task->mUnk94 = 1;
        const float reach = 60.0f;
        COORD3 ahead = Add(fielder->GetPosition(),
                           Scale(HeadingDirection(fielder->mNodes618[0]->GetHeading()), reach));
        task->mUnk50 = Normalize(Subtract(*point, ahead));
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
    ThrowToFielder(slot, task.mTargetBase, task.mTargetPlayer->mInt460, 0);
    QueueTask41();
}

// Task 7 uses the same update as task 2.
void cLivePlayAI::UpdateTask7(int slot, FielderTaskRecord* record)
{
    UpdateTask2(slot, record);
}

// Task 2 is a throw to a base. Up to three frames before the release it is called off while the
// ball's mUnk4E8 time is still to come, when the user presses the button for it, or when
// ShouldCancelThrow passes for the computer's fielder.
void cLivePlayAI::UpdateTask2(int slot, FielderTaskRecord* record)
{
    FielderTask& task = record->mList.mTasks[0];
    cThrowControls* controls = &mBaseControls;
    bool late = false;
    cPlayer* fielder = GetDefender(slot);
    cBallActor* ball = mBall;
    int user = IsUserFielding();
    if (user == 0 && IsTaskCategory17Through22(task.mUnk14) == 1
        && !mScene->IsControllerAssigned(4, -1))
        user = 1;
    float time = fielder->mNodes618[0]->GetTimeToEvent(0x2F71A764, 0);
    if (user == 1 && controls->mUnk4 == 1) {
        float push = 0.0f;
        if (!mFielderAI->UpdateThrowMeter(time, fielder->mInt460, task.mTargetBase, &push))
            controls->mUnk4 = 0;
    }
    if (ball->IsLooseInHand() == 1)
        late = true;
    bool cancel = false;
    if (late == 1
        || (task.mUnk20 != 10 && task.mUnk20 != 11 && user == 1
            && mFielderAI->IsFieldingControl190Active() == 1))
        cancel = true;
    if (user == 0 && ShouldCancelThrow(fielder, &task) == 1)
        cancel = true;
    const float soon = 3.0f * (1.0f / 60.0f);
    if (cancel == 1 && (time == -1.0f || time > soon)) {
        cPlayer* receiver = task.mTargetPlayer;
        fielder->NotifyFieldingEvent();
        if (user == 1) {
            controls->mUnk4 = 0;
            controls->mLastBaseControl = -1;
        }
        SelectTaskFielder(fielder->mInt460);
        ClearSelectedTasks(0, 0);
        if (!late)
            QueueCancelThrowTask(task.mUnk14);
        QueueTask41();
        if (receiver) {
            int receiverSlot = receiver->mInt460;
            SelectTaskFielder(receiverSlot);
            ClearSelectedTasks(0, 0);
            if (GetTrackedFielderSlot() == receiverSlot)
                QueueTask18(mSituation.mTracked.mTrackedValue);
            QueueTask41();
        }
    }
    if (ball->mAttachedPlayer != fielder) {
        task.ResetOptions();
        if (user == 1 && controls->mUnk4 == 1)
            controls->mUnk4 = 0;
    }
}

// Task 12 is a catch. With the ball in hand the fielder makes the play at the task's base when its
// kind is 7, and gets a new job for any other. A ball slower than five miles an hour, one overdue
// by 0.3 seconds or one whose mAction is 4 sends them after it again.
void cLivePlayAI::UpdateTask12(int slot, FielderTaskRecord* record)
{
    FielderTask& task = record->mList.mTasks[0];
    cPlayer* fielder = GetDefender(slot);
    cBallActor* ball = mBall;
    if (ball->mAttachedPlayer == fielder) {
        SelectTaskFielder(slot);
        ClearTrackedFielderSlot(slot);
        ClearSelectedTasks(0, 1);
        if (slot == ball->mAttachedPlayer->mInt460) {
            mSituation.mSelectedFielderSlot = -1;
            mSituation.mUnk0 = 4;
            mSituation.mUnk2C = 0;
            if (task.mUnk24 == 7 && task.mTargetBase != -1) {
                cPlayer* runner = 0;
                if (HasRunnerForBaseTest(4, task.mTargetBase, &runner) == 1) {
                    int turn = 2;
                    if (runner && CanTurnDoublePlay(fielder, task.mUnk24) == 1)
                        turn = ChooseDoublePlayTurn(fielder, runner);
                    QueueTask24(task.mTargetBase, runner, turn);
                    QueueTask41();
                } else {
                    COORD3 point = kBasePositions[task.mTargetBase];
                    QueueTask39(&point);
                    QueueTask41();
                }
            } else {
                RefreshFielderAssignments(slot, 0);
            }
        }
    } else if (ball->mAttachedPlayer == 0) {
        if (task.mUnk24 == 6)
            UpdateBaseCatch(fielder, task.mTargetBase, &task);
        AdjustCatchPoint(fielder);
        if (mFielderAI->IsUserFielding() == 1)
            mFielderAI->WatchBaseControl(slot, -1);
        float speed = Length(ball->GetVelocityAfter(0.0f));
        const float overdue = 0.3f;
        const float slow = 88.0f;
        if (mScene->GetFrameTime() > task.mUnk84 + overdue || speed < slow
            || ball->mAction == 4) {
            SelectTaskFielder(slot);
            ClearTrackedFielderSlot(slot);
            ClearSelectedTasks(0, 1);
            if (ball->mAttachedPlayer == 0)
                ChaseLooseBall(slot);
            else
                QueueTask41();
        }
    }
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
            QueueTask26(task.mTargetPlayer);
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

// Task 13 chases a loose ball until someone has it. Until then the user can call for a base, but
// not for one within 12 feet of where the ball is met.
void cLivePlayAI::UpdateTask13(int slot, FielderTaskRecord*)
{
    cBallActor* ball = mBall;
    if (ball->mAttachedPlayer) {
        SelectTaskFielder(slot);
        ClearTrackedFielderSlot(slot);
        ClearSelectedTasks(0, 1);
        if (slot == ball->mAttachedPlayer->mInt460) {
            mSituation.mSelectedFielderSlot = -1;
            mSituation.mUnk0 = 4;
            mSituation.mUnk2C = 0;
            RefreshFielderAssignments(slot, 0);
        } else {
            QueueTask41();
        }
    } else if (mFielderAI->IsUserFielding() == 1) {
        float distance = 0.0f;
        int base = FindNearestBase(&mSituation.mUnk7C, &distance);
        if (distance > 144.0f)
            base = -1;
        mFielderAI->WatchBaseControl(slot, base);
    }
}

// Task 6 waits for a throw. Once it is in the air its receiver goes to meet it, and a fielder it
// is not meant for looks for something else to do. A throw back to the thrower is a loose ball.
void cLivePlayAI::UpdateTask6(int slot, FielderTaskRecord* record)
{
    FielderTask& task = record->mList.mTasks[0];
    cPlayer* fielder = GetDefender(slot);
    cBallActor* ball = mBall;
    if (task.mUnk94 != 1 || DotProduct(task.mUnk50, task.mUnk50) <= 0.0f) {
        task.mUnk50 = Subtract(ball->mPosition, fielder->mPosition);
        task.mUnk94 = 1;
    }
    if (ball->mAction == 3) {
        if (ball->mThrowTimeKnown == 1) {
            if (ball->mReceiver != fielder) {
                SelectTaskFielder(slot);
                ClearSelectedTasks(0, 0);
                QueueTask41();
                if (ball->mReceiver == ball->mThrower) {
                    if (IsUserFielding() == 1)
                        ChaseLooseBallAsUser(ball->mThrower->mInt460);
                    else
                        ChaseLooseBall(ball->mThrower->mInt460);
                }
            } else {
                task.ResetOptions();
                float time = task.mUnk8C;
                int base = task.mTargetBase;
                int first = task.mUnk8;
                int second = task.mUnkC;
                int third = task.mUnk24;
                int fourth = task.mUnk20;
                SelectTaskFielder(slot);
                ClearSelectedTasks(0, 1);
                if (base == -1)
                    QueueTask13(time, first, second, third, fourth);
            }
        }
    } else if (ball->mAttachedPlayer == fielder) {
        RefreshFielderAssignments(slot, 0);
    }
}

// Task 32 holds until the fielder's throw is on its way, or they have the ball.
void cLivePlayAI::UpdateTask32(int slot, FielderTaskRecord* record)
{
    cPlayer* fielder = GetDefender(slot);
    bool thrown = mBall->mAction == 3;
    if (thrown == 1) {
        record->mList.mTasks[0].ResetOptions();
        ClearBothBaseAssignments(slot);
        SelectTaskFielder(slot);
        ClearSelectedTasks(1, 1);
        QueueTask13(1.0f, 1, 1, 0, 0);
    } else if (mBall->mAttachedPlayer == fielder) {
        ClearBothBaseAssignments(slot);
        RefreshFielderAssignments(slot, 0);
    }
}

// Task 35 relays a throw. The fielder moves when another base becomes the one to throw to, and
// stops once the ball has gone somewhere else.
void cLivePlayAI::UpdateTask35(int slot, FielderTaskRecord*)
{
    cPlayer* fielder = GetDefender(slot);
    cBallActor* ball = mBall;
    if (ball->mAttachedPlayer || ball->mThrower) {
        if (ball->mAttachedPlayer == fielder) {
            ClearTrackedFielderSlot(slot);
            RefreshFielderAssignments(slot, 0);
        } else if (!FollowThrowToBase(slot) && ball->mAttachedPlayer == 0) {
            ClearTrackedFielderSlot(slot);
            ClearSelectedTasks(0, 1);
            QueueTask37(1.0f);
            QueueTask41();
        }
    } else {
        int base = mSituation.mTracked.mTrackedValue;
        int previous = mTaskFielderSlot;
        SelectTaskFielder(slot);
        if (base != -1) {
            int next = ChooseCutoffBase();
            if (next == -1) {
                ClearTrackedFielderSlot(slot);
                ClearSelectedTasks(0, 1);
                QueueTask37(1.0f);
                QueueTask41();
            } else if (next != base) {
                ClearSelectedTasks(0, 0);
                if (QueueTask18(next))
                    mSituation.mTracked.mTrackedValue = next;
            }
        }
        SelectTaskFielder(previous);
    }
}

// Task 36 stands by for a throw to another fielder, once somebody has or threw the ball. A throw to
// home plate gets backed up, and after any other the fielder covers first base if nobody does.
void cLivePlayAI::UpdateTask36(int slot, FielderTaskRecord*)
{
    cPlayer* fielder = GetDefender(slot);
    cBallActor* ball = mBall;
    cPlayer* last = ball->mAttachedPlayer;
    if (!last)
        last = ball->mThrower;
    if (!last)
        return;
    if (ball->mAttachedPlayer == fielder) {
        ClearAdditionalFielderSlot(slot);
        RefreshFielderAssignments(slot, 0);
    } else {
        cPlayer* receiver = ball->mReceiver;
        if (!ball->mAttachedPlayer && receiver) {
            SelectTaskFielder(slot);
            if (mSituation.mBaseAssignments90.mSlots[BASE_HOME]
                == ball->mReceiver->mInt460) {
                if (IsUserFielding() == 1 && ball->mReceiver->mInt460 == INFIELD_CATCHER) {
                    ClearSelectedTasks(0, 0);
                    QueueTask48(BASE_HOME, ball->mThrower);
                } else {
                    ClearSelectedTasks(0, 1);
                    QueueTask20(BASE_HOME, ball->mThrower);
                }
                QueueTask41();
            } else {
                ClearAdditionalFielderSlot(slot);
                ClearSelectedTasks(0, 0);
                QueueTask37(1.0f);
                if (mSituation.mBaseAssignments90.mSlots[BASE_FIRST] == -1)
                    QueueBaseCoverTask(BASE_FIRST, 1);
                else
                    QueueTask41();
            }
        }
    }
}

// Task 14 walks the fielder to a spot. A runner who can still be out calls off the walk of the
// fielder with the ball, and once at the spot the fielder watches the ball.
void cLivePlayAI::UpdateTask14(int slot, FielderTaskRecord* record)
{
    FielderTask& task = record->mList.mTasks[0];
    cPlayer* fielder = GetDefender(slot);
    cBallActor* ball = mBall;
    if (task.mUnkA4 == 1) {
        float time = fielder->GetActionTime(task.mUnk38, task.mUnkC, task.mUnk10);
        float now = mScene->GetFrameTime();
        task.mUnk80 = now + time + 1.0f / 30.0f;
        task.mUnkA4 = 0;
    }
    if (ball->mAttachedPlayer == fielder && HasRunnerForTest(3) == 1) {
        AssignBaseCovers(1);
        RefreshFielderAssignments(slot, 0);
        return;
    }
    const float near = (0.3f * 12.0f) * (0.3f * 12.0f);
    float distance =
        GroundLengthSquared(Subtract(Flatten(fielder->GetPosition()), task.mUnk38));
    if (mScene->GetCurrentID() == kStateStartOfPlay)
        task.mUnkC = 2;
    else
        task.mUnkC = 1;
    if (distance < near) {
        task.ResetOptions();
        SelectTaskFielder(slot);
        QueueWatchTask(-1.0f, 1, 2);
    }
}

// Task 16 covers a base. A fielder who finds another one covering it takes over when they get there
// no later, and else backs the base up or gets task 41. The task ends when the ball's holder takes
// the base, when the fielder has the ball and when the first baseman is needed at home plate. The
// pitcher stays out of the way at home while the catcher is in animation 33 or 34.
void cLivePlayAI::UpdateTask16(int slot, FielderTaskRecord* record)
{
    FielderTask& task = record->mList.mTasks[0];
    cPlayer* fielder = GetDefender(slot);
    cBallActor* ball = mBall;
    if (task.mUnkA4 == 1)
        task.mUnkA4 = 0;
    int base = task.mTargetBase;
    int coverSlot = mSituation.mBaseAssignments90.GetSlot(base);
    if (coverSlot == -1) {
        mSituation.mBaseAssignments90.SetSlot(base, slot);
    } else if (coverSlot != slot) {
        COORD3 spot = GetBaseCoverSpot(base, ball, fielder, 0);
        cPlayer* cover = GetDefender(coverSlot);
        float time = fielder->GetActionTime(spot, 4, 10);
        float coverTime = cover->GetActionTime(spot, 4, 10);
        if (coverTime < time) {
            int backup = mSituation.mBaseAssignmentsA4.GetSlot(base);
            if ((slot != INFIELD_PITCHER && backup == -1) || backup == slot) {
                SelectTaskFielder(slot);
                ClearBothBaseAssignments(slot);
                ClearSelectedTasks(1, 1);
                QueueAlternateBaseTask(base, 2, 3);
            } else {
                SelectTaskFielder(slot);
                ClearBothBaseAssignments(slot);
                ClearSelectedTasks(1, 0);
                QueueTask41();
            }
            return;
        }
        int backup = mSituation.mBaseAssignmentsA4.GetSlot(base);
        SelectTaskFielder(coverSlot);
        ClearBothBaseAssignments(coverSlot);
        ClearSelectedTasks(1, 1);
        if ((backup == -1 || backup == slot)
            && (coverSlot != INFIELD_FIRSTBASE || base != BASE_FIRST))
            QueueAlternateBaseTask(base, 2, 3);
        else
            QueueTask41();
        ClearBothBaseAssignments(slot);
        mSituation.mBaseAssignments90.SetSlot(base, slot);
    }
    if (GiveBaseToBallHolder(base, slot) == 1) {
        mPredictions.mAssignments[slot].mFlag = 0;
        return;
    }
    if (ball->mAttachedPlayer == fielder) {
        RefreshFielderAssignments(slot, 0);
        return;
    }
    if (slot == INFIELD_PITCHER && base == BASE_HOME) {
        cPlayer* catcher = GetDefender(INFIELD_CATCHER);
        if (IsAnimationCode33(catcher, 0) == 1 || IsAnimationCode34(catcher, 0) == 1) {
            task.mUnk38 = MakeCoords(180.0f, 0.0f, 180.0f);
            return;
        }
    }
    if (slot == INFIELD_FIRSTBASE) {
        int selected = mTaskFielderSlot;
        mTaskFielderSlot = INFIELD_FIRSTBASE;
        if (ShouldFirstBasemanCover(BASE_HOME) == 1) {
            SelectTaskFielder(INFIELD_FIRSTBASE);
            ClearSelectedTasks(0, 0);
            ClearAdditionalFielderSlot(INFIELD_FIRSTBASE);
            AssignSelectedFielderToFirstBase(3);
            QueuePitcherAlternateHomeTask();
            mTaskFielderSlot = selected;
            return;
        }
        mTaskFielderSlot = selected;
    }
    PlanBaseCover(slot, &task);
}

// Task 17 backs up a base. The fielder takes the base over when its coverer goes for a ball that is
// not near it. In a rundown, except in state 5, they also do when nobody covers
// it, or when they would be there over a second before a coverer who is over ten feet away. The
// shortstop and the second baseman may leave to relay the ball.
void cLivePlayAI::UpdateTask17(int slot, FielderTaskRecord* record)
{
    FielderTask& task = record->mList.mTasks[0];
    int base = task.mTargetBase;
    cPlayer* fielder = GetDefender(slot);
    cBallActor* ball = mBall;
    COORD3 spot = GetBasePosition(base);
    if (task.mUnkA4 == 1) {
        task.mUnk38 = gNoCoords;
        task.mUnkA4 = 0;
    }
    if (ball->mAttachedPlayer == fielder) {
        ClearBothBaseAssignments(slot);
        RefreshFielderAssignments(slot, 0);
        return;
    }
    if (CanTakeBase(base, slot) == 1) {
        mSituation.mBaseAssignments90.Clear(base);
        SelectTaskFielder(slot);
        ClearBothBaseAssignments(slot);
        ClearTrackedFielderSlot(slot);
        ClearSelectedTasks(1, 1);
        if (mSituation.mUnk20 && slot == INFIELD_PITCHER
            && mSituation.mSelectedFielderSlot == INFIELD_CATCHER)
            QueueWatchTask(1.2f, 2, 3);
        QueueBaseCoverTask(base, 1);
        return;
    }
    if (mSituation.mInRundown == 1 && mSituation.mUnk0 != 5) {
        int coverSlot = mSituation.mBaseAssignments90.GetSlot(base);
        bool take = false;
        if (coverSlot == -1) {
            take = true;
        } else {
            COORD3 basePoint = kBasePositions[base];
            cPlayer* cover = GetDefender(coverSlot);
            float distance = FlatLengthSquared(Subtract(cover->mPosition, spot));
            const float far = 120.0f * 120.0f;
            if (distance > far) {
                float time = fielder->GetActionTime(basePoint, 4, 10);
                float coverTime = cover->GetActionTime(basePoint, 4, 10);
                if (time + 1.0f < coverTime)
                    take = true;
            }
        }
        if (take == 1) {
            ClearBothBaseAssignments(coverSlot);
            SelectTaskFielder(slot);
            ClearBothBaseAssignments(slot);
            ClearSelectedTasks(1, 0);
            QueueBaseCoverTask(base, 1);
            return;
        }
    }
    if ((slot == INFIELD_SHORTSTOP || slot == INFIELD_SECONDBASE) && QueueRelayTask(slot) == 1)
        return;
    PlanBaseBackup(slot, &task);
}

// Task 18 comes out to relay a throw. Within a foot of the spot the fielder waits for the ball
// (task 35). The spot moves when another base becomes the one to throw to. Once the ball is thrown
// they may follow it to a base instead.
void cLivePlayAI::UpdateTask18(int slot, FielderTaskRecord* record)
{
    cPlayer* fielder = GetDefender(slot);
    cBallActor* ball = mBall;
    if (record == 0 || ball == 0 || fielder == 0)
        return;
    FielderTask* task = &record->mList.mTasks[0];
    if (task == 0)
        return;
    if (task->mUnkA4 == 1) {
        bool ready = !IsAnimationCode22Or25Alternate(fielder, 0);
        if (ready != 1)
            return;
        SetTrackedFielderSlot(slot);
        ClearAlternateFielderSlot(slot);
        task->mUnkA4 = 0;
    }
    int base;
    const float far = 1980.0f * 1980.0f;
    float distance = GroundLengthSquared(ball->mPosition);
    if (ball->mThrower && FollowThrowToBase(slot) == 1)
        return;
    if (!GetLiveBallCatchPoint(&task->mUnk44) && mSituation.mUnk3C == 1) {
        if (ball->mAttachedPlayer) {
            task->mUnk44 = ball->mAttachedPlayer->mPosition;
            if (distance > far)
                base = -1;
        } else {
            task->mUnk44 = ball->mPosition;
        }
    }
    TrackedFielderSlots* tracked = 0;
    base = -1;
    TrackedFielderSlots* slots = &mSituation.mTracked;
    if (slots->mTrackedSlot == slot) {
        tracked = slots;
        base = tracked->mTrackedValue;
    }
    COORD3 here = fielder->GetPosition();
    COORD3 spot = task->mUnk38;
    const float near = 12.0f * 12.0f;
    if (FlatDistanceSquared(here, spot) < near) {
        SelectTaskFielder(slot);
        ClearBothBaseAssignments(slot);
        ClearSelectedTasks(1, 0);
        QueueTask35(&here, base, 3, 3);
        return;
    }
    int next;
    if (ball->mAction != BALL_THROWN || ball->mReceiver != fielder)
        next = -1;
    if (base != -1) {
        SelectTaskFielder(slot);
        next = ChooseCutoffBase();
        if (next != -1)
            base = next;
    }
    if (tracked && tracked->mTrackedValue != base) {
        tracked->mTrackedValue = base;
        task->mTargetBase = base;
        task->mUnk38 = GetCutoffSpot(base, slot, task->mUnk44);
        task->mUnk38.y = 0.0f;
    }
    task->mUnk94 = 1;
    task->mUnk50 = Subtract(task->mUnk44, task->mUnk38);
    task->mUnk50.y = 0.0f;
}

// Task 19 stands in line behind the relay man for a throw home, when the ball is over 140 feet from
// the plate. Within a foot of the spot the fielder waits there (task 36). Once an infielder has the
// ball, or a throw goes to somebody who does not cover home, they cover first base, or get task 41
// when it has a coverer. When the throw goes to the one who does, they back home plate up.
void cLivePlayAI::UpdateTask19(int slot, FielderTaskRecord* record)
{
    FielderTask& task = record->mList.mTasks[0];
    cPlayer* fielder = GetDefender(slot);
    cBallActor* ball = mBall;
    if (task.mUnkA4 == 1) {
        if (!GetLiveBallCatchPoint(&task.mUnk44) && mSituation.mUnk3C == 1) {
            if (ball->mAttachedPlayer)
                task.mUnk44 = ball->mAttachedPlayer->mPosition;
            else
                task.mUnk44 = ball->mPosition;
        }
        float far = 1680.0f * 1680.0f;
        float distance = FlatDistanceSquared(kBasePositions[BASE_HOME], task.mUnk44);
        if (distance > far) {
            task.mUnk38 = GetTrailSpot(BASE_HOME, slot, task.mUnk44);
            task.mUnkA4 = 0;
        } else {
            task.mUnk38 = fielder->mPosition;
        }
    }
    if (ball->mAttachedPlayer && ball->mAttachedPlayer->IsInfieldSlot() == 1) {
        SelectTaskFielder(slot);
        ClearBothBaseAssignments(slot);
        ClearSelectedTasks(1, 0);
        if (mSituation.mBaseAssignments90.GetSlot(BASE_FIRST) == -1)
            QueueBaseCoverTask(BASE_FIRST, 1);
        else
            QueueTask41();
    }
    if (task.mUnkA4 == 1)
        return;
    COORD3 here = fielder->GetPosition();
    COORD3 spot = task.mUnk38;
    const float near = 12.0f * 12.0f;
    if (FlatDistanceSquared(here, spot) < near) {
        SelectTaskFielder(slot);
        ClearSelectedTasks(0, 0);
        QueueTask36(&here, BASE_HOME, 3, 3);
        return;
    }
    if (ball->mAction == BALL_THROWN && ball->mReceiver != fielder) {
        SelectTaskFielder(slot);
        if (mSituation.mBaseAssignments90.GetSlot(BASE_HOME) == ball->mReceiver->mInt460) {
            if (IsUserFielding() == 1 && ball->mReceiver->mInt460 == INFIELD_CATCHER) {
                ClearSelectedTasks(0, 0);
                QueueTask48(BASE_HOME, ball->mThrower);
            } else {
                ClearSelectedTasks(0, 1);
                QueueTask20(BASE_HOME, ball->mThrower);
            }
            QueueTask41();
        } else {
            ClearAdditionalFielderSlot(slot);
            ClearSelectedTasks(0, 0);
            if (mSituation.mBaseAssignments90.GetSlot(BASE_FIRST) == -1)
                QueueBaseCoverTask(BASE_FIRST, 1);
            else
                QueueTask41();
        }
    }
    task.mUnk94 = 1;
    task.mUnk50 = Subtract(task.mUnk44, task.mUnk38);
    task.mUnk50.y = 0.0f;
}

// Whether a runner beats the throw that is on its way to home plate. With nobody to put out there
// it is true.
bool cLivePlayAI::CanRunnerBeatThrowHome()
{
    cBallActor* ball = mBall;
    if (mSituation.mEstimates.mUnk18 == 1)
        return false;
    if (mSituation.mBaseAssignments90.mSlots[BASE_HOME] != ball->mReceiver->mInt460)
        return false;
    cPlayer* runner = 0;
    if (!HasRunnerForBaseTest(2, BASE_HOME, &runner))
        return true;
    float runnerTime = mScene->mUnk700->mRunnerAI->EstimateRunnerTime(runner->mSlot, BASE_HOME);
    float ballTime = ball->mThrowTime - ball->mFlightTime;
    float margin = 0.0f;
    if (mSituation.mPlayPriority == PRIORITY_STOP_RUN)
        margin = 0.2f;
    else
        margin = 0.0f;
    return ballTime >= runnerTime + margin;
}

// Task 20 backs up the player a throw is meant for. The fielder goes to where the ball will pass
// them in the next 3.5 seconds, when they can be there within 0.4 seconds of it and that is neither
// within 30 feet of the player nor over 9.5 feet up. While the ball is more than a second away they
// cut it off if a runner would beat it home. In the last second they step seven feet aside when it
// would pass within five feet of them.
void cLivePlayAI::UpdateTask20(int slot, FielderTaskRecord* record)
{
    cPlayer* fielder = GetDefender(slot);
    FielderTask& task = record->mList.mTasks[0];
    cBallActor* ball = mBall;
    cPlayer* receiver = task.mTargetPlayer;
    if (task.mUnkA4 == 1) {
        if (ball->mAttachedPlayer != receiver) {
            task.mUnkA4 = 0;
            const float window = 3.5f;
            float time = -1.0f;
            float offset = -1.0f;
            float from = 0.0f;
            float to = from + window;
            COORD3 here = Flatten(fielder->mPosition);
            COORD3 point = gZeroCoord3;
            time = ball->FindNearestTime(here, from, to, &point, &offset);
            const float high = 114.0f;
            const float close = 360.0f * 360.0f;
            float distance = GroundLengthSquared(Subtract(point, Flatten(receiver->mPosition)));
            bool useful = point.y <= high;
            if (distance < close)
                useful = false;
            if (useful == 1) {
                float arrival = fielder->GetFieldingTime(point, &point, kPaceSprint, 9, 0, 0);
                const float margin = 0.4f;
                if (arrival > time + margin) {
                    useful = false;
                } else {
                    task.mUnk84 = mScene->GetFrameTime() + time;
                    task.mUnk44 = point;
                    task.mUnk38 = point;
                    task.mUnk38.y = 0.0f;
                }
            }
            if (!useful) {
                SelectTaskFielder(slot);
                ClearSelectedTasks(0, 0);
                QueueTask41();
            }
        }
    } else {
        const float late = 1.0f;
        float now = mScene->GetFrameTime();
        if (now < task.mUnk84 - late) {
            float left = task.mUnk84 - late;
            left -= now;
            if (CanRunnerBeatThrowHome() == 1) {
                SelectTaskFielder(mSituation.mSelectedFielderSlot);
                ClearSelectedTasks(0, 1);
                QueueTask41();
                SelectTaskFielder(slot);
                ClearBothBaseAssignments(slot);
                ClearSelectedTasks(1, 0);
                COORD3 point = task.mUnk44;
                float ballTime = task.mUnk84 - mScene->GetFrameTime();
                float arrival = fielder->GetFieldingTime(point, &point, kPaceSprint, 9, 0, 0);
                float spare = ballTime - arrival;
                const float enough = 0.5f;
                int kind;
                if (spare < enough)
                    kind = 7;
                else if (GetTrackedFielderSlot() == slot)
                    kind = 8;
                else
                    kind = 1;
                cPlayer* thrower = ball->mThrower;
                COORD3 facing =
                    Subtract(gZeroCoord3, Normalize(ball->GetVelocityAfter(0.0f)));
                float catchTime = 0.0f;
                COORD3 hand = gNoCoords;
                PredictCatch(thrower, fielder, -1, kind, THROW_ZONE_CENTER, -1, 0, point, facing,
                             &catchTime, &hand, 0, 0);
                float time = ballTime < catchTime ? catchTime : ballTime;
                QueueThrowCatch(kind, -1, THROW_ZONE_CENTER, time, -1, 0, point, hand, facing, 0);
                mScene->mUnk700->mRunnerAI->SetReferencePlayer(fielder);
                return;
            }
        } else {
            float left = CLAMP(task.mUnk84 - mScene->GetFrameTime(), 0.0f, 999.0f);
            COORD3 here = fielder->GetHipsAtTime(left);
            float offset = 0.0f;
            ball->FindNearestTime(here, 0.0f, 4.0f, 0, &offset);
            if (offset < 60.0f) {
                COORD3 up = { 0.0f, 1.0f, 0.0f };
                COORD3 velocity = ball->GetVelocityAfter(0.0f);
                COORD3 side = CrossProduct(up, velocity);
                side.y = 0.0f;
                side = Normalize(side);
                const float step = 84.0f;
                side = Scale(side, step);
                AddTo(task.mUnk38, side);
                task.mUnkC = 4;
                task.mUnk8 = 3;
            }
        }
    }
    task.mUnk94 = 1;
    task.mUnk50 = Subtract(Flatten(ball->mPosition), Flatten(fielder->mPosition));
    task.mUnk50.y = 0.0f;
}

// Task 21 keeps off the line of a throw. It ends once a player other than the thrower has the ball.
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

// Task 23 watches the ball. The fielder turns to it, to the player who has it or to whom that player
// throws to. When the computer runs the defense, the nearest fielder is sent after a ball that has
// flown for half a second and landed while nobody saw to it.
void cLivePlayAI::UpdateTask23(int slot, FielderTaskRecord* record)
{
    cBallActor* ball = GetBall();
    FielderTask& task = record->mList.mTasks[0];
    cPlayer* fielder = GetDefender(slot);
    if (task.mUnk80 < 0.0f && record->mList.mCount > 1)
        task.ResetOptions();
    if (task.mUnkA4 == 1)
        task.mUnkA4 = 0;
    if ((slot == INFIELD_SHORTSTOP || slot == INFIELD_SECONDBASE) && QueueRelayTask(slot) == 1)
        return;
    task.mUnk94 = 1;
    task.mUnk50 = Subtract(ball->mPosition, fielder->mPosition);
    task.mUnk50.y = 0.0f;
    cPlayer* holder = ball->mAttachedPlayer;
    if (holder) {
        if (holder == fielder) {
            mFielderAI->ClearSecondaryFielderSlots();
            mFielderAI->ClearPrimaryFielderSlots();
            AssignBaseCovers(1);
            ClearBothBaseAssignments(slot);
            RefreshFielderAssignments(slot, 0);
        } else if (IsAnimationCode28Or29(holder, 0) == 1) {
            cPlayer* target = holder->mThrowReceiver;
            if (target) {
                task.mUnk50 = Subtract(target->mPosition, fielder->mPosition);
            }
        } else {
            task.mUnk50 = Subtract(holder->mPosition, fielder->mPosition);
        }
    } else if (mScene->GetControllerSlot(4) == -1 && ball->mAction == 1 && ball->mFlightTime > 0.5f
               && !IsBallAttended()) {
        float landing = ball->FindNextEventTime(FLIGHT_BALLPARK, 0.0f);
        if (landing != -1.0f && ball->mFlightTime > landing)
            ChaseLooseBall(-1);
    }
}

// Task 33 looks the runner on third back before the play on another runner. The fielder thinks
// again every third update and goes on with the play once there is no need to look, or after four
// seconds.
void cLivePlayAI::UpdateTask33(int slot, FielderTaskRecord* record)
{
    FielderTask& task = record->mList.mTasks[0];
    int limit = 240 / gFrameStep;
    if (task.mUnkA4 == 1) {
        task.mUnkA4 = 0;
        task.mRemainingTime = 0.0f;
    }
    task.mRemainingTime += 1.0f;
    if ((int)task.mRemainingTime % 3 == 0) {
        UpdateEstimates(0);
        ChooseOut(0, 0);
        cPlayer* runner = 0;
        if (!ShouldLookRunnerBack(&runner) || task.mRemainingTime >= limit) {
            mSituation.mUnk6C = 1;
            AssignBaseCovers(1);
            RefreshFielderAssignments(slot, 1);
        }
    }
}

// Task 34 walks the ball in while no play is worth making. Every third update the fielder thinks
// again about the runners, and starts a play when there is one.
void cLivePlayAI::UpdateTask34(int slot, FielderTaskRecord* record)
{
    FielderTask& task = record->mList.mTasks[0];
    cPlayer* fielder = GetDefender(slot);
    cPlayer* runner = task.mTargetPlayer;
    if (runner) {
        task.mUnk38 = runner->mPosition;
        if (!runner->CanBePutOut())
            task.mTargetPlayer = FindLeadingRunnerWithoutBaseCommand();
    }
    float distance = FlatLengthSquared(Subtract(kMoundPosition, fielder->mPosition));
    if (HasRunnerForTest(3) == 1 && distance > 1140.0f * 1140.0f) {
        if (task.mTargetPlayer) {
            task.mUnk4 = 31;
            task.mUnkC = 3;
            task.mUnk8 = 2;
        } else {
            task.mUnk4 = 5;
            task.mUnkC = 3;
            task.mUnk8 = 1;
        }
    } else if (HasRunnerForTest(4) == 1) {
        if (task.mTargetPlayer && MatchesRunnerTest(4, task.mTargetPlayer) == 1) {
            task.mUnk4 = 31;
            task.mUnkC = 2;
            task.mUnk8 = 2;
        } else {
            task.mUnk4 = 5;
            task.mUnkC = 2;
            task.mUnk8 = 1;
        }
    } else {
        task.mUnk4 = 3;
        task.mUnkC = 2;
    }
    if (task.mUnk4 == 31) {
        ClearBothBaseAssignments(slot);
        AssignBaseCovers(0);
    }
    task.mRemainingTime += 1.0f;
    if (task.mRemainingTime >= 3.0f) {
        int play = mScene->mUnk700->mRunnerAI->mUnkC;
        if (HasRunnerForTest(3) == 1) {
            mSituation.mOutCandidates.mNoOut = mSituation.mUnk34 = 0;
            play = 0;
        }
        task.mRemainingTime = 0.0f;
        UpdateEstimates(0);
        ChooseOut(0, 0);
        int base = mSituation.mOutCandidates.GetBase();
        if (play == 1 || mSituation.mOutCandidates.mNoOut == 1) {
            ClearTrackedFielderSlot(slot);
            WindDownPlay(slot);
        } else {
            bool start = false;
            if (base != -1 && mSituation.mOutCandidates.mNotClose == 0
                && mSituation.mEstimates.mOutInTime == 1)
                start = true;
            float limit = 0.5f;
            if (mSituation.mPlayPriority == PRIORITY_STOP_RUN
                && mSituation.mOutCandidates.GetBase() == BASE_HOME) {
                limit += 0.3f;
                if (mSituation.mEstimates.mUnk18 == 1)
                    start = true;
            }
            if (task.mUnk4 == 31
                && task.mTargetPlayer != mSituation.mOutCandidates.GetRunner()
                && mSituation.mOutCandidates.GetMargin() > limit)
                start = false;
            if (start == 1) {
                AssignBaseCovers(1);
                RefreshFielderAssignments(slot, 1);
            }
        }
    }
}

// Task 37 stands still for a while. The fielder faces the ball. When they have it they get a new job
// once the task's time is up, or at once when the out is a close one.
void cLivePlayAI::UpdateTask37(int slot, FielderTaskRecord* record)
{
    FielderTask& task = record->mList.mTasks[0];
    cPlayer* fielder = GetDefender(slot);
    cBallActor* ball = mBall;
    if (task.mUnkA4 == 1)
        task.mUnkA4 = 0;
    if (ball->mAttachedPlayer == fielder) {
        task.mRemainingTime -= 1.0f / 60.0f;
        if (task.mRemainingTime <= 0.0f || mSituation.mOutCandidates.IsNotClose() == 0)
            RefreshFielderAssignments(slot, 0);
    } else {
        task.mUnk94 = 1;
        task.mUnk50 = Subtract(ball->mPosition, fielder->mPosition);
        task.mUnk50.y = 0.0f;
    }
}

// Task 24 takes the ball to a base to put a runner out. The task is over once the fielder has
// touched the base or the runner cannot be put out. A computer's fielder who would lose the race
// goes for the runner instead, when they are over six feet from the base and within eight feet of
// the line to it.
void cLivePlayAI::UpdateTask24(int slot, FielderTaskRecord* record)
{
    FielderTask& task = record->mList.mTasks[0];
    cPlayer* fielder = GetDefender(slot);
    cBallActor* ball = mBall;
    cPlayer* runner = task.mTargetPlayer;
    bool done = false;
    bool touched = false;
    if (fielder->mInt730 == task.mTargetBase) {
        fielder->mInt730 = -1;
        task.ResetOptions();
        if (fielder == ball->mAttachedPlayer) {
            done = true;
            touched = true;
        }
    }
    if (runner == 0 || !runner->CanStillBeOut())
        done = true;
    if (done == 1) {
        if (record->mList.mCount > 1 && touched == 1) {
            if (record->mList.mTasks[1].mCode != 3)
                RefreshFielderAssignments(slot, 0);
        } else {
            RefreshFielderAssignments(slot, 0);
        }
        return;
    }
    if (IsUserFielding())
        return;
    int base = task.mTargetBase;
    int previous = base ? base - 1 : BASE_HOME;
    COORD3 spot = GetBasePosition(base);
    float far = 72.0f * 72.0f;
    float distance = FlatLengthSquared(Subtract(spot, fielder->mPosition));
    if (distance > far) {
        COORD3 nearest = gNoCoords;
        float offLine = FindNearestBaseLinePoint(previous, base, fielder->mPosition, &nearest);
        if (offLine < 96.0f * 96.0f) {
            float runnerTime = runner->GetRunTime(spot, 3, 10);
            float fielderTime = fielder->GetRunTime(spot, 3, 10);
            if (fielderTime > runnerTime) {
                SelectTaskFielder(slot);
                ClearBothBaseAssignments(slot);
                ClearSelectedTasks(1, 1);
                QueueTask26(runner);
                mSituation.mInRundown = 1;
                mSituation.mRundown.mRunner = runner;
                runner->SetFlag04_3(1);
                mPredictions.mAssignments[slot].mFlag = 0;
                return;
            }
        }
    }
    CoverTargetBase(slot, &task);
}

// Task 25 tags a runner. The task is over once the tag is made or the runner cannot be put out. It
// is also given up when the runner is not in animation 14 or 19 and no longer runs for the base, or
// does so slower than five miles an hour.
void cLivePlayAI::UpdateTask25(int slot, FielderTaskRecord* record)
{
    FielderTask& task = record->mList.mTasks[0];
    cPlayer* fielder = GetDefender(slot);
    cPlayer* runner = task.mTargetPlayer;
    bool done = false;
    if (IsAnimationCode34(fielder, 0) == 1) {
        done = true;
    } else if (task.mRemainingTime <= 0.0f) {
        if (!runner->CanStillBeOut())
            done = true;
    } else if (runner->mFlag04_2) {
        done = true;
    } else {
        task.mRemainingTime -= 1.0f;
    }
    if (done == 1) {
        if (task.mTargetBase == BASE_HOME && IsAnimationCode34(fielder, 0) == 1) {
            if (fielder->mScene->mBall->mAttachedPlayer)
                return;
            fielder->RollHomeTagInjury();
            SelectTaskFielder(slot);
            ClearSelectedTasks(0, 1);
            QueueTask41();
            if (HasRunnerForTest(0) == 1) {
                ChaseLooseBall(slot);
                return;
            }
        }
        ClearTrackedFielderSlot(slot);
        if (fielder->mHeldBall) {
            fielder->RollHomeTagInjury();
            RefreshFielderAssignments(slot, 0);
        } else {
            SelectTaskFielder(slot);
            ClearSelectedTasks(0, 1);
            QueueTask41();
            if (HasRunnerForTest(0) == 1)
                ChaseLooseBall(slot);
        }
    } else {
        const float running = 88.0f;
        float speed = runner->GetSpeed();
        if (!IsAnimationCode14Or19(runner, 0)
            && (!MatchesRunnerBaseTest(2, runner, task.mTargetBase) || speed < running))
            RefreshFielderAssignments(slot, 0);
        else
            CoverTargetBase(slot, &task);
    }
}

// Tells the game that a fielder has begun to chase a runner, once a play.
void cLivePlayAI::RaiseChaseRunner(cPlayer* fielder, cPlayer* runner)
{
    if (mSituation.mUnk44 == 0 && mSituation.mInRundown == 1 && runner->GetFlag04_3() == 1) {
        cChaseRunnerEvent event;
        event.SetRunner(runner);
        event.SetFielder(fielder);
        RaiseEvent(&mScene->mSceneEventNode, event.mCode, &event, 0, 0);
        mSituation.mUnk44 = 1;
    }
}

// Task 26 is a rundown: the fielder with the ball chases a runner caught between bases. They run on
// while they are nearer to the base than the runner, would get there first, are in animation 30 or
// 31, or the runner moves slower than 5 miles an hour. Otherwise they may throw to the man at the
// base. Every half second there is a one in five chance of it, a little more when the runner pulls
// away and less when they gain, if they run faster than 5 miles an hour, are 10 to 30 feet behind
// the runner and the runner has over 20 feet to go. They throw for certain once the runner is
// within a distance of the base that is partly luck and partly how far the fielder is beaten. The
// chase is dropped when the runner is safe or no longer caught, or when another runner is the
// better play.
void cLivePlayAI::UpdateTask26(int slot, FielderTaskRecord* record)
{
    FielderTask& task = record->mList.mTasks[0];
    cPlayer* fielder = GetDefender(slot);
    const float pause = 0.5f;
    if (task.mUnkA4 == 1) {
        task.mRemainingTime = pause;
        task.mUnkA4 = 0;
    }
    if (!IsAnimationCode15(task.mTargetPlayer, 0))
        task.mUnk4 = 31;
    bool drop = false;
    if (task.mRemainingTime <= 0.0f)
        ForecastRunners(0);
    if (mSituation.mEstimates.mUnk18 > 1) {
        int last = FindLastEligibleRunnerSlot();
        if (last != task.mTargetPlayer->mSlot) {
            RunnerForecast* other = mSituation.mEstimates.GetRunner(last);
            if (other->mAdvancing != 0 && other->mProgress > 0.1f)
                drop = true;
        }
    }
    cPlayer* runner = task.mTargetPlayer;
    if (!runner->CanBePutOut() || runner->IsSafe() || drop == 1) {
        mSituation.mRundown.Clear();
        mSituation.mInRundown = 0;
        mSituation.mUnk44 = 0;
        runner->SetFlag04_3(0);
        RefreshFielderAssignments(slot, 0);
        return;
    }
    cPlayer* caught = 0;
    if (StartRundown(&caught) == 1)
        runner = caught;
    int base = runner->GetAdvanceBase();
    int cover = mSituation.mBaseAssignments90.GetSlot(base);
    bool keepRunning = false;
    float runnerTime = mScene->mUnk700->mRunnerAI->EstimateRunnerTime(runner->mSlot, base);
    COORD3 spot = kBasePositions[base];
    float fielderTime = fielder->GetRunTime(kBasePositions[base], task.mUnkC, 10);
    float runnerDistance = GroundLengthSquared(Subtract(spot, runner->mPosition));
    float fielderDistance = GroundLengthSquared(Subtract(spot, fielder->mPosition));
    float gap = GroundLengthSquared(Subtract(fielder->mPosition, runner->mPosition));
    float runnerSpeed = Sqrt(runner->mFloat8E8) / (gFrameStep * (1.0f / 60.0f));
    float fielderSpeed = Sqrt(fielder->mFloat8E8) / (gFrameStep * (1.0f / 60.0f));
    if (fielderDistance < runnerDistance)
        keepRunning = true;
    else if (fielderTime < runnerTime)
        keepRunning = true;
    else if (IsAnimationCode30Or31(fielder, 0))
        keepRunning = true;
    else if (runnerSpeed < 5.0f * 17.6f)
        keepRunning = true;
    if (keepRunning == 1)
        return;
    const float far = 240.0f * 240.0f;
    const float nearest = 120.0f * 120.0f;
    const float farthest = 360.0f * 360.0f;
    if (runnerDistance > far && gap > nearest && gap < farthest && fielderSpeed > 5.0 * 17.6f
        && task.mRemainingTime <= 0.0f) {
        task.mRemainingTime = pause;
        float chance = 20.0f;
        float gain = fielderSpeed - runnerSpeed;
        if (gain < -2.0f * 17.6f)
            chance += 5.0f;
        else if (gain > 2.0f * 17.6f)
            chance -= 5.0f;
#line 6817 "/mvp2004/source/common/ai/fielder/liveplaytasks.cpp"
        if (mScene->RandomFloat(100.0f, __FILE__, __LINE__) < chance) {
            SelectTaskFielder(slot);
            ClearSelectedTasks(0, 0);
            ThrowToFielder(slot, base, cover, 1);
            QueueTask26(runner);
            QueueTask41();
            return;
        }
    } else {
        task.mRemainingTime -= 1.0f / 60.0f;
    }
    if (cover == -1) {
        AssignBaseCovers(0);
        cover = mSituation.mBaseAssignments90.GetSlot(base);
    }
    if (cover != -1) {
        float coverDistance =
            GroundLengthSquared(Subtract(spot, GetDefender(cover)->mPosition));
        if (fielderDistance < coverDistance)
            cover = -1;
    }
    float range = 0.0f;
    if (base != runner->GetTargetBase()) {
#line 6862 "/mvp2004/source/common/ai/fielder/liveplaytasks.cpp"
        float feet = mScene->RandomFloat(10.0f, __FILE__, __LINE__) + 40.0f;
        range = feet * 12.0f * (feet * 12.0f);
    } else {
#line 6868 "/mvp2004/source/common/ai/fielder/liveplaytasks.cpp"
        float feet = mScene->RandomFloat(15.0f, __FILE__, __LINE__) + 25.0f;
        range = feet * 12.0f * (feet * 12.0f);
    }
    float beaten = CLAMP(1.0f - runnerTime / fielderTime, 0.0f, 1.0f);
    float extra = beaten * 420.0f * (beaten * 420.0f);
    range += extra;
    if (cover != -1 && cover != slot && runnerDistance < range) {
        SelectTaskFielder(slot);
        ClearBothBaseAssignments(slot);
        AssignBaseCovers(0);
        ClearSelectedTasks(1, 0);
        ThrowToFielder(slot, base, cover, 0);
        QueueTask41();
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

// Task 28 goes for a ball without catching it. It lasts until a fielder has the ball. If it is this
// one, they get a new task at once.
void cLivePlayAI::UpdateTask28(int slot, FielderTaskRecord* record)
{
    FielderTask& task = record->mList.mTasks[0];
    cBallActor* ball = mBall;
    if (task.mUnkA4 == 1) {
        CoverBaseLeftForBall(slot, task.mUnk84, &task.mUnk44);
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
            return IsSteeringAnyToBall();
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

// Whether somebody has the ball or goes for it. It is also true when the computer does not run the
// defense and after end codes 0 to 2.
bool cLivePlayAI::IsBallAttended()
{
    if (mScene->GetControllerSlot(4) != -1 || mScene->mBall->mAttachedPlayer
        || (unsigned int)mScene->mUnk700->mUmpireAI->GetPlayEndCode() <= 2)
        return true;
    for (cPositionIterator it(mScene, POSITIONS_FIELDERS);
         it.GetPosition() != cPositionIterator::END; ++it) {
        FielderTaskList& tasks = GetTasks(it.GetPosition())->mList;
        FielderTask* task = 0;
        int i;
        for (i = 0; i < tasks.mCount; i++) {
            task = &tasks.mTasks[i];
            if (task->IsSkippedInBallTaskSearch() != 1)
                break;
        }
        if (i < tasks.mCount && (task->HasBallTarget() || task->mCode == 27))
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

// Whether a fielder is expected to get to the ball, and no more than a quarter of a second after
// the moment the ball is predicted for.
bool cLivePlayAI::HasTimelyFielderPrediction(int slot)
{
    bool timely = false;
    if (slot <= 8
        && ((mPredictions.mPositions[slot].mUnk18 >= 0.0f
             && mPredictions.mPositions[slot].mUnk1C >= 0)
            || mPredictions.mPositions[slot].mUnk4C))
        timely = true;
    const float margin = 0.25f;
    cBallActor* ball = mScene->mBall;
    float arrival = mPredictions.mPositions[slot].mUnk18 - mScene->GetFrameTime();
    float event = ball->GetFirstSelectedEventTime(0) - ball->mFlightTime;
    if (arrival - margin > event)
        timely = false;
    return timely;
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
            float arrival =
                GetDefender(slot)->GetFieldingTime(point, &point, kPaceSprint, 10, 0, 0);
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

// Works out where and how soon the fielders will have the ball, when a user runs the fielding team
// and there is a fielder to go for it. It is the catch of the fielder with the best option, or
// the place where the ball passes nearest to them when that is sooner. With onTheWay that place
// moves along the way from the live ball's catch point to it, to the point nearest the fielder. A
// sooner catch of the live ball takes its place. The time stays below 0 when there is none.
void cLivePlayAI::PredictBallControl(COORD3* point, float* time, int onTheWay)
{
    *point = gZeroCoord3;
    *time = -1.0f;
    cGameSettings* settings = mScene->mBackend->mSettings;
    if (!settings)
        return;
    int side = mScene->mBackend->mGame.mState->mState.mBattingSide == 0;
    if (settings->mControllerSlots[side] != -1 && mSituation.mOptions.mCount > 0) {
        AssignmentOption* option = mSituation.mOptions.Get(0);
        if (option) {
            FielderPositionRecord& record = mPredictions.mPositions[option->mSlot];
            if (option->mKind == OPTION_CATCH) {
                *point = record.mUnk8;
                *time = record.mUnk18;
            } else {
                *point = record.mUnk38;
                *time = record.mUnk44;
            }
            if (*time < 0.0f || (record.mArrivalTime > 0.0f && record.mArrivalTime < *time)) {
                cPlayer* fielder = GetDefender(option->mSlot);
                float late = *time;
                *point = record.mPosition;
                *time = record.mArrivalTime;
                if (onTheWay && *time >= 0.0f) {
                    COORD3 catchPoint;
                    if (mFielderAI->GetLiveBallCatchPoint(&catchPoint)) {
                        FielderSlotRules rules;
                        COORD3 from = catchPoint;
                        COORD3 to = record.mPosition;
                        *point = rules.FindNearestPointOnPath(fielder, from, to);
                        float length = Sqrt(FlatLengthSquared(Subtract(to, from)));
                        if (length > 0.0f) {
                            float share = ClampToUnit(
                                Sqrt(FlatLengthSquared(Subtract(*point, to))) / length);
                            if (share > 0.0f)
                                *time = (late - *time) * share + *time;
                        }
                    }
                }
            }
        }
        *time -= mScene->GetFrameTime();
        COORD3 catchPoint;
        if (mFielderAI->GetLiveBallCatchPoint(&catchPoint)) {
            float left = mFielderAI->GetFielderTimeLeft();
            if (left < *time) {
                *point = catchPoint;
                *time = left;
            }
        }
    }
}

// Task 29 is an outfielder backing up a teammate on the ball. They face it and watch. Once the ball
// has slowed below 10 miles an hour and in half a second will be under 5 feet up and within 100
// feet, the nearest of those backing up takes over when they can be there more than 0.1 seconds
// sooner than the fielder who goes for it. That fielder keeps it while the user moves them or
// anyone is in one of the animations 20 to 27. When somebody has the ball they wait half a second
// to two and a half before the next job.
void cLivePlayAI::UpdateTask29(int slot, FielderTaskRecord* record)
{
    const float slow = 10.0f;
    const float low = 60.0f;
    const float ahead = 0.5f;
    const float near = 1200.0f * 1200.0f;
    const float shortest = 0.5f;
    const float spread = 2.0f;
    FielderTask& task = record->mList.mTasks[0];
    cBallActor* ball = GetBall();
    cPlayer* fielder = GetDefender(slot);
    if (task.mUnkA4 == 1)
        task.mUnkA4 = 0;
    if (ball->mAttachedPlayer != 0) {
#line 7361 "/mvp2004/source/common/ai/fielder/liveplaytasks.cpp"
        float wait = mScene->RandomFloat(spread, __FILE__, __LINE__) + shortest;
        SelectTaskFielder(slot);
        ClearSelectedTasks(0, 0);
        QueueWatchTask(wait, 1, 2);
        QueueTask41();
        return;
    }
    if (mPredictions.mOverWallTime > 0.0f && mPredictions.mOverWallTime < mScene->GetFrameTime()) {
        SelectTaskFielder(slot);
        ClearBothBaseAssignments(slot);
        ClearTrackedFielderSlot(slot);
        ClearSelectedTasks(1, 1);
        QueueWatchTask(-1.0f, 1, 2);
        return;
    }
    if (mUnkB8 != 0)
        return;
    bool take = false;
    float speed = Length(ball->GetVelocityAfter(0.0f)) * (1.0f / 17.6f);
    COORD3 point = ball->GetPositionAfter(ahead);
    if (!IsAnyFielderInCode20To27() && speed < slow && point.y < low) {
        COORD3 spot = point;
        spot.y = 0.0f;
        float distance = LengthSquared(Subtract(spot, Flatten(fielder->mPosition)));
        bool controlled = PassesControlledFielderCheck();
        if (distance < near && !controlled) {
            FielderRanking ranking(this);
            ranking.SortByBallDistance(1);
            bool nearest = true;
            int i = 0;
            do {
                int other = ranking.mRanks[i].mSlot;
                if (GetTasks(other)->mList.mTasks[0].mCode == 29) {
                    if (other != slot)
                        nearest = false;
                    break;
                }
            } while (++i < 9);
            if (nearest == 1) {
                cPlayer* chaser = GetDefender(mSituation.mSelectedFielderSlot);
                float arrival = EstimateFielderArrivalTime(fielder, &point, 3);
                float chaserArrival = EstimateFielderArrivalTime(chaser, &point, 3);
                if (arrival < chaserArrival - 0.1f)
                    take = true;
            }
        }
    }
    if (take == 1) {
        mUnkB8 = 1;
        if (IsUserFielding() == 1 && !IsSceneOptionMode2()) {
            if (mFielderAI->mSecondaryFielderCount == 0 && mFielderAI->IsSceneOptionMode2())
                SwitchFielder(slot, 1);
        } else {
            ResetPositions();
            PredictBall();
            PredictPickups(0, 0);
            int previous = mSituation.mSelectedFielderSlot;
            SelectTaskFielder(slot);
            ClearBothBaseAssignments(slot);
            ClearTrackedFielderSlot(slot);
            ClearSelectedTasks(1, 1);
            FieldBall();
            FielderRanking ranking(this);
            ranking.SortByBallDistance(1);
            SelectTaskFielder(previous);
            ClearSelectedTasks(1, 1);
            if (ranking.mRanks[0].mSlot == previous || ranking.mRanks[1].mSlot == previous)
                QueueTask29(3, 4);
            else
                QueueTask41();
        }
    } else {
        task.mUnk50 = Subtract(ball->mPosition, fielder->mPosition);
        task.mUnk50.y = 0.0f;
        TrimOutfieldBackups();
    }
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

// Task 9 catches a fly ball or fields one on the ground. When the catch was planned for no sooner
// than the ball was to come down, and the ball now comes down no sooner than the catch, somebody is
// sent after it.
void cLivePlayAI::UpdateTask9(int slot, FielderTaskRecord* record)
{
    FielderTask& task = record->mList.mTasks[0];
    cBallActor* ball = mBall;
    if (task.mUnkA4 == 1) {
        CoverBaseLeftForBall(slot, task.mUnk84, &task.mUnk44);
        task.mUnkA4 = 0;
    }
    if (IsSceneOptionMode2() == 1)
        mFielderAI->WatchBaseControl(slot, -1);
    if (task.mUnk84 >= GetScheduledTime()) {
        float landing = ball->GetRemainingTime() + mScene->GetFrameTime();
        if (landing >= task.mUnk84) {
            SetScheduledTime(landing);
            SelectTaskFielder(slot);
            ClearSelectedTasks(1, 1);
            ChaseLooseBall(slot);
        }
    }
    if (ball->mAttachedPlayer) {
        mSituation.mSelectedFielderSlot = -1;
        mSituation.mUnk0 = 4;
        if (ball->mAttachedPlayer->mInt460 != slot) {
            task.ResetOptions();
        } else if (mPredictions.mUnk0 == 1 && !HasRunnerForTest(3) && !IsUserFielding()) {
            ClearBothBaseAssignments(slot);
            ClearTrackedFielderSlot(slot);
            SelectTaskFielder(slot);
            ClearSelectedTasks(1, 1);
            QueueTask37(50.0f / 60.0f);
            mPredictions.mUnk0 = 0;
        } else {
            ClearBothBaseAssignments(slot);
            ClearTrackedFielderSlot(slot);
            RefreshFielderAssignments(slot, 0);
        }
    }
}

// When this is set, nobody is sent after a ball that gets past the fielder at the wall. The game
// leaves it off.
int gNobodyChasesWallBall = 0;

// Task 10 catches or fields a ball at the wall. Once the situation's mUnk58 is over 5, a ball
// within five feet of the fielder is put in their glove. Somebody is sent after the ball as in
// task 9.
void cLivePlayAI::UpdateTask10(int slot, FielderTaskRecord* record)
{
    FielderTask& task = record->mList.mTasks[0];
    cBallActor* ball = mBall;
    if (task.mUnkA4) {
        CoverBaseLeftForBall(slot, task.mUnk84, &task.mUnk44);
        task.mUnkA4 = 0;
    }
    if (IsSceneOptionMode2() == 1)
        mFielderAI->WatchBaseControl(slot, -1);
    if (mSituation.mUnk58 > 5) {
        mSituation.mUnk58 = 0;
        if (ball && ball->mAttachedPlayer == 0) {
            cPlayer* fielder = GetDefender(slot);
            if (fielder
                && LengthSquared(Subtract(ball->mPosition, fielder->mPosition)) < 60.0f * 60.0f) {
                if (ball->mAction == 1 || ball->mLastAction == 1)
                    mScene->mUnk700->mUmpireAI->OnBallCaught(ball, fielder, 0);
                ball->AttachToPlayer(fielder);
            }
        }
    }
    if (gNobodyChasesWallBall == 0 && task.mUnk84 >= GetScheduledTime()) {
        float landing = ball->GetRemainingTime() + mScene->GetFrameTime();
        if (landing >= task.mUnk84) {
            SetScheduledTime(landing);
            SelectTaskFielder(slot);
            ClearSelectedTasks(1, 1);
            ChaseLooseBall(slot);
        }
    }
    if (ball->mAttachedPlayer) {
        mSituation.mSelectedFielderSlot = -1;
        mSituation.mUnk0 = 4;
        if (ball->mAttachedPlayer->mInt460 != slot) {
            task.ResetOptions();
        } else if (mPredictions.mUnk0 == 1 && !HasRunnerForTest(3) && !IsUserFielding()) {
            SelectTaskFielder(slot);
            ClearBothBaseAssignments(slot);
            ClearTrackedFielderSlot(slot);
            ClearSelectedTasks(1, 1);
            QueueTask37(50.0f / 60.0f);
            mPredictions.mUnk0 = 0;
        } else {
            ClearBothBaseAssignments(slot);
            ClearTrackedFielderSlot(slot);
            RefreshFielderAssignments(slot, 0);
        }
    }
}

// Task 11 leaps at the wall for the ball. It lasts until somebody has it.
void cLivePlayAI::UpdateTask11(int slot, FielderTaskRecord* record)
{
    FielderTask& task = record->mList.mTasks[0];
    cBallActor* ball = mBall;
    if (task.mUnkA4 == 1) {
        CoverBaseLeftForBall(slot, task.mUnk84, &task.mUnk44);
        task.mUnkA4 = 0;
    }
    if (IsSceneOptionMode2() == 1)
        mFielderAI->WatchBaseControl(slot, -1);
    if (ball->mAttachedPlayer) {
        mSituation.mSelectedFielderSlot = -1;
        mSituation.mUnk0 = 4;
        if (ball->mAttachedPlayer->mInt460 != slot) {
            task.ResetOptions();
        } else if (mPredictions.mUnk0 == 1 && !HasRunnerForTest(3) && !IsUserFielding()) {
            SelectTaskFielder(slot);
            ClearBothBaseAssignments(slot);
            ClearTrackedFielderSlot(slot);
            ClearSelectedTasks(1, 1);
            QueueTask37(50.0f / 60.0f);
            mPredictions.mUnk0 = 0;
        } else {
            ClearBothBaseAssignments(slot);
            ClearTrackedFielderSlot(slot);
            RefreshFielderAssignments(slot, 0);
        }
    }
}

// Task 39 starts over while the fielder is in one of two kinds of animation.
void cLivePlayAI::UpdateTask39(int slot, FielderTaskRecord* record)
{
    FielderTask& task = record->mList.mTasks[0];
    cPlayer* fielder = GetDefender(slot);
    if (IsAnimationCode13To15(fielder, 0) == 1 || IsStandingAnimation(fielder, 0) == 1)
        task.ResetOptions();
}

// Task 41 has nothing to do yet. The fielder faces the ball, or whoever it was thrown to, and every
// 0.2 seconds looks for a job that suits their position. With the ball they get one at once, and
// when the play is over they only watch.
void cLivePlayAI::UpdateTask41(int slot, FielderTaskRecord* record)
{
    cPlayer* fielder = GetDefender(slot);
    cBallActor* ball = mBall;
    if (mScene->mMode == 9) {
        if (ball->mAttachedPlayer == fielder)
            RefreshFielderAssignments(slot, 0);
        else
            SwitchFielder(slot, 0);
        return;
    }
    if (ball->mAttachedPlayer == fielder) {
        AssignBaseCovers(1);
        RefreshFielderAssignments(slot, 0);
        return;
    }
    if (mSituation.mUnk0 == 5 || mSituation.mUnk0 == 6 || mSituation.mUnk0 == 7
        || ball->IsHomeRun() == 1 || ball->IsFoul() == 1) {
        SelectTaskFielder(slot);
        ClearTrackedFielderSlot(slot);
        ClearSelectedTasks(0, 1);
        QueueTask14(1, 1);
        QueueWatchTask(-1.0f, 1, 2);
        return;
    }
    if ((slot == INFIELD_SHORTSTOP || slot == INFIELD_SECONDBASE) && QueueRelayTask(slot) == 1)
        return;
    FielderTask& task = record->mList.mTasks[0];
    task.mUnk94 = 1;
    COORD3 point = gNoCoords;
    if (ball->mAttachedPlayer || ball->mReceiver == 0)
        point = ball->mPosition;
    else
        point = ball->mReceiver->mPosition;
    task.mUnk50 = Subtract(point, Flatten(fielder->mPosition));
    if (task.mRemainingTime > mScene->GetFrameTime())
        return;
    const float wait = 0.2f;
    task.mRemainingTime = mScene->GetFrameTime() + wait;
    switch (slot) {
    case NUM_INFIELDERS + OUTFIELD_LEFT:
    case NUM_INFIELDERS + OUTFIELD_CENTER:
    case NUM_INFIELDERS + OUTFIELD_RIGHT:
        FindOutfielderJob(slot, record);
        break;
    case INFIELD_CATCHER:
        FindCatcherJob(INFIELD_CATCHER, record);
        break;
    default:
        FindInfielderJob(slot, record);
        break;
    }
}

// Task 15 counts how long it has run until a runner can be put out, and then plans the bases again.
void cLivePlayAI::UpdateTask15(int slot, FielderTaskRecord* record)
{
    FielderTask& task = record->mList.mTasks[0];
    task.mRemainingTime += 1.0f / 60.0f;
    mSituation.mUnk0 = 7;
    if (HasRunnerForTest(3) == 1) {
        mSituation.mOutCandidates.ClearNoOut();
        AssignBaseCovers(1);
        RefreshFielderAssignments(slot, 0);
    }
}

// Task 30 walks the fielder to a spot. Within six feet of it the fielder gives up their place in
// the defense, and with no more than one fielder still busy they stand and face the leading runner.
void cLivePlayAI::UpdateTask30(int slot, FielderTaskRecord* record)
{
    FielderTask& task = record->mList.mTasks[0];
    cPlayer* fielder = GetDefender(slot);
    const float near = 72.0f * 72.0f;
    float distance =
        FlatLengthSquared(Subtract(Flatten(fielder->GetPosition()), task.mUnk38));
    if (distance < near) {
        task.ResetOptions();
        mScene->AssignPlayerSlot(fielder, kSlotDugout);
        if (IsOneFielderBusyAtMost() == 1) {
            task.ResetOptions();
            SelectTaskFielder(slot);
            QueueTask15();
        }
    }
}

// Gives an outfielder something to do: the base they are down for, else a place behind the play
// while the ball is still loose. With neither they watch.
void cLivePlayAI::FindOutfielderJob(int slot, FielderTaskRecord*)
{
    SelectTaskFielder(slot);
    int base = mSituation.mBaseAssignments90.FindLastAssignedBase(slot);
    if (base != -1) {
        mSituation.mBaseAssignments90.Clear(base);
        ClearSelectedTasks(0, 0);
        QueueBaseCoverTask(base, 1);
        return;
    }
    base = mSituation.mBaseAssignmentsA4.FindLastAssignedBase(slot);
    if (base != -1) {
        mSituation.mBaseAssignmentsA4.Clear(base);
        ClearSelectedTasks(0, 0);
        QueueAlternateBaseTask(base, 2, 3);
        return;
    }
    bool backUp = false;
    if ((mSituation.mUnk0 == 1 || mSituation.mUnk0 == 2) && mSituation.mSelectedFielderSlot != -1
        && mScene->mBall->mAttachedPlayer == 0
        && mPredictions.mPositions[slot].mUnk48 <= 1)
        backUp = true;
    if (backUp == 1) {
        ClearSelectedTasks(1, 1);
        QueueTask29(3, 4);
    } else {
        ClearSelectedTasks(1, 1);
        QueueTask14(1, 1);
        QueueWatchTask(-1.0f, 1, 2);
    }
}

// Sends the catcher to home plate: to cover it, or to back it up when somebody else does. The one
// who backed it up comes off when they are after the ball, and gets task 41 when they have no task.
void cLivePlayAI::FindCatcherJob(int slot, FielderTaskRecord*)
{
    int coverSlot = mSituation.mBaseAssignments90.GetSlot(BASE_HOME);
    if (coverSlot == slot || coverSlot == -1) {
        SelectTaskFielder(slot);
        ClearTrackedFielderSlot(slot);
        ClearBothBaseAssignments(slot);
        ClearSelectedTasks(1, 1);
        QueueBaseCoverTask(BASE_HOME, 1);
        return;
    }
    int backup = mSituation.mBaseAssignmentsA4.GetSlot(BASE_HOME);
    if (backup != -1) {
        FielderTaskRecord* tasks = GetTasks(backup);
        if (tasks && tasks->mList.mCount != 0) {
            int code = tasks->mList.mTasks[0].mCode;
            if (code == 12 || code == 13)
                mSituation.mBaseAssignmentsA4.Clear(BASE_HOME);
        } else {
            SelectTaskFielder(backup);
            ClearBothBaseAssignments(backup);
            ClearSelectedTasks(1, 0);
            QueueTask41();
        }
    }
    SelectTaskFielder(slot);
    ClearTrackedFielderSlot(slot);
    ClearBothBaseAssignments(slot);
    ClearSelectedTasks(1, 1);
    QueueAlternateBaseTask(BASE_HOME, 2, 3);
}

// Finds something to do for an infielder. First come the base they cover, the base they back up,
// and the base they were given before, if nobody covers it or they would be there more than 0.3
// seconds sooner than the one who does. Then come the nearest base that nobody covers, a cutoff
// base, and for the first baseman home. Then they back up a base within 30 feet that needs
// somebody, or one within 70 feet that may need somebody, unless a fielder has the ball and can
// get it there first. The first baseman does not back up first. With nothing to do they step off
// the lines between the bases, unless they are on one of the fielder lists.
void cLivePlayAI::FindInfielderJob(int slot, FielderTaskRecord* record)
{
    bool hasTracked = GetTrackedFielderSlot() != -1;
    bool hasAdditional = GetAdditionalFielderSlot() != -1;
    if (!hasTracked || !hasAdditional) {
        int backup = mSituation.mBaseAssignmentsA4.FindLastAssignedBase(slot);
        if (backup != -1)
            mSituation.mBaseAssignmentsA4.Clear(backup);
    }
    SelectTaskFielder(slot);
    int base = mSituation.mBaseAssignments90.FindLastAssignedBase(slot);
    if (base != -1) {
        mSituation.mBaseAssignments90.Clear(base);
        ClearTrackedFielderSlot(slot);
        ClearAdditionalFielderSlot(slot);
        ClearSelectedTasks(0, 1);
        QueueBaseCoverTask(base, 1);
        return;
    }
    base = mSituation.mBaseAssignmentsA4.FindLastAssignedBase(slot);
    if (base != -1) {
        mSituation.mBaseAssignmentsA4.Clear(base);
        ClearTrackedFielderSlot(slot);
        ClearAdditionalFielderSlot(slot);
        ClearSelectedTasks(0, 1);
        QueueAlternateBaseTask(base, 2, 3);
        return;
    }
    base = mPredictions.mAssignments[slot].mUnk0;
    if (base != -1) {
        int coverSlot = mSituation.mBaseAssignments90.GetSlot(base);
        bool sooner = false;
        if (mSituation.mBaseAssignments90.GetSlot(base) != slot && coverSlot != -1) {
            cPlayer* fielder = mScene->GetLineupPlayer(4, slot);
            cPlayer* cover = mScene->GetLineupPlayer(4, coverSlot);
            COORD3 spot = kBasePositions[base];
            if (!cover->GetAction6Data() && mScene->mBall->mAttachedPlayer != cover) {
                float time = fielder->GetRunTime(spot, 3, 7);
                float coverTime = cover->GetRunTime(spot, 3, 7);
                const float margin = 0.3f;
                sooner = time < coverTime - margin;
            }
        }
        if (sooner == 1 || coverSlot == slot || coverSlot == -1) {
            mSituation.mBaseAssignments90.Clear(base);
            if (coverSlot != -1) {
                SelectTaskFielder(coverSlot);
                ClearSelectedTasks(0, 0);
                QueueTask41();
            }
            SelectTaskFielder(slot);
            ClearTrackedFielderSlot(slot);
            ClearAdditionalFielderSlot(slot);
            ClearBothBaseAssignments(slot);
            ClearSelectedTasks(1, 1);
            QueueBaseCoverTask(base, 1);
            return;
        }
    }
    BaseRanking ranking(this);
    ranking.SortByDistance(slot);
    int i;
    for (i = 0; i < NUM_BASES; i++) {
        base = ranking.mRanks[i].mBase;
        int coverSlot = mSituation.mBaseAssignments90.GetSlot(base);
        if ((coverSlot == slot || coverSlot == -1)
            && (slot != INFIELD_FIRSTBASE || GetAdditionalFielderSlot() != INFIELD_FIRSTBASE)) {
            SelectTaskFielder(slot);
            ClearTrackedFielderSlot(slot);
            ClearAdditionalFielderSlot(slot);
            ClearBothBaseAssignments(slot);
            ClearSelectedTasks(1, 1);
            QueueBaseCoverTask(base, 1);
            return;
        }
    }
    base = GetTrackedFielderValue(slot);
    if (base == -1)
        base = ChooseCutoffBase();
    if (base != -1 && CanLeaveBallForBase(base) == 1) {
        SelectTaskFielder(slot);
        ClearSelectedTasks(0, 0);
        ClearTrackedFielderSlot(slot);
        CoverBaseOrFallback(base, -1);
        return;
    }
    if (mTaskFielderSlot == INFIELD_FIRSTBASE && ShouldFirstBasemanCover(BASE_HOME) == 1) {
        SelectTaskFielder(slot);
        ClearSelectedTasks(0, 0);
        ClearAdditionalFielderSlot(slot);
        AssignSelectedFielderToFirstBase(BASE_HOME);
        QueuePitcherAlternateHomeTask();
        return;
    }
    BaseCoverNeeds needs(1, mScene->mUnk700->mFielderAI, mScene->mUnk700->mRunnerAI);
    needs.Find();
    for (i = 0; i < NUM_BASES; i++) {
        base = ranking.mRanks[i].mBase;
        int backupSlot = mSituation.mBaseAssignmentsA4.GetSlot(base);
        if (backupSlot != slot && backupSlot != -1)
            continue;
        if (needs.mBases[base].mNeeded != 1 && needs.mBases[base].mMayBeNeeded != 1)
            continue;
        if (MayRetireRunnerAt(base, slot) != 1)
            continue;
        cPlayer* fielder = GetDefender(slot);
        COORD3 here = Flatten(fielder->mPosition);
        float distance = FlatDistanceSquared(here, GetBasePosition(base));
        bool near;
        if (needs.mBases[base].mMayBeNeeded == 1) {
            near = distance < FEET_SQUARED(70.0f);
            if (near && mBall && mBall->mAttachedPlayer) {
                float throwTime = EstimateBallTransferTime(mBall, mBall->mAttachedPlayer, base,
                                                           kBasePositions[base], 0, 0, 0);
                float time = fielder->GetRunTime(kBasePositions[base], 3, 7);
                if (time > throwTime)
                    near = false;
            }
        } else {
            near = distance < FEET_SQUARED(30.0f);
        }
        if (near && slot == INFIELD_FIRSTBASE && base == BASE_FIRST)
            near = false;
        if (near == 1) {
            SelectTaskFielder(slot);
            ClearTrackedFielderSlot(slot);
            ClearAdditionalFielderSlot(slot);
            ClearBothBaseAssignments(slot);
            ClearSelectedTasks(1, 1);
            QueueAlternateBaseTask(base, 2, 3);
            return;
        }
    }
    cPlayer* fielder = GetDefender(slot);
    if (!fielder->IsPrimaryFielder() && !fielder->IsSecondaryFielder()) {
        FielderTask* task = &record->mList.mTasks[0];
        COORD3 spot = gNoCoords;
        if (FindSpotOffBaseLines(slot, &spot) == 1) {
            task->mUnk4 = 46;
            task->mUnk38 = spot;
        } else {
            task->mUnk4 = 3;
        }
    }
}

// Works out how fast a fielder goes to the base they cover, where they stand there and which way
// they face. When they are to await the ball it goes by the throw, and else by where the ball will
// be fielded. A catcher within 15 feet of the base stays where they are on a foul ball. A pitcher
// more than 20 feet from first on a batted ball aims 18 feet before the bag along the line from
// home, and 3 feet inside it.
void cLivePlayAI::PlanBaseCover(int slot, FielderTask* task)
{
    cPlayer* fielder = GetDefender(slot);
    cBallActor* ball = mBall;
    int base = task->mTargetBase;
    float distance = LengthSquared(Subtract(fielder->GetPosition(), GetBasePosition(base)));
    cPlayer* thrower = 0;
    const float far = 180.0f * 180.0f;
    if (ShouldAwaitBall(slot, base, ball, &thrower) == 1) {
        if (distance > far || IsBallHeldOrCatchImminent() == 1)
            task->mUnkC = kPaceAllOut;
        else
            task->mUnkC = kPaceRun;
        cPlayer* runner = 0;
        HasRunnerForBaseTest(2, base, &runner);
        int dodge = ball->mReceiver == fielder;
        int play = ChooseCatchPlay(fielder, base, runner, 1, 0.0f, 0.0f);
        CoverageJobSpot spot =
            GetThrowSpot(ball, thrower, fielder, base, play, task->mUnk38, 0, dodge);
        task->mUnk38 = spot.mPoint;
        task->mUnk24 = play;
        fielder->mInt70 = play;
        task->mUnk50 = spot.mFrom;
    } else {
        if (distance > far) {
            if (HasRunnerForBaseTest(2, base, 0) == 1)
                task->mUnkC = kPaceAllOut;
            else
                task->mUnkC = kPaceRun;
        } else {
            if (HasRunnerForBaseTest(2, base, 0) == 1)
                task->mUnkC = kPaceRun;
            else
                task->mUnkC = kPaceJog;
        }
        if (slot == INFIELD_CATCHER && mSituation.mUnk18 == 1 && distance < far) {
            task->mUnk38 = fielder->GetPosition();
        } else {
            task->mUnk38 = GetBaseCoverSpot(base, ball, fielder, &task->mUnk38);
            if (slot == INFIELD_PITCHER && base == BASE_FIRST && mSituation.mUnk0 == 1) {
                float left =
                    FlatDistanceSquared(fielder->GetPosition(), kBasePositions[BASE_FIRST]);
                const float near = 240.0f * 240.0f;
                if (left > near) {
                    task->mUnk38.x += 36.0f;
                    task->mUnk38.z -= 216.0f;
                }
            }
        }
        task->mUnk24 = 0;
        COORD3 ballPoint = gNoCoords;
        EstimateBallControlTime(&ballPoint);
        task->mUnk50 = Subtract(ballPoint, task->mUnk38);
    }
}

// Plans where a fielder backs up the one who covers a base (task 17): behind the point the ball
// goes to, 30 feet farther along its way, 90 at first base and 12 in a rundown, but eight feet
// clear of the base lines. The ball's way is the throw to the one who covers the base, or else from
// whoever has or will have the ball to the base. Once the one who covers it has the ball, wherever
// they are, it comes from the other base of a rundown, from the mound when they are within six feet
// of the base, or else from where they are. When the straight way to the spot leads within eight
// feet of the point, and the fielder has over six feet to go to there, they head around it first,
// 12 feet to the side.
//
// A fielder who has a spot keeps it once the one who covers the base has the ball, and within 30
// feet of it they run. Otherwise they go all out in a rundown, jog when mUnk48 is 1, and keep the
// pace they have when neither is so. They always face the ball.
void cLivePlayAI::PlanBaseBackup(int slot, FielderTask* task)
{
    cPlayer* fielder = GetDefender(slot);
    cBallActor* ball = mBall;
    int base = task->mTargetBase;
    COORD3 basePoint = GetBasePosition(base);
    COORD3 position = fielder->mPosition;
    cDefStrategyMgr* strategy = mScene->mUnk700->mDefStrategy;
    int coverSlot;
    if (mSituation.mBaseAssignments90.GetSlot(base) != -1)
        coverSlot = mSituation.mBaseAssignments90.GetSlot(base);
    else if (mFielderAI->AreFieldersInPlace() == 1)
        coverSlot = strategy->GetCoverageFielder(base);
    else
        coverSlot = -1;
    cPlayer* cover = coverSlot != -1 ? GetDefender(coverSlot) : 0;
    cPlayer* holder = 0;
    COORD3 ballPoint = gNoCoords;
    FindBallHolder(&holder, &ballPoint, -1);
    int close = 0;
    COORD3 spot = gNoCoords;
    COORD3 target = gNoCoords;
    if (cover && cover == ball->mAttachedPlayer && task->mUnk38 != gNoCoords) {
        spot = task->mUnk38;
        target = basePoint;
        const float near = FEET_SQUARED(30.0f);
        float distance = FlatDistanceSquared(spot, position);
        if (distance < near)
            close = 1;
    } else {
        COORD3 from = gNoCoords;
        if (holder != cover) {
            from = ballPoint;
            target = basePoint;
        } else if (ball->mAttachedPlayer != cover) {
            if (mSituation.mUnk0 == 2) {
                from = ballPoint;
                target = basePoint;
            } else if (mSituation.mUnk0 == 3) {
                from = ball->mThrowStart;
                target = ballPoint;
            } else {
                from = ball->mPosition;
                target = ballPoint;
            }
        } else {
            int other = -1;
            if (mSituation.mInRundown == 1
                && (other = mSituation.mRundown.GetOtherBase(base)) != -1)
                from = GetBasePosition(other);
            else if (FlatDistanceSquared(ballPoint, basePoint) < FEET_SQUARED(6.0f))
                from = kMoundPosition;
            else
                from = ballPoint;
            target = basePoint;
        }
        int rundown = mSituation.mInRundown;
        int first = mSituation.mRundown.mEntries[0].mUnk8;
        int second = mSituation.mRundown.mEntries[1].mUnk8;
        if (rundown == 1 && (first == -1 || second == -1)) {
            rundown = 0;
            first = -1;
            second = -1;
        }
        COORD3 way = GetGroundPoint(Subtract(from, target));
        float distance = fielder->GetFieldingTuning()->GetBackupDistance();
        if (rundown == 1) {
            const float share = 0.4f;
            distance *= share;
        } else if (base == BASE_FIRST) {
            distance *= 3.0f;
        }
        spot = GetGroundPoint(Subtract(target, Scale(Normalize(way), distance)));
        if (rundown == 1)
            task->mUnk38 = KeepOffBaseLine(first, second, &spot, &position, 96.0f);
        else
            task->mUnk38 = KeepOffBaseLines(spot, &fielder->mPosition, 96.0f);
        const float clear = FEET_SQUARED(8.0f);
        COORD3 nearest =
            NearestPointOnSegment(position, task->mUnk38, target, 0.0f, 0.0f, 0);
        COORD3 off = Subtract(nearest, target);
        if (GroundLengthSquared(off) < clear) {
            const float far = 72.0f;
            const float around = 144.0f;
            float left = Sqrt(FlatDistanceSquared(position, nearest));
            if (left > far) {
                float whole = Sqrt(FlatDistanceSquared(task->mUnk38, position));
                COORD3 corner = Add(target, Scale(Normalize(off), around));
                COORD3 direction = GetGroundPoint(Subtract(corner, position));
                task->mUnk38 = Add(position, Scale(Normalize(direction), whole));
            }
        }
    }
    task->mUnk94 = 1;
    task->mUnk50 = GetGroundPoint(Subtract(ballPoint, position));
    if (close == 1) {
        task->mUnkC = kPaceRun;
        task->mUnk4 = 3;
        task->mUnk8 = 2;
    } else {
        task->mUnk4 = 34;
        if (mSituation.mInRundown == 1) {
            task->mUnkC = kPaceAllOut;
            task->mUnk8 = 4;
        } else if (mSituation.mUnk48 == 1) {
            task->mUnkC = kPaceJog;
            task->mUnk8 = 1;
            task->mUnk88 = 0.0f;
        }
    }
}

// Records the fielder at their task's base. A fielder within 11 feet of it takes over from the one
// who covers it.
void cLivePlayAI::CoverTargetBase(int slot, FielderTask* task)
{
    int base = task->mTargetBase;
    if (mSituation.mBaseAssignments90.GetSlot(base) == slot)
        return;
    if (mSituation.mBaseAssignments90.GetSlot(base) == -1) {
        mSituation.mBaseAssignments90.SetSlot(base, slot);
        return;
    }
    float distance =
        FlatDistanceSquared(Flatten(GetDefender(slot)->GetPosition()), GetBasePosition(base));
    if (distance <= 132.0f * 132.0f) {
        int coverSlot = mSituation.mBaseAssignments90.GetSlot(base);
        SelectTaskFielder(slot);
        ClearBothBaseAssignments(coverSlot);
        ClearFielderBaseAssignment(slot);
        QueueBaseCoverTask(base, 1);
        SelectTaskFielder(coverSlot);
        ClearSelectedTasks(1, 1);
        QueueStepOffBaseTask(base, slot);
    }
}

// Finds where a fielder can stand out of the runners' way: 83 feet from the mound for one who is
// over 95 feet from it, and else 14 feet off the base lines. Returns whether that is over 2 feet
// from where they are.
bool cLivePlayAI::FindSpotOffBaseLines(int slot, COORD3* spot)
{
    COORD3 here = Flatten(GetDefender(slot)->GetPosition());
    *spot = here;
    if (!KeepNearMound(spot))
        *spot = KeepOffBaseLines(*spot, spot, 168.0f);
    const float near = 24.0f * 24.0f;
    return FlatDistanceSquared(here, *spot) > near;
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
    cPlayer* receiver = ball->mReceiver;
    if (ball->mAttachedPlayer == 0 && receiver) {
        int base = mSituation.mBaseAssignments90.FindLastAssignedBase(receiver->mInt460);
        SelectTaskFielder(slot);
        if (IsUserFielding() == 1 && (base != 3 || GetAdditionalFielderSlot() == -1)) {
            ClearSelectedTasks(0, 0);
            QueueTask48(base, ball->mThrower);
            QueueTask41();
            return true;
        }
    }
    return false;
}

// Looks after the fielder on the ball for a frame. The user may switch to another fielder while the
// ball is loose, though in state 3 only once it goes slower than 42 miles an hour. A hit ball that
// the computer's selected fielder is not after is chased.
void cLivePlayAI::UpdateFielderOnBall()
{
    if (mScene->mMode == 9)
        return;
    UpdateAssistTime();
    if (IsUserFielding() && mPlay != 1) {
        UpdateWhenBallHolderNotPrimary();
        if (mSituation.mUnk54 <= 0.0f) {
            cBallActor* ball = mBall;
            float speed = Length(ball->GetVelocityAfter(0.0f));
            int state = mSituation.mUnk0;
            bool slow = state == 3 && speed < 42.0f * 17.6f;
            if (ball->mAttachedPlayer == 0) {
                if (state != 3 || slow) {
                    if (slow)
                        mSituation.mUnk0 = 2;
                    bool switched = UpdateFielderSwitch();
                    if (slow && !switched)
                        mSituation.mUnk0 = state;
                    UpdateUserFielder();
                }
            } else {
                mTimes.mElapsed = 2.0f;
            }
        } else {
            mSituation.mUnk54 -= 1.0f / 60.0f;
        }
    }
    if ((!IsUserFielding() || IsSceneOptionMode2() == 1) && mBall->mAttachedPlayer == 0
        && mBall->mAction == BALL_HIT && mSituation.mSelectedFielderSlot != -1) {
        FielderTaskList& tasks = GetTasks(mSituation.mSelectedFielderSlot)->mList;
        bool catching = false;
        FielderTask* task = 0;
        int i;
        for (i = 0; i < tasks.mCount; i++) {
            task = &tasks.mTasks[i];
            if (task->IsSkippedInBallTaskSearch() != 1)
                break;
        }
        if (i < tasks.mCount && task && task->UsesCatchAnimation() == 1)
            catching = true;
        if (!catching)
            ChaseLooseBall(mSituation.mSelectedFielderSlot);
    }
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

// The same two settings as FindSteeredFielder's below, for FindFielderNearSwitch.
float gNearSwitchRatio = 1.2f;
int gMaxNearSwitches = 3;

// The fielder to switch to when the user names nobody, or -1 when the stick is not pushed. It is
// one of the three who are closest to where they can first get to the ball, leaving out those who
// have over 1.2 times as far to go as the closest: the one for whom the stick points best to the
// ball or the way they face. match gets how well that is, 1 for straight at it and -1 for the other
// way.
int cLivePlayAI::FindFielderNearSwitch(float* match)
{
    int choice = -1;
    COORD3 direction;
    if (mFielderAI->ReadFieldingDirection(&direction) == 1) {
        LivePlayRank ranks[9];
        int i;
        for (i = 0; i < 9; i++) {
            cPlayer* fielder = GetDefender(i);
            ranks[i].mSlot = i;
            COORD3 position = fielder->GetPosition();
            COORD3 point = mPredictions.mPositions[i].mUnk38;
            ranks[i].mScore = GroundLengthSquared(Subtract(position, point));
        }
        qsort(ranks, 9, sizeof(LivePlayRank), CompareLivePlayScores);
        int kept = 1;
        float limit = gNearSwitchRatio * gNearSwitchRatio;
        float nearest = ranks[0].mScore;
        for (i = 1; i < 9 && kept < gMaxNearSwitches; i++) {
            float distance = ranks[i].mScore;
            float ratio = distance / nearest;
            if (ratio > limit)
                break;
            kept++;
        }
        int index = 0;
        if (kept > 1) {
            float best = -10000.0f;
            for (i = 0; i < kept; i++) {
                cPlayer* fielder = GetDefender(ranks[i].mSlot);
                COORD3 way = fielder->GetHeadingVector();
                way = Normalize(way);
                float facing = DotProduct(direction, way);
                COORD3 from = fielder->GetPosition();
                COORD3 to = mBall->GetPosition();
                way = Subtract(to, from);
                way = Normalize(way);
                float toBall = DotProduct(direction, way);
                float score = MAX(toBall, facing);
                if (score > best) {
                    best = score;
                    index = i;
                    *match = best;
                }
            }
        } else {
            int slot = ranks[0].mSlot;
            cPlayer* fielder = GetDefender(slot);
            COORD3 way = fielder->GetHeadingVector();
            way = Normalize(way);
            float facing = DotProduct(direction, way);
            COORD3 from = fielder->GetPosition();
            COORD3 to = mBall->GetPosition();
            way = Subtract(to, from);
            way = Normalize(way);
            float toBall = DotProduct(direction, way);
            *match = MAX(toBall, facing);
        }
        choice = ranks[index].mSlot;
    }
    return choice;
}

// The fielder in view that a push of the stick to the left or the right selects, or -1. It is the
// one, other than the pitcher, the hurt fielder and the one in slot, for whom the stick points
// best to the ball or the way they face; both have to be infielders, or neither. It is nobody when
// the stick steers the current one to the ball, when the ball will pass within 12 feet of them,
// and, with the fielding mode 1, from an infielder. A ball that will pass that close also counts as
// a push of the stick, so UpdateUserFielder stops looking at the stick.
int cLivePlayAI::FindFielderInDirection(int slot)
{
    cPlayer* fielder = mScene->GetLineupPlayer(4, slot);
    bool infielder = fielder->IsInfieldSlot();
    if (mFielderAI->IsSceneOptionMode1() && infielder)
        return -1;
    cBallActor* ball = mBall;
    float speed = Length(ball->GetVelocityAfter(0.0f)) * 0.05681818f;
    float start = 0.0f;
    float end = ball->GetRemainingTime();
    COORD3 meeting = gZeroCoord3;
    if (speed > 0.0f && end > start) {
        COORD3 position = Flatten(fielder->GetPosition());
        ball->FindNearestTime(position, start, end, &meeting, 0);
        float distance = Length(Subtract(position, meeting));
        if (distance < 144.0f) {
            mTimes.mStickSwitches++;
            return -1;
        }
    }
    int choice = -1;
    if (!IsSteeringToBall(slot)) {
        cCameraView view(mScene);
        const char* camera = mScene->GetLayerCamera(cSceneBase::kMainLayer)->GetFieldingCamera();
        if (camera)
            view.SetTunables(cCameraBasic::Find(camera), true, 0);
        view.Place(1);
        PlayerInView players[MAX_ROSTER_PLAYERS];
        int count = 0;
        FindPlayersInView(players, &count, &view);
        COORD3 direction;
        mFielderAI->ReadFieldingDirection(&direction);
        COORD3 point = gZeroCoord3;
        if (!mScene->mUnk700->mFielderAI->GetTimedFieldingPoint(&point, 0))
            point = mBall->GetPosition();
        float best = -10000.0f;
        int octant = GetLeftStickOctant(fielder->mScene->GetControllerSlot(4), 0);
        bool sideways = octant == 2 || octant == 6;
        for (int i = 0; i < count; i++) {
            if (mSituation.mHurtFielder != 0 && mSituation.mUnk64 == 1
                && mSituation.mHurtFielder == players[i].mPlayer)
                continue;
            int other = players[i].mPlayer->mInt460;
            if (other == slot || other == INFIELD_PITCHER)
                continue;
            cPlayer* player = GetDefender(other);
            COORD3 way = player->GetHeadingVector();
            way = Normalize(way);
            float facing = DotProduct(direction, way);
            COORD3 from = player->GetPosition();
            COORD3 to = point;
            way = Subtract(to, from);
            way = Normalize(way);
            float toBall = DotProduct(direction, way);
            float score = MAX(toBall, facing);
            if (score > best && sideways && infielder == player->IsInfieldSlot()) {
                choice = other;
                best = score;
            }
        }
    }
    return choice;
}

// Whether the user's stick does not steer a fielder away from the ball: it is not pushed, or it
// points no more than about 96 degrees off the point they are to field the ball at. Without such a
// point it is where the ball will be in half a second, and the limit is about 104 degrees.
bool cLivePlayAI::IsSteeringToBall(int slot)
{
    COORD3 direction = gZeroCoord3;
    if (!mFielderAI->ReadFieldingDirection(&direction))
        return true;
    COORD3 point = gZeroCoord3;
    bool timed = mScene->mUnk700->mFielderAI->GetTimedFieldingPoint(&point, 0);
    float limit = -0.1f;
    if (!timed) {
        point = mBall->GetPositionAfter(0.5f);
        limit = -0.25f;
    }
    cPlayer* fielder = GetDefender(slot);
    COORD3 way = fielder->GetHeadingVector();
    way = Normalize(way);
    float facing = DotProduct(direction, way);
    COORD3 from = fielder->GetPosition();
    COORD3 to = point;
    way = Subtract(to, from);
    way = Normalize(way);
    float toBall = DotProduct(direction, way);
    float best = -10000.0f;
    best = MAX(toBall, facing);
    return toBall >= limit;
}

// Whether the stick steers one of the user's fielders, the game's or their own, within 60 degrees
// of the ball or of the way they face. It looks only at those nearest to where they can first meet
// the ball: up to three, none more than 1.2 times as far from there as the nearest.
bool cLivePlayAI::IsSteeringAnyToBall()
{
    LivePlayRank ranks[9];
    int count = 0;
    cFielderAIPrivate* fielderAI = mFielderAI;
    int i;
    int secondary = fielderAI->mSecondaryFielderCount;
    for (i = 0; i < secondary; i++) {
        int slot = fielderAI->GetSecondaryFielderSlot(i);
        cPlayer* fielder = GetDefender(slot);
        ranks[count].mSlot = slot;
        COORD3 position = fielder->GetPosition();
        COORD3 point = mPredictions.mPositions[slot].mUnk38;
        ranks[count].mScore = GroundLengthSquared(Subtract(position, point));
        count++;
    }
    int primary = fielderAI->mPrimaryFielderCount;
    for (i = 0; i < primary; i++) {
        int slot = fielderAI->GetPrimaryFielderSlot(i);
        cPlayer* fielder = GetDefender(slot);
        ranks[count].mSlot = slot;
        COORD3 position = fielder->GetPosition();
        COORD3 point = mPredictions.mPositions[slot].mUnk38;
        ranks[count].mScore = GroundLengthSquared(Subtract(position, point));
        count++;
    }
    return FindSteeredFielder(ranks, count, 0.5f, 1) != -1;
}

// How many times farther than the nearest a fielder may be, and how many are looked at.
float gNearFielderRatio = 1.2f;
int gMaxNearFielders = 3;

// The fielder for whom the stick points best to the ball or to the way they face, or -1 when that
// is less than least, a cosine. Only the nearest count: the ranks hold distances squared, and up to
// three are kept, none more than 1.2 times as far as the nearest. With the stick not pushed the
// answer is -1, unless always is set.
int cLivePlayAI::FindSteeredFielder(LivePlayRank* ranks, int count, float least, int always)
{
    COORD3 direction = gZeroCoord3;
    if (mFielderAI->ReadFieldingDirection(&direction) == 1 || always) {
        int i;
        qsort(ranks, count, sizeof(LivePlayRank), CompareLivePlayScores);
        float limit = gNearFielderRatio * gNearFielderRatio;
        float nearest = ranks[0].mScore;
        int kept = 1;
        for (i = 1; i < count && i < gMaxNearFielders; i++) {
            float distance = ranks[i].mScore;
            float ratio = distance / nearest;
            if (ratio > limit)
                break;
            kept++;
        }
        int choice = -1;
        float best = -10000.0f;
        if (kept > 1) {
            for (i = 0; i < kept; i++) {
                int slot = ranks[i].mSlot;
                cPlayer* fielder = GetDefender(slot);
                COORD3 way = fielder->GetHeadingVector();
                way = Normalize(way);
                float facing = DotProduct(direction, way);
                COORD3 from = fielder->GetPosition();
                COORD3 to = mBall->GetPosition();
                way = Subtract(to, from);
                way = Normalize(way);
                float toBall = DotProduct(direction, way);
                float score = MAX(toBall, facing);
                if (score > best) {
                    best = score;
                    choice = slot;
                }
            }
        } else {
            int slot = ranks[0].mSlot;
            cPlayer* fielder = GetDefender(slot);
            COORD3 way = fielder->GetHeadingVector();
            way = Normalize(way);
            float facing = DotProduct(direction, way);
            COORD3 from = fielder->GetPosition();
            COORD3 to = mBall->GetPosition();
            way = Subtract(to, from);
            way = Normalize(way);
            float toBall = DotProduct(direction, way);
            best = MAX(toBall, facing);
            choice = slot;
        }
        if (best >= least)
            return choice;
    }
    return -1;
}

// Puts another fielder on a loose ball, picked by the game when slot is -1, and gives the one who
// was on it something else to do. With assisted the game moves the fielder at first, else the user
// does. Returns false when the fielders may not switch.
bool cLivePlayAI::SwitchFielder(int slot, int assisted)
{
    mSituation.mUnk3C = 1;
    if (!IsUserFielding() || (mSituation.mUnk18 == 1 && mSituation.mUnk78 == -1.0f))
        return false;
    if (mBall->mAttachedPlayer == 0) {
        int next = slot;
        if (next == -1) {
            float match;
            next = FindFielderNearSwitch(&match);
            if (next == -1) {
                next = mSituation.mSelectedFielderSlot;
                if (next == -1) {
                    next = mSituation.mUnkC;
                    if (next == -1)
                        next = INFIELD_SECONDBASE;
                }
            }
        }
        int previous = mSituation.mSelectedFielderSlot;
        mFielderAI->ClearSecondaryFielderSlots();
        mFielderAI->ClearPrimaryFielderSlots();
        mSituation.mSelectedFielderSlot = next;
        SelectFielderCatchPoint(next);
        if (assisted == 0) {
            mFielderAI->AddPrimaryFielderSlot(next);
            SelectTaskFielder(next);
            ClearSelectedTasks(0, 0);
            QueueTask42(0);
        } else {
            mFielderAI->AddSecondaryFielderSlot(next);
            SelectTaskFielder(next);
            ClearSelectedTasks(0, 0);
            FieldBall();
        }
        if (previous != -1 && previous != mSituation.mSelectedFielderSlot) {
            SelectTaskFielder(previous);
            if (IsOutfieldSlot(previous) == 1) {
                ClearBothBaseAssignments(previous);
                ClearTrackedFielderSlot(previous);
                ClearSelectedTasks(1, 1);
                QueueTask29(3, 4);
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
    SetNextUserFielder(FindNextUserFielder(0));
    mTimes.mButtonWait -= gFrameStep * (1.0f / 60.0f);
    if (mTimes.mButtonWait > 0.0f)
        return false;
    if (IsUserFielding() == 1 && !IsSceneOptionMode2()
        && mFielderAI->IsLivePlayControl196Active()) {
        mTimes.mUseOptions = 0;
        if (current != -1) {
            if (gNextUserFielder != -1) {
                mTimes.mNearestWait = 2.0f;
                mTimes.mButtonWait = 0.5f;
                SetAssistTime(0.1f);
                SwitchFielder(gNextUserFielder, mFielderAI->IsSceneOptionMode1() == 1);
                mTimes.mUseOptions = 0;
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
    if (mFielderAI->ReadBaseRun(slot, &base, &runner) == 1) {
        applied = true;
        SelectTaskFielder(slot);
        ClearSelectedTasks(0, 0);
        QueueTask46(base, runner);
    } else if (mFielderAI->FindRunnerToChase(slot, &runner) == 1) {
        applied = true;
        SelectTaskFielder(slot);
        ClearSelectedTasks(0, 0);
        QueueTask47(runner);
    }
    return applied;
}

// Sends the user's fielder after a ball they can reach at a time and a place. With the fielding
// mode 1 the game runs them there for the assist time, or until 0.02 seconds after the catch when
// that is sooner. With another mode, no assist time or in the cannon game the user runs them from
// the start. Returns false, and sends nobody, when the user does not play the field, with the
// fielding mode 2, when the fielder is the pitcher and the ball is hit hard at them, and when the
// play is not in state 1.
bool cLivePlayAI::StartUserCatch(int slot, float time, COORD3* point)
{
    if (!IsUserFielding())
        return false;
    if (IsSceneOptionMode2() == 1)
        return false;
    mSituation.mSelectedFielderSlot = slot;
    mSituation.mUnk78 = time;
    mSituation.mUnk7C = *point;
    cBallActor* ball = mBall;
    cPlayer* fielder = GetDefender(slot);
    if (slot == INFIELD_PITCHER && ball->mAction == 1 && time > 0.0f) {
        float left = time - mScene->GetFrameTime();
        COORD3 velocity = ball->GetVelocityAfter(left);
        if (IsHardHitBall(fielder, velocity) == 1)
            return false;
    }
    if (mSituation.mUnk0 != 1)
        return false;
    bool assisted = mFielderAI->IsSceneOptionMode1() == 1;
    float assist = 0.0f;
    if (assisted)
        assist = GetCatchAssistTime(fielder);
    if (assist <= 0.0f || mScene->mMode == 9 || !assisted) {
        SetAssistTime(-1.0f);
        mFielderAI->ClearSecondaryFielderSlots();
        mFielderAI->ClearPrimaryFielderSlots();
        mFielderAI->AddPrimaryFielderSlot(slot);
        SelectTaskFielder(slot);
        ClearSelectedTasks(0, 1);
        QueueTask42(0);
        return true;
    }
    const float margin = 0.02f;
    float left = time - mScene->GetFrameTime();
    if (left + margin < assist)
        assist = left + margin;
    SetAssistTime(assist);
    SelectTaskFielder(slot);
    QueueTask49(point, 3, 4);
    QueueWatchTask(-1.0f, 1, 2);
    return true;
}

// How long the game runs the user's fielder to the ball for them. It depends on the difficulty, but
// an infielder gets 0.3 seconds for an easy ball. When the ball passes within 12 feet of them, or
// is nearest within 0.95 seconds, easy is one slower than 105 miles an hour; otherwise it is one
// they would field within 18 feet of where they stand.
float cLivePlayAI::GetCatchAssistTime(cPlayer* fielder)
{
    bool quick = false;
    float time = fielder->GetFieldingTuning()->GetAssistTimeScale();
    time *= fielder->GetUserAssistTime();
    if (fielder->IsInfieldSlot()) {
        cBallActor* ball = mScene->mBall;
        float speed = Length(ball->GetVelocityAfter(0.0f)) * (1.0f / 17.6f);
        float start = 0.0f;
        float end = ball->GetRemainingTime();
        COORD3 meeting = gZeroCoord3;
        if (speed > 0.0f && end > start) {
            const float slow = 105.0f;
            COORD3 position = Flatten(fielder->GetPosition());
            float nearest = ball->FindNearestTime(position, start, end, &meeting, 0);
            float distance = Length(Subtract(position, meeting));
            if (nearest < 0.95f || distance < 12.0f * 12.0f) {
                if (speed < slow)
                    quick = true;
            } else {
                COORD3 point = gZeroCoord3;
                if (mScene->mUnk700->mFielderAI->GetTimedFieldingPoint(&point, 0)) {
                    float reach = Length(Subtract(position, point));
                    if (reach < 18.0f * 12.0f)
                        quick = true;
                }
            }
        }
    }
    if (quick) {
        const float quickTime = 0.3f;
        time = quickTime;
    }
    return time;
}

// Whether the camera would show a fielder once a play is on. It places a view the way the scene's
// fielding camera would stand, and looks for the fielder among the players in it.
bool cLivePlayAI::IsFielderInView(int slot)
{
    cCameraView view(mScene);
    const char* camera = mScene->GetLayerCamera(cSceneBase::kMainLayer)->GetFieldingCamera();
    if (camera)
        view.SetTunables(cCameraBasic::Find(camera), true, 0);
    view.Place(1);
    PlayerInView players[MAX_ROSTER_PLAYERS];
    int count = 0;
    FindPlayersInView(players, &count, &view);
    for (int i = 0; i < count; i++) {
        if (players[i].mPlayer->mInt460 == slot)
            return true;
    }
    return false;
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
        point = ball->GetPositionAfter(ahead);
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
        if (check && !IsFielderInView(slot))
            continue;
        ranks[count].mSlot = slot;
        COORD3 position = fielder->GetPosition();
        ranks[count].mScore = GroundLengthSquared(Subtract(position, point));
        count++;
    }
    qsort(ranks, count, sizeof(LivePlayRank), CompareLivePlayScores);
    return ranks[0].mSlot;
}

// The fielder the user's button switches to, or -1 when they have none now. While a batted ball's
// own options may be used it is the other of the first two. Else it is the fielder nearest the
// ball, with check set only one in view, or any at all when none is.
// The infielders are left out when the ball has passed the current one, not the pitcher or the
// catcher, at over 3 miles an hour. They are also left out when the point to field the ball at is
// 120 feet or more from home and no nearer than the shortstop, or, without such a point, when the
// ball is over ten feet up. They count after all while the ball has yet to land, and for a thrown
// ball.
int cLivePlayAI::FindNextUserFielder(int check)
{
    int current = -1;
    if (mFielderAI->mPrimaryFielderCount > 0)
        current = mFielderAI->GetPrimaryFielderSlot(0);
    else if (mFielderAI->mSecondaryFielderCount > 0)
        current = mFielderAI->GetSecondaryFielderSlot(0);
    if (current == -1)
        return -1;
    cBallActor* ball = mScene->mBall;
    if (!ball)
        return -1;
    bool hit = ball->mAction == BALL_HIT || ball->mLastAction == BALL_HIT;
    if (!hit)
        mTimes.mUseOptions = 0;
    if (mTimes.mUseOptions == 1 && mSituation.mOptions.mCount > 1) {
        AssignmentOption* first = &mSituation.mOptions.mOptions[0];
        AssignmentOption* second = &mSituation.mOptions.mOptions[1];
        if (first && second) {
            int other = second->mSlot;
            if (other == current)
                other = first->mSlot;
            return other;
        }
    }
    bool infielders = true;
    cPlayer* fielder = mScene->GetLineupPlayer(4, current);
    const float distance = 0.0f;
    const float speed = 3.0f;
    bool passed = HasBallPassed(fielder, distance, speed);
    COORD3 point = gZeroCoord3;
    bool timed = mScene->mUnk700->mFielderAI->GetTimedFieldingPoint(&point, 0);
    if (!timed)
        point = ball->GetPositionAfter(0.5f);
    if (fielder->IsInfieldSlot() && !(current == INFIELD_PITCHER || current == INFIELD_CATCHER)
        && passed)
        infielders = false;
    if (infielders) {
        cPlayer* shortstop = mScene->GetPlayer(INFIELD_SHORTSTOP);
        float shortstopDistance = GroundLengthSquared(shortstop->mPosition);
        float pointDistance = GroundLengthSquared(point);
        const float far = FEET_SQUARED(120.0f);
        if (pointDistance >= far && pointDistance >= shortstopDistance) {
            infielders = false;
        } else if (!timed) {
            COORD3 position = ball->GetPosition();
            if (position.y > 120.0f)
                infielders = false;
        }
    }
    if (!infielders) {
        float ground = ball->FindNextEventTime(FLIGHT_GROUND, ball->mFlightTime);
        if (ground > 0.0f && ball->mFlightTime < ground)
            infielders = true;
        if (ball->mAction == BALL_THROWN || ball->mLastAction == BALL_THROWN)
            infielders = true;
    }
    int choice = FindNearestFielder(current, infielders, check);
    if (choice == -1)
        choice = FindNearestFielder(current, 1, 0);
    return choice;
}

// Lists the fielders a camera shows, with a score that is higher the farther each is from the
// middle of the view. A fielder counts as in view when a point up to 8 feet nearer the middle than
// their head is within 0.6 of the view's angle, taken as 3 to 88 degrees.
void cLivePlayAI::FindPlayersInView(PlayerInView* found, int* count, cCameraView* view)
{
    COORD3 eye = view->mPosition;
    COORD3 forward, up, side;
    view->CopyViewAxes(&forward, &up, &side);
    float angle = view->GetProjectionScale();
    angle *= 0.6f;
    angle = CLAMP(angle, 3.0f, 88.0f);
    float edge = cosf(angle * 0.017453294f);
    int team = mScene->mBackend->mGame.mState->mState.GetFieldingSide();
    int players = mScene->GetRosterCount(team);
    const float reach = 96.0f;
    for (int i = 0; i < players; i++) {
        cPlayer* player = mScene->GetRosterPlayer(team, i);
        if (player->mModelNoPose || player->mInt460 == -1 || player->mInt460 == kSlotBatter)
            continue;
        float score = 0.0f;
        COORD3 head = player->mPosition;
        head.y += player->mFloat350;
        COORD3 toPlayer = Subtract(head, eye);
        float ahead = DotProduct(toPlayer, forward);
        if (ahead >= 0.0f) {
            COORD3 point = Scale(forward, ahead);
            COORD3 inward = Subtract(Add(eye, point), head);
            float distance = Length(inward);
            DivideBy(inward, distance);
            distance = MIN(distance, reach);
            point = Add(head, Scale(inward, distance));
            toPlayer = Subtract(point, eye);
            float length = Length(toPlayer);
            float along = DotProduct(forward, toPlayer);
            float cosine = along / length;
            if (cosine > edge)
                score = 1.1f - cosine;
        }
        if (score > 0.0f) {
            found[*count].mScore = score;
            found[*count].mPlayer = player;
            (*count)++;
        }
    }
}

// Switches the user to another fielder when the current one is not good for the ball. It does
// nothing with the fielding mode 2, and with mode 1 the game runs the new one at first.
// At the start of the play the choice comes from the play's options. From 0.2 seconds on, for two
// seconds, the first push of the stick picks the fielder it points to, but not from the catcher; a
// ball that will pass within 12 feet of the current one ends that time early, unless they are an
// infielder in mode 1.
// After 0.8 seconds an outfielder gives way to the fielder nearest the ball. An infielder does
// when a batted ball in fair ground has passed them by 20 feet at over 20 miles an hour and the
// user does not steer them to it; if that leaves an outfielder, the user gets them.
// In the first two seconds a fielder the camera does not show, an outfielder before 0.8 seconds
// and after that anybody until the first switch to an outfielder, gives way to the nearest one in
// view, unless the ball is over 6.5 feet up. While one is in view a push of the stick ends the
// game's help. After two seconds the fielder nearest the ball takes over.
void cLivePlayAI::UpdateUserFielder()
{
    if (!IsUserFielding() || IsSceneOptionMode2())
        return;
    int assisted = mFielderAI->IsSceneOptionMode1() == 1;
    int slot = mSituation.mSelectedFielderSlot;
    if (slot == -1) {
        if (mFielderAI->mPrimaryFielderCount > 0)
            slot = mFielderAI->GetPrimaryFielderSlot(0);
        else if (mFielderAI->mSecondaryFielderCount > 0)
            slot = mFielderAI->GetSecondaryFielderSlot(0);
    }
    int choice = ChooseNextUserFielder(slot);
    if (choice != -1) {
        SwitchFielder(choice, assisted);
        mTimes.mUseOptions = 0;
        return;
    }
    // FAKEMATCH: nothing reads this; it puts the test for the catcher ahead of the two times.
    bool isCatcher = slot == INFIELD_CATCHER;
    mTimes.mStickTime += gFrameStep * (1.0f / 60.0f);
    mTimes.mElapsed += gFrameStep * (1.0f / 60.0f);
    if (mTimes.mStickTime > mTimes.mStickStart
        && mTimes.mStickTime < mTimes.mStickStart + mTimes.mStickLength
        && mTimes.mStickSwitches == 0 && slot != INFIELD_CATCHER) {
        choice = FindFielderInDirection(slot);
        if (choice != -1) {
            SwitchFielder(choice, assisted);
            mTimes.mStickSwitches++;
            return;
        }
        COORD3 direction = gZeroCoord3;
        if (mFielderAI->ReadFieldingDirection(&direction)) {
            mTimes.mStickSwitches++;
            return;
        }
    }
    if (mTimes.mElapsed > 0.8f) {
        if (IsOutfieldSlot(slot)) {
            SwitchToNearestFielder();
            return;
        }
        cBallActor* ball = mScene->mBall;
        COORD3 position = ball->GetPosition();
        if (position.x > 0.0f && position.z > 0.0f
            && (mSituation.mUnk0 == 1
                || (mSituation.mUnk0 == 2 && ball->mAction != BALL_THROWN
                    && ball->mLastAction != BALL_THROWN))) {
            COORD3 direction = gZeroCoord3;
            int pushed = mFielderAI->ReadFieldingDirection(&direction);
            bool steering = IsSteeringToBall(slot);
            if (!pushed || !steering) {
                cPlayer* fielder = mScene->GetLineupPlayer(4, slot);
                if (fielder->mScene->mUnk700->mFielderAI->GetPrivate()->GetControlInput() < 0.3f) {
                    const float distance = 240.0f;
                    const float speed = 20.0f;
                    if (HasBallPassed(mScene->GetLineupPlayer(4, slot), distance, speed)) {
                        choice = FindNearestFielder(
                            slot, slot == INFIELD_PITCHER || slot == INFIELD_CATCHER, 1);
                        if (choice != -1) {
                            cPlayer* next = mScene->GetLineupPlayer(4, choice);
                            if (!fielder->IsOutfieldSlot() && !next->IsInfieldSlot()) {
                                SwitchFielder(choice, assisted);
                                mTimes.mNearestWait = 0.5f;
                                mTimes.mButtonWait = 1.0f;
                                mTimes.mStickLength = mTimes.mStickTime + 2.0f;
                                mTimes.mStickSwitches = 0;
                                mTimes.mUseOptions = 0;
                            }
                            return;
                        }
                    }
                }
            }
        }
    }
    if (mTimes.mElapsed < 2.0f) {
        if ((mTimes.mElapsed > 0.8f && mTimes.mOutfieldSwitches == 0)
            || (mTimes.mElapsed <= 0.8f && IsOutfieldSlot(slot))) {
            if (IsFielderInView(slot)) {
                if (mAssistTime > 0.0f) {
                    float stick = ReadControllerValue(mScene->GetControllerSlot(4), 0xBD);
                    if (stick > 0.3f)
                        mAssistTime = gFrameStep * (1.0f / 60.0f);
                }
            } else {
                COORD3 position = mScene->mBall->GetPosition();
                if (position.y > 6.5 * 12.0)
                    return;
                choice = FindNearestFielder(
                    slot, slot == INFIELD_PITCHER || slot == INFIELD_CATCHER, 1);
                if (choice != -1) {
                    SwitchFielder(choice, assisted);
                    if (IsOutsideOutfield(slot) == 1 && !IsOutsideOutfield(choice))
                        mTimes.mOutfieldSwitches++;
                    mTimes.mButtonWait = 0.5f;
                    mTimes.mNearestWait = 2.0f;
                    mTimes.mUseOptions = 0;
                }
            }
        }
    } else {
        SwitchToNearestFielder();
    }
}

// Chooses the fielder the user controls next at the start of a play, or -1 to keep the current
// one. When the camera does not show the current one it is the second of the play's options, or the
// nearest fielder if there is no second; from the pitcher it is the third option and not the second
// when those are the first baseman and the catcher. When the camera shows the pitcher it is the
// second option if their first task is to fail to catch the ball.
int cLivePlayAI::ChooseNextUserFielder(int slot)
{
    int choice = -1;
    if (mTimes.mElapsed == 0.0f) {
        if (!IsFielderInView(slot)) {
            if (mSituation.mOptions.mCount > 1) {
                choice = mSituation.mOptions.mOptions[1].mSlot;
                if (mSituation.mOptions.mCount > 2 && slot == INFIELD_PITCHER
                    && choice == INFIELD_CATCHER
                    && mSituation.mOptions.mOptions[2].mSlot == INFIELD_FIRSTBASE)
                    choice = INFIELD_FIRSTBASE;
            } else {
                choice = FindNearestFielder(slot, 1, 1);
            }
        } else if (slot == INFIELD_PITCHER) {
            FielderTaskRecord* record = GetTasks(INFIELD_PITCHER);
            if (record) {
                FielderTask* task = &record->mList.mTasks[0];
                if (task && task->mFailsToCatch && mSituation.mOptions.mCount > 1)
                    choice = mSituation.mOptions.mOptions[1].mSlot;
            }
        }
    }
    return choice;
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

// Switches the user to the fielder nearest a batted ball, or nearest the point to field it at. It
// does so only while the user does not push the stick and the game runs no fielder for them, every
// 0.4 seconds or at once when the camera does not show the current one, and not for a ball over
// 6.5 feet up while it does. The nearest fielder has to be within 25 feet, or to be in view when
// the current one is not.
void cLivePlayAI::SwitchToNearestFielder()
{
    if (mBall->mAction != BALL_HIT)
        return;
    int current = -1;
    if (mFielderAI->mPrimaryFielderCount)
        current = mFielderAI->GetPrimaryFielderSlot(0);
    else if (mFielderAI->mSecondaryFielderCount)
        current = mFielderAI->GetSecondaryFielderSlot(0);
    COORD3 direction = gZeroCoord3;
    if (mFielderAI->ReadFieldingDirection(&direction) == 1)
        return;
    if (mFielderAI->mSecondaryFielderCount > 0)
        return;
    bool seen = IsFielderInView(current);
    mTimes.mNearestWait -= gFrameStep * (1.0f / 60.0f);
    if (mTimes.mNearestWait > 0.1f && seen == 1)
        return;
    mTimes.mNearestWait = 0.5f;
    cBallActor* ball = mScene->mBall;
    if (!ball)
        return;
    if (ball->mAction != BALL_HIT && ball->mAction != BALL_LOOSE)
        return;
    COORD3 position = ball->GetPosition();
    if (position.y > 6.5 * 12.0 && seen == 1)
        return;
    LivePlayRank ranks[9];
    COORD3 point = gZeroCoord3;
    int count = 0;
    if (!mScene->mUnk700->mFielderAI->GetTimedFieldingPoint(&point, 0))
        point = position;
    for (int slot = 0; slot < 9; slot++) {
        cPlayer* fielder = GetDefender(slot);
        if (mSituation.mHurtFielder != 0 && mSituation.mUnk64 == 1
            && mSituation.mHurtFielder->mInt460 == slot)
            continue;
        ranks[count].mSlot = slot;
        COORD3 spot = fielder->GetPosition();
        ranks[count].mScore = GroundLengthSquared(Subtract(spot, point));
        count++;
    }
    qsort(ranks, count, sizeof(LivePlayRank), CompareLivePlayScores);
    if (ranks[0].mSlot != current
        && (ranks[0].mScore < FEET_SQUARED(25.0f)
            || (IsFielderInView(ranks[0].mSlot) && !IsFielderInView(current)))) {
        int assisted = mFielderAI->IsSceneOptionMode1() == 1;
        SwitchFielder(ranks[0].mSlot, assisted);
        mTimes.mUseOptions = 0;
        mTimes.mButtonWait = 1.0f;
    }
}

// Has the user run the selected fielder, who is without the ball (task 42). The task is to end at
// the time of the catch when that is no more than 0.4 seconds off. Else it ends when the fielder is
// expected at the ball, if the play is in state 1 and that is still to come and before the catch,
// or after 0.4 seconds. Unless it is for later, the task has its first update at once.
void cLivePlayAI::QueueTask42(int later)
{
    cPlayer* fielder = GetDefender(mTaskFielderSlot);
    mSituation.mSelectedFielderSlot = mTaskFielderSlot;
    FielderTask* task = mTaskFielder->Add();
    task->mCode = 42;
    task->mUnk4 = 39;
    task->mUnkC = 3;
    task->mUnk8 = 3;
    task->mUnk38 = fielder->mPosition;
    task->mUnk84 = mScene->GetFrameTime();
    task->mUnk8C = 0.0f;
    task->mUnk9C = 1;
    task->mUseSelectedCatchPoint = 1;
    task->mUnk50 = fielder->GetHeadingVector();
    task->mUnk94 = 1;
    const float shortTime = 0.4f;
    float left = mSituation.mUnk78 - mScene->GetFrameTime();
    if (left > shortTime || left <= 0.0f) {
        if (mSituation.mUnk0 == 1
            && mPredictions.mPositions[mTaskFielderSlot].mArrivalTime > mScene->GetFrameTime()
            && mPredictions.mPositions[mTaskFielderSlot].mArrivalTime < mSituation.mUnk78)
            left = mPredictions.mPositions[mTaskFielderSlot].mArrivalTime - mScene->GetFrameTime();
        else
            left = shortTime;
    }
    task->mUnk80 = left + mScene->GetFrameTime();
    if (!later)
        UpdateTask42(mTaskFielderSlot, mTaskFielder);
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
        UpdateTask43(mTaskFielderSlot, mTaskFielder);
}

// Whether the ball has got past a fielder: it is farther from home than they are, at least a
// distance away from them, and faster than a speed in miles an hour. With a point to field the ball
// at, that point counts in place of the ball, and an infielder is never passed.
bool cLivePlayAI::HasBallPassed(cPlayer* fielder, float distance, float speed)
{
    cBallActor* ball = mScene->mBall;
    if (!fielder || !ball)
        return false;
    COORD3 point = gZeroCoord3;
    if (mScene->mUnk700->mFielderAI->GetTimedFieldingPoint(&point, 0)) {
        if (fielder->IsInfieldSlot())
            return false;
    } else {
        point = ball->GetPosition();
        point.y = 0.0f;
    }
    float pointDistance = LengthSquared(Subtract(kBasePositions[BASE_HOME], point));
    COORD3 position = Flatten(fielder->mPosition);
    float fielderDistance = LengthSquared(Subtract(kBasePositions[BASE_HOME], position));
    if (pointDistance > fielderDistance) {
        float gap = Length(Subtract(position, point));
        if (gap >= distance) {
            float mph = Length(ball->GetVelocityAfter(0.0f)) * 0.05681818f;
            if (mph > speed)
                return true;
        }
    }
    return false;
}

// Starts the meter of a fielder's throw. For the pitcher's pickoff throws (animations 17 to 22) it
// goes by the pitching meter, for the others by how good a throw the fielder can make: from 0.35
// for the worst to 0.9 for the best, as the tuning record is set. Also records how long the
// animation takes to let go of the ball.
void cLivePlayAI::StartThrowMeter(cPlayer* fielder, int animation, COORD3 target)
{
    cThrowControls& controls = mBaseControls;
    float rating = RateThrow(fielder, target, animation);
    float goal = 0.0f;
    if (IsTaskCategory17Through22(animation) == 1) {
        controls.Start(fielder, 1);
        goal = 1.0f - mScene->mPitchMeter->GetPowerWidth();
    } else {
        controls.Start(fielder, 1);
        controls.SetPower(0.01f);
        float least = fielder->GetThrowMeterTunables()->GetWorstThrowMeter();
        float most = fielder->GetThrowMeterTunables()->GetBestThrowMeter();
        goal = least + (most - least) * rating;
    }
    controls.SetGoal(goal);
    float release = PredictThrowRelease(mScene->mBall, fielder, target, animation, 0, 0);
    controls.SetFullTime(release);
}

// Chooses how fast a fielder throws to another: 0 for a throw whose urgency is over 0.85, 2 for an
// outfielder's with an urgency below 0.4, and 1 for the rest.
int cLivePlayAI::ChooseHurry(int slot, int, int receiver, int kind)
{
    cPlayer* fielder = GetDefender(slot);
    float urgency = GetThrowUrgency(fielder, GetDefender(receiver), kind);
    const float low = 0.4f;
    const float high = 0.85f;
    if (urgency < low && fielder->IsOutfieldSlot() == 1)
        return 2;
    return urgency <= high;
}

// Has a fielder throw the ball to the one who covers a base, or to a fielder with no base (-1), or
// fake the throw. When the thrower covers the base, or nobody is given to throw to, the fielder
// nearest the base takes it; when that is the thrower nothing happens.
// In two of the movements with the ball a throw that is faked is of kind 4, and may turn a runner
// around in a rundown; one within 45 degrees of where the thrower faces and under 90 feet is a
// short toss, kind 3. To first base another test can pick the kind. Otherwise a throw is of kind 6
// after a pitchout and 5 on a steal. One to the fielder who follows the ball, with no base, is of
// kind 7. A user's throw is made at once (0) while the window to choose is open. A throw to a base
// that neither end of the rundown is at ends the rundown.
void cLivePlayAI::ThrowToFielder(int slot, int base, int receiver, int fake)
{
    cPlayer* fielder = GetDefender(slot);
    int kind = 0;
    if (!fake) {
        int cover = mSituation.mBaseAssignments90.GetSlot(base);
        if (cover == slot || slot == receiver || receiver == -1) {
            COORD3 point = kBasePositions[base];
            cPlayer* nearest = FindNearestOtherFielder(point, 0, 0);
            if (nearest == fielder)
                return;
            mSituation.mBaseAssignments90.Clear(base);
            mSituation.mBaseAssignments90.SetSlot(base, nearest->mInt460);
            receiver = nearest->mInt460;
        }
    }
    int movement = fielder->mNodes618[0]->mKindId;
    if (movement == 0x6A939117 || movement == 0xAADBF77D) {
        if (fake == 1) {
            kind = 4;
            mScene->mUnk700->mRunnerAI->TurnRundownRunner();
        } else {
            COORD3 way = Normalize(Subtract(GetBasePosition(base), Flatten(fielder->mPosition)));
            COORD3 heading = Normalize(fielder->GetHeadingVector());
            float turn = AngleBetweenVectors(heading, way);
            float distance =
                FlatDistanceSquared(Flatten(fielder->mPosition), GetBasePosition(base));
            if (Abs(turn) < 0.7853982f && distance < FEET_SQUARED(90.0f))
                kind = 3;
        }
    }
    if (kind == 0 && base == BASE_FIRST)
        kind = CheckSlideIntoThrower(fielder);
    if (kind == 0) {
        if (mScene->mUnk700->mCatchCode == PITCH_CATCH_PITCHOUT)
            kind = 6;
        else if (mSituation.mUnk30 == 1)
            kind = 5;
        mSituation.mUnk30 = 0;
        mScene->mUnk700->mCatchCode = PITCH_CATCH_NONE;
    }
    if (base == -1 && receiver == GetTrackedFielderSlot())
        kind = 7;
    int hurry = 1;
    if (!fake) {
        if (IsUserFielding() == 1) {
            if (fielder->IsSelectionWindowOpen() == 1)
                hurry = 0;
        } else {
            hurry = ChooseHurry(slot, base, receiver, kind);
        }
    }
    if (mSituation.mInRundown == 1 && base != mSituation.mRundown.mEntries[0].mUnk8
        && base != mSituation.mRundown.mEntries[1].mUnk8)
        mSituation.mInRundown = 0;
    if (fake == 1)
        QueueTask8(0);
    else
        QueueThrow(receiver, base, hurry, kind);
}

// Has the selected fielder run to a base with the ball, for the user.
void cLivePlayAI::QueueTask46(int base, cPlayer* runner)
{
    FielderTask* task = mTaskFielder->Add();
    task->SetCode(46, 44);
    task->mUnk9C = 1;
    task->mUnk38 = mFielderAI->GetBaseCoords(base);
    task->mUnk10 = 6;
    task->mTargetPlayer = runner;
    task->mUnk80 = -1.0f;
    task->mUnkC = 4;
    task->mUnk8 = 3;
    task->mTargetBase = base;
    if (mSituation.mBaseAssignments90.GetSlot(base) == -1)
        mSituation.mBaseAssignments90.SetSlot(base, mTaskFielderSlot);
}

// Has the selected fielder chase a runner where the user steers them.
void cLivePlayAI::QueueTask47(cPlayer* runner)
{
    cPlayer* fielder = GetDefender(mTaskFielderSlot);
    FielderTask* task = mTaskFielder->Add();
    fielder->mTagRunner = runner;
    COORD3 point;
    float push;
    mFielderAI->ReadStickPoint(mTaskFielderSlot, &point, &push);
    task->SetCode(47, 45);
    task->mUnkC = 4;
    task->mUnk8 = 3;
    task->mUnk80 = -1.0f;
    task->mUnk9C = 1;
    task->mTargetPlayer = runner;
    task->mUnk38 = point;
    task->mUnk8C = push;
    task->mUnk50 = Subtract(runner->GetPosition(), fielder->mPosition);
    task->mUnk94 = 1;
    mSituation.mUnk30 = 0;
}

// Sends the selected fielder to where they can cut off a throw to a base (task 48), the nearest
// point between the base and the ball. thrower is who throws it.
void cLivePlayAI::QueueTask48(int base, cPlayer* thrower)
{
    cPlayer* fielder = GetTaskPlayer();
    cBallActor* ball = mBall;
    FielderTask* task = mTaskFielder->Add();
    COORD3 spot = gNoCoords;
    DistanceToLine(kBasePositions[base], Flatten(ball->mPosition), Flatten(fielder->mPosition),
                   spot);
    task->SetCode(48, 6);
    task->mUnkC = 4;
    task->mUnk8 = 3;
    task->mUnk9C = 1;
    task->mUnk38 = spot;
    task->mTargetBase = base;
    task->mTargetPlayer = thrower;
    task->mUnk88 = -1.0f;
    task->mUnk80 = -1.0f;
    task->mUnk94 = 1;
    task->mUnk50 = Subtract(ball->mPosition, fielder->mPosition);
}

// Has the game run the selected fielder, the user's, to a point on the ground for the ball (task
// 49).
void cLivePlayAI::QueueTask49(COORD3* point, int option, int mode)
{
    cPlayer* fielder = GetDefender(mTaskFielderSlot);
    FielderTask* task = mTaskFielder->Add();
    mSituation.mUnk70 = 1;
    point->y = 0.0f;
    task->SetCode(49, 42);
    task->mUnkC = mode;
    task->mUnk8 = option;
    task->mUnk9C = 1;
    task->mUnk38 = *point;
    task->mUnk8C = 1.0f;
    task->mUnk88 = -1.0f;
    task->mUnk80 = -1.0f;
    task->mUnk84 = mScene->GetFrameTime();
    task->mUnk94 = 1;
    task->mUnk50 = Subtract(*point, fielder->mPosition);
    mFielderAI->AddSecondaryFielderSlot(mTaskFielderSlot);
}

// Gives the three task handlers the same live-play state transition.
void cLivePlayAI::EnterLivePlayState6(int, FielderTaskRecord*)
{
    mSituation.mUnk0 = 6;
}

// Task 43 is the fielder with the ball under the user's control. The user can tag or chase a
// runner, throw to a base or to the fielder they chose, or run with the ball. Left alone, the
// fielder stands and faces the base for the next out, or the mound. When the ball is not theirs or
// the user no longer controls them they get another job.
void cLivePlayAI::UpdateTask43(int slot, FielderTaskRecord* record)
{
    FielderTask& task = record->mList.mTasks[0];
    cPlayer* fielder = GetDefender(slot);
    cBallActor* ball = mBall;
    if (task.mUnkA4 == 1)
        task.mUnkA4 = 0;
    if (ball->mAttachedPlayer != fielder) {
        SelectTaskFielder(slot);
        ClearTrackedFielderSlot(slot);
        ClearSelectedTasks(0, 1);
        QueueTask41();
        return;
    }
    if (!mFielderAI->HasActivePrimaryFielderSlot(slot)) {
        SelectTaskFielder(slot);
        ClearTrackedFielderSlot(slot);
        ClearSelectedTasks(0, 1);
        RefreshFielderAssignments(slot, 0);
        return;
    }
    if (GetOutCount() > 2) {
        EndPlayForThirdOut(slot);
        return;
    }
    int play = mScene->mUnk700->mRunnerAI->mUnkC;
    int covered = mSituation.mBaseAssignments90.FindLastAssignedBase(slot);
    if (covered != -1)
        TakeBackLeftBase(covered, slot);
    if (ApplyUserBaseCommand(slot) == 1)
        return;
    COORD3 point;
    float push;
    int pushed = mFielderAI->ReadStickPoint(slot, &point, &push);
    if (pushed == 1) {
        COORD3 move = Subtract(point, fielder->mPosition);
        if (AdjustStickMove(fielder, &move, &push) == 1)
            point = Add(fielder->mPosition, move);
    }
    int base = -1;
    float unused = 0.0f;
    int chosen = mFielderAI->ReadThrowBase(slot, &base, &unused);
    int timed = fielder->GetTimedSlot();
    if (timed != -1 && !ball->IsLooseInHand()) {
        base = timed;
        chosen = 1;
    }
    if ((mFielderAI->IsFieldingControl197Active() == 1 && GetTrackedFielderSlot() != -1)
        || fielder->HasEmptySlotWindow() == 1) {
        fielder->ClearTimedSlot();
        if (mScene->mMode == 9) {
            COORD3 target = mScene->mThrowTargets->GetTargetForBase(base);
            SelectTaskFielder(slot);
            ClearSelectedTasks(0, 0);
            int hurry = fielder->IsSelectionWindowOpen() == 1 ? 0 : 1;
            QueueThrowToPoint(target, -1, hurry, 0);
            QueueTask41();
        } else {
            SelectTaskFielder(slot);
            ClearSelectedTasks(0, 0);
            ThrowToFielder(slot, -1, GetTrackedFielderSlot(), 0);
            QueueTask41();
        }
    } else if (chosen == 1) {
        if (mScene->mMode == 9) {
            COORD3 target = mScene->mThrowTargets->GetTargetForBase(base);
            SelectTaskFielder(slot);
            ClearSelectedTasks(0, 0);
            int hurry = fielder->IsSelectionWindowOpen() == 1 ? 0 : 1;
            QueueThrowToPoint(target, base, hurry, 0);
            QueueTask41();
        } else {
            int cover = mSituation.mBaseAssignments90.GetSlot(base);
            SelectTaskFielder(slot);
            ClearSelectedTasks(0, 0);
            ThrowToFielder(slot, base, cover, 0);
            QueueTask41();
        }
    } else if (pushed == 1) {
        task.mUnk4 = 39;
        task.mUnkC = 4;
        task.mUnk8 = 3;
        task.mUnk10 = 5;
        task.mUnk38 = point;
        task.mUnk8C = push;
        task.mUnk50 = Subtract(point, fielder->mPosition);
        task.mUnk94 = 1;
        task.mRemainingTime = 0.0f;
    } else {
        task.mUnk4 = 39;
        task.mUnkC = 4;
        task.mUnk8 = 3;
        task.mUnk10 = 10;
        task.mUnk38 = Flatten(fielder->mPosition);
        task.mUnk8C = 0.0f;
        int next = mSituation.mOutCandidates.GetBase();
        COORD3 point = gNoCoords;
        if (next == -1)
            point = kMoundPosition;
        else
            point = GetBasePosition(next);
        task.mUnk50 = Subtract(point, Flatten(fielder->mPosition));
        task.mUnk94 = 1;
    }
    if (play == 1 && chosen == 0)
        EnterLivePlayState6(slot, record);
}

// Task 42 is a fielder without the ball under the user's control. They go where the stick points,
// or stand and face the ball. On the first update somebody takes over the base they leave. When
// someone gets the ball, the side is retired or the user no longer plays the field, the fielder
// gets another job. Also notes a hit that will drop in: with over 0.8 seconds left, the fielder on
// it comes more than 0.8 seconds too late and the first catch anyone can make is after it lands.
void cLivePlayAI::UpdateTask42(int slot, FielderTaskRecord* record)
{
    FielderTask& task = record->mList.mTasks[0];
    cPlayer* fielder = GetDefender(slot);
    cBallActor* ball = mBall;
    if (task.mUnkA4 == 1 && (mSituation.mBaseAssignments90.GetSlot(BASE_FIRST) != -1
            || mSituation.mBaseAssignments90.GetSlot(BASE_SECOND) != -1
            || mSituation.mBaseAssignments90.GetSlot(BASE_THIRD) != -1
            || mSituation.mBaseAssignments90.GetSlot(BASE_HOME) != -1)) {
        FielderPositionRecord& prediction = mPredictions.mPositions[slot];
        if (prediction.mUnk0 == 1)
            CoverBaseLeftForBall(slot, prediction.mUnk14, &prediction.mUnk8);
        else
            CoverBaseLeftForBall(slot, prediction.mUnk44, &prediction.mUnk38);
        task.mUnkA4 = 0;
    }
    if (!IsUserFielding()) {
        int state = mSituation.mUnk0;
        SelectTaskFielder(slot);
        ClearSelectedTasks(1, 1);
        QueueTask41();
        ChaseLooseBall(slot);
        mSituation.mUnk0 = state;
        return;
    }
    if (GetOutCount() > 2) {
        EndPlayForThirdOut(slot);
        return;
    }
    UpdateSelectedCatchTime(slot);
    mFielderAI->WatchBaseControl(slot, -1);
    if (ball->mAttachedPlayer != 0) {
        SelectTaskFielder(slot);
        ClearTrackedFielderSlot(slot);
        ClearSelectedTasks(0, 1);
        if (ball->mAttachedPlayer->mInt460 == slot)
            RefreshFielderAssignments(slot, 0);
        else
            QueueTask41();
        return;
    }
    if ((mPredictions.mUnk0 == 1 || mPredictions.mUnk4 == 1) && mPredictions.mUnk8 == 0
        && mSituation.mSelectedFielderSlot != -1) {
        float left = mPredictions.mGroundTime - mScene->GetFrameTime();
        float arrival = GetDefender(mSituation.mSelectedFielderSlot)
                            ->GetFieldingTime(mSituation.mUnk7C, &mSituation.mUnk7C, kPaceSprint,
                                              10, 0, 0);
        if (left > 0.8f) {
            const float margin = 0.8f;
            if (left + margin < arrival) {
                cPlayer* catcher;
                COORD3 point;
                float time;
                mScene->mUnk700->mFielderAI->FindFirstCatch(&catcher, &point, &time);
                float wait = time - mScene->GetFrameTime();
                float landing = ball->GetFirstSelectedEventTime(0) - ball->mFlightTime;
                if (landing > 0.0f && wait > landing)
                    mPredictions.mUnk8 = 1;
            }
        }
    }
    int base = mSituation.mBaseAssignments90.FindLastAssignedBase(slot);
    if (base != -1)
        TakeBackLeftBase(base, slot);
    COORD3 point;
    float push;
    int pushed = mFielderAI->ReadStickPoint(slot, &point, &push);
    COORD3 catchPoint = gZeroCoord3;
    float catchTime = 0.0f;
    int unk = 0;
    int catching = mFielderAI->CanCatchAt(slot, point, &catchPoint, &catchTime, &unk);
    COORD3 unusedPoint = gZeroCoord3;
    float unusedPush = 0.0f;
    if (mFielderAI->IsFieldingControl189Active(slot, &unusedPoint, &unusedPush) == 1)
        task.mUnkB0 = 1;
    else
        task.mUnkB0 = 0;
    if (pushed == 1) {
        COORD3 move = Subtract(point, Flatten(fielder->mPosition));
        if (AdjustStickMove(fielder, &move, &push) == 1)
            point = Add(Flatten(fielder->mPosition), move);
    }
    if (catching == 1) {
        task.mUnk4 = 42;
        task.mUnkC = 4;
        task.mUnk8 = 3;
        task.mUnk44 = catchPoint;
        task.mUnk84 = mScene->GetFrameTime() + catchTime;
        if (pushed == 1) {
            task.mUnk38 = point;
            task.mUnk8C = push;
            task.mUnk50 = Subtract(point, Flatten(fielder->mPosition));
            task.mUnk94 = 1;
        } else {
            task.mUnk38 = Flatten(fielder->mPosition);
            task.mUnk8C = 0.0f;
            task.mUnk50 = Subtract(ball->mPosition, fielder->mPosition);
            task.mUnk94 = 1;
        }
    } else if (pushed == 1) {
        task.mUnk4 = 39;
        task.mUnkC = 4;
        task.mUnk8 = 3;
        task.mUnk38 = point;
        task.mUnk8C = push;
        task.mUnk50 = Subtract(point, Flatten(fielder->mPosition));
        task.mUnk94 = 1;
    } else {
        task.mUnk4 = 39;
        task.mUnkC = 4;
        task.mUnk8 = 3;
        task.mUnk38 = Flatten(fielder->mPosition);
        task.mUnk8C = 0.0f;
        task.mUnk50 = Subtract(ball->mPosition, fielder->mPosition);
        task.mUnk94 = 1;
    }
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

// Task 46 runs the ball to a base for the user. On the way to second for the runner from first,
// with at most one out, the fielder also gets ready to turn the double play. The user can throw on
// the way; within 10 feet of second they step on it first and throw from there. The run ends when
// the user lets go of the stick or turns it over 45 degrees from the base, when the fielder starts
// another action, and when the play at the base is made.
void cLivePlayAI::UpdateTask46(int slot, FielderTaskRecord* record)
{
    FielderTask& task = record->mList.mTasks[0];
    cPlayer* fielder = GetDefender(slot);
    cBallActor* ball = mBall;
    if (ball->mAttachedPlayer != fielder) {
        SelectTaskFielder(slot);
        ClearTrackedFielderSlot(slot);
        ClearSelectedTasks(0, 1);
        QueueTask41();
        if (ball->mAttachedPlayer == 0)
            SendAfterLooseBall(ball, fielder);
        return;
    }
    if (!mFielderAI->HasActivePrimaryFielderSlot(slot)) {
        SelectTaskFielder(slot);
        ClearSelectedTasks(0, 1);
        QueueTask24(task.mTargetBase, task.mTargetPlayer, 0);
        return;
    }
    if (GetOutCount() > 2) {
        EndPlayForThirdOut(slot);
        return;
    }
    bool turning = false;
    if (task.mTargetBase == BASE_SECOND && task.mTargetPlayer->mSlot == kSlotRunnerFirst
        && !task.mTargetPlayer->IsSafe() && mScene->mBackend->mGame.mState->GetOuts() <= 1
        && task.mTargetPlayer->GetNextBase(false) == BASE_SECOND)
        turning = true;
    if (turning == 1) {
        task.mUnk18 = ChooseDoublePlayTurn(fielder, task.mTargetPlayer);
        task.mUnk94 = 1;
        task.mUnk50 = Normalize(Subtract(kBasePositions[BASE_FIRST], kBasePositions[BASE_SECOND]));
    } else {
        task.mUnk18 = 2;
    }
    if (mFielderAI->IsRunnerPlayAtBase(fielder, task.mTargetBase) == 1) {
        mSituation.mUnk10 = 0;
        fielder->mInt730 = -1;
        task.ResetOptions();
        if (fielder == ball->mAttachedPlayer) {
            record->mList.Clear();
            RefreshFielderAssignments(slot, 0);
            return;
        }
    }
    if (mSituation.mUnk10 == 1)
        return;
    int play = mScene->mUnk700->mRunnerAI->mUnkC;
    bool stop;
    COORD3 stick;
    const float deadZone = 0.1f;
    if (mFielderAI->ReadStickDirection(&stick, deadZone) == 1) {
        COORD3 way = Subtract(kBasePositions[task.mTargetBase], Flatten(fielder->mPosition));
        way = Normalize(way);
        float along = DotProduct(stick, way);
        if (along > fielder->GetFieldingTuning()->GetStickAimCosine()) {
            if (IsStandingAnimation(fielder, 0) && !IsAnimationCode20(fielder, 0))
                stop = true;
            else
                stop = false;
        } else {
            stop = true;
        }
    } else {
        stop = true;
    }
    int base = -1;
    float unused = 0.0f;
    if (mFielderAI->ReadThrowBase(slot, &base, &unused) == 1) {
        const float near = 120.0f * 120.0f;
        if (turning == 1
            && FlatDistanceSquared(fielder->mPosition, kBasePositions[BASE_SECOND]) <= near) {
            int cover = mSituation.mBaseAssignments90.GetSlot(base);
            SelectTaskFielder(slot);
            ClearSelectedTasks(0, 0);
            QueueTask24(BASE_SECOND, task.mTargetPlayer, task.mUnk18);
            QueueTask3(slot, base, cover);
            QueueTask41();
        } else {
            int cover = mSituation.mBaseAssignments90.GetSlot(base);
            SelectTaskFielder(slot);
            ClearSelectedTasks(0, 0);
            ThrowToFielder(slot, base, cover, 0);
            QueueTask41();
        }
    } else if (stop == 1) {
        RefreshFielderAssignments(slot, 0);
    } else if (play == 1) {
        EnterLivePlayState6(slot, record);
    }
}

// Task 47 has the user's fielder chase a runner with the ball. The user picks the runner with the
// stick and can switch to running at a base, throw, or give the chase up.
void cLivePlayAI::UpdateTask47(int slot, FielderTaskRecord* record)
{
    FielderTask& task = record->mList.mTasks[0];
    cPlayer* fielder = GetDefender(slot);
    cBallActor* ball = mBall;
    cPlayer* runner = task.mTargetPlayer;
    if (ball->mAttachedPlayer != fielder) {
        SelectTaskFielder(slot);
        ClearTrackedFielderSlot(slot);
        ClearSelectedTasks(0, 1);
        QueueTask41();
        if (ball->mAttachedPlayer == 0)
            SendAfterLooseBall(ball, fielder);
        return;
    }
    if (!mFielderAI->HasActivePrimaryFielderSlot(slot)) {
        SelectTaskFielder(slot);
        ClearSelectedTasks(0, 1);
        RefreshFielderAssignments(slot, 0);
        return;
    }
    if (GetOutCount() > 2) {
        EndPlayForThirdOut(slot);
        return;
    }
    int runBase = -1;
    cPlayer* runBaseRunner = 0;
    if (mFielderAI->ReadBaseRun(slot, &runBase, &runBaseRunner) == 1) {
        SelectTaskFielder(slot);
        ClearSelectedTasks(0, 0);
        QueueTask46(runBase, runBaseRunner);
        return;
    }
    int covered = mSituation.mBaseAssignments90.FindLastAssignedBase(slot);
    if (covered != -1)
        TakeBackLeftBase(covered, slot);
    int play = mScene->mUnk700->mRunnerAI->mUnkC;
    int chasing = mFielderAI->FindRunnerToChase(slot, &runner);
    if (runner != task.mTargetPlayer)
        task.mTargetPlayer = runner;
    COORD3 point = gNoCoords;
    float push = -1.0f;
    int pushed = mFielderAI->ReadStickPoint(slot, &point, &push);
    int base = -1;
    float unused = -1.0f;
    int chosen = mFielderAI->ReadThrowBase(slot, &base, &unused);
    int stop = mFielderAI->IsFieldingControl199Active();
    if (stop == 1 && !IsAnimationCode11(fielder, 0))
        stop = 0;
    int cover = mSituation.mBaseAssignments90.GetSlot(base);
    if (chosen == 1) {
        SelectTaskFielder(slot);
        ClearSelectedTasks(0, 0);
        ThrowToFielder(slot, base, cover, 0);
        QueueTask41();
    } else if (stop == 1) {
        SelectTaskFielder(slot);
        ClearSelectedTasks(0, 0);
        ThrowToFielder(slot, base, cover, 1);
        QueueTask41();
    } else if (chasing == 0) {
        mSituation.mRundown.Clear();
        mSituation.mInRundown = 0;
        mSituation.mUnk44 = 0;
        runner->SetFlag04_3(0);
        task.ResetOptions();
        RefreshFielderAssignments(slot, 0);
    } else {
        task.mUnkC = 4;
        task.mUnk8 = 3;
        task.mUnk38 = point;
        task.mUnk8C = push;
        task.mUnk50 = Subtract(Flatten(runner->mPosition), Flatten(fielder->mPosition));
        task.mUnk94 = 1;
    }
    if (play == 1 && chosen == 0)
        EnterLivePlayState6(slot, record);
}

// Task 48 is the user's cutoff man, who can cut off a throw to a base. On the first update after
// the ball has left the thrower, it works out where the ball will pass them in the next 3.5
// seconds. When that is at least 30 feet from the thrower and not over 9.5 feet up, they go there,
// and they can cut the throw off if they can be there 0.2 seconds before the ball. One who can't
// still goes there, however late; within 0.4 seconds the spot is set again, with its height.
//
// While the ball is more than a second away the user can press the button for it. Then the fielder
// gives up their base and catches the ball there, and the one who was on the ball gets task 41. In
// the last second they step seven feet aside when it would pass within five feet of them. When they
// can't cut it off and the ball is over 15 feet nearer to home plate than they are, they leave the
// play and go back to their spot (task 14).
void cLivePlayAI::UpdateTask48(int slot, FielderTaskRecord* record)
{
    cPlayer* fielder = GetDefender(slot);
    FielderTask& task = record->mList.mTasks[0];
    cBallActor* ball = mBall;
    cPlayer* thrower = task.mTargetPlayer;
    if (task.mUnkA4 == 1) {
        if (ball->mAttachedPlayer != thrower) {
            task.mUnkA4 = 0;
            const float window = 3.5f;
            float time = -1.0f;
            float offset = -1.0f;
            float from = 0.0f;
            float to = from + window;
            COORD3 here = Flatten(fielder->mPosition);
            COORD3 point = gZeroCoord3;
            time = ball->FindNearestTime(here, from, to, &point, &offset);
            const float high = 114.0f;
            const float close = FEET_SQUARED(30.0f);
            float distance = GroundLengthSquared(Subtract(point, Flatten(thrower->mPosition)));
            bool useful = point.y <= high;
            if (distance < close)
                useful = false;
            if (useful == 1) {
                task.mUnk38 = point;
                task.mUnk38.y = 0.0f;
                float arrival = fielder->GetFieldingTime(point, &point, kPaceSprint, 9, 0, 0);
                const float margin = 0.2f;
                if (arrival + margin > time) {
                    useful = false;
                    const float late = 0.4f;
                    if (arrival - time < late)
                        task.mUnk38 = point;
                } else {
                    task.mUnk84 = mScene->GetFrameTime() + time;
                    task.mUnk44 = point;
                }
            }
            fielder->mCanCutOff = useful;
        }
    } else {
        cPlayerRunnerWatch& watch = *fielder;
        if (watch.mCanCutOff) {
            const float late = 1.0f;
            float now = mScene->GetFrameTime();
            if (now < task.mUnk84 - late) {
                watch.mCutoffOpen = 1;
                float left = task.mUnk84 - late;
                left -= now;
                watch.SetCutoffTime(left);
                if (mFielderAI->IsCutoffPressed() == 1) {
                    SelectTaskFielder(mSituation.mSelectedFielderSlot);
                    ClearSelectedTasks(0, 1);
                    QueueTask41();
                    SelectTaskFielder(slot);
                    ClearBothBaseAssignments(slot);
                    ClearSelectedTasks(1, 0);
                    COORD3 point = task.mUnk44;
                    float ballTime = task.mUnk84 - mScene->GetFrameTime();
                    float arrival = fielder->GetFieldingTime(point, &point, kPaceSprint, 9, 0, 0);
                    float spare = ballTime - arrival;
                    const float enough = 0.5f;
                    int play;
                    if (spare < enough)
                        play = 7;
                    else if (GetTrackedFielderSlot() == slot)
                        play = 8;
                    else
                        play = 1;
                    cPlayer* from = ball->mThrower;
                    COORD3 facing =
                        Subtract(gZeroCoord3, Normalize(ball->GetVelocityAfter(0.0f)));
                    float catchTime = 0.0f;
                    COORD3 glove = gNoCoords;
                    PredictCatch(from, fielder, -1, play, THROW_ZONE_CENTER, -1, 0, point, facing,
                                 &catchTime, &glove, 0, 0);
                    float time = ballTime;
                    QueueThrowCatch(play, -1, THROW_ZONE_CENTER, time, -1, 0, point, glove, facing,
                                    0);
                    mScene->mUnk700->mRunnerAI->SetReferencePlayer(fielder);
                    watch.mCutoffOpen = 0;
                    watch.mCanCutOff = 0;
                    return;
                }
            } else {
                watch.mCutoffOpen = 0;
                watch.mCanCutOff = 0;
                float left = CLAMP(task.mUnk84 - mScene->GetFrameTime(), 0.0f, 999.0f);
                COORD3 here = fielder->GetHipsAtTime(left);
                float offset = 0.0f;
                ball->FindNearestTime(here, 0.0f, 4.0f, 0, &offset);
                if (offset < 60.0f) {
                    COORD3 up = { 0.0f, 1.0f, 0.0f };
                    COORD3 velocity = ball->GetVelocityAfter(0.0f);
                    COORD3 side = CrossProduct(up, velocity);
                    side.y = 0.0f;
                    side = Normalize(side);
                    const float step = 84.0f;
                    side = Scale(side, step);
                    AddTo(task.mUnk38, side);
                    task.mUnkC = kPaceAllOut;
                    task.mUnk8 = 3;
                }
            }
        } else {
            float ballDistance = Length(ball->mPosition);
            float fielderDistance = Length(fielder->mPosition);
            const float lead = 180.0f;
            if (ballDistance < fielderDistance - lead) {
                SelectTaskFielder(slot);
                if (GetAdditionalFielderSlot() == slot)
                    ClearAdditionalFielderSlot(slot);
                else if (GetTrackedFielderSlot() == slot)
                    ClearTrackedFielderSlot(slot);
                ClearSelectedTasks(1, 1);
                QueueTask14(1, 1);
                return;
            }
        }
    }
    task.mUnk94 = 1;
    task.mUnk50 = Subtract(Flatten(ball->mPosition), Flatten(fielder->mPosition));
    task.mUnk50.y = 0.0f;
}

// Task 49 is the user's fielder whom the game runs to the ball. On the first update somebody takes
// over the base they leave. When the user no longer plays the field the fielder chases the ball for
// the game, and once they have it they get a new task. Within three feet of the spot the help ends
// and the user runs the fielder.
void cLivePlayAI::UpdateTask49(int slot, FielderTaskRecord* record)
{
    FielderTask& task = record->mList.mTasks[0];
    cPlayer* fielder = GetDefender(slot);
    cBallActor* ball = mBall;
    if (task.mUnkA4 == 1) {
        FielderPositionRecord* reach = &mPredictions.mPositions[slot];
        if (reach->mUnk0 == 1)
            CoverBaseLeftForBall(slot, reach->mUnk14, &reach->mUnk8);
        else
            CoverBaseLeftForBall(slot, reach->mUnk44, &reach->mUnk38);
        task.mUnkA4 = 0;
    }
    if (!IsUserFielding()) {
        int state = mSituation.mUnk0;
        SelectTaskFielder(slot);
        ClearSelectedTasks(1, 1);
        QueueTask41();
        ChaseLooseBall(slot);
        mSituation.mUnk0 = state;
        return;
    }
    if (ball->mAttachedPlayer == fielder) {
        RefreshFielderAssignments(slot, 0);
        return;
    }
    UpdateSelectedCatchTime(slot);
    task.mUnk84 = mScene->GetFrameTime();
    task.mUnk50 = Subtract(task.mUnk38, Flatten(fielder->mPosition));
    task.mUnk8C = 1.0f;
    task.mUnk94 = 1;
    task.mUnkC = 4;
    task.mUnk8 = 3;
    mFielderAI->WatchBaseControl(slot, -1);
    const float near = FEET_SQUARED(3.0f);
    float distance = GroundLengthSquared(Subtract(Flatten(fielder->mPosition), task.mUnk38));
    if (distance < near) {
        SwitchFielder(slot, 0);
        mAssistTime = -1.0f;
    }
}

// When the user's fielder is picking the ball up, makes the moment and the place of it the ones the
// play works from.
void cLivePlayAI::UpdateSelectedCatchTime(int slot)
{
    cPlayer* fielder = GetDefender(slot);
    float time = GetPickupTime(fielder);
    if (time > 0.0f) {
        mSituation.mSelectedFielderSlot = slot;
        mSituation.mUnk78 = time;
        mSituation.mUnk7C = mBall->GetPositionAfter(mSituation.mUnk78 - mScene->GetFrameTime());
    }
}
