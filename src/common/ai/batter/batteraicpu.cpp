// batteraicpu.cpp: cBatterAICPU, the CPU batter, and the batter's tuning record cBatterTunable.
// Name: EA's path string "/mvp2004/source/common/ai/batter/batteraicpu.cpp" (the asserts'
// __FILE__). Built inside batter_all.cpp. In progress: only parts of the CPU decisions and their
// tuning and state are written. cBatterTunable follows the last function with this file's asserts (0x801D6D30) and the
// CPU batter's helpers after it. EA's random-call line numbers are set with #line.
// cBatterTunable::sClassName (0x8061CBF8, "cBatterTunable") is defined with the object's data, which
// is not split yet.
#include "common/ai/batter/batteraicpu.h"
#include "common/ai/batter/batterai.h"
#include "common/animation/chooser.h"
#include "common/ai/pitcher/pitcherai.h"
#include "common/ai/player/player.h"
#include "common/ai/physics/ball.h"
#include "common/ai/runner/runnerai.h"
#include "common/ai/scenes/scene.h"
#include "common/ai/team/offstrategymgr.h"
#include <stdio.h>
#include <string.h>

// The name the batter's tuning record is filed under.
static const unsigned int gBatterTunablesName = HashString("batterai", 0);

// The scenes the game runs. In progress: only the list's place is known.
struct cSceneListUnk {
    char mPad0[8];          // 0x0
    cScene* mScenes[3];     // 0x8

    cScene* GetScene(unsigned int i) {
        if (i <= 2)
            return mScenes[i];
        return 0;
    }
};
extern cSceneListUnk* lbl_8068B618;

// Built by the cBatterAI constructor: no batter AI or scene yet.
cBatterAICPU::cBatterAICPU()
{
    mBatterAI = 0;
    mScene = 0;
    mUnk38 = 0;
    Unk801D5CF0();
}

// cBatterAI::Init's call: keeps the batter AI and the scene, and the scene's mUnk700.
void cBatterAICPU::Unk801D03FC(cBatterAI* batterAI, cScene* scene)
{
    mBatterAI = batterAI;
    mScene = scene;
    mUnk34 = scene->mUnk700;
    mUnk38 = 0;
    mUnk28 = 0;
    Unk801D5CF0();
}

// Does nothing; cBatterAI's 0x801C2544 calls it.
void cBatterAICPU::Unk801D043C()
{
}

// Returns 1; fn_801D04C0 stores the result to mUnk44's first word.
int cBatterAICPU::Unk801D0C30()
{
    return 1;
}

// Occasionally queues a swing decision for a wide target when strategy bit 8 is clear.
void cBatterAICPU::DrawSwingForWidePitch()
{
    if (!mScene->mUnk700->mOffStrategy->HasStrategyFlag(8)) {
        int wide = 0;
        COORD2 target = mUnk34->mPitcherAI->GetTarget();
        if (target.x > 0.9f || target.x < -0.9f)
            wide = 1;
        if (target.y > 0.9f || target.y < -0.9f)
            wide = 1;
        if (wide) {
            float chance = 0.15f;
#line 323 "/mvp2004/source/common/ai/batter/batteraicpu.cpp"
            if (mScene->RandomFloat(1.0f, __FILE__, __LINE__) < chance) {
                mUnk44.mUnk14 = 1;
#line 327
                if (mScene->RandomFloat(1.0f, __FILE__, __LINE__) < 0.75f) {
                    mUnk44.mUnk1C = 1;
                    mUnk44.mUnk18 = 0;
                } else {
#line 341
                    mUnk44.mUnk18 = mScene->mRandom->Random(3, __FILE__, __LINE__) + 2;
                }
            }
        }
    }
}

// The difficulty of the batting side in the other scene.
int cBatterAICPU::GetOtherSceneDifficulty()
{
    cScene* scene = lbl_8068B618->GetScene(lbl_8068B618->GetScene(0) == mScene);
    return scene->mUnk6F8->mGameOptions->GetDifficulty(scene->GetBattingSide());
}

// The difficulty of the side that pitches to the CPU batter; 2 when no controller is assigned to
// that side.
int cBatterAICPU::GetPitchingSideDifficulty()
{
    int side = mScene->GetPitchingSide();
    return mScene->HasController(side) ? mScene->mUnk6F8->mGameOptions->GetDifficulty(side) : 2;
}

// Strategy bit 8 takes its empty-bases path only when none of the runner slots is occupied.
bool cBatterAICPU::HasEmptyBasesStrategyFlag()
{
    cScene* scene = mScene;
    if (!scene->mUnk700->mOffStrategy->HasStrategyFlag(8))
        return false;

    bool first = scene->GetPlayer(kSlotRunnerFirst) != 0;
    bool second = scene->GetPlayer(kSlotRunnerSecond) != 0;
    bool third = scene->GetPlayer(kSlotRunnerThird) != 0;
    bool occupied = first || second || third;
    return !occupied;
}

