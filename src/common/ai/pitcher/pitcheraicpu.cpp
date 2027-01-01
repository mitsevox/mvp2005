// pitcheraicpu.cpp: the CPU's pitching (EA's /mvp2004/source/common/ai/pitcher/pitcheraicpu.cpp).
// The pitcher's tuning record and parts of its pitch list are written here.
// Random draws use EA's diagnostic __LINE__ values, set with #line.
#include "common/ai/pitcher/pitcheraicpu.h"
#include "common/ai/pitcher/pitcherai.h"
#include "common/ai/pitcher/pitcheraiprivate.h"
#include "common/ai/scenes/scene.h"
#include "common/ai/scenes/scenestates.h"
#include "common/ai/team/defsubstitutionmgr.h"
#include "common/ai/physics/ball.h"
#include "common/animation/chooser.h"
#include "common/database/ingamedata/pitchlog.h"
#include "common/interface/pitchmeter.h"
#include <cmath>

const char* cPitcherTunables::sClassName = "cPitcherTunables";

// The hash of "pitcher", the name of the record Get finds; computed as the game starts.
static const unsigned int gPitcherTunablesName = HashString("pitcher", 0);

cPitcherTunables::cPitcherTunables() : cTunables(0x1011A855) {}

void cPitcherTunables::Register()
{
    SetTag("ptu");
    AddFloat("LowEnergyInjury", &LowEnergyInjury, "0, 1, 0.005", 0);
    AddFloat("BestPitches", &BestPitches, "0, 300, 1", "135");
    AddFloat("WorstPitches", &WorstPitches, "0, 300, 1", "30");

    BeginGroup("CPUCPU_Pitching_Batting");
    AddFloat("CCSameBatter_NoRunners", &Delays[0][0], "0, 5, 0.01", 0);
    AddFloat("CCSameBatter_WithRunners", &Delays[0][1], "0, 5, 0.01", 0);
    AddFloat("CCNewBatter_NoRunners", &Delays[0][2], "0, 5, 0.01", 0);
    AddFloat("CCNewBatter_WithRunners", &Delays[0][3], "0, 5, 0.01", 0);
    AddFloat("CCRunnerIncreasesLead", &RunnerIncreasesLead[0], "0, 5, 0.01", 0);
    EndGroup("CPUCPU_Pitching_Batting");

    BeginGroup("CPUUser_Pitching_Batting");
    AddFloat("CUSameBatter_NoRunners", &Delays[1][0], "0, 5, 0.01", 0);
    AddFloat("CUSameBatter_WithRunners", &Delays[1][1], "0, 5, 0.01", 0);
    AddFloat("CUNewBatter_NoRunners", &Delays[1][2], "0, 5, 0.01", 0);
    AddFloat("CUNewBatter_WithRunners", &Delays[1][3], "0, 5, 0.01", 0);
    AddFloat("CURunnerIncreasesLead", &RunnerIncreasesLead[1], "0, 5, 0.01", 0);
    EndGroup("CPUUser_Pitching_Batting");

    BeginGroup("UserCPU_Pitching_Batting");
    AddFloat("UCSameBatter_NoRunners", &Delays[2][0], "0, 5, 0.01", 0);
    AddFloat("UCSameBatter_WithRunners", &Delays[2][1], "0, 5, 0.01", 0);
    AddFloat("UCNewBatter_NoRunners", &Delays[2][2], "0, 5, 0.01", 0);
    AddFloat("UCNewBatter_WithRunners", &Delays[2][3], "0, 5, 0.01", 0);
    AddFloat("UCRunnerIncreasesLead", &RunnerIncreasesLead[2], "0, 5, 0.01", 0);
    EndGroup("UserCPU_Pitching_Batting");

    BeginGroup("UserUser_Pitching_Batting");
    AddFloat("UUSameBatter_NoRunners", &Delays[3][0], "0, 5, 0.01", 0);
    AddFloat("UUSameBatter_WithRunners", &Delays[3][1], "0, 5, 0.01", 0);
    AddFloat("UUNewBatter_NoRunners", &Delays[3][2], "0, 5, 0.01", 0);
    AddFloat("UUNewBatter_WithRunners", &Delays[3][3], "0, 5, 0.01", 0);
    AddFloat("UURunnerIncreasesLead", &RunnerIncreasesLead[3], "0, 5, 0.01", 0);
    EndGroup("UserUser_Pitching_Batting");

    AddParsable("splinedata", "Pitch_Effectiveness_Spline", &Pitch_Effectiveness_Spline,
                "Effectiveness,0,1,Difficulty,0,1");
    AddParsable("splinedata", "CPUPitch_PitchBias", &CPUPitch_PitchBias, "Bias,0,1,Rating,0,1");
}

cTunables* cPitcherTunables::Create()
{
    return new (cMemHeap::sMain) cPitcherTunables;
}

// Empty, as in the base.
void cPitcherTunables::OnLoaded(unsigned int nameHash) {}

cPitcherTunables* cPitcherTunables::Get()
{
    return (cPitcherTunables*)cTunablesList::Get()->Find(0x1011A855, gPitcherTunablesName, 0);
}

// EA's names for the zones, the ball and strike counts and the regions, in the order of their enums.
// The debug menu's "Hot/Cold Zone Lock" item lists the regions.
const char* gPitcherZoneNames[11] = {
    "PITCHERZONE_MIDDLE",
    "PITCHERZONE_LEFT",
    "PITCHERZONE_RIGHT",
    "PITCHERZONE_TOP",
    "PITCHERZONE_BOTTOM",
    "PITCHERZONE_UPPERLEFT",
    "PITCHERZONE_UPPERRIGHT",
    "PITCHERZONE_LOWERLEFT",
    "PITCHERZONE_LOWERRIGHT",
    "PITCHERZONE_OUTER_OBVIOUSBALL",
    "PITCHERZONE_UIIW_OBVIOUSBALL",
};
const char* gPitchCountNames[12] = {
    "PITCHCOUNT_00",
    "PITCHCOUNT_10",
    "PITCHCOUNT_20",
    "PITCHCOUNT_30",
    "PITCHCOUNT_01",
    "PITCHCOUNT_11",
    "PITCHCOUNT_21",
    "PITCHCOUNT_31",
    "PITCHCOUNT_02",
    "PITCHCOUNT_12",
    "PITCHCOUNT_22",
    "PITCHCOUNT_32",
};
const char* gPitchRegionNames[11] = {
    "PITCHREGION_DOWNTHEMIDDLE",
    "PITCHREGION_RANDOMINZONE",
    "PITCHREGION_NONE",
    "PITCHREGION_HOT",
    "PITCHREGION_WARM",
    "PITCHREGION_COLD",
    "PITCHREGION_LEFT",
    "PITCHREGION_MIDDLE",
    "PITCHREGION_RIGHT",
    "PITCHREGION_BALL",
    "PITCHREGION_UIIW_BALL",
};

