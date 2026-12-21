// fieldergamecannon.cpp: the throwing practice's cannon and targets (EA's
// /mvp2004/source/common/ai/fielder/fieldergamecannon.cpp).
#include "common/ai/fielder/fieldergamecannon.h"
#include "common/ai/physics/ball.h"
#include "common/ai/scenes/scene.h"
#include "common/animation/chooser.h"
#include "eagl/singledraw.h"
#include "eagl/transform.h"

#include <cmath>

extern const COORD3 gNoCoords;

// The plane through a point that faces along a normal.
extern "C" COORD4 fn_80379B34(const COORD3& point, const COORD3& normal);
// Where the path between two points crosses a plane, and when. The path runs from start to end
// seconds. Returns whether it crosses.
extern "C" int fn_803797AC(const COORD3& from, const COORD3& to, const COORD4& plane, COORD3& point,
                           float start, float end, float* time);
// Sends the ball off from a point, or from where it is without one.
extern "C" void fn_8018A930(cBallActor* ball, float time, int bounced, const COORD3& velocity,
                            const COORD3& spin, const COORD3* from);
// Throws the ball from a point at a scene time in seconds.
extern "C" void fn_8018B738(cBallActor* ball, const COORD3& from, const COORD3& velocity,
                            const COORD3& spin, float time, float, float);

static inline COORD4 MakeCoords(float x, float y, float z, float w)
{
    COORD4 v;
    v.x = x;
    v.y = y;
    v.z = z;
    v.w = w;
    return v;
}

cThrowTargets::cThrowTargets(cScene* scene) : cAnimClient(scene)
{
    mScene = scene;
    Reset();
}

void cThrowTargets::Restart()
{
    Reset();
}

// Puts all five targets up behind home plate.
void cThrowTargets::Reset()
{
    const COORD3 positions[kNumTargets] = {
        { -165.0f, 60.0f, -165.0f },
        { -140.0f, 84.0f, -190.0f },
        { -165.0f, 108.0f, -165.0f },
        { -190.0f, 84.0f, -140.0f },
        { -250.0f, 84.0f, -80.0f }
    };
    const COORD4 colours[kNumTargets] = {
        { 45.0f, 45.0f, 45.0f, 80.0f },
        { 45.0f, 45.0f, 45.0f, 80.0f },
        { 45.0f, 45.0f, 45.0f, 80.0f },
        { 45.0f, 45.0f, 45.0f, 80.0f },
        { 45.0f, 45.0f, 45.0f, 80.0f }
    };
    const COORD2 sizes[kNumTargets] = {
        { 1.8f * 12.0f, 9.7f },
        { 1.8f * 12.0f, 9.7f },
        { 1.8f * 12.0f, 9.7f },
        { 1.8f * 12.0f, 9.7f },
        { 1.8f * 12.0f, 9.7f }
    };
    const COORD3 normals[kNumTargets] = {
        { 1.0f, 0.0f, 1.0f },
        { 0.5f, 0.0f, 1.0f },
        { 1.0f, 0.0f, 1.0f },
        { 1.0f, 0.0f, 0.5f },
        { 1.0f, 0.0f, 1.0f }
    };
    const float never = -99.0f;
    for (int i = 0; i < kNumTargets; i++) {
        mTargets[i].mPosition = positions[i];
        mTargets[i].mSize = sizes[i];
        mTargets[i].mColour = cFloatColor(colours[i].x, colours[i].y, colours[i].z, colours[i].w, 255.0f);
        mTargets[i].mPlane = fn_80379B34(positions[i], normals[i]);
        mTargets[i].mShown = 1;
        mTargets[i].mHitTime = never;
        mTargets[i].mHitPoint = gNoCoords;
        mTargets[i].mShowTime = never;
    }
    mLastHit = -1;
}

cThrowTargets::~cThrowTargets()
{
}

