// pitcheraicpu.cpp: the CPU's pitching (EA's /mvp2004/source/common/ai/pitcher/pitcheraicpu.cpp).
// The pitcher's tuning record and parts of its pitch list are written here.
// Random draws use EA's diagnostic __LINE__ values, set with #line.
#include "common/ai/pitcher/pitcheraicpu.h"
#include "common/ai/pitcher/pitcherai.h"
#include "common/ai/scenes/scene.h"
#include "common/ai/physics/ball.h"
#include "common/animation/chooser.h"
#include <cmath>

const char* cPitcherTunables::sClassName = "cPitcherTunables";

// The hash of "pitcher", the name of the record Get finds; computed as the game starts.
unsigned int gPitcherTunablesName = HashString("pitcher", 0);

cPitcherTunables::cPitcherTunables() : cTunables(0x1011A855) {}

void cPitcherTunables::Register()
{
    SetTag("ptu");
    AddFloat("LowEnergyInjury", &LowEnergyInjury, "0, 1, 0.005", 0);
    AddFloat("BestPitches", &BestPitches, "0, 300, 1", "135");
    AddFloat("WorstPitches", &WorstPitches, "0, 300, 1", "30");

    BeginGroup("CPUCPU_Pitching_Batting");
    AddFloat("CCSameBatter_NoRunners", &CCSameBatter_NoRunners, "0, 5, 0.01", 0);
    AddFloat("CCSameBatter_WithRunners", &CCSameBatter_WithRunners, "0, 5, 0.01", 0);
    AddFloat("CCNewBatter_NoRunners", &CCNewBatter_NoRunners, "0, 5, 0.01", 0);
    AddFloat("CCNewBatter_WithRunners", &CCNewBatter_WithRunners, "0, 5, 0.01", 0);
    AddFloat("CCRunnerIncreasesLead", &RunnerIncreasesLead[0], "0, 5, 0.01", 0);
    EndGroup("CPUCPU_Pitching_Batting");

    BeginGroup("CPUUser_Pitching_Batting");
    AddFloat("CUSameBatter_NoRunners", &CUSameBatter_NoRunners, "0, 5, 0.01", 0);
    AddFloat("CUSameBatter_WithRunners", &CUSameBatter_WithRunners, "0, 5, 0.01", 0);
    AddFloat("CUNewBatter_NoRunners", &CUNewBatter_NoRunners, "0, 5, 0.01", 0);
    AddFloat("CUNewBatter_WithRunners", &CUNewBatter_WithRunners, "0, 5, 0.01", 0);
    AddFloat("CURunnerIncreasesLead", &RunnerIncreasesLead[1], "0, 5, 0.01", 0);
    EndGroup("CPUUser_Pitching_Batting");

    BeginGroup("UserCPU_Pitching_Batting");
    AddFloat("UCSameBatter_NoRunners", &UCSameBatter_NoRunners, "0, 5, 0.01", 0);
    AddFloat("UCSameBatter_WithRunners", &UCSameBatter_WithRunners, "0, 5, 0.01", 0);
    AddFloat("UCNewBatter_NoRunners", &UCNewBatter_NoRunners, "0, 5, 0.01", 0);
    AddFloat("UCNewBatter_WithRunners", &UCNewBatter_WithRunners, "0, 5, 0.01", 0);
    AddFloat("UCRunnerIncreasesLead", &RunnerIncreasesLead[2], "0, 5, 0.01", 0);
    EndGroup("UserCPU_Pitching_Batting");

    BeginGroup("UserUser_Pitching_Batting");
    AddFloat("UUSameBatter_NoRunners", &UUSameBatter_NoRunners, "0, 5, 0.01", 0);
    AddFloat("UUSameBatter_WithRunners", &UUSameBatter_WithRunners, "0, 5, 0.01", 0);
    AddFloat("UUNewBatter_NoRunners", &UUNewBatter_NoRunners, "0, 5, 0.01", 0);
    AddFloat("UUNewBatter_WithRunners", &UUNewBatter_WithRunners, "0, 5, 0.01", 0);
    AddFloat("UURunnerIncreasesLead", &RunnerIncreasesLead[3], "0, 5, 0.01", 0);
    EndGroup("UserUser_Pitching_Batting");

    AddParsable("splinedata", "Pitch_Effectiveness_Spline", &Pitch_Effectiveness_Spline,
                "Effectiveness,0,1,Difficulty,0,1");
    AddParsable("splinedata", "CPUPitch_PitchBias", &CPUPitch_PitchBias, "Bias,0,1,Rating,0,1");
}