// Picks a random point for the zone. The two zones for obvious balls are bands outside the plate,
// further out for a better CPU; any other zone is a rectangle.
void cPitchZone::ChooseTarget(cTPScene* scene, COORD2* target, bool)
{
    if (mZone == PITCHERZONE_OUTER_OBVIOUSBALL || mZone == PITCHERZONE_UIIW_OBVIOUSBALL) {
        float inner = 1.0f;
        float width = 0.0f;
        int difficulty = scene->mBackend->mSettings->GetDifficulty(
            scene->mBackend->mGame.mState->mState.GetFieldingSide());
        const float inners[4] = {1.1f, 1.1f, 1.15f, 1.2f};
        const float widths[4] = {0.4f, 0.4f, 0.4f, 0.4f};
        if (mZone == PITCHERZONE_UIIW_OBVIOUSBALL) {
            inner = 1.4f;
            width = 0.3f;
        } else {
            inner = inners[difficulty];
            width = widths[difficulty];
        }
        const float range = 1.0f;
#line 127 "/mvp2004/source/common/ai/pitcher/pitcheraicpu.cpp"
        if (scene->Random(2, __FILE__, __LINE__) == 0) {
#line 130
            target->x = scene->RandomFloat(width, __FILE__, __LINE__) + inner;
            target->y = scene->RandomFloat(range, __FILE__, __LINE__);
        } else {
#line 135
            target->x = scene->RandomFloat(range, __FILE__, __LINE__);
            target->y = scene->RandomFloat(width, __FILE__, __LINE__) + inner;
        }
#line 139
        if (scene->Random(2, __FILE__, __LINE__))
            target->x = -target->x;
        if (scene->Random(2, __FILE__, __LINE__))
            target->y = -target->y;
    } else {
        float width = mCorners[0].x - mCorners[3].x;
        float height = mCorners[1].y - mCorners[0].y;
#line 149
        float x = scene->RandomFloat(width, __FILE__, __LINE__);
        float y = scene->RandomFloat(height, __FILE__, __LINE__);
        *target = mCorners[0];
        target->x -= x;
        target->y += y;
    }
}

// Saves both opposite corners of the aim zone and the other two corners of its rectangle.
void cPitchZone::SetZoneBounds(COORD2 first, COORD2 opposite, int zone, int region, int flags)
{
    mCorners[0] = first;
    mCorners[1] = PitchZoneCorner(first.x, opposite.y);
    mCorners[2] = opposite;
    mCorners[3] = PitchZoneCorner(opposite.x, first.y);
    mRegion = region;
    mZone = zone;
    mUnk2C = flags;
    FinishSetup();
}

#line 160
// The entry's setup calls this empty hook after writing the parameters.
void cPitchZone::FinishSetup()
{
}

// The two zones for obvious balls: off the plate, and further off for an intentional walk that is
// not called.
cPitchZone* cPitchZones::GetBallZone()
{
    return &mEntries[9];
}

cPitchZone* cPitchZones::GetUIIWBallZone()
{
    return &mEntries[10];
}

// A random zone off the middle of the plate, on the left, in the middle or on the right.
cPitchZone* cPitchZones::ChooseAlternateZone(int region)
{
    int zone;
    if (region == PITCHREGION_LEFT) {
        const int zones[] = {PITCHERZONE_LEFT, PITCHERZONE_UPPERLEFT, PITCHERZONE_LOWERLEFT};
        zone = zones[mScene->mRandom->Random(3, "/mvp2004/source/common/ai/pitcher/pitcheraicpu.cpp", 202)];
    } else if (region == PITCHREGION_MIDDLE) {
        const int zones[] = {PITCHERZONE_TOP, PITCHERZONE_BOTTOM};
        zone = zones[mScene->mRandom->Random(2, "/mvp2004/source/common/ai/pitcher/pitcheraicpu.cpp", 209)];
    } else {
        const int zones[] = {PITCHERZONE_RIGHT, PITCHERZONE_UPPERRIGHT, PITCHERZONE_LOWERRIGHT};
        zone = zones[mScene->mRandom->Random(3, "/mvp2004/source/common/ai/pitcher/pitcheraicpu.cpp", 215)];
    }
    return &mEntries[zone];
}

// Picks a point for the region, or the center for no region.
COORD2 cPitchZones::ChooseTarget(int region)
{
    COORD2 target = gZeroCoord2;
    switch (region) {
    case PITCHREGION_RANDOMINZONE:
        ChooseZone(PITCHREGION_RANDOMINZONE)->ChooseTarget(mScene, &target, true);
        break;
    case PITCHREGION_DOWNTHEMIDDLE:
        mEntries[PITCHERZONE_MIDDLE].ChooseTarget(mScene, &target, false);
        break;
    case PITCHREGION_NONE:
        break;
    case PITCHREGION_HOT:
    case PITCHREGION_WARM:
    case PITCHREGION_COLD:
        ChooseZone(region)->ChooseTarget(mScene, &target, true);
        break;
    case PITCHREGION_LEFT:
    case PITCHREGION_MIDDLE:
    case PITCHREGION_RIGHT:
        ChooseAlternateZone(region)->ChooseTarget(mScene, &target, true);
        break;
    case PITCHREGION_BALL:
        GetBallZone()->ChooseTarget(mScene, &target, true);
        break;
    case PITCHREGION_UIIW_BALL:
        GetUIIWBallZone()->ChooseTarget(mScene, &target, true);
        break;
    }
    return target;
}

// A random zone the batter hits as the region asks for. With no such zone the choice falls back from
// cold to warm to hot, and from hot to the others.
cPitchZone* cPitchZones::ChooseZone(int region)
{
    int zone = PITCHERZONE_MIDDLE;
    if (region <= PITCHREGION_RANDOMINZONE)
        return &mEntries[PITCHERZONE_LEFT + mScene->mRandom->Random(8, "/mvp2004/source/common/ai/pitcher/pitcheraicpu.cpp", 284)];

    if (region == PITCHREGION_COLD && mColdCount > 0) {
        zone = mColdZones[mScene->mRandom->Random(mColdCount, "/mvp2004/source/common/ai/pitcher/pitcheraicpu.cpp", 291)];
    } else if (region >= PITCHREGION_WARM && region <= PITCHREGION_COLD && mWarmCount > 0) {
        zone = mWarmZones[mScene->mRandom->Random(mWarmCount, "/mvp2004/source/common/ai/pitcher/pitcheraicpu.cpp", 296)];
    } else if (region >= PITCHREGION_HOT && region <= PITCHREGION_COLD && mHotCount > 0) {
        zone = mHotZones[mScene->mRandom->Random(mHotCount, "/mvp2004/source/common/ai/pitcher/pitcheraicpu.cpp", 301)];
    } else if (region == PITCHREGION_HOT && mHotCount == 0) {
        if (mWarmCount > 0)
            zone = mWarmZones[mScene->mRandom->Random(mWarmCount, "/mvp2004/source/common/ai/pitcher/pitcheraicpu.cpp", 308)];
        else
            zone = mColdZones[mScene->mRandom->Random(mColdCount, "/mvp2004/source/common/ai/pitcher/pitcheraicpu.cpp", 313)];
    }
    return &mEntries[zone];
}

