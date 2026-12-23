// debugpages.h: the pages of the programmers' menu. A page shows switches and numbers of the game:
// it reads them when it is opened and hands them back when a line changes or the page is left.
// Names are ours but for the labels (evidence.tsv).
#ifndef DEBUGPAGES_H
#define DEBUGPAGES_H

#include "common/ai/player/player.h"
#include "common/ai/scenes/scene.h"
#include "common/database/gametuning.h"
#include "common/frontend/feingame.h"
#include "common/script/scriptpresentation.h"
#include "gc/exception/gameloop.h"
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

// The score, the count and the runners. Leaving the page sets the game to them.
class cScenarioPage : public cMenuPages {
public:
    cScenarioPage(cMenuPages* parent);
    // Clears the bases, the count and the score of a game that starts with this page's situation.
    void ResetSituation();
    virtual void Enter();
    virtual void Leave();
    virtual void HandleButton(int button);

private:
    cMenuAction mDumpPlayerIDs;                      // 0x2E0
    cMenuLabel mStatus;                              // 0x32C whether the page can change the game
    cMenuYesNo mReloadCurrentPlayOnRestart;          // 0x374
    cMenuYesNo mDifferentRandomWhenReloadingCurrent; // 0x3C8
    cMenuPlayer mFirstBaseRunner;                    // 0x41C
    cMenuPlayer mSecondBaseRunner;                   // 0x4A8
    cMenuPlayer mThirdBaseRunner;                    // 0x534
    cMenuPlayer mCurrentBatter;                      // 0x5C0
    cMenuPlayer* mPlayers[4];                        // 0x64C the batter and the three runners
    cMenuTeam mTeamList;                             // 0x65C
    cMenuInt mHomeScore;                             // 0x8C0
    cMenuInt mAwayScore;                             // 0x928
    cMenuInt mInning;                                // 0x990
    cMenuCoord3 mOutsBallsStrikes;                   // 0x9F8
    cMenuKeyedChoice mCPUOffensiveStrategy;          // 0xA8C
    cMenuAction mFastForwardCPUVsCPU;                // 0xAF0
    cMenuInt mFastForwardInning;                     // 0xB3C
    cMenuInt mFastForwardMaxInning;                  // 0xBA4
    cMenuKeyedChoice mFastForwardGranularity;        // 0xC0C
    cMenuAction mExitFastForwardMode;                // 0xC70
};

// What a team that the computer plays does.
class cCPUDecisionsPage : public cMenuPages {
public:
    cCPUDecisionsPage(cMenuPages* parent);
    virtual ~cCPUDecisionsPage() {}
    virtual void Enter();
    virtual void Leave();
    virtual void HandleButton(int button) { cMenuPages::HandleButton(button); }

private:
    cMenuYesNo mAlwaysPickoff; // 0x2E0
};

// How catches turn out.
class cCatchPerformancePage : public cMenuPages {
public:
    cCatchPerformancePage(cMenuPages* parent);
    virtual ~cCatchPerformancePage() {}
    virtual void Enter();
    virtual void Leave();
    virtual void HandleButton(int button) { cMenuPages::HandleButton(button); }

private:
    cMenuYesNo mMissNextBall;           // 0x2E0
    cMenuYesNo mAlwaysMissBall;         // 0x334
    cMenuYesNo mAlwaysMissHitBall;      // 0x388
    cMenuYesNo mTipNextBall;            // 0x3DC
    cMenuYesNo mAlwaysTipBall;          // 0x430
    cMenuYesNo mAlwaysTipHitBall;       // 0x484
    cMenuYesNo mBobbleHitBallActive;    // 0x4D8
    cMenuYesNo mDropHitBallActive;      // 0x52C
    cMenuYesNo mEverybodyCanAlwaysDive; // 0x580
};

// Fielding: the mode, the throwing errors, and the pages that belong to it.
class cFieldingPage : public cMenuPages {
public:
    cFieldingPage(cMenuPages* parent);
    virtual ~cFieldingPage() {}
    virtual void Enter();
    virtual void Leave();
    virtual void HandleButton(int button);

private:
    cMenuPageItem mForceCatchPerformance;              // 0x2E0
    cCatchPerformancePage mCatchPerformancePage;       // 0x32C
    cMenuYesNo mDisableEndPlayTimer;                   // 0x900
    cMenuKeyedChoice mFieldingMode;                    // 0x954
    cMenuYesNo mForceThrowErrorSeverity;               // 0x9B8
    cMenuKeyedChoice mThrowErrorSeverity;              // 0xA0C
    cMenuYesNo mForceThrowErrorBias;                   // 0xA70
    cMenuKeyedChoice mThrowErrorBias;                  // 0xAC4
    cMenuPageItem mCPUDecisions;                       // 0xB28
    cCPUDecisionsPage mCPUDecisionsPage;               // 0xB74
    cMenuPageItem mDefensiveStrategies;                // 0xEA8
    cDefensiveStrategiesPage mDefensiveStrategiesPage; // 0xEF4
    cMenuYesNo mShowCatchStats;                        // 0x1568
    cMenuAction mDumpCatchStats;                       // 0x15BC
    cMenuAction mResetCatchStats;                      // 0x1608
};

// The line for the number of a player's head. The step for a big change is half the highest number
// at first, and is halved each time.
class cMenuHeadNumber : public cMenuInt {
public:
    cMenuHeadNumber(const char* label, int* target, int value, int step, int lowest, int highest)
        : cMenuInt(label, target, value, step, lowest, highest), mBigStep(mHighest / 2)
    {
    }
    virtual ~cMenuHeadNumber() {}

    virtual int HandleButton(int button);

private:
    int mBigStep; // 0x68
};

