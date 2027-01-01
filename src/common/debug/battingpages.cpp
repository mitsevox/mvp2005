// battingpages.cpp: the debug menu's pages for batting, for the defense's choices and for hits and
// pitches with set values. Included by debug_all.cpp. The file name is ours.
#include "common/debug/battingpages.h"
#include "common/debug/debugpages.h"
#include "common/render/debugtext.h"

#include "common/ai/batter/batterai.h"
#include "common/ai/general/stadium.h"
#include "common/ai/pitcher/pitcheraiprivate.h"
#include "common/ai/scenes/sceneprivate.h"
#include "common/ai/team/defstrategymgr.h"
#include "common/ai/fielder/defensivealignments.h"
#include "common/database/ingamedata/pitchlog.h"
#include "common/database/zoneratings.h"
#include "common/inifile.h"
#include "gc/exception/gameglobals.h"
#include "gc/exception/maingameloop.h"

// The spin of a hit made from the hit page.
COORD3 gHitSpin = gZeroCoord3;
// The wind, and the one that the pages count its changes from.
COORD2 gCurrentWind = gZeroCoord2;
COORD2 gBaselineWind = gZeroCoord2;
// Whether the batter hits what the hit page sets, and how that changes from one hit to the next.
bool gDebugHitActive;
int gDebugHitVariance;
// How well the batter hits in each part of the zone, and where the prediction test swings.
int gBatterZoneRatings[9];
COORD2 gPredictionTestSwingTarget;

// The game's own switches and numbers that the pages change.
extern bool gAbbrvSwingCalcs;

// The furthest that the prediction test's target can be moved.
static const COORD2 kHighestTarget = {3.0f, 3.0f};
static const COORD2 kLowestTarget = {-3.0f, -3.0f};

// What the batter attributes page sets: a batter's ratings for all, and the CPU's timing and aim.
bool gOverrideBatterAttributes = false;
float gOverriddenPower = 0.0f;
float gOverriddenContact = 0.0f;
float gOverriddenBuntingAbility = 0.0f;
bool gOverrideCPUBatterTiming = false;
float gCPUTimingMin = -1.0f;
float gCPUTimingMax = 1.0f;
bool gOverrideCPUBatterLRIntent = false;
float gLRIntent = 0.0f;
bool gOverrideCPUBatterUDIntent = false;
float gUDIntent = 0.0f;

// Lays out the page.
cBatterAttributesPage::cBatterAttributesPage(cMenuPages* parent)
    : cMenuPages(parent),
      mOverrideBatterAttributes("Override Batter Attributes", false),
      mPower("Power", 0.0f, 0.01f, 0.0f, 1.0f),
      mContact("Contact", 0.0f, 0.01f, 0.0f, 1.0f),
      mBuntingAbility("Bunting Ability", 0.0f, 0.01f, 0.0f, 1.0f),
      mUpLeft("Up Left", gZoneRatingNames, 3, 0),
      mCenterLeft("Center Left", gZoneRatingNames, 3, 0),
      mLowLeft("Low Left", gZoneRatingNames, 3, 0),
      mUpMid("Up Mid", gZoneRatingNames, 3, 0),
      mCenterMid("Center Mid", gZoneRatingNames, 3, 0),
      mLowMid("Low Mid", gZoneRatingNames, 3, 0),
      mUpRight("Up Right", gZoneRatingNames, 3, 0),
      mCenterRight("Center Right", gZoneRatingNames, 3, 0),
      mLowRight("Low Right", gZoneRatingNames, 3, 0),
      mOverrideCPUBatterTiming("Override CPU Batter Timing", false),
      mCPUTimingMin("CPU Timing Min", -1.0f, 0.01f, -1.0f, 1.0f),
      mCPUTimingMax("CPU Timing Max", 1.0f, 0.01f, -1.0f, 1.0f),
      mOverrideCPUBatterLRIntent("Override CPU Batter LR Intent", false),
      mLRIntent("LR Intent", 0.0f, 0.01f, -1.0f, 1.0f),
      mOverrideCPUBatterUDIntent("Override CPU Batter UD Intent", false),
      mUDIntent("UD Intent", 0.0f, 0.01f, -1.0f, 1.0f)
{
    AddItem(&mOverrideBatterAttributes);
    AddItem(&mPower);
    AddItem(&mContact);
    AddItem(&mBuntingAbility);
    mZones[0] = &mUpLeft;
    mZones[1] = &mCenterLeft;
    mZones[2] = &mLowLeft;
    mZones[3] = &mUpMid;
    mZones[4] = &mCenterMid;
    mZones[5] = &mLowMid;
    mZones[6] = &mUpRight;
    mZones[7] = &mCenterRight;
    mZones[8] = &mLowRight;
    for (int i = 0; i < 9; i++)
        AddItem(mZones[i]);
    AddItem(&mOverrideCPUBatterTiming);
    AddItem(&mCPUTimingMin);
    AddItem(&mCPUTimingMax);
    AddItem(&mOverrideCPUBatterLRIntent);
    AddItem(&mLRIntent);
    AddItem(&mOverrideCPUBatterUDIntent);
    AddItem(&mUDIntent);
}

