// debughitpage.h: the pages of the programmers' menu for a hit with set values, with the pitch, the
// fielders and the wind that go with it. It stands apart from debugpages.h because some objects read
// emotionmixer.h between the two, by the order of the texts in their .rodata (0x805E2C2C in
// camera_all.o). Names are ours but for the labels (evidence.tsv).
#ifndef DEBUGHITPAGE_H
#define DEBUGHITPAGE_H

#include "common/debug/debugmenu.h"

// The pitch that is thrown instead of the one chosen, and how well pitches are thrown.
class cPitchingPage : public cMenuPages {
public:
    cPitchingPage(cMenuPages* parent);
    virtual ~cPitchingPage() {}
    virtual void Enter();
    virtual void Leave();
    virtual void HandleButton(int button);

private:
    cMenuKeyedChoice mPitchType;                 // 0x2E0
    cMenuKeyedChoice mHotColdZoneLock;           // 0x344
    cMenuYesNo mForceWildPitches;                // 0x3A8
    cMenuLabel mSeparator;                       // 0x3FC
    cMenuYesNo mSpecifyAbsoluteTargetAndSpeed;   // 0x444
    cMenuFloat mPitchSpeed;                      // 0x498
    cMenuCoord2 mPitchTarget;                    // 0x4FC
    cMenuFloat mIncrement;                       // 0x578
    cMenuAction mDumpGameLog;                    // 0x5DC
    cMenuInt mAutoDumpPitchingStats;             // 0x628
    cMenuYesNo mDisplayCPULearning;              // 0x690
    cMenuYesNo mOverridePitchEffectiveness;      // 0x6E4
    cMenuFloat mPitchEffectiveness;              // 0x738
    cMenuYesNo mOverridePitchAccuracy;           // 0x79C
    cMenuFloat mPitchAccuracy;                   // 0x7F0
    cMenuYesNo mOverridePitchAttributes;         // 0x854
    cMenuFloat mPitchAttributes;                 // 0x8A8
    cMenuYesNo mUseHittableRegionLock;           // 0x90C
    cMenuYesNo mLockHittableRegionsToStrikeZone; // 0x960
    cMenuYesNo mRegionUpperLeft;                 // 0x9B4
    cMenuYesNo mRegionCenterLeft;                // 0xA08
    cMenuYesNo mRegionLowerLeft;                 // 0xA5C
    cMenuYesNo mRegionUpperMiddle;               // 0xAB0
    cMenuYesNo mRegionCenterMiddle;              // 0xB04
    cMenuYesNo mRegionLowerMiddle;               // 0xB58
    cMenuYesNo mRegionUpperRight;                // 0xBAC
    cMenuYesNo mRegionCenterRight;               // 0xC00
    cMenuYesNo mRegionLowerRight;                // 0xC54
    cMenuYesNo* mRegions[9];                     // 0xCA8 the nine above
};

// Where the fielders stand, in place of what the fielding team chose.
class cDefensiveStrategiesPage : public cMenuPages {
public:
    cDefensiveStrategiesPage(cMenuPages* parent);
    virtual ~cDefensiveStrategiesPage() {}
    virtual void Enter();
    virtual void Leave();
    virtual void HandleButton(int button);

private:
    cMenuYesNo mDebugStrategiesActive; // 0x2E0
    cMenuInt mIFStrat;                 // 0x334
    cMenuInt mIFOverride;              // 0x39C
    cMenuInt mIFDefendBase1B;          // 0x404
    cMenuInt mIFDefendBase2B;          // 0x46C
    cMenuInt mIFDefendBase3B;          // 0x4D4
    cMenuInt mIFDefendBaseSS;          // 0x53C
    cMenuInt mOFStrat;                 // 0x5A4
    cMenuInt mOFAdjustment;            // 0x60C
};

