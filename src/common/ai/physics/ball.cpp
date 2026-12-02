// ball.cpp: the baseball: its flight, bounces and spin (EA's C:/mvp2004/source/common/ai/physics/ball.cpp).
// Tuning records, the flight model, and the ball actor's controls and queries.
// The actor constructor at 0x80187190 builds the flight object through 0x80195404. The actor
// update call at 0x801873BC and event search call at 0x8018CDA4 link these groups across the
// path references at 0x8018B9D8 and 0x8018E0CC. Placement here is provisional, with both inner edges open.
#include "common/ai/physics/ball.h"
#include "common/ai/scenes/scene.h"

// Advances motion one frame through the animation client's update slot.
void cBallActor::ClientSlot5()
{
    Unk8018D894(1.0f / 60.0f, 0);
}

// Stores the float supplied by the pitcher AI.
void cBallActor::SetUnk4B0(float value)
{
    mUnk4B0 = value;
}

// Returns the integer setting at +0x4B4.
int cBallActor::GetUnk4B4()
{
    return mUnk4B4;
}

// Stores the integer setting at +0x4B4.
void cBallActor::SetUnk4B4(int value)
{
    mUnk4B4 = value;
}

// Returns the stored vector at +0xC04.
COORD3 cBallActor::GetUnkC04()
{
    return mUnkC04;
}

// Whether scene time has yet to reach the saved threshold.
bool cBallActor::Unk80188EF4()
{
    return mUnk4E8 > mScene->mFrameCount * (1.0f / 60.0f);
}

// Sets the scene-time threshold relative to the current frame.
void cBallActor::SetUnk4E8(float seconds)
{
    mUnk4E8 = mScene->mFrameCount * (1.0f / 60.0f) + seconds;
}

// Time left in the flight model, held at zero once it has elapsed.
float cBallActor::Unk8018A214()
{
    float remaining = mFlight->mUnk48 - mFlightTime;
    if (remaining < 0.0f)
        remaining = 0.0f;
    return remaining;
}

// Identifies the pitch group the pitch-target code handles together.
bool Unk8018AA44(int pitch)
{
    return pitch == 1 || pitch == 2 || pitch == 4 || pitch == 3 || pitch == 5 ||
           pitch == 10 || pitch == 12 || pitch == 13 || pitch == 14;
}

// Whether the pitch is outside that group.
bool Unk8018AA98(int pitch)
{
    return !Unk8018AA44(pitch);
}

// Returns the saved state flag in bit 21.
bool cBallActor::Unk8018AD20()
{
    return (mFlags >> 21) & 1;
}

// State 1 and exits from state 1 to state 4 are subject to an extra test in scene mode 0.
bool cBallActor::Unk8018AD2C()
{
    if (!(mUnk38C == 1 || (mUnk38C == 4 && mUnk390 == 1)))
        return true;
    if (mScene->mMode != 0)
        return true;
    return mUnk4C4 == 1;
}

// Returns the saved state flag in bit 22.
bool cBallActor::Unk8018B648()
{
    return (mFlags >> 22) & 1;
}

// Supplies the stored launch angles in radians and launch speed.
void cBallActor::GetLaunchParameters(float& azimuth, float& elevation, float& speed)
{
    azimuth = mLaunchAzimuth;
    elevation = mLaunchElevation;
    speed = mLaunchSpeed;
}

// Returns the first scalar in the flight model's auxiliary record.
float cBallActor::Unk8018CBA4()
{
    return mFlight->mUnkAB4.mRecord.mData.mUnk00;
}

// The per-step call before attachment handling has no work in this build.
void cBallActor::Unk8018D254()
{
}

// Updates placement and leaves the world matrix to be rebuilt on the next use.
void cBallActor::SetPosition(const COORD3& position)
{
    cSceneObject::SetPosition(position);
}

// Updates placement from three axes and invalidates the cached world matrix.
void cBallActor::SetPosition(float x, float y, float z)
{
    cSceneObject::SetPosition(x, y, z);
}

// Runs the ball update for scene mode 7 only.
void cBallActor::Unk8018E8C4()
{
    if (mScene->mMode == 7)
        Unk8018E4CC();
}

// Stores the integer supplied by the pitcher AI.
void cBallActor::SetUnk394(int value)
{
    mUnk394 = value;
}