// Triggers the selected CPU swing when its strategy or ordinary timing gate opens.
int cBatterAICPU::SelectSwingAction(int* action, int* strategySwing, int* timingFlag)
{
    cScene* scene = mScene;
    bool strategy = scene->mUnk700->mOffStrategy->HasStrategyFlag(8);
    cBallActor* ball = scene->mBall;
    *strategySwing = 0;
    *timingFlag = 0;

    if (strategy) {
        if (!HasEmptyBasesStrategyFlag()) {
            bool ready = false;
            if (mBatterAI->mUnk28C.GetA() && (!mUnk38 || mUnk44.mUnk0))
                ready = true;
            if (ready) {
                *action = 2;
                return 1;
            }
        } else if (mUnk38 && mUnk44.mUnk0 && ball->mUnk38C == 2) {
            float remaining = ball->GetUnk41C() - ball->mFlightTime;
            if (remaining <= mUnk44.mUnk4 + 1.5 * (1.0f / 60.0f)) {
                *action = 1;
                *strategySwing = 1;
                *timingFlag = mUnk44.mUnk8;
                return 1;
            }
        }
    } else if (mUnk38 && mUnk44.mUnk0 && ball->mUnk38C == 2) {
        float remaining = ball->GetUnk41C() - ball->mFlightTime;
        if (remaining <= mUnk44.mUnk4 + 1.5 * (1.0f / 60.0f)) {
            *action = 1;
            *timingFlag = mUnk44.mUnk8;
            return 1;
        }
    }
    return 0;
}

// The decision can proceed before a swing is queued or once the ball clears the fallback check.
bool cBatterAICPU::CanUseSwingDecision()
{
    if (!mBatterAI->mUnk28C.GetA() || (mUnk38 && !mUnk44.mUnk0))
        return true;
    return mScene->mBall->Unk8018AD20() != 0;
}

// Whether the pitcher keeps throwing the same pitch; says so on screen when debug text is on.
int cBatterAICPU::HasObviousRepeatPitch()
{
    int repeat = mScene->mUnk6F8->mUnkC->mUnkC->mUnk174C;
    if (repeat)
        Unk80303CA0("CPU sees obvious repeat pitch", 3.0f, 0.6f, 0.38f);
    return repeat;
}

// Scores a point by the batter's hot and cold zones: 0, a third, two thirds or 1.
float cBatterAICPU::GetZoneScore(const COORD2& point)
{
    float score = 0.0f;
    int zone = mBatterAI->mUnk8.Unk801D7A3C(mBatterAI->mUnk8.Unk801D7998(point));
    if (fn_801A6DB8(mScene)->mUnk30)
        zone = 2;
    switch (zone) {
    case -1:
        score = 0.0f;
        break;
    case 0:
        score = 0.333333f;
        break;
    case 1:
        score = 0.666667f;
        break;
    case 2:
        score = 1.0f;
        break;
    }
    return score;
}

// How weak the pitcher's pitch is, from 0 to 1, made worse the higher the pitching side's
// difficulty.
float cBatterAICPU::GetPitchWeakness()
{
    float weakness = 1.0f - mUnk34->mPitcherAI->GetEffectiveness();
    const float scales[4] = {1.0f, 1.5f, 4.0f, 5.5f};
    weakness *= scales[GetPitchingSideDifficulty()];
    weakness = CLAMP(weakness, 0.0f, 1.0f);
    return weakness;
}

// Whether the pitcher missed the good portion of the meter.
int cBatterAICPU::IsPitchAccuracyLow()
{
    if (mUnk34->mPitcherAI->IsNotGoodAccuracy())
        return 1;
    return 0;
}

// How likely the CPU batter is to swing at a pitch it expects at point, before its last draw: one
// chance inside the strike zone and another outside it, moved by up to a quarter by the batter's
// tuning.
float cBatterAICPU::GetSwingChance(const COORD2& point)
{
    bool inZone = abs(point.x) <= 1.0f && abs(point.y) <= 1.0f;
    float chance = 0.0f;
    if (inZone)
        chance = Unk801D1994(point);
    else
        chance = Unk801D15C0(point);
    cPlayer* batter = mScene->GetCurrentBatter();
    chance += Interpolate(-0.25f, batter->GetTuningBlend(17), 0.25f);
    return chance;
}

// Draws whether the CPU batter swings at the pitch. It never swings at one it expects more than
// twice as far from the middle as the edge of the strike zone.
bool cBatterAICPU::DecideToSwing()
{
    COORD2 target = gZeroCoord2;
    COORD2 expected = gZeroCoord2;
    Unk801D0C38(&target, &expected);
    const float limit = 2.0f;
    if (abs(expected.x) > limit)
        return false;
    if (abs(expected.y) > limit)
        return false;
    float chance = GetSwingChance(expected);
#line 643
    return mScene->RandomFloat(1.0f, __FILE__, __LINE__) <= chance;
}

