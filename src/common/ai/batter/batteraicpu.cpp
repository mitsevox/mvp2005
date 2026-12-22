// batteraicpu.cpp: cBatterAICPU, the CPU batter, and the batter's tuning record cBatterTunable.
// Name: EA's path string "/mvp2004/source/common/ai/batter/batteraicpu.cpp" (the asserts'
// __FILE__). Built inside batter_all.cpp. cBatterTunable follows the last function with this file's
// asserts (0x801D6D30), and the CPU batter's helpers come after it. EA's random-call line numbers
// are set with #line.
#include "common/ai/batter/batteraicpu.h"
#include "common/ai/batter/batterai.h"
#include "common/animation/chooser.h"
#include "common/ai/pitcher/pitcherai.h"
#include "common/ai/player/player.h"
#include "common/ai/physics/ball.h"
#include "common/ai/runner/runnerai.h"
#include "common/ai/scenes/scene.h"
#include "common/ai/scenes/scenestates.h"
#include "common/ai/team/offstrategymgr.h"
#include "common/database/ingamedata/pitchlog.h"
#include "gc/exception/gameloop.h"
#include "unk/debugtext.h"
#include <stdio.h>
#include <string.h>

// One side's score in the home run showdown. In progress: only the members read here are known.
struct cShowdownScore {
    int mUnk0;     // 0x0
    int mDistance; // 0x4 how far its home runs have gone, in feet
    int mUnk8;     // 0x8
    int mPitches;  // 0xC the pitches it has had, this one included
};

// The score of the side that bats in the scene.
extern "C" cShowdownScore* fn_800ABDC4(cOverlayManager* overlays, cTPScene* scene);

// The debug menu's own hot and cold zones for every batter, and whether they are used.
extern int gOverrideBatterAttributes;
extern int gBatterZoneRatings[9];

// The debug menu's own aim and timing for the CPU batter, each with its switch. With the timing
// taken over the batter always swings, off by a draw between the two ends.
extern int gDebugHitActive;
extern int gOverrideCPUBatterTiming;
extern float gCPUTimingMin;
extern float gCPUTimingMax;
extern int gOverrideCPUBatterLRIntent;
extern float gLRIntent;
extern int gOverrideCPUBatterUDIntent;
extern float gUDIntent;

// The name the batter's tuning record is filed under.
static const unsigned int gBatterTunablesName = HashString("batterai", 0);

// The CPU batter's swings in mode 3. The middle of the up/down aim of a good swing.
float gGoodSwingUpDown = 0.4f;
// How far past the edge of the strike zone, to any side, a pitch has to be to be taken, in half
// zones.
float gTakePitchDistance = 0.3f;
// The highest score a pitch may have for each kind of swing: on time, near enough, late, and any
// of those. The scale moves them all.
float gPerfectSwingLimit = 0.61f;
float gGoodSwingLimit = 0.78f;
float gLateSwingLimit = 0.85f;
float gMixedSwingLimit = 0.9f;
float gSwingLimitScale = 1.0f;

// Built by the cBatterAI constructor: no batter AI or scene yet.
cBatterAICPU::cBatterAICPU()
{
    mBatterAI = 0;
    mScene = 0;
    mPlanned = 0;
    ClearStep();
}

// Ties the CPU batter to its batter AI and the scene, with no pitch planned for.
void cBatterAICPU::Init(cBatterAI* batterAI, cTPScene* scene)
{
    mBatterAI = batterAI;
    mScene = scene;
    mAIManager = scene->mUnk700;
    mPlanned = 0;
    mPitchCount = 0;
    ClearStep();
}

// Does nothing; cBatterAI::OnNewBatter calls it.
void cBatterAICPU::OnNewBatter()
{
}

// Starts the CPU timing state once the pitch prediction reaches its flight window.
void cBatterAICPU::CheckPitchFlightTime()
{
    if (!mPlanned && mScene->mBall->mAction == 2) {
        if (mScene->mBall->mFlightTime <= 1.0f / 30.0f || mScene->mBall->mFlightTime >= 0.5f)
            return;
        PlanSwing();
        mPlanned = 1;
    }
}

// Works out the CPU batter's swing at the pitch now in flight: whether to swing, where the bat
// goes and how well the swing is timed.
void cBatterAICPU::PlanSwing()
{
    mPlan.Clear();
    if (mScene->mMode == 3) {
        TimeSwingByPitchScore();
    } else if (mScene->mMode == 2) {
        mPlan.mSwings = DecideShowdownSwing();
        if (mPlan.mSwings) {
            DrawSignedSwingFactors();
            TimeShowdownSwing();
        }
    } else if (mScene->mMode == 7) {
        mPlan.mSwings = 1;
        mPlan.mTimed = 1;
#line 191 "/mvp2004/source/common/ai/batter/batteraicpu.cpp"
        mPlan.mUpDown = Interpolate(-1.0f, mScene->RandomFloat(1.0f, __FILE__, __LINE__), 1.0f);
        mPlan.mLeftRight = Interpolate(-1.0f, mScene->RandomFloat(1.0f, __FILE__, __LINE__), 1.0f);
        float base = mBatterAI->GetSwingTimingOffset(mPlan.mLeftRight);
        float window = mBatterAI->GetTimingWindow();
#line 196
        float miss = Interpolate(-0.8f, mScene->RandomFloat(1.0f, __FILE__, __LINE__), 0.8f);
        mPlan.mTiming = base + miss * window;
    } else {
        mPlan.mSwings = DecideSwing();
        if (mPlan.mSwings) {
            ChooseSwingAim();
            ChooseSwingTiming();
            DrawSwingForWidePitch();
        }
    }

    if (gOverrideCPUBatterLRIntent)
        mPlan.mLeftRight = gLRIntent;
    if (gOverrideCPUBatterUDIntent)
        mPlan.mUpDown = gUDIntent;

    if (gDebugHitActive || gOverrideCPUBatterTiming) {
        cOffStrategyMgr* strategy = mScene->mUnk700->mOffStrategy;
        bool first = mScene->GetPlayer(kSlotRunnerFirst) != 0;
        bool second = mScene->GetPlayer(kSlotRunnerSecond) != 0;
        bool stealing = (strategy->HasStrategyFlag(2) && second)
            || (strategy->HasStrategyFlag(1) && first);
        if (!stealing) {
            mPlan.mTimed = 1;
            mPlan.mSwings = 1;
            float base = mBatterAI->GetSwingTimingOffset(mPlan.mLeftRight);
            mPlan.mTiming = base;
            if (gOverrideCPUBatterTiming) {
                float window = mBatterAI->GetTimingWindow();
                float miss = Interpolate(gCPUTimingMin,
#line 263
                    mScene->RandomFloat(1.0f, __FILE__, __LINE__), gCPUTimingMax);
                mPlan.mTiming = base + miss * window;
            }
        }
    }
}

// Occasionally queues a swing decision for a wide target when strategy bit 8 is clear.
void cBatterAICPU::DrawSwingForWidePitch()
{
    if (!mScene->mUnk700->mOffStrategy->HasStrategyFlag(8)) {
        int wide = 0;
        COORD2 target = mAIManager->mPitcherAI->GetTarget();
        if (target.x > 0.9f || target.x < -0.9f)
            wide = 1;
        if (target.y > 0.9f || target.y < -0.9f)
            wide = 1;
        if (wide) {
            float chance = 0.15f;
#line 323
            if (mScene->RandomFloat(1.0f, __FILE__, __LINE__) < chance) {
                mPlan.mChecksSwing = 1;
#line 327
                if (mScene->RandomFloat(1.0f, __FILE__, __LINE__) < 0.75f) {
                    mPlan.mChecksPastPlane = 1;
                    mPlan.mCheckFrames = 0;
                } else {
#line 341
                    mPlan.mCheckFrames = mScene->mRandom->Random(3, __FILE__, __LINE__) + 2;
                }
            }
        }
    }
}

// The difficulty of the batting side in the other scene.
int cBatterAICPU::GetOtherSceneDifficulty()
{
    cTPScene* scene = gGameLoop->GetScene(gGameLoop->GetScene(0) == mScene);
    return scene->mBackend->mSettings->GetDifficulty(scene->GetBattingSide());
}

// The difficulty of the side that pitches to the CPU batter; 2 when no controller is assigned to
// that side.
int cBatterAICPU::GetPitchingSideDifficulty()
{
    int side = mScene->GetPitchingSide();
    return mScene->HasController(side) ? mScene->mBackend->mSettings->GetDifficulty(side) : 2;
}

// Whether to swing in the home run showdown: always. PlanSwing calls it.
int cBatterAICPU::DecideShowdownSwing()
{
    return 1;
}