// How the players are drawn: heads, uniforms, poses and detail.
class cPlayerRenderPage : public cMenuPages {
public:
    cPlayerRenderPage(cMenuPages* parent);
    virtual void HandleButton(int button);

private:
    cMenuYesNo mOrbitCamera;                            // 0x2E0
    cMenuYesNo mOverridePlayerHead;                     // 0x334
    cMenuHeadNumber mPlayerHeadNum;                     // 0x388
    cMenuInt mIrradianceBlock;                          // 0x3F4
    cMenuYesNo mForceBindPoseAll;                       // 0x45C
    cMenuYesNo mForceBindPoseBody;                      // 0x4B0
    cMenuYesNo mForceBindPoseFace;                      // 0x504
    cMenuYesNo mForceBindPoseHands;                     // 0x558
    cMenuYesNo mDisableHeadTracking;                    // 0x5AC
    cMenuYesNo mOverrideRightFielderUniform;            // 0x600
    cMenuInt mTeamUniformNum;                           // 0x654
    cMenuAction mSetTeamUniform;                        // 0x6BC
    cMenuAction mCheckModelsBigConstantsSeeDebugOutput; // 0x708
    cMenuYesNo mOverrideAIHatDecision;                  // 0x754
    cMenuYesNo mWearingHat;                             // 0x7A8
    cMenuInt mPlayerLODMax;                             // 0x7FC
    cMenuYesNo mDisplayCollisionGeometry;               // 0x864
    cMenuYesNo mOnlyPosedCollisionGeometry;             // 0x8B8
    cMenuYesNo mDisplayPlayerLOD;                       // 0x90C
    cMenuYesNo mShowDirtOnUniform;                      // 0x960
    cMenuYesNo mForceCooperstownBodyType;               // 0x9B4
    cMenuKeyedChoice mOverrideCrowdAnimation;           // 0xA08
    cMenuYesNo mHideBatter;                             // 0xA6C
    cMenuYesNo mOverrideBoneScaling;                    // 0xAC0
    cMenuInt mBoneScalingIndex;                         // 0xB14
    cMenuYesNo mForceLongSleeves;                       // 0xB7C
    cMenuAction mNoInfoForLeftHomeTeamID;               // 0xBD0
    cMenuAction mNoInfoForLeftHomeJerseys;              // 0xC1C
    cMenuAction mNoInfoForLeftAwayTeamID;               // 0xC68
    cMenuAction mNoInfoForLeftAwayJerseys;              // 0xCB4
    cMenuAction mNoInfoForRightHomeTeamID;              // 0xD00
    cMenuAction mNoInfoForRightHomeJerseys;             // 0xD4C
    cMenuAction mNoInfoForRightAwayTeamID;              // 0xD98
    cMenuAction mNoInfoForRightAwayJerseys;             // 0xDE4
    cMenuYesNo mDisplayLODStats;                        // 0xE30
};

// How the ballpark and its crowd are drawn.
class cStadiumRenderPage : public cMenuPages {
public:
    cStadiumRenderPage(cMenuPages* parent);
    virtual void Enter();
    virtual void HandleButton(int button);

private:
    cMenuCoord3 mIrradianceAdjustmentRGB; // 0x2E0
    cMenuYesNo mDisplayStadiumMarkers;    // 0x374
    cMenuYesNo mDisplayMemoryUsage;       // 0x3C8
    cMenuYesNo mDrawParticles;            // 0x41C
    cMenuInt mRainPattern;                // 0x470
    cMenuAction mSetRainPattern;          // 0x4D8
    cMenuYesNo mDraw2DCrowd;              // 0x524
    cMenuYesNo mDraw3DCrowd;              // 0x578
    cMenuYesNo mDraw3DCrowdInPlays;       // 0x5CC
    cMenuYesNo mDraw3DCrowdStatistics;    // 0x620
    cMenuYesNo mOverride3DCrowdFrame;     // 0x674
    cMenuInt m3DOverrideFrame;            // 0x6C8
    cMenuYesNo mEnableStadiumMemoryQuota; // 0x730
    cMenuAction mTestParticleSystem;      // 0x784
};

// The colours and the parts of a ballpark that is put together from pieces.
class cCreateVenuePage : public cMenuPages {
public:
    cCreateVenuePage(cMenuPages* parent);
    virtual void Enter();
    virtual void HandleButton(int button);

private:
    cMenuInt mParts[32];           // 0x2E0 one for each part of the ballpark
    cMenuYesNo mShowClipBox;       // 0xFE0
    cMenuYesNo mCycleGeometry;     // 0x1034
    cMenuInt mSetWallColour;       // 0x1088
    cMenuInt mSetFarWallColour;    // 0x10F0
    cMenuInt mSetPressBoxColour;   // 0x1158
    cMenuInt mSetSeatColour;       // 0x11C0
    cMenuInt mSetUpperSeatColour;  // 0x1228
    cMenuInt mSetGrassColour;      // 0x1290
    cMenuInt mSetCelebrationLevel; // 0x12F8
};

// What is drawn to check the animations.
class cAnimationDebugPage : public cMenuPages {
public:
    cAnimationDebugPage(cMenuPages* parent);
    virtual ~cAnimationDebugPage() {}
    virtual void Enter();
    virtual void Leave();
    virtual void HandleButton(int button);

private:
    cMenuYesNo mDrawCatchTagNets;        // 0x2E0
    cMenuYesNo mDrawFocusRoleFuturePos;  // 0x334
    cMenuYesNo mDrawFocusRoleLookAtInfo; // 0x388
};