// Whether both components of the pitch target are within the central window.
bool cBatterAICPU::IsPitchTargetNearCenter()
{
    COORD2 target = mUnk34->mPitcherAI->GetTarget();
    float x = abs(target.x);
    float y = abs(target.y);
    if (x < 1.0f && y < 1.0f)
        return true;
    return false;
}

// Draws the first CPU swing factor between 0.7 and 1.0 and clears the second.
void cBatterAICPU::Unk801D34E4()
{
    cScene* scene = mScene;
    mUnk44.mUnkC =
#line 1362
        Interpolate(0.7f, scene->RandomFloat(1.0f, __FILE__, __LINE__), 1.0f);
    mUnk44.mUnk10 = 0.0f;
}

// Draws the two swing factors and independently chooses the first one's sign.
void cBatterAICPU::DrawSignedSwingFactors()
{
#line 1132
    mUnk44.mUnk10 = 0.75f + mScene->RandomFloat(0.25f, __FILE__, __LINE__);
#line 1135
    mUnk44.mUnkC = mScene->RandomFloat(1.0f, __FILE__, __LINE__);
#line 1137
    if (mScene->RandomFloat(1.0f, __FILE__, __LINE__) < 0.33f)
        mUnk44.mUnkC = -mUnk44.mUnkC;
}

// Starts the CPU timing state once the pitch prediction reaches its flight window.
void cBatterAICPU::CheckPitchFlightTime()
{
    if (!mUnk38 && mScene->mBall->mUnk38C == 2) {
        if (mScene->mBall->mFlightTime <= 1.0f / 30.0f || mScene->mBall->mFlightTime >= 0.5f)
            return;
        Unk801D04C0();
        mUnk38 = 1;
    }
}

// With mUnk38 and mUnk44.mUnk14 set: flag when mUnk44.mUnk1C is set, otherwise whether
// mUnk44.mUnk18 frames have passed since frame a. 0 when either is clear.
int cBatterAICPU::Unk801D5914(int a, int flag)
{
    if (mUnk38 && mUnk44.mUnk14) {
        if (mUnk44.mUnk1C) {
            if (flag)
                return 1;
            return 0;
        }
        return a + mUnk44.mUnk18 < mScene->mFrameCount;
    }
    return 0;
}

// With mUnk44.mUnk20 set, whether the scene's time in seconds (its frames at 60 Hz) has passed
// mUnk44.mUnk24.
int cBatterAICPU::Unk801D5974()
{
    if (mUnk44.mUnk20 && mUnk44.mUnk24 < mScene->GetFrameTime())
        return 1;
    return 0;
}

// Returns the two floats at 0xC and 0x10 of mUnk44 in a and b.
void cBatterAICPU::Unk801D5A50(float* a, float* b)
{
    *a = mUnk44.mUnkC;
    *b = mUnk44.mUnk10;
}

// Clears mUnk38 and mUnk44.
void cBatterAICPU::Unk801D5C1C()
{
    mUnk38 = 0;
    mUnk44.Clear();
}

// Runs Unk801D5CF0.
void cBatterAICPU::Unk801D5C5C()
{
    Unk801D5CF0();
}

// Clears mUnk38 and mUnk44, as Unk801D5C1C does.
void cBatterAICPU::Unk801D5C7C()
{
    mUnk38 = 0;
    mUnk44.Clear();
}

// Runs Unk801D5D00 (cBatterAI::OnEvent8017B4F8's call).
void cBatterAICPU::Unk801D5CBC()
{
    Unk801D5D00();
}

// Starts both sides' expected pitch speeds afresh.
void cBatterAICPU::Update()
{
    mExpectedSpeed.SetSpeed(
        mScene->mUnk700->mPitcherAI->GetAveragePitchSpeed(mScene->GetPitchingSide()),
        mScene->GetPitchingSide());
    mExpectedSpeed.SetSpeed(
        mScene->mUnk700->mPitcherAI->GetAveragePitchSpeed(mScene->GetBattingSide()),
        mScene->GetBattingSide());
}

// Starts the pitching side's expected pitch speed afresh.
void cBatterAICPU::ResetExpectedPitchSpeed()
{
    mExpectedSpeed.SetSpeed(
        mScene->mUnk700->mPitcherAI->GetAveragePitchSpeed(mScene->GetPitchingSide()),
        mScene->GetPitchingSide());
}

