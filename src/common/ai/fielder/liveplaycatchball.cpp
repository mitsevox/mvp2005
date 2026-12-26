// liveplaycatchball.cpp: predicts who catches the ball, and keeps what the live-play AI shares (EA's
// /mvp2004/source/common/ai/fielder/liveplaycatchball.cpp, first named at 0x802027B0). The edge
// with liveplayenum.cpp, first named at 0x80207B00, is not in the binary.
#include "common/ai/fielder/fielderai.h"
#include "common/ai/fielder/fielderaiprivate.h"
#include "common/ai/physics/ball.h"
#include "common/ai/player/player.h"
#include "common/ai/runner/runnerai.h"
#include "common/animation/catchgoal.h"
#include "common/animation/chooser.h"
#include "common/clamp.h"
#include "gc/exception/floatcolor.h"

extern "C" int fn_801F53A4(cLivePlayAI* ai, const COORD3* from, const COORD3* to, COORD3* normal,
                           COORD3* way);

// Seconds from picking up the ball to letting go of the throw to first.
float gFirstThrowDelay = 0.75f;

// Has the selected fielder field a batted ball, on the ground or once it has bounced. An outfielder
// the user plays gets half a second more of help from the game in play state 1, and in state 2
// while the ball is not thrown. Without a user an outfielder first waits in their stance as long as
// their record says. When the user takes the fielder over, nothing more is queued.
// When the way to the ball is not clear they go somewhere else first: in play state 1 to the
// record's first point, in their wait and 70 percent of the time left, and in another state to a
// point three feet off what is in the way and four feet along it. When a wall stands within 12
// feet of the pickup, on the line from home through it, they field the ball at the wall.
void cLivePlayAI::FieldBall()
{
    cPlayer* fielder = GetTaskPlayer();
    cBallActor* ball = mBall;
    FielderPositionRecord* record = &mPredictions.mPositions[mTaskFielderSlot];
    float wait = 0.0f;
    if (IsUserFielding() == 1) {
        if (IsOutfieldSlot(mTaskFielderSlot) == 1
            && (mSituation.mUnk0 == 1 || (mSituation.mUnk0 == 2 && ball->mAction != BALL_THROWN)))
            mAssistTime += 0.5f;
    } else if (record->mUnk54 > 0.0f) {
        if (IsOutfieldSlot(mTaskFielderSlot))
            QueueFacingTaskIfReady(record->mUnk54, 1, 0, 3, 3);
        wait = record->mUnk54;
    }
    PickupPlan plan = PlanPickup(ball, fielder, record);
    mSituation.mUnk3C = 1;
    if (StartUserCatch(fielder->mInt460, plan.mTime, &plan.mPoint) == 1)
        return;
    COORD3 normal = gZeroCoord3;
    COORD3 way = gZeroCoord3;
    if (!fn_801F53A4(this, &fielder->mPosition, &plan.mPoint, &normal, &way)) {
        if (mSituation.mUnk0 == 1) {
            float time = record->mArrivalTime;
            if (time > plan.mTime)
                time = plan.mTime;
            time -= mScene->GetFrameTime();
            time *= 0.7f;
            time += wait;
            time += mScene->GetFrameTime();
            QueueTask27(&record->mPosition, -1.0f, time, 3, kPaceSprint);
        } else {
            const float off = 36.0f;
            const float along = 48.0f;
            COORD3 point = plan.mPoint;
            point = Add(Add(point, Scale(normal, off)), Scale(way, along));
            QueueTask27(&point, -1.0f, -1.0f, 3, kPaceAllOut);
        }
    }
    const float reach = 144.0f;
    const float height = 6.0f;
    COORD3 out = Normalize(plan.mPoint);
    COORD3 from = Subtract(plan.mPoint, Scale(out, reach));
    COORD3 to = Add(plan.mPoint, Scale(out, reach));
    from.y = height;
    to.y = height;
    COORD3 hit = gZeroCoord3;
    if (FindWallBetween(&from, &to, &normal, &hit, 0.0f) == 1) {
        FieldBallAtWall(&hit, &normal);
        return;
    }
    float left = plan.mTime - mScene->GetFrameTime();
    if (left < 0.0f)
        left = 0.0f;
    COORD3 velocity = ball->GetVelocityAfter(left);
    int kind = record->mUnk4C == 1 ? 19 : 18;
    FielderTask* task = mTaskFielder->Add();
    task->SetCode(9, 16);
    task->mUnk9C = 1;
    task->mUnkC = plan.mPace;
    task->mUnk8 = plan.mUnk14;
    task->mUnk10 = 9;
    task->mUnk84 = plan.mTime;
    task->mUnk98 = 1;
    task->mUnk80 = task->mUnk84 + 5.0f / 60.0f;
    task->mUnk44 = plan.mPoint;
    task->mUnk50 = Negate(velocity);
    task->mUnk94 = 1;
    task->mUnk74 = velocity;
    task->mUnk24 = kind;
    task->mBobbles = fielder->RollBobble();
    task->mDrops = fielder->RollDrop();
    task->mFailsToCatch = 0;
    mSituation.mUnk78 = task->mUnk84;
    mSituation.mSelectedFielderSlot = mTaskFielderSlot;
    mSituation.mUnk7C = task->mUnk44;
    mSituation.mUnk70 = 1;
    COORD3 ground = task->mUnk44;
    DrawDebugCylinder(ground, cFloatColor(245, 5, 45, 255), 15.0f, 6.0f);
}