// What is drawn and what is not.
class cRenderPage : public cMenuPages {
public:
    cRenderPage(cMenuPages* parent);
    virtual void Enter();
    virtual void HandleButton(int button);

private:
    cMenuYesNo mDrawDebugText;                // 0x2E0
    cMenuYesNo mDrawCursors;                  // 0x334
    cMenuYesNo mDrawMeters;                   // 0x388
    cMenuYesNo mDrawFPSCounter;               // 0x3DC
    cMenuYesNo mDrawDebugLines;               // 0x430
    cMenuYesNo mDrawBallPath;                 // 0x484
    cMenuPageItem mDebugAnimation;            // 0x4D8
    cAnimationDebugPage mAnimationPage;       // 0x524
    cMenuYesNo mDraw2DObjects;                // 0x900
    cMenuYesNo mDrawVariableStrikeZone;       // 0x954
    cMenuYesNo mDrawStadium;                  // 0x9A8
    cMenuYesNo mDrawNet;                      // 0x9FC
    cMenuYesNo mDrawSky;                      // 0xA50
    cMenuYesNo mDrawField;                    // 0xAA4
    cMenuYesNo mDrawPlayers;                  // 0xAF8
    cMenuYesNo mDrawPRSUmpires;               // 0xB4C
    cMenuYesNo mDrawCameraMen;                // 0xBA0
    cMenuYesNo mUseSuperCheapField;           // 0xBF4
    cMenuYesNo mDrawPiPWindows;               // 0xC48
    cMenuYesNo mDrawXboxSafeZone;             // 0xC9C
    cMenuYesNo mDrawDefensiveAlignment;       // 0xCF0
    cMenuYesNo mDrawGameStatus;               // 0xD44
    cMenuYesNo mDrawPitchTypeSelection;       // 0xD98
    cMenuYesNo mDrawSelectedFielderIndicator; // 0xDEC
    cMenuYesNo mDrawDMABufferInfo;            // 0xE40
    cMenuYesNo mDisableJumbotronContent;      // 0xE94
    cMenuYesNo mForceDOF;                     // 0xEE8
    cMenuYesNo mActivateDOF;                  // 0xF3C
    cMenuYesNo mVisualizeDOF;                 // 0xF90
    cMenuFloat mDOFFocalLength;               // 0xFE4
    cMenuFloat mDOFAperture;                  // 0x1048
    cMenuFloat mDOFFocusDistance;             // 0x10AC
    cMenuFloat mDOFBlurStrength;              // 0x1110
    cDepthOfFieldParameters mDepthOfField;    // 0x1174
    cMenuYesNo mPoseToGlobalFirst;            // 0x1190
    cMenuYesNo mDrawSoftBatterShadow;         // 0x11E4
    cMenuYesNo mDrawFog;                      // 0x1238
    cMenuYesNo mJamesOptimizationTest;        // 0x128C
    cMenuYesNo mForceVSyncOff;                // 0x12E0
    cMenuYesNo mShowGPUTimer;                 // 0x1334
    cMenuYesNo mAnimateTextures;              // 0x1388
    cMenuYesNo mDrawRain;                     // 0x13DC
    cMenuYesNo mDrawFlashes;                  // 0x1430
    cMenuFloat mFlashIntensity;               // 0x1484
    cMenuYesNo mDrawFrameRateGraph;           // 0x14E8
    cMenuYesNo mDynamicVsync;                 // 0x153C
    cMenuInt mDynamicVsyncCutoff;             // 0x1590
};

// Starts the scripted scenes between plays, and looks for events in the replay.
class cScriptMenuPage : public cMenuPages {
public:
    cScriptMenuPage(cMenuPages* parent);
    virtual void Enter();
    virtual void HandleButton(int button);

private:
    cMenuAction mPlayAutoReplaySequence;       // 0x2E0
    cMenuKeyedChoice mTypes;                   // 0x32C
    cMenuInt mNumberOfParameters;              // 0x390
    cMenuInt mVariationNumberToPlay;           // 0x3F8
    cMenuYesNo mUseHomeDugout;                 // 0x460
    cMenuYesNo mUseJumbotron;                  // 0x4B4
    cMenuYesNo mUseAutoReplayTransitions;      // 0x508
    cMenuAction mPlay;                         // 0x55C
    cMenuKeyedChoice mCurrentScriptParameter;  // 0x5A8
    cMenuKeyedChoice mCurrentEventRole;        // 0x60C
    cMenuKeyedChoice mCurrentEventBase;        // 0x670
    cMenuFloat mCurrentEventTime;              // 0x6D4
    cMenuAction mMoveRenderTimeToThisEvent;    // 0x738
    cMenuKeyedChoice mTypeToSearchForInReplay; // 0x784
    cMenuAction mSearchForEventInReplay;       // 0x7E8
    cMenuAction mClearEvent;                   // 0x834
    cMenuYesNo mOverRideGameIntensity;         // 0x880
    cMenuInt mGameIntensity;                   // 0x8D4
    cMenuYesNo mOverRideCameraSelection;       // 0x93C
    cMenuInt mCameraSelection;                 // 0x990
    cMenuYesNo mScriptDemoLoopOn;              // 0x9F8
};

// Ratings for the batter in place of the player's own, and what a batter the computer plays aims
// for.
class cBatterAttributesPage : public cMenuPages {
public:
    cBatterAttributesPage(cMenuPages* parent);
    virtual void Enter();
    virtual void HandleButton(int button);

private:
    cMenuYesNo mOverrideBatterAttributes;  // 0x2E0
    cMenuFloat mPower;                     // 0x334
    cMenuFloat mContact;                   // 0x398
    cMenuFloat mBuntingAbility;            // 0x3FC
    cMenuChoice mUpLeft;                   // 0x460
    cMenuChoice mCenterLeft;               // 0x4C0
    cMenuChoice mLowLeft;                  // 0x520
    cMenuChoice mUpMid;                    // 0x580
    cMenuChoice mCenterMid;                // 0x5E0
    cMenuChoice mLowMid;                   // 0x640
    cMenuChoice mUpRight;                  // 0x6A0
    cMenuChoice mCenterRight;              // 0x700
    cMenuChoice mLowRight;                 // 0x760
    cMenuYesNo mOverrideCPUBatterTiming;   // 0x7C0
    cMenuFloat mCPUTimingMin;              // 0x814
    cMenuFloat mCPUTimingMax;              // 0x878
    cMenuYesNo mOverrideCPUBatterLRIntent; // 0x8DC
    cMenuFloat mLRIntent;                  // 0x930
    cMenuYesNo mOverrideCPUBatterUDIntent; // 0x994
    cMenuFloat mUDIntent;                  // 0x9E8
    cMenuChoice* mZones[9];                // 0xA4C the nine choices above, by zone
};