// Where the pitch is going, and where the CPU batter thinks it is going. It reads the pitch wrong
// by up to half a strike zone, against the way the pitch breaks, and by less the better it hits
// this pitch, the weaker the pitch is and the more the pitcher repeats himself.
void cBatterAICPU::ReadPitch(COORD2* target, COORD2* expected)
{
    const float maxError = 0.49f;
    const float minError = 0.05f;
    cPitcherAI* pitcherAI = mAIManager->mPitcherAI;
    int pitch = pitcherAI->GetUnkC();
    *target = pitcherAI->GetTarget();
    float contact = mBatterAI->mPitchContact;
    float weakness = GetPitchWeakness();
    float skill = (contact + weakness) * 0.5f;
    skill *= Interpolate(1.0f, mScene->mBackend->mConditions->mPitchLog->GetPitchRepetition(), 1.2f);
    skill = CLAMP(skill, 0.0f, 1.0f);
    float error = Interpolate(minError, 1.0f - skill, maxError);
    const float breaks[16] = {0.0f, 0.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f,
                              0.0f, 1.0f, 0.0f, 1.0f, 1.0f, 0.0f, 1.0f, 0.0f};
    COORD2 direction = gZeroCoord2;
    if (breaks[pitch] != 0.0f) {
        direction = pitcherAI->GetPitchBreak(pitch);
        direction = Scale(direction, -1.0f);
    } else {
#line 464
        direction.x = mScene->RandomFloat(1.0f, __FILE__, __LINE__) + 0.1f;
        direction.y = mScene->RandomFloat(1.0f, __FILE__, __LINE__) + 0.1f;
#line 467
        if (mScene->RandomFloat(1.0f, __FILE__, __LINE__) > 0.5f)
            direction.x = -direction.x;
#line 471
        if (mScene->RandomFloat(1.0f, __FILE__, __LINE__) > 0.5f)
            direction.y = -direction.y;
    }
    *expected = Add(*target, Scale(Normalize(direction), error));
}

// Whether the pitcher keeps throwing the same pitch; says so on screen when debug text is on.
int cBatterAICPU::HasObviousRepeatPitch()
{
    int repeat = mScene->mBackend->mConditions->mPitchLog->mObviousPitch;
    if (repeat)
        ShowDebugText(3.0f, 0.6f, 0.38f, "CPU sees obvious repeat pitch");
    return repeat;
}

// Whether the pitcher missed the good portion of the meter.
int cBatterAICPU::IsPitchAccuracyLow()
{
    if (mAIManager->mPitcherAI->IsNotGoodAccuracy())
        return 1;
    return 0;
}

// Draws whether the CPU batter swings at a pitch the pitcher did not place well: always at one down
// the middle, or in the strike zone with two strikes, and else more often the better the batter's
// side is set to play. It is half as likely to swing at three balls and no strikes.
bool cBatterAICPU::DecideToSwingAtMissedPitch()
{
    int strikes = mScene->mBackend->mGame.mState->mState.mStrikes;
    int balls = mScene->mBackend->mGame.mState->mState.mBalls;
    COORD2 target = mAIManager->mUnk3A4->GetAdjustedPitchTarget();
    bool inZone = abs(target.x) < 1.0f && abs(target.y) < 1.0f;
    bool nearZone = abs(target.x) < 1.1f && abs(target.y) < 1.1f;
    bool overMiddle = abs(target.x) < 0.6f && abs(target.y) < 0.6f;
    if ((strikes == 2 && inZone) || overMiddle)
        return true;

    const float zoneChances[4] = {0.65f, 0.8f, 0.9f, 0.95f};
    const float nearChances[4] = {0.25f, 0.45f, 0.55f, 0.65f};
    int difficulty = GetPitchingSideDifficulty();
    float zoneChance = zoneChances[difficulty];
    float nearChance = nearChances[difficulty];
    if (balls == 3 && strikes == 0) {
        zoneChance *= 0.5f;
        nearChance *= 0.5f;
    }
    if (inZone) {
#line 573
        if (mScene->RandomFloat(1.0f, __FILE__, __LINE__) < zoneChance)
            return true;
    } else if (nearZone) {
#line 580
        if (mScene->RandomFloat(1.0f, __FILE__, __LINE__) < nearChance)
            return true;
    }
    return false;
}

// Draws whether the CPU batter swings at the pitch. It never swings at one it expects more than
// twice as far from the middle as the edge of the strike zone.
bool cBatterAICPU::DecideToSwing()
{
    COORD2 target = gZeroCoord2;
    COORD2 expected = gZeroCoord2;
    ReadPitch(&target, &expected);
    const float limit = 2.0f;
    if (abs(expected.x) > limit)
        return false;
    if (abs(expected.y) > limit)
        return false;
    float chance = GetSwingChance(expected);
#line 643
    return mScene->RandomFloat(1.0f, __FILE__, __LINE__) <= chance;
}

// How likely the CPU batter is to chase a pitch it expects at point, outside the strike zone.
float cBatterAICPU::GetChaseChance(const COORD2& point)
{
    int pitch = mAIManager->mPitcherAI->GetUnkC();
    cPlayer* batter = mScene->GetCurrentBatter();
    int group = GetPitchGroup(pitch);
    float chance = GetCountChaseChance(point);
    chance = CLAMP(chance, 0.0f, 1.0f);
    float result = chance;
    float chase = batter->mBattingRatings.GetChaseChance(batter->mPitcherHand, batter->mScene, group) * 0.01f;
    chase = CLAMP(chase, 0.0f, 1.0f);
    float impatience = 1.0f - batter->mBattingRatings.GetPlateDiscipline();
    impatience = CLAMP(impatience, 0.0f, 1.0f);
    float weight = (impatience + chase) * 0.5f;
    result *= Interpolate(0.9f, weight, 1.1f);
    float weakness = GetPitchWeakness();
    result *= Interpolate(0.75f, 1.0f - weakness, 1.0f);
    return result;
}