// Forgets the last swing decision and counts this pitch's speed in what the CPU batter expects of
// the side now pitching.
void cBatterAICPU::OnPitchReleased(const COORD3& position)
{
    mUnk38 = 0;
    mUnk44.Clear();
    float speed = Length(mScene->mBall->Unk80189618(0.0f)) * 0.05681818f;
    mExpectedSpeed.AddPitch(speed, mScene->GetPitchingSide());
}

// Returns mUnk3C in a and mUnk40 in b.
void cBatterAICPU::Unk801D5CDC(int* a, int* b)
{
    *a = mUnk3C;
    *b = mUnk40;
}

// Clears mUnk3C and mUnk40.
void cBatterAICPU::Unk801D5CF0()
{
    mUnk3C = 0;
    mUnk40 = 0;
}

// Clears mUnk38 and mUnk44 when the scene's mMode is set; cBatterAI's 0x801C2A40 calls it.
void cBatterAICPU::Unk801D5F2C()
{
    if (mScene->mMode) {
        mUnk38 = 0;
        mUnk44.Clear();
    }
}

// Sets mUnk44's two flags and its two floats at 0xC and 0x10 to 1, then its float at 0x4 to the
// batter AI's GetSwingTimingOffset of the first of those.
void cBatterAICPU::Unk801D63A8()
{
    mUnk44.mUnk0 = 1;
    mUnk44.mUnk8 = 1;
    mUnk44.mUnkC = 1.0f;
    mUnk44.mUnk10 = 1.0f;
    float value = mBatterAI->GetSwingTimingOffset(mUnk44.mUnkC);
    mUnk44.mUnk4 = value;
}

// Sets both swing factors to 1 and applies the stronger timing adjustment.
void cBatterAICPU::SetSwingTimingWithStrongAdjustment(int positive)
{
    mUnk44.mUnkC = mUnk44.mUnk10 = 1.0f;
    mUnk44.mUnk8 = mUnk44.mUnk0 = 1;
    float adjustment = mBatterAI->GetTimingWindow();
    float base = mBatterAI->GetSwingTimingOffset(mUnk44.mUnkC);
    float scale;
    if (positive)
        scale = 1.0f;
    else
        scale = -0.9f;
    mUnk44.mUnk4 = base + adjustment * scale;
}

// Sets both swing factors to 1 and applies the reduced timing adjustment.
void cBatterAICPU::SetSwingTimingWithReducedAdjustment(int positive)
{
    mUnk44.mUnk10 = mUnk44.mUnk0 = 1;
    mUnk44.mUnkC = mUnk44.mUnk8 = 1;
    float adjustment = mBatterAI->GetTimingWindow();
    float base = mBatterAI->GetSwingTimingOffset(mUnk44.mUnkC);
    float scale = positive ? 0.5f : -0.8f;
    mUnk44.mUnk4 = base + adjustment * scale;
}

// Draws the swing timing scale from -1.25 to 1.25 before applying the adjustment.
void cBatterAICPU::SetSwingTimingWithRandomAdjustment()
{
    mUnk44.mUnkC = mUnk44.mUnk10 = 1.0f;
    mUnk44.mUnk0 = 1;
    mUnk44.mUnk8 = 0;
    float adjustment = mBatterAI->GetTimingWindow();
    float base = mBatterAI->GetSwingTimingOffset(mUnk44.mUnkC);
    mUnk44.mUnk4 = base + adjustment *
#line 2609
        Interpolate(-1.25f, mScene->RandomFloat(1.0f, __FILE__, __LINE__), 1.25f);
}

// Uses a half-scale timing draw for this CPU swing.
void cBatterAICPU::SetSwingTimingWithSmallRandomAdjustment()
{
    mUnk44.mUnk8 = 1;
    float base = mBatterAI->GetSwingTimingOffset(mUnk44.mUnkC);
    float adjustment = mBatterAI->GetTimingWindow();
    mUnk44.mUnk4 = base + adjustment *
#line 2084
        Interpolate(-0.5f, mScene->RandomFloat(1.0f, __FILE__, __LINE__), 0.5f);
}

// Draws the second swing factor around the configured value and applies a half-scale timing draw.
void cBatterAICPU::SetSwingTimingWithRandomFactors()
{
    mUnk44.mUnk0 = 1;
    mUnk44.mUnk8 = 1;
    mUnk44.mUnk10 = Interpolate(lbl_8061CBDC - 0.1f,
#line 2591
        mScene->RandomFloat(1.0f, __FILE__, __LINE__), lbl_8061CBDC + 0.1f);
    mUnk44.mUnkC = 1.0f;
    float adjustment = mBatterAI->GetTimingWindow();
    float base = mBatterAI->GetSwingTimingOffset(mUnk44.mUnkC);
    mUnk44.mUnk4 = base + adjustment *
#line 2596
        Interpolate(-0.5f, mScene->RandomFloat(1.0f, __FILE__, __LINE__), 0.5f);
}