// Returns the stored scalar read by batter and animation code.
float cBallActor::GetUnk41C()
{
    return mUnk41C;
}

// Queries the predicted path for a plane crossing and writes the point and time.
int cBallActor::FindPlaneCrossing(const GeomPlane& plane, COORD3& position, float& time)
{
    return mFlight->FindPlaneCrossing(plane, position, time);
}

// Clears the secondary state word on the ball reset path.
void cBallActor::ClearUnkBF8()
{
    mUnkBF8 = 0;
}

cBall::cBall() : cTunables(0x0F245603) {}

void cBall::Register()
{
    SetTag("bll");
    AddFloat("Fatigue", &Fatigue, "0.0,5.0,.01", "1.0");
    AddFloat("MinSpinRPM", &MinSpinRPM, "0,3000,0", "400");
    AddFloat("MaxSpinRPM", &MaxSpinRPM, "0,3000,0", "600");
}

cBall* cBall::Find(const char* name)
{
    return (cBall*)cTunablesList::Get()->Find(0x0F245603, name);
}

cTunables* cBall::Create()
{
    return new (gMainHeap) cBall;
}

cBallTunables::cBallTunables() : cTunables(0xDA319B21) {}

void cBallTunables::Register()
{
    SetTag("blt");
    AddFloat("MaxRPM", &MaxRPM, "0,3000,0", 0);
    AddFloat("MaxDistance", &MaxDistance, "0, 60, 0", 0);
    AddInt("MaxIterations", &MaxIterations, 0, 0);
    AddFloat("MinError", &MinError, "0, 100, 0", 0);
    AddFloat("mHighRangeThrowSpeed", &mHighRangeThrowSpeed, "0, 100, 0", 0);
    AddFloat("mLowRangeThrowSpeed", &mLowRangeThrowSpeed, "0, 100, 0", 0);
    AddFloat("MinThrowSpeed", &MinThrowSpeed, "0, 120, 0", 0);
    BeginGroup("Orientation");
    AddBool("Override", &Override, 0, 0);
    AddFloat("R", &R, "0,5,.05", 0);
    AddFloat("X", &X, "-1,1,.01", 0);
    AddFloat("Y", &Y, "-1,1,.01", 0);
    AddFloat("Z", &Z, "-1,1,.01", 0);
    EndGroup("Orientation");
}

cBallTunables* cBallTunables::Find(unsigned int nameHash)
{
    return (cBallTunables*)cTunablesList::Get()->Find(0xDA319B21, nameHash, 0);
}

cTunables* cBallTunables::Create()
{
    return new (gMainHeap) cBallTunables;
}

// The starting values depend on the kind carried by the flight state.
cBallFlightUnkRecord::cBallFlightUnkRecord(int kind) : mKind(kind)
{
    switch (kind) {
    case 1:
    case 2:
        mData.mUnk00 = -1.0f;
        break;
    case 3:
        mData.mUnk00 = -1.0f;
        mData.mUnk04 = gZeroCoord3;
        mData.mUnk10 = -1.0f;
        mData.mUnk14 = gZeroCoord3;
        mData.mUnk24 = 0;
        mData.mUnk20 = -1.0f;
        break;
    }
}

cBallState::cBallState() : mEntries(0)
{
}

cBallState::cBallState(cBallFlight* flight)
{
    Reset(flight);
}

void cBallState::Reset(cBallFlight* flight)
{
    mUnk24 = 0;
    mPose.mUnk1C = 3;
    mUnk28 = gZeroCoord3;
    mUnk34 = gZeroCoord3;
    mUnk40 = gZeroCoord3;
    mUnk4C = gZeroCoord3;
    mUnk58 = 0.0f;
    mUnk5C = 1.0f;
    mUnk64 = 0;
    mUnk68 = 0;
    mUnk6C = 0;
    mUnk60 = 0.0f;
    mEventCount = 0;
    mFlight = flight;
    mEntries = flight->mEntries;
    mUnk70 = 0;
}

// Finds the first entry at or after the requested time.
const cBallFlightEntry* cBallState::FindNextEvent(float time)
{
    const cBallFlightEntry* entries = mEntries;
    if (!entries)
        return 0;
    for (int i = 0; i < mEventCount; ++i) {
        if (time <= entries[i].mTime)
            return &entries[i];
    }
    return 0;
}