// The zone of one of the batter's nine cells, which count from 2, column by column from the upper
// left.
int cPitchZones::GetEntryIndex(int cell)
{
    int zone = PITCHERZONE_MIDDLE;
    switch (cell) {
    case 2:
        zone = PITCHERZONE_UPPERLEFT;
        break;
    case 3:
        zone = PITCHERZONE_LEFT;
        break;
    case 4:
        zone = PITCHERZONE_LOWERLEFT;
        break;
    case 5:
        zone = PITCHERZONE_TOP;
        break;
    case 6:
        zone = PITCHERZONE_MIDDLE;
        break;
    case 7:
        zone = PITCHERZONE_BOTTOM;
        break;
    case 8:
        zone = PITCHERZONE_UPPERRIGHT;
        break;
    case 9:
        zone = PITCHERZONE_RIGHT;
        break;
    case 10:
        zone = PITCHERZONE_LOWERRIGHT;
        break;
    default:
        zone = PITCHERZONE_MIDDLE;
        break;
    }
    return zone;
}

// Sorts the zones into the batter's cold, warm and hot ones.
void cPitchZones::RebuildZoneLists()
{
    for (int i = 0; i < 11; ++i) {
        mHotZones[i] = -1;
        mWarmZones[i] = -1;
        mColdZones[i] = -1;
    }
    mHotCount = 0;
    mWarmCount = 0;
    mColdCount = 0;
    cHotColdZones& preferences = mScene->mUnk700->mUnk3A4->mZones;
    for (int cell = 2; cell <= 10; ++cell) {
        int tier = preferences.GetRating(cell);
        int zone = preferences.mUnk24[cell - 2];
        mEntries[GetEntryIndex(cell)].mPreferenceTier = tier;
        if (tier == -1)
            tier = 1;
        if (tier == 0) {
            if (zone != -1)
                mColdZones[mColdCount++] = zone;
        } else if (tier == 1) {
            if (zone != -1)
                mWarmZones[mWarmCount++] = zone;
        } else if (tier == 2) {
            if (zone != -1)
                mHotZones[mHotCount++] = zone;
        }
    }
}

// Empties the lists of zones.
void cPitchZones::Clear()
{
    for (int i = 0; i < 11; ++i) {
        mHotZones[i] = -1;
        mWarmZones[i] = -1;
        mColdZones[i] = -1;
    }
    mHotCount = 0;
    mWarmCount = 0;
    mColdCount = 0;
}

// Lays out the center and the eight surrounding aim zones, plus the two fallback entries.
void cPitchZones::SetBounds(COORD2 inner, COORD2 outer, cPitcherAICPU* owner)
{
    mOwner = owner;
    COORD2 opposite0 = PitchZoneCorner(-inner.x, inner.y);
    COORD2 first0 = PitchZoneCorner(inner.x, -inner.y);
    mEntries[PITCHERZONE_MIDDLE].SetZoneBounds(first0, opposite0, PITCHERZONE_MIDDLE, PITCHREGION_HOT, 0);
    COORD2 opposite7 = PitchZoneCorner(-outer.x, -inner.y);
    COORD2 first7 = PitchZoneCorner(-inner.x, -outer.y);
    mEntries[PITCHERZONE_LOWERLEFT].SetZoneBounds(first7, opposite7, PITCHERZONE_LOWERLEFT, PITCHREGION_HOT, 0);
    COORD2 opposite1 = PitchZoneCorner(-outer.x, inner.y);
    COORD2 first1 = PitchZoneCorner(-inner.x, -inner.y);
    mEntries[PITCHERZONE_LEFT].SetZoneBounds(first1, opposite1, PITCHERZONE_LEFT, PITCHREGION_HOT, 0);
    COORD2 opposite5 = PitchZoneCorner(-outer.x, outer.y);
    COORD2 first5 = PitchZoneCorner(-inner.x, inner.y);
    mEntries[PITCHERZONE_UPPERLEFT].SetZoneBounds(first5, opposite5, PITCHERZONE_UPPERLEFT, PITCHREGION_HOT, 0);
    COORD2 opposite3 = PitchZoneCorner(-inner.x, outer.y);
    COORD2 first3 = PitchZoneCorner(inner.x, inner.y);
    mEntries[PITCHERZONE_TOP].SetZoneBounds(first3, opposite3, PITCHERZONE_TOP, PITCHREGION_HOT, 0);
    COORD2 opposite4 = PitchZoneCorner(-inner.x, -inner.y);
    COORD2 first4 = PitchZoneCorner(inner.x, -outer.y);
    mEntries[PITCHERZONE_BOTTOM].SetZoneBounds(first4, opposite4, PITCHERZONE_BOTTOM, PITCHREGION_HOT, 0);
    COORD2 opposite2 = PitchZoneCorner(inner.x, inner.y);
    COORD2 first2 = PitchZoneCorner(outer.x, -inner.y);
    mEntries[PITCHERZONE_RIGHT].SetZoneBounds(first2, opposite2, PITCHERZONE_RIGHT, PITCHREGION_HOT, 0);
    COORD2 opposite6 = PitchZoneCorner(inner.x, outer.y);
    COORD2 first6 = PitchZoneCorner(outer.x, inner.y);
    mEntries[PITCHERZONE_UPPERRIGHT].SetZoneBounds(first6, opposite6, PITCHERZONE_UPPERRIGHT, PITCHREGION_HOT, 0);
    COORD2 opposite8 = PitchZoneCorner(inner.x, -inner.y);
    COORD2 first8 = PitchZoneCorner(outer.x, -outer.y);
    mEntries[PITCHERZONE_LOWERRIGHT].SetZoneBounds(first8, opposite8, PITCHERZONE_LOWERRIGHT, PITCHREGION_HOT, 0);
    COORD2 corner9 = PitchZoneCorner(0.0f, 0.0f);
    mEntries[PITCHERZONE_OUTER_OBVIOUSBALL].SetZoneBounds(corner9, corner9, PITCHERZONE_OUTER_OBVIOUSBALL, PITCHREGION_COLD, 0);
    mEntries[PITCHERZONE_OUTER_OBVIOUSBALL].mPreferenceTier = -1;
    COORD2 corner10 = PitchZoneCorner(0.0f, 0.0f);
    mEntries[PITCHERZONE_UIIW_OBVIOUSBALL].SetZoneBounds(corner10, corner10, PITCHERZONE_UIIW_OBVIOUSBALL, PITCHREGION_COLD, 0);
    mEntries[PITCHERZONE_UIIW_OBVIOUSBALL].mPreferenceTier = -1;
}

// Initializes the list and associates this part with its owning pitcher and scene.
cPitcherAICPU::cPitcherAICPU(cPitcherAIState* state, cPitcherAI* ai, cTPScene* scene)
    : mList(scene)
{
    mState = state;
    mAI = ai;
    mScene = scene;
    Reset();
}

// Clears the pitching state, restores the default bounds, and resets the last two values.
void cPitcherAICPU::Reset()
{
    mHasRandomAim = 0;
    mList.Clear();
    mList.SetBounds(PitchZoneCorner(0.4f, 0.4f), PitchZoneCorner(1.0f, 1.0f), this);
    mUnk2E8 = 1.0f;
    mUnk2EC = 0;
}

// How far the CPU's accuracy strays from a perfect pitch.
float gCPUAccuracySpread = 0.12f;

static const int gRecentPitches[4] = {0, 12, 8, 5};

// By difficulty: the rolls out of 100 below which the CPU's quick pick takes the pitcher's first,
// second and third pitch.
static const int gRookiePitchOdds[3] = {80, 0, 101};
static const int gProPitchOdds[3] = {80, 87, 101};
static const int gAllStarPitchOdds[3] = {75, 87, 101};
static const int gMVPPitchOdds[3] = {70, 85, 101};