// Clears mUnk44's first and third words.
void cBatterAICPU::Unk801D67CC()
{
    mUnk44.mUnk0 = 0;
    mUnk44.mUnk8 = 0;
}

// Scores the current pitch against the five most recent pitches before recording it.
float cBatterAICPU::RecordPitchAndGetMixAdjustment(int pitchType, float targetDisplacement)
{
    int samePitch = 0;
    int sameLocation = 0;
    for (int i = 0; i < mUnk28; ++i) {
        const cBatterPitchSample& sample = mPitchHistory[i];
        if (pitchType == sample.mPitchType)
            ++samePitch;
        if (i >= mUnk28 - 3) {
            if ((targetDisplacement > 0.0f && sample.mTargetDisplacement > 0.0f) ||
                (targetDisplacement == 0.0f && sample.mTargetDisplacement == 0.0f))
                ++sameLocation;
        }
    }

    int sampleCount = mUnk28 < 1 ? 1 : mUnk28;
    float adjustment = 0.0f;
    if (sampleCount > 1) {
        float pitchFraction = (float)samePitch / sampleCount;
        float locationFraction = (float)sameLocation / (sampleCount > 3 ? 3 : sampleCount);
        adjustment = pitchFraction * 0.6f + locationFraction * 0.4f;
        adjustment = adjustment > 1.0f ? 1.0f : adjustment >= 0.0f ? adjustment : 0.0f;
        adjustment = Interpolate(-1.0f, adjustment, 1.0f);
    }

    if (++mUnk28 > 5) {
        for (int i = 1; i < 5; ++i)
            mPitchHistory[i - 1] = mPitchHistory[i];
        mUnk28 = 5;
    }
    (mPitchHistory + mUnk28)[-1].mPitchType = pitchType;
    (mPitchHistory + mUnk28)[-1].mTargetDisplacement = targetDisplacement;
    return adjustment;
}

// At or above the secondary threshold, clear the timing decision for this swing.
void cBatterAICPU::CheckUnkTiming(float primary, float secondary)
{
    if (secondary < lbl_8061CBE0)
        ChooseSwingTimingAdjustment(primary, secondary);
    else
        Unk801D67CC();
}

// Chooses the CPU swing timing adjustment from the primary and secondary pitch scores.
void cBatterAICPU::ChooseSwingTimingAdjustment(float primary, float secondary)
{
    if (primary < lbl_8061CBE4 * lbl_8061CBF4) {
        Unk801D63A8();
    } else if (primary < lbl_8061CBE8 * lbl_8061CBF4) {
        SetSwingTimingWithRandomFactors();
    } else if (primary < lbl_8061CBEC * lbl_8061CBF4) {
        SetSwingTimingWithReducedAdjustment(0);
    } else if (primary < lbl_8061CBF0 * lbl_8061CBF4) {
        float draw =
#line 2774
            mScene->RandomFloat(1.0f, __FILE__, __LINE__);
        if (draw < 0.1f)
            SetSwingTimingWithRandomAdjustment();
        else if (draw < 0.2f)
            SetSwingTimingWithRandomFactors();
        else
            SetSwingTimingWithStrongAdjustment(0);
    } else {
        float chance = secondary + 0.3f;
        chance = chance > 0.9f ? 0.9f : chance >= 0.0f ? chance : 0.0f;
        if (
#line 2794
            mScene->RandomFloat(1.0f, __FILE__, __LINE__) < chance)
            Unk801D67CC();
        else
            SetSwingTimingWithRandomAdjustment();
    }
}

// Scores pitch location separately from the accuracy, effectiveness and recent pitch mix.
void cBatterAICPU::ScorePitchForTiming(float* primary, float* secondary)
{
    cPlayer* batter = mScene->GetCurrentBatter();
    cPlayer* pitcher = mScene->GetPlayer(kSlotPitcher);
    cPitcherAI* pitcherAI = mUnk34->mPitcherAI;
    COORD2 target = pitcherAI->GetTarget();
    target.x = abs(target.x);
    target.y = abs(target.y);
    float displacement = target.y >= target.x ? target.y : target.x;
    displacement -= 1.0f;
    *secondary = displacement > 1.0f ? 1.0f : displacement >= 0.0f ? displacement : 0.0f;

    float accuracy = 1.0f - abs(pitcherAI->GetAccuracy());
    float effectiveness = abs(pitcherAI->GetEffectiveness());
    int pitchType = pitcherAI->GetUnkC();
    float pitchScore = abs(pitcherAI->GetBasePitchScore(pitcher->mInt708, pitchType));
    float batterScore = batter->mPartA0C.Unk8024F20C(batter->mIntA04, batter->mScene, batter->mInt708, 1);
    batterScore = batterScore > 1.0f ? 1.0f : batterScore >= 0.0f ? batterScore : 0.0f;
    batterScore *= batterScore;
    float mix = RecordPitchAndGetMixAdjustment(pitchType, *secondary);
    mix = mix > 1.0f ? 1.0f : mix >= -1.0f ? mix : -1.0f;

    *primary = accuracy * 0.525f + effectiveness * 0.425f + pitchScore * 0.05f;
    *primary -= Interpolate(-0.03f, batterScore, 0.04f);
    *primary -= mix * 0.07f;
    *primary = *primary > 1.0f ? 1.0f : *primary >= 0.0f ? *primary : 0.0f;
}