// Plans where and when a fielder picks up a batted ball. An infielder may wait for it, to throw the
// batter out at first with little to spare: in play state 1, when the batter is the only runner or
// two are out, when their record's first point is low enough to reach, and when they get there no
// sooner than to its second one. Everybody else goes to the second point.
PickupPlan cLivePlayAI::PlanPickup(cBallActor* ball, cPlayer* fielder,
                                   const FielderPositionRecord* record)
{
    PickupPlan plan;
    bool infielder = IsOutsideOutfield(fielder->mInt460);
    bool firstOnly = !HasRunnerForTest(1) || GetOutCount() == 2;
    bool reachable = record->mArrivalTime >= 0.0f
        && record->mPosition.y <= fielder->GetFieldingTuning()->GetReachHeight();
    if (infielder == true && reachable == true && record->mArrivalTime < record->mUnk44) {
        plan.mPoint = record->mUnk38;
        plan.mTime = record->mUnk44;
        plan.mPace = record->mUnk58;
        plan.mUnk14 = 3;
    } else if (infielder == true && reachable == true && firstOnly == true
               && mSituation.mUnk0 == 1) {
        plan = PlanThrowToFirst(ball, fielder, record);
    } else {
        plan.mPoint = record->mUnk38;
        plan.mTime = record->mUnk44;
        plan.mPace = record->mUnk58;
        plan.mUnk14 = 3;
    }
    return plan;
}

// Plans the latest pickup after which a throw still gets to first 0.85 seconds before the batter.
// The pickup lies between the record's second point and its first, or the ball's place 1.2 seconds
// after the second when the first comes later than that. When a throw from the soonest pickup is
// too late the fielder picks the ball up there, and when one from the latest is in time, there. In
// between it guesses by the share of the time, up to six times, until a throw comes within a
// quarter of a second, and takes the soonest one left when none does.
PickupPlan cLivePlayAI::PlanThrowToFirst(cBallActor* ball, cPlayer* fielder,
                                         const FielderPositionRecord* record)
{
    PickupPlan soonest;
    PickupPlan latest;
    float soonestArrival;
    float latestArrival;
    const float margin = 0.85f;
    const float close = 0.25f;
    const float gap = 1.2f;
    const float maxTries = 5.0f;
    float batterTime = GuessBatterTime(fielder);
    batterTime -= margin;
    soonest.mTime = record->mUnk44;
    soonest.mPoint = record->mUnk38;
    if (record->mArrivalTime < record->mUnk44 + gap) {
        latest.mTime = record->mArrivalTime;
        latest.mPoint = record->mPosition;
    } else {
        latest.mTime = record->mUnk44 + gap;
        latest.mPoint = ball->GetPositionAfter(latest.mTime - mScene->GetFrameTime());
    }
    bool found = false;
    int tries = 0;
    soonestArrival = GetThrowArrival(fielder, &soonest);
    latestArrival = GetThrowArrival(fielder, &latest);
    PickupPlan best;
    while (!found) {
        if (Abs(latestArrival - batterTime) < close) {
            best = latest;
            found = true;
        } else if (Abs(soonestArrival - batterTime) < close) {
            best = soonest;
            found = true;
        } else if (soonestArrival > batterTime || tries > maxTries) {
            best = soonest;
            found = true;
        } else if (latestArrival < batterTime) {
            best = latest;
            found = true;
        } else {
            PickupPlan middle;
            float arrival;
            float share = (batterTime - soonestArrival) / (latestArrival - soonestArrival);
            middle.mTime = soonest.mTime + (latest.mTime - soonest.mTime) * share;
            tries++;
            middle.mPoint = ball->GetPositionAfter(middle.mTime - mScene->GetFrameTime());
            arrival = GetThrowArrival(fielder, &middle);
            if (arrival < batterTime) {
                soonest = middle;
                soonestArrival = arrival;
            } else {
                latest = middle;
                latestArrival = arrival;
            }
        }
    }
    best.mPace = record->mUnk58;
    best.mUnk14 = 3;
    return best;
}

// When the fielder thinks the batter gets to first, on the scene's clock. The guess of the time
// left is off by up to 11 percent for the worst fielder and 1 percent for the best.
float cLivePlayAI::GuessBatterTime(cPlayer* fielder)
{
#line 423 "/mvp2004/source/common/ai/fielder/liveplaycatchball.cpp"
    float error = mScene->RandomFloat(0.2f, __FILE__, __LINE__) + -0.1f;
    error *= 1.1f - fielder->mFielding;
    error += 1.0f;
    float time = mScene->mUnk700->mRunnerAI->EstimateRunnerTime(kSlotBatter, BASE_FIRST);
    time *= error;
    return time + mScene->GetFrameTime();
}

// When a throw made after a planned pickup would get to first, on the scene's clock, with the
// throw meter at its highest.
float cLivePlayAI::GetThrowArrival(cPlayer* fielder, const PickupPlan* plan)
{
    COORD3 target = kBasePositions[BASE_FIRST];
    cBallActor* ball = mBall;
    target.y = fielder->GetFieldingTuning()->GetThrowTargetHeight();
    float time = plan->mTime + gFirstThrowDelay;
    const float speed = 60.0f;
    float throwSpeed =
        fielder->GetHardestThrowSpeed(Length(Subtract(plan->mPoint, target)), speed);
    time += ball->GetThrowTime(fielder, plan->mPoint, target, throwSpeed);
    return time;
}