void cThrowTargets::ClientSlot5()
{
    cBallActor* ball = mScene->mBall;
    if (ball->mUnk38C == 0)
        return;
    for (int i = 0; i < kNumTargets; i++) {
        float delay = 0.0f;
        if (mTargets[i].mShown == 1) {
            COORD3 hit;
            if (fn_803797AC(ball->mPosition, ball->Unk8018959C(3.0f * (1.0f / 60.0f)),
                            mTargets[i].mPlane, hit, 0.0f, 3.0f * (1.0f / 60.0f), &delay) == 1) {
                COORD3 local = gNoCoords;
                EAGL::Transform transform;
                transform.BuildTranslate(-mTargets[i].mPosition.x, -mTargets[i].mPosition.y,
                                         -mTargets[i].mPosition.z);
                transform.AppendRotate(-45.0f, 0.0f, 1.0f, 0.0f);
                transform.TransformPoint(hit, local);
                float distance = LengthSquared(Subtract(hit, mTargets[i].mPosition));
                if (distance < mTargets[i].mSize.y * mTargets[i].mSize.y) {
                    mTargets[i].mHitTime = mScene->GetElapsedTime() + delay;
                    mTargets[i].mHitPoint = hit;
                }
            }
            if (mTargets[i].mHitTime > 0.0f && mTargets[i].mHitTime <= mScene->GetElapsedTime()) {
                const float downTime = 1.0f;
                const float never = -99.0f;
                mTargets[i].mShown = 0;
                mTargets[i].mShowTime = mScene->GetElapsedTime() + downTime;
                mLastHit = i;
                mTargets[i].mHitTime = never;
                COORD3 velocity = ball->Unk80189618(0.0f);
                float speed = Length(velocity);
                velocity = Normalize(velocity);
                speed *= 0.1f;
                ScaleBy(velocity, -1.0f);
                COORD3 bounce = Scale(velocity, speed);
                COORD3 spin = { 0.0f };
                COORD3 from = mTargets[i].mHitPoint;
                fn_8018A930(ball, 0.0f, 0, bounce, spin, &from);
            }
        } else if (mTargets[i].mShown == 0) {
            if (mTargets[i].mShowTime < mScene->GetElapsedTime()) {
                const float never = -99.0f;
                mTargets[i].mShowTime = never;
                mTargets[i].mShown = 1;
                mTargets[i].mHitTime = never;
                mTargets[i].mHitPoint = gNoCoords;
                mLastHit = -1;
            }
        }
    }
}

void cThrowTargets::ClientSlot13()
{
}

COORD3 cThrowTargets::GetTargetForBase(int base)
{
    int target = kNumTargets;
    switch (base) {
    case -1:
        target = 4;
        break;
    case 0:
        target = 3;
        break;
    case 1:
        target = 2;
        break;
    case 2:
        target = 1;
        break;
    case 3:
        target = 0;
        break;
    }
    return mTargets[target].mPosition;
}

cFielderGameCannon::cFielderGameCannon(cScene* scene) : cAnimClient(scene)
{
    mScene = scene;
    Reset();
}

void cFielderGameCannon::Restart()
{
    Reset();
}

// Stands the cannon at home plate, pointing at second base and ready to shoot.
void cFielderGameCannon::Reset()
{
    COORD3 position = MakeCoords(0.0f, 0.0f, 0.0f);
    const float height = 48.0f;
    const float length = 36.0f;
    mPosition = position;
    mHeight = height;
    mLength = length;
    mShotDirection = MakeCoords(1.0f, 0.0f, 1.0f);
    mShotSpeed = 880.0f;
    mDirection = MakeCoords(1.0f, 0.0f, 1.0f);
    mMuzzle = GetMuzzle(mDirection);
    mShotKind = -1;
    mState = kAimed;
}

cFielderGameCannon::~cFielderGameCannon()
{
}

void cFielderGameCannon::ClientSlot5()
{
    if (mState != kIdle)
        TurnBarrel();
}

// Draws the cannon as two flat upright sheets, light for the stand and dark for the barrel.
void cFielderGameCannon::ClientSlot13()
{
    if (mScene && mScene->mUnk550 == 1) {
        mMuzzle = GetMuzzle(mDirection);

        EAGL::DrawGouraud draw;
        draw.Init();
        draw.Begin(EAGL::PT_TRIANGLELIST);
        unsigned int light = cFloatColor(230.0f, 230.0f, 230.0f, 255.0f, 255.0f).PackBgra();
        unsigned int dark = cFloatColor(50.0f, 50.0f, 50.0f, 255.0f, 255.0f).PackBgra();

        COORD4 stand[4];
        stand[0] = MakeCoords(mPosition.x + 6.0f, mPosition.y, mPosition.z - 6.0f, 1.0f);
        stand[1] = MakeCoords(mPosition.x - 6.0f, mPosition.y, mPosition.z + 6.0f, 1.0f);
        stand[2] = MakeCoords(mPosition.x + 6.0f, mPosition.y + mHeight, mPosition.z - 6.0f, 1.0f);
        stand[3] = MakeCoords(mPosition.x - 6.0f, mPosition.y + mHeight, mPosition.z + 6.0f, 1.0f);
        draw.AddVertex((const COORD3&)stand[0], light);
        draw.AddVertex((const COORD3&)stand[1], light);
        draw.AddVertex((const COORD3&)stand[2], light);
        draw.AddVertex((const COORD3&)stand[1], light);
        draw.AddVertex((const COORD3&)stand[2], light);
        draw.AddVertex((const COORD3&)stand[3], light);

        COORD4 barrel[4];
        COORD3 base = Add(mPosition, MakeCoords(0.0f, mHeight, 0.0f));
        barrel[0] = MakeCoords(base.x + 6.0f, base.y, base.z - 6.0f, 1.0f);
        barrel[1] = MakeCoords(base.x - 6.0f, base.y, base.z + 6.0f, 1.0f);
        barrel[2] = MakeCoords(mMuzzle.x + 6.0f, mMuzzle.y, mMuzzle.z - 6.0f, 1.0f);
        barrel[3] = MakeCoords(mMuzzle.x - 6.0f, mMuzzle.y, mMuzzle.z + 6.0f, 1.0f);
        draw.AddVertex((const COORD3&)barrel[0], dark);
        draw.AddVertex((const COORD3&)barrel[1], dark);
        draw.AddVertex((const COORD3&)barrel[2], dark);
        draw.AddVertex((const COORD3&)barrel[1], dark);
        draw.AddVertex((const COORD3&)barrel[2], dark);
        draw.AddVertex((const COORD3&)barrel[3], dark);
        draw.End();
        draw.InternalFlush();
    }
}

