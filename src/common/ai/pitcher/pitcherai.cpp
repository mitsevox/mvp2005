// pitcherai.cpp: the pitcher's AI (EA's /mvp2004/source/common/ai/pitcher/pitcherai.cpp).
// In progress: the functions are in EA's order, with the ones not yet written left out.
#include "common/ai/pitcher/pitcherai.h"
#include "common/ai/pitcher/pitcheraicpu.h"
#include "common/ai/scenes/scene.h"
#include "common/ai/physics/ball.h"
#include "common/ai/player/player.h"
#include <cmath>
#include <stdlib.h>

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

// Clears the active delivery before the pitcher enters a new scene or restarts.
void cPitcherAI::Reset()
{
    DeliveryInput& delivery = mDelivery;
    mDeliveryCount = 0;
    delivery.Reset();
    delivery.mPitchCount = 0;
    // Only the first slot is cleared here. The count hides the rest until the list is rebuilt.
    for (int i = 0; i < 5; ++i)
        delivery.mPitches[0] = 0;
    mState->Reset();
    mUnk80 = 0;
    mUnk78 = 0;
    mUnk6C = -1.0f;
    mUnk7C = 0;
    mUnk64 = 0;
    mUnk70 = 0;
    mUnk74 = 0;
    mUnk60 = 0;
}

// The AI manager's reset of all its AIs calls this.
void cPitcherAI::Restart()
{
    Reset();
}