// A hitter with a high rating sees more pitches off the plate, a fast one fewer: a walk puts the
// speed on base.
float cPitcherAICPU::GetBallChanceForBatter(const cPitchSituation& situation)
{
    float chance = 0.0f;
    cPlayer* batter = situation.mBatter;
    if (batter->mBattingRatings.GetPower(batter->mPitcherHand, batter->mScene, batter->mInt708, 1) > 0.9f)
        chance += 0.03f;
    if (situation.mBatter->mFloat4C > 0.95f)
        chance -= 0.06f;
    else if (situation.mBatter->mFloat4C > 0.9f)
        chance -= 0.04f;
    else if (situation.mBatter->mFloat4C > 0.85f)
        chance -= 0.02f;
    return chance;
}

// The first pitches of an at-bat: usually a strike, more often a ball to batters who chase.
int cPitcherAICPU::ChooseRegionEarly(const cPitchSituation& situation)
{
    const float chances[4][4] = {
        {0.0f, 0.0f, 0.0f, 0.0f},
        {0.37f, 0.34f, 0.3f, 0.0f},
        {0.5f, 0.43f, 0.35f, 0.0f},
        {0.52f, 0.45f, 0.37f, 0.0f},
    };
    int side = !mScene->mBackend->mGame.mState->mState.mBattingSide;
    int difficulty = mScene->mBackend->mSettings->GetDifficulty(side);
    float chance = chances[difficulty][situation.mBalls];
    int swings = 0;
    float swingRate = mScene->mBackend->mConditions->mPitchLog->GetChaseRate(side, &swings, gRecentPitches[difficulty]);
    const float weights[4] = {0.0f, 0.1f, 0.15f, 0.25f};
    chance += weights[difficulty] * swingRate;

    cDefSubstitutionMgr* substitutions = mScene->mUnk700->mDefSubstitution;
    int runs = substitutions->GetSideInningRuns(side, true);
    if (runs > 0 && mScene->mUnk700->mDefSubstitution->IsBullpenCold(side)
        && substitutions->GetReplacementUrgency(mScene->GetPlayer(kSlotPitcher)) > 120)
        chance += runs * 0.2f;
    chance += GetBallChanceForBatter(situation);
    ScaleBallChance(&chance);
#line 629
    if (mScene->RandomFloat(1.0f, __FILE__, __LINE__) >= chance)
        return PITCHREGION_RANDOMINZONE;
    return PITCHREGION_BALL;
}

// Moves the chance of a ball with the pitcher's control and the difficulty.
void cPitcherAICPU::ScaleBallChance(float* chance)
{
    const float offsets[4] = {-0.6f, -0.5f, -0.3f, -0.2f};
    int side = !mScene->mBackend->mGame.mState->mState.mBattingSide;
    int difficulty = mScene->mBackend->mSettings->GetDifficulty(side);
    float scale = mScene->GetPlayer(kSlotPitcher)->BlendTuningValues(2, 0.0f, 2.0f);
    scale += offsets[difficulty];
    *chance *= scale;
}

// Ahead in the count: a ball costs little, so the pitcher tempts the batter more.
int cPitcherAICPU::ChooseRegionAhead(const cPitchSituation& situation)
{
    const float chances[4][4] = {
        {0.0f, 0.0f, 0.0f, 0.0f},
        {0.42f, 0.4f, 0.32f, 0.05f},
        {0.47f, 0.45f, 0.32f, 0.05f},
        {0.5f, 0.46f, 0.32f, 0.05f},
    };
    int side = !mScene->mBackend->mGame.mState->mState.mBattingSide;
    int difficulty = mScene->mBackend->mSettings->GetDifficulty(side);
    float chance = chances[difficulty][situation.mBalls];
    int swings = 0;
    float swingRate = mScene->mBackend->mConditions->mPitchLog->GetChaseRate(side, &swings, gRecentPitches[difficulty]);
    const float weights[4] = {0.0f, 0.1f, 0.15f, 0.25f};
    chance += weights[difficulty] * swingRate;

    cDefSubstitutionMgr* substitutions = mScene->mUnk700->mDefSubstitution;
    int runs = substitutions->GetSideInningRuns(side, true);
    if (runs > 0 && substitutions->IsBullpenCold(side)
        && substitutions->GetReplacementUrgency(mScene->GetPlayer(kSlotPitcher)) > 120)
        chance += runs * 0.2f;
    chance += GetBallChanceForBatter(situation);
    ScaleBallChance(&chance);
#line 690
    if (mScene->RandomFloat(1.0f, __FILE__, __LINE__) >= chance)
        return PITCHREGION_RANDOMINZONE;
    return PITCHREGION_BALL;
}

// Two balls: a good hitter with a runner in scoring position gets a strike.
int cPitcherAICPU::ChooseRegionTwoBalls(const cPitchSituation& situation)
{
    if (MissesZone())
        return PITCHREGION_BALL;
    cPlayer* batter = situation.mBatter;
    if (batter->mBattingRatings.GetPower(batter->mPitcherHand, batter->mScene, batter->mInt708, 1) > 0.9f
        && (situation.mRunnerOnSecond || situation.mRunnerOnThird))
        return PITCHREGION_RANDOMINZONE;

    const float chances[3] = {0.2f, 0.3f, 0.4f};
    int side = !mScene->mBackend->mGame.mState->mState.mBattingSide;
    int difficulty = mScene->mBackend->mSettings->GetDifficulty(side);
    float chance = chances[situation.mStrikes];
    int swings = 0;
    float swingRate = mScene->mBackend->mConditions->mPitchLog->GetChaseRate(side, &swings, gRecentPitches[difficulty]);
    const float weights[4] = {0.0f, 0.1f, 0.15f, 0.25f};
    chance += weights[difficulty] * swingRate;
    chance += GetBallChanceForBatter(situation);
    ScaleBallChance(&chance);
#line 732
    if (mScene->RandomFloat(1.0f, __FILE__, __LINE__) >= chance)
        return PITCHREGION_RANDOMINZONE;
    return PITCHREGION_BALL;
}

// Three balls: throw a strike, and on 3-0 to an ordinary hitter throw it down the middle.
int cPitcherAICPU::ChooseRegionThreeBalls(const cPitchSituation& situation)
{
    if (MissesZone())
        return PITCHREGION_BALL;
    cPlayer* batter = mScene->mPlayers[kSlotBatter];
    int region;
    if (batter->mBattingRatings.GetPower(batter->mPitcherHand, batter->mScene, batter->mInt708, 1) < 0.9f
        && situation.mStrikes == 0)
        region = PITCHREGION_DOWNTHEMIDDLE;
    else
        region = PITCHREGION_RANDOMINZONE;
    return region;
}