// Has the selected fielder catch a fly ball at their record's catch point. When the user takes the
// fielder over, nothing more is queued. An outfielder the user plays gets half a second more of
// help from the game in play state 1, and without a user an outfielder first waits as long as
// their record says. When a wall stands within ten feet of the catch, on the line from home
// through it, they catch the ball at the wall.
void cLivePlayAI::CatchFly()
{
    cPlayer* fielder = GetDefender(mTaskFielderSlot);
    FielderPositionRecord* record = &mPredictions.mPositions[mTaskFielderSlot];
    if (StartUserCatch(mTaskFielderSlot, record->mUnk18, &record->mUnk8) == 1)
        return;
    mPredictions.mUnk0 = 1;
    mSituation.mUnk3C = 1;
    mPredictions.mUnk8 = 0;
    if (IsUserFielding() == 1) {
        if (IsOutfieldSlot(mTaskFielderSlot) == 1 && mSituation.mUnk0 == 1)
            mAssistTime += 0.5f;
    } else if (record->mUnk54 > 0.0f && IsOutfieldSlot(mTaskFielderSlot)) {
        QueueFacingTaskIfReady(record->mUnk54, 1, 0, 3, 3);
    }
    const float reach = 120.0f;
    const float height = 6.0f;
    COORD3 out = Normalize(record->mUnk8);
    COORD3 from = Subtract(record->mUnk8, Scale(out, reach));
    COORD3 to = Add(record->mUnk8, Scale(out, reach));
    from.y = height;
    to.y = height;
    COORD3 hit = gZeroCoord3;
    COORD3 normal = gZeroCoord3;
    if (FindWallBetween(&from, &to, &normal, &hit, 0.0f) == 1) {
        CatchFlyAtWall(&hit, &normal);
        return;
    }
    float left = record->mUnk18 - mScene->GetFrameTime();
    COORD3 velocity = mBall->GetVelocityAfter(left);
    FielderTask* task = mTaskFielder->Add();
    task->mCode = 9;
    task->mUnk4 = 16;
    task->mUnk9C = 1;
    task->mUnkC = record->mUnk58;
    task->mUnk8 = 3;
    task->mUnk10 = 9;
    task->mUnk84 = record->mUnk18;
    task->mUnk98 = 1;
    task->mUnk80 = task->mUnk84 + 5.0f / 60.0f;
    task->mUnk44 = record->mUnk8;
    task->mUnk50 = Negate(velocity);
    task->mUnk94 = 1;
    task->mUnk74 = velocity;
    task->mUnk24 = 20;
    mSituation.mUnk78 = task->mUnk84;
    mSituation.mSelectedFielderSlot = mTaskFielderSlot;
    mSituation.mUnk7C = task->mUnk44;
    mSituation.mUnk70 = 1;
    task->mBobbles = fielder->RollBobble();
    task->mDrops = fielder->RollDrop();
    task->mFailsToCatch = 0;
    COORD3 ground = task->mUnk44;
    DrawDebugCylinder(ground, cFloatColor(245, 45, 45, 255), 15.0f, 6.0f);
}

// Has the selected fielder, the pitcher, go for a ball hit hard back at them. They never bobble or
// drop it, but the worse they field, the more often they fail to catch it.
void cLivePlayAI::CatchComebacker()
{
    FielderPositionRecord* record = &mPredictions.mPositions[mTaskFielderSlot];
    float left = record->mArrivalTime - mScene->GetFrameTime();
    COORD3 velocity = mBall->GetVelocityAfter(left);
    FielderTask* task = mTaskFielder->Add();
    task->SetCode(9, 16);
    task->mUnk9C = 1;
    task->mUnkC = record->mUnk58;
    task->mUnk8 = 3;
    task->mUnk10 = 9;
    task->mUnk84 = record->mArrivalTime;
    task->mUnk98 = 1;
    task->mUnk80 = task->mUnk84 + 5.0f / 60.0f;
    task->mUnk44 = record->mPosition;
    task->mUnk50 = Negate(velocity);
    task->mUnk94 = 1;
    task->mUnk74 = velocity;
    task->mUnk24 = 19;
    mSituation.mUnk78 = task->mUnk84;
    mSituation.mSelectedFielderSlot = mTaskFielderSlot;
    mSituation.mUnk7C = task->mUnk44;
    mSituation.mUnk70 = 1;
    cPlayer* fielder = GetDefender(mTaskFielderSlot);
    task->mUnk20 = 9;
    task->mFailsToCatch = fielder->RollFailedCatch();
    task->mBobbles = 0;
    task->mDrops = 0;
    COORD3 ground = task->mUnk44;
    DrawDebugCylinder(ground, cFloatColor(245, 45, 5, 255), 15.0f, 6.0f);
}