// Takes a button and hands the ratings on to the game. The batter's zones are set up again.
void cBatterAttributesPage::HandleButton(int button)
{
    gOverrideBatterAttributes = mOverrideBatterAttributes.GetValue();
    gOverriddenPower = mPower.GetValue();
    gOverriddenContact = mContact.GetValue();
    gOverriddenBuntingAbility = mBuntingAbility.GetValue();
    for (int i = 0; i < 9; i++)
        gBatterZoneRatings[i] = mZones[i]->GetChoice();
    cTPScene* scene = gGameLoop->GetScene(0);
    if (scene) {
        cHotColdZones* zones = &scene->mUnk700->mUnk3A4->mZones;
        if (zones)
            zones->SetUpZones(scene);
    }
    gOverrideCPUBatterTiming = mOverrideCPUBatterTiming.GetValue();
    gCPUTimingMin = mCPUTimingMin.GetValue();
    gCPUTimingMax = mCPUTimingMax.GetValue();
    gOverrideCPUBatterLRIntent = mOverrideCPUBatterLRIntent.GetValue();
    gLRIntent = mLRIntent.GetValue();
    gOverrideCPUBatterUDIntent = mOverrideCPUBatterUDIntent.GetValue();
    gUDIntent = mUDIntent.GetValue();
    cMenuPages::HandleButton(button);
}

// Shows the ratings of the batter who is up, unless the page's own are in use.
void cBatterAttributesPage::Enter()
{
    cMenuPages::Enter();
    if (!gOverrideBatterAttributes) {
        cPlayer* batter = gGameLoop->GetScene(0)->GetCurrentBatter();
        cHotColdZones* zones = &gGameLoop->GetScene(0)->mUnk700->mUnk3A4->mZones;
        if (batter) {
            mPower.SetValue(batter->mBattingRatings.GetPower(batter->mPitcherHand, batter->mScene,
                                                             batter->mInt708, 1));
            mContact.SetValue(batter->mBattingRatings.GetContact(batter->mPitcherHand,
                              batter->mScene,
                                                                 batter->mInt708, 1));
            mBuntingAbility.SetValue(batter->mBattingRatings.GetBunting(batter->mScene,
                                                                        batter->mInt708));
        }
        if (zones) {
            for (int i = 0; i < 9; i++)
                mZones[i]->Choose(zones->GetRating(i + 2));
        }
    }
}

// What the swing calcs page sets: what is shown of a swing, its class, and which test of the contact
// is run.
bool gDisplaySwingCalcs = false;
bool gDisplaySwingLines = false;
bool gDisplayCheckSwingLines = false;
bool gDisplayBatBallContactLines = false;
bool gOverrideSwingClass = false;
int gSwingClass = 0;
bool gDoBattingPredictionTest = false;
bool gSpecificBatBallContactTry = false;
int gBatBallContactTry = 0;
bool gOverrideContactQuality = false;
float gContactQuality = 0.0f;
int gBatPredictionTestNumber = 0;

// Goes to the moment of the last swing that a batting prediction test was made for.
void ShowPredictionTestTime()
{
    cTPScene* scene = gFirstGameLoop->GetScene(0);
    if (!scene->mReplay->IsActive())
        scene->mReplay->SetActive(1);
    scene->SetTime(scene->mUnk700->mUnk3A4->GetSwingReplayTime(gBatPredictionTestNumber)
                   - 1.0f / 60.0f);
    HideDebugMenu();
}

// What a swing is worked out with instead of the batter's own numbers.
bool gOverrideSwingTimingWindow = false;
float gSwingTimingWindow = 0.08f;
bool gOverrideTimingWindowSweetSpot = false;
float gTimingWindowSweetSpot = 0.2f;
bool gIgnorePowerAttribute = false;
bool gEverybodyBreakBatCheatPlayer = false;
bool gEverybodyPowerHitterCheatPlayer = false;
bool gOverrideSwingWarp = false;
float gSwingWarp = 1.0f;

// Lays out the page.
cSwingCalcsPage::cSwingCalcsPage(cMenuPages* parent)
    : cMenuPages(parent),
      mDisplaySwingCalcs("Display Swing Calcs", false),
      mOverrideSwingClass("Override Swing Class", false),
      mSwingClass("Swing Class", 0, 1, 0, 5),
      mDisplaySwingLines("Display Swing Lines", false),
      mDisplayCheckSwingLines("Display Check Swing Lines", false),
      mDisplayBatBallContactLines("Display Bat Ball Contact Lines", false),
      mSpecificBatBallContactTry("Specific Bat Ball Contact Try", false),
      mBatBallContactTry("Bat Ball Contact Try", 0, 1, 0, 2),
      mDoBattingPredictionTest("Do Batting Prediction Test", false),
      mPredictionTestSwingTarget("Prediction Test Swing Target", 0, gZeroCoord2, kLowestTarget,
                                 kHighestTarget, 0.05f),
      mBatPredictionTestNumber("Bat Prediction Test Number", 0, 1, 0, 2),
      mGoToPredictionTestTime("Go to Prediction Test Time", ShowPredictionTestTime),
      mOverrideSwingWarp("Override Swing Warp", false),
      mSwingWarp("Swing Warp", 1.0f, 0.01f, 0.0f, 3.0f),
      mOverrideContactQuality("Override Contact Quality", false),
      mContactQuality("ContactQuality", 0.0f, 0.01f, 0.0f, 1.0f),
      mOverrideSwingTimingWindow("Override Swing Timing Window", false),
      mSwingTimingWindow("Swing Timing Window", 0.0f, 0.001f, 0.0f, 1.0f),
      mOverrideTimingWindowSweetSpot("Override Timing Window SweetSpot", false),
      mTimingWindowSweetSpot("Timing Window Sweet Spot", 0.0f, 0.001f, 0.0f, 1.0f),
      mIgnorePowerAttribute("Ignore power attribute", false),
      mEverybodyBreakBatCheatPlayer("Everybody Break Bat Cheat Player", false),
      mEverybodyPowerHitterCheatPlayer("Everybody Power Hitter Cheat Player", false)
{
    AddItem(&mDisplaySwingCalcs);
    AddItem(&mOverrideSwingClass);
    AddItem(&mSwingClass);
    AddItem(&mDisplaySwingLines);
    AddItem(&mDisplayCheckSwingLines);
    AddItem(&mDisplayBatBallContactLines);
    AddItem(&mSpecificBatBallContactTry);
    AddItem(&mBatBallContactTry);
    AddItem(&mDoBattingPredictionTest);
    AddItem(&mPredictionTestSwingTarget);
    AddItem(&mBatPredictionTestNumber);
    AddItem(&mGoToPredictionTestTime);
    AddItem(&mOverrideSwingWarp);
    AddItem(&mSwingWarp);
    AddItem(&mOverrideContactQuality);
    AddItem(&mContactQuality);
    AddItem(&mOverrideSwingTimingWindow);
    AddItem(&mSwingTimingWindow);
    AddItem(&mOverrideTimingWindowSweetSpot);
    AddItem(&mTimingWindowSweetSpot);
    AddItem(&mIgnorePowerAttribute);
    AddItem(&mEverybodyBreakBatCheatPlayer);
    AddItem(&mEverybodyPowerHitterCheatPlayer);
}