// Whether to walk a dangerous hitter without saying so: late in a close game, with a base to put
// him on and an easier hitter behind him.
bool cPitcherAICPU::ShouldPitchAround()
{
    bool pitchAround = false;
    cPlayer* batter = mScene->GetCurrentBatter();
    cPlayer* onDeck = mScene->GetUpcomingBatter(1, 1);
    cTPScene* scene = mScene;
    cBackend* game = scene->mBackend;
    if (onDeck && batter && game && onDeck->mInt460 != 0
        && game->mGame.mState->GetStrikes() < *gStrikesForOut - 1
        && game->mGame.mState->GetOuts() > 0 && game->mGame.mState->GetInning() > 5
        && abs(game->mGame.mState->GetTeam(0)->GetRuns() - game->mGame.mState->GetTeam(1)->GetRuns()) <= 3) {
        bool first = scene->GetPlayer(kSlotRunnerFirst) != 0;
        bool second = scene->GetPlayer(kSlotRunnerSecond) != 0;
        bool third = scene->GetPlayer(kSlotRunnerThird) != 0;
        if ((second || third) && !first) {
            const float good = 0.75f;
            if (batter->mBattingRatings.GetPower(batter->mPitcherHand, batter->mScene, batter->mInt708, 1) >= good
                && onDeck->mBattingRatings.GetPower(onDeck->mPitcherHand, onDeck->mScene, onDeck->mInt708, 1) < good)
                pitchAround = true;
        }
    }
    return pitchAround;
}

// Picks the part of the plate to aim at from the count.
int cPitcherAICPU::ChooseRegion(const cPitchSituation& situation)
{
    int count = mScene->mUnk700->GetPitchCountIndex();
    if (ShouldPitchAround())
        return PITCHREGION_UIIW_BALL;
    if (MissesZone())
        return PITCHREGION_UIIW_BALL;
    switch (count) {
    case PITCHCOUNT_30:
    case PITCHCOUNT_31:
    case PITCHCOUNT_32:
        return ChooseRegionThreeBalls(situation);
    case PITCHCOUNT_20:
    case PITCHCOUNT_21:
    case PITCHCOUNT_22:
        return ChooseRegionTwoBalls(situation);
    case PITCHCOUNT_00:
    case PITCHCOUNT_10:
    case PITCHCOUNT_11:
        return ChooseRegionEarly(situation);
    case PITCHCOUNT_01:
    case PITCHCOUNT_02:
    case PITCHCOUNT_12:
        return ChooseRegionAhead(situation);
    default:
        return PITCHREGION_COLD;
    }
}

// The lowest difficulty's aim: a small chance of a ball by the count, else anywhere on the plate.
COORD2 cPitcherAICPU::ChooseEasyAim()
{
    int count = mScene->mUnk700->GetPitchCountIndex();
    COORD2 target = gZeroCoord2;
    const float threeBalls = 0.09f;
    const float early = 0.2f;
    const float twoBalls = 0.225f;
    float chance = threeBalls;
    switch (count) {
    case PITCHCOUNT_30:
    case PITCHCOUNT_31:
    case PITCHCOUNT_32:
        chance = threeBalls;
        break;
    case PITCHCOUNT_20:
    case PITCHCOUNT_21:
    case PITCHCOUNT_22:
        chance = twoBalls;
        break;
    case PITCHCOUNT_00:
    case PITCHCOUNT_10:
    case PITCHCOUNT_01:
    case PITCHCOUNT_11:
    case PITCHCOUNT_02:
    case PITCHCOUNT_12:
    default:
        chance = early;
        break;
    }
#line 895
    float roll = mScene->RandomFloat(1.0f, __FILE__, __LINE__);
    if (roll < chance) {
        target = mList.ChooseTarget(PITCHREGION_BALL);
    } else {
        const float edge = 1.0f;
        if (MissesZone()) {
            target = mList.ChooseTarget(PITCHREGION_BALL);
        } else {
#line 909
            target.x = -edge + mScene->RandomFloat(edge * 2.0f, __FILE__, __LINE__);
            target.y = -edge + mScene->RandomFloat(edge * 2.0f, __FILE__, __LINE__);
        }
    }
    return target;
}

// The batting mini-game: picks one side of the plate for each pitch and tips off the batter.
bool cPitcherAICPU::ChooseMiniGameAim(COORD2* target)
{
    if (!mUnk2EC) {
        mUnk2EC = 1;
#line 1053
        target->y = Interpolate(-1.0f, mScene->RandomFloat(1.0f, __FILE__, __LINE__), 1.0f);
#line 1055
        float roll = mScene->RandomFloat(1.0f, __FILE__, __LINE__);
        if (roll < 0.33f)
#line 1059
            target->x = Interpolate(-1.0f, mScene->RandomFloat(1.0f, __FILE__, __LINE__), -0.4f);
        else if (roll < 0.67f)
#line 1063
            target->x = Interpolate(-0.4f, mScene->RandomFloat(1.0f, __FILE__, __LINE__), 0.4f);
        else
#line 1067
            target->x = Interpolate(0.4f, mScene->RandomFloat(1.0f, __FILE__, __LINE__), 1.0f);
        RaisePitchTipOff(target);
    }
    return true;
}

// Tells the batting mini-game which third of the plate, as the batter sees it, the pitch is going to.
void cPitcherAICPU::RaisePitchTipOff(COORD2* target)
{
    int side = mScene->GetCurrentBatter()->IsLeftHanded();
    cPitchTipOffEvent event;
    if (target->x >= -1.0f && target->x <= -0.4f) {
        if (side)
            event.SetThird(2);
        else
            event.SetThird(0);
    } else if (target->x >= -0.4f && target->x <= 0.4f) {
        event.SetThird(1);
    } else {
        if (side)
            event.SetThird(0);
        else
            event.SetThird(2);
    }
    RaiseEvent(&mScene->mSceneEventNode, event.GetCode(), &event, 0, 0);
}

// Samples each aim axis independently across the full normalized range.
bool cPitcherAICPU::ChooseUniformAim(COORD2* target)
{
#line 1121
    target->x = Interpolate(-1.0f, mScene->RandomFloat(1.0f, __FILE__, __LINE__), 1.0f);
    target->y = Interpolate(-1.0f, mScene->RandomFloat(1.0f, __FILE__, __LINE__), 1.0f);
    return true;
}

// Whether the pitcher loses the zone on this pitch. His walks against batters faced set the chance,
// and it grows as he tires.
bool cPitcherAICPU::MissesZone()
{
    cPlayer* pitcher = mScene->GetPlayer(kSlotPitcher);
    if (!pitcher)
        return false;
    int walks = pitcher->GetPitchingSplitStat(0, 2, 1);
    int batters = pitcher->GetPitchingSplitStat(10, 2, 1);
    float chance = 0.1f;
    if (batters > 100)
        chance = (float)(walks < 5 ? 5 : walks) / batters;
    chance = chance > 0.15f ? 0.15f : chance < 0.01f ? 0.01f : chance;
    walks = pitcher->GetPitchingSplitStat(0, 2, 0);
    batters = pitcher->GetPitchingSplitStat(10, 2, 0);
    float recent = 0.0f;
    if (batters > 0)
        recent = (float)walks / batters;
    recent = chance > 0.1f ? 0.1f : chance < 0.0f ? 0.0f : chance;

    cPlayerPitcher& arm = *pitcher;
    float tired = 1.0f - arm.GetEffectiveStamina();
    float extra = chance;
    float missChance = chance;
    missChance += tired * extra;
    missChance = ClampToUnit(missChance);
    missChance = missChance > 0.15f ? 0.15f : missChance < 0.0f ? 0.0f : missChance;
    if (recent > chance)
        missChance = chance * 0.5f;
    else if (arm.mIsPitching && mScene->mBackend->mGame.mState->mState.mBalls == 3)
        missChance = chance + 0.33f;
#line 1202
    float roll = mScene->RandomFloat(1.0f, __FILE__, __LINE__);
    return roll < missChance;
}