// How swings and contacts are worked out, with values that replace the game's.
class cSwingCalcsPage : public cMenuPages {
public:
    cSwingCalcsPage(cMenuPages* parent);
    virtual void Enter();
    virtual void HandleButton(int button);

private:
    cMenuYesNo mDisplaySwingCalcs;               // 0x2E0
    cMenuYesNo mOverrideSwingClass;              // 0x334
    cMenuInt mSwingClass;                        // 0x388
    cMenuYesNo mDisplaySwingLines;               // 0x3F0
    cMenuYesNo mDisplayCheckSwingLines;          // 0x444
    cMenuYesNo mDisplayBatBallContactLines;      // 0x498
    cMenuYesNo mSpecificBatBallContactTry;       // 0x4EC
    cMenuInt mBatBallContactTry;                 // 0x540
    cMenuYesNo mDoBattingPredictionTest;         // 0x5A8
    cMenuCoord2 mPredictionTestSwingTarget;      // 0x5FC
    cMenuInt mBatPredictionTestNumber;           // 0x678
    cMenuAction mGoToPredictionTestTime;         // 0x6E0
    cMenuYesNo mOverrideSwingWarp;               // 0x72C
    cMenuFloat mSwingWarp;                       // 0x780
    cMenuYesNo mOverrideContactQuality;          // 0x7E4
    cMenuFloat mContactQuality;                  // 0x838
    cMenuYesNo mOverrideSwingTimingWindow;       // 0x89C
    cMenuFloat mSwingTimingWindow;               // 0x8F0
    cMenuYesNo mOverrideTimingWindowSweetSpot;   // 0x954
    cMenuFloat mTimingWindowSweetSpot;           // 0x9A8
    cMenuYesNo mIgnorePowerAttribute;            // 0xA0C
    cMenuYesNo mEverybodyBreakBatCheatPlayer;    // 0xA60
    cMenuYesNo mEverybodyPowerHitterCheatPlayer; // 0xAB4
};

// Batting: replays of the last contact, and the pages that belong to it.
class cBattingPage : public cMenuPages {
public:
    cBattingPage(cMenuPages* parent);
    virtual void Enter();
    virtual void HandleButton(int button);

private:
    cMenuPageItem mSwingCalcs;                   // 0x2E0
    cMenuPageItem mBatterAttribs;                // 0x32C
    cSwingCalcsPage mSwingCalcsPage;             // 0x378
    cBatterAttributesPage mBatterAttributesPage; // 0xE80
    cMenuAction mBatBallContactReplay;           // 0x18F0
    cMenuAction mReplaySubtractOneTick;          // 0x193C
    cMenuAction mReplayAddOneTick;               // 0x1988
    cMenuYesNo mAbbrvSwingCalcs;                 // 0x19D4
};

// The pitcher's energy, speed and stuff.
class cPitcherAttributePage : public cMenuPages {
public:
    cPitcherAttributePage(cMenuPages* parent);
    virtual ~cPitcherAttributePage() {}
    virtual void Enter();
    virtual void Leave();
    virtual void HandleButton(int button);

private:
    cMenuFloat mEnergy;               // 0x2E0
    cMenuFloat mOverallPitchSpeedMod; // 0x344
    cMenuKeyedChoice mPitcherStuff;   // 0x3A8
};

// Which controller plays which team.
class cControllersPage : public cMenuPages {
public:
    cControllersPage(cMenuPages* parent);
    virtual ~cControllersPage() {}
    virtual void Enter();
    virtual void Leave();
    virtual void Update();
    virtual void HandleButton(int button);

private:
    // Whether the two teams can be played with these controllers, -1 for none.
    int AreControllersFree(int home, int away);

    cMenuKeyedChoice mHomeTeam;   // 0x2E0
    cMenuKeyedChoice mAwayTeam;   // 0x344
    cMenuKeyedChoice mAlwaysPlay; // 0x3A8
};

// How far each kind of pitch breaks.
class cPitchTuningPage : public cOwningMenuPages {
public:
    cPitchTuningPage(cMenuPages* parent) : cOwningMenuPages(parent) { AddItems(); }
    virtual ~cPitchTuningPage() {}
    virtual void Enter();
    virtual void Leave();
    virtual void HandleButton(int button);

    void AddItems();
};

// Lines that are made while the page is open. In progress: nothing makes one, or the page itself.
class cBatterInterfacePage : public cMenuPages {
public:
    virtual ~cBatterInterfacePage();
    virtual void Enter();
    virtual void Leave() {}
    virtual void HandleButton(int button);

private:
    enum { MAX_LINES = 20 };

    // A line and the name of what it shows.
    struct cLine {
        cMenuItem* mItem;
        char mName[20];
    };

    void DeleteLines();

    cLine mLines[MAX_LINES]; // 0x2E0
    int mLineCount;          // 0x4C0
};

// A second page of the same kind.
class cBatterInterfacePage2 : public cMenuPages {
public:
    virtual ~cBatterInterfacePage2();
    virtual void Enter();
    virtual void Leave() {}
    virtual void HandleButton(int button);

private:
    enum { MAX_LINES = 20 };

    struct cLine {
        cMenuItem* mItem;
        char mName[20];
    };

    void DeleteLines();

    cLine mLines[MAX_LINES]; // 0x2E0
    int mLineCount;          // 0x4C0
};

