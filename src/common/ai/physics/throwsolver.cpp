// throwsolver.cpp: how fast and how high a ball has to be thrown to get somewhere, and how long
// that takes. The file name is ours; that it is a file of its own is inferred from the class, which
// follows the ballpark's collision shapes and comes before the scene.
#include "common/ai/physics/throwsolver.h"
#include "common/ai/physics/ball.h"
#include "common/clamp.h"
#include "realcore/realmath.h"

// How much a slow throw and a fast throw are aimed above their target, as a part of the distance.
static const float gSlowThrowLob = tanf(18.0f * 0.017453294f);
static const float gFastThrowLob = tanf(11.0f * 0.017453294f);
// The ball is to roll until it stops, not only to come down.
int gThrowRollsToStop = 0;
// A ball whose speed over the ground is below the root of this, about 9.4 inches a second, has
// stopped.
float gStoppedSpeedSquared = 88.0f;

// The lob goes from that of a 35 mph throw to that of an 80 mph one.
float GetThrowLob(float speed)
{
    float fraction = RangePosition(35.0f * 17.6f, speed, 80.0f * 17.6f);
    fraction = CLAMP(fraction, 0.0f, 1.0f);
    return Interpolate(gSlowThrowLob, fraction, gFastThrowLob);
}

cThrowSolver::cThrowSolver() {}

cThrowSolver::~cThrowSolver() {}

COORD3 cThrowSolver::FindVelocity(cBallActor* ball, const COORD3& from, const COORD3& to,
                                  float speed, const COORD3& spin, int action, int maxTries,
                                  float lob, float timeScale, float unk4, float maxError,
                                  cBallPrediction* prediction)
{
    cBallFlight* flight = ball->mFlight;
    int usesBallpark = flight->mUsesBallpark;
    flight->mUsesBallpark = 0;
    COORD3 offset = gZeroCoord3;
    COORD3 start = Add(from, offset);
    COORD3 target = Add(to, offset);
    COORD3 best = gZeroCoord3;
    float distance = Length(Subtract(to, from));
    COORD3 correction = {0.0f, GetThrowLob(speed) * distance, 0.0f};
    int tries = 0;
    cBallPrediction result;
    float maxErrorSquared = maxError * maxError;
    float error = 0.0f;
    float bestError = 9999999.0f;
    int isMissing;
    do {
        COORD3 velocity = Subtract(Add(target, correction), start);
        if (velocity.y * velocity.y / (velocity.x * velocity.x + velocity.z * velocity.z) > lob)
            velocity.y = lob * FlatLength(velocity);
        velocity = Scale(Normalize(velocity), speed);
        COORD3 miss = gZeroCoord3;
        result = flight->Predict(timeScale, start, target, velocity, spin, action);
        miss = Subtract(result.GetPosition(), target);
        error = DotProduct(miss, miss);
        if (maxTries && tries >= maxTries) {
            isMissing = 0;
        } else if (error < maxErrorSquared) {
            isMissing = 0;
            best = velocity;
        } else {
            isMissing = 1;
            if (result.mOutcome.mAction == BALL_THROWN &&
                result.mOutcome.mThrow.mTargetHeightTime >= 0.0f) {
                COORD3 landing = result.mOutcome.mThrow.mTargetHeightPoint;
                float carried = Length(Subtract(landing, start));
                if (carried < distance) {
                    isMissing = 0;
                    best = velocity;
                }
            }
            if (isMissing && error < bestError) {
                best = velocity;
                bestError = error;
            }
            correction = Subtract(correction, miss);
        }
        tries++;
    } while (isMissing);
    if (prediction)
        *prediction = result;
    flight->mUsesBallpark = usesBallpark;
    return best;
}

// The rows go down from 120 mph in steps of 5. The first two throws of a row are for as far as the
// ball gets at that speed: until it stops, and until it is down at the height of its target. The
// distance that the second one carries is then cut into five steps for the others.
void cThrowSolver::BuildTable(cBallActor* ball, cPlayer* player)
{
    cBallFlight* flight = ball->mFlight;
    Row* row = mRows;
    for (int i = 0; i < kSpeeds; i++, row++) {
        float distance = 12000.0f;
        float step = 0.0f;
        float speed = (120.0f - i * 5.0f) * 17.6f;
        for (int j = 0; j < kDistances; j++) {
            gThrowRollsToStop = j == 0;
            row->mSpeed = speed;
            COORD3 from = {12000.0f, 120.0f, 12000.0f};
            float reach = distance;
            COORD3 to = {reach, 0.0f, 0.0f};
            to = Add(to, from);
            const float kMaxError = 60.0f;
            cBallPrediction prediction;
            cThrowOutcome& thrown = prediction.GetThrow();
            flight->FindVelocity(from, to, speed, gZeroCoord3, BALL_THROWN, 3, GetThrowLob(speed),
                                 1.0f, 0.0f, kMaxError, &prediction);
            float time = thrown.mArrivalTime;
            if (j == 0) {
                row->mSamples[0].mDistance =
                    Length(Subtract(thrown.mStopPoint, from));
                row->mSamples[0].mTime = thrown.mStopTime;
            } else {
                if (j == 1) {
                    j = 2;
                    row->mSamples[1].mDistance =
                        Length(Subtract(thrown.mStopPoint, from));
                    row->mSamples[1].mTime = thrown.mStopTime;
                    time = thrown.mTargetHeightTime;
                    distance =
                        Length(Subtract(thrown.mTargetHeightPoint, from));
                    step = (distance - 24.0f) * 0.2f;
                }
                row->mSamples[j].mDistance = distance;
                row->mSamples[j].mTime = time;
                row->mSpeed = speed;
                distance -= step;
            }
        }
    }
}