// The pitching mini-game: aims at a random spot on the target grid and throws the pitch that its
// cell asks for.
bool cPitcherAICPU::ChooseGridAim(COORD2* target, int* pitch)
{
    cPitchingGrid* grid = cOverlayManager::sManager->AsPMG()->GetGrid(mScene);
    if (grid) {
        int column, row;
        float reach = grid->mReach - 0.1f;
#line 1214
        target->x = mScene->RandomFloat(reach * 2.0f, __FILE__, __LINE__) - reach;
        target->y = mScene->RandomFloat(reach * 2.0f, __FILE__, __LINE__) - reach;
        grid->FindCell(*target, &column, &row);
        int cell = grid->GetCellPitch(column, row);
        *pitch = mAI->GetDeliveryPitch(4, cell);
    }
    return true;
}

// Where the CPU aims this pitch.
bool cPitcherAICPU::ChooseAim(COORD2* target)
{
    if (mScene->mMode == 7)
        return ChooseMiniGameAim(target);
    if (mScene->GetRules()->mUnk40)
        return ChooseRandomAimOffset(target);
    if (mScene->GetRules()->mUnk44)
        return ChooseUniformAim(target);

    int pickTarget = 1;
    int pitch = mAI->GetPitch();
    cPlayer* pitcher = mScene->GetLineupPlayer(4, 0);
    cBackend* game = mScene->mBackend;
    if (game->mSettings->GetDifficulty(pitcher->mInt708) == 0) {
        *target = ChooseEasyAim();
        if (IsSlowPitch(pitch) && target->y > 0.0f)
            target->y *= -target->y;
    } else {
        cPitchTables::PitchEntry entry;
        mState->mPitchTables.FindPitchEntry(4, pitch, &entry);
        cPlayer* batter = mScene->GetCurrentBatter();
        bool first = mScene->GetPlayer(kSlotRunnerFirst) != 0;
        bool second = mScene->GetPlayer(kSlotRunnerSecond) != 0;
        bool third = mScene->GetPlayer(kSlotRunnerThird) != 0;
        cPitchSituation situation(batter, first, second, third, game->mGame.mState->mState.mBalls,
                                  game->mGame.mState->mState.mStrikes);
        int region = gHotColdZoneLock == PITCHREGION_NONE ? ChooseRegion(situation) : gHotColdZoneLock;
#line 1296
        if (region == PITCHREGION_BALL && mScene->Random(100, __FILE__, __LINE__) < 50
            && !IsHardPitch(pitch)) {
            cPitchTables::PitchEntry breaking;
            mState->mPitchTables.FindPitchEntry(4, pitch, &breaking);
            COORD2 direction = GetPitchBreak(&breaking, 0);
            *target = mList.ChooseTarget(PITCHREGION_HOT);
            if (target->y > 0.0f) {
                target->y = target->y * 0.4f + 0.8f;
            } else {
                COORD2 movement = Scale(direction, breaking.mMovement);
                float end = target->y + movement.y;
                const float ground = -1.2f;
                if (end < ground)
                    AddTo(*target, Scale(direction, breaking.mMovement * 0.6f));
                else
                    AddTo(*target, Scale(direction, breaking.mMovement));
            }
        }
        if (pickTarget)
            *target = mList.ChooseTarget(region);
    }
    return true;
}

// Whether to put the batter on with four wide ones. Early in the late innings the pitcher works
// around him instead.
bool cPitcherAICPU::ShouldWalkBatter()
{
    int inning = mScene->mBackend->mGame.mState->mState.mInning;
    bool pitchAround = ShouldPitchAround();
    bool walk = IsWalkSituation();
    if (pitchAround && !walk)
        return false;
    if (!pitchAround && walk)
        return true;
    if (!pitchAround && !walk)
        return false;
    return inning < 5 || inning > 6;
}

// Whether the game calls for an intentional walk. In the last inning that takes the home team at
// bat, a tie, nobody out and a runner on third, or on second with first open. Past the fifth, with
// at most three runs between the teams and first open, there are three more reasons: a hitter at
// 0.98 or above in both power and contact, with the bases empty or a margin of 0 or -1; and with
// any other margin and a runner on, a hitter above 0.94 in both, or an easier one on deck. The last
// needs one or two out, where the pitcher on deck counts too, or both second and third taken.
bool cPitcherAICPU::IsWalkSituation()
{
    cTPScene* scene = mScene;
    cBackend* game = scene->mBackend;
    int lastInning = game->mSettings->mInningLimit - 1;
    int inningsLeft = lastInning - game->mGame.mState->GetInning();
    int strikes = game->mGame.mState->GetStrikes();
    int outs = game->mGame.mState->GetOuts();
    bool first = scene->GetPlayer(kSlotRunnerFirst) != 0;
    bool second = scene->GetPlayer(kSlotRunnerSecond) != 0;
    bool third = scene->GetPlayer(kSlotRunnerThird) != 0;
    int runs = game->mGame.mState->GetTeam(game->mGame.mState->mState.GetFieldingSide())->GetRuns();
    int opponentRuns = game->mGame.mState->GetTeam(game->mGame.mState->GetBattingSide())->GetRuns();
    int lead = runs - opponentRuns;
    bool tied = runs == opponentRuns;
    cPlayer* player = mScene->GetCurrentBatter();
    float power = player->mBattingRatings.GetPower(player->mPitcherHand, player->mScene, player->mInt708, 1);
    float contact = player->mBattingRatings.GetContact(player->mPitcherHand, player->mScene, player->mInt708, 1);
    player = mScene->GetUpcomingBatter(1, 1);
    float onDeckPower = player->mBattingRatings.GetPower(player->mPitcherHand, player->mScene, player->mInt708, 1);
    float onDeckContact = player->mBattingRatings.GetContact(player->mPitcherHand, player->mScene, player->mInt708, 1);
    int position = player->mInt460;

    if (first && second && third)
        return false;
    if (strikes == 2)
        return false;
    if (inningsLeft <= 0 && mScene->mBackend->mGame.mState->mState.mBattingSide == TEAM_HOME && tied
        && outs == 0 && (third || (first && third) || (second && !first == true)))
        return true;

    bool easierOnDeck = false;
    if ((power > 0.74f || contact > 0.74f) && onDeckPower < 0.8f && onDeckContact < 0.8f)
        easierOnDeck = true;
    int margin = lead - 1;
    if (first)
        margin--;
    if (second == true)
        margin--;
    if (third == true)
        margin--;
    if (game->mGame.mState->GetInning() > 4 && abs(lead) <= 3) {
        const float greatPower = 0.98f;
        const float greatContact = 0.98f;
        if (!first) {
            if (!second == true && !third == true) {
                if (power < greatPower || contact < greatContact)
                    return false;
                return true;
            } else if (!first == true) {
                if (margin == 0) {
                    if (power < 0.98f || contact < 0.98f)
                        return false;
                    return true;
                } else if (margin == -1) {
                    if (power < 0.98f || contact < 0.98f)
                        return false;
                    return true;
                } else {
                    if (power > 0.94f && contact > 0.94f)
                        return true;
                    if (outs == 0 && second && third && easierOnDeck)
                        return true;
                    if ((outs == 1 || outs == 2) && (second || third)) {
                        if (position == 0)
                            return true;
                        if (easierOnDeck)
                            return true;
                    }
                }
            }
        }
    }
    return false;
}