// Takes a button and hands the values on to the game.
void cSwingCalcsPage::HandleButton(int button)
{
    gDisplaySwingCalcs = mDisplaySwingCalcs.GetValue();
    gOverrideSwingClass = mOverrideSwingClass.GetValue();
    gSwingClass = mSwingClass.GetValue();
    gDisplaySwingLines = mDisplaySwingLines.GetValue();
    gDisplayCheckSwingLines = mDisplayCheckSwingLines.GetValue();
    gDisplayBatBallContactLines = mDisplayBatBallContactLines.GetValue();
    gSpecificBatBallContactTry = mSpecificBatBallContactTry.GetValue();
    gBatBallContactTry = mBatBallContactTry.GetValue();
    gDoBattingPredictionTest = mDoBattingPredictionTest.GetValue();
    gPredictionTestSwingTarget.x = mPredictionTestSwingTarget.GetValue().x;
    gPredictionTestSwingTarget.y = mPredictionTestSwingTarget.GetValue().y;
    gBatPredictionTestNumber = mBatPredictionTestNumber.GetValue();
    gOverrideContactQuality = mOverrideContactQuality.GetValue();
    gContactQuality = mContactQuality.GetValue();
    gOverrideSwingTimingWindow = mOverrideSwingTimingWindow.GetValue();
    gSwingTimingWindow = mSwingTimingWindow.GetValue();
    gOverrideTimingWindowSweetSpot = mOverrideTimingWindowSweetSpot.GetValue();
    gTimingWindowSweetSpot = mTimingWindowSweetSpot.GetValue();
    gIgnorePowerAttribute = mIgnorePowerAttribute.GetValue();
    gEverybodyBreakBatCheatPlayer = mEverybodyBreakBatCheatPlayer.GetValue();
    gEverybodyPowerHitterCheatPlayer = mEverybodyPowerHitterCheatPlayer.GetValue();
    gOverrideSwingWarp = mOverrideSwingWarp.GetValue();
    gSwingWarp = mSwingWarp.GetValue();
    cMenuPages::HandleButton(button);
}

// Shows what is displayed, the forced swing class, the target of the test swing and the timing
// window with its sweet spot. The other lines keep what they had.
void cSwingCalcsPage::Enter()
{
    cMenuPages::Enter();
    mDisplaySwingCalcs.SetValue(gDisplaySwingCalcs);
    mOverrideSwingClass.SetValue(gOverrideSwingClass);
    mSwingClass.SetValue(gSwingClass);
    mDisplaySwingLines.SetValue(gDisplaySwingLines);
    mDisplayCheckSwingLines.SetValue(gDisplayCheckSwingLines);
    mDisplayBatBallContactLines.SetValue(gDisplayBatBallContactLines);
    COORD2 target;
    target.x = gPredictionTestSwingTarget.x;
    target.y = gPredictionTestSwingTarget.y;
    mPredictionTestSwingTarget.SetValue(target);
    mOverrideSwingTimingWindow.SetValue(gOverrideSwingTimingWindow);
    mSwingTimingWindow.SetValue(gSwingTimingWindow);
    mOverrideTimingWindowSweetSpot.SetValue(gOverrideTimingWindowSweetSpot);
    mTimingWindowSweetSpot.SetValue(gTimingWindowSweetSpot);
}

// Goes to the frame before the bat last met the ball.
void ReplayBatBallContact()
{
    cTPScene* scene = gFirstGameLoop->GetScene(0);
    if (!scene->mReplay->IsActive())
        scene->mReplay->SetActive(1);
    scene->SetTime(scene->mUnk700->mUnk3A4->GetStoredSwingTime() - 1.0f / 60.0f);
    HideDebugMenu();
}

// Moves the replay back by a frame.
void ReplaySubtractOneTick()
{
    cTPScene* scene = gFirstGameLoop->GetScene(0);
    scene->SetTime(scene->GetTime() - 1.0f / 60.0f);
    HideDebugMenu();
}

// Moves the replay on by a frame.
void ReplayAddOneTick()
{
    cTPScene* scene = gFirstGameLoop->GetScene(0);
    scene->SetTime(scene->GetTime() + 1.0f / 60.0f);
    HideDebugMenu();
}