// Sizes for hits that differ from the set one, at random or step by step.
class cDebugHitVariancePage : public cOwningMenuPages {
public:
    cDebugHitVariancePage(cMenuPages* parent) : cOwningMenuPages(parent) { AddItems(); }
    virtual ~cDebugHitVariancePage() {}
    virtual void HandleButton(int button);

    void AddItems();
};

// A hit with set values in place of the batter's, with the pitch and the wind.
class cDebugHitPage : public cOwningMenuPages {
public:
    cDebugHitPage(cMenuPages* parent) : cOwningMenuPages(parent) { AddItems(); }
    virtual ~cDebugHitPage() {}
    virtual void Enter();
    virtual void Leave();
    virtual void HandleButton(int button);

    void AddItems();
};

// Prints the settings that would play the last hit and pitch again.
void DumpCurrentValues();
// Takes such settings from the options file.
void ReadDebugSettings();

// How the hit that the batter is made to make changes from one hit to the next, and the hit itself.
extern int gDebugHitVariance;
extern const char* gDebugHitVarianceNames[3];
extern float gLeftRightAngleVariance;
extern float gUpDownAngleVariance;
extern float gVelocityMPHVariance;
extern float gVarianceIncrement;
extern int gLeftRightSweepSteps;
extern int gUpDownSweepSteps;
extern int gVelocitySweepSteps;
extern bool gDebugHitActive;
extern float gLeftRightAngleToHit;
extern float gUpDownAngleToHit;
extern float gVelocityMPHToHit;
extern float gDebugHitIncrement;
extern COORD3 gHitSpin;
extern COORD3 gDefaultHitSpin;
extern bool gUseContactPt;
extern COORD3 gContactPt;
extern bool gBatAlwaysBreaks;

// The pitch that is thrown in place of the pitcher's own, and the step of its lines.
extern float gPitchSpeed;
extern COORD2 gPitchTarget;
extern COORD2 gDefaultPitchTarget;
extern float gPitchTuningIncrement;

// The last hit of the game.
extern float gLastLeftRightAngle;
extern float gLastUpDownAngle;
extern float gLastVelocityMPH;

// The wind, and what it changes around.
extern bool gWindActive;
extern COORD2 gCurrentWind;
extern COORD2 gBaselineWind;

// The steps of the lines that set a step, and of those that are only shown. Each object that reads
// this header has its own two.
static float gIncrementStep = 0.1f;
static float gNoStep = 0.0f;

extern const int kDebugHitVariances[3];
static const COORD2 kLowestPitchTarget = {-35.0f, -35.0f};
static const COORD2 kHighestPitchTarget = {35.0f, 35.0f};
static const COORD3 kDefaultContactPoint = {12.0f, 36.0f, 12.0f};
static const COORD3 kLowestHitCoord = {-1000000.0f, -1000000.0f, -1000000.0f};
static const COORD3 kHighestHitCoord = {1000000.0f, 1000000.0f, 1000000.0f};
static const COORD2 kLowestWind = {-1000000.0f, -1000000.0f};
static const COORD2 kHighestWind = {1000000.0f, 1000000.0f};

// Lays out the page.
inline void cDebugHitVariancePage::AddItems()
{
    AddItem(new (0) cMenuKeyedChoice("DebugHitVariance", &gDebugHitVariance, gDebugHitVarianceNames,
                                     kDebugHitVariances, 3, 0));
    AddItem(new (0) cMenuFloat("LeftRightAngleVariance", &gLeftRightAngleVariance,
                               &gVarianceIncrement, 0.0f, 0.0f, 180.0f));
    AddItem(new (0) cMenuFloat("UpDownAngleVariance", &gUpDownAngleVariance, &gVarianceIncrement,
                               0.0f, 0.0f, 180.0f));
    AddItem(new (0) cMenuFloat("VelocityMPHVariance", &gVelocityMPHVariance, &gVarianceIncrement,
                               0.0f, 0.0f, 150.0f));
    AddItem(new (0) cMenuFloat("Increment", &gVarianceIncrement, &gIncrementStep, 1.0f, 0.0f,
                               10.0f));
    AddItem(new (0) cMenuInt("LeftRightSweepSteps", &gLeftRightSweepSteps, 1, 1, 1, 10));
    AddItem(new (0) cMenuInt("UpDownSweepSteps", &gUpDownSweepSteps, 1, 1, 1, 10));
    AddItem(new (0) cMenuInt("VelocitySweepSteps", &gVelocitySweepSteps, 1, 1, 1, 10));
}