// Gets the two CPU timing inputs; a positive secondary input goes through the threshold check.
void cBatterAICPU::SelectUnkTiming()
{
    float primary = 0.0f;
    float secondary = 0.0f;
    ScorePitchForTiming(&primary, &secondary);
    if (secondary > 0.0f)
        CheckUnkTiming(primary, secondary);
    else
        ChooseSwingTimingAdjustment(primary, secondary);
}

// Expects 88 miles per hour of both sides.
cExpectedPitchSpeed::cExpectedPitchSpeed()
{
    SetSpeed(88.0f, 0);
    SetSpeed(88.0f, 1);
}

// Moves the side's expected speed 0.4 of the way to its previous pitch's speed, and keeps this
// pitch's speed for the next time.
void cExpectedPitchSpeed::AddPitch(float speed, int side)
{
    const float weight = 0.4f;
    mExpected[side] = mLast[side] * weight + mExpected[side] * (1.0f - weight);
    mLast[side] = speed;
}

// The speed expected of the side's pitcher.
float cExpectedPitchSpeed::GetSpeed(int side)
{
    return mExpected[side];
}

// Expects this speed of the side's pitcher, and counts it as the last pitch's.
void cExpectedPitchSpeed::SetSpeed(float speed, int side)
{
    mLast[side] = speed;
    mExpected[side] = speed;
}

cBatterTunable::cBatterTunable() : cTunables(0xC12D4655) {}

void cBatterTunable::Register()
{
    char name[100];
    int i;

    SetTag("bth");

    BeginGroup("LRInfluenceContactQuality");
    AddParsable("splinedata", "LRInfluence", &LRInfluence, "LRIntent,0,1,InfluenceOnContQual,0,1");
    EndGroup("LRInfluenceContactQuality");

    BeginGroup("TimingInfluenceContactQuality");
    AddParsable("splinedata", "TimingInfluence", &TimingInfluence,
              "Timing,0,1,InfluenceOnContQual,0,1");
    EndGroup("TimingInfluenceContactQuality");

    BeginGroup("ContQualInfluenceBallSpeed");
    AddParsable("splinedata", "ContQualInfluence", &ContQualInfluence,
              "ContactQuality,0,1,InfluenceOnBallSpeed,0,1");
    EndGroup("ContQualInfluenceBallSpeed");

    strcpy(ContactQualityFactors[0].mName, "Timing");
    strcpy(ContactQualityFactors[1].mName, "HotColdZone");
    strcpy(ContactQualityFactors[2].mName, "ContactAttr4Pitch");
    strcpy(ContactQualityFactors[3].mName, "LRIntent");
    strcpy(ContactQualityFactors[4].mName, "UDvsPitchType");
    strcpy(ContactQualityFactors[5].mName, "UDvsPitchLoc");
    BeginGroup("ContactQualityFactors");
    for (i = 0; i < 6; i++) {
        sprintf(name, "ContQuality_%s", ContactQualityFactors[i].mName);
        AddFloat(name, &ContactQualityFactors[i].mWeight, 0, "30");
    }
    for (i = 0; i < 6; i++) {
        sprintf(name, "ContQualityMinMod_%s", ContactQualityFactors[i].mName);
        AddFloat(name, &ContactQualityFactors[i].mMinMod, "0,2,.001", "0.0");
        sprintf(name, "ContQualityMaxMod_%s", ContactQualityFactors[i].mName);
        AddFloat(name, &ContactQualityFactors[i].mMaxMod, "0,2,.001", "0.0");
    }
    EndGroup("ContactQualityFactors");

    strcpy(PitchAttribs[0].mName, "PEffect");
    strcpy(PitchAttribs[1].mName, "PAccuracy");
    strcpy(PitchAttribs[2].mName, "PAttribs4Pitch");

    strcpy(BallDesiredUpDownAngleWeights[0].mName, "PitchLoc");
    strcpy(BallDesiredUpDownAngleWeights[1].mName, "PitchType");
    BeginGroup("BallDesiredUpDownAngleWeights");
    for (i = 0; i < 2; i++)
        AddFloat(BallDesiredUpDownAngleWeights[i].mName, &BallDesiredUpDownAngleWeights[i].mWeight, 0, "1");
    EndGroup("BallDesiredUpDownAngleWeights");

    strcpy(OutgoingBallSpeedWeights[0].mName, "BatterPower");
    strcpy(OutgoingBallSpeedWeights[1].mName, "ContactQuality_");
    strcpy(OutgoingBallSpeedWeights[2].mName, "AmountOfPull");
    strcpy(OutgoingBallSpeedWeights[3].mName, "PitchSpeed");
    BeginGroup("OutgoingBallSpeedWeights");
    for (i = 0; i < 4; i++) {
        AddFloat(OutgoingBallSpeedWeights[i].mName, &OutgoingBallSpeedWeights[i].mWeight, 0, "1");
        sprintf(name, "BallSpeedMinMod_%s", OutgoingBallSpeedWeights[i].mName);
        AddFloat(name, &OutgoingBallSpeedWeights[i].mMinMod, "0,2,.001", "0.0");
        sprintf(name, "BallSpeedMaxMod_%s", OutgoingBallSpeedWeights[i].mName);
        AddFloat(name, &OutgoingBallSpeedWeights[i].mMaxMod, "0,2,.001", "0.0");
    }
    EndGroup("OutgoingBallSpeedWeights");
}