// Lays out the page.
cBattingPage::cBattingPage(cMenuPages* parent)
    : cMenuPages(parent),
      mSwingCalcs("Swing_Calcs", &mSwingCalcsPage),
      mBatterAttribs("Batter_Attribs", &mBatterAttributesPage),
      mSwingCalcsPage(this),
      mBatterAttributesPage(this),
      mBatBallContactReplay("Bat Ball Contact Replay", ReplayBatBallContact),
      mReplaySubtractOneTick("Replay Subtract one tick ", ReplaySubtractOneTick),
      mReplayAddOneTick("Replay Add one tick ", ReplayAddOneTick),
      mAbbrvSwingCalcs("Abbrv Swing Calcs", &gAbbrvSwingCalcs, gAbbrvSwingCalcs)
{
    AddItem(&mSwingCalcs);
    AddItem(&mBatterAttribs);
    AddItem(&mBatBallContactReplay);
    AddItem(&mReplaySubtractOneTick);
    AddItem(&mReplayAddOneTick);
    AddItem(&mAbbrvSwingCalcs);
}

// The lines work on the game themselves.
void cBattingPage::HandleButton(int button)
{
    cMenuPages::HandleButton(button);
}

// Goes back to the first line.
void cBattingPage::Enter()
{
    cMenuPages::Enter();
}

// Where the defense stands while the page has it.
bool gForceDefensiveStrategy = false;
unsigned int gForcedInfieldAlignment = kInfieldAutomatic;
unsigned int gForcedInfieldOverride = kOverrideAutomatic;
unsigned int gForcedInfieldJobs[4] = {kDutyNone, kDutyNone, kDutyNone, kDutyNone};
unsigned int gForcedOutfieldAlignment = kOutfieldAutomatic;
unsigned int gForcedOutfieldDepth = kDepthAutomatic;

// Lays out the page.
cDefensiveStrategiesPage::cDefensiveStrategiesPage(cMenuPages* parent)
    : cMenuPages(parent),
      mDebugStrategiesActive("Debug Strategies Active", false),
      mIFStrat("IF Strat", 1, 1, 1, 16),
      mIFOverride("IF Override", 1, 1, 1, 5),
      mIFDefendBase1B("IF DefendBase 1B", 1, 1, 1, 3),
      mIFDefendBase2B("IF DefendBase 2B", 1, 1, 1, 2),
      mIFDefendBase3B("IF DefendBase 3B", 1, 1, 1, 2),
      mIFDefendBaseSS("IF DefendBase SS", 1, 1, 1, 2),
      mOFStrat("OF Strat", 1, 1, 1, 13),
      mOFAdjustment("OF Adjustment", 1, 1, 1, 4)
{
    AddItem(&mDebugStrategiesActive);
    AddItem(&mIFStrat);
    AddItem(&mIFOverride);
    AddItem(&mIFDefendBase1B);
    AddItem(&mIFDefendBase2B);
    AddItem(&mIFDefendBase3B);
    AddItem(&mIFDefendBaseSS);
    AddItem(&mOFStrat);
    AddItem(&mOFAdjustment);
    mCurrent = 0;
}

// Takes a button. A change to any of the choices puts them into effect.
void cDefensiveStrategiesPage::HandleButton(int button)
{
    if (gForcedInfieldAlignment != mIFStrat.GetValue()
        || gForcedInfieldOverride != mIFOverride.GetValue()
        || gForcedInfieldJobs[0] != mIFDefendBase1B.GetValue()
        || gForcedInfieldJobs[1] != mIFDefendBase2B.GetValue()
        || gForcedInfieldJobs[2] != mIFDefendBase3B.GetValue()
        || gForcedInfieldJobs[3] != mIFDefendBaseSS.GetValue()
        || gForcedOutfieldAlignment != mOFStrat.GetValue()
        || gForcedOutfieldDepth != mOFAdjustment.GetValue())
        mDebugStrategiesActive.SetValue(true);
    gForceDefensiveStrategy = mDebugStrategiesActive.GetValue();
    gForcedInfieldAlignment = mIFStrat.GetValue();
    gForcedInfieldOverride = mIFOverride.GetValue();
    gForcedInfieldJobs[0] = mIFDefendBase1B.GetValue();
    gForcedInfieldJobs[1] = mIFDefendBase2B.GetValue();
    gForcedInfieldJobs[2] = mIFDefendBase3B.GetValue();
    gForcedInfieldJobs[3] = mIFDefendBaseSS.GetValue();
    gForcedOutfieldAlignment = mOFStrat.GetValue();
    gForcedOutfieldDepth = mOFAdjustment.GetValue();
    cMenuPages::HandleButton(button);
}

// Opens the page with the game's values.
void cDefensiveStrategiesPage::Enter()
{
    mDebugStrategiesActive.SetValue(gForceDefensiveStrategy);
    mIFStrat.SetValue(gForcedInfieldAlignment);
    mIFOverride.SetValue(gForcedInfieldOverride);
    mIFDefendBase1B.SetValue(gForcedInfieldJobs[0]);
    mIFDefendBase2B.SetValue(gForcedInfieldJobs[1]);
    mIFDefendBase3B.SetValue(gForcedInfieldJobs[2]);
    mIFDefendBaseSS.SetValue(gForcedInfieldJobs[3]);
    mOFStrat.SetValue(gForcedOutfieldAlignment);
    mOFAdjustment.SetValue(gForcedOutfieldDepth);
    cMenuPages::Enter();
}