// The next timestamp matching the requested category, or -1 when none qualifies.
float cBallState::FindNextEventTime(float time, int kind)
{
    const cBallFlightEntry* entries = mEntries;
    if (!entries)
        return -1.0f;
    for (int i = 0; i < mEventCount; ++i) {
        if (time > entries[i].mTime)
            continue;
        if (entries[i].mKind == kind)
            return entries[i].mTime;
    }
    return -1.0f;
}

// Finds the latest chronological entry strictly before the requested time.
const cBallFlightEntry* cBallState::FindPreviousEvent(float time)
{
    const cBallFlightEntry* entries = mEntries;
    if (!entries)
        return 0;
    for (int i = mEventCount - 1; i >= 0; --i) {
        if (time > entries[i].mTime)
            return &entries[i];
    }
    return 0;
}

// The previous timestamp matching the requested category, or -1 when none qualifies.
float cBallState::FindPreviousEventTime(float time, int kind)
{
    const cBallFlightEntry* entries = mEntries;
    if (!entries)
        return -1.0f;
    for (int i = mEventCount - 1; i >= 0; --i) {
        if (time <= entries[i].mTime)
            continue;
        if (entries[i].mKind == kind)
            return entries[i].mTime;
    }
    return -1.0f;
}

cBallFlight::cBallFlight(cAnimActor* actor, int mode)
    : mActor(actor),
      mUnk28(mode ? 2.0f : 0.5f),
      mUnk2C(mode ? 12.25f : 2.5f),
      mUnk30(mode ? 13.0f : 3.5f),
      mUnk34(mode ? 2.0f : 0.5f),
      mUnk38(mode ? 6.0f : 2.75f),
      mUnk3C(mode ? 4.0f : 2.75f),
      mUnk58(this),
      mUnkA34(this),
      mUnkAB0(0),
      mUnkAF0(1)
{
    Reset();
}

cBallFlight::~cBallFlight()
{
    delete[] mUnkAB0;
    mUnkAB0 = 0;
}

void cBallFlight::Reset()
{
    cBallState& start = mUnkA34;
    mUnk48 = 0.0f;
    mUnk44 = 0.0f;
    mUnk50 = 0;
    mUnk54 = 0;
    mUnk58 = start;
    mUnk4C = 0;
    mUnkAB4 = cBallFlightUnkAB4(start.mUnk24);
}

void cBallFlight::SetStart(const COORD3& position, const COORD3& unk34, const COORD3& unk40,
                           const COORD3& unk4C, const cQuat& orientation, int unk24, float unk5C)
{
    mUnkA34.Reset(this);
    mUnkA34.mPose.SetPosition(position);
    mUnkA34.mPose.mOrientation = orientation;
    mUnkA34.mUnk40 = unk40;
    mUnkA34.OnSetUnk40();
    mUnkA34.mUnk4C = unk4C;
    mUnkA34.OnSetUnk4C();
    mUnkA34.mUnk24 = unk24;
    mUnkA34.mUnk28 = position;
    mUnkA34.mUnk34 = unk34;
    mUnkA34.mUnk5C = unk5C;
}

void cBallFlight::SelectUnkAF8(int index)
{
    for (int i = 0; i < 3; i++)
        mUnkAF8[i] = 0;
    index = index > 2 ? 2 : index < 0 ? 0 : index;
    mUnkAF8[index] = 1;
}

int cBallFlight::IsWithinLimit(float t)
{
    float d = mUnk48 - t;
    if (d <= mUnk2C && !mUnk58.mUnk70)
        return 1;
    return 0;
}

int cBallState::IsRunning()
{
    if (mUnk70)
        return 0;
    if (mPose.mUnk1C == 6 || mPose.mUnk1C == 2)
        mUnk70 = 1;
    return 1;
}

float LevelDistance(int level, float t)
{
    int i = level > 3 ? 3 : level < 0 ? 0 : level;
    const float maxT = 10.0f;
    float distance[4] = { 400.0f, 800.0f, 1200.0f, 1600.0f };
    float scale = t / maxT;
    scale = scale > 1.0f ? 1.0f : scale < 0.0f ? 0.0f : scale;
    return scale * distance[i];
}