// Has the selected fielder go for a ball and fail to catch it. They try at their record's first
// point when it comes before the second and is low enough to reach, else at the second. An
// outfielder first waits in their stance, and an infielder stands still, as long as the record
// says.
void cLivePlayAI::FailToCatchBall()
{
    FielderPositionRecord* record = &mPredictions.mPositions[mTaskFielderSlot];
    if (record->mUnk54 > 0.0f) {
        if (IsOutfieldSlot(mTaskFielderSlot))
            QueueFacingTaskIfReady(record->mUnk54, 1, 0, 3, 3);
        else
            QueueTask38(record->mUnk54);
    }
    cPlayer* fielder = GetDefender(mTaskFielderSlot);
    float reach = fielder->GetFieldingTuning()->GetReachHeight();
    COORD3 point = gNoCoords;
    float time = 0.0f;
    if (record->mArrivalTime >= 0.0f && record->mArrivalTime < record->mUnk44
        && record->mPosition.y <= reach) {
        point = record->mPosition;
        time = record->mArrivalTime;
    } else {
        point = record->mUnk38;
        time = record->mUnk44;
    }
    FielderTask* task = mTaskFielder->Add();
    task->SetCode(28, 23);
    task->mUnk9C = 1;
    task->mUnkC = record->mUnk58;
    task->mUnk8 = 3;
    task->mUnk10 = 9;
    task->mUnk84 = time;
    task->mUnk80 = task->mUnk84 + 5.0f / 60.0f;
    task->mUnk98 = 1;
    task->mUnk44 = point;
    task->mUnk50 = Scale(mPredictions.mDirection, -1.0f);
    task->mUnk94 = 1;
    QueueTask41();
}

// Moves the catch of a task at the wall to where the fielder has to go for the ball. Nothing
// changes when a wall is five feet high within two feet of the record's catch point, on the line
// from home through it, and the catch is no higher than ten feet.
// The new catch is where the ball comes down through ten feet, or through five feet when the wall
// is lower than that, if it does. It is made when that point is close to where the ball goes over
// the wall: within 1.5 feet of it, or 4.5 at the low wall. Farther away the fielder goes there and
// fails to catch the ball, but at a low wall with a catch no higher than ten feet only within six
// feet.
void cLivePlayAI::AimWallCatch(FielderTask* task)
{
    FielderPositionRecord* record = &mPredictions.mPositions[mTaskFielderSlot];
    const float reach = 24.0f;
    const float height = 60.0f;
    COORD3 out = Normalize(record->mUnk8);
    COORD3 from = Subtract(record->mUnk8, Scale(out, reach));
    COORD3 to = Add(record->mUnk8, Scale(out, reach));
    from.y = height;
    to.y = height;
    COORD3 normal;
    bool blocked = false;
    if (FindWallBetween(&from, &to, &normal, 0, 0.0f))
        blocked = true;
    if (!blocked || task->mUnk44.y > 120.0f) {
        COORD3 point = mPredictions.mTenFeetPoint;
        float time = mPredictions.mTenFeetTime;
        float near = 1.5f;
        float far = 999.0f;
        if (!blocked) {
            point = mPredictions.mFiveFeetPoint;
            time = mPredictions.mFiveFeetTime;
            near = 4.5f;
            far = 6.0f;
            if (task->mUnk44.y > 120.0f)
                far = 999.0f;
        }
        COORD3 over = mBall->GetPositionAfter(mPredictions.mOverWallTime - mScene->GetFrameTime());
        if (time > 0.0f) {
            float distance = FlatDistanceSquared(point, over);
            if (distance < FEET_SQUARED(near)) {
                task->mUnk44 = point;
                task->mUnk84 = time;
                task->mUnk80 = task->mUnk84 + 5.0f / 60.0f;
                task->mFailsToCatch = 0;
            } else if (distance < FEET_SQUARED(far)) {
                task->mUnk44 = point;
                task->mUnk84 = time;
                task->mUnk80 = task->mUnk84 + 10.0f / 60.0f;
                task->mFailsToCatch = 1;
            }
        }
    }
}

// Has the selected fielder field a batted ball next to a wall, at their record's second point.
void cLivePlayAI::FieldBallAtWall(const COORD3* hit, const COORD3* normal)
{
    FielderPositionRecord* record = &mPredictions.mPositions[mTaskFielderSlot];
    float left = record->mUnk44 - mScene->GetFrameTime();
    COORD3 velocity = mBall->GetVelocityAfter(left);
    int kind = record->mUnk4C == 1 ? 19 : 18;
    FielderTask* task = mTaskFielder->Add();
    task->SetCode(10, 20);
    task->mUnk9C = 1;
    task->mUnkC = record->mUnk58;
    task->mUnk8 = 3;
    task->mUnk10 = 9;
    task->mUnk84 = record->mUnk44;
    task->mUnk98 = 1;
    task->mUnk80 = task->mUnk84 + 5.0f / 60.0f;
    task->mUnk44 = record->mUnk38;
    task->mUnk50 = Negate(velocity);
    task->mUnk94 = 1;
    task->mUnk74 = velocity;
    task->mUnk5C = *normal;
    task->mUnk68 = *hit;
    task->mUnk24 = kind;
    AimWallCatch(task);
    mSituation.mUnk78 = task->mUnk84;
    mSituation.mSelectedFielderSlot = mTaskFielderSlot;
    mSituation.mUnk7C = task->mUnk44;
    mSituation.mUnk70 = 1;
    mSituation.mUnk58++;
}