// Scores a point by the batter's hot and cold zones: 0, a third, two thirds or 1.
float cBatterAICPU::GetZoneScore(const COORD2& point)
{
    float score = 0.0f;
    int zone = mBatterAI->mZones.GetRating(mBatterAI->mZones.FindZone(point));
    if (mScene->GetRules()->mUnk30)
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

// Something more, from 0 to 1, that would help the CPU batter's timing. It never gives any.
float cBatterAICPU::GetTimingBonus()
{
    return 0.0f;
}

// How weak the pitcher's pitch is, from 0 to 1, made worse the higher the pitching side's
// difficulty.
float cBatterAICPU::GetPitchWeakness()
{
    float weakness = 1.0f - mAIManager->mPitcherAI->GetEffectiveness();
    const float scales[4] = {1.0f, 1.5f, 4.0f, 5.5f};
    weakness *= scales[GetPitchingSideDifficulty()];
    weakness = CLAMP(weakness, 0.0f, 1.0f);
    return weakness;
}

// How likely the CPU batter is to swing at a pitch it expects at point, inside the strike zone.
float cBatterAICPU::GetZoneSwingChance(const COORD2& point)
{
    int pitch = mAIManager->mPitcherAI->GetUnkC();
    cPlayer* batter = mScene->GetCurrentBatter();
    int group = GetPitchGroup(pitch);
    float base = GetCountZoneSwingChance(point);
    base = CLAMP(base, 0.0f, 1.0f);
    float chance = base;
    float zone = GetZoneScore(point);
    zone = CLAMP(zone, 0.0f, 1.0f);
    chance *= Interpolate(0.9f, zone, 1.1f);
    chance = CLAMP(chance, 0.0f, 1.0f);
    float swing = 1.0f - batter->mBattingRatings.GetTakeChance(batter->mPitcherHand, batter->mScene, group) * 0.01f;
    swing = CLAMP(swing, 0.0f, 1.0f);
    chance *= Interpolate(0.9f, swing, 1.1f);
    chance = CLAMP(chance, 0.0f, 1.0f);
    float weakness = GetPitchWeakness();
    chance *= Interpolate(1.0f, weakness, 1.12f);
    chance = CLAMP(chance, 0.0f, 1.0f);
    COORD2 target = mAIManager->mPitcherAI->GetTarget();
    if (abs(target.x) < 1.0f && abs(target.y) < 1.0f) {
        chance *= Interpolate(1.0f, mScene->mBackend->mConditions->mPitchLog->GetPitchRepetition(), 1.2f);
        chance = CLAMP(chance, 0.0f, 1.0f);
    }
    return chance;
}

// The chance of chasing a pitch at point, outside the strike zone, at this count: from the count's
// higher chance at the zone's edge down to its lower one three quarters of a zone away.
float cBatterAICPU::GetCountChaseChance(const COORD2& point)
{
    const float ranges[12][2] = {
        {0.0f, 0.3f}, {0.0f, 0.25f}, {0.0f, 0.2f}, {0.0f, 0.05f},
        {0.01f, 0.7f}, {0.01f, 0.65f}, {0.01f, 0.45f}, {0.0f, 0.35f},
        {0.05f, 0.75f}, {0.04f, 0.72f}, {0.03f, 0.67f}, {0.02f, 0.65f},
    };
    int count = mScene->mUnk700->GetPitchCountIndex();
    count = CLAMP(count, 0, 11);
    float x = CLAMP(abs(point.x) - 1.0f, 0.0f, 1.0f);
    float y = CLAMP(abs(point.y) - 1.0f, 0.0f, 1.0f);
    float distance = Sqrt(x * x + y * y);
    float reach = CLAMP(distance / 0.75f, 0.0f, 1.0f);
    float low = ranges[count][0];
    float high = ranges[count][1];
    return Interpolate(low, 1.0f - reach, high);
}

// The chance of swinging at a pitch at point, inside the strike zone, at this count: from the
// count's higher chance over the middle down to its lower one at the zone's edge.
float cBatterAICPU::GetCountZoneSwingChance(const COORD2& point)
{
    const float ranges[12][2] = {
        {0.5f, 0.9f}, {0.45f, 0.85f}, {0.35f, 0.75f}, {0.05f, 0.3f},
        {0.75f, 0.9f}, {0.7f, 0.9f}, {0.5f, 0.8f}, {0.3f, 0.85f},
        {0.9f, 1.0f}, {0.87f, 1.0f}, {0.82f, 1.0f}, {0.8f, 1.0f},
    };
    int count = mScene->mUnk700->GetPitchCountIndex();
    count = CLAMP(count, 0, 11);
    float low = ranges[count][0];
    float high = ranges[count][1];
    float x = CLAMP(abs(point.x), 0.0f, 1.0f);
    x = CLAMP(x - 0.3f, 0.0f, 0.7f) / 0.7f;
    float y = CLAMP(abs(point.y), 0.0f, 1.0f);
    y = CLAMP(y - 0.3f, 0.0f, 0.7f) / 0.7f;
    float xChance = Interpolate(low, 1.0f - x, high);
    float yChance = Interpolate(low, 1.0f - y, high);
    return (xChance + yChance) * 0.5f;
}

// How likely the CPU batter is to swing at a pitch it expects at point, before its last draw: one
// chance inside the strike zone and another outside it, moved by up to a quarter by the batter's
// tuning.
float cBatterAICPU::GetSwingChance(const COORD2& point)
{
    bool inZone = abs(point.x) <= 1.0f && abs(point.y) <= 1.0f;
    float chance = 0.0f;
    if (inZone)
        chance = GetZoneSwingChance(point);
    else
        chance = GetChaseChance(point);
    cPlayer* batter = mScene->GetCurrentBatter();
    chance += Interpolate(-0.25f, batter->GetTuningBlend(17), 0.25f);
    return chance;
}

// Whether the CPU batter swings, or bunts, at this pitch: what the play that is on calls for
// first, then how good the pitch is.
int cBatterAICPU::DecideSwing()
{
    cOffStrategyMgr* strategy = mScene->mUnk700->mOffStrategy;
    int balls = mScene->mBackend->mGame.mState->mState.mBalls;
    int strikes = mScene->mBackend->mGame.mState->mState.mStrikes;
    cPlayer* batter = mScene->GetCurrentBatter();
    if (batter
        && batter->mBattingRatings.GetPower(batter->mPitcherHand, batter->mScene, batter->mInt708, 1) < 0.7f
        && balls == 3 && strikes == 0)
        return 0;
    if (strikes != 2 && balls != 3
        && (strategy->HasStrategyFlag(2) || strategy->HasStrategyFlag(1)))
        return 0;
    if (strategy->HasStrategyFlag(4))
        return 1;

    COORD2 target = mAIManager->mUnk3A4->GetAdjustedPitchTarget();
    bool farOutside = Abs(target.x > 2.0f) || Abs(target.y > 2.0f);
    if (strategy->HasStrategyFlag(8)) {
        if (HasEmptyBasesStrategyFlag())
            return DecideToBuntForHit();
        return DecideToSacrifice();
    }
    if (HasObviousRepeatPitch())
        return IsPitchTargetNearCenter();
    if (IsPitchAccuracyLow())
        return DecideToSwingAtMissedPitch();
    return DecideToSwing();
}

// Whether both components of the pitch target are within the central window.
bool cBatterAICPU::IsPitchTargetNearCenter()
{
    COORD2 target = mAIManager->mPitcherAI->GetTarget();
    float x = abs(target.x);
    float y = abs(target.y);
    if (x < 1.0f && y < 1.0f)
        return true;
    return false;
}

// Draws whether the CPU batter bunts for a hit, with nobody on base: always at a pitch near the
// middle, nearly always at one in the strike zone and a quarter of the time at one outside it.
bool cBatterAICPU::DecideToBuntForHit()
{
    COORD2 target = mAIManager->mPitcherAI->GetTarget();
    float x = abs(target.x);
    float y = abs(target.y);
    if (x < 0.5f && y < 0.5f)
        return true;
    if (x < 1.0f && y < 1.0f) {
#line 1075
        if (mScene->RandomFloat(1.0f, __FILE__, __LINE__) < 0.95f)
            return true;
    } else {
#line 1083
        if (mScene->RandomFloat(1.0f, __FILE__, __LINE__) < 0.25f)
            return true;
    }
    return false;
}

// Draws whether the CPU batter bunts to move the runners up, as DecideToBuntForHit does but with
// more of the strike zone taken as certain.
bool cBatterAICPU::DecideToSacrifice()
{
    COORD2 target = mAIManager->mPitcherAI->GetTarget();
    float x = abs(target.x);
    float y = abs(target.y);
    if (x < 0.8f && y < 0.8f)
        return true;
    if (x < 1.0f && y < 1.0f) {
#line 1110
        if (mScene->RandomFloat(1.0f, __FILE__, __LINE__) < 0.95f)
            return true;
    } else {
#line 1118
        if (mScene->RandomFloat(1.0f, __FILE__, __LINE__) < 0.25f)
            return true;
    }
    return false;
}

// Draws the two swing factors and independently chooses the first one's sign.
void cBatterAICPU::DrawSignedSwingFactors()
{
#line 1132
    mPlan.mUpDown = 0.75f + mScene->RandomFloat(0.25f, __FILE__, __LINE__);
#line 1135
    mPlan.mLeftRight = mScene->RandomFloat(1.0f, __FILE__, __LINE__);
#line 1137
    if (mScene->RandomFloat(1.0f, __FILE__, __LINE__) < 0.33f)
        mPlan.mLeftRight = -mPlan.mLeftRight;
}

// Aims a swing at a pitch the pitcher keeps repeating: the way the pitch is hit best, give or take
// a tenth, and up a quarter of the time or anywhere.
void cBatterAICPU::AimAtRepeatPitch()
{
    COORD2 target = mAIManager->mUnk3A4->GetAdjustedPitchTarget();
    float side = -CLAMP(target.x, -1.0f, 1.0f);
#line 1159
    mPlan.mLeftRight = side + Interpolate(-0.1f, mScene->RandomFloat(1.0f, __FILE__, __LINE__), 0.1f);
    if (mScene->GetCurrentBatter()->SceneSlot4())
        mPlan.mLeftRight = -mPlan.mLeftRight;
#line 1167
    if (mScene->RandomFloat(1.0f, __FILE__, __LINE__) < 0.25f)
        mPlan.mUpDown = 1.0f;
    else
#line 1173
        mPlan.mUpDown = Interpolate(-1.0f, mScene->RandomFloat(1.0f, __FILE__, __LINE__), 1.0f);
}

// Aims a swing at a pitch the pitcher did not place well: about the way the pitch is hit best, and
// anywhere but straight down.
void cBatterAICPU::AimAtMissedPitch()
{
    COORD2 target = mAIManager->mUnk3A4->GetAdjustedPitchTarget();
    float side = -CLAMP(target.x, -1.0f, 1.0f);
    float amount = abs(side);
    mPlan.mLeftRight = mScene->RandomizeClampedValue(amount, 0.35f);
    if (side < 0.0f)
        mPlan.mLeftRight = -mPlan.mLeftRight;
    if (mScene->GetCurrentBatter()->SceneSlot4())
        mPlan.mLeftRight = -mPlan.mLeftRight;
#line 1207
    mPlan.mUpDown = Interpolate(-0.8f, mScene->RandomFloat(1.0f, __FILE__, __LINE__), 1.0f);
}

// How close to its best the CPU batter aims its swing, from 0 to 1: by the difficulty, luck, how
// weak the pitch is and how much the pitcher repeats himself. A very good pitch fools it one time
// in four.
float cBatterAICPU::DrawAimAccuracy()
{
    float accuracy = 0.0f;
    bool fooled = false;
    if (mAIManager->mPitcherAI->GetEffectiveness() > 0.75f)
#line 1232
        fooled = mScene->RandomFloat(1.0f, __FILE__, __LINE__) < 0.25f;
    if (fooled) {
#line 1240
        accuracy = mScene->RandomFloat(0.35f, __FILE__, __LINE__);
    } else {
        const float levels[4] = {0.4f, 0.7f, 0.85f, 0.95f};
        accuracy = levels[GetPitchingSideDifficulty()];
        float contact = mBatterAI->mPitchContact;
        contact = CLAMP(contact, 0.0f, 1.0f);
#line 1260
        accuracy *= Interpolate(0.8f, mScene->RandomFloat(1.0f, __FILE__, __LINE__), 1.2f);
        accuracy = CLAMP(accuracy, 0.0f, 1.0f);
        accuracy = mScene->RandomizeClampedValue(accuracy, 0.25f);
        accuracy = CLAMP(accuracy, 0.0f, 1.0f);
        float weakness = GetPitchWeakness();
        weakness = CLAMP(weakness, 0.0f, 1.0f);
        accuracy *= Interpolate(1.0f, weakness, 1.35f);
        accuracy *= Interpolate(1.0f, mScene->mBackend->mConditions->mPitchLog->GetPitchRepetition(), 1.3f);
        accuracy = CLAMP(accuracy, 0.0f, 1.0f);
    }
    return accuracy;
}

// Aims an ordinary swing: the way the pitch is hit best, less how far off the CPU batter is, and
// up seven times in ten.
void cBatterAICPU::AimSwing()
{
    int side = mScene->GetCurrentBatter()->Unk80256AF8();
    COORD2 target = mAIManager->mUnk3A4->GetAdjustedPitchTarget();
    float best = -CLAMP(target.x, -1.0f, 1.0f);
    float accuracy = DrawAimAccuracy();
    float error = Interpolate(0.0f, 1.0f - accuracy, 1.7f);
    mPlan.mLeftRight = best > 0.0f ? best - error : best + error;
    if (side)
        mPlan.mLeftRight = -mPlan.mLeftRight;
    mPlan.mLeftRight = CLAMP(mPlan.mLeftRight, -1.0f, 1.0f);
#line 1333
    float draw = mScene->RandomFloat(1.0f, __FILE__, __LINE__);
    if (draw < 0.3f)
#line 1337
        mPlan.mUpDown = Interpolate(-1.0f, mScene->RandomFloat(1.0f, __FILE__, __LINE__), 0.3f);
    else if (draw < 0.6f)
#line 1342
        mPlan.mUpDown = Interpolate(0.3f, mScene->RandomFloat(1.0f, __FILE__, __LINE__), 0.6f);
    else if (draw < 0.8f)
#line 1347
        mPlan.mUpDown = Interpolate(0.6f, mScene->RandomFloat(1.0f, __FILE__, __LINE__), 1.0f);
    else
        mPlan.mUpDown = 1.0f;
}

// Aims a bunt for a hit: level, and well to one side.
void cBatterAICPU::AimBuntForHit()
{
    cTPScene* scene = mScene;
    mPlan.mLeftRight =
#line 1362
        Interpolate(0.7f, scene->RandomFloat(1.0f, __FILE__, __LINE__), 1.0f);
    mPlan.mUpDown = 0.0f;
}

// Aims a sacrifice bunt: down the first-base line with a runner on second or the third baseman
// charging, and most of the time down the third-base line otherwise.
void cBatterAICPU::AimSacrifice()
{
    mPlan.mLeftRight = 0.9f;
    mPlan.mUpDown = -0.2f;
    bool runnerOnSecond = mScene->mPlayers[kSlotRunnerSecond] != 0;
    cPlayer* batter = mScene->GetCurrentBatter();
    if (batter) {
        bool charging = false;
        cPlayer* thirdBaseman = mScene->mPlayers[POSITION_THIRD_BASE];
        if (thirdBaseman) {
            float distanceSquared =
                FlatLengthSquared(Subtract(thirdBaseman->GetPosition(), GetBasePosition(3)));
            charging = distanceSquared < 1080.0f * 1080.0f;
        }
        if (runnerOnSecond || charging) {
            mPlan.mLeftRight = 0.95f;
        } else {
#line 1392
            float draw = mScene->RandomFloat(1.0f, __FILE__, __LINE__);
            if (draw < 0.65f) {
                mPlan.mLeftRight = -0.95f;
            } else {
                mPlan.mLeftRight = 0.8f;
                mPlan.mUpDown = 0.5f;
            }
        }
        if (!batter->Unk80256AF8())
            mPlan.mLeftRight = -mPlan.mLeftRight;
    }
}

// Strategy bit 8 takes its empty-bases path only when none of the runner slots is occupied.
bool cBatterAICPU::HasEmptyBasesStrategyFlag()
{
    cTPScene* scene = mScene;
    if (!scene->mUnk700->mOffStrategy->HasStrategyFlag(8))
        return false;

    bool first = scene->GetPlayer(kSlotRunnerFirst) != 0;
    bool second = scene->GetPlayer(kSlotRunnerSecond) != 0;
    bool third = scene->GetPlayer(kSlotRunnerThird) != 0;
    bool occupied = first || second || third;
    return !occupied;
}

// Aims the swing or bunt at this pitch: by the play that is on, or by how good the pitch is and
// then by the direction the play calls for.
void cBatterAICPU::ChooseSwingAim()
{
    cOffStrategyMgr* strategy = mScene->mUnk700->mOffStrategy;
    if (strategy->HasStrategyFlag(8)) {
        if (HasEmptyBasesStrategyFlag())
            AimBuntForHit();
        else
            AimSacrifice();
        return;
    }

    if (HasObviousRepeatPitch())
        AimAtRepeatPitch();
    else if (IsPitchAccuracyLow())
        AimAtMissedPitch();
    else
        AimSwing();

    if (strategy->HasStrategyFlag(4)) {
#line 1468
        mPlan.mUpDown = Interpolate(-1.0f, mScene->RandomFloat(1.0f, __FILE__, __LINE__), -0.2f);
    } else if (strategy->HasStrategyFlag(0x10)) {
#line 1473
        mPlan.mUpDown = Interpolate(0.75f, mScene->RandomFloat(1.0f, __FILE__, __LINE__), 1.0f);
    } else if (strategy->HasStrategyFlag(0x20)) {
#line 1478
        float side = Interpolate(0.6f, mScene->RandomFloat(1.0f, __FILE__, __LINE__), 1.0f);
        if (mScene->GetCurrentBatter()->SceneSlot4())
            side = -side;
        mPlan.mLeftRight = side;
#line 1486
        mPlan.mUpDown = Interpolate(-0.5f, mScene->RandomFloat(1.0f, __FILE__, __LINE__), 0.2f);
    }
}

// The chance the CPU batter times its swing at this pitch, by where the pitch is and the
// difficulty: outside the strike zone it falls off with the distance from the zone, and inside it
// from the middle to the edge.
float cBatterAICPU::GetTimingChanceForTarget()
{
    COORD2 target = mAIManager->mUnk3A4->GetAdjustedPitchTarget();
    float x = abs(target.x);
    float y = abs(target.y);
    float chance = 0.0f;
    if (x > 1.0f || y > 1.0f) {
        const float ranges[4][2] = {{0.2f, 0.4f}, {0.3f, 0.5f}, {0.4f, 0.6f}, {0.5f, 0.7f}};
        int difficulty = GetPitchingSideDifficulty();
        float low = ranges[difficulty][0];
        float high = ranges[difficulty][1];
        float outsideX = CLAMP(x - 1.0f, 0.0f, 1.0f);
        float outsideY = CLAMP(y - 1.0f, 0.0f, 1.0f);
        float distance = Sqrt(outsideX * outsideX + outsideY * outsideY);
        float reach = CLAMP(distance / 1.5f, 0.0f, 1.0f);
        chance = Interpolate(low, 1.0f - reach, high);
    } else {
        const float ranges[4][2] = {{0.4f, 0.7f}, {0.5f, 0.8f}, {0.6f, 0.9f}, {0.7f, 0.95f}};
        int difficulty = GetPitchingSideDifficulty();
        float low = ranges[difficulty][0];
        float high = ranges[difficulty][1];
        float edgeX = CLAMP(abs(target.x), 0.0f, 1.0f);
        edgeX = CLAMP(edgeX - 0.3f, 0.0f, 0.7f) / 0.7f;
        float edgeY = CLAMP(abs(target.y), 0.0f, 1.0f);
        edgeY = CLAMP(edgeY - 0.3f, 0.0f, 0.7f) / 0.7f;
        float xChance = Interpolate(low, 1.0f - edgeX, high);
        float yChance = Interpolate(low, 1.0f - edgeY, high);
        chance = (xChance + yChance) * 0.5f;
    }
    return chance;
}

// How close to perfect the CPU batter times a swing it has timed, from 0 to 1: as DrawAimAccuracy
// works out the aim, but by the batter's ability against this pitch too.
float cBatterAICPU::DrawTimingAccuracy()
{
    float accuracy = 0.0f;
    bool fooled = false;
    if (mAIManager->mPitcherAI->GetEffectiveness() > 0.75f)
#line 1574
        fooled = mScene->RandomFloat(1.0f, __FILE__, __LINE__) < 0.25f;
    if (fooled) {
#line 1582
        accuracy = mScene->RandomFloat(0.3f, __FILE__, __LINE__);
    } else {
        const float levels[4] = {0.4f, 0.7f, 0.85f, 0.95f};
        accuracy = levels[GetPitchingSideDifficulty()];
        accuracy = CLAMP(accuracy, 0.0f, 1.0f);
        float contact = mBatterAI->mPitchContact;
        contact = CLAMP(contact, 0.0f, 1.0f);
        accuracy *= Interpolate(0.8f, contact, 1.2f);
        accuracy = mScene->RandomizeClampedValue(accuracy, 0.25f);
        accuracy = CLAMP(accuracy, 0.0f, 1.0f);
        float weakness = GetPitchWeakness();
        weakness = CLAMP(weakness, 0.0f, 1.0f);
        accuracy *= Interpolate(1.0f, weakness, 1.25f);
        accuracy *= Interpolate(1.0f, mScene->mBackend->mConditions->mPitchLog->GetPitchRepetition(), 1.2f);
        accuracy = CLAMP(accuracy, 0.0f, 1.0f);
    }
    return accuracy;
}

// Times the CPU batter's swing in the home run showdown. It keeps the game close: it swings better
// the more home runs of its opponent's average distance it would take to hit a mile, and worse the
// fewer.
void cBatterAICPU::TimeShowdownSwing()
{
    float base = mBatterAI->GetSwingTimingOffset(mPlan.mLeftRight);
    float window = mBatterAI->GetTimingWindow();
    float expected = mExpectedSpeed.GetSpeed(mScene->GetPitchingSide());
    float speed = Length(mScene->mBall->GetVelocityAfter(0.0f)) * 0.05681818f;
    int difficulty = GetOtherSceneDifficulty();
    float par = 15.0f;
    switch (difficulty) {
    case 0:
        par = 25.0f;
        break;
    case 1:
        par = 20.0f;
        break;
    case 2:
        par = 15.0f;
        break;
    case 3:
        par = 10.0f;
        break;
    }
    cPlayer* batter = mScene->GetCurrentBatter();
    if (batter) {
        float againstLefty = batter->mBattingRatings.GetPower(1, batter->mScene, batter->mInt708, 1);
        float againstRighty = batter->mBattingRatings.GetPower(0, batter->mScene, batter->mInt708, 1);
        float power = againstRighty >= againstLefty ? againstRighty : againstLefty;
        par *= Interpolate(0.85f, 1.0f - power, 1.15f);
    }

    float shortest = 202.0f;
    float longest = 432.0f;
    cShowdownScore* score = fn_800ABDC4(lbl_80619D10, mScene);
    int swings = score->mPitches - 1;
    if (swings <= 0)
        swings = 1;
    float average = (float)score->mDistance / (float)swings;
    float needed = 5280.0f / average;
    float lead = needed - par;
    float skill = 0.5f;
    if (lead > 2.0f) {
        skill = 1.0f;
    } else if (lead < -2.0f) {
        skill = 0.0f;
    } else {
        float share = (average - shortest) / (longest - shortest);
        skill -= share - skill;
        skill = CLAMP(skill, 0.0f, 1.0f);
    }

    mPlan.mTimed = 1;
    const float worst = 0.5f;
    const float bestChance = 0.0f;
    float missChance = Interpolate(worst, skill, bestChance);
#line 1737
    if (mScene->RandomFloat(1.0f, __FILE__, __LINE__) < missChance) {
#line 1740
        if (mScene->RandomFloat(1.0f, __FILE__, __LINE__) > 0.5f) {
            mPlan.mTimed = 0;
#line 1744
            mPlan.mTiming = base + window * Interpolate(-1.1f, mScene->RandomFloat(1.0f, __FILE__, __LINE__), 1.1f);
        } else {
#line 1749
            float miss = (mScene->RandomFloat(0.5f, __FILE__, __LINE__) + 0.5f) * window;
            if (expected > speed)
                mPlan.mTiming = base + miss;
            else
                mPlan.mTiming = base - miss;
        }
    } else {
        float accuracy = mScene->RandomizeClampedValue(skill, 0.1f);
        float miss = (1.0f - accuracy) * window;
        if (expected > speed)
            mPlan.mTiming = base + miss;
        else
            mPlan.mTiming = base - miss;
    }
}

// Times an ordinary swing. The chance of timing it comes from where the pitch is, the batter's hot
// zones and ability against the pitch, how weak the pitch is and how much the pitcher repeats
// himself. A missed swing misses early or late as the pitch is slower or faster than expected, and
// by more the further its speed is from that.
void cBatterAICPU::TimeSwing()
{
    cBallActor* ball = mScene->mBall;
    float expected = mExpectedSpeed.GetSpeed(mScene->GetPitchingSide());
    float speed = Length(ball->GetVelocityAfter(0.0f)) * 0.05681818f;
    float surprise = abs(expected - speed) * (1.0f / 12.0f);
    surprise = CLAMP(surprise, 0.0f, 1.0f);
    cPlayer* pitcher = mScene->GetPlayer(kSlotPitcher);
    if (pitcher)
        pitcher->Unk80256A90();
    float chance = 0.0f;
    float zone = GetTimingChanceForTarget();
    zone = CLAMP(zone, 0.0f, 1.0f);
    chance = zone;
    COORD2 target = mAIManager->mPitcherAI->GetTarget();
    float hot = GetZoneScore(target);
    hot = CLAMP(hot, 0.0f, 1.0f);
    chance *= Interpolate(0.95f, hot, 1.05f);
    chance = CLAMP(chance, 0.0f, 1.0f);
    float contact = mBatterAI->mPitchContact;
    contact = CLAMP(contact, 0.0f, 1.0f);
    chance *= Interpolate(0.7f, contact, 1.3f);
    chance = CLAMP(chance, 0.0f, 1.0f);
    float weakness = GetPitchWeakness();
    weakness = CLAMP(weakness, 0.0f, 1.0f);
    chance *= Interpolate(1.0f, weakness, 1.3f);
    chance = CLAMP(chance, 0.0f, 1.0f);
    float bonus = GetTimingBonus();
    bonus = CLAMP(bonus, 0.0f, 1.0f);
    chance *= Interpolate(1.0f, bonus, 1.4f);
    chance = CLAMP(chance, 0.0f, 1.0f);
    float repetition = mScene->mBackend->mConditions->mPitchLog->GetPitchRepetition();
    repetition = CLAMP(repetition, 0.0f, 1.0f);
    chance *= Interpolate(1.0f, repetition, 1.35f);
    chance = CLAMP(chance, 0.0f, 1.0f);

    mPlan.mTimed = 0;
#line 1888
    if (mScene->RandomFloat(1.0f, __FILE__, __LINE__) < chance)
        mPlan.mTimed = 1;
    float base = mBatterAI->GetSwingTimingOffset(mPlan.mLeftRight);
    float window = mBatterAI->GetTimingWindow();
    if (mPlan.mTimed) {
        float accuracy = DrawTimingAccuracy();
        float miss = (1.0f - accuracy) * window;
        if (expected > speed)
            mPlan.mTiming = base + miss;
        else
            mPlan.mTiming = base - miss;
    } else {
#line 1947
        if (surprise + 0.2f > mScene->RandomFloat(1.0f, __FILE__, __LINE__)) {
#line 1950
            float miss = mScene->RandomFloat(0.3f, __FILE__, __LINE__) + 1.01f;
            if (expected > speed)
                mPlan.mTiming = base + miss * window;
            else
                mPlan.mTiming = base - miss * window;
        } else {
#line 1965
            float miss = mScene->RandomFloat(0.3f, __FILE__, __LINE__) + 0.1f;
            if (expected > speed)
                mPlan.mTiming = base + miss * window;
            else
                mPlan.mTiming = base - miss * window;
        }
    }
}

// Times a swing at a pitch the pitcher keeps repeating: nearly always, and close to perfect.
void cBatterAICPU::TimeSwingAtRepeatPitch()
{
    const float chances[4] = {0.8f, 0.9f, 0.95f, 0.98f};
    float chance = chances[GetPitchingSideDifficulty()];
    float contact = mBatterAI->mPitchContact;
    chance *= Interpolate(0.9f, contact, 1.1f);
    COORD2 target = mAIManager->mPitcherAI->GetTarget();
    if (abs(target.x) < 0.4f && abs(target.y) < 0.4f)
        chance *= 1.25f;
    chance = CLAMP(chance, 0.0f, 0.98f);
#line 2013
    if (mScene->RandomFloat(1.0f, __FILE__, __LINE__) < chance)
        mPlan.mTimed = 1;
    float base = mBatterAI->GetSwingTimingOffset(mPlan.mLeftRight);
    float window = mBatterAI->GetTimingWindow();
#line 2021
    mPlan.mTiming = base + window * Interpolate(-0.2f, mScene->RandomFloat(1.0f, __FILE__, __LINE__), 0.2f);
}

// Times a swing at a pitch the pitcher did not place well: more often than an ordinary swing, but
// further off than at a repeated pitch.
void cBatterAICPU::TimeSwingAtMissedPitch()
{
    const float chances[4] = {0.75f, 0.8f, 0.9f, 0.95f};
    float chance = chances[GetPitchingSideDifficulty()];
    float contact = mBatterAI->mPitchContact;
    chance *= Interpolate(0.8f, contact, 1.1f);
    COORD2 target = mAIManager->mPitcherAI->GetTarget();
    if (abs(target.x) < 0.4f && abs(target.y) < 0.4f)
        chance *= 1.25f;
    chance = CLAMP(chance, 0.0f, 0.98f);
#line 2058
    if (mScene->RandomFloat(1.0f, __FILE__, __LINE__) < chance)
        mPlan.mTimed = 1;
    float base = mBatterAI->GetSwingTimingOffset(mPlan.mLeftRight);
    float window = mBatterAI->GetTimingWindow();
#line 2066
    mPlan.mTiming = base + window * Interpolate(-0.6f, mScene->RandomFloat(1.0f, __FILE__, __LINE__), 0.6f);
}

// Uses a half-scale timing draw for this CPU swing.
void cBatterAICPU::SetSwingTimingWithSmallRandomAdjustment()
{
    mPlan.mTimed = 1;
    float base = mBatterAI->GetSwingTimingOffset(mPlan.mLeftRight);
    float adjustment = mBatterAI->GetTimingWindow();
    mPlan.mTiming = base + adjustment *
#line 2084
        Interpolate(-0.5f, mScene->RandomFloat(1.0f, __FILE__, __LINE__), 0.5f);
}

// Times the swing at this pitch. A swing that is not timed also goes the wrong way three times in
// four when the pitch is near the edge of the zone.
void cBatterAICPU::ChooseSwingTiming()
{
    if (HasEmptyBasesStrategyFlag())
        SetSwingTimingWithSmallRandomAdjustment();
    else if (HasObviousRepeatPitch())
        TimeSwingAtRepeatPitch();
    else if (IsPitchAccuracyLow())
        TimeSwingAtMissedPitch();
    else
        TimeSwing();

    if (!mPlan.mTimed) {
        int side = mScene->GetCurrentBatter()->Unk80256AF8();
        COORD2 target = mAIManager->mUnk3A4->GetAdjustedPitchTarget();
        float best = -CLAMP(target.x, -1.0f, 1.0f);
        if (side)
            best = -best;
        bool right = true;
        if (abs(best) > 0.85f)
#line 2133
            right = mScene->RandomFloat(1.0f, __FILE__, __LINE__) >= 0.25f;
        if (right)
            mPlan.mLeftRight = best;
        else
            mPlan.mLeftRight = -best;
    }
}

// Whether it is time to hold up a swing that began at startFrame, when the plan is to: a few frames
// in, or only once the bat has crossed the front of the plate.
int cBatterAICPU::ShouldCheckSwing(int startFrame, int brokePlane)
{
    if (mPlanned && mPlan.mChecksSwing) {
        if (mPlan.mChecksPastPlane) {
            if (brokePlane)
                return 1;
            return 0;
        }
        return startFrame + mPlan.mCheckFrames < mScene->mFrameCount;
    }
    return 0;
}

// Whether a batter who has decided to charge the mound sets off now.
int cBatterAICPU::IsTimeToChargeMound()
{
    if (mPlan.mChargesMound && mPlan.mChargeMoundTime < mScene->GetFrameTime())
        return 1;
    return 0;
}

// The decision can proceed before a swing is queued or once the ball clears the fallback check.
bool cBatterAICPU::CanUseSwingDecision()
{
    if (!mBatterAI->mOffer.IsOpen() || (mPlanned && !mPlan.mSwings))
        return true;
    return mScene->mBall->IsFoul() != 0;
}

// Where the planned swing is aimed.
void cBatterAICPU::GetAim(float* leftRight, float* upDown)
{
    *leftRight = mPlan.mLeftRight;
    *upDown = mPlan.mUpDown;
}

// Triggers the selected CPU swing when its strategy or ordinary timing gate opens.
int cBatterAICPU::SelectSwingAction(int* action, int* strategySwing, int* timingFlag)
{
    cTPScene* scene = mScene;
    bool strategy = scene->mUnk700->mOffStrategy->HasStrategyFlag(8);
    cBallActor* ball = scene->mBall;
    *strategySwing = 0;
    *timingFlag = 0;

    if (strategy) {
        if (!HasEmptyBasesStrategyFlag()) {
            bool ready = false;
            if (mBatterAI->mOffer.IsOpen() && (!mPlanned || mPlan.mSwings))
                ready = true;
            if (ready) {
                *action = 2;
                return 1;
            }
        } else if (mPlanned && mPlan.mSwings && ball->mAction == 2) {
            float remaining = ball->GetPlateTime() - ball->mFlightTime;
            if (remaining <= mPlan.mTiming + 1.5 * (1.0f / 60.0f)) {
                *action = 1;
                *strategySwing = 1;
                *timingFlag = mPlan.mTimed;
                return 1;
            }
        }
    } else if (mPlanned && mPlan.mSwings && ball->mAction == 2) {
        float remaining = ball->GetPlateTime() - ball->mFlightTime;
        if (remaining <= mPlan.mTiming + 1.5 * (1.0f / 60.0f)) {
            *action = 1;
            *timingFlag = mPlan.mTimed;
            return 1;
        }
    }
    return 0;
}

// Forgets the last pitch's plan as the pitcher gets ready.
void cBatterAICPU::OnPitchCountdownStarted()
{
    mPlanned = 0;
    mPlan.Clear();
}

// A batter just set up in the box has no move in mind.
void cBatterAICPU::OnBatterSetUp()
{
    ClearStep();
}

// Forgets the plan once the play is over.
void cBatterAICPU::OnEndOfPlay()
{
    mPlanned = 0;
    mPlan.Clear();
}

// Guesses, as the pitcher winds up, which side the pitch will be on.
void cBatterAICPU::StartWindup()
{
    GuessPitchSide();
}

// Whether the CPU batter wants to move in the box, and which way.
void cBatterAICPU::GetStep(int* step, int* closer)
{
    *step = mStep;
    *closer = mStepCloser;
}

// Goes back to not wanting to move.
void cBatterAICPU::ClearStep()
{
    mStep = 0;
    mStepCloser = 0;
}

// Draws whether the CPU batter leans to one side for the coming pitch. It hardly ever does until
// it has seen ten pitches that are mostly on one side of the plate.
void cBatterAICPU::GuessPitchSide()
{
    if (mScene->mMode == 0) {
        int pitches = 0;
        float side = 0.0f;
        mScene->mBackend->mConditions->mPitchLog->GetAveragePitchSide(mScene->GetPitchingSide(), &pitches,
                                                         &side);
        float chance = 0.0f;
        const float least = 0.01f;
        const float most = 0.2f;
        const float nearest = 0.5f;
        const float farthest = 1.0f;
        bool even = pitches < 10 || (side > -nearest && side < nearest);
        if (even) {
            chance = least;
        } else {
            float distance = abs(side);
            float share = (distance - nearest) / (farthest - nearest);
            share = CLAMP(share, 0.0f, 1.0f);
            chance = Interpolate(least, share, most);
        }
#line 2453
        if (mScene->RandomFloat(1.0f, __FILE__, __LINE__) < chance) {
            mStep = 1;
            if (side > 0.0f)
                mStepCloser = 1;
            else
                mStepCloser = 0;
        }
    }
}

// Forgets the plan for a pitch that bounces, outside an ordinary game.
void cBatterAICPU::OnPitchBounce()
{
    if (mScene->mMode) {
        mPlanned = 0;
        mPlan.Clear();
    }
}

// Forgets the last swing decision and counts this pitch's speed in what the CPU batter expects of
// the side now pitching.
void cBatterAICPU::OnPitchReleased(const COORD3& position)
{
    mPlanned = 0;
    mPlan.Clear();
    float speed = Length(mScene->mBall->GetVelocityAfter(0.0f)) * 0.05681818f;
    mExpectedSpeed.AddPitch(speed, mScene->GetPitchingSide());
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

// Sometimes makes a batter the pitch hit charge the mound, 2.1 to 3.1 seconds later: 7% of the
// time, and more often the more batters have been hit in the game, up to half the time. It never
// happens in the postseason.
void cBatterAICPU::DecideToChargeMound(int hitByPitch, int intentional)
{
    if (!hitByPitch)
        return;
    int stakes = mScene->mBackend->mGame.mState->mTeams[0].mGameStakes;
    if (stakes == 0 || stakes == 1) {
        float share = mScene->mBackend->mConditions->mPitchLog->CountHitBatters() / 15.0f;
        share = CLAMP(share, 0.0f, 1.0f);
        const float least = 0.07f;
        const float most = 0.5f;
        float chance = Interpolate(least, share, most);
#line 2529
        if (chance > mScene->RandomFloat(1.0f, __FILE__, __LINE__)) {
            mPlan.mChargesMound = 1;
            mPlan.mChargeMoundTime = mScene->GetFrameTime()
#line 2533
                + Interpolate(2.1f, mScene->RandomFloat(1.0f, __FILE__, __LINE__), 3.1f);
        }
    }
}

// Plans a swing that is on time, aimed as far up and to one side as it goes.
void cBatterAICPU::PlanPerfectSwing()
{
    mPlan.mSwings = 1;
    mPlan.mTimed = 1;
    mPlan.mLeftRight = 1.0f;
    mPlan.mUpDown = 1.0f;
    float value = mBatterAI->GetSwingTimingOffset(mPlan.mLeftRight);
    mPlan.mTiming = value;
}

// Sets both swing factors to 1 and applies the stronger timing adjustment.
void cBatterAICPU::SetSwingTimingWithStrongAdjustment(int positive)
{
    mPlan.mLeftRight = mPlan.mUpDown = 1.0f;
    mPlan.mTimed = mPlan.mSwings = 1;
    float adjustment = mBatterAI->GetTimingWindow();
    float base = mBatterAI->GetSwingTimingOffset(mPlan.mLeftRight);
    float scale;
    if (positive)
        scale = 1.0f;
    else
        scale = -0.9f;
    mPlan.mTiming = base + adjustment * scale;
}

// Sets both swing factors to 1 and applies the reduced timing adjustment.
void cBatterAICPU::SetSwingTimingWithReducedAdjustment(int positive)
{
    mPlan.mUpDown = mPlan.mSwings = 1;
    mPlan.mLeftRight = mPlan.mTimed = 1;
    float adjustment = mBatterAI->GetTimingWindow();
    float base = mBatterAI->GetSwingTimingOffset(mPlan.mLeftRight);
    float scale = positive ? 0.5f : -0.8f;
    mPlan.mTiming = base + adjustment * scale;
}

// Draws the second swing factor around the configured value and applies a half-scale timing draw.
void cBatterAICPU::SetSwingTimingWithRandomFactors()
{
    mPlan.mSwings = 1;
    mPlan.mTimed = 1;
    mPlan.mUpDown = Interpolate(gGoodSwingUpDown - 0.1f,
#line 2591
        mScene->RandomFloat(1.0f, __FILE__, __LINE__), gGoodSwingUpDown + 0.1f);
    mPlan.mLeftRight = 1.0f;
    float adjustment = mBatterAI->GetTimingWindow();
    float base = mBatterAI->GetSwingTimingOffset(mPlan.mLeftRight);
    mPlan.mTiming = base + adjustment *
#line 2596
        Interpolate(-0.5f, mScene->RandomFloat(1.0f, __FILE__, __LINE__), 0.5f);
}

// Draws the swing timing scale from -1.25 to 1.25 before applying the adjustment.
void cBatterAICPU::SetSwingTimingWithRandomAdjustment()
{
    mPlan.mLeftRight = mPlan.mUpDown = 1.0f;
    mPlan.mSwings = 1;
    mPlan.mTimed = 0;
    float adjustment = mBatterAI->GetTimingWindow();
    float base = mBatterAI->GetSwingTimingOffset(mPlan.mLeftRight);
    mPlan.mTiming = base + adjustment *
#line 2609
        Interpolate(-1.25f, mScene->RandomFloat(1.0f, __FILE__, __LINE__), 1.25f);
}

// Calls the planned swing off.
void cBatterAICPU::CancelSwing()
{
    mPlan.mSwings = 0;
    mPlan.mTimed = 0;
}

// Scores the current pitch against the five most recent pitches before recording it.
float cBatterAICPU::RecordPitchAndGetMixAdjustment(int pitchType, float targetDisplacement)
{
    int samePitch = 0;
    int sameLocation = 0;
    int i;
    for (i = 0; i < mPitchCount; ++i) {
        const cBatterPitchSample& sample = mPitchHistory[i];
        if (pitchType == sample.mPitchType)
            ++samePitch;
        if (i >= mPitchCount - 3) {
            if ((targetDisplacement > 0.0f && sample.mTargetDisplacement > 0.0f) ||
                (targetDisplacement == 0.0f && sample.mTargetDisplacement == 0.0f))
                ++sameLocation;
        }
    }

    int sampleCount = mPitchCount < 1 ? 1 : mPitchCount;
    float adjustment = 0.0f;
    if (sampleCount > 1) {
        float pitchFraction = (float)samePitch / sampleCount;
        float locationFraction = (float)sameLocation / (sampleCount > 3 ? 3 : sampleCount);
        adjustment = pitchFraction * 0.6f + locationFraction * 0.4f;
        adjustment = adjustment > 1.0f ? 1.0f : adjustment >= 0.0f ? adjustment : 0.0f;
        adjustment = Interpolate(-1.0f, adjustment, 1.0f);
    }

    if (++mPitchCount > 5) {
        for (i = 1; i < 5; ++i)
            mPitchHistory[i - 1] = mPitchHistory[i];
        mPitchCount = 5;
    }
    (mPitchHistory + mPitchCount)[-1].mPitchType = pitchType;
    (mPitchHistory + mPitchCount)[-1].mTargetDisplacement = targetDisplacement;
    return adjustment;
}

// Scores pitch location separately from the accuracy, effectiveness and recent pitch mix.
void cBatterAICPU::ScorePitchForTiming(float* primary, float* secondary)
{
    cPlayer* batter = mScene->GetCurrentBatter();
    cPlayer* pitcher = mScene->GetPlayer(kSlotPitcher);
    cPitcherAI* pitcherAI = mAIManager->mPitcherAI;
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
    float batterScore = batter->mBattingRatings.GetContact(batter->mPitcherHand, batter->mScene, batter->mInt708, 1);
    batterScore = batterScore > 1.0f ? 1.0f : batterScore >= 0.0f ? batterScore : 0.0f;
    batterScore *= batterScore;
    float mix = RecordPitchAndGetMixAdjustment(pitchType, *secondary);
    mix = mix > 1.0f ? 1.0f : mix >= -1.0f ? mix : -1.0f;

    *primary = accuracy * 0.525f + effectiveness * 0.425f + pitchScore * 0.05f;
    *primary -= Interpolate(-0.03f, batterScore, 0.04f);
    *primary -= mix * 0.07f;
    *primary = *primary > 1.0f ? 1.0f : *primary >= 0.0f ? *primary : 0.0f;
}

// Times the swing, or takes the pitch when its second score, how far it is past the edge of the
// strike zone, is too high.
void cBatterAICPU::TimeSwingOrTakePitch(float primary, float secondary)
{
    if (secondary < gTakePitchDistance)
        ChooseSwingTimingAdjustment(primary, secondary);
    else
        CancelSwing();
}

// Chooses the CPU swing timing adjustment from the primary and secondary pitch scores.
void cBatterAICPU::ChooseSwingTimingAdjustment(float primary, float secondary)
{
    if (primary < gPerfectSwingLimit * gSwingLimitScale) {
        PlanPerfectSwing();
    } else if (primary < gGoodSwingLimit * gSwingLimitScale) {
        SetSwingTimingWithRandomFactors();
    } else if (primary < gLateSwingLimit * gSwingLimitScale) {
        SetSwingTimingWithReducedAdjustment(0);
    } else if (primary < gMixedSwingLimit * gSwingLimitScale) {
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
            CancelSwing();
        else
            SetSwingTimingWithRandomAdjustment();
    }
}

// Times the CPU batter's swing in mode 3 from how hard the pitch is to hit. One outside the
// strike zone may be taken.
void cBatterAICPU::TimeSwingByPitchScore()
{
    float primary = 0.0f;
    float secondary = 0.0f;
    ScorePitchForTiming(&primary, &secondary);
    if (secondary > 0.0f)
        TimeSwingOrTakePitch(primary, secondary);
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

const char* cBatterTunable::sClassName = "cBatterTunable";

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

float cBatterTunable::ContactQualityTotal()
{
    float total = 0.0f;
    for (int i = 0; i < 6; i++)
        total += ContactQualityWeight(i);
    return total;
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
void cHotColdZones::Reset()
{
    for (int i = 0; i < 9; i++)
        mRatings[i] = -1;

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

// The key of the zone a pitch at point crosses, or -1 when it misses them all.
int cHotColdZones::FindZone(COORD2 point)
{
    COORD2 bottomRight;
    COORD2 topLeft;
    for (int key = 2; key < 11; key++) {
        bottomRight = mBottomRights[key - 2];
        topLeft = mTopLefts[key - 2];
        if (point.x <= bottomRight.x && point.x >= topLeft.x && point.y >= bottomRight.y &&
            point.y <= topLeft.y)
            return key;
    }
    return -1;
}

// How well the batter hits in a zone, or -1 for a pitch outside them all.
int cHotColdZones::GetRating(int key)
{
    if (key == -1)
        return -1;
    return mRatings[key - 2];
}

// Sets the part of the strike zone that one zone covers.
void cHotColdZones::SetZoneBox(int key, COORD2 bottomRight, COORD2 topLeft)
{
    mBottomRights[key - 2] = bottomRight;
    mTopLefts[key - 2] = topLeft;
}

// The part of the strike zone that one zone covers.
void cHotColdZones::GetZoneBox(int key, COORD2* bottomRight, COORD2* topLeft)
{
    *bottomRight = mBottomRights[key - 2];
    *topLeft = mTopLefts[key - 2];
}

// Sets how well the batter hits in a zone.
void cHotColdZones::SetRating(int key, int value)
{
    mRatings[key - 2] = value;
}

// Fills in the batter's nine hot and cold zones: their ratings against the pitcher's hand, and
// the boxes of a three by three grid over the strike zone, moved with the batter.
void cHotColdZones::SetUpZones(cTPScene* scene)
{
    int hand = scene->GetLineupPlayer(4, 0)->IsRightHanded();
    cPlayer* batter = scene->GetCurrentBatter();
    for (int i = 0; i < 9; i++) {
        int rating = batter->GetBatterRating(i + 2, hand);
        if (gOverrideBatterAttributes)
            rating = gBatterZoneRatings[i];
        SetRating(i + 2, rating);
    }

    const float third = 1.0f / 3.0f;
    float middle = scene->mUnk700->mUnk3A4->GetHorizontalPitchTargetAdjustment();
    float left = middle + -1.0f;
    float midLeft = middle + -third;
    float midRight = middle + third;
    float right = middle + 1.0f;
    const float edge = 1.0f;
    SetZoneBox(2, MakeCoords(midLeft, third), MakeCoords(left, edge));
    SetZoneBox(3, MakeCoords(midLeft, -third), MakeCoords(left, third));
    SetZoneBox(4, MakeCoords(midLeft, -edge), MakeCoords(left, -third));
    SetZoneBox(5, MakeCoords(midRight, third), MakeCoords(midLeft, edge));
    SetZoneBox(6, MakeCoords(midRight, -third), MakeCoords(midLeft, third));
    SetZoneBox(7, MakeCoords(midRight, -edge), MakeCoords(midLeft, -third));
    SetZoneBox(8, MakeCoords(right, third), MakeCoords(midRight, edge));
    SetZoneBox(9, MakeCoords(right, -third), MakeCoords(midRight, third));
    SetZoneBox(10, MakeCoords(right, -edge), MakeCoords(midRight, -third));
}

// Built by the cBatterAI constructor with the scene it is given.
cAtBatOutcome::cAtBatOutcome(cTPScene* scene)
{
    mScene = scene;
}

// Does nothing; cBatterAI::Init calls it.
void cAtBatOutcome::Init()
{
}

// A new half inning: misplays have cost no outs yet.
void cAtBatOutcome::SetUpHalfInning()
{
    mMissedOuts = 0;
}

// Clears what the last pitch came to, before each pitch. The outs that misplays have cost stay.
void cAtBatOutcome::Reset()
{
    mPlayEndCode = 6;
    mSacrificeBunt = 0;
    mSacrificeFly = 0;
    mCaught = 0;
    mRunnerRemoved = 0;
    mRunnerPutOut = 0;
    mMisplayed = 0;
    mReachedOnMisplay = 0;
    mMisplayBase = -1;
    mLastTryBase = -1;
    mLastSafeBase = -1;
    mBaseReached = -1;
    mBatterTarget = -1;
}

// Keeps how the play ended.
void cAtBatOutcome::EndPlay(int code)
{
    mPlayEndCode = code;
}

// Whether the sacrifice moves a runner up. On a bunt the batter counts too.
int cAtBatOutcome::IsAnyRunnerAdvancing()
{
    int advancing = 0;
    if ((mScene->mPlayers[9]->mFlag04_2 || mReachedOnMisplay) &&
        (mSacrificeBunt || mSacrificeFly)) {
        cRunnerAI* runners = mScene->mUnk700->mRunnerAI;
        for (cPlayer* runner = runners->GetLeadingRunnerBySlot(); runner;) {
            if (IsRunnerAdvancingBase(runner)) {
                advancing = 1;
                break;
            }
            if ((mSacrificeBunt && runner->mSlot <= 9) || (mSacrificeFly && runner->mSlot <= 10))
                runner = 0;
            else
                runner = runners->Unk80257DFC(runner, false);
        }
    }
    return advancing;
}

// What the batter's hit or out was worth. A hit is worth the base the batter reached, or no more
// than the bases that count when an out or a throw stopped the play.
int cAtBatOutcome::GetAtBatResult()
{
    int result = HIT_NONE;
    cPlayer* batter = mScene->mPlayers[kSlotBatter];
    if (mPlayEndCode == 1) {
        result = HIT_GROUND_RULE_DOUBLE;
    } else if (mPlayEndCode == 0) {
        result = HIT_HOME_RUN;
    } else if (mMisplayBase == 0 || mReachedOnMisplay == 1) {
        result = HIT_ERROR;
    } else if (mRunnerPutOut && !batter->GetFlag04_2()) {
        result = HIT_FIELDERS_CHOICE;
    } else if (mRunnerPutOut && batter->GetFlag04_2() == 1 && batter->GetTargetBase() == -1) {
        result = HIT_DOUBLE_PLAY;
    } else {
        int reached = batter->GetTargetBase();
        if (batter->GetFlag04_2())
            reached = mBaseReached;
        int base = reached;
        if (mScene->GetControllerSlot(4) == -1 && base > mLastTryBase)
            base = mLastTryBase;
        if (mMisplayBase != -1 && base > mMisplayBase - 1)
            base = mMisplayBase - 1;
        if (reached >= 0 && base == -1)
            base = reached;
        if (base < 0) {
            cBackend* backend = mScene->mBackend;
            if (backend->IsGameOver() == 1) {
                int batting =
                    backend->mGame.mState->GetTeam(backend->mGame.mState->GetBattingSide())
                        ->GetRuns();
                int fielding =
                    backend->mGame.mState->GetTeam(backend->mGame.mState->mState.GetFieldingSide())
                        ->GetRuns();
                if (batting > fielding)
                    base = 0;
            }
        }
        switch (base) {
        case 0:
            result = HIT_SINGLE;
            break;
        case 1:
            result = HIT_DOUBLE;
            break;
        case 2:
            result = HIT_TRIPLE;
            break;
        case 3:
            result = HIT_INSIDE_THE_PARK_HOME_RUN;
            break;
        }
    }
    return result;
}

// Tells the game's listeners what the batter's turn came to, once the play is settled: a sacrifice
// that moved a runner up, or the hit or out.
void cAtBatOutcome::SendAtBatResult()
{
    if (mReachedOnMisplay) {
        cPlayer* batter = mScene->GetCurrentBatter();
        if (batter && batter->GetFlag04_2() && batter->GetTargetBase() < 0)
            mReachedOnMisplay = 0;
    }

    if (mScene->GetRules()->mEnableBatterProgression
        && (mScene->mUnk700->mUmpireAI->GetBallPutInPlay() || mScene->mUnk700->GetBatterRunning())) {
        int pitcherID = 0;
        cPlayer* batter = mScene->mPlayers[kSlotBatter];
        cPlayer* pitcher = mScene->GetLineupPlayer(4, 0);
        if (pitcher)
            pitcherID = pitcher->mInt704;
        int batterID = batter ? batter->mInt704 : 0;
        if (IsAnyRunnerAdvancing()) {
            cSacrificeHitEvent event;
            if (mSacrificeBunt) {
                event.Set(SACRIFICE_BUNT, batterID);
            } else if (mSacrificeFly) {
                event.Set(SACRIFICE_FLY, batterID);
            }
            RaiseEvent(&mScene->mSceneEventNode, event.GetCode(), &event, 0, 0);
        } else if (!mSacrificeFly && !mSacrificeBunt) {
            COORD2 target = mScene->mUnk700->mPitcherAI->GetTarget();
            cHitResultEvent event(HIT_NONE, batterID, pitcherID, target);
            if (mScene->mUnk700->GetBatterRunning() == 1) {
                if (batter->mSafeTime != 0.0f)
                    RaiseEvent(&mScene->mSceneEventNode, event.GetCode(), &event, 0, 0);
                return;
            }
            int result = GetAtBatResult();
            if (result && mCaught != 1) {
                event.mBatterID = batterID;
                event.mPitcherID = pitcherID;
                event.mResult = result;
                event.mLocation = target;
                RaiseEvent(&mScene->mSceneEventNode, event.GetCode(), &event, 0, 0);
            }
        }
    }
}

// Checks whether the stored destination is ahead of the runner's current slot.
bool cAtBatOutcome::IsRunnerAdvancingBase(cPlayer* runner)
{
    cPlayerPart58C& movement = *runner;
    int base = movement.mTargetBase;
    if (movement.mTagUpBase != -1)
        base = movement.mTagUpBase;
    return base > RunnerSlotToBase(runner->mSlot);
}

// Clears the batter's running flag when the two movement states allow it.
void cAtBatOutcome::UpdateBatterRunningFlag(cPlayer* runner)
{
    mRunnerPutOut = 1;
    cPlayerPart58C& movement = *mScene->GetCurrentBatter();
    if (!movement.mFlag04_2 && !runner->mFlag04_0)
        movement.SetRunningFlag(0);
}

// Records the batter's selected base for the runner watch.
void cAtBatOutcome::RecordBatterTarget()
{
    cPlayer* batter = mScene->GetCurrentBatter();
    if (batter)
        mBatterTarget = batter->mTargetBase;
}

// A fielder has misplayed the ball and runner may go on to base. The first misplay of the at bat
// counts as an out missed, settles which base the batter owes to it and stops or starts the others.
void cAtBatOutcome::RecordRunnerDestination(cPlayer* runner, int base)
{
    cPlayer* batter = mScene->GetCurrentBatter();
    if (batter && mMisplayBase == -1) {
        int destination;
        if (runner == batter)
            destination = base;
        else
            destination = batter->mTargetBase + 1;
        mMisplayBase = destination;
        if (destination == 0)
            mReachedOnMisplay = 1;
        if (mMisplayBase >= 0) {
            runner->SetRunningFlag(0);
            ++mMissedOuts;
            for (int slot = 10; slot <= 12; ++slot) {
                cPlayer* player = mScene->GetPlayer(slot);
                if (player)
                    RefreshRunnerMovement(player, 1);
            }
        }
    }
    mMisplayed = 1;
}

// Stops the runner once the outs, with those that misplays have cost, make three. Otherwise keeps
// the batter running, and any other runner when force is set.
void cAtBatOutcome::RefreshRunnerMovement(cPlayer* runner, int force)
{
    if (runner) {
        if (mScene->mBackend->mGame.mState->mState.mOuts + mMissedOuts > 2)
            runner->SetRunningFlag(0);
        else if (runner->mSlot == 9 || force)
            runner->SetRunningFlag(1);
    }
}

// Checks for an unassigned destination during the active running state.
int cAtBatOutcome::HasNoTargetBase()
{
    int result = 0;
    if (mRunnerPutOut == 1) {
        cPlayerPart58C& movement = *mScene->GetCurrentBatter();
        if (movement.mFlag04_2)
            result = movement.mTargetBase == -1;
    }
    return result;
}