cTunables* cPitcherTunables::Create()
{
    return new (gMainHeap) cPitcherTunables;
}

// Empty, as in the base.
void cPitcherTunables::Slot8() {}

cPitcherTunables* cPitcherTunables::Get()
{
    return (cPitcherTunables*)cTunablesList::Get()->Find(0x1011A855, gPitcherTunablesName, 0);
}

// The entry's setup calls this empty hook after writing the parameters.
void cPitcherAIUnkEntry::FinishSetup()
{
}

// Saves both opposite corners of the aim zone and the other two corners of its rectangle.
void cPitcherAIUnkEntry::SetZoneBounds(COORD2 first, COORD2 opposite, int zone, int group, int flags)
{
    COORD2 second = PitchZoneCorner(first.x, opposite.y);
    COORD2 fourth = PitchZoneCorner(opposite.x, first.y);
    mCorners[0] = first;
    mCorners[1] = second;
    mCorners[2] = opposite;
    mCorners[3] = fourth;
    mGroup = group;
    mZone = zone;
    mUnk2C = flags;
    FinishSetup();
}

// The last pair of entries is selected by the two fallback paths at 0x80236D58 and 0x80236D74.
cPitcherAIUnkEntry* cPitcherAIUnkList::GetUnk268()
{
    return &mEntries[9];
}

cPitcherAIUnkEntry* cPitcherAIUnkList::GetUnk29C()
{
    return &mEntries[10];
}

// Chooses from the alternate aim zones assigned to the requested group.
cPitcherAIUnkEntry* cPitcherAIUnkList::ChooseAlternateZone(int group)
{
    int zone;
    if (group == 6) {
        const int zones[] = {1, 5, 7};
        zone = zones[mScene->mRandom->Random(3, "/mvp2004/source/common/ai/pitcher/pitcheraicpu.cpp", 202)];
    } else if (group == 7) {
        const int zones[] = {3, 4};
        zone = zones[mScene->mRandom->Random(2, "/mvp2004/source/common/ai/pitcher/pitcheraicpu.cpp", 209)];
    } else {
        const int zones[] = {2, 6, 8};
        zone = zones[mScene->mRandom->Random(3, "/mvp2004/source/common/ai/pitcher/pitcheraicpu.cpp", 215)];
    }
    return &mEntries[zone];
}

// Chooses an aim zone from the batter's grouped pitch preferences.
cPitcherAIUnkEntry* cPitcherAIUnkList::ChooseZone(int group)
{
    int zone = 0;
    if (group <= 1)
        return &mEntries[1 + mScene->mRandom->Random(8, "/mvp2004/source/common/ai/pitcher/pitcheraicpu.cpp", 284)];

    if (group == 5 && mUnk8C > 0) {
        zone = mUnk58[mScene->mRandom->Random(mUnk8C, "/mvp2004/source/common/ai/pitcher/pitcheraicpu.cpp", 291)];
    } else if (group >= 4 && group <= 5 && mUnk88 > 0) {
        zone = mUnk2C[mScene->mRandom->Random(mUnk88, "/mvp2004/source/common/ai/pitcher/pitcheraicpu.cpp", 296)];
    } else if (group >= 3 && group <= 5 && mUnk84 > 0) {
        zone = mUnk0[mScene->mRandom->Random(mUnk84, "/mvp2004/source/common/ai/pitcher/pitcheraicpu.cpp", 301)];
    } else if (group == 3 && mUnk84 == 0) {
        if (mUnk88 > 0)
            zone = mUnk2C[mScene->mRandom->Random(mUnk88, "/mvp2004/source/common/ai/pitcher/pitcheraicpu.cpp", 308)];
        else
            zone = mUnk58[mScene->mRandom->Random(mUnk8C, "/mvp2004/source/common/ai/pitcher/pitcheraicpu.cpp", 313)];
    }
    return &mEntries[zone];
}