// Resets the incoming pitcher's state and notifies the roster after the change.
void cPitcherAI::OnRosterChange(int side, cPlayer* incoming, cPlayer* outgoing)
{
    mState->OnPitcherSubstitution(side, incoming, outgoing);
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

// Sorts the strongest pitch entries first when the CPU builds its pitch table.
int ComparePitchSelectionScores(const void* lhs, const void* rhs)
{
    const cPitcherAIUnk38::PitchEntry* first = (const cPitcherAIUnk38::PitchEntry*)lhs;
    const cPitcherAIUnk38::PitchEntry* second = (const cPitcherAIUnk38::PitchEntry*)rhs;
    float difference = first->GetSelectionScore() - second->GetSelectionScore();
    if (difference > 0.0f)
        return -1;
    return difference < 0.0f;
}

// Ranks all five table slots before the CPU chooses from the weighted pitch groups.
void cPitcherAIUnk38::PitchTable::SortBySelectionScore()
{
    qsort(mEntries, 5, sizeof(mEntries[0]), ComparePitchSelectionScores);
}

// Restores the defaults for one side's pitch choices and weighted selection lists.
void cPitcherAIUnk38::PitchTable::Reset(cPitcherAIState* state)
{
    mState = state;
    mPitchCount = 0;
    mGroup2Count = 0;
    mGroup1Count = 0;
    for (int i = 0; i < 5; ++i) {
        PitchEntry& entry = mEntries[i];
        entry.mSide = 2;
        entry.mPitch = 0;
        entry.mWeightIndex = 1;
        entry.mUnk1C = -1;
        entry.mBaseScore = 0.0f;
        entry.mUnk8 = 0.0f;
        entry.mUnk10 = 0.0f;
        entry.mUnkC = 0.0f;
        entry.mUnk4 = 0.0f;
        entry.mLateScore = 1.0f;

        mCloseScores[i].mIndex = -1;
        mGroup2[i].mIndex = -1;
        mGroup1[i].mIndex = -1;
        mAll[i].mIndex = -1;
        mGroup2[i].mWeight = -1.0f;
        mCloseScores[i].mWeight = -1.0f;
        mGroup1[i].mWeight = -1.0f;
        mAll[i].mWeight = -1.0f;
        mGroup2[i].mUnk8 = 0.0f;
        mCloseScores[i].mUnk8 = 0.0f;
        mGroup1[i].mUnk8 = 0.0f;
        mAll[i].mUnk8 = 0.0f;
    }
}

// Starts with two empty pitch tables tagged with the current scene.
cPitcherAIUnk38::cPitcherAIUnk38(cPitcherAIState* state)
{
    mState = state;
    SetState(state, 0);
    SetState(state, 1);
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

// Collects non-code-3 choices whose scores are no more than 0.1 below the leading pitch.
void cPitcherAIUnk38::PitchTable::FindCloseScores()
{
    mCloseScoreCount = 0;
    float leadingScore = mEntries[0].GetSelectionScore();
    mUnk1EC = 0.0f;
    mCloseScoreCount = 0;
    for (int i = 0; i < mPitchCount; ++i) {
        if (mEntries[i].mPitch != 3) {
            const float threshold = 0.1f;
            if (leadingScore - mEntries[i].GetSelectionScore() <= threshold) {
                mCloseScores[mCloseScoreCount].mIndex = i;
                ++mCloseScoreCount;
            }
        }
    }
}

// Collects pitches outside the shared pitch group and totals their selection scores.
void cPitcherAIUnk38::PitchTable::BuildOtherPitchGroup()
{
    mGroup2Score = 0.0f;
    mGroup2Count = 0;
    int index = 0;
    for (; index < mPitchCount; ++index) {
        PitchEntry entry = mEntries[index];
        if (!Unk8018AA44(entry.mPitch)) {
            mGroup2Score += entry.GetSelectionScore();
            mGroup2[mGroup2Count].mIndex = index;
            mGroup2[mGroup2Count].mWeight = 0.0f;
            ++mGroup2Count;
        }
    }
    for (; index < 5; ++index) {
        mGroup2[index].mIndex = index;
        mGroup2[index].mWeight = 0.0f;
    }
}

// Collects pitches in the shared pitch group and totals their selection scores.
void cPitcherAIUnk38::PitchTable::BuildPitchGroup()
{
    mGroup1Score = 0.0f;
    mGroup1Count = 0;
    int index = 0;
    for (; index < mPitchCount; ++index) {
        PitchEntry entry = mEntries[index];
        if (Unk8018AA44(entry.mPitch)) {
            mGroup1Score += entry.GetSelectionScore();
            mGroup1[mGroup1Count].mIndex = index;
            mGroup1[mGroup1Count].mWeight = 0.0f;
            ++mGroup1Count;
        }
    }
    for (; index < 5; ++index) {
        mGroup1[index].mIndex = -1;
        mGroup1[index].mWeight = 0.0f;
    }
}

// Updates the side's selection totals after adding a pitch to its repertoire.
void cPitcherAIUnk38::AppendPitchAndRefreshScores(int side, PitchEntry entry)
{
    PitchEntry added = entry;
    mTables[side].AppendPitch(&added);
    mTables[side].mSelectionScoreSum += entry.GetSelectionScore();

    mTables[side].mAverageUnkC = 0.0f;
    mTables[side].mAverageSelectionScore = 0.0f;
    for (int index = 0; index < mTables[side].mPitchCount; ++index) {
        mTables[side].mAverageUnkC += mTables[side].mEntries[index].mUnkC;
        mTables[side].mAverageSelectionScore += mTables[side].mEntries[index].GetSelectionScore();
    }
    mTables[side].mAverageUnkC /= mTables[side].mPitchCount;
    mTables[side].mAverageSelectionScore /= mTables[side].mPitchCount;
    if (mTables[side].mAverageUnkC < 50.0f)
        mTables[side].mAverageUnkC = 50.0f;
    if (mTables[side].mAverageSelectionScore < 0.0f)
        mTables[side].mAverageSelectionScore = 0.0f;
}

// Maps an assigned pitch rating onto the two tuning endpoints.
float GetPitchRatingScale(float rating)
{
    if ((int)rating == 0)
        return 0.0f;

    float ratio = PitchRangePosition(1.0f, rating, 7.0f);
    ratio = ratio > 1.0f ? 1.0f : ratio < 0.0f ? 0.0f : ratio;

    float scale = InterpolatePitchValue(gPitchRatingScaleAtOne, ratio, gPitchRatingScaleAtSeven);
    return scale;
}

// Seeds the two standard pitches when the player has no individual pitch profile.
void cPitcherAIState::BuildDefaultPitchRepertoire(cPlayer* pitcher)
{
    int side = pitcher->mInt708;
    cPitcherAIUnk38::PitchEntry entry;
    entry.mUnkC = 82.0f;
    entry.mEventWord = 0;
    entry.mPitch = 15;
    entry.mUnk4 = 0.01f;
    entry.mUnk8 = 0.01f;
    entry.mSide = pitcher->mInt708;
    entry.mBaseScore = 0.01f;
    entry.mLateScore = 0.0f;
    entry.mUnk10 = GetPitchRatingScale(0.0f);
    mUnk38.AppendPitchAndRefreshScores(side, entry);

    entry.mPitch = 1;
    entry.mUnkC = 75.0f;
    entry.mEventWord = 1;
    mUnk38.AppendPitchAndRefreshScores(side, entry);
}

// Allows the assigned controller to adjust the pitcher's current aim.
int cPitcherAIState::UpdateMeterAim()
{
    int controller = mScene->GetControllerSlot(4);
    if (controller != -1) {
        cPitchMeter* meter = mScene->mPitchMeter;
        if (meter) {
            COORD2 previous = mUnk20;
            meter->UpdateAim(controller, &mUnk20, &previous);
        }
    }
    return 1;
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

// The active delivery takes its accuracy and effectiveness from the meter input.
void cPitcherAIState::UpdateDeliveryMeter()
{
    int controller = mScene->GetControllerSlot(4);
    cPitchMeter* meter = mScene->mPitchMeter;
    if (mUnk18) {
        cPitcherAI::DeliveryInput& input = mAI->mDelivery;
        if (controller != -1)
            fn_802FAD5C(meter, controller, &input);
        mAccuracy = input.mAccuracy;
        mEffectiveness = input.mEffectiveness;
    }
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

// Restarts the pitching state and restores the substitute's counters for two saved roster states.
void cPitcherAIState::OnPitcherSubstitution(int side, cPlayer* incoming, cPlayer* outgoing)
{
    mUnk18 = 0;
    SetUnk8(0);
    RefreshPitcher(side, false);
    int rosterStatus = fn_80097148(&mScene->mUnk6F8->mRoster->mTeams[side],
                                  (unsigned char)outgoing->mByte70C);
    if (rosterStatus == 1 || rosterStatus == 3) {
        cPlayerPitcher& pitching = *incoming;
        fn_802531FC(&pitching);
        pitching.mFlag44_2 = 1;
    }
}

// Returns the two pitch tables kept in the state.
cPitcherAIUnk38* cPitcherAI::GetPitchTables()
{
    return &mState->mUnk38;
}

// Supplies the CPU's effectiveness for the mode-7 delivery path.
void cPitcherAI::SetSelectionEffectiveness(float value)
{
    mState->SetSelectionEffectiveness(value);
}

// Gives the batter four seconds to accept the transition before pitching can proceed.
bool cPitcherAI::IsBatterTransitionReady()
{
    const float wait = 4.0f;
    bool ready = mManager->mUnk3A4->Unk801C3E68();
    float now = GetScene()->mFrameCount * (1.0f / 60.0f);
    if (!ready && now - mUnk6C > wait)
        ready = true;
    return ready;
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
        mDelivery.mDeliveryReady = 1;
        mState->Unk802349E8();
    } else {
        mState->UpdateDeliveryMeter();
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
        mDelivery.mDeliveryReady = 1;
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

// Pauses the on-field pitcher's poses in scene mode 2.
void cPitcherAI::DisablePitcherModelPoseInMode2()
{
    if (GetScene()->mMode == 2) {
        cPlayer* pitcher = GetScene()->GetPlayer(kSlotPitcher);
        if (pitcher)
            pitcher->SetModelNoPose(1);
    }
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
    mDelivery.mDeliveryReady = 0;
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

// Rearms the pitch clock once per lead-off event using the delay for this controller pairing.
void cPitcherAI::OnRunnerIncreasesLead()
{
    if (mUnk64 == 0) {
        if (mDelivery.mUnk0 == 0 && mDelivery.mUnk20 == 0 && mDelivery.mUnk2C == 0
            && mDelivery.mUnk30 == 0) {
            cPitcherTunables* tunables = mState->mTunables;
            int pitcher = GetScene()->GetControllerSlot(4);
            int batter = GetScene()->GetControllerSlot(3);
            int pairing;
            if (pitcher == -1)
                pairing = batter != -1 ? 1 : 0;
            else
                pairing = batter == -1 ? 2 : 3;
            mState->mCountdown.Start(tunables->RunnerIncreasesLead[pairing]);
        }
        mUnk64 = 1;
    }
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

// Supplies the batter with the unweighted score for the incoming pitch.
float cPitcherAI::GetBasePitchScore(int side, int pitch)
{
    cPitcherAIUnk38::PitchEntry entry;
    mState->mUnk38.FindPitchEntry(side, pitch, &entry);
    return entry.mBaseScore;
}

int cPitcherAI::GetUnkC()
{
    return mState->mUnkC;
}

int cPitcherAI::GetUnk4C(int unused, int index)
{
    return mDelivery.mPitches[index];
}

// The index of a pitch in the current selection, or -1 if it is unavailable.
int cPitcherAI::FindUnk4C(int unused, int value)
{
    for (int i = 0; i < mDelivery.mPitchCount; i++) {
        if (mDelivery.mPitches[i] == value)
            return i;
    }
    return -1;
}

// Supplies the release event with the value stored for this team's pitch.
int cPitcherAI::GetPitchEventWord(int side, int pitch)
{
    cPitcherAIUnk38::PitchEntry entry;
    mState->mUnk38.FindPitchEntry(side, pitch, &entry);
    return entry.mEventWord;
}

// Forwards the speed of a ball that hit the pitcher, and the spot it hit, to the injury check.
void cPitcherAI::Unk80235EDC(float speed, int spot)
{
    mState->mUnk734.RollPitchInjury(speed, spot);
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

// Orders each available pitch once in the order used by the pitch selector, then fills with zero.
void cPitcherAI::OrderPitchList(int* ordered, const int* pitches)
{
    const int pitchOrder[16] = {15, 8, 9, 2, 6, 1, 5, 7, 3, 4, 10, 11, 12, 13, 14, 0};
    int available[16];
    for (int i = 0; i < 16; ++i)
        available[i] = 0;
    for (int i = 0; i < 5; ++i)
        available[*pitches++] = 1;

    int i = 0;
    int count = 0;
    for (; i < 16 && count < 5; ++i) {
        int pitch = pitchOrder[i];
        if (available[pitch]) {
            ordered[count] = pitch;
            ++count;
        }
    }
    for (; count < 5; ++count)
        ordered[count] = 0;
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

// Rolls for the active pitcher being hurt by a ball hit back at them.
void cPitcherAIUnk734::RollPitchInjury(float speed, int spot)
{
    cPlayer* pitcher = mScene->GetLineupPlayer(4, 0);
    pitcher->RollComebackerInjury(speed, spot);
}

// The pitcher's stamina chooses which injury roll is used.
void cPitcherAIUnk734::CheckPitcherStaminaInjury(float threshold)
{
    cPlayer* pitcher = mScene->GetLineupPlayer(4, 0);
    if (pitcher->GetEffectiveStamina() < threshold)
        pitcher->RollPitcherStaminaInjury();
    else
        pitcher->RollPitcherThrowInjury();
}