// The page that opened the two. In progress: nothing makes it.
class cBatterInterfacesPage : public cMenuPages {
public:
    virtual ~cBatterInterfacesPage() {}
    virtual void Enter();
    virtual void Leave();
    virtual void HandleButton(int button);

private:
    cMenuPageItem mFirst;           // 0x2E0
    cBatterInterfacePage mPage;     // 0x32C
    cMenuPageItem mSecond;          // 0x7F0
    cBatterInterfacePage2 mPage2;   // 0x83C
};

// Numbers for whoever tunes the fielders' goals. The first three are the speeds, in miles an hour,
// that a rolling ball is sorted by. Nothing found so far says what the last two are.
class cGoalTuningPage : public cMenuPages {
public:
    cGoalTuningPage(cMenuPages* parent);
    virtual ~cGoalTuningPage() {}
    virtual void Enter();
    virtual void Leave();
    virtual void HandleButton(int button);

private:
    cMenuFloat mOptionOne;   // 0x2E0
    cMenuFloat mOptionTwo;   // 0x344
    cMenuFloat mOptionThree; // 0x3A8
    cMenuFloat mOptionFour;  // 0x40C
    cMenuFloat mOptionFive;  // 0x470
};

// The fielders' AI.
class cFielderDebugPage : public cMenuPages {
public:
    cFielderDebugPage(cMenuPages* parent);
    virtual ~cFielderDebugPage() {}
    virtual void Enter();
    virtual void Leave();
    virtual void HandleButton(int button);

private:
    cMenuYesNo mEnablePerPlayerDebugText; // 0x2E0
    cMenuAction mActionStickOptionsON;    // 0x334
    cMenuAction mActionStickOptionsOFF;   // 0x380
    cMenuYesNo mDisplayPlayerNames;       // 0x3CC
    cMenuChoice mDisplayAnimationLists;   // 0x420
    cMenuYesNo mDisplayRunnerDebug;       // 0x480
    cMenuPageItem mGoalTuningOptions;     // 0x4D4
    cGoalTuningPage mGoalTuningPage;      // 0x520
    cMenuYesNo mGoalDebugOptionOne;       // 0x9F4
    cMenuYesNo mGoalDebugOptionTwo;       // 0xA48
};

// Which sounds are played.
class cDebugAudioPage : public cMenuPages {
public:
    cDebugAudioPage(cMenuPages* parent);
    virtual ~cDebugAudioPage() {}
    virtual void Enter();
    virtual void Leave();
    virtual void HandleButton(int button);

private:
    cMenuYesNo mShowTimerTicks;         // 0x2E0
    cMenuChoice mCrowdAttendanceLevel;  // 0x334
    cMenuYesNo mEnableCrowd;            // 0x394
    cMenuYesNo mEnablePBP;              // 0x3E8
    cMenuYesNo mEnablePA;               // 0x43C
    cMenuYesNo mEnableUMP;              // 0x490
    cMenuYesNo mEnableHeckles;          // 0x4E4
    cMenuYesNo mEnableVendors;          // 0x538
    cMenuYesNo mEnableChatters;         // 0x58C
    cMenuYesNo mEnableChants;           // 0x5E0
    cMenuYesNo mEnableBroadcastMusic;   // 0x634
    cMenuYesNo mEnableRally;            // 0x688
    cMenuYesNo mEnableBatterDitty;      // 0x6DC
    cMenuYesNo mEnableHomerunSFX;       // 0x730
    cMenuYesNo mEnableStadiumSFX;       // 0x784
    cMenuYesNo mEnableFieldZoneLines;   // 0x7D8
    cMenuYesNo mDisableChantReduction;  // 0x82C
    cMenuYesNo mDisableHeckleReduction; // 0x880
    cMenuFloat mPBPStreamGreedy;        // 0x8D4
    cMenuFloat mPAStreamGreedy;         // 0x938
    cMenuInt mReduceStreamBufferSize;   // 0x99C
};

// Ratings for all of a team's players in place of their own, and how its manager feels.
class cAttributeTuningPage : public cMenuPages {
public:
    cAttributeTuningPage(cMenuPages* parent);
    virtual ~cAttributeTuningPage();
    virtual void Enter();
    virtual void Leave();
    virtual void HandleButton(int button);

private:
    void ReadAttributes();
    void WriteAttributes();

    cMenuYesNo mAttributeOverrideOn;      // 0x2E0
    cMenuInt* mHomeAttributes[NUM_ATTRS]; // 0x334
    cMenuInt* mAwayAttributes[NUM_ATTRS]; // 0x370
    cMenuLabel mHomeTitle;                // 0x3AC
    cMenuInt mHomeMoodBoost;              // 0x3F4
    cMenuLabel mAwayTitle;                // 0x45C
    cMenuInt mAwayMoodBoost;              // 0x4A4
};

// What is added to the players' ratings in a league below the majors.
class cLeagueTuningPage : public cMenuPages {
public:
    cLeagueTuningPage(cMenuPages* parent);
    virtual ~cLeagueTuningPage();
    virtual void Enter();
    virtual void Leave();
    virtual void HandleButton(int button);

private:
    void ReadAttributes();
    void WriteAttributes();

    cMenuYesNo mAttributeBoostOn;     // 0x2E0
    cMenuYesNo mDisplayInFrontEnd;    // 0x334
    cMenuLabel mTitle;                // 0x388
    cMenuLabel mSeparator;            // 0x3D0
    cMenuInt* mAttributes[NUM_ATTRS]; // 0x418
};

// The settings of the gameplay sliders, for one of the difficulties.
class cGameplayTuningPage : public cMenuPages {
public:
    cGameplayTuningPage(cMenuPages* parent);
    virtual ~cGameplayTuningPage();
    virtual void Enter();
    virtual void Leave();
    virtual void HandleButton(int button);

private:
    cGameSettings* GetSettings() const;
    void ReadSettings();
    void WriteSettings();
    int GetUserSide() const;
    int GetDifficulty() const;

