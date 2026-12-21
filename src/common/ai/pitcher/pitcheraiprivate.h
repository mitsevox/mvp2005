// pitcheraiprivate.h: what pitcherai.cpp and pitcheraicpu.cpp share and no other code reads: the
// debug menu's pitch settings, the pitch tuning and the pitching mini-game's grid. This header and
// its name are ours.
#ifndef PITCHERAIPRIVATE_H
#define PITCHERAIPRIVATE_H

#include "common/ai/pitcher/pitcherai.h"
#include "common/ai/pitcher/pitcheraicpu.h"
#include "common/ai/scenes/scene.h"
#include "common/ai/scenes/scenestates.h"

// The debug menu's pitch settings, by its own labels. "Pitch Type" replaces the picked pitch
// unless it is 0.
extern int gPitchType;
// "Hot/Cold Zone Lock": the region every CPU pitch goes to, or none.
extern int gHotColdZoneLock;
// "Force Wild Pitches".
extern int gForceWildPitches;
// "Specify Absolute Target and Speed", with its "Pitch Speed" in miles per hour and "Pitch Target".
// While it is off, both show the last pitch's.
extern int gSpecifyTargetAndSpeed;
extern float gPitchSpeed;
extern COORD2 gPitchTarget;
// "UseHittable Region Lock" keeps pitches in the regions that are switched on, "Region Upper Left"
// to "Region Lower Right". "Lock Hittable Regions To Strike Zone" cuts the regions from the strike
// zone and not from what the batter can reach.
extern int gUseHittableRegionLock;
extern int gLockHittableRegionsToStrikeZone;
extern int gHittableRegions[9];

// Tuning the pitch meter registers. The curve "GoodAccuracyXlat" turns a draw into an accuracy.
extern cSpline gGoodAccuracyXlat;
// How far a pitch moves along its break and across it: "ImperfectMovPrimary" and
// "ImperfectMovSecondary" after good accuracy, "MistakeMovPrimary" and "MistakeMovSecondary"
// after poor accuracy.
extern float gImperfectMovPrimary;
extern float gImperfectMovSecondary;
extern float gMistakeMovPrimary;
extern float gMistakeMovSecondary;
// How far from perfect a pitch still counts as good.
extern "C" float fn_802F9140(cPitchMeter* meter);
// Whether the pitch was perfect.
extern "C" bool fn_802F922C(cPitchMeter* meter);
// Gets the meter ready for the next pitch.
extern "C" void fn_802F44D0(cPitchMeter* meter);

// How many pitches a side has thrown.
extern "C" int fn_80088234(cSceneUnkUnkC* log, int side);

// The pitching mini-game's target grid. In progress: only what the pitcher's AI reads.
struct cPitchingGrid {
    struct Unk4 {
        char mPad0[0x14];
        int mUnk14;             // 0x14 nonzero: the pitcher waits
    };

    char mPad0[4];
    Unk4* mUnk4;                // 0x004
    char mPad8[0xA5C];
    float mReach;               // 0xA64 from the grid's middle to its edge
};
extern "C" cUnk80619D10* fn_800AB5C8(cUnk80619D10* screens);
extern "C" cPitchingGrid* fn_800AEC78(cUnk80619D10* screens, cScene* scene);

// EA's names for the pitches by pitch code, each also the name of its cBall record.
extern const char* gPitchNames[16];

// Which way a pitch breaks, and how fast it leaves the hand with what spin.
COORD2 GetPitchBreak(cPitcherAIUnk38::PitchEntry* entry, int unit);
float GetPitchSpeedAndSpin(float effectiveness, float averageSpeed,
                           cPitcherAIUnk38::PitchEntry* entry, COORD3* spin);

// The edges of what the hittable regions divide.
inline float GetHittableMinX(cBatterAI* batter)
{
    if (gLockHittableRegionsToStrikeZone)
        return -1.0f;
    return batter->GetBatterMinX();
}

inline float GetHittableMaxX(cBatterAI* batter)
{
    if (gLockHittableRegionsToStrikeZone)
        return 1.0f;
    return batter->GetBatterMaxX();
}

inline float GetHittableMinY(cBatterAI* batter)
{
    if (gLockHittableRegionsToStrikeZone)
        return -1.0f;
    return batter->Unk801CDA6C();
}

inline float GetHittableMaxY(cBatterAI* batter)
{
    if (gLockHittableRegionsToStrikeZone)
        return 1.0f;
    return batter->Unk801CDA78();
}

inline float Sign(float value)
{
    return value < 0.0f ? -1.0f : 1.0f;
}

inline float ClampUnit(float value)
{
    return value > 1.0f ? 1.0f : value < 0.0f ? 0.0f : value;
}

#endif