// Has the selected fielder catch a fly ball next to a wall, at their record's catch point.
void cLivePlayAI::CatchFlyAtWall(const COORD3* hit, const COORD3* normal)
{
    FielderPositionRecord* record = &mPredictions.mPositions[mTaskFielderSlot];
    float left = record->mUnk44 - mScene->GetFrameTime();
    COORD3 velocity = mBall->GetVelocityAfter(left);
    FielderTask* task = mTaskFielder->Add();
    task->SetCode(10, 20);
    task->mUnk9C = 1;
    task->mUnkC = record->mUnk58;
    task->mUnk8 = 3;
    task->mUnk10 = 9;
    task->mUnk84 = record->mUnk18;
    task->mUnk98 = 1;
    task->mUnk80 = task->mUnk84 + 5.0f / 60.0f;
    task->mUnk44 = record->mUnk8;
    task->mUnk50 = Negate(velocity);
    task->mUnk94 = 1;
    task->mUnk74 = velocity;
    task->mUnk5C = *normal;
    task->mUnk68 = *hit;
    task->mUnk24 = 20;
    AimWallCatch(task);
    mSituation.mUnk78 = task->mUnk84;
    mSituation.mSelectedFielderSlot = mTaskFielderSlot;
    mSituation.mUnk7C = task->mUnk44;
    mSituation.mUnk70 = 1;
    mSituation.mUnk58++;
}

// Has the selected fielder leap at the wall for a ball at their record's catch point. The wall is
// looked for within two feet of the catch, on the line from home through it; without one the way
// out from home stands in for it. When the user takes the fielder over, nothing more is queued. An
// outfielder the user plays gets half a second more of help from the game in play state 1. Without
// a user an outfielder first waits in their stance, and an infielder stands still, as long as the
// record says.
void cLivePlayAI::LeapAtWall()
{
    FielderPositionRecord* record = &mPredictions.mPositions[mTaskFielderSlot];
    mPredictions.mUnk0 = 1;
    mPredictions.mUnk8 = 0;
    mSituation.mUnk3C = 1;
    if (StartUserCatch(mTaskFielderSlot, record->mUnk18, &record->mUnk8) == 1)
        return;
    if (IsUserFielding() == 1) {
        if (IsOutfieldSlot(mTaskFielderSlot) == 1 && mSituation.mUnk0 == 1)
            mAssistTime += 0.5f;
    } else if (record->mUnk54 > 0.0f) {
        if (IsOutfieldSlot(mTaskFielderSlot))
            QueueFacingTaskIfReady(record->mUnk54, 1, 0, 3, 3);
        else
            QueueTask38(record->mUnk54);
    }
    float left = record->mUnk18 - mScene->GetFrameTime();
    COORD3 velocity = mBall->GetVelocityAfter(left);
    const float reach = 24.0f;
    const float height = 6.0f;
    COORD3 out = Normalize(record->mUnk8);
    COORD3 from = Subtract(record->mUnk8, Scale(out, reach));
    COORD3 to = Add(record->mUnk8, Scale(out, reach));
    COORD3 normal = gZeroCoord3;
    COORD3 hit = gZeroCoord3;
    from.y = height;
    to.y = height;
    if (!FindWallBetween(&from, &to, &normal, &hit, 0.0f)) {
        normal = out;
        normal.y = 0.0f;
    }
    FielderTask* task = mTaskFielder->Add();
    task->mCode = 11;
    task->mUnk4 = 21;
    task->mUnk9C = 1;
    task->mUnkC = record->mUnk58;
    task->mUnk8 = 3;
    task->mUnk10 = 9;
    task->mUnk84 = record->mUnk18;
    task->mUnk98 = 1;
    task->mUnk80 = task->mUnk84 + 5.0f / 60.0f;
    task->mUnk44 = record->mUnk8;
    task->mUnk5C = normal;
    task->mUnk68 = hit;
    task->mUnk50 = Negate(velocity);
    task->mUnk94 = 1;
    task->mUnk74 = velocity;
    AimWallCatch(task);
    mSituation.mUnk78 = task->mUnk84;
    mSituation.mSelectedFielderSlot = mTaskFielderSlot;
    mSituation.mUnk7C = task->mUnk44;
    mSituation.mUnk70 = 1;
    COORD3 ground = task->mUnk44;
    DrawDebugCylinder(ground, cFloatColor(45, 245, 45, 255), 7.0f, 6.0f);
}

// Finds somebody to cover the base of a fielder who goes for the batted ball, when it is some
// runner's next base. When Unk801EA458 passes, a runner who has reached it counts too.
void cLivePlayAI::CoverBaseLeftForBall(int slot, float, const COORD3* point)
{
    if (mSituation.mUnk0 != 1)
        return;
    int base = mSituation.mBaseAssignments90.FindLastAssignedBase(slot);
    if (base == -1 || mSituation.mBaseAssignmentsA4.GetSlot(base) != -1)
        return;
    int unk = Unk801EA458();
    bool needed = false;
    if (HasRunnerForBaseTest(3, base, 0) == 1
        || (unk == 1 && HasRunnerForBaseTest(6, base, 0) == 1))
        needed = true;
    if (needed == 1) {
        int cover = 0;
        if (base == BASE_FIRST) {
            if (!unk) {
                const float near = 600.0f * 600.0f;
                float distance = GroundLengthSquared(*point);
                if (distance < near
                    && mSituation.mBaseAssignments90.FindLastAssignedBase(INFIELD_SECONDBASE) == -1)
                    cover = INFIELD_SECONDBASE;
            }
        } else if (base == BASE_SECOND) {
            if (slot == INFIELD_SECONDBASE)
                cover = INFIELD_SHORTSTOP;
            else
                cover = INFIELD_SECONDBASE;
        } else if (base == BASE_THIRD) {
            cover = INFIELD_SHORTSTOP;
        }
        HaveFielderCoverFor(cover, base, slot, point);
    }
}