    cMenuLabel mTitle;                // 0x2E0
    cMenuChoice mSkill;               // 0x328
    cMenuInt* mSettings[NUM_TUNINGS]; // 0x388
};

// How full the memory pools are that the menus and the database load their code to.
class cHeapUsagePage : public cMenuPages {
public:
    cHeapUsagePage(cMenuPages* parent);
    virtual ~cHeapUsagePage() {}
    virtual void Enter();
    virtual void Leave();

private:
    cMenuLabel mFrontendPool; // 0x2E0
    cMenuLabel mDatabasePool; // 0x328
    cMenuLabel mBlank;        // 0x370
};

// What fits on no other page.
class cMiscPage : public cMenuPages {
public:
    cMiscPage(cMenuPages* parent);
    virtual ~cMiscPage() {}
    virtual void Enter();
    virtual void Leave();

private:
    cMenuYesNo mDontUpdateDugout;                // 0x2E0
    cMenuYesNo mDisplayFullPerfInfo;             // 0x334
    cMenuYesNo mDisableEndPlayTimer;             // 0x388
    cMenuYesNo mDisableNewUserControlLocomotion; // 0x3DC
    cMenuYesNo mDisablePlayerCollisionVolumes;   // 0x430
    cMenuYesNo mDumpGameLogs;                    // 0x484
    cMenuYesNo mAllTaggingOn;                    // 0x4D8
    cMenuYesNo mTaggingVisualizeOn;              // 0x52C
    cMenuYesNo mBodyToBodyTagging;               // 0x580
    cMenuYesNo mBallToRunnerTagging;             // 0x5D4
    cMenuYesNo mExtremityTagging;                // 0x628
    cMenuYesNo mFastOverlayTest;                 // 0x67C
    cMenuYesNo mRunAuditor;                      // 0x6D0
    cMenuChoice mEjectTeamManager;               // 0x724
    cMenuFloat mMaxTimeDiffForCPUArgument;       // 0x784
    cMenuInt mFrequencyOfCPUArguments;           // 0x7E8
    cMenuLabel mBlank;                           // 0x850
    cMenuPageItem mCodeOverlays;                 // 0x898
    cHeapUsagePage mHeapUsagePage;               // 0x8E4
    cMenuInt mForceRunnerLeadoffLength;          // 0xC9C
    cMenuInt mForcePMGScore;                     // 0xD04
};

// Moves a fielder to a place on the field.
class cTeleportPage : public cOwningMenuPages {
public:
    cTeleportPage(cMenuPages* parent) : cOwningMenuPages(parent) { AddItems(); }
    virtual ~cTeleportPage() {}

    void AddItems();
};

// What the camera does, and a list of the controls that move it.
class cCameraPage : public cOwningMenuPages {
public:
    cCameraPage(cMenuPages* parent) : cOwningMenuPages(parent) { AddItems(); }
    virtual ~cCameraPage() {}

    void AddItems();
};

// Makes a kind of injury happen whenever it can.
class cTriggerInjuryPage : public cOwningMenuPages {
public:
    cTriggerInjuryPage(cMenuPages* parent) : cOwningMenuPages(parent) { AddItems(); }
    virtual ~cTriggerInjuryPage() {}

    void AddItems();
};

// The pages that tune the game.
class cTuningPage : public cOwningMenuPages {
public:
    cTuningPage(cMenuPages* parent) : cOwningMenuPages(parent) { AddItems(); }
    virtual ~cTuningPage() {}

    void AddItems();
};

// What the lines of the menu do.
void RestartFromDebugMenu();
void QuitFromDebugMenu();
void ToggleReplay();
void ToggleRealReplay();
void UpdateMemoryNumbers();
void UseGameCamera();
void ToggleDebugCamera();
void ToggleAssignmentsCamera();
void ToggleCameraName();
void ToggleStadiumViewer();
void SaveDebugCameraLeft();
void LoadDebugCameraLeft();
void SaveDebugCameraCenter();
void LoadDebugCameraCenter();
void SaveDebugCameraRight();
void LoadDebugCameraRight();
void GetPlayerCurrentLocation();
void PerformTeleport();
void DumpCurrentValues();

// The hit that the batter is made to make, and how it changes from one hit to the next.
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
extern int gDebugHitVariance;
extern const char* gDebugHitVarianceNames[3];
extern float gLeftRightAngleVariance;
extern float gUpDownAngleVariance;
extern float gVelocityMPHVariance;
extern float gVarianceIncrement;
extern int gLeftRightSweepSteps;
extern int gUpDownSweepSteps;
extern int gVelocitySweepSteps;

// The last hit of the game.
extern float gLastLeftRightAngle;
extern float gLastUpDownAngle;
extern float gLastVelocityMPH;

// The wind, and what it changes around.
extern bool gWindActive;
extern COORD2 gCurrentWind;
extern COORD2 gBaselineWind;

// The steps of the lines that set a step, and of those that are only shown.
extern float gIncrementStep;
extern float gNoStep;

extern int gTeleportPlayer;
extern COORD2 gTeleportLocation;
extern float gTeleportStep;

// How much each pitch breaks, from 0 to 1.
extern float gChangeupBreak;
extern float gCurveBreak;
extern float gKnuckleBreak;
extern float gScrewballBreak;
extern float gSinkerBreak;
extern float gSliderBreak;
extern float gSplitterBreak;
extern float gTwoSeamFastballBreak;
extern float gCutFastballBreak;
extern float gCircleChangeBreak;
extern float gForkballBreak;
extern float gKnuckleCurveBreak;
extern float gPalmballBreak;
extern float gSlurveBreak;
extern float gFastballBreak;

// The page of the situation, which is set up again when a play starts.
extern cScenarioPage* gScenarioPage;

// The fielders and runners by name, and their places in the scene.
extern const char* gTeleportPlayerNames[kSlotLast + 1];
extern int gTeleportPlayers[kSlotLast + 1];