// Nothing has to be done when the page is left.
void cDefensiveStrategiesPage::Leave()
{
}

// The last hit of the game: its angles in degrees and its speed in miles an hour.
float gLastLeftRightAngle = 65.0f;
float gLastUpDownAngle = 0.0f;
float gLastVelocityMPH = 70.0f;
// The hit that the batter is made to make, and the step of the page's lines.
float gDebugHitIncrement = 5.0f;
float gLeftRightAngleToHit = 65.0f;
float gUpDownAngleToHit = 0.0f;
float gVelocityMPHToHit = 70.0f;
bool gUseContactPt = false;
COORD3 gContactPt = {0.0f, 36.0f, 0.0f};

// Whether the wind of the page blows.
bool gWindActive = false;
// How the hit changes from one to the next: how far, and in how many steps.
float gLeftRightAngleVariance = 10.0f;
float gUpDownAngleVariance = 0.0f;
float gVelocityMPHVariance = 0.0f;
float gVarianceIncrement = 1.0f;
float gUnusedVarianceNumber = 0.1f;
int gLeftRightSweepSteps = 1;
int gUpDownSweepSteps = 1;
int gVelocitySweepSteps = 1;
// The step that a sweep has reached.
int gSweepStep = 0;
// How the hit changes.
const int kDebugHitVariances[3] = {0, 1, 2};
const char* gDebugHitVarianceNames[3] = {"none", "random", "sweep"};
// Whether each hit breaks the bat.
bool gBatAlwaysBreaks = false;

