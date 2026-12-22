// pitcherai.cpp: the pitcher's AI (EA's /mvp2004/source/common/ai/pitcher/pitcherai.cpp).
// In progress: the functions are in EA's order, with the ones not yet written left out.
#include "common/ai/general/gameplayheaders.h"
#include "common/ai/pitcher/pitcherai.h"
#include "common/ai/pitcher/pitcheraicpu.h"
#include "common/ai/pitcher/pitcheraiprivate.h"
#include "common/ai/fielder/fielderai.h"
#include "common/ai/general/gameevent.h"
#include "common/ai/scenes/scene.h"
#include "common/ai/physics/ball.h"
#include "common/ai/player/player.h"
#include "common/ai/runner/runnerai.h"
#include "common/animation/actiongoal2.h"
#include "common/animation/animationevent.h"
#include <cmath>
#include <math.h>
#include <stdlib.h>
#include <string.h>

// A debug check of the pitcher's own numbers. The release build works out the condition and drops the
// result.
#define PITCH_CHECK(cond) ((void)(cond))

// Starts a play without a pitch and tells every AI.
extern "C" void fn_8017B6C0(cAIManager* manager, int, int);
// Moves a player straight to a point and a heading.
extern "C" void fn_80299B98(cPlayer* player, const COORD3* position, const float* heading);
// Scores a pitch against the pitches a side has thrown.
extern "C" float fn_8008942C(cPitchHistory* history, int side, int pitch, float*, float*, float score);
// Reads how long an action's animation takes. Returns whether it is known.
extern "C" int fn_8028B068(cMovementRequest* goal, float* time);
// One of a side's game options as a value from 0 to 1.
extern "C" float fn_80087ABC(cGameSettings* settings, int selector, int side);
// Tells the scene which three pitchers of a side are in use.
extern "C" void fn_801A6C1C(cScene* scene, cInGameTeam* team, int side, int pitcher, int first, int second);
extern "C" void InstallOwnedAction(cPlayerAction* action);
extern "C" void ReturnOwnedActionChain(cPlayerAction* action);
// Scores a pitch from its ratings.
extern "C" float fn_8008A9DC(int pitch, float unk4, float, float unk8, float speed);
// By pitch code: scales how fast the pitch spins.
extern float gPitchSpinScales[16];
// The unit vectors along x, y and z.
extern const COORD3 gUnitX;
extern const COORD3 gUnitY;
extern const COORD3 gUnitZ;
// Sends the ball to a target.
extern "C" void fn_801896E8(cBallActor* ball, const COORD3* release, const COORD2* target, const COORD3* spin, float speed, float speedFactor);
// Whether something holds the next pitch up.
extern "C" int fn_801A37D8(cScene* scene);
void RotateVectorByQuaternion(const cQuat& rotation, COORD3& vector);

float GetPitchSpeedFactor(float speed, int difficulty, cScene* scene, int side);

// Stops the pitcher's update while set.
extern int lbl_8061EDCC;
// Scales every pitch's speed.
extern float lbl_8062080C;

// By side: how many pitches its pitcher has thrown, read when the pitch countdown starts again.
int gPitchSelectionPitchCounts[2] = {0, 0};
// The ends GetPitchRatingScale moves between, for a rating of 1 and of 7.
float gPitchRatingScaleAtOne = 300.0f;
float gPitchRatingScaleAtSeven = 60.0f;
// What the pitcher's form today does to a pitch's break and to its control, by ePitchForm.
float gMovementByForm[3] = {0.9f, 0.95f, 1.0f};
float gControlByForm[3] = {0.9f, 0.95f, 1.0f};
// How much of the accuracy a missed pitch moves by.
float gMissErrorScale = 0.5f;
// In turns a minute: the spin a pitch's break is worked out around.
float gBreakBaseSpin = 100.0f;
// In turns a minute: the spin left on a pitch thrown with no effectiveness.
float gIneffectiveSpin = 100.0f;
// The countdowns that start a pitch in the pitching and the batting mini-game, in seconds.
float gPitchingMiniGameDelay = 0.6f;
float gBattingMiniGameDelay = 1.2f;
// Nothing in the game reads these two.
float gUnk8061D18C = 0.07f;
float gUnk8061D190 = 0.91f;

// The stock pitches used when the mode does not read the pitcher's own.
static cPitcherAIUnk38::PitchEntry gDefaultPitches[3] = {
    cPitcherAIUnk38::PitchEntry(15, 0.5f, 1.0f, 98.0f, 0.0f, 0.0f),
    cPitcherAIUnk38::PitchEntry(1, 0.5f, 1.0f, 76.0f, 0.0f, 0.0f),
    cPitcherAIUnk38::PitchEntry(2, 0.5f, 1.0f, 84.0f, 140.0f, 0.0f),
};
static cPitcherAIUnk38::PitchEntry gDefaultPitchesMirrored[3] = {
    cPitcherAIUnk38::PitchEntry(15, 0.5f, 1.0f, 98.0f, 0.0f, 0.0f),
    cPitcherAIUnk38::PitchEntry(1, 0.5f, 1.0f, 76.0f, 0.0f, 0.0f),
    cPitcherAIUnk38::PitchEntry(2, 0.5f, 1.0f, 84.0f, 220.0f, 0.0f),
};
static COORD3 gUnk8068CA80 = gZeroCoord3;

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
    mUnk6C = -1.0f;
    mUnk78 = 0;
    mUnk7C = 0;
    mUnk64 = 0;
    mUnk70 = 0;
    mUnk74 = 0;
    mUnk60 = 0;
    mUnk80 = 0;
}

// The AI manager's reset of all its AIs calls this.
void cPitcherAI::Restart()
{
    Reset();
}

// The speed of a side's average pitch in miles per hour, after the difficulty's speed scaling.
float cPitcherAI::GetAveragePitchSpeed(int side)
{
    int difficulty = 1;
    cPlayer* pitcher = GetScene()->GetLineupPlayer(side, 0);
    float speed = 80.0f;
    if (pitcher) {
        difficulty = pitcher->GetDifficulty();
        speed = mState->mUnk38.GetAverageSpeed(side) * 20.152f;
    }
    float factor = GetPitchSpeedFactor(speed, difficulty, GetScene(), side);
    if (GetScene()->mMode == 3 && speed < 50.0f)
        speed = 50.0f;
    return speed * factor * 0.05681818f;
}

// Clears the input before the next pitch is picked.
inline void cPitcherAI::DeliveryInput::Reset()
{
    mDeliveryReady = 0;
    mUnk34 = 0;
    mPitchout = 0;
    mUnk20 = 0;
    mPitchSelected = 0;
    mUnk0 = 0;
    mThrowAtBatter = 0;
    mPitch = 0;
    mUnk8 = 0;
    mUnkC = 0;
    mEffectiveness = 0.0f;
    mAccuracy = 0.0f;
    mUnk1C = 0.0f;
    mUnk28 = -1;
}