// Has a fielder cover a base in place of the one who leaves it, unless they are on the ball or the
// user controls them.
void cLivePlayAI::HaveFielderCoverFor(int slot, int base, int leavingSlot, const COORD3*)
{
    int secondary = mFielderAI->mSecondaryFielderCount > 0 ? mFielderAI->GetSecondaryFielderSlot(0)
                                                           : -1;
    int primary = mFielderAI->mPrimaryFielderCount > 0 ? mFielderAI->GetPrimaryFielderSlot(0) : -1;
    if (mSituation.mSelectedFielderSlot != slot && secondary != slot && primary != slot) {
        SelectTaskFielder(slot);
        ClearBothBaseAssignments(slot);
        ClearTrackedFielderSlot(slot);
        ClearSelectedTasks(1, 1);
        mSituation.mBaseAssignments90.Clear(base);
        mSituation.mBaseAssignmentsA4.SetSlot(base, leavingSlot);
        QueueBaseCoverTask(base, 1);
    }
}

// Goes through the runners who are in play, the leading one first. A runner is bound for the base
// they are forced to, else the one they can advance to, else the one they head for. In mode 0 that
// base needs a cover, and so does the one they come from, or the one after it when they are not
// past their last base yet. In mode 1 it needs one only for a runner who has yet to get half way
// there, with the ball fielded over 30 feet from the base, and the base after it may need one
// until the ball is all but fielded.
void BaseCoverNeeds::Find()
{
    bool imminent = mFielderAI->IsBallControlImminent();
    COORD3 point = gNoCoords;
    mFielderAI->EstimateBallControlTime(&point);
    for (cPlayer* runner = mRunnerAI->GetLeadingRunnerBySlot(); runner;
         runner = mRunnerAI->GetRunnerBehind(runner, 0)) {
        cPlayerPart58C& movement = *runner;
        if (movement.IsLiveRunner() == 1) {
            int next = BASE_FIRST;
            int reached = movement.mTargetBase;
            if (movement.mInt30 != -1)
                next = movement.mInt30;
            int base;
            if (movement.GetForceBase(0) != -1)
                base = movement.GetForceBase(0);
            else if (movement.Unk80255028() != -1)
                base = movement.Unk80255028();
            else
                base = next;
            bool ahead = base > reached;
            if (ahead == true) {
                switch (mMode) {
                case 0:
                    if (reached != -1) {
                        SetNeeded(reached, 1);
                        if (mBases[reached].mRunner == 0)
                            mBases[reached].mRunner = runner;
                    }
                    SetNeeded(base, 1);
                    mBases[base].mRunner = runner;
                    break;
                case 1: {
                    float progress = 0.0f;
                    int from = -1;
                    int to = -1;
                    mRunnerAI->GetBaseProgress(runner->mSlot, &progress, &from, &to);
                    if (to < base || progress < 0.5f) {
                        if (FlatDistanceSquared(point, GetBasePosition(base))
                            > FEET_SQUARED(30.0f)) {
                            SetNeeded(base, 1);
                            mBases[base].mRunner = runner;
                        }
                    }
                    if (!imminent && base <= BASE_THIRD) {
                        mBases[base + 1].mMayBeNeeded = 1;
                        if (mBases[base + 1].mRunner == 0)
                            mBases[base + 1].mRunner = runner;
                    }
                    break;
                }
                }
            } else {
                switch (mMode) {
                case 0:
                    SetNeeded(base, 1);
                    mBases[base].mRunner = runner;
                    SetNeeded(base + 1, 1);
                    if (mBases[base + 1].mRunner == 0)
                        mBases[base + 1].mRunner = runner;
                    break;
                case 1:
                    if (!imminent) {
                        mBases[base + 1].mMayBeNeeded = 1;
                        if (mBases[base + 1].mRunner == 0)
                            mBases[base + 1].mRunner = runner;
                    }
                    break;
                }
            }
        }
    }
}

// Invalidates the time and slot values before starting a new fielding prediction.
void FielderPositionRecord::Reset()
{
    mUnk0 = 0;
    mUnk4 = 0;
    mUnk8 = gZeroCoord3;
    mUnk14 = -1.0f;
    mUnk18 = -1.0f;
    mUnk1C = -1;
    mArrivalTime = -1.0f;
    mPosition = gZeroCoord3;
    mUnk30 = -1.0f;
    mUnk34 = -1;
    mUnk38 = gZeroCoord3;
    mUnk44 = -1.0f;
    mUnk48 = -1;
    mUnk4C = 0;
    mUnk50 = 0.0f;
    mUnk54 = 0.0f;
    mUnk58 = 3;
}

// Clears both assignment indices and resets the paired flags.
void FielderAssignmentState::Reset()
{
    mUnk0 = -1;
    mUnk4 = -1;
    mFlag = 0;
    mOtherFlag = 0;
}