// The far end of the barrel when it points in a direction.
COORD3 cFielderGameCannon::GetMuzzle(COORD3 direction)
{
    COORD3 base = Add(mPosition, MakeCoords(0.0f, mHeight, 0.0f));
    COORD3 muzzle = gNoCoords;
    muzzle = Add(base, Scale(Normalize(direction), mLength));
    return muzzle;
}

static inline bool IsSamePoint(const COORD3& a, const COORD3& b)
{
    return a.x == b.x && a.y == b.y && a.z == b.z;
}

// Moves the barrel a step closer to the direction of the next shot. Returns whether it is there.
int cFielderGameCannon::TurnBarrel()
{
    const float step = 0.01f;
    COORD3 left = Subtract(mDirection, mShotDirection);
    float x = left.x;
    float y = left.y;
    float z = left.z;
    if (abs(x) < step) {
        mDirection.x = mShotDirection.x;
    } else {
        float sign = x / abs(x);
        mDirection.x -= sign * step;
    }
    if (abs(y) < step) {
        mDirection.y = mShotDirection.y;
    } else {
        float sign = y / abs(y);
        mDirection.y -= sign * step;
    }
    if (abs(z) < step) {
        mDirection.z = mShotDirection.z;
    } else {
        float sign = z / abs(z);
        mDirection.z -= sign * step;
    }
    int done = 0;
    if (IsSamePoint(Subtract(mDirection, mShotDirection), gZeroCoord3)) {
        mState = kAimed;
        done = 1;
    }
    return done;
}

// The span a shot's angle or speed is drawn from.
struct Range {
    float mMin;
    float mMax;
};

// Miles an hour in inches a second.
static const float kMph = 17.6f;

static inline COORD3 CrossProduct(const COORD3& a, const COORD3& b)
{
    COORD3 c;
    c.x = a.y * b.z - b.y * a.z;
    c.y = b.x * a.z - a.x * b.z;
    c.z = a.x * b.y - b.x * a.y;
    return c;
}

// The direction a heading and a height angle point in, both in radians.
static inline COORD3 GetAngleDirection(float heading, float elevation)
{
    COORD3 direction;
    float sinElevation = sinf(elevation);
    float cosElevation = cosf(elevation);
    direction.x = sinf(heading) * cosElevation;
    direction.y = sinElevation;
    direction.z = cosf(heading) * cosElevation;
    direction = Normalize(direction);
    return direction;
}

