// ball.cpp: the baseball: its flight, bounces and spin (EA's C:/mvp2004/source/common/ai/physics/ball.cpp).
// Only its tuning records are written so far.
#include "common/ai/physics/ball.h"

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
    mUnk74 = 0;
    mFlight = flight;
    mEntries = flight->mEntries;
    mUnk70 = 0;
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
    int i;
    for (i = 0; i < 3; i++)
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