// The time is worked out from the two throws of the row that the distance is between.
float cThrowSolver::GetTime(int row, float distance)
{
    const Row& throws = mRows[row];
    if (distance > throws.mSamples[1].mDistance) {
        if (distance < throws.mSamples[0].mDistance) {
            float fraction = RangePosition(throws.mSamples[1].mDistance, distance,
                                           throws.mSamples[0].mDistance);
            float time =
                Interpolate(throws.mSamples[1].mTime, fraction, throws.mSamples[0].mTime);
            return time;
        }
    } else {
        for (int i = 2; i < kDistances; i++) {
            if (distance > throws.mSamples[i].mDistance) {
                float fraction = RangePosition(throws.mSamples[i].mDistance, distance,
                                               throws.mSamples[i - 1].mDistance);
                float time = Interpolate(throws.mSamples[i].mTime, fraction,
                                         throws.mSamples[i - 1].mTime);
                return time;
            }
        }
    }
    return 15.0f;
}

bool cThrowSolver::GetTimeAndSpeed(const Row* row, float distance, float* time, float* speed)
{
    bool isFound = false;
    *speed = row->mSpeed;
    for (int i = 0; i < kDistances - 1; i++) {
        if (row->mSamples[i].mDistance == distance) {
            *time = row->mSamples[i].mTime;
            isFound = true;
        } else if (row->mSamples[i].mDistance >= distance &&
                   row->mSamples[i + 1].mDistance <= distance) {
            float fraction = RangePosition(row->mSamples[i + 1].mDistance, distance,
                                           row->mSamples[i].mDistance);
            *time = Interpolate(row->mSamples[i + 1].mTime, fraction, row->mSamples[i].mTime);
            isFound = true;
        }
        if (isFound)
            break;
    }
    return isFound;
}

// The speed at which the ball just carries that far before it is down at its target's height. The
// last step of the loop looks at a row past the end of the table.
float cThrowSolver::GetMaxThrowSpeed(cBallActor* ball, const COORD3& from, const COORD3& to)
{
    float speed = -1.0f;
    float distance = Length(Subtract(from, to));
    for (int i = 0; i < kSpeeds; i++) {
        const Row* row = &mRows[i];
        const Row* next = &mRows[i + 1];
        if (distance > next->mSamples[2].mDistance) {
            float fraction = RangePosition(next->mSamples[2].mDistance, distance,
                                           row->mSamples[2].mDistance);
            speed = Interpolate(next->mSpeed, fraction, row->mSpeed);
            break;
        }
    }
    return speed;
}

// Looks for the two rows whose throws of that distance take more and less than the time. The share
// of each is the wrong way around: at the faster row's time it gives the slower row's speed.
float cThrowSolver::GetThrowSpeed(cBallActor* ball, const COORD3& from, const COORD3& to,
                                  float time)
{
    float speed = -1.0f;
    float distance = Length(Subtract(from, to));
    for (int i = 0; i < kSpeeds; i++) {
        const Row* row = &mRows[i];
        const Row* next = &mRows[i + 1];
        if (distance <= row->mSamples[0].mDistance) {
            float fastTime, fastSpeed, slowTime, slowSpeed;
            if (GetTimeAndSpeed(row, distance, &fastTime, &fastSpeed) &&
                GetTimeAndSpeed(next, distance, &slowTime, &slowSpeed) && time >= fastTime &&
                time <= slowTime) {
                float fraction = RangePosition(fastTime, time, slowTime);
                speed = Interpolate(slowSpeed, fraction, fastSpeed);
                break;
            }
        }
    }
    return speed;
}

// Up to 120 mph the time comes from the table, between the rows for the speeds on both sides. Their
// shares are the wrong way around: near the faster speed the slower row counts for more.
float cThrowSolver::GetThrowTime(cBallActor* ball, cPlayer* player, const COORD3& from,
                                 const COORD3& to, float speed)
{
    if (speed <= 120.0f * 17.6f) {
        float distance = Length(Subtract(from, to));
        float steps = (speed - 10.0f * 17.6f) * (1.0f / 88.0f);
        int slow = kSpeeds - 1 - (int)steps;
        int fast = slow - 1;
        fast = CLAMP(fast, 0, kSpeeds - 1);
        slow = CLAMP(slow, 0, kSpeeds - 1);
        if ((slow < 0 || slow > kSpeeds) && (fast < 0 || fast > kSpeeds)) {
            slow = 1;
            fast = 0;
        }
        float slowTime = GetTime(slow, distance);
        if (mRows[slow].mSpeed == speed)
            return slowTime;
        float fastTime = GetTime(fast, distance);
        float fraction = RangePosition(mRows[slow].mSpeed, speed, mRows[fast].mSpeed);
        float time = slowTime * fraction + fastTime * (1.0f - fraction);
        return time;
    }
    cBallPrediction prediction;
    ball->mFlight->FindVelocity(from, to, speed, gZeroCoord3, BALL_THROWN, 2, GetThrowLob(speed),
                                1.0f, 0.0f, 120.0f, &prediction);
    return prediction.GetTime();
}