// Selects a point from the requested zone, with the center as the default.
COORD2 cPitcherAIUnkList::ChooseTarget(int group)
{
    COORD2 target = gZeroCoord2;
    switch (group) {
    case 1:
        ChooseZone(1)->ChooseTarget(mScene, &target, true);
        break;
    case 0:
        mEntries[0].ChooseTarget(mScene, &target, false);
        break;
    case 2:
        break;
    case 3:
    case 4:
    case 5:
        ChooseZone(group)->ChooseTarget(mScene, &target, true);
        break;
    case 6:
    case 7:
    case 8:
        ChooseAlternateZone(group)->ChooseTarget(mScene, &target, true);
        break;
    case 9:
        GetUnk268()->ChooseTarget(mScene, &target, true);
        break;
    case 10:
        GetUnk29C()->ChooseTarget(mScene, &target, true);
        break;
    }
    return target;
}

// Index of a pitch code in the CPU's entry list. An unrecognized code uses entry zero.
int cPitcherAIUnkList::GetEntryIndex(int pitch)
{
    int index = 0;
    switch (pitch) {
    case 2:
        index = 5;
        break;
    case 3:
        index = 1;
        break;
    case 4:
        index = 7;
        break;
    case 5:
        index = 3;
        break;
    case 6:
        index = 0;
        break;
    case 7:
        index = 4;
        break;
    case 8:
        index = 6;
        break;
    case 9:
        index = 2;
        break;
    case 10:
        index = 8;
        break;
    default:
        index = 0;
        break;
    }
    return index;
}

// Restores the three lists of indices to -1 and the words after them to 0.
void cPitcherAIUnkList::Clear()
{
    for (int i = 0; i < 11; ++i) {
        mUnk0[i] = -1;
        mUnk2C[i] = -1;
        mUnk58[i] = -1;
    }
    mUnk84 = 0;
    mUnk88 = 0;
    mUnk8C = 0;
}

// Rebuilds the CPU's eligible aim zones from the current batter's preference table.
void cPitcherAIUnkList::RebuildZoneLists()
{
    for (int i = 0; i < 11; ++i) {
        mUnk0[i] = -1;
        mUnk2C[i] = -1;
        mUnk58[i] = -1;
    }
    mUnk84 = 0;
    mUnk88 = 0;
    mUnk8C = 0;
    cBatterAIUnk8& preferences = mScene->mUnk700->mUnk3A4->mUnk8;
    for (int key = 2; key <= 10; ++key) {
        int tier = preferences.Unk801D7A3C(key);
        int zone = preferences.mUnk24[key - 2];
        mEntries[GetEntryIndex(key)].mPreferenceTier = tier;
        if (tier == -1)
            tier = 1;
        if (tier == 0) {
            if (zone != -1)
                mUnk58[mUnk8C++] = zone;
        } else if (tier == 1) {
            if (zone != -1)
                mUnk2C[mUnk88++] = zone;
        } else if (tier == 2) {
            if (zone != -1)
                mUnk0[mUnk84++] = zone;
        }
    }
}

