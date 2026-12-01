// pitcherai.cpp: the pitcher's AI (EA's /mvp2004/source/common/ai/pitcher/pitcherai.cpp).
// In progress: the functions are in EA's order, with the ones not yet written left out.
#include "common/ai/pitcher/pitcherai.h"
#include "common/ai/pitcher/pitcheraicpu.h"
#include <cmath>

// Made by the AI manager for the scene: builds the pitcher's state, then resets.
cPitcherAI::cPitcherAI(cAIManager* manager, cScene* scene)
{
    mState = new (0) cPitcherAIState(this, scene);
    mManager = manager;
    Reset();
}

cPitcherAI::~cPitcherAI()
{
    if (mState)
        delete mState;
}

// The AI manager's reset of all its AIs calls this.
void cPitcherAI::Restart()
{
    Reset();
}

COORD2 cPitcherAI::GetUnk28()
{
    return mState->mUnk28;
}

// Whether v (the state's +0x28 vector when v is 0) is within range of zero on both axes.
bool cPitcherAI::IsWithin(const COORD2* v, float range)
{
    COORD2 p;
    if (v)
        p = *v;
    else
        p = mState->mUnk28;
    return abs(p.x) <= range && abs(p.y) <= range;
}

// Whether v is beyond 0.8 either way on some axis but still within 1 on both.
bool cPitcherAI::IsOnEdge(const COORD2* v)
{
    return (v->x < -0.8f || v->y < -0.8f || v->x > 0.8f || v->y > 0.8f) && IsWithin(v, 1.0f);
}

// Whether a and b are both on the edge and no more than 1 apart.
bool cPitcherAI::AreCloseOnEdge(const COORD2* a, const COORD2* b)
{
    const float range = 1.0f;
    if (!IsOnEdge(a) || !IsOnEdge(b))
        return false;
    float distance = Sqrt((a->x - b->x) * (a->x - b->x) + (a->y - b->y) * (a->y - b->y));
    return distance <= range;
}

// Whether the pitch's accuracy is 0.75 or more either way.
bool cPitcherAI::IsExtremeAccuracy()
{
    return abs(mState->GetAccuracy()) >= 0.75f;
}

int cPitcherAI::GetUnk430()
{
    return mState->mUnk430;
}

void cPitcherAI::SetUnk60(int value)
{
    mUnk60 = value;
}

// Builds the state's members, finds the pitcher's tuning record, then resets.
cPitcherAIState::cPitcherAIState(cPitcherAI* ai, cScene* scene)
    : mScene(scene), mAI(ai), mUnk38(this), mUnk440(this, ai, scene), mUnk734(scene), mTunables(0)
{
    mTunables = cPitcherTunables::Get();
    Reset();
}

// Zeroes the state's three vectors and six of its other values; Reset and other pitcherai.cpp
// code call it.
void cPitcherAIState::Clear()
{
    mUnk20 = gZeroCoord2;
    mUnk28 = gZeroCoord2;
    mUnk30 = gZeroCoord2;
    mUnkC = 0;
    mUnk10 = 0.0f;
    mAccuracy = 0.0f;
    mUnk1C = 0;
    mUnk430 = 0;
    mUnk434 = 0;
}

// Called by the constructor and the AI's own reset.
void cPitcherAIState::Reset()
{
    mUnk18 = 0;
    SetUnk8(0);
    Clear();
    mCountdown.Clear();
    mUnk440.Reset();
}

void cPitcherAIState::SetUnk8(int value)
{
    mUnk8 = value;
}

// The pitch's accuracy (see cPitcherAIState::GetAccuracy); batter code reads it.
float cPitcherAI::GetAccuracy()
{
    return mState->GetAccuracy();
}