// Draws one of six kinds of shot: line drives, grounders, pop flies and three soft throws. The
// heading comes from the side of the line to second base that the shortstop stands on.
void cFielderGameCannon::PickShot()
{
    const float chances[6] = { 0.15f, 0.3f, 0.45f, 0.8f, 0.9f, 1.0f };
#line 257 "/mvp2004/source/common/ai/fielder/fieldergamecannon.cpp"
    float roll = mScene->RandomFloat(1.0f, __FILE__, __LINE__);
    for (int i = 0; i < 6; i++) {
        if (roll < chances[i]) {
            mShotKind = i;
            break;
        }
    }

    const Range headings0[2] = { { 40.0f, 75.0f }, { 15.0f, 50.0f } };
    const Range elevation0 = { 5.0f, 10.0f };
    const Range speed0 = { 60.0f * kMph, 75.0f * kMph };
    const Range headings1[2] = { { 40.0f, 75.0f }, { 15.0f, 50.0f } };
    const Range elevation1 = { -30.0f, 0.0f };
    const Range speed1 = { 55.0f * kMph, 65.0f * kMph };
    const Range headings2[2] = { { 30.0f, 80.0f }, { 10.0f, 60.0f } };
    const Range elevation2 = { 65.0f, 80.0f };
    const Range speed2 = { 30.0f * kMph, 40.0f * kMph };
    const Range headings3[2] = { { 30.0f, 75.0f }, { 15.0f, 60.0f } };
    const Range elevation3 = { 18.0f, 38.0f };
    const Range speed3 = { 34.0f * kMph, 39.0f * kMph };
    const Range headings4[2] = { { 52.0f, 53.0f }, { 32.0f, 33.0f } };
    const Range elevation4 = { 59.0f, 59.0f };
    const Range speed4 = { 37.0f * kMph, 37.0f * kMph };
    const Range headings5[2] = { { 92.0f, 92.0f }, { -2.0f, -2.0f } };
    const Range elevation5 = { 59.0f, 59.0f };
    const Range speed5 = { 35.0f * kMph, 35.0f * kMph };

    float minHeading = 0.0f;
    float maxHeading = 0.0f;
    float minElevation = 0.0f;
    float maxElevation = 0.0f;
    float minSpeed = 0.0f;
    float maxSpeed = 0.0f;
    cPlayer* shortstop = mScene->mPlayers[5];
    COORD3 side = CrossProduct(MakeCoords(1.0f, 0.0f, 1.0f),
                               Subtract(shortstop->mPosition, mPosition));
    int right = side.y < 0.0f;
    switch (mShotKind) {
    case 0:
        minHeading = headings0[right].mMin;
        maxHeading = headings0[right].mMax;
        minElevation = elevation0.mMin;
        maxElevation = elevation0.mMax;
        minSpeed = speed0.mMin;
        maxSpeed = speed0.mMax;
        break;
    case 1:
        minHeading = headings1[right].mMin;
        maxHeading = headings1[right].mMax;
        minElevation = elevation1.mMin;
        maxElevation = elevation1.mMax;
        minSpeed = speed1.mMin;
        maxSpeed = speed1.mMax;
        break;
    case 2:
        minHeading = headings2[right].mMin;
        maxHeading = headings2[right].mMax;
        minElevation = elevation2.mMin;
        maxElevation = elevation2.mMax;
        minSpeed = speed2.mMin;
        maxSpeed = speed2.mMax;
        break;
    case 3:
        minHeading = headings3[right].mMin;
        maxHeading = headings3[right].mMax;
        minElevation = elevation3.mMin;
        maxElevation = elevation3.mMax;
        minSpeed = speed3.mMin;
        maxSpeed = speed3.mMax;
        break;
    case 4:
        minHeading = headings4[right].mMin;
        maxHeading = headings4[right].mMax;
        minElevation = elevation4.mMin;
        maxElevation = elevation4.mMax;
        minSpeed = speed4.mMin;
        maxSpeed = speed4.mMax;
        break;
    case 5:
        minHeading = headings5[right].mMin;
        maxHeading = headings5[right].mMax;
        minElevation = elevation5.mMin;
        maxElevation = elevation5.mMax;
        minSpeed = speed5.mMin;
        maxSpeed = speed5.mMax;
        break;
    }

#line 399
    float headingRoll = mScene->RandomFloat(1.0f, __FILE__, __LINE__);
    float elevationRoll = mScene->RandomFloat(1.0f, __FILE__, __LINE__);
    float speedRoll = mScene->RandomFloat(1.0f, __FILE__, __LINE__);
    float heading = Interpolate(minHeading, headingRoll, maxHeading);
    float elevation = Interpolate(minElevation, elevationRoll, maxElevation);
    heading *= M_PI / 180.0f;
    elevation *= M_PI / 180.0f;
    float speed = Interpolate(minSpeed, speedRoll, maxSpeed);
    COORD3 direction = GetAngleDirection(heading, elevation);
    mShotDirection = Normalize(direction);
    mShotSpeed = speed;
    mState = kTurning;
}

// Shoots the ball out of the barrel.
void cFielderGameCannon::Fire()
{
    cBallActor* ball = mScene->mBall;
    ball->SetPosition(mMuzzle);
    ball->SetQuat(gIdentityQuat);
    COORD3 velocity = Scale(mDirection, mShotSpeed);
    COORD3 spin = gZeroCoord3;
    fn_8018B738(ball, mMuzzle, velocity, spin, mScene->GetElapsedTime(), 0.0f, 0.0f);
    mState = kIdle;
}

void cFielderGameCannon::FireIfAimed()
{
    if (IsAimed())
        Fire();
}