// Forgets every prediction: who can reach the ball, when, and what they would do with it.
void LivePlayPredictions::Reset()
{
    mUnk0 = 0;
    mUnk4 = 0;
    mUnk8 = 0;
    mSpeed = 0.0f;
    for (int slot = 0; slot < 9; slot++) {
        mPositions[slot].Reset();
        mAssignments[slot].Reset();
        mUnk448[slot].Reset();
        mUnk3DC[slot].Reset();
        mUnk4B4[slot].Reset();
    }
    mTime = -1.0f;
    mHighCatchTime = -1.0f;
    mLowCatchTime = -1.0f;
    mFiveFeetTime = -1.0f;
    mBallEventTime = -1.0f;
    mStopTime = -1.0f;
    mPeakHeight = -1.0f;
    mOverWallTime = -1.0f;
    mWaitTime = -1.0f;
    mFlightTime = -1.0f;
    mHighCatchPoint = gZeroCoord3;
    mLowCatchPoint = gZeroCoord3;
    mFiveFeetPoint = gZeroCoord3;
    mVelocity = gZeroCoord3;
    mDirection = gZeroCoord3;
    mStopPoint = gZeroCoord3;
    mBallEventPoint = gZeroCoord3;
    mUnk58C = gZeroCoord3;
    mOverWallPoint = gZeroCoord3;
    mWaitPoint = gZeroCoord3;
    mAction.Reset();
}

// Goes back to a task with no target.
void FielderTask::Reset()
{
    mCode = 0;
    mUnk80 = -1.0f;
    mUnk84 = 0.0f;
    mUnk4 = 0;
    mUnk8 = 2;
    mUnk14 = 0;
    mUnk18 = 0;
    mUnkC = 2;
    mTargetBase = -1;
    mUnk20 = 0;
    mUnk24 = 0;
    mUnkC0 = 0;
    mUnkC4 = 0;
    mBobbles = 0;
    mDrops = 0;
    mFailsToCatch = 0;
    mUnk9C = 0;
    mUnk94 = 0;
    mUnk98 = 0;
    mUseSelectedCatchPoint = 0;
    mUnkAC = 0;
    mUnkA0 = 0;
    mUnk10 = 10;
    mUnkA4 = 1;
    mUnkB0 = 0;
    mTargetPlayer = 0;
    mUnk88 = 0.0f;
    mUnkC8 = THROW_ZONE_CENTER;
    mRemainingTime = 0.0f;
    mUnk8C = 0.0f;
    mUnkCC = -1;
    mUnkD0 = 0;
    mUnk2C = gNoCoords;
    mUnk44 = gNoCoords;
    mUnk50 = gNoCoords;
    mUnk38 = gNoCoords;
    mUnk5C = gNoCoords;
    mUnk68 = gNoCoords;
    mUnk74 = gNoCoords;
    mUnkD4 = 0;
}

// EA's names of the tasks, by FielderTask::mCode. Nothing in the game prints them.
const char* gFielderTaskNames[NUM_FIELDER_TASKS] = {
    "Not In Use",
    "Manual",
    "ThrowToFielder",
    "DelayedThrow",
    "ThrowToPitcher",
    "CancelThrow",
    "WaitForThrow",
    "ThrowToTarget",
    "FakeRundownThrow",
    "CatchAHit",
    "CatchAHitWall",
    "CatchAHitWallJumping",
    "CatchAThrowNew",
    "CatchAThrow",
    "ReturnToPosition",
    "FinishThePlay",
    "CoverBase",
    "BackupBase",
    "GotoRelayPosition",
    "GotoCutoffPosition",
    "ConsiderCutThrow",
    "AvoidThrow",
    "GiveUpBase",
    "WatchThePlay",
    "TagBase",
    "TagRunnerAtBase",
    "ChaseRunner",
    "RunTo",
    "CatchImpossibleBall",
    "BackupCatch",
    "ExitField",
    "WaitForInfield",
    "WaitForThrowPassive",
    "LookRunnerBack",
    "HoldThePlay",
    "WaitForRelay",
    "WaitForCutoff",
    "PauseAndReflect",
    "Sleep",
    "StopAsSoonAsPossible",
    "FielderInjury",
    "EvaluateStatus",
    "UserControlCatch",
    "UserControlHeld",
    "UserControlPickup",
    "UserControlDive",
    "UserControlTagBase",
    "UserControlTagRunner",
    "UserControlCutoff",
    "UserControlPrecatch"
};