// The query used after starting the AI countdown currently returns zero.
float cPitcherAICPU::GetUnusedCountdownValue()
{
    return 0.0f;
}

// Whether to throw a pitchout: a fast runner on first alone in a close game, and a count that can
// spare the ball.
bool cPitcherAICPU::ShouldPitchOut()
{
    cBackend* game = mScene->mBackend;
    int lastInning = game->mSettings->mInningLimit - 1;
    int inningsLeft = lastInning - game->mGame.mState->GetInning();
    if (inningsLeft <= 5
        && abs(game->mGame.mState->GetTeam(game->mGame.mState->mState.GetFieldingSide())->GetRuns()
               - game->mGame.mState->GetTeam(game->mGame.mState->GetBattingSide())->GetRuns()) <= 3) {
        cPlayer* runner = mScene->mPlayers[kSlotRunnerFirst];
        if (runner && runner->mFloat4C > 0.7f) {
            bool second = mScene->GetPlayer(kSlotRunnerSecond) != 0;
            bool third = mScene->GetPlayer(kSlotRunnerThird) != 0;
            if (!second && !third) {
                int balls = game->mGame.mState->mState.mBalls;
                int strikes = game->mGame.mState->mState.mStrikes;
                if (balls == 0) {
                    if (strikes == 2) {
#line 1726
                        return mScene->Random(2, __FILE__, __LINE__) == 0;
                    } else if (strikes == 1) {
#line 1731
                        return mScene->Random(4, __FILE__, __LINE__) == 0;
                    } else if (strikes == 0) {
#line 1736
                        return mScene->Random(6, __FILE__, __LINE__) == 0;
                    }
                }
                if (balls == 1 && strikes == 2) {
#line 1741
                    return mScene->Random(5, __FILE__, __LINE__) == 0;
                }
            }
        }
    }
    return false;
}

// Picks the CPU's pitch. In the count's favour it leans on the groups of pitches meant for getting
// ahead, putting the batter away or challenging him; otherwise any pitch will do.
void cPitcherAICPU::ChoosePitch(int* pitch)
{
    int side = mScene->GetDefendingSide();
    if (mScene->GetRules()->mUseDefaultPitches) {
        if (mScene->mMode == 2) {
            ChooseDefaultPitch(pitch);
        } else if (mScene->mMode == 7) {
            cPitchTables::PitchEntry entry;
            mState->mPitchTables.ChoosePitch(side, &entry);
            *pitch = entry.mPitch;
        } else {
            *pitch = 15;
        }
        return;
    }

    int plan;
    switch (mAI->mManager->GetPitchCountIndex()) {
    case PITCHCOUNT_30:
    case PITCHCOUNT_31:
    case PITCHCOUNT_22:
        plan = 2;
        break;
    case PITCHCOUNT_02:
        plan = 4;
        break;
    case PITCHCOUNT_12:
    case PITCHCOUNT_32:
        plan = 3;
        break;
    case PITCHCOUNT_00:
    case PITCHCOUNT_10:
    case PITCHCOUNT_20:
    case PITCHCOUNT_01:
    case PITCHCOUNT_11:
    case PITCHCOUNT_21:
    default:
        plan = 0;
        break;
    }

    cPitchTables::PitchEntry entry;
    const int percents[5] = {30, 45, 55, 60, 60};
    if (plan == 0) {
        mState->mPitchTables.ChoosePitch(side, &entry);
    } else if (plan == 1) {
        mState->mPitchTables.ChooseCloseScorePitch(side, &entry);
    } else if (plan == 4) {
#line 1859
        if (mScene->Random(100, __FILE__, __LINE__) < percents[mState->mPitchTables.GetGroup1Count(side)])
            mState->mPitchTables.ChooseGroupPitch(side, &entry);
        else
            mState->mPitchTables.ChoosePitch(side, &entry);
    } else if (plan == 2) {
#line 1874
        if (mScene->Random(100, __FILE__, __LINE__) < percents[mState->mPitchTables.GetGroup2Count(side)])
            mState->mPitchTables.ChooseOtherGroupPitch(side, &entry);
        else if (mScene->mBackend->mGame.mState->mState.mBalls == 3)
            mState->mPitchTables.ChooseCloseScorePitch(side, &entry);
        else
            mState->mPitchTables.ChoosePitch(side, &entry);
    } else if (plan == 3) {
#line 1897
        if (mScene->Random(100, __FILE__, __LINE__) < percents[mState->mPitchTables.GetCloseScoreCount(side)])
            mState->mPitchTables.ChooseCloseScorePitch(side, &entry);
        else
            mState->mPitchTables.ChoosePitch(side, &entry);
    }
    *pitch = entry.mPitch;
}

#line 1910
// Adds a random stamina adjustment when computing CPU pitch effectiveness.
float cPitcherAICPU::SampleStaminaAdjustment(int pitch)
{
    const float offset = 0.05f;
    const float top = 0.35f;
    COORD2 aim = mAI->GetChosenAim();
    float spread = top + offset;
    if ((abs(aim.x) > 1.0f || abs(aim.y) > 1.0f) && IsHardPitch(pitch))
        spread = 0.15f;

    float adjustment = 0.0f;
#line 1931
    float draw = mScene->RandomFloat(spread, __FILE__, __LINE__);
    adjustment = -offset + draw;
    if (mScene->mMode == 8)
        adjustment = 1.0f;
    return adjustment;
}

// Combines CPU delivery factors with the signed adjustment associated with the pitch's base score.
float GetCPUPitchAdjustment(float stamina, float pitchValue, float adjustedStamina, float baseScore)
{
    const float staminaLow = 0.75f;
    const float staminaHigh = 1.0f;
    const float pitchLow = 0.9f;
    const float pitchHigh = 1.0f;
    const float adjustmentLow = 0.85f;
    const float adjustmentHigh = 1.0f;
    if (adjustedStamina < stamina * 0.5f)
        adjustedStamina = 0.0f;

    float staminaFactor = Interpolate(staminaLow, stamina, staminaHigh);
    float pitchFactor = Interpolate(pitchLow, pitchValue, pitchHigh);
    float adjustmentFactor = Interpolate(adjustmentLow, 1.0f - adjustedStamina, adjustmentHigh);
    float offset = 0.0f;
    int index = (int)(float)ceil(baseScore * 5.0f);
    index = index > 5 ? 5 : index < 1 ? 1 : index;

    switch (index) {
    case 1: offset = 0.1f; break;
    case 2: offset = 0.05f; break;
    case 3: offset = 0.0f; break;
    case 4: offset = -0.05f; break;
    case 5: offset = -0.1f; break;
    }
    float adjustment = staminaFactor * pitchFactor * adjustmentFactor - offset;
    return adjustment;
}

// CPU deliveries use full effectiveness and an accuracy sample centered on zero.
void cPitcherAICPU::SetCPUAccuracy()
{
    cPitcherAI::DeliveryInput& delivery = mAI->mDelivery;
    float accuracy = mScene->RandomizeClampedValue(0.5f, gCPUAccuracySpread);
    accuracy = Interpolate(-1.0f, accuracy, 1.0f);
    delivery.mAccuracy = accuracy;
    delivery.mEffectiveness = 1.0f;
}