// Adds a page to a menu, with a line that opens it, and goes on with that page.
#define ADD_PAGE(menu, label, type)                       \
    {                                                     \
        type* page = new (0) type(menu);                  \
        menu->AddItem(new (0) cMenuPageItem(label, page)); \
        menu->AddMenu(page);                              \
        menu = page;                                      \
    }

static const int kDebugHitVariances[3] = {0, 1, 2};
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

// Lays out the page.
inline void cTeleportPage::AddItems()
{
    AddItem(new (0) cMenuKeyedChoice("TeleportPlayer", &gTeleportPlayer, gTeleportPlayerNames,
                                     gTeleportPlayers, kSlotLast + 1, 0));
    AddItem(new (0) cMenuAction("GetPlayerCurrentLocation", GetPlayerCurrentLocation));
    AddItem(new (0) cMenuCoord2("TeleportLocation", &gTeleportLocation, 0, &gTeleportStep,
                                gZeroCoord2, MakeCoords(-9999.0f, -9999.0f),
                                MakeCoords(9999.0f, 9999.0f)));
    AddItem(new (0) cMenuAction("PerformTeleport", PerformTeleport));
}

// Lays out the page.
inline void cPitchTuningPage::AddItems()
{
    AddItem(new (0) cMenuLabel("-- Pitch Break Tuning --"));
    AddItem(new (0) cMenuFloat("CHANGEUP", &gChangeupBreak, 1.0f, 0.01f, 0.0f, 1.0f));
    AddItem(new (0) cMenuFloat("CURVE", &gCurveBreak, 1.0f, 0.01f, 0.0f, 1.0f));
    AddItem(new (0) cMenuFloat("KNUCKLE", &gKnuckleBreak, 1.0f, 0.01f, 0.0f, 1.0f));
    AddItem(new (0) cMenuFloat("SCREWBALL", &gScrewballBreak, 1.0f, 0.01f, 0.0f, 1.0f));
    AddItem(new (0) cMenuFloat("SINKER", &gSinkerBreak, 1.0f, 0.01f, 0.0f, 1.0f));
    AddItem(new (0) cMenuFloat("SLIDER", &gSliderBreak, 1.0f, 0.01f, 0.0f, 1.0f));
    AddItem(new (0) cMenuFloat("SPLITTER", &gSplitterBreak, 1.0f, 0.01f, 0.0f, 1.0f));
    AddItem(new (0) cMenuFloat("TWOSFASTBALL", &gTwoSeamFastballBreak, 1.0f, 0.01f, 0.0f, 1.0f));
    AddItem(new (0) cMenuFloat("CUTFASTBALL", &gCutFastballBreak, 1.0f, 0.01f, 0.0f, 1.0f));
    AddItem(new (0) cMenuFloat("CIRCLE_CHANGE", &gCircleChangeBreak, 1.0f, 0.01f, 0.0f, 1.0f));
    AddItem(new (0) cMenuFloat("FORKBALL", &gForkballBreak, 1.0f, 0.01f, 0.0f, 1.0f));
    AddItem(new (0) cMenuFloat("KNUCKLECURVE", &gKnuckleCurveBreak, 1.0f, 0.01f, 0.0f, 1.0f));
    AddItem(new (0) cMenuFloat("PALMBALL", &gPalmballBreak, 1.0f, 0.01f, 0.0f, 1.0f));
    AddItem(new (0) cMenuFloat("SLURVE", &gSlurveBreak, 1.0f, 0.01f, 0.0f, 1.0f));
    AddItem(new (0) cMenuFloat("FASTBALL", &gFastballBreak, 1.0f, 0.01f, 0.0f, 1.0f));
}

// Lays out the page.
inline void cCameraPage::AddItems()
{
    cMenuPages* menu = this;
    menu->AddItem(new (0) cMenuAction("GameCamera", UseGameCamera));
    menu->AddItem(new (0) cMenuAction("DebugCamera", ToggleDebugCamera));
    menu->AddItem(new (0) cMenuAction("AssignmentsCamera", ToggleAssignmentsCamera));
    menu->AddItem(new (0) cMenuAction("ShowCameraName", ToggleCameraName));
    menu->AddItem(new (0) cMenuAction("StadiumViewer", ToggleStadiumViewer));
    menu->AddItem(new (0) cMenuAction("SaveDebugCameraLeft", SaveDebugCameraLeft));
    menu->AddItem(new (0) cMenuAction("LoadDebugCameraLeft", LoadDebugCameraLeft));
    menu->AddItem(new (0) cMenuAction("SaveDebugCameraCenter", SaveDebugCameraCenter));
    menu->AddItem(new (0) cMenuAction("LoadDebugCameraCenter", LoadDebugCameraCenter));
    menu->AddItem(new (0) cMenuAction("SaveDebugCameraRight", SaveDebugCameraRight));
    menu->AddItem(new (0) cMenuAction("LoadDebugCameraRight", LoadDebugCameraRight));
    ADD_PAGE(menu, "CameraHelp", cOwningMenuPages);
    menu->AddItem(new (0) cMenuLabel("Rotation - L Analog"));
    menu->AddItem(new (0) cMenuLabel("Forward/Back - R Analog Up/Down"));
    menu->AddItem(new (0) cMenuLabel("Strafe L/R - R Analog L/R"));
    menu->AddItem(new (0) cMenuLabel("Strafe U/D - DPad U/D"));
    menu->AddItem(new (0) cMenuLabel("Zoom - DPad L/R"));
    menu->AddItem(new (0) cMenuLabel("External View - Triangle"));
    menu->AddItem(new (0) cMenuLabel("Debug Player - Select"));
    menu->AddItem(new (0) cMenuLabel("Rotate Player - L1 + R Analog L/R"));
    menu->AddItem(new (0) cMenuLabel("Ext View Pole Len - L1 + DPad U/D"));
    menu->AddItem(new (0) cMenuLabel("Roll?"));
    menu->AddItem(new (0) cMenuLabel("Slow Modifier - R1"));
}