// Lays out the center and the eight surrounding aim zones, plus the two fallback entries.
void cPitcherAIUnkList::SetBounds(COORD2 inner, COORD2 outer, cPitcherAIUnk440* owner)
{
    mOwner = owner;
    mEntries[0].SetZoneBounds(PitchZoneCorner(inner.x, -inner.y), PitchZoneCorner(-inner.x, inner.y), 0, 3, 0);
    mEntries[7].SetZoneBounds(PitchZoneCorner(-inner.x, -outer.y), PitchZoneCorner(-outer.x, -inner.y), 7, 3, 0);
    mEntries[1].SetZoneBounds(PitchZoneCorner(-inner.x, -inner.y), PitchZoneCorner(-outer.x, inner.y), 1, 3, 0);
    mEntries[5].SetZoneBounds(PitchZoneCorner(-inner.x, inner.y), PitchZoneCorner(-outer.x, outer.y), 5, 3, 0);
    mEntries[3].SetZoneBounds(PitchZoneCorner(inner.x, inner.y), PitchZoneCorner(-inner.x, outer.y), 3, 3, 0);
    mEntries[4].SetZoneBounds(PitchZoneCorner(inner.x, -outer.y), PitchZoneCorner(-inner.x, -inner.y), 4, 3, 0);
    mEntries[2].SetZoneBounds(PitchZoneCorner(outer.x, -inner.y), PitchZoneCorner(inner.x, inner.y), 2, 3, 0);
    mEntries[6].SetZoneBounds(PitchZoneCorner(outer.x, inner.y), PitchZoneCorner(inner.x, outer.y), 6, 3, 0);
    mEntries[8].SetZoneBounds(PitchZoneCorner(outer.x, -outer.y), PitchZoneCorner(inner.x, -inner.y), 8, 3, 0);
    COORD2 center = PitchZoneCorner(0.0f, 0.0f);
    mEntries[9].SetZoneBounds(center, center, 9, 5, 0);
    mEntries[9].mPreferenceTier = -1;
    mEntries[10].SetZoneBounds(center, center, 10, 5, 0);
    mEntries[10].mPreferenceTier = -1;
}

// Initializes the list and associates this part with its owning pitcher and scene.
cPitcherAIUnk440::cPitcherAIUnk440(cPitcherAIState* state, cPitcherAI* ai, cScene* scene)
    : mList(scene)
{
    mState = state;
    mAI = ai;
    mScene = scene;
    Reset();
}

// Clears the pitching state, restores the default bounds, and resets the last two values.
void cPitcherAIUnk440::Reset()
{
    mUnk0 = 0;
    mList.Clear();
    COORD2 inner;
    inner.x = 0.4f;
    inner.y = 0.4f;
    COORD2 outer;
    outer.x = 1.0f;
    outer.y = 1.0f;
    mList.SetBounds(inner, outer, this);
    mUnk2EC = 0;
    mUnk2E8 = 1.0f;
}

// The query used after starting the AI countdown currently returns zero.
float cPitcherAIUnk440::GetUnkZero()
{
    return 0.0f;
}

// This alternate check always returns zero.
int cPitcherAIUnk440::CheckUnkAlt()
{
    return 0;
}

// Checks whether this CPU pitch should take the alternate selection path.
bool cPitcherAIUnk440::UsesAlternateChoice()
{
    return Unk802398D4();
}

// Scene mode 3 uses the AI's +0x7C value in place of the default.
int cPitcherAIUnk440::CheckUnk7C(int*)
{
    switch (mScene->mMode) {
    case 3:
        return mAI->mUnk7C;
    default:
        return 1;
    }
}

// Clears the first word before the state picks its next action.
void cPitcherAIUnk440::ClearUnk0()
{
    mUnk0 = 0;
}

extern float lbl_8061D220;

// CPU deliveries use full effectiveness and an accuracy sample centered on zero.
void cPitcherAIUnk440::SetCPUAccuracy()
{
    cPitcherAI::DeliveryInput& delivery = mAI->mDelivery;
    float accuracy = mScene->RandomizeClampedValue(0.5f, lbl_8061D220);
    accuracy = InterpolatePitchValue(-1.0f, accuracy, 1.0f);
    delivery.mAccuracy = accuracy;
    delivery.mEffectiveness = 1.0f;
}