// Writes down everything that a hit and a pitch depend on, as settings for the file that starts a
// debug game.
void WriteDebugSettings(char* text)
{
    char awayPitcherName[32];
    char homePitcherName[32];
    char batterName[32];
    char firstRunnerName[128];
    char secondRunnerName[128];
    char thirdRunnerName[128];

    cTPScene* scene = gFirstGameLoop->GetScene(0);
    if (!scene)
        return;
    cBackend* backend = scene->mBackend;
    if (!backend)
        return;
    cGameSettings* settings = backend->mSettings;
    if (!settings)
        return;

    cPlayer** players = scene->mPlayers;
    cPlayer* batter = players[kSlotBatter];
    cPlayer* first = players[kSlotRunnerFirst];
    cPlayer* second = players[kSlotRunnerSecond];
    cPlayer* third = players[kSlotRunnerThird];
    int homeEnergy = 100;
    int awayEnergy = 100;
    cPlayer* homePitcher = scene->GetLineupPlayer(TEAM_HOME, POSITION_PITCHER);
    cPlayer* awayPitcher = scene->GetLineupPlayer(TEAM_AWAY, POSITION_PITCHER);
    int homePitcherID = 0;
    int awayPitcherID = 0;
    int batterID = 0;
    int secondRunnerID = 0;
    int firstRunnerID = 0;
    int thirdRunnerID = 0;
    if (homePitcher) {
        homePitcherID = homePitcher->mInt704;
        homeEnergy = (int)(homePitcher->GetEffectiveStamina() * 100.0f);
        homePitcher->CopyRosterName(1, homePitcherName);
    }
    if (awayPitcher) {
        awayPitcherID = awayPitcher->mInt704;
        awayEnergy = (int)(awayPitcher->GetEffectiveStamina() * 100.0f);
        awayPitcher->CopyRosterName(1, awayPitcherName);
    }
    if (batter) {
        batterID = batter->mInt704;
        batter->CopyRosterName(1, batterName);
    }
    if (first) {
        char* name = firstRunnerName;
        sprintf(name, " - ");
        name += strlen(name);
        first->CopyRosterName(1, name);
        firstRunnerID = first->mInt704;
    } else {
        firstRunnerName[0] = '\0';
        firstRunnerID = 0;
    }
    if (second) {
        char* name = secondRunnerName;
        sprintf(name, " - ");
        name += strlen(name);
        second->CopyRosterName(1, name);
        secondRunnerID = second->mInt704;
    } else {
        secondRunnerName[0] = '\0';
        secondRunnerID = 0;
    }
    if (third) {
        char* name = thirdRunnerName;
        sprintf(name, " - ");
        name += strlen(name);
        third->CopyRosterName(1, name);
        thirdRunnerID = third->mInt704;
    } else {
        thirdRunnerName[0] = '\0';
        thirdRunnerID = 0;
    }

    float windSpeed = 0.0f;
    float windDirection = 0.0f;
    float baseWindSpeed = 0.0f;
    float baseWindDirection = 0.0f;
    cStadium* stadium = scene->mStadium;
    if (stadium) {
        stadium->GetWind(windSpeed, windDirection);
        stadium->GetBaseWind(baseWindSpeed, baseWindDirection);
    }

    int pitch = scene->mUnk700->mPitcherAI->GetPitch();
    if (pitch < 1 || pitch > 15) {
        pitch = 15;
        int pitches = scene->mBackend->mConditions->mPitchLog->GetCount();
    }

    cDefStrategyMgr* defense = scene->mUnk700->mDefStrategy;
    cInGameTeam* home = backend->mGame.mState->GetTeam(TEAM_HOME);
    cInGameTeam* away = backend->mGame.mState->GetTeam(TEAM_AWAY);
    char line[1024] = "";
    line[sizeof(line) - 1] = 1;
    char name[32];
    char team[8] = "";
    team[sizeof(team) - 1] = 1;

    sprintf(line, "\n");
    strcat(text, line);
    sprintf(line, "; ;;;;;;;;;;;;;;;;;;;; BEGIN HIT/PITCH DUMP ;;;;;;;;;;;;;;;;;;;;\n");
    strcat(text, line);
    sprintf(line, "; copy and paste this data into the INI file to reproduce the last hit/pitch\n");
    strcat(text, line);
    sprintf(line, "\n");
    strcat(text, line);
    sprintf(line, "; Debug Game\n");
    strcat(text, line);
    sprintf(line, "force_set_stadium = 1\n");
    strcat(text, line);
    sprintf(line, "set_stadium = %d\n", backend->mConditions->mStadium);
    strcat(text, line);
    home->mTeamInfo.ReadText(0, 0, team);
    sprintf(line, "home_team = %s\n", team);
    strcat(text, line);
    away->mTeamInfo.ReadText(0, 0, team);
    sprintf(line, "away_team = %s\n", team);
    strcat(text, line);
    sprintf(line, "use_controller_settings = 1\n");
    strcat(text, line);
    sprintf(line, "home_controller = %d\n", settings->GetController(TEAM_HOME) == -1 ? 0 : 1);
    strcat(text, line);
    sprintf(line, "away_controller = %d\n", settings->GetController(TEAM_AWAY) == -1 ? 0 : 1);
    strcat(text, line);
    sprintf(line, "; fielding_mode = %d\n", settings->mMode);
    strcat(text, line);
    sprintf(line, "home_skill_level = %d\n", settings->GetDifficulty(TEAM_HOME) + 1);
    strcat(text, line);
    sprintf(line, "away_skill_level = %d\n", settings->GetDifficulty(TEAM_AWAY) + 1);
    strcat(text, line);
    sprintf(line, "set_random_seed = %d - 0x%x\n", gRandomSeed, gRandomSeed);
    strcat(text, line);
    sprintf(line, "\n");
    strcat(text, line);
    sprintf(line, "; Debug Hit\n");
    strcat(text, line);
    sprintf(line, "set_debug_hit = 1\n");
    strcat(text, line);
    sprintf(line, "debug_hit_yaw = %f\n", gLastLeftRightAngle);
    strcat(text, line);
    sprintf(line, "debug_hit_pitch = %f\n", gLastUpDownAngle);
    strcat(text, line);
    sprintf(line, "debug_hit_velocity = %f\n", gLastVelocityMPH);
    strcat(text, line);
    sprintf(line, "debug_hit_increment = %f\n", gDebugHitIncrement);
    strcat(text, line);
    sprintf(line, "debug_hit_usecontactpoint = 1\n");
    strcat(text, line);
    sprintf(line, "debug_hit_contactpoint_x = %f\n", gContactPt.x);
    strcat(text, line);
    sprintf(line, "debug_hit_contactpoint_y = %f\n", gContactPt.y);
    strcat(text, line);
    sprintf(line, "debug_hit_contactpoint_z = %f\n", gContactPt.z);
    strcat(text, line);
    sprintf(line, "debug_hit_spin_x = %f\n", gHitSpin.x);
    strcat(text, line);
    sprintf(line, "debug_hit_spin_y = %f\n", gHitSpin.y);
    strcat(text, line);
    sprintf(line, "debug_hit_spin_z = %f\n", gHitSpin.z);
    strcat(text, line);
    sprintf(line, "\n");
    strcat(text, line);
    sprintf(line, "; Debug Wind\n");
    strcat(text, line);
    sprintf(line, "set_debug_wind = 1\n");
    strcat(text, line);
    sprintf(line, "debug_wind_curspeed = %f\n", windSpeed);
    strcat(text, line);
    sprintf(line, "debug_wind_curdir = %f\n", windDirection);
    strcat(text, line);
    sprintf(line, "debug_wind_basespeed = %f\n", baseWindSpeed);
    strcat(text, line);
    sprintf(line, "debug_wind_basedir = %f\n", baseWindDirection);
    strcat(text, line);
    sprintf(line, "\n");
    strcat(text, line);
    sprintf(line, "; Debug Pitch\n");
    strcat(text, line);
    sprintf(line, "set_debug_pitch = 1\n");
    strcat(text, line);
    sprintf(line, "debug_pitch_type = %d\n", pitch);
    strcat(text, line);
    sprintf(line, "debug_pitch_speed = %f\n", gPitchSpeed);
    strcat(text, line);
    sprintf(line, "debug_pitch_target_x = %f\n", gPitchTarget.x);
    strcat(text, line);
    sprintf(line, "debug_pitch_target_y = %f\n", gPitchTarget.y);
    strcat(text, line);
    sprintf(line, "debug_pitch_increment = %f\n", gPitchTuningIncrement);
    strcat(text, line);
    sprintf(line, "\n");
    strcat(text, line);
    sprintf(line, "; Debug Scenario\n");
    strcat(text, line);
    sprintf(line, "set_debug_scenario = 1\n");
    strcat(text, line);
    sprintf(line, "debug_pitcher_home = %d - %s\n", homePitcherID, homePitcherName);
    strcat(text, line);
    sprintf(line, "debug_pitcher_energy_home = %d\n", homeEnergy);
    strcat(text, line);
    if (home) {
        // All but the one who is pitching now.
        int count = home->GetPitcherUsedCount();
        --count;
        sprintf(line, "debug_pitcher_historic_home_num = %d\n", count);
        strcat(text, line);
        for (int i = 0; i < count; i++) {
            int playerID = home->mPitchersUsed[(unsigned char)i].mPlayerID;
            scene->GetPlayerByID(TEAM_HOME, playerID)->CopyRosterName(1, name);
            sprintf(line, "debug_pitcher_home_%d = %d - %s\n", i, playerID, name);
            strcat(text, line);
        }
    }
    sprintf(line, "debug_pitcher_away = %d - %s\n", awayPitcherID, awayPitcherName);
    strcat(text, line);
    sprintf(line, "debug_pitcher_energy_away = %d\n", awayEnergy);
    strcat(text, line);
    if (away) {
        // All but the one who is pitching now.
        int count = away->GetPitcherUsedCount();
        --count;
        sprintf(line, "debug_pitcher_historic_away_num = %d\n", count);
        strcat(text, line);
        for (int i = 0; i < count; i++) {
            int playerID = away->mPitchersUsed[(unsigned char)i].mPlayerID;
            scene->GetPlayerByID(TEAM_AWAY, playerID)->CopyRosterName(1, name);
            sprintf(line, "debug_pitcher_away_%d = %d - %s\n", i, playerID, name);
            strcat(text, line);
        }
    }
    sprintf(line, "debug_batter = %d - %s\n", batterID, batterName);
    strcat(text, line);
    sprintf(line, "debug_runner_on_first = %d%s\n", firstRunnerID, firstRunnerName);
    strcat(text, line);
    sprintf(line, "debug_runner_on_second = %d%s\n", secondRunnerID, secondRunnerName);
    strcat(text, line);
    sprintf(line, "debug_runner_on_third = %d%s\n", thirdRunnerID, thirdRunnerName);
    strcat(text, line);
    sprintf(line, "debug_home_score = %d\n", backend->mGame.mState->GetTeam(TEAM_HOME)->GetRuns());
    strcat(text, line);
    sprintf(line, "debug_away_score = %d\n", backend->mGame.mState->GetTeam(TEAM_AWAY)->GetRuns());
    strcat(text, line);
    sprintf(line, "debug_inning = %d\n", backend->mGame.mState->GetInning());
    strcat(text, line);
    sprintf(line, "debug_half_inning = %d\n", backend->mGame.mState->mState.GetFieldingSide());
    strcat(text, line);
    sprintf(line, "debug_outs = %d\n", backend->mGame.mState->GetOuts());
    strcat(text, line);
    sprintf(line, "debug_balls = %d\n", backend->mGame.mState->GetBalls());
    strcat(text, line);
    sprintf(line, "debug_strikes = %d\n", backend->mGame.mState->GetStrikes());
    strcat(text, line);
    sprintf(line, "\n");
    strcat(text, line);
    sprintf(line, "; Debug Defensive Strategies\n");
    strcat(text, line);
    sprintf(line, "set_debug_defstrat        = 01\n");
    strcat(text, line);
    sprintf(line, "defstrat_if_strat         = %02d ;(%s)\n",
            defense->GetInfieldAlignment(),
            GetInfieldAlignmentName(defense->GetInfieldAlignment()));
    strcat(text, line);
    sprintf(line, "defstrat_if_override      = %02d ;(%s)\n",
            defense->GetInfieldOverride(),
            GetInfieldOverrideName(defense->GetInfieldOverride()));
    strcat(text, line);
    sprintf(line, "defstrat_if_defendbase_1b = %02d ;(%s)\n",
            defense->GetFielderJob(POSITION_FIRST_BASE),
            GetInfieldJobName(defense->GetFielderJob(POSITION_FIRST_BASE)));
    strcat(text, line);
    sprintf(line, "defstrat_if_defendbase_2b = %02d ;(%s)\n",
            defense->GetFielderJob(POSITION_SECOND_BASE),
            GetInfieldJobName(defense->GetFielderJob(POSITION_SECOND_BASE)));
    strcat(text, line);
    sprintf(line, "defstrat_if_defendbase_3b = %02d ;(%s)\n",
            defense->GetFielderJob(POSITION_THIRD_BASE),
            GetInfieldJobName(defense->GetFielderJob(POSITION_THIRD_BASE)));
    strcat(text, line);
    sprintf(line, "defstrat_if_defendbase_ss = %02d ;(%s)\n",
            defense->GetFielderJob(POSITION_SHORTSTOP),
            GetInfieldJobName(defense->GetFielderJob(POSITION_SHORTSTOP)));
    strcat(text, line);
    sprintf(line, "defstrat_of_strat         = %02d ;(%s)\n",
            defense->GetOutfieldAlignment(),
            GetOutfieldAlignmentName(defense->GetOutfieldAlignment()));
    strcat(text, line);
    sprintf(line, "defstrat_of_adjustment    = %02d ;(%s)\n",
            defense->GetOutfieldDepth(),
            GetOutfieldDepthName(defense->GetOutfieldDepth()));
    strcat(text, line);
    sprintf(line, "\n");
    strcat(text, line);
    sprintf(line, "; ;;;;;;;;;;;;;;;;;;;;; END HIT/PITCH DUMP ;;;;;;;;;;;;;;;;;;;;;\n");
    strcat(text, line);
    sprintf(line, "\n");
    strcat(text, line);
}