// Lays out the page.
inline void cTriggerInjuryPage::AddItems()
{
    AddItem(new (0) cMenuYesNo("BASE_RUNNING", &gForceInjury[INJURY_BASE_RUNNING], false));
    AddItem(
        new (0) cMenuYesNo("FEETFIRST_SLIDING", &gForceInjury[INJURY_FEETFIRST_SLIDING], false));
    AddItem(
        new (0) cMenuYesNo("HEADFIRST_SLIDING", &gForceInjury[INJURY_HEADFIRST_SLIDING], false));
    AddItem(new (0) cMenuYesNo("DOUBLEPLAY_THROW", &gForceInjury[INJURY_DOUBLEPLAY_THROW], false));
    AddItem(new (0) cMenuYesNo("PITCHER_STAMINA", &gForceInjury[INJURY_PITCHER_STAMINA], false));
    AddItem(new (0) cMenuYesNo("PITCHER_THROW", &gForceInjury[INJURY_PITCHER_THROW], false));
    AddItem(
        new (0) cMenuYesNo("PITCHER_COMEBACKER", &gForceInjury[INJURY_PITCHER_COMEBACKER], false));
    AddItem(new (0) cMenuYesNo("BATTER_PITCHER_BRAWL", &gForceInjury[INJURY_BATTER_PITCHER_BRAWL],
                               false));
    AddItem(new (0) cMenuYesNo("DIVE_CATCH", &gForceInjury[INJURY_DIVE_CATCH], false));
    AddItem(new (0) cMenuYesNo("FIELDER_NEARWALL", &gForceInjury[INJURY_FIELDER_NEARWALL], false));
    AddItem(
        new (0) cMenuYesNo("FIELDER_NEARDUGOUT", &gForceInjury[INJURY_FIELDER_NEARDUGOUT], false));
    AddItem(new (0) cMenuYesNo("HOME_TAG", &gForceInjury[INJURY_HOME_TAG], false));
    AddItem(new (0) cMenuYesNo("WALL_CATCH", &gForceInjury[INJURY_WALL_CATCH], false));
    AddItem(
        new (0) cMenuYesNo("BATTER_HITBYPITCH", &gForceInjury[INJURY_BATTER_HITBYPITCH], false));
    AddItem(new (0) cMenuYesNo("BATTER_HITBYFOULBALL", &gForceInjury[INJURY_BATTER_HITBYFOULBALL],
                               false));
}

// Lays out the page.
inline void cTuningPage::AddItems()
{
    cMenuPages* menu = this;
    ADD_PAGE(menu, "Attribute_Tuning", cAttributeTuningPage);
    menu = menu->GetParent();
    ADD_PAGE(menu, "League_Tuning", cLeagueTuningPage);
    menu = menu->GetParent();
    ADD_PAGE(menu, "Gameplay_Tuning", cGameplayTuningPage);
    menu = menu->GetParent();
    ADD_PAGE(menu, "Pitch_Tuning", cPitchTuningPage);
    menu = menu->GetParent();
    ADD_PAGE(menu, "Pitcher_Attribute", cPitcherAttributePage);
    menu = menu->GetParent();
    ADD_PAGE(menu, "Trigger Injury", cTriggerInjuryPage);
}

// Fills the menu with its pages.
inline void cDebugMenu::AddPages()
{
    cMenuPages* menu = this;
    menu->AddItem(new (0) cMenuAction("Restart", RestartFromDebugMenu));
    menu->AddItem(new (0) cMenuAction("Quit", QuitFromDebugMenu));
    ADD_PAGE(menu, "Debug_Hit", cDebugHitPage);
    menu = menu->GetParent();
    ADD_PAGE(menu, "Camera", cCameraPage);
    menu = menu->GetParent();
    ADD_PAGE(menu, "ScriptMenu", cScriptMenuPage);
    menu = menu->GetParent();
    ADD_PAGE(menu, "Scenario", cScenarioPage);
    gScenarioPage = (cScenarioPage*)menu;
    menu = menu->GetParent();
    menu->AddItem(new (0) cMenuAction("Replay", ToggleReplay));
    menu->AddItem(new (0) cMenuAction("RealReplay", ToggleRealReplay));
    ADD_PAGE(menu, "Debug_FielderAI", cFielderDebugPage);
    menu = menu->GetParent();
    ADD_PAGE(menu, "Teleport_Fielder", cTeleportPage);
    menu = menu->GetParent();
    ADD_PAGE(menu, "Fielding", cFieldingPage);
    menu = menu->GetParent();
    ADD_PAGE(menu, "Player_Render", cPlayerRenderPage);
    menu = menu->GetParent();
    ADD_PAGE(menu, "Stadium Render", cStadiumRenderPage);
    menu = menu->GetParent();
    ADD_PAGE(menu, "Render", cRenderPage);
    menu = menu->GetParent();
    ADD_PAGE(menu, "Create-A-Venue", cCreateVenuePage);
    menu = menu->GetParent();
    ADD_PAGE(menu, "Misc", cMiscPage);
    menu = menu->GetParent();
    ADD_PAGE(menu, "Batting", cBattingPage);
    menu = menu->GetParent();
    ADD_PAGE(menu, "Tuning", cTuningPage);
    menu = menu->GetParent();
    ADD_PAGE(menu, "Debug_Audio", cDebugAudioPage);
    menu = menu->GetParent();
    ADD_PAGE(menu, "Controllers", cControllersPage);
    menu = menu->GetParent();
    menu->AddItem(new (0) cMenuAction("MemNumberUpdate", UpdateMemoryNumbers));
    SortItems();
}

// Puts the menu away and lets the game go on.
inline void HideDebugMenu()
{
    lbl_8061B998->Hide();
    gFirstGameLoop->mPaused = 0;
    EnableControllerRumble();
}

#endif
