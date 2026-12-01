// pitcherai.cpp: the pitcher's AI (EA's /mvp2004/source/common/ai/pitcher/pitcherai.cpp).
// In progress: the functions are in EA's order, with the ones not yet written left out.
#include "common/ai/pitcher/pitcherai.h"
#include "common/ai/pitcher/pitcheraicpu.h"
#include "common/ai/scenes/scene.h"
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

// The pitch's target; the batter and other AIs read it.
COORD2 cPitcherAI::GetTarget()
{
    return mState->mTarget;
}

// Whether v (the pitch's target when v is 0) is within range of zero on both axes.
bool cPitcherAI::IsWithin(const COORD2* v, float range)
{
    COORD2 p;
    if (v)
        p = *v;
    else
        p = mState->mTarget;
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

// With the accuracy not extreme, whether neither the aim nor the target is within 1 and the
// meter's accuracy is good.
bool cPitcherAI::IsGoodAimOutTargetOut()
{
    COORD2 aim = GetAim();
    COORD2 target = GetPitchTarget();
    return IsExtremeAccuracy() == false && IsWithin(&aim, 1.0f) == false
        && IsWithin(&target, 1.0f) == false && GetScene()->mPitchMeter->IsGoodAccuracy() == true;
}

// With the accuracy not extreme, whether the aim is within 1 and the target is not.
bool cPitcherAI::IsAimInTargetOut()
{
    COORD2 aim = GetAim();
    COORD2 target = GetPitchTarget();
    return IsExtremeAccuracy() == false && IsWithin(&aim, 1.0f) == true
        && IsWithin(&target, 1.0f) == false;
}

// With the accuracy not extreme, whether the aim is on the edge and the target is not within 1.
bool cPitcherAI::IsAimOnEdgeTargetOut()
{
    COORD2 aim = GetAim();
    COORD2 target = GetPitchTarget();
    return IsExtremeAccuracy() == false && IsOnEdge(&aim) == true
        && IsWithin(&target, 1.0f) == false;
}

// With the accuracy extreme, whether the target is not within 1.
bool cPitcherAI::IsExtremeTargetOut()
{
    COORD2 target = GetPitchTarget();
    return IsExtremeAccuracy() == true
        && IsWithin(&target, 1.0f) == false;
}

// With the accuracy not extreme, whether the aim and the target are both within 1 and the meter's
// accuracy is good.
bool cPitcherAI::IsGoodAimInTargetIn()
{
    COORD2 aim = GetAim();
    COORD2 target = GetPitchTarget();
    return IsExtremeAccuracy() == false && IsWithin(&aim, 1.0f) == true
        && IsWithin(&target, 1.0f) == true && GetScene()->mPitchMeter->IsGoodAccuracy() == true;
}

// With the accuracy not extreme, whether the aim is not within 1 but the target is.
bool cPitcherAI::IsAimOutTargetIn()
{
    COORD2 aim = GetAim();
    COORD2 target = GetPitchTarget();
    return IsExtremeAccuracy() == false && IsWithin(&aim, 1.0f) == false
        && IsWithin(&target, 1.0f) == true;
}

// With the accuracy not extreme, whether the aim and target are close on the edge and the
// target is within 1.
bool cPitcherAI::IsCloseOnEdgeTargetIn()
{
    COORD2 aim = GetAim();
    COORD2 target = GetPitchTarget();
    return IsExtremeAccuracy() == false && AreCloseOnEdge(&aim, &target) == true
        && IsWithin(&target, 1.0f) == true;
}

// With the accuracy extreme, whether the target is within 1.
bool cPitcherAI::IsExtremeTargetIn()
{
    COORD2 target = GetPitchTarget();
    return IsExtremeAccuracy() == true
        && IsWithin(&target, 1.0f) == true;
}

// Whether the meter's accuracy is not good.
bool cPitcherAI::IsNotGoodAccuracy()
{
    return GetScene()->mPitchMeter->IsGoodAccuracy() == false;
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
    mTarget = gZeroCoord2;
    mAim = gZeroCoord2;
    mUnkC = 0;
    mEffectiveness = 0.0f;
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

int cPitcherAI::GetUnk18()
{
    return mState->mUnk18;
}

void cPitcherAI::SetUnk18()
{
    mState->mUnk18 = 1;
}

void cPitcherAI::ClearUnk18()
{
    mState->mUnk18 = 0;
}

// The pitch's target again: the same read as GetTarget, which the pitch checks use.
COORD2 cPitcherAI::GetPitchTarget()
{
    return mState->mTarget;
}

COORD2 cPitcherAI::GetUnk20()
{
    return mState->mUnk20;
}

// The state's mAim, which the pitch checks compare with the target.
COORD2 cPitcherAI::GetAim()
{
    return mState->mAim;
}

int cPitcherAI::GetUnk8()
{
    return mState->mUnk8;
}

// The pitch's accuracy (see cPitcherAIState::GetAccuracy); batter code reads it.
float cPitcherAI::GetAccuracy()
{
    return mState->GetAccuracy();
}

// The pitch's effectiveness (see cPitcherAIState::GetEffectiveness); the batter reads it.
float cPitcherAI::GetEffectiveness()
{
    return mState->GetEffectiveness();
}

int cPitcherAI::GetUnkC()
{
    return mState->mUnkC;
}

int cPitcherAI::GetUnk4C(int unused, int index)
{
    return mUnk4C[index];
}

// The index of value among the mUnk48 entries in use, or -1.
int cPitcherAI::FindUnk4C(int unused, int value)
{
    for (int i = 0; i < mUnk48; i++) {
        if (mUnk4C[i] == value)
            return i;
    }
    return -1;
}

cScene* cPitcherAI::GetScene()
{
    return mState->mScene;
}