cTunables* cBatterTunable::Create()
{
    return new (gMainHeap) cBatterTunable;
}

void cBatterTunable::Slot8()
{
}

cBatterTunable* cBatterTunable::Get()
{
    return (cBatterTunable*)cTunablesList::Get()->Find(0xC12D4655, gBatterTunablesName, 0);
}

float cBatterTunable::ContactQualityWeight(int i)
{
    return ContactQualityFactors[i].mWeight;
}

float cBatterTunable::ContactQualityMinMod(int i)
{
    return ContactQualityFactors[i].mMinMod;
}

float cBatterTunable::ContactQualityMaxMod(int i)
{
    return ContactQualityFactors[i].mMaxMod;
}

float cBatterTunable::UpDownAngleWeight(int i)
{
    return BallDesiredUpDownAngleWeights[i].mWeight;
}

float cBatterTunable::ContactQualityTotal()
{
    float total = 0.0f;
    for (int i = 0; i < 6; i++)
        total += ContactQualityWeight(i);
    return total;
}

float cBatterTunable::UpDownAngleTotal()
{
    float total = 0.0f;
    for (int i = 0; i < 2; i++)
        total += UpDownAngleWeight(i);
    return total;
}

float cBatterTunable::BallSpeedWeight(int i)
{
    return OutgoingBallSpeedWeights[i].mWeight;
}

float cBatterTunable::BallSpeedMinMod(int i)
{
    return OutgoingBallSpeedWeights[i].mMinMod;
}

float cBatterTunable::BallSpeedMaxMod(int i)
{
    return OutgoingBallSpeedWeights[i].mMaxMod;
}

float cBatterTunable::BallSpeedTotal()
{
    float total = 0.0f;
    for (int i = 0; i < 4; i++)
        total += BallSpeedWeight(i);
    return total;
}

// Clears the box labels and restores their fixed secondary indices.
void cBatterAIUnk8::Reset()
{
    for (int i = 0; i < 9; i++)
        mUnk0[i] = -1;

    SetUnk24(6, 6);
    SetUnk24(7, 2);
    SetUnk24(8, 8);
    SetUnk24(3, 3);
    SetUnk24(4, 0);
    SetUnk24(5, 4);
    SetUnk24(0, 5);
    SetUnk24(1, 1);
    SetUnk24(2, 7);
}

// Returns the key of the first entry whose box holds point (x from mUnk48's to mUnk90's, y from
// mUnk90's to mUnk48's), or -1 when none does.
int cBatterAIUnk8::Unk801D7998(COORD2 point)
{
    COORD2 a;
    COORD2 b;
    for (int key = 2; key < 11; key++) {
        a = mUnk90[key - 2];
        b = mUnk48[key - 2];
        if (point.x <= a.x && point.x >= b.x && point.y >= a.y && point.y <= b.y)
            return key;
    }
    return -1;
}

// Returns mUnk0 for key, or -1 for key -1.
int cBatterAIUnk8::Unk801D7A3C(int key)
{
    if (key == -1)
        return -1;
    return mUnk0[key - 2];
}

// Sets the two corners of key's box.
void cBatterAIUnk8::Unk801D7A5C(int key, COORD2 a, COORD2 b)
{
    mUnk90[key - 2] = a;
    mUnk48[key - 2] = b;
}

// Returns the two corners of key's box in a and b.
void cBatterAIUnk8::Unk801D7A88(int key, COORD2* a, COORD2* b)
{
    *a = mUnk90[key - 2];
    *b = mUnk48[key - 2];
}

// Sets mUnk0 for key to value.
void cBatterAIUnk8::Unk801D7AB4(int key, int value)
{
    mUnk0[key - 2] = value;
}

