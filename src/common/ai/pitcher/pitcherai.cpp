// pitcherai.cpp: the pitcher's AI (EA's /mvp2004/source/common/ai/pitcher/pitcherai.cpp).
// In progress: the functions are in EA's order, with the ones not yet written left out.
#include "common/ai/pitcher/pitcherai.h"
#include "common/ai/pitcher/pitcheraicpu.h"
#include "common/ai/scenes/scene.h"
#include "common/ai/physics/ball.h"
#include "common/ai/player/player.h"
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

// Resets the incoming pitcher's state and notifies the roster after the change.
void cPitcherAI::OnRosterChange(int side, cPlayer* incoming, cPlayer* outgoing)
{
    mState->Unk8023262C(side, incoming, outgoing);
    NotifyRosterPitchers(3, 1, 1);
}

// Refreshes the selected side outside the regular AI update.
void cPitcherAI::RefreshPitcher(int side)
{
    mState->RefreshPitcher(side, false);
}

// For the pitching debug display, convert the remaining countdown frames to seconds.
float cPitcherAI::GetCountdownSeconds()
{
    return mState->mCountdown.mCount * (1.0f / 60.0f);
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

// Appends the complete pitch record to the side's current selection.
void cPitcherAIUnk38::PitchTable::AppendPitch(const PitchEntry* entry)
{
    mEntries[mPitchCount] = *entry;
    ++mPitchCount;
}

// Resets the selected side's table and keeps the new state and its scene.
void cPitcherAIUnk38::SetState(cPitcherAIState* state, int side)
{
    if (mState != 0)
        mScene = state->mScene;
    else
        mScene = 0;
    mTables[side].Reset(state);
    mState = state;
}

// Gets the number of pitch records the table exposes for this side.
int cPitcherAIUnk38::GetPitchCount(int side)
{
    return mTables[side].mPitchCount;
}

// An empty hook called after the table is rebuilt at 0x8022F328.
void cPitcherAIUnk38::PitchTable::FinishUpdate()
{
}

// An empty hook called after the regular refresh at 0x80231D0C.
void cPitcherAIUnk38::PitchTable::FinishRefresh()
{
}

// Calls the refresh hook on the selected side's table.
void cPitcherAIUnk38::FinishRefresh(int side)
{
    mTables[side].FinishRefresh();
}

// Updates the selected side's table after refreshing the player's pitching profile.
void cPitcherAIUnk38::Update(int side)
{
    mTables[side].Update();
}

// Rebuilds the selected side's pitch table, preserving the side argument to the rebuild.
void cPitcherAIUnk38::Refresh(int side)
{
    mTables[side].Refresh(side);
}

// Supplies the scene's saved direction for the pitching animation.
COORD3 cPitcherAIState::GetPitchDirection()
{
    COORD3 direction = gPitchDirection;
    return direction;
}

// The CPU picks an aim for an unassigned controller once the pitch is ready.
void cPitcherAIState::PrepareCPUPitch()
{
    if (mScene->GetControllerSlot(4) != -1 || mUnk430 != 0 || mUnk434 != 0 || mUnk440.mUnk0 != 0)
        return;

    if (mScene->mMode == 8) {
        mUnk440.Unk80238ECC(&mUnk20, &mUnkC);
    } else {
        mUnk440.Unk80239AE0(&mUnkC);
        mUnk440.Unk80239040(&mUnk20);
    }
    mAim = mUnk20;
    mUnk440.Unk8023A6C8(mUnkC);
    mUnk440.mUnk0 = 1;
}

// Leaves the selected location eligible for this pitch.
bool cPitcherAIState::AllowsPitchLocation(const COORD2*)
{
    return true;
}

// Returns the scene's ball.
cBallActor* cPitcherAIState::GetBall()
{
    return mScene->mBall;
}

// Checks the state's +0x1C value before advancing state 2.
bool cPitcherAIState::IsUnk1COne()
{
    return mUnk1C == 1;
}

// Returns the two pitch tables kept in the state.
cPitcherAIUnk38* cPitcherAI::GetPitchTables()
{
    return &mState->mUnk38;
}

// Reports zero in the manager diagnostic record.
int cPitcherAI::Unk80234E44()
{
    return 0;
}

// Advances to state 3 after delivery is marked ready, otherwise continues state 2.
void cPitcherAI::UpdateState2()
{
    if (mState->IsUnk1COne()) {
        mState->SetUnk8(3);
        mUnk80 = 0;
        mUnk44 = 1;
        mState->Unk802349E8();
    } else {
        mState->Unk8023246C();
    }
}

// The state dispatcher has no per-frame work for state 3.
void cPitcherAI::UpdateState3()
{
}

// Sets the +0x44 flag on the AI manager's event 0x3D.
void cPitcherAI::HandleEvent(int event)
{
    if (event == 0x3D)
        mUnk44 = 1;
}

// Clears the state's +0x8 value and refreshes both sides.
void cPitcherAI::Update()
{
    mState->SetUnk8(0);
    mState->RefreshPitcher(0, true);
    mState->RefreshPitcher(1, true);
}

// Rebuilds the selectable pitch codes for the next encounter.
void cPitcherAI::ResetPitchList()
{
    mState->SetUnk8(0);
    Unk80235FB4();
}

// Lets the CPU pitch selection reset its state for the next play.
void cPitcherAI::Unk8023533C()
{
    mState->mUnk440.Unk8023A7F4();
}

// Resets the pitcher's +0x8 state value through its setter.
void cPitcherAI::ClearUnk8()
{
    mState->SetUnk8(0);
}

// Starts the delay before the next pitch and clears the previous delivery state.
void cPitcherAI::StartPitchCountdown()
{
    if (mState->mUnk8 == 2)
        ClearUnk18();

    if (mUnk80 == 0)
        mUnk6C = -1.0f;

    mState->SetUnk8(0);
    mUnk78 = 0;
    mUnk64 = 0;
    mUnk44 = 0;
    float seconds = Unk802354AC();
    mState->mCountdown.Start(seconds);
    mState->mUnk440.GetUnkZero();
}

// Moves the pitcher into state 3 and marks the shared event pending.
void cPitcherAI::OnEvent8017B4A0(int)
{
    mState->SetUnk8(3);
    cAIManagerUnk8& event = mManager->mUnk8;
    event.mUnk10 = 0;
    event.mUnkC = 1;
    SetUnk60(1);
    mUnk80 = 1;
}

// Updates the released pitch and records one more delivery for the pitcher.
void cPitcherAI::OnReleasePitch(const COORD3&)
{
    mState->Unk80233444();
    ++mDeliveryCount;
    NotifyRosterPitchers(1, 0, 0);
}

// Updates the pitching counters of both rosters in the live scene.
void cPitcherAI::NotifyRosterPitchers(int amount, int value, int skipCurrent)
{
    cScene* scene = GetScene();
    if (scene->mMode != 0)
        return;

    for (int side = 0; side < 2; ++side) {
        cPlayer* current = 0;
        if (skipCurrent)
            current = GetScene()->GetLineupPlayer(side, 0);

        int count = scene->GetRosterCount(side);
        for (int index = 0; index < count; ++index) {
            cPlayer* player = scene->GetRosterPlayer(side, index);
            if (current != player)
                player->Unk80253244(amount, value);
        }
    }
}

// Marks the shared event while setting the pitcher's event flag.
void cPitcherAI::OnEvent8017B6C0(int, int)
{
    cAIManagerUnk8& event = mManager->mUnk8;
    event.mUnkC = 1;
    event.mUnk10 = 0;
    SetUnk60(1);
}

// Marks the shared event and clears the ball actor's pitch scalar.
void cPitcherAI::Unk8023590C()
{
    cAIManagerUnk8& event = mManager->mUnk8;
    event.mUnkC = 1;
    event.mUnk10 = 0;
    SetUnk60(1);
    GetScene()->mBall->SetUnk4B0(0.0f);
}

// Clears the state's two values at +0xC and +0x18.
void cPitcherAI::ClearUnkCAndUnk18()
{
    mState->mUnkC = 0;
    mState->mUnk18 = 0;
}

// Rearms the delay while the pitcher is still in either of its preparation states.
void cPitcherAI::RearmPitchCountdown()
{
    int state = GetUnk8();
    if (state <= 1) {
        if (state >= 0) {
            cPitcherAIState* pitching = mState;
            pitching->mCountdown.Start(Unk802354AC());
        }
    }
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

// The pitch direction the fielding AI uses for its animation.
COORD3 cPitcherAI::GetPitchDirection()
{
    return mState->GetPitchDirection();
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

// Passes the ball event's time and value to the scene-based pitcher helper.
void cPitcherAI::Unk80235EDC(float time, int value)
{
    mState->mUnk734.Unk802361F8(time, value);
}

// Advances the reserve pitchers' counters at this roster event.
void cPitcherAI::Unk80235F7C()
{
    NotifyRosterPitchers(5, 1, 1);
}

cScene* cPitcherAI::GetScene()
{
    return mState->mScene;
}

// Keeps the scene for the queries at 0x802361F8 and 0x80236240.
cPitcherAIUnk734::cPitcherAIUnk734(cScene* scene) : mScene(scene)
{
    Reset();
}

// The constructor's reset hook is empty.
void cPitcherAIUnk734::Reset()
{
}