// Prints the settings that would play the last hit and pitch again, in pieces that are short enough
// for the debugger's output.
void DumpCurrentValues()
{
    char text[10240] = "";
    char piece[513] = "";
    WriteDebugSettings(text);
    int length = strlen(text);
    for (int start = 0; start < length;) {
        int count = strlen(text + start);
        if (count > 512)
            count = 512;
        strncpy(piece, text + start, count);
        start += count;
        piece[count] = '\0';
        ReportDebugMessage(piece);
    }
}

// Takes a hit, the wind, the random numbers and a pitch from the options file, where the text of
// WriteDebugSettings can be put to play the last hit and pitch again. Called once a game has made its
// scenes and the menu. The shipping game finds no option, so nothing is ever taken.
void ReadDebugSettings()
{
    if (gIniFile->GetInt("set_debug_hit", 0)) {
        gDebugHitActive = true;
        gLeftRightAngleToHit = gIniFile->GetFloat("debug_hit_yaw", 0.0f);
        gUpDownAngleToHit = gIniFile->GetFloat("debug_hit_pitch", 0.0f);
        gVelocityMPHToHit = gIniFile->GetFloat("debug_hit_velocity", 0.0f);
        gDebugHitIncrement = gIniFile->GetFloat("debug_hit_increment", 0.0f);
        gContactPt = MakeCoords(gIniFile->GetFloat("debug_hit_contactpoint_x", 0.0f),
                                gIniFile->GetFloat("debug_hit_contactpoint_y", 0.0f),
                                gIniFile->GetFloat("debug_hit_contactpoint_z", 0.0f));
        gHitSpin = MakeCoords(gIniFile->GetFloat("debug_hit_spin_x", 0.0f),
                              gIniFile->GetFloat("debug_hit_spin_y", 0.0f),
                              gIniFile->GetFloat("debug_hit_spin_z", 0.0f));
    }
    if (gIniFile->GetInt("set_debug_wind", 0)) {
        gWindActive = true;
        cStadium* stadium = gFirstGameLoop->GetScene(0)->mStadium;
        stadium->SetWind(gIniFile->GetFloat("debug_wind_curspeed", 0.0f),
                         gIniFile->GetFloat("debug_wind_curdir", 0.0f),
                         gIniFile->GetFloat("debug_wind_basespeed", 0.0f),
                         gIniFile->GetFloat("debug_wind_basedir", 0.0f));
    }
    int seed = gIniFile->GetInt("set_random_seed", 0);
    if (seed)
        gRandomSeed = seed;
    if (gIniFile->GetInt("set_debug_pitch", 0)) {
        gSpecifyTargetAndSpeed = true;
        gPitchType = gIniFile->GetInt("debug_pitch_type", 0);
        gPitchSpeed = gIniFile->GetFloat("debug_pitch_speed", 0.0f);
        gPitchTarget = MakeCoords(gIniFile->GetFloat("debug_pitch_target_x", 0.0f),
                                  gIniFile->GetFloat("debug_pitch_target_y", 0.0f));
        gPitchTuningIncrement = gIniFile->GetFloat("debug_pitch_increment", 0.0f);
    }
}