// Lays out the page.
inline void cDebugHitPage::AddItems()
{
    cMenuPages* menu = this;
    menu->AddItem(new (0) cMenuAction("DumpCurrentValues", DumpCurrentValues));
    ADD_PAGE(menu, "Debug Pitch", cPitchingPage);
    menu = menu->GetParent();
    menu->AddItem(new (0) cMenuYesNo("DebugHitActive", &gDebugHitActive, false));
    menu->AddItem(new (0) cMenuFloat("LeftRightAngleToHit", &gLeftRightAngleToHit,
                                     &gDebugHitIncrement, gLeftRightAngleToHit, -180.0f, 180.0f));
    menu->AddItem(new (0) cMenuFloat("UpDownAngleToHit", &gUpDownAngleToHit, &gDebugHitIncrement,
                                     gUpDownAngleToHit, -180.0f, 180.0f));
    menu->AddItem(new (0) cMenuFloat("VelocityMPHToHit", &gVelocityMPHToHit, &gDebugHitIncrement,
                                     gVelocityMPHToHit, 0.0f, 150.0f));
    menu->AddItem(new (0) cMenuFloat("Increment", &gDebugHitIncrement, &gIncrementStep,
                                     gDebugHitIncrement, 0.0f, 10.0f));
    menu->AddItem(new (0) cMenuCoord3("HitSpin", &gHitSpin, 0, &gDebugHitIncrement, 2,
                                      gDefaultHitSpin, kLowestHitCoord, kHighestHitCoord));
    ADD_PAGE(menu, "DebugHitVariance", cDebugHitVariancePage);
    menu = menu->GetParent();
    menu->AddItem(new (0) cMenuFloat("LastLeftRightAngle", &gLastLeftRightAngle, &gNoStep,
                                     gLastLeftRightAngle, -180.0f, 180.0f));
    menu->AddItem(new (0) cMenuFloat("LastUpDownAngle", &gLastUpDownAngle, &gNoStep,
                                     gLastUpDownAngle, -180.0f, 180.0f));
    menu->AddItem(new (0) cMenuFloat("LastVelocityMPH", &gLastVelocityMPH, &gNoStep,
                                     gLastVelocityMPH, 0.0f, 150.0f));
    menu->AddItem(new (0) cMenuYesNo("UseContactPt", &gUseContactPt, false));
    menu->AddItem(new (0) cMenuCoord3("ContactPt", &gContactPt, 0, &gDebugHitIncrement, 2,
                                      kDefaultContactPoint, kLowestHitCoord, kHighestHitCoord));
    ADD_PAGE(menu, "Defensive Strategy", cDefensiveStrategiesPage);
    menu = menu->GetParent();
    menu->AddItem(new (0) cMenuYesNo("WindActive", &gWindActive, false));
    menu->AddItem(new (0) cMenuCoord2("CurrentWind", &gCurrentWind, 0, &gDebugHitIncrement,
                                      gZeroCoord2, kLowestWind, kHighestWind));
    menu->AddItem(new (0) cMenuCoord2("BaselineWind", &gBaselineWind, 0, &gDebugHitIncrement,
                                      gZeroCoord2, kLowestWind, kHighestWind));
    menu->AddItem(new (0) cMenuYesNo("BatAlwaysBreaks", &gBatAlwaysBreaks, false));
}

#endif