// How well the CPU throws the pitch: its effectiveness from the pitcher's stamina, and its accuracy
// from a roll for a perfect pitch, then one for a poor one.
void cPitcherAICPU::RollDelivery(int pitch)
{
    cPitcherAI::DeliveryInput& delivery = mAI->mDelivery;
    cPitchTables::PitchEntry entry;
    int side = mScene->GetDefendingSide();
    mState->mPitchTables.FindPitchEntry(side, pitch, &entry);
    cPlayer* pitcher = mScene->GetLineupPlayer(side, 0);
    cPlayerPitcher& arm = *pitcher;
    int difficulty = mScene->mBackend->mSettings->GetDifficulty(pitcher->mInt708);
    float stamina = arm.GetEffectiveStamina();
    float effectiveness = SampleStaminaAdjustment(pitch) + stamina;
    effectiveness = effectiveness > 1.0f ? 1.0f : effectiveness < 0.0f ? 0.0f : effectiveness;

    const float starterLows[4] = {0.0f, 0.2f, 0.4f, 0.6f};
    const float lows[4] = {0.5f, 0.9f, 0.92f, 0.94f};
    float highs[4] = {0.75f, 1.0f, 1.0f, 1.0f};
    const float* low = lows;
    if (pitcher && arm.mRoleOrNone == PITCHERROLE_STARTER)
        low = starterLows;
    if (difficulty == 0)
        highs[0] = pitcher->BlendTuningValues(62, 0.5f, 1.0f);
    effectiveness = Interpolate(low[difficulty], effectiveness, highs[difficulty]);

    const float wildChances[4] = {0.09f, 0.06f, 0.04f, 0.02f};
#line 2041
    float roll = mScene->RandomFloat(1.0f, __FILE__, __LINE__);
    bool wild = roll < wildChances[difficulty];
    if (gForceWildPitches)
        wild = true;
    if (wild) {
        float edge = gGoodAccuracyXlat.Evaluate(1.0f);
        float range = 1.0f - edge;
#line 2052
        delivery.mAccuracy = mScene->RandomFloat(range, __FILE__, __LINE__) + edge;
        if (gForceWildPitches)
            delivery.mAccuracy = 1.0f;
    } else {
        const float perfectChances[4] = {0.08f, 0.25f, 0.5f, 0.75f};
#line 2065
        float draw = mScene->RandomFloat(1.0f, __FILE__, __LINE__);
        float adjustment = GetCPUPitchAdjustment(stamina, entry.mControl, effectiveness, entry.GetBaseScore());
        float perfectChance = perfectChances[difficulty] * (adjustment * 0.5f + 0.5f);
        if (draw < perfectChance) {
            delivery.mAccuracy = 0.0f;
        } else {
            delivery.mAccuracy = gGoodAccuracyXlat.Evaluate(draw);
            float good = mScene->mPitchMeter->GetPerfectAccuracy();
            if (abs(delivery.mAccuracy) < good)
                delivery.mAccuracy = Sign(delivery.mAccuracy) * (good + 0.01f);
        }
    }
    delivery.mUnk1C = delivery.mAccuracy;
#line 2084
    if (delivery.mUnk1C != 0.0f && mScene->Random(2, __FILE__, __LINE__))
        delivery.mUnk1C = -delivery.mUnk1C;
    delivery.mPitch = pitch;
    delivery.mEffectiveness = effectiveness;
}

// Sets how well the CPU throws the pitch, by the scene's mode and rules.
void cPitcherAICPU::SetDelivery(int pitch)
{
    cPitcherAI::DeliveryInput& delivery = mAI->mDelivery;
    if (mScene->mMode == 3) {
        SetCPUAccuracy();
    } else if (mScene->GetRules()->mUnk40) {
        delivery.mAccuracy = 0.0f;
        delivery.mEffectiveness = 1.0f;
    } else if (mScene->GetRules()->mUnk44) {
        delivery.mAccuracy = 0.0f;
        if (mScene->mMode == 7)
            delivery.mEffectiveness = mUnk2E8;
        else
            delivery.mEffectiveness = 1.0f;
    } else {
        RollDelivery(pitch);
    }
}

// Whether the CPU throws a pitchout.
bool cPitcherAICPU::WantsPitchout()
{
    return ShouldPitchOut();
}

// The CPU never throws at the batter.
int cPitcherAICPU::WantsToThrowAtBatter()
{
    return 0;
}

// Scene mode 3 uses the AI's +0x7C value in place of the default.
int cPitcherAICPU::IsPitchSelected(int*)
{
    switch (mScene->mMode) {
    case 3:
        return mAI->mPitchAllowed;
    default:
        return 1;
    }
}

// Clears the first word before the state picks its next action.
void cPitcherAICPU::ClearAimMark()
{
    mHasRandomAim = 0;
}

// A new batter: sorts the zones by how well he hits them and, once a CPU pitcher has thrown a few
// pitches, scores his pitches again.
void cPitcherAICPU::PrepareForBatter()
{
    mList.RebuildZoneLists();
    cPlayer* pitcher = mScene->GetPlayer(kSlotPitcher);
    if (pitcher && mScene->GetControllerSlot(pitcher->mInt708) == -1
        && mScene->mBackend->mConditions->mPitchLog->GetPitchCount(mScene->GetPlayer(kSlotPitcher)->mInt708) > 5)
        mState->mPitchTables.Refresh(pitcher->mInt708);
}

// Scores a pitch by blending its two ratings as the team's pitch count rises above five.
float cPitchTables::PitchEntry::GetSelectionScore() const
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

// Picks one of the three standard practice pitches, the first most of the time and less often the
// better the batting side is.
void cPitcherAICPU::ChooseDefaultPitch(int* pitch)
{
    int side = mScene->GetDefendingSide();
    int battingSide = mScene->GetBattingSide();
#line 2266
    int roll = mScene->Random(100, __FILE__, __LINE__);
    const int* limits = gRookiePitchOdds;
    switch (mScene->mBackend->mSettings->GetDifficulty(battingSide)) {
    case 1:
        limits = gProPitchOdds;
        break;
    case 2:
        limits = gAllStarPitchOdds;
        break;
    case 3:
        limits = gMVPPitchOdds;
        break;
    case 0:
    default:
        break;
    }
    int index = 0;
    while (index < 3 && roll >= limits[index])
        ++index;
    cPitchTables::PitchEntry entry;
    mState->mPitchTables.GetPitchEntry(side, index, &entry, 1);
    *pitch = entry.mPitch;
}

// Uses a small random offset on each axis when the scene requests a randomized aim.
bool cPitcherAICPU::ChooseRandomAimOffset(COORD2* target)
{
    const float spread = 0.5f;
#line 2363
    target->x = mScene->RandomFloat(spread, __FILE__, __LINE__) - 0.25f;
    target->x = target->x > 1.0f ? 1.0f : (target->x < -1.0f ? -1.0f : target->x);
#line 2366
    target->y = mScene->RandomFloat(spread, __FILE__, __LINE__) - 0.25f;
    target->y = target->y > 1.0f ? 1.0f : (target->y < -1.0f ? -1.0f : target->y);
    mHasRandomAim = 1;
    return true;
}