inline void cPitcherAIUnk38::PitchEntry::Reset()
{
    mWeightIndex = 1;
    mSide = 2;
    mPitch = 0;
    mUnk1C = -1;
    mBaseScore = 0.0f;
    mControl = 0.0f;
    mAngle = 0.0f;
    mSpeed = 0.0f;
    mMovement = 0.0f;
    mLateScore = 1.0f;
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

// Whether the pitcher works from the stretch: with a runner on base, in the mode-2 drill, or
// because the pitcher's own delivery calls for it.
bool cPitcherAI::UseStretch()
{
    cScene* scene = mManager->mScene;
    cPlayer* pitcher = scene->mPlayers[0];
    if (pitcher) {
        if (scene->mMode == 2)
            return true;
        switch (pitcher->Get(0)) {
        case 0x275:
        case 0x276:
            return true;
        }
        if (pitcher->mRole == PITCHERROLE_SETUP || pitcher->mRole == PITCHERROLE_CLOSER)
            return true;
        if (fn_801A6DB8(GetScene())->mAlwaysStretch)
            return true;
        cPlayer* runner = mManager->mRunnerAI->GetLeadingRunnerBySlot();
        if (runner && (runner->mSlot >= 10 && runner->mSlot <= 12))
            return true;
    }
    return false;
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

// Whether this pitch is a pitchout.
int cPitcherAI::IsPitchout()
{
    return mState->mPitchout;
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
    mPitchout = 0;
    mThrowAtBatter = 0;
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

// Rescores each pitch against the current batter from the pitches this side has thrown.
void cPitcherAIUnk38::PitchTable::Refresh(int side)
{
    // What the pitch history says about one pitch.
    struct Record {
        float mScore;
        float mUnk4;
        float mUnk8;
        int mPitch;

        void Clear() {
            mUnk8 = 0.0f;
            mUnk4 = 0.0f;
            mScore = 0.0f;
            mPitch = 0;
        }
    };
    cPitchHistory* history = (cPitchHistory*)mState->mScene->mUnk6F8->mUnkC->mUnkC->mHistoryStorage;
    Record records[5];
    PitchEntry entry;
    cPlayer* batter = mState->mScene->GetCurrentBatter();
    int difficulty = batter ? batter->GetDifficulty() : 1;
    for (int i = 0; i < 5; ++i) {
        records[i].Clear();
        entry = mEntries[i];
        entry.mWeightIndex = difficulty;
        records[i].mPitch = entry.mPitch;
        if (entry.mPitch) {
            if (mState->mScene->GetCurrentBatter()->GetDifficulty() == 0)
                records[i].mScore = mEntries[i].GetBaseScore();
            else
                records[i].mScore = fn_8008942C(history, side, entry.mPitch, &records[i].mUnk4,
                                                &records[i].mUnk8, mEntries[i].GetBaseScore());
            mEntries[i].SetLateScore(records[i].mScore);
        }
    }
    Update();
    FinishUpdate();
}

// Weighs every list of candidates: a pitch's weight is its share of the list's scores once each
// score has been raised by the pitch bias curve.
void cPitcherAIUnk38::PitchTable::Update()
{
    SortBySelectionScore();
    FindCloseScores();
    BuildOtherPitchGroup();
    BuildPitchGroup();

    int i;
    PitchEntry entry;
    float sum = 0.0f;
    for (i = 0; i < mPitchCount; ++i) {
        entry = mEntries[i];
        float bias = mState->mTunables->GetPitchBias(entry.GetSelectionScore()) + 1.0f;
        float score = entry.GetSelectionScore() * bias;
        sum += score;
    }
    float total = 0.0f;
    for (i = 0; i < mPitchCount; ++i) {
        entry = mEntries[i];
        float bias = mState->mTunables->GetPitchBias(entry.GetSelectionScore()) + 1.0f;
        float score = entry.GetSelectionScore() * bias;
        mAll[i].mIndex = i;
        mAll[i].mWeight = score / sum;
        total += mAll[i].mWeight;
    }
    PITCH_CHECK(abs(total - 1.0f) < 0.01f);

    if (mCloseScoreCount > 0) {
        sum = 0.0f;
        for (i = 0; i < mCloseScoreCount; ++i) {
            entry = mEntries[mCloseScores[i].mIndex];
            float bias = mState->mTunables->GetPitchBias(entry.GetSelectionScore()) + 1.0f;
            float score = entry.GetSelectionScore() * bias;
            sum += score;
        }
        total = 0.0f;
        for (i = 0; i < mCloseScoreCount; ++i) {
            int index = mCloseScores[i].mIndex;
            entry = mEntries[index];
            float bias = mState->mTunables->GetPitchBias(entry.GetSelectionScore()) + 1.0f;
            float score = entry.GetSelectionScore() * bias;
            mCloseScores[i].mIndex = index;
            mCloseScores[i].mWeight = score / sum;
            total += mCloseScores[i].mWeight;
        }
        PITCH_CHECK(abs(total - 1.0f) < 0.01f);
    }
    if (mGroup2Count > 0) {
        sum = 0.0f;
        for (i = 0; i < mGroup2Count; ++i) {
            entry = mEntries[mGroup2[i].mIndex];
            float bias = mState->mTunables->GetPitchBias(entry.GetSelectionScore()) + 1.0f;
            float score = entry.GetSelectionScore() * bias;
            sum += score;
        }
        total = 0.0f;
        for (i = 0; i < mGroup2Count; ++i) {
            int index = mGroup2[i].mIndex;
            entry = mEntries[index];
            float bias = mState->mTunables->GetPitchBias(entry.GetSelectionScore()) + 1.0f;
            float score = entry.GetSelectionScore() * bias;
            mGroup2[i].mIndex = index;
            mGroup2[i].mWeight = score / sum;
            total += mGroup2[i].mWeight;
        }
        PITCH_CHECK(abs(total - 1.0f) < 0.01f);
    }
    if (mGroup1Count > 0) {
        sum = 0.0f;
        for (i = 0; i < mGroup1Count; ++i) {
            entry = mEntries[mGroup1[i].mIndex];
            float bias = mState->mTunables->GetPitchBias(entry.GetSelectionScore()) + 1.0f;
            float score = entry.GetSelectionScore() * bias;
            sum += score;
        }
        total = 0.0f;
        for (i = 0; i < mGroup1Count; ++i) {
            int index = mGroup1[i].mIndex;
            entry = mEntries[index];
            float bias = mState->mTunables->GetPitchBias(entry.GetSelectionScore()) + 1.0f;
            float score = entry.GetSelectionScore() * bias;
            mGroup1[i].mIndex = index;
            mGroup1[i].mWeight = score / sum;
            total += mGroup1[i].mWeight;
        }
        PITCH_CHECK(abs(total - 1.0f) < 0.01f);
    }
}

// Restores the defaults for one side's pitch choices and weighted selection lists.
void cPitcherAIUnk38::PitchTable::Reset(cPitcherAIState* state)
{
    mState = state;
    mGroup2Count = 0;
    mGroup1Count = 0;
    mPitchCount = 0;
    for (int i = 0; i < 5; ++i) {
        mEntries[i].Reset();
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

// Reads one of the defending side's pitches, or one of the three stock pitches that match the
// pitcher's throwing hand.
void cPitcherAIUnk38::GetPitchEntry(int, int index, PitchEntry* entry, int useDefaults)
{
    int side = mScene->GetDefendingSide();
    if (useDefaults) {
        index %= 3;
        cPlayer* pitcher = mScene->mPlayers[0];
        *entry = gDefaultPitches[index];
        if (pitcher && pitcher->Unk80256A90() == 1)
            *entry = gDefaultPitchesMirrored[index];
    } else {
        *entry = mTables[side].mEntries[index];
    }
}

// Finds a side's record for a pitch code. Without a match the last record read is kept.
void cPitcherAIUnk38::FindPitchEntry(int side, int pitch, PitchEntry* entry)
{
    if (fn_801A6DB8(mScene)->mUseDefaultPitches) {
        const PitchEntry* defaults = gDefaultPitches;
        cPlayer* pitcher = mScene->mPlayers[0];
        if (pitcher && pitcher->Unk80256A90() == 1)
            defaults = gDefaultPitchesMirrored;
        *entry = defaults[0];
        for (int i = 0; i < 3; ++i) {
            if (defaults[i].mPitch == pitch) {
                *entry = defaults[i];
                break;
            }
        }
    } else {
        side = mScene->ResolveSide(side);
        for (int i = 0; i < GetPitchCount(side); ++i) {
            *entry = mTables[side].mEntries[i];
            if (entry->mPitch == pitch)
                break;
        }
    }
}

// Draws one pitch from the side's whole table by weight.
void cPitcherAIUnk38::ChoosePitch(int side, PitchEntry* entry)
{
#line 929 "/mvp2004/source/common/ai/pitcher/pitcherai.cpp"
    float roll = mScene->RandomFloat(1.0f, __FILE__, __LINE__);
    float sum = 0.0f;
    float low = 0.0f;
    float high = 0.0f;
    for (int i = 0; i < GetPitchCount(side); ++i) {
        low = sum;
        float weight = mTables[side].mAll[i].mWeight;
        high = sum + weight;
        if (roll >= low && roll <= high) {
            *entry = mTables[side].mEntries[i];
            return;
        }
        sum += weight;
    }
    GetPitchEntry(side, 0, entry, 0);
}

// Draws one of the pitches scored close to the side's best.
void cPitcherAIUnk38::ChooseCloseScorePitch(int side, PitchEntry* entry)
{
    if (mTables[side].mCloseScoreCount == 0) {
        ChoosePitch(side, entry);
        return;
    }
#line 961
    float roll = mScene->RandomFloat(1.0f, __FILE__, __LINE__);
    float sum = 0.0f;
    float low = 0.0f;
    float high = 0.0f;
    for (int i = 0; i < mTables[side].mCloseScoreCount; ++i) {
        low = sum;
        float weight = mTables[side].mCloseScores[i].mWeight;
        high = sum + weight;
        if (roll >= low && roll <= high) {
            GetPitchEntry(side, mTables[side].mCloseScores[i].mIndex, entry, 0);
            return;
        }
        sum += weight;
    }
    GetPitchEntry(side, 0, entry, 0);
}

// Draws one of the pitches in the shared pitch group.
void cPitcherAIUnk38::ChooseGroupPitch(int side, PitchEntry* entry)
{
    if (mTables[side].mGroup1Count == 0) {
        ChoosePitch(side, entry);
        return;
    }
#line 995
    float roll = mScene->RandomFloat(1.0f, __FILE__, __LINE__);
    float sum = 0.0f;
    float low = 0.0f;
    float high = 0.0f;
    for (int i = 0; i < mTables[side].mGroup1Count; ++i) {
        low = sum;
        float weight = mTables[side].mGroup1[i].mWeight;
        high = sum + weight;
        if (roll >= low && roll <= high) {
            GetPitchEntry(side, mTables[side].mGroup1[i].mIndex, entry, 0);
            return;
        }
        sum += weight;
    }
    GetPitchEntry(side, 0, entry, 0);
}

// Draws one of the pitches outside the shared pitch group.
void cPitcherAIUnk38::ChooseOtherGroupPitch(int side, PitchEntry* entry)
{
    if (mTables[side].mGroup2Count == 0) {
        ChoosePitch(side, entry);
        return;
    }
#line 1028
    float roll = mScene->RandomFloat(1.0f, __FILE__, __LINE__);
    float sum = 0.0f;
    float low = 0.0f;
    float high = 0.0f;
    for (int i = 0; i < mTables[side].mGroup2Count; ++i) {
        low = sum;
        float weight = mTables[side].mGroup2[i].mWeight;
        high = sum + weight;
        if (roll >= low && roll <= high) {
            GetPitchEntry(side, mTables[side].mGroup2[i].mIndex, entry, 0);
            return;
        }
        sum += weight;
    }
    GetPitchEntry(side, 0, entry, 0);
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

// Appends the complete pitch record to the side's current selection.
void cPitcherAIUnk38::PitchTable::AppendPitch(const PitchEntry* entry)
{
    mEntries[mPitchCount] = *entry;
    ++mPitchCount;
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

// Ranks all five table slots before the CPU chooses from the weighted pitch groups.
void cPitcherAIUnk38::PitchTable::SortBySelectionScore()
{
    qsort(mEntries, 5, sizeof(mEntries[0]), ComparePitchSelectionScores);
}

// Updates the side's selection totals after adding a pitch to its repertoire.
void cPitcherAIUnk38::AppendPitchAndRefreshScores(int side, PitchEntry entry)
{
    PitchEntry added = entry;
    mTables[side].AppendPitch(&added);
    mTables[side].mSelectionScoreSum += entry.GetSelectionScore();

    mTables[side].mAverageSpeed = 0.0f;
    mTables[side].mAverageSelectionScore = 0.0f;
    for (int index = 0; index < mTables[side].mPitchCount; ++index) {
        mTables[side].mAverageSpeed += mTables[side].mEntries[index].mSpeed;
        mTables[side].mAverageSelectionScore += mTables[side].mEntries[index].GetSelectionScore();
    }
    mTables[side].mAverageSpeed /= mTables[side].mPitchCount;
    mTables[side].mAverageSelectionScore /= mTables[side].mPitchCount;
    if (mTables[side].mAverageSpeed < 50.0f)
        mTables[side].mAverageSpeed = 50.0f;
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

    float scale = Interpolate(gPitchRatingScaleAtOne, ratio, gPitchRatingScaleAtSeven);
    return scale;
}

// Seeds the two standard pitches when the player has no individual pitch profile.
void cPitcherAIState::BuildDefaultPitchRepertoire(cPlayer* pitcher)
{
    int side = pitcher->mInt708;
    cPitcherAIUnk38::PitchEntry entry;
    const float rating = 0.01f;
    entry.mSpeed = 82.0f;
    entry.mEventWord = 0;
    entry.mPitch = 15;
    entry.mControl = rating;
    entry.mMovement = rating;
    entry.mSide = pitcher->mInt708;
    entry.SetBaseScore(rating);
    entry.SetLateScore(0.0f);
    entry.mAngle = GetPitchRatingScale(0.0f);
    mUnk38.AppendPitchAndRefreshScores(side, entry);

    entry.mEventWord = 1;
    entry.mSpeed = 75.0f;
    entry.mPitch = 1;
    mUnk38.AppendPitchAndRefreshScores(side, entry);
}

// Adds the pitches a pitcher throws to the side's table: the fastball, then up to four more, each
// with the speed, control and movement his ratings give it.
void cPitcherAIState::BuildPlayerRepertoire(cPlayer* pitcher)
{
    int side = pitcher->mInt708;
    cPitcherAIUnk38::PitchEntry entry;
    int form = pitcher->mForm;
    for (int slot = 0; slot < 5; ++slot) {
        cPitchColumns columns;
        cPlayerRatings& ratings = *pitcher;
        if (!ratings.FindPitch(&slot, 0, &columns))
            continue;
        int pitch;
        int kind;
        if (slot == 0) {
            pitch = 15;
            kind = 0;
        } else {
            pitch = ratings.GetPitcherRating(columns.mType);
            kind = pitch;
        }
        if (pitch == 0)
            break;

        entry.mEventWord = slot;
        entry.mPitch = pitch;
        entry.mControl = ratings.GetPitcherNormalized(columns.mControl);
        entry.mMovement = ratings.GetPitcherNormalized(columns.mMovement);
        entry.mSpeed = ratings.GetPitcherRating(columns.mVelocity);
        entry.mSide = pitcher->mInt708;
        entry.mAngle = GetPitchRatingScale(ratings.GetPitcherRating(columns.mDescription));

        const float speedChanges[3] = {3.0f, 1.0f, 0.0f};
        float direction = GetPitchGroup(pitch) == 2 ? 1.0f : -1.0f;
        entry.mSpeed += speedChanges[form] * direction;
        entry.mMovement *= gMovementByForm[form];
        entry.mControl *= gControlByForm[form];
        float speed = ratings.GetPitcherNormalized(columns.mVelocity) + speedChanges[form] * direction * 0.01f;
        float score = fn_8008A9DC(kind, entry.mMovement, 0.0f, entry.mControl, speed);
        entry.SetBaseScore(score);
        entry.SetLateScore(score);
        entry.mMovement = ClampToUnit(entry.mMovement);
        entry.mControl = ClampToUnit(entry.mControl);
        mUnk38.AppendPitchAndRefreshScores(side, entry);
    }
    if (mScene->mMode == 8)
        FillRepertoire(side, pitcher);
}

// Picks a pitch the side does not throw yet, with the speed and break angle it gets when no
// pitcher supplies them.
void cPitcherAIState::ChooseUnusedPitch(int side, int* pitch, float* speed, float* angle)
{
    int known[5] = {0};
    int count = mUnk38.GetPitchCount(side);
    cPitcherAIUnk38::PitchEntry entry;
    int i;
    for (i = 0; i < count; ++i) {
        mUnk38.GetPitchEntry(side, i, &entry, 0);
        known[i] = entry.mPitch;
    }

    const float slow = 75.0f;
    const float medium = 84.0f;
    const float fast = 90.0f;
    bool used = false;
    *pitch = 0;
    *speed = medium;
    const int pitches[14] = {1, 8, 2, 6, 9, 11, 5, 7, 10, 14, 3, 4, 12, 13};
    const float speeds[14] = {slow,   fast, slow,   medium, fast, medium, medium,
                              medium, slow, medium, slow,   slow, slow,   slow};
    const float angles[14] = {0.0f,   270.0f, 150.0f, 105.0f, 120.0f, 150.0f, 180.0f,
                              180.0f, 180.0f, 140.0f, 0.0f,   240.0f, 210.0f, 200.0f};
    for (int choice = 0; choice < 14; ++choice) {
        *pitch = pitches[choice];
        *speed = speeds[choice];
        *angle = angles[choice];
        used = false;
        for (i = 0; i < count; ++i) {
            if (*pitch == known[i] || *pitch == 0) {
                used = true;
                break;
            }
        }
        if (!used)
            break;
    }
}

// Fills the side's repertoire up to five pitches. Each added pitch copies the last one's scores
// and takes the speed and break of a pitch the side does not throw yet.
void cPitcherAIState::FillRepertoire(int side, cPlayer* pitcher)
{
    int count = mUnk38.GetPitchCount(side);
    cPitcherAIUnk38::PitchEntry last;
    mUnk38.GetPitchEntry(side, count - 1, &last, 0);
    for (int i = count; i < 5; ++i) {
        cPitcherAIUnk38::PitchEntry entry;
        entry = last;
        float speed;
        float angle;
        int pitch;
        ChooseUnusedPitch(side, &pitch, &speed, &angle);
        entry.mPitch = pitch;
        entry.mSpeed = speed;
        if (pitcher && pitcher->Unk80256A90()) {
            float offset = abs(angle - 180.0f);
            if (angle >= 180.0f)
                angle = 180.0f - offset;
            else
                angle = offset + 180.0f;
        }
        entry.mAngle = angle;
        mUnk38.AppendPitchAndRefreshScores(side, entry);
    }
}

// Rebuilds a side's repertoire from its current pitcher and ranks the pitches.
void cPitcherAIState::RefreshSide(int side)
{
    side = mScene->ResolveSide(side);
    cPlayer* pitcher = mScene->GetLineupPlayer(side, 0);
    mUnk38.SetState(this, side);
    if (!pitcher->HasPitchProfile())
        BuildDefaultPitchRepertoire(pitcher);
    else
        BuildPlayerRepertoire(pitcher);
    mUnk38.Update(side);
    mUnk38.FinishRefresh(side);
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
    COORD3 direction = kMoundToHome;
    return direction;
}

// Builds the three linked actions that play the windup toward the plate.
cPlayerAction* cPitcherAIState::CreateWindupActions()
{
    COORD3 direction = GetPitchDirection();
    cPlayerAction* first = mScene->GetLineupPlayer(4, 0)->TakePooledActions(3);
    first->Start(1);

    cPlayerAction* action = first->mNext;
    action->StartMovement4()->SetDestination(kMoundPosition)->SetDirection(direction);
    action->SetUnk38(1);
    action->SetUnk34(1);

    action = action->mNext;
    cActionGoalUnk2* goal = fn_80287DB8(action->StartStand(), 8);
    fn_8027A898(goal, direction);
    return first;
}

// The CPU picks an aim for an unassigned controller once the pitch is ready.
void cPitcherAIState::PrepareCPUPitch()
{
    if (mScene->GetControllerSlot(4) != -1 || mPitchout != 0 || mThrowAtBatter != 0 || mUnk440.mUnk0 != 0)
        return;

    if (mScene->mMode == 8) {
        mUnk440.ChooseGridAim(&mUnk20, &mUnkC);
    } else {
        mUnk440.ChoosePitch(&mUnkC);
        mUnk440.ChooseAim(&mUnk20);
    }
    mAim = mUnk20;
    mUnk440.SetDelivery(mUnkC);
    mUnk440.mUnk0 = 1;
}

// Whether the CPU pitcher reacts to the runner on third, less often the more balls are in the
// count.
bool cPitcherAIState::Unk80232084()
{
    bool react = false;
    if (mScene->GetControllerSlot(4) == -1) {
        cPlayer* runner = mScene->GetPlayer(12);
        if (runner && runner->cPlayerPart58C::mInt30 == 3
            && (IsAnimationCode9Or11(runner, 0) || IsAnimationCode12(runner, 0))) {
            int balls = mScene->mUnk6F8->mRoster->mState.mBalls;
            const float chances[4] = {0.6f, 0.5f, 0.25f, 0.0f};
#line 1640
            if (mScene->RandomFloat(1.0f, __FILE__, __LINE__) < chances[balls])
                react = true;
        }
    }
    return react;
}

// Hands the ball the chosen pitch, starts the windup and announces that the pitch has begun.
void cPitcherAIState::InitiatePitch()
{
    if (mUnkC == 0)
        PrepareCPUPitch();
    cPlayer* pitcher = mScene->GetLineupPlayer(4, 0);
    GetBall()->SetUnk394(mUnkC);
    InstallOwnedAction(CreateWindupActions());
    pitcher->mInt8F0 = 1;
    fn_8037893C(&mScene->mSceneEventNode, PLAYEREVENT_PITCH_INITIATED, 0, 0, 0);
    mAI->mManager->StartWindup();
}

// Takes the CPU's or the user's pitch choice while the pitcher is waiting for one. Returns
// whether a pitch has been chosen.
int cPitcherAIState::UpdatePitchSelection()
{
    int selected = 0;
    int controller = mScene->GetControllerSlot(4);
    cPitchMeter* meter = mScene->mPitchMeter;
    if (mUnk18 == 1) {
        cPitcherAI::DeliveryInput& input = mAI->mDelivery;
        if (controller == -1) {
            if (mUnk440.ShouldWalkBatter()) {
                fn_8017B6C0(mScene->mUnk700, 0, 1);
                SetUnk8(4);
            } else {
                int pitchout = mUnk440.WantsPitchout();
                int throwAtBatter = mUnk440.WantsToThrowAtBatter();
                if (pitchout == 1 || mUnk440.WantsToThrowAtBatter() == 1) {
                    mUnkC = 15;
                    input.mAccuracy = 0.0f;
                    input.mEffectiveness = 1.0f;
                    mAccuracy = input.mAccuracy;
                    mEffectiveness = input.mEffectiveness;
                    mPitchout = pitchout;
                    mThrowAtBatter = !pitchout && throwAtBatter;
                    selected = 1;
                } else {
                    selected = mUnk440.CheckUnk7C(&mUnkC);
                    if (selected) {
                        fn_8037893C(&mScene->mSceneEventNode, PLAYEREVENT_PITCH_SELECTED, 0, 0, 0);
                        input.mPitchSelected = 1;
                    }
                }
            }
        } else {
            fn_802FABC4(meter, controller, &input);
            if (input.mUnk20 == 0) {
                if (input.mPitchSelected == 1) {
                    mUnkC = input.mPitch;
                    mAccuracy = input.mAccuracy;
                    mEffectiveness = input.mEffectiveness;
                    selected = 1;
                } else if (input.mPitchout == 1 || input.mThrowAtBatter == 1) {
                    mUnkC = 15;
                    mPitchout = input.mPitchout;
                    mThrowAtBatter = !mPitchout && input.mThrowAtBatter;
                    input.mAccuracy = 0.0f;
                    input.mEffectiveness = 1.0f;
                    mAccuracy = input.mAccuracy;
                    mEffectiveness = input.mEffectiveness;
                    selected = 1;
                }
            }
            if (!selected) {
                meter->mUnkA4 = 0;
                meter->mUnkA0 = 1;
            }
        }
    }
    return selected;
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

// Clears the last delivery and has the pitcher face the plate ready for the next one.
void cPitcherAIState::PrepareDelivery()
{
    mUnk440.ClearUnk0();
    cPlayer* pitcher = mScene->GetPlayer(0);
    if (pitcher) {
        float heading;
        mUnk1C = 0;
        mPitchout = 0;
        mThrowAtBatter = 0;
        if (mScene->mMode == 8) {
            COORD3 direction = GetPitchDirection();
            heading = atan2f(direction.x, direction.z);
            fn_80299B98(pitcher, &kMoundPosition, &heading);
        }
        cPlayerAction* action = pitcher->TakePooledActions(1);
        cActionGoalUnk2* goal = fn_80287DB8(action->StartStand(), 8);
        fn_8027A898(goal, GetPitchDirection());
        InstallOwnedAction(action);
    }
    mAI->mDelivery.Reset();
}

// Restarts the pitching state and restores the substitute's counters for two saved roster states.
void cPitcherAIState::OnPitcherSubstitution(int side, cPlayer* incoming, cPlayer* outgoing)
{
    mUnk18 = 0;
    SetUnk8(0);
    RefreshPitcher(side, false);
    int status =
        mScene->mUnk6F8->mRoster->mTeams[side].GetPlayerStatus((unsigned char)outgoing->mByte70C);
    if (status == ROSTER_INJURED || status == ROSTER_UNK3) {
        cPlayerPitcher& pitching = *incoming;
        pitching.StartEntry();
        pitching.mFlag44_2 = 1;
    }
}

// Refreshes a side's pitcher, repertoire and bullpen pair.
void cPitcherAIState::RefreshPitcher(int side, bool update)
{
    cPlayer* pitcher = mScene->GetLineupPlayer(side, 0);
    if (pitcher) {
        pitcher->SetPitching(update);
        side = mScene->ResolveSide(side);
        RefreshSide(side);
        mAI->RefreshBullpenPitchers(side);
    }
}

// Tells the scene which pitcher is active and which two are up next for a side.
void cPitcherAI::RefreshBullpenPitchers(int side)
{
    int first = 0;
    int second = 0;
    cInGameTeam* team = &GetScene()->mUnk6F8->mRoster->mTeams[side];
    int pitcher = GetScene()->GetLineupPlayer(side, 0)->mInt704;
    int count = team->mBullpen.mPitchers.GetCount();
    if (count > 0)
        first = team->GetBullpenPlayer(0);
    if (count > 1)
        second = team->GetBullpenPlayer(1);
    fn_801A6C1C(GetScene(), team, side, pitcher, first, second);
}

// Scales a pitch's speed for the difficulty and the side's pitch speed option.
float GetPitchSpeedFactor(float speed, int difficulty, cScene* scene, int side)
{
    float milesPerHour = speed * 0.049622864f;
    float low = cSkillTunables::GetPitchSpeedApplyMin(difficulty);
    float high = cSkillTunables::GetPitchSpeedApplyMax(difficulty);
    float position = PitchRangePosition(low, milesPerHour, high);
    position = position > 1.0f ? 1.0f : position < 0.0f ? 0.0f : position;
    float lowFactor = cSkillTunables::GetPitchSpeedFactorMin(difficulty);
    float highFactor = cSkillTunables::GetPitchSpeedFactorMax(difficulty);
    float factor = Interpolate(lowFactor, position, highFactor);
    factor *= lbl_8062080C;
    float option = fn_80087ABC(scene->mUnk6F8->mGameOptions, 1, side);
    option = Interpolate(0.85f, option, 1.15f);
    factor *= option;
    return factor;
}

// Leaves the selected location eligible for this pitch.
bool cPitcherAIState::AllowsPitchLocation(const COORD2*)
{
    return true;
}

// How far a poorly thrown pitch strays: toward the middle of the plate from its break. Whether a
// pitch can stray depends on which side of perfect the meter stopped.
bool cPitcherAIState::GetMistakeOffset(cPitcherAIUnk38::PitchEntry* entry, COORD2* offset)
{
    const float reach = 4.0f;
    *offset = gZeroCoord2;
    bool early = GetAccuracy() < 0.0f;
    // By pitch code: whether it can stray when the meter stops early, and when it stops late.
    const int strays[16][2] = {
        {0, 0}, {1, 1}, {0, 1}, {1, 1}, {0, 1}, {0, 1}, {0, 1}, {0, 1},
        {1, 1}, {1, 1}, {1, 1}, {0, 1}, {0, 1}, {1, 1}, {0, 1}, {1, 1},
    };
    int stray = early ? strays[entry->mPitch][0] : strays[entry->mPitch][1];
    if (!stray && !gForceWildPitches)
        return false;

    *offset = GetPitchBreak(entry, 0);
    ScaleBy(*offset, reach);
    if (strays[entry->mPitch][0] && strays[entry->mPitch][1]) {
        if (early)
            offset->y = abs(offset->y);
        else
            offset->y = -abs(offset->y);
    }
    const float shortest = 0.4f;
    if (Length(*offset) < shortest)
        *offset = Normalize(mUnk20);
    return true;
}

// Rolls for a pitch that gets away from the pitcher. The chance depends on the pitch, on his
// control of it and on how far off the meter was. A pitch that does lands off its target.
bool cPitcherAIState::ThrowMistake(cPitcherAIUnk38::PitchEntry* entry, COORD2* target)
{
    if (mScene->mMode == 3)
        return false;
    COORD2 offset = {0.0f, 0.0f};
    if (!GetMistakeOffset(entry, &offset))
        return false;
    if (!AllowsPitchLocation(&offset))
        return false;

    const float chances[16] = {0.0f, 0.1f, 0.3f, 0.35f, 0.2f, 0.3f, 0.2f, 0.3f,
                               0.3f, 0.2f, 0.1f, 0.3f, 0.35f, 0.1f, 0.2f, 0.2f};
    float wildness = 1.0f - entry->mControl;
    wildness += 0.5f;
    float error = abs(GetAccuracy()) * 2.0f;
    float chance = chances[entry->mPitch];
    chance *= wildness;
    chance *= error;
#line 2137
    bool wild = mScene->RandomFloat(1.0f, __FILE__, __LINE__) < chance;
    if (gForceWildPitches)
        wild = true;
    if (wild)
        *target = Add(mUnk20, offset);
    return wild;
}

// Moves an imperfect pitch off its aim: along the way it breaks by the meter's error, and across
// it at random.
void cPitcherAIState::MissTarget(cPitcherAIUnk38::PitchEntry* entry)
{
    mAim = mUnk20;
    if (!fn_802F922C(mScene->mPitchMeter)) {
        COORD2 primary = GetPitchBreak(entry, 1);
        COORD2 secondary = {0.0f, 0.0f};
        secondary.x = -primary.y;
        secondary.y = primary.x;
        float primaryMovement = 0.0f;
        float secondaryMovement = 0.0f;
        if (mScene->mPitchMeter->IsGoodAccuracy()) {
            primaryMovement = gImperfectMovPrimary;
            secondaryMovement = gImperfectMovSecondary;
        } else {
            primaryMovement = gMistakeMovPrimary;
            secondaryMovement = gMistakeMovSecondary;
        }

        cPlayer* pitcher = mScene->GetPlayer(kSlotPitcher);
        if (mScene->mMode == 8) {
            float scale = pitcher->BlendTuningValues(0.2f, 1.0f, 45);
            primaryMovement *= scale;
            secondaryMovement *= scale;
        } else {
            float scale = Interpolate(1.0f, entry->mControl, 0.5f);
            primaryMovement *= scale;
            secondaryMovement *= scale;
            float tuning = 1.0f;
            if (pitcher && !pitcher->HasNoController()) {
                const float extras[4] = {0.0f, 0.0f, 0.27f, 0.45f};
                tuning = pitcher->BlendTuningValues(1.9f, 0.1f, 5);
                tuning += extras[pitcher->GetDifficulty()];
            } else {
                tuning = pitcher->BlendTuningValues(1.9f, 0.1f, 6);
            }
            primaryMovement *= tuning;
            secondaryMovement *= tuning;
        }

        cPitcherAI::DeliveryInput delivery = mAI->mDelivery;
#line 2228
        float drift = mScene->RandomFloat(1.0f, __FILE__, __LINE__) - 0.5f;
        float error = delivery.mUnk1C;
        if (mAI->IsNotGoodAccuracy() == 1) {
            float least = gImperfectMovPrimary / gMistakeMovPrimary;
            float size = least + abs(error) * (1.0f - least);
            size *= Sign(error);
            error = size;
        }
        error *= gMissErrorScale;
        ScaleBy(primary, primaryMovement);
        ScaleBy(secondary, secondaryMovement);
        ScaleBy(primary, error);
        ScaleBy(secondary, drift);
        if (error > 0.0f) {
            primary.y = -abs(primary.y);
            secondary.y = abs(secondary.y);
        } else {
            primary.y = abs(primary.y);
            secondary.y = -abs(secondary.y);
        }
        AddTo(mUnk20, primary);
        AddTo(mUnk20, secondary);
    }
    mTarget = mUnk20;
}

// Throws the pitch from where the ball leaves the hand. A pitchout goes wide of the plate, a pitch
// at the batter goes inside, and any other pitch goes to its aim, less what the pitcher misses by.
// The debug menu can replace the target.
void cPitcherAIState::ReleasePitch(const COORD3& position)
{
    if (mUnk1C)
        return;

    COORD3 release = position;
    mScene->mPitchMeter->mUnkA4 = 0;
    cBallActor* ball = GetBall();
    cPlayer* pitcher = mScene->GetLineupPlayer(4, 0);
    cPitcherAIUnk38::PitchEntry entry;
    if (gPitchType)
        mUnkC = gPitchType;
    mUnk38.FindPitchEntry(pitcher->mInt708, mUnkC, &entry);

    if (Unk80232084()) {
#line 2302
        float roll = mScene->RandomFloat(1.0f, __FILE__, __LINE__);
        mPitchout = roll < 0.5f;
        if (mPitchout) {
            cPitcherAI::DeliveryInput delivery = mAI->mDelivery;
            mUnkC = 15;
            delivery.mAccuracy = 0.0f;
            delivery.mEffectiveness = 1.0f;
            mAccuracy = delivery.mAccuracy;
            mEffectiveness = delivery.mEffectiveness;
            mScene->mBall->SetUnk394(15);
        }
    }

    if (mPitchout == 1) {
        const float right = 2.4f;
        const float left = -4.0f;
        const float leftHeight = 2.0f;
        const float rightHeight = 1.4f;
        cPlayer* catcher = mScene->GetLineupPlayer(pitcher->mInt708, 1);
        if (mScene->GetCurrentBatter()->Unk80256AF8() == 1) {
            float height = catcher->mModelScaleFactor * leftHeight;
            mTarget = PitchZoneCorner(left, height);
        } else {
            float height = catcher->mModelScaleFactor * rightHeight;
            mTarget = PitchZoneCorner(right, height);
        }
    } else if (mThrowAtBatter == 1) {
        const float side = 3.4f;
        const float top = 1.2f;
        cPlayer* batter = mScene->GetCurrentBatter();
#line 2346
        float roll = mScene->RandomFloat(top, __FILE__, __LINE__);
        float height = roll * batter->mModelScaleFactor;
        if (batter->Unk80256AF8() == 1)
            mTarget = PitchZoneCorner(side, height);
        else
            mTarget = PitchZoneCorner(-side, height);
    } else {
        mTarget = mUnk20;
        if (!mAI->IsNotGoodAccuracy() || !ThrowMistake(&entry, &mTarget))
            MissTarget(&entry);
    }

    const float farthest = 4.0f;
    const float highest = 2.6f;
    mTarget.x = mTarget.x > farthest ? farthest : mTarget.x < -4.0f ? -4.0f : mTarget.x;
    mTarget.y = mTarget.y > highest ? highest : mTarget.y < -4.0f ? -4.0f : mTarget.y;

    float speed = 1760.0f;
    COORD3 spin = {0.0f, 0.0f, 0.0f};
    int difficulty = pitcher->GetDifficulty();
    if (entry.mPitch == 3)
#line 2385
        entry.mAngle = mScene->RandomFloat(360.0f, __FILE__, __LINE__);
    float averageSpeed = mUnk38.GetAverageSpeed(pitcher->mInt708);
    speed = GetPitchSpeedAndSpin(GetEffectiveness(), averageSpeed, &entry, &spin);

    if (!mPitchout && !mThrowAtBatter) {
        if (gSpecifyTargetAndSpeed == 1) {
            speed = gPitchSpeed * 17.6f;
            mTarget.x = gPitchTarget.x;
            mTarget.y = gPitchTarget.y;
        } else if (gUseHittableRegionLock == 1) {
            ChooseHittableTarget(&mTarget);
        } else {
            gPitchSpeed = speed * (1.0f / 17.6f);
            gPitchTarget.x = mTarget.x;
            gPitchTarget.y = mTarget.y;
            gUnk8068CA80 = release;
        }
    }

    float speedFactor = GetPitchSpeedFactor(speed, difficulty, mScene, pitcher->mInt708);
    fn_801896E8(ball, &release, &mTarget, &spin, speed, speedFactor);
    mUnk1C = 1;
    mUnk734.CheckPitcherStaminaInjury(mTunables->LowEnergyInjury);
}

// Aims at one of the hittable regions switched on in the debug menu: ninths of what the batter can
// reach, or of the strike zone.
void cPitcherAIState::ChooseHittableTarget(COORD2* target)
{
    int count = 0;
    for (int i = 0; i < 9; ++i) {
        if (gHittableRegions[i])
            ++count;
    }

    int region = 0;
    if (count == 0) {
        region = 4;
    } else {
        bool found = false;
        do {
#line 2447
            int pick = mScene->Random(9, __FILE__, __LINE__);
            if (gHittableRegions[pick]) {
                region = pick;
                found = true;
            }
        } while (!found);
    }

    cBatterAI* batter = mScene->mUnk700->mUnk3A4;
    float minX = GetHittableMinX(batter);
    float maxX = GetHittableMaxX(batter);
    float minY = GetHittableMinY(batter);
    float maxY = GetHittableMaxY(batter);
    const float upper = 0.4f;
    const float lower = -0.4f;
    const float left = -0.4f;
    const float right = 0.4f;
    float x0 = 0.0f;
    float x1 = 0.0f;
    float y0 = 0.0f;
    float y1 = 0.0f;
    switch (region) {
    case 0:
        x0 = minX;
        x1 = left;
        y0 = upper;
        y1 = maxY;
        break;
    case 1:
        x0 = minX;
        x1 = left;
        y0 = lower;
        y1 = upper;
        break;
    case 2:
        x0 = minX;
        x1 = left;
        y0 = minY;
        y1 = lower;
        break;
    case 3:
        x0 = left;
        x1 = right;
        y0 = upper;
        y1 = maxY;
        break;
    case 4:
        x0 = left;
        x1 = right;
        y0 = lower;
        y1 = upper;
        break;
    case 5:
        x0 = left;
        x1 = right;
        y0 = minY;
        y1 = lower;
        break;
    case 6:
        x0 = right;
        x1 = maxX;
        y0 = upper;
        y1 = maxY;
        break;
    case 7:
        x0 = right;
        x1 = maxX;
        y0 = lower;
        y1 = upper;
        break;
    case 8:
        x0 = right;
        x1 = maxX;
        y0 = minY;
        y1 = lower;
        break;
    }
#line 2542
    target->x = Interpolate(x0, mScene->RandomFloat(1.0f, __FILE__, __LINE__), x1);
    target->y = Interpolate(y0, mScene->RandomFloat(1.0f, __FILE__, __LINE__), y1);
}

// Which way a pitch breaks, seen from the plate. Its length grows with the pitch's spin, unless
// unit asks for the direction alone.
COORD2 GetPitchBreak(cPitcherAIUnk38::PitchEntry* entry, int unit)
{
    COORD3 direction = gZeroCoord3;
    cBall* ball = cBall::Find(gPitchNames[entry->mPitch]);
    float angle = entry->mAngle * (M_PI / 180.0f);
    static COORD3 unused = Normalize(Subtract(gUnitX, gUnitZ));
    float amount = 0.0f;
    if (entry->mPitch != 3 && ball) {
        float slowest = ball->MinSpinRPM;
        float fastest = ball->MaxSpinRPM;
        float amountPerRPM = 1.0f / 1800.0f;
        static COORD3 side = Normalize(Subtract(gUnitX, gUnitZ));
        float sine = sinf(angle);
        float cosine = cosf(angle);
        direction = Add(Scale(side, sine), Scale(gUnitY, cosine));
        float spin = slowest + entry->mMovement * (fastest - slowest);
        spin = 1.0f * (spin - gBreakBaseSpin) + gBreakBaseSpin;
        direction = Scale(direction, spin);
        amount = (slowest + entry->mMovement * (fastest - slowest)) * amountPerRPM;
    }
    COORD2 result = Normalize(PitchZoneCorner(direction.x, direction.y));
    if (!unit)
        ScaleBy(result, amount);
    return result;
}

// How fast a pitch leaves the hand, and its spin. Its effectiveness moves the speed from the
// pitcher's average to the pitch's own and the spin up to the pitch's full one.
float GetPitchSpeedAndSpin(float effectiveness, float averageSpeed,
                           cPitcherAIUnk38::PitchEntry* entry, COORD3* spin)
{
    cBall* ball = cBall::Find(gPitchNames[entry->mPitch]);
    float angle = entry->mAngle * (M_PI / 180.0f);
    if (entry->mPitch == 3)
        angle = 0.0f;
    float slowest = ball->MinSpinRPM;
    float fastest = ball->MaxSpinRPM;
    slowest *= gPitchSpinScales[entry->mPitch];
    fastest *= gPitchSpinScales[entry->mPitch];
    static COORD3 side = Normalize(Subtract(gUnitX, gUnitZ));
    *spin = Add(Scale(side, cosf(angle)), Scale(gUnitY, sinf(angle)));
    float rate = slowest + entry->mMovement * (fastest - slowest);
    if (entry->mPitch == 3) {
        float angle = entry->mAngle * (M_PI / 180.0f);
        cQuat turn = QuatFromAxisAngle(Add(gUnitX, gUnitZ), angle);
        RotateVectorByQuaternion(turn, *spin);
    }
    rate = gIneffectiveSpin + effectiveness * (rate - gIneffectiveSpin);
    *spin = Scale(*spin, rate);
    float speed = averageSpeed + effectiveness * (entry->mSpeed - averageSpeed);
    speed *= 1.145f;
    return speed * 17.6f;
}

// Whether the pitcher stands within a foot of the mound's middle, ready to pitch.
bool cPitcherAIState::IsPitcherReady()
{
    cPlayer* pitcher = mScene->GetLineupPlayer(4, 0);
    COORD3 position = Flatten(pitcher->GetPosition());
    COORD3 offset = Subtract(position, kMoundPosition);
    if (offset.x * offset.x + offset.z * offset.z < 144.0f && IsAnimationCode7(pitcher, 0))
        return true;
    return false;
}

// Takes the pitch out of the pitcher's stamina. A better rated arm tires less.
void cPitcherAIState::TirePitcher()
{
    if (!fn_801A6DB8(mScene)->mUnk48)
        return;

    cPlayer* pitcher = mScene->GetLineupPlayer(4, 0);
    cBall* ball = cBall::Find(gPitchNames[mUnkC]);
    if (ball) {
        float fatigue = ball->Fatigue;
        float least = mTunables->GetLeastPitchCost();
        float most = mTunables->GetMostPitchCost();
        float stamina = pitcher->GetPitcherNormalized(PITCHATTRIB_STAMINA);
        float cost = Interpolate(most, stamina, least);
        if (fn_801A6DB8(mScene)->mUnk48 && pitcher->mForm == PITCHFORM_OFF) {
            const float factor = 1.1f;
            fatigue *= factor;
        }
        pitcher->Tire(fatigue * cost);
    }
}

// Waits for everyone to be in place, then starts the countdown to the pitch.
void cPitcherAI::UpdateState0()
{
    mState->PrepareDelivery();
    fn_802F44D0(GetScene()->mPitchMeter);
    unsigned char batterReady = IsBatterTransitionReady();
    bool fieldersReady = mManager->mFielderAI->IsMode3_5Or6();
    if (fn_801A6DB8(GetScene())->mUnk7C) {
        if (GetScene()->mMode == 8) {
            cPitchingGrid* grid = fn_800AEC78(fn_800AB5C8(lbl_80619D10), GetScene());
            if (!grid || grid->mUnk4->mUnk14)
                return;
            mState->Clear();
            mState->mCountdown.Start(gPitchingMiniGameDelay);
            mState->SetUnk8(1);
            mUnk6C = GetScene()->GetLiveTime();
        } else {
            mState->mCountdown.Start(0.0f);
            mState->SetUnk8(1);
            mUnk6C = GetScene()->GetLiveTime();
        }
    } else if (mState->IsPitcherReady() == true && fieldersReady == true && batterReady == true) {
        mState->SetUnk8(1);
        if (!mUnk80)
            mUnk6C = GetScene()->GetLiveTime();
        if (lbl_80620860)
            mState->mCountdown.Start(0.1f);
        else if (GetScene()->mMode == 7)
            mState->mCountdown.Start(gBattingMiniGameDelay);
        mState->PrepareCPUPitch();
    }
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

// Supplies the CPU's effectiveness for the mode-7 delivery path.
void cPitcherAI::SetSelectionEffectiveness(float value)
{
    mState->SetSelectionEffectiveness(value);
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

// Lets the user aim while the countdown runs, then starts the pitch once one is picked.
void cPitcherAI::UpdateState1()
{
    if (fn_801A37D8(GetScene())) {
        mState->mCountdown.Start(GetPitchDelay());
        return;
    }

    bool ready = IsBatterTransitionReady();
    cPlayer* pitcher = GetScene()->GetLineupPlayer(4, 0);
    if (fn_801A6DB8(GetScene())->mUnk7C)
        ready = !IsAnimationCode6(pitcher, 0) && !IsAnimationCode5(pitcher, 0);
    if (fn_801A6DB8(GetScene())->mUnk80 && pitcher && IsAnimationCode6(pitcher, 0)) {
        mState->SetUnk8(0);
        return;
    }
    if (!ready) {
        ++mUnk78;
        if (mUnk78 <= 2) {
            if (mUnk78 == 2)
                mState->mCountdown.Start(0.5f);
            else
                mState->mCountdown.Start(1.2f);
            mState->SetUnk8(0);
            return;
        }
    }

    if (!mDelivery.mUnk0)
        mState->UpdateMeterAim();
    mState->mCountdown.Update();
    if (mState->mCountdown.IsDone() && mManager->mFielderAI->HasActiveFieldingState() != 1) {
        int controller = GetScene()->GetControllerSlot(4);
        bool userReady = controller != -1 && mDelivery.mUnk0;
        if (ready || userReady) {
            if (mState->UpdatePitchSelection()) {
                SetUnk60(0);
                mState->SetUnk8(2);
                mState->InitiatePitch();
                cBallActor* ball = GetScene()->mBall;
                if (!ball->HasPitcherRatingKind())
                    ball->SetUnk4B0(99.0f);
            }
        }
    }
}

// Advances to state 3 after delivery is marked ready, otherwise continues state 2.
void cPitcherAI::UpdateState2()
{
    if (mState->IsUnk1COne()) {
        mState->SetUnk8(3);
        mUnk80 = 0;
        mDelivery.mDeliveryReady = 1;
        mState->TirePitcher();
    } else {
        mState->UpdateDeliveryMeter();
    }
}

// The state dispatcher has no per-frame work for state 3.
void cPitcherAI::UpdateState3()
{
}

// Steps the pitcher through one frame of picking, winding up and delivering a pitch.
void cPitcherAI::UpdateDelivery()
{
    if (lbl_8061EDCC || !mState->mUnk18 || GetScene()->IsBetweenPlays())
        return;
    switch (mState->mUnk8) {
    case 0:
        UpdateState0();
        break;
    case 1:
        UpdateState1();
        break;
    case 2:
        UpdateState2();
        break;
    case 3:
        UpdateState3();
        break;
    case 4:
        break;
    }
}

// The manager's second update has nothing left to do here.
void cPitcherAI::UpdateSecondary()
{
    char text[128];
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

// Pauses the on-field pitcher's poses in scene mode 2.
void cPitcherAI::DisablePitcherModelPoseInMode2()
{
    if (GetScene()->mMode == 2) {
        cPlayer* pitcher = GetScene()->GetPlayer(kSlotPitcher);
        if (pitcher)
            pitcher->SetModelNoPose(1);
    }
}

// Rebuilds the selectable pitch codes for the next encounter.
void cPitcherAI::ResetPitchList()
{
    mState->SetUnk8(0);
    RefreshPitchList();
}

// Lets the CPU pitch selection reset its state for the next play.
void cPitcherAI::Unk8023533C()
{
    mState->mUnk440.PrepareForBatter();
}

// Resets the pitcher's +0x8 state value through its setter.
void cPitcherAI::ClearUnk8()
{
    mState->SetUnk8(0);
}

// Offers the pitcher's pitches again, puts the ball back in their hand and, in mode 3, sets
// their stamina for the difficulty.
void cPitcherAI::OnSetupPlay()
{
    RefreshPitchList();
    cBallActor* ball = GetScene()->mBall;
    cPlayer* pitcher = GetScene()->mPlayers[0];
    if (ball && pitcher && ball->Unk8018AD2C() == 1)
        ball->AttachToPlayer(pitcher);

    if (GetScene()->mMode == 3) {
        cPlayer* starter = GetScene()->GetLineupPlayer(0, 0);
        float stamina = 1.0f;
        switch (starter->GetDifficulty()) {
        case 0:
            stamina = 0.85f;
            break;
        case 1:
            stamina = 0.55f;
            break;
        case 2:
            stamina = 0.35f;
            break;
        case 3:
            stamina = 0.15f;
            break;
        }
        cPlayerPitcher& pitching = *starter;
        pitching.SetStaminaFraction(stamina);
    }
    mState->mUnk440.mUnk2EC = 0;
}

// The seconds before the CPU's next pitch, from the tuning for who controls each player, a new
// batter and a runner on base.
float cPitcherAI::GetPitchDelay()
{
    float seconds = 0.0f;
    if (fn_801A6DB8(GetScene())->mUnk14 == 0) {
        seconds = 0.0f;
    } else {
        cPitcherTunables* tunables = mState->mTunables;
        int pitcher = GetScene()->GetControllerSlot(4);
        int batter = GetScene()->GetControllerSlot(3);
        int pairing;
        if (pitcher == -1)
            pairing = batter == -1 ? 0 : 1;
        else
            pairing = batter == -1 ? 2 : 3;
        const cInGameState* roster = GetScene()->mUnk6F8->mRoster;
        int balls = roster->mState.mBalls;
        int strikes = roster->mState.mStrikes;
        bool newBatter = balls == 0 && strikes == 0;
        bool atPlate = mManager->mRunnerAI->GetLeadingRunnerBySlot() == GetScene()->GetCurrentBatter();
        bool runners = !atPlate;
        int situation = 4;
        if (newBatter == false && runners == false)
            situation = 0;
        else if (newBatter == false && runners == true)
            situation = 1;
        else if (newBatter == true && runners == false)
            situation = 2;
        else if (newBatter == true && runners == true)
            situation = 3;
        seconds = tunables->Delays[pairing][situation];
    }
    return seconds;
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
    float seconds = GetPitchDelay();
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
void cPitcherAI::OnReleasePitch(const COORD3& position)
{
    mState->ReleasePitch(position);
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
                player->WarmUp(amount, value);
        }
    }
}

// Marks the shared event for the play the manager reports at 0x8017B5F4 and clears the ball
// actor's pitch scalar.
void cPitcherAI::OnEvent8017B5F4()
{
    SetUnk60(1);
    if (fn_801A6DB8(GetScene())->mUnk14) {
        cAIManagerUnk8& event = mManager->mUnk8;
        event.mUnkC = 1;
        event.mUnk10 = 0;
    } else {
        mManager->mUnk8.mUnkC = 0;
    }
    GetScene()->mBall->SetUnk4B0(0.0f);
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

// Waits three seconds after a play before the next pitch, and counts the pitches the side has
// thrown so far for the CPU's selection.
void cPitcherAI::OnEndOfPlay()
{
    SetUnk60(0);
    mState->SetUnk8(0);
    mState->mCountdown.Start(3.0f);
    cPlayer* pitcher = GetScene()->GetPlayer(kSlotPitcher);
    if (pitcher) {
        int side = pitcher->mInt708;
        gPitchSelectionPitchCounts[side] = fn_80088234(GetScene()->mUnk6F8->mUnkC->mUnkC, side);
    }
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
            pitching->mCountdown.Start(GetPitchDelay());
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
        if (mDelivery.mUnk0 == 0 && mDelivery.mUnk20 == 0 && mDelivery.mPitchout == 0
            && mDelivery.mThrowAtBatter == 0) {
            cPitcherTunables* tunables = mState->mTunables;
            int pitcher = GetScene()->GetControllerSlot(4);
            int batter = GetScene()->GetControllerSlot(3);
            int pairing;
            if (pitcher == -1)
                pairing = batter == -1 ? 0 : 1;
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

// How well the side in the field's pitcher places a pitch, 0 to 1.
float cPitcherAI::GetPitchControl(int pitch)
{
    int side = GetScene()->GetDefendingSide();
    cPitcherAIUnk38::PitchEntry entry;
    mState->mUnk38.FindPitchEntry(side, pitch, &entry);
    return entry.mControl;
}

// Which way and how far the side in the field's pitch breaks.
COORD2 cPitcherAI::GetPitchBreak(int pitch)
{
    int side = GetScene()->GetDefendingSide();
    cPitcherAIUnk38::PitchEntry entry;
    mState->mUnk38.FindPitchEntry(side, pitch, &entry);
    return ::GetPitchBreak(&entry, 0);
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
    return entry.GetBaseScore();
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

// Reads how long the windup animation takes. Returns whether it is known.
int cPitcherAI::GetWindupTime(float* time)
{
    int known = 0;
    cPlayerAction* action = mState->CreateWindupActions();
    if (action) {
        cMovementRequest* goal = 0;
        if (action->mKind == 1)
            goal = (cMovementRequest*)action->mPayload;
        if (goal)
            known = fn_8028B068(goal, time);
        ReturnOwnedActionChain(action);
    }
    return known;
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

// Offers the defending side's pitches in the pitch selector's order.
void cPitcherAI::RefreshPitchList()
{
    int side = GetScene()->GetDefendingSide();
    int pitches[5];
    mDelivery.mPitchCount = mState->mUnk38.GetPitchCount(side);
    for (int i = 0; i < 5; ++i) {
        if (i < mDelivery.mPitchCount) {
            cPitcherAIUnk38::PitchEntry entry;
            mState->mUnk38.GetPitchEntry(side, i, &entry, 0);
            pitches[i] = entry.mPitch;
        } else {
            pitches[i] = 0;
        }
    }
    OrderPitchList(mDelivery.mPitches, pitches);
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