// Built by the cBatterAI constructor with the scene it is given.
cBatterAIUnkE0::cBatterAIUnkE0(cScene* scene)
{
    mScene = scene;
}

// Does nothing; cBatterAI::Init calls it.
void cBatterAIUnkE0::Unk801D7FC8()
{
}

// Clears mUnk34 (the AI manager's event 0x8017AFA0, through cBatterAI).
void cBatterAIUnkE0::Unk801D7FCC()
{
    mUnk34 = 0;
}

// Resets the member: mUnk4 to 6, the words from 0x8 to 0x1C and mUnk38 to 0, and the words from
// 0x20 to 0x30 to -1.
void cBatterAIUnkE0::Unk801D7FD8()
{
    mUnk4 = 6;
    mUnk8 = 0;
    mUnkC = 0;
    mUnk10 = 0;
    mUnk14 = 0;
    mUnk18 = 0;
    mUnk1C = 0;
    mUnk38 = 0;
    mUnk20 = -1;
    mUnk24 = -1;
    mUnk28 = -1;
    mUnk30 = -1;
    mUnk2C = -1;
}

// Sets mUnk4 to value.
void cBatterAIUnkE0::Unk801D801C(int value)
{
    mUnk4 = value;
}

// Stops the runner once the runners already watched and the outs make three; otherwise keeps the
// batter running, and any other runner when force is set.
void cBatterAIUnkE0::RefreshRunnerMovement(cPlayer* runner, int force)
{
    if (runner) {
        if (mScene->mUnk6F8->mRoster->mState.mOuts + mUnk34 > 2)
            runner->SetRunningFlag(0);
        else if (runner->mSlot == 9 || force)
            runner->SetRunningFlag(1);
    }
}

// Checks whether the stored destination is ahead of the runner's current slot.
bool cBatterAIUnkE0::IsRunnerAdvancingBase(cPlayer* runner)
{
    cPlayerPart58C& movement = *runner;
    int base = movement.mTargetBase;
    if (movement.mInt34 != -1)
        base = movement.mInt34;
    return base > RunnerSlotToBase(runner->mSlot);
}

// Whether a runner who matters to the batter is on the way to the next base: the ones mUnk8 and
// mUnkC pick out, from the lead runner back.
int cBatterAIUnkE0::IsAnyRunnerAdvancing()
{
    int advancing = 0;
    if ((mScene->mPlayers[9]->mFlag04_2 || mUnk38) && (mUnk8 || mUnkC)) {
        cRunnerAI* runners = mScene->mUnk700->mRunnerAI;
        for (cPlayer* runner = runners->GetLeadingRunnerBySlot(); runner;) {
            if (IsRunnerAdvancingBase(runner)) {
                advancing = 1;
                break;
            }
            if ((mUnk8 && runner->mSlot <= 9) || (mUnkC && runner->mSlot <= 10))
                runner = 0;
            else
                runner = runners->Unk80257DFC(runner, false);
        }
    }
    return advancing;
}

// Clears the batter's running flag when the two movement states allow it.
void cBatterAIUnkE0::UpdateBatterRunningFlag(cPlayer* runner)
{
    mUnk18 = 1;
    cPlayerPart58C& movement = *mScene->GetCurrentBatter();
    if (!movement.mFlag04_2 && !runner->mFlag04_0)
        movement.SetRunningFlag(0);
}

// Records the batter's selected base for the runner watch.
void cBatterAIUnkE0::Unk801D865C()
{
    cPlayer* batter = mScene->GetCurrentBatter();
    if (batter)
        mUnk2C = batter->mTargetBase;
}

// Records the runner destination once, then refreshes movement for the occupied bases.
void cBatterAIUnkE0::RecordRunnerDestination(cPlayer* runner, int base)
{
    cPlayer* batter = mScene->GetCurrentBatter();
    if (batter && mUnk20 == -1) {
        int destination;
        if (runner == batter)
            destination = base;
        else
            destination = batter->mTargetBase + 1;
        mUnk20 = destination;
        if (destination == 0)
            mUnk38 = 1;
        if (mUnk20 >= 0) {
            runner->SetRunningFlag(0);
            ++mUnk34;
            for (int slot = 10; slot <= 12; ++slot) {
                cPlayer* player = mScene->GetPlayer(slot);
                if (player)
                    RefreshRunnerMovement(player, 1);
            }
        }
    }
    mUnk1C = 1;
}

// Checks for an unassigned destination during the active running state.
int cBatterAIUnkE0::HasNoTargetBase()
{
    int result = 0;
    if (mUnk18 == 1) {
        cPlayerPart58C& movement = *mScene->GetCurrentBatter();
        if (movement.mFlag04_2)
            result = movement.mTargetBase == -1;
    }
    return result;
}