// Whether the active task takes precedence when the AI considers another assignment.
bool FielderTask::HasPriorityAssignment()
{
    if (mUseSelectedCatchPoint == 1)
        return true;
    switch (mCode) {
    case 2:
    case 4:
    case 6:
    case 8:
    case 9:
    case 10:
    case 11:
    case 13:
    case 16:
    case 18:
    case 24:
    case 25:
    case 26:
    case 28:
    case 32:
    case 35:
    case 36:
        return true;
    }
    return false;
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

// Starts with no play in progress.
cLivePlayData::cLivePlayData(cTPScene* scene) : cDefensiveLineup(scene)
{
    Reset();
}

// Ends the play: the lineup, the situation, the predictions and every task.
void cLivePlayData::Reset()
{
    ResetDefensiveRoster();
    mPlay = 0;
    mUnk3A68 = 0;
    mUnk3A6C = 0;
    mTaskFielderSlot = -1;
    mTaskFielder = 0;
    mSituation.Reset();
    mPredictions.Reset();
    ClearTasks();
}

// Shares the fielding AI's defensive positioning and alignment tables with live play.
void cLivePlayData::SetFielderAI(cFielderAIPrivate* ai)
{
    mFielderAI = ai;
}

// Supplies the outs in the current half-inning to the live-play decisions.
int cLivePlayData::GetOutCount()
{
    return mScene->mBackend->mGame.mState->mState.mOuts;
}

// Selects the defensive slot whose queued tasks the live-play AI is processing.
void cLivePlayData::SelectTaskFielder(int slot)
{
    mTaskFielderSlot = slot;
    FielderTaskRecord* tasks = mTasks.mRecords;
    mTaskFielder = tasks + slot;
}

// The ball is already held or the selected fielder's catch time is less than one second away.
bool cLivePlayData::IsBallHeldOrCatchImminent()
{
    if (mBall->mAttachedPlayer != 0 || mSituation.mUnk78 - mScene->mFrameCount * (1.0f / 60.0f) < 1.0f)
        return true;
    return false;
}

// Whether the whole window fits before the ball event or the earlier recorded prediction.
bool cLivePlayData::HasTimeBeforeBallEvent(float window)
{
    cBallActor* ball = mBall;
    float eventTime = ball->FindNextEventTime(FLIGHT_GROUND, ball->mFlightTime);
    if (eventTime > 0.0f) {
        eventTime -= ball->mFlightTime;
        eventTime += mScene->mFrameCount * (1.0f / 60.0f);
        if (mPredictions.mBallEventTime > 0.0f && eventTime > mPredictions.mBallEventTime)
            eventTime = mPredictions.mBallEventTime;
        if (mScene->mFrameCount * (1.0f / 60.0f) + window < eventTime)
            return true;
    }
    return false;
}

// Whether a user controls the team in the field.
bool cLivePlayData::IsUserFielding()
{
    cGameSettings* options = mScene->mBackend->mSettings;
    if (options->mMode == 3)
        return false;
    int side = mScene->mBackend->mGame.mState->mState.mBattingSide == 0;
    bool user = false;
    if (options->mControllerSlots[side] != -1)
        user = true;
    return user;
}

// Whether the scene's options select mode 1 for the live-play checks.
bool cLivePlayData::IsSceneOptionMode1()
{
    return mScene->mBackend->mSettings->mMode == 1;
}

// Whether the scene's options select mode 2 for the live-play checks.
bool cLivePlayData::IsSceneOptionMode2()
{
    return mScene->mBackend->mSettings->mMode == 2;
}

// Called when a throw's length can't be worked out. The game does nothing here.
void cLivePlayData::Unk80205684()
{
}

// What matters most to the club in the field, from the inning before the last scheduled one on. It
// is the next run when they are level or one ahead, and the outs when they are three or more ahead.
int FieldingPredictor::GetPlayPriority()
{
    cBackend* backend = mScene->mBackend;
    if (!backend)
        return PRIORITY_NORMAL;
    cInGameState* game = backend->mGame.mState;
    int innings = backend->mSettings->mInningLimit;
    int inning = game->GetInning() + 1;
    int fielding = game->GetTeam(game->mState.GetFieldingSide())->GetRuns();
    int batting = game->GetTeam(game->GetBattingSide())->GetRuns();
    if (inning >= innings - 1 && (fielding == batting || fielding == batting + 1))
        return PRIORITY_STOP_RUN;
    if (inning > innings - 2 && fielding >= batting + 3)
        return PRIORITY_OUTS;
    return PRIORITY_NORMAL;
}

// Chooses the runner whose fly ball or force the fielders play for. It is chosen once an update
// unless again is set.
void FieldingPredictor::ChooseOut(int, int again)
{
    if (mSituation.mOutCandidates.mUnkC4.GetUpdate() == mUnk3A6C && !again)
        return;
    mSituation.mOutCandidates.mUnkC4.SetUpdate(mUnk3A6C);
    mSituation.mOutCandidates.mUnkC0 = again;
    if (mSituation.mOutCandidates.GetNextBase() != -1) {
        if (again == 1)
            mSituation.mOutCandidates.mCurrent++;
        return;
    }
    mSituation.mOutCandidates.ClearFirstAndBatter();
    mSituation.mOutCandidates.ResetSelection();
    mSituation.mPlayPriority = GetPlayPriority();
    switch (GetOutCount()) {
    case 0:
        EvaluateNoOutsPlay(mSituation.mPlayPriority);
        break;
    case 1:
        ChooseOutOrDoublePlay(mSituation.mPlayPriority);
        break;
    case 2:
        ChooseLastOut(mSituation.mPlayPriority);
        break;
    default:
        mSituation.mOutCandidates.mNoOut = 1;
        break;
    }
    for (int i = 0; i < mSituation.mOutCandidates.mCount; i++) {
        if (mSituation.mOutCandidates.mEntries[i].mKind == OUT_BY_RUN) {
            RunnerOutChance* saved = mSituation.mEstimates.GetOutChance(
                mSituation.mOutCandidates.mEntries[i].mRunner->mSlot);
            mSituation.mOutCandidates.mEntries[i].mPoint = saved->mPoint;
        }
    }
}

// Whether the runner in a slot wins the game by scoring: the home club bats in the last scheduled
// inning or later, and the score is level.
bool FieldingPredictor::IsWinningRun(int slot)
{
    if (slot == -1)
        return false;
    cTPScene* scene = mScene;
    int innings = scene->mBackend->mSettings->mInningLimit;
    int inning = scene->GetRoster()->GetInning() + 1;
    bool home = scene->GetPlayer(slot)->mInt708 == TEAM_HOME;
    cInGameState* game = scene->GetRoster();
    int fielding = game->GetTeam(game->mState.GetFieldingSide())->GetRuns();
    int batting = game->GetTeam(game->GetBattingSide())->GetRuns();
    if (inning >= innings && home == true && fielding == batting)
        return true;
    return false;
}