// Starts the sweep again when one of its sizes has changed.
void cDebugHitVariancePage::HandleButton(int button)
{
    int leftRightSteps = gLeftRightSweepSteps;
    int upDownSteps = gUpDownSweepSteps;
    int velocitySteps = gVelocitySweepSteps;
    cMenuPages::HandleButton(button);
    if (leftRightSteps != gLeftRightSweepSteps || upDownSteps != gUpDownSweepSteps
        || velocitySteps != gVelocitySweepSteps)
        gSweepStep = 0;
}

// Turns the set hit or the set wind on when one of its numbers has changed: the hit's are the lines
// 3 to 5. The wind of the moment is compared twice, so a change of the baseline wind alone does not
// turn the wind on.
void cDebugHitPage::HandleButton(int button)
{
    cMenuFloat* leftRight = (cMenuFloat*)mItems[3];
    cMenuFloat* upDown = (cMenuFloat*)mItems[4];
    cMenuFloat* velocity = (cMenuFloat*)mItems[5];
    COORD3 before = MakeCoords(leftRight->GetValue(), upDown->GetValue(), velocity->GetValue());
    cMenuPages::HandleButton(button);
    COORD3 after = MakeCoords(leftRight->GetValue(), upDown->GetValue(), velocity->GetValue());
    if (Abs(Length(before) - Length(after)) > 0.001f)
        gDebugHitActive = true;

    cTPScene* scene = gFirstGameLoop->GetScene(0);
    COORD2 stadiumWind;
    COORD2 wind;
    COORD2 menuWind;
    COORD2 stadiumBaseWind;
    COORD2 menuBaseWind;
    scene->mStadium->GetWind(stadiumWind.x, stadiumWind.y);
    wind = gCurrentWind;
    menuWind.x = wind.x;
    menuWind.y = wind.y;
    scene->mStadium->GetWind(stadiumBaseWind.x, stadiumBaseWind.y);
    wind = gCurrentWind;
    menuBaseWind.x = wind.x;
    menuBaseWind.y = wind.y;
    if (Length(Subtract(stadiumWind, menuWind)) > 0.01f
        || Length(Subtract(stadiumBaseWind, menuBaseWind)) > 0.01f)
        gWindActive = true;
}

// Shows the wind of the ballpark.
void cDebugHitPage::Enter()
{
    cTPScene* scene = gFirstGameLoop->GetScene(0);
    COORD2 wind;
    scene->mStadium->GetWind(wind.x, wind.y);
    gCurrentWind = wind;
    scene->mStadium->GetBaseWind(wind.x, wind.y);
    gBaselineWind = wind;
    cMenuPages::Enter();
}

// Gives the ballpark the wind of the page.
void cDebugHitPage::Leave()
{
    cTPScene* scene = gFirstGameLoop->GetScene(0);
    COORD2 wind;
    COORD2 baseWind;
    wind = gCurrentWind;
    baseWind = gBaselineWind;
    scene->mStadium->SetWind(wind.x, wind.y, baseWind.x, baseWind.y);
}