// Samples each aim axis independently across the full normalized range.
bool cPitcherAIUnk440::ChooseUniformAim(COORD2* target)
{
    const float minimum = -1.0f;
    const float maximum = 1.0f;
#line 1121 "/mvp2004/source/common/ai/pitcher/pitcheraicpu.cpp"
    float x = mScene->mRandom->Random(1000000, __FILE__, __LINE__) * 0.000001f;
    target->x = InterpolatePitchValue(minimum, x, maximum);
#line 1122
    float y = mScene->mRandom->Random(1000000, __FILE__, __LINE__) * 0.000001f;
    target->y = InterpolatePitchValue(minimum, y, maximum);
    return true;
}

// Adds a random stamina adjustment when computing CPU pitch effectiveness.
float cPitcherAIUnk440::SampleStaminaAdjustment(int pitch)
{
    COORD2 aim = mAI->GetUnk20();
    float spread = 0.4f;
    if ((abs(aim.x) > 1.0f || !(abs(aim.y) <= 1.0f)) && Unk8018AA98(pitch))
        spread = 0.15f;

#line 1931
    float sample = mScene->mRandom->Random(1000000, __FILE__, __LINE__) * spread * 0.000001f;
    float adjustment = sample - 0.05f;
    if (mScene->mMode == 8)
        adjustment = 1.0f;
    return adjustment;
}

// Combines CPU delivery factors with the signed adjustment associated with the pitch's base score.
float GetCPUPitchAdjustment(float stamina, float pitchValue, float adjustedStamina, float baseScore)
{
    if (!(adjustedStamina >= stamina * 0.5f))
        adjustedStamina = 0.0f;

    float staminaFactor = InterpolatePitchValue(0.75f, stamina, 1.0f);
    float pitchFactor = InterpolatePitchValue(0.9f, pitchValue, 1.0f);
    float adjustmentFactor = InterpolatePitchValue(0.85f, 1.0f - adjustedStamina, 1.0f);
    int index = (int)(float)ceil(baseScore * 5.0f);
    if (index > 5)
        index = 5;
    else if (index <= 0)
        index = 1;

    float offset = 0.0f;
    switch (index) {
    case 1: offset = 0.1f; break;
    case 2: offset = 0.05f; break;
    case 3: offset = 0.0f; break;
    case 4: offset = -0.05f; break;
    case 5: offset = -0.1f; break;
    }
    float deliveryFactor = staminaFactor * pitchFactor;
    return deliveryFactor * adjustmentFactor - offset;
}

// Uses a small random offset on each axis when the scene requests a randomized aim.
bool cPitcherAIUnk440::ChooseRandomAimOffset(COORD2* target)
{
    float spread = 0.5f;
#line 2363
    target->x = mScene->mRandom->Random(1000000, __FILE__, __LINE__) * spread * 0.000001f - 0.25f;
    target->x = target->x > 1.0f ? 1.0f : (target->x < -1.0f ? -1.0f : target->x);
#line 2366
    target->y = mScene->mRandom->Random(1000000, __FILE__, __LINE__) * spread * 0.000001f - 0.25f;
    target->y = target->y > 1.0f ? 1.0f : (target->y < -1.0f ? -1.0f : target->y);
    mUnk0 = 1;
    return true;
}

// Scores a pitch by blending its two ratings as the team's pitch count rises above five.
float cPitcherAIUnk38::PitchEntry::GetSelectionScore() const
{
    const float weights[] = {0.0f, 0.2f, 0.3f, 0.4f};
    float pitchWeight = weights[mWeightIndex];
    float remaining = 1.0f - pitchWeight;
    float progress = 0.0f;
    if (mSide <= 1) {
        int pitches = gPitchSelectionPitchCounts[mSide];
        int extraPitches = 0;
        if (pitches > 5)
            extraPitches = pitches - 5;
        progress = extraPitches * (1.0f / 35.0f);
    }
    float baseWeight = remaining + (pitchWeight - pitchWeight * progress) < 0.01f
        ? 0.01f : remaining + (pitchWeight - pitchWeight * progress);
    float lateWeight = pitchWeight * progress;
    return mBaseScore * baseWeight + mLateScore * lateWeight;
}
