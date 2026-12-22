// debugpages.cpp: what the debug menu's lines do, and its pages for all but batting: controllers,
// fielders, sounds, tuning, pitching, players, drawing, the situation, scripts and the ballpark.
// Included by unk_80328234.cpp. The file name is ours.
#include "unk/debugpages.h"
#include "unk/debugtext.h"

#include "common/ai/general/stadium.h"
#include "common/ai/scenes/sceneprivate.h"
#include "common/ai/scenes/scenestates.h"
#include "common/ai/pitcher/pitcherai.h"
#include "common/ai/runner/runnerai.h"
#include "common/ai/team/teamai.h"
#include "common/camera/camerasettings.h"
#include "common/camera/cameraview.h"
#include "common/animation/movementgoal.h"
#include "common/assetmanager/assetmanager.h"
#include "common/assetmanager/assetmanager_io.h"
#include "common/camera/presentationcamera.h"
#include "common/database/databasetablemanager.h"
#include "common/database/ingamedata/ingamestate.h"
#include "common/database/playerlists.h"
#include "common/database/staff.h"
#include "common/clamp.h"
#include "common/script/scriptcommand.h"
#include "common/script/scriptcommandcontext.h"
#include "common/script/scriptmanager.h"
#include "common/deleteandclear.h"
#include "common/testhash.h"
#include "common/inifile.h"
#include "unk/audio.h"
#include "unk/crowd.h"
#include "unk/native_render_api.h"
#include "unk/particles.h"
#include "unk/platformruntime.h"

int CheckControllerAvailable(int slot, int checkMode);
struct cUnk8061FE10;

// The numbers of the players' heads go from 1 up to this.
enum { kHighestHead = 900 };

// When it rains in the game.
enum eRainPattern {
    RAIN_NONE,
    RAIN_SHOWER,
    RAIN_LONG_SHOWER,
    RAIN_WITHOUT_END,
    NUM_RAIN_PATTERNS
};

extern "C" int ReportDebugMessage(const char* format, ...);
extern "C" void fn_802C7720(void);
extern "C" void UpdateHeapFreeSpaceSamples();
const TextureSetProfile* GetTextureSetProfile(int index);
void RegisterResourceTag(ResourceTagStore* store, const char* name, int value);

extern "C" eRainPattern fn_8030EBC8(cUnk8061FE10* rain, eRainPattern pattern, int);

extern cUnk8061FE10* lbl_8061FE10;
extern ResourceTagStore* lbl_8061EA68;
extern const int lbl_805C94A0[SCRIPT_COUNT]; // how many events each script needs
extern int lbl_805C9758[SCRIPT_COUNT];       // how many variants each script has
extern int lbl_80621518;                     // whether the menu or the demo started the script
extern int g3DOverrideFrame;

// A place that the debug camera was left at.
struct cDebugCameraPlace {
    cDebugCameraManual mTunables;
    float mProjectionScale; // 0x44
};

// The places that the debug camera was left at with each of the three save lines.
cDebugCameraPlace gDebugCameraLeft;
cDebugCameraPlace gDebugCameraCenter;
cDebugCameraPlace gDebugCameraRight;

// Where the teleport page puts a player, on the ground.
COORD2 gTeleportLocation = gZeroCoord2;

// The events that go with a script started from the menu.
TimelineEvent gScriptEvents[3] = { lbl_805EBA10, lbl_805EBA10, lbl_805EBA10 };

// The game's own switches and numbers that the pages change.
extern bool gAllTaggingOn;
extern bool gAlwaysMissBall;
extern bool gAlwaysMissHitBall;
extern bool gAlwaysPickoff;
extern int gAlwaysPlaySide;
extern bool gAlwaysTipBall;
extern bool gAlwaysTipHitBall;
extern bool gAnimateTextures;
extern int gAutoDumpPitchingStats;
extern bool gBallToRunnerTagging;
extern int gBobbledCatches;
extern bool gBobbleHitBallActive;
extern bool gBodyToBodyTagging;
extern int gBoneScalingIndex;
extern int gCameraSelection;
extern int gCurrentScriptEvent;
extern bool gCycleGeometry;
extern int gDebugCameraCenterSaved;
extern int gDebugCameraLeftSaved;
extern int gDebugCameraRightSaved;
extern int gDebugCameraShown;
extern bool gDifferentRandomWhenReloading;
extern bool gDisableEndPlayTimer;
extern bool gDisableHeadTracking;
extern bool gDisableJumbotronContent;
extern bool gDisableNewUserControlLocomotion;
extern bool gDisablePlayerCollisionVolumes;
extern int gDisplayAnimationLists;
extern bool gDisplayCPULearning;
extern bool gDisplayCollisionGeometry;
extern bool gDisplayFullPerfInfo;
extern bool gDisplayLodStats;
extern bool gDisplayMemoryUsage;
extern bool gDisplayNames;
extern bool gDisplayPlayerLOD;
extern bool gDisplayStadiumMarkers;
extern bool gDontUpdateDugout;
extern bool gDraw3DCrowd;
extern bool gDraw3DCrowdInPlays;
extern bool gDraw3DCrowdStatistics;
extern bool gDrawBallPath;
extern bool gDrawCameraMen;
extern bool gDrawCatchTagNets;
extern bool gDrawDMABufferInfo;
extern bool gDrawFPSCounter;
extern bool gDrawField;
extern bool gDrawFlashes;
extern bool gDrawFocusRoleFuturePos;
extern bool gDrawFocusRoleLookAtInfo;
extern bool gDrawFog;
extern bool gDrawFrameRateGraph;
extern bool gDrawGameStatus;
extern bool gDrawNet;
extern bool gDrawPRSUmpires;
extern bool gDrawParticles;
extern bool gDrawPiPWindows;
extern bool gDrawPitchTypeSelection;
extern bool gDrawPlayers;
extern bool gDrawRain;
extern bool gDrawSelectedFielderIndicator;
extern bool gDrawSky;
extern bool gDrawSoftBatterShadow;
extern bool gDrawStadium;
extern bool gDrawVariableStrikeZone;
extern bool gDrawXboxSafeZone;
extern int gDroppedCatches;
extern bool gDropHitBallActive;
extern bool gDumpGameLogs;
extern bool gDynamicVsync;
extern int gDynamicVsyncCutoff;
extern int gEasyCatches;
extern int gEjectTeamManager;
extern bool gEnableFieldZoneLines;
extern bool gEnablePerPlayerDebugText;
extern bool gEnableStadiumMemoryQuota;
extern int gEventToSearchFor;
extern int gExtremeCatches;
extern bool gExtremityTagging;
extern int gFastForwardMaxInning;
extern bool gFastOverlayTest;
extern float gFlashIntensity;
extern bool gForceBindPoseAll;
extern bool gForceBindPoseBody;
extern bool gForceBindPoseFace;
extern bool gForceBindPoseHands;
extern bool gForceCooperstownBodyType;
extern bool gForceLongSleeves;
extern int gForcePMGScore;
extern int gForceRunnerLeadoffLength;
extern bool gForceThrowErrorBias;
extern bool gForceThrowErrorSeverity;
extern bool gForceVSyncOff;
extern int gForcedOffensiveStrategy;
extern int gGameIntensity;
extern bool gGoalDebugOptionOne;
extern bool gGoalDebugOptionTwo;
extern float gGoalOptionFive;
extern float gGoalOptionFour;
extern float gGoalOptionOne;
extern float gGoalOptionThree;
extern float gGoalOptionTwo;
extern int gHardCatches;
extern int gHeadFace2004Styles[kHighestHead + 1];
extern int gHeadSkinTones[kHighestHead + 1];
extern int gHide2DCrowd;
extern bool gHideBatter;
extern int gHittableRegions[9];
extern int gIntentionalMisses;
extern int gIntentionalTips;
extern int gIrradianceBlock;
extern bool gJamesOptimizationTest;
extern cLineupSnapshot gLastPlaySnapshot;
extern int gMediumCatches;
extern cScriptManager* gMenuScriptManager;
extern bool gMissNextBall;
extern const char* gOffensiveStrategyNames[8];
extern bool gOnlyPosedCollisionGeometry;
extern bool gOrbitCamera;
extern bool gOverRideCameraSelection;
extern bool gOverRideGameIntensity;
extern float gOverallPitchSpeedMod;
extern bool gOverride3DCrowdFrame;
extern bool gOverrideBoneScaling;
extern bool gOverrideHatDecision;
extern bool gOverridePitchAttributes;
extern bool gOverrideRightFielderUniform;
extern float gPAStreamGreedy;
extern bool gPBCursorsVisible;
extern bool gPBMetersVisible;
extern float gPBPStreamGreedy;
extern float gPitchAttributes;
extern const char* gPitchRegionNames[11];
extern float gPitchSpeed;
extern COORD2 gPitchTarget;
extern float gPitchTuningIncrement;
extern int gPlayerLODMax;
extern bool gPoseToGlobalFirst;
extern eRainPattern gRainPattern;
extern int gReduceStreamBufferSize;
extern bool gReloadCurrentPlayOnRestart;
extern int gReplayActive;
extern cTimelineSamples* gReplaySamples;
extern int gRoutineCatches;
extern bool gScriptDemoLoopOn;
extern bool gShowCatchStats;
extern bool gShowClipBox;
extern bool gShowDefensiveStrategy;
extern bool gShowDirtOnUniform;
extern bool gShowGPUTimer;
extern bool gStadiumViewer;
extern bool gTaggingVisualizeOn;
extern int gTeamUniformChanged;
extern int gTeamUniformForced;
extern int gTeamUniformNum;
extern int gTeamUniformTicks;
extern int gThrowErrorBias;
extern int gThrowErrorSeverity;
extern bool gTipNextBall;
extern int gUnintentionalMisses;
extern bool gUseAutoReplayTransitions;
extern bool gUseHomeDugout;
extern bool gUseJumbotron;
extern bool gUseSuperCheapField;
extern int gVariationNumberToPlay;
extern bool gWearingHat;
extern const char* kAnimationListNames[4];
extern const char* kAttributeNames[15];
extern const char* kAwayAttributeNames[15];
extern const COORD3 kBrightestIrradiance;
extern const char* kControllerNames[5];
extern int kControllers[5];
extern const char* kCrowdAnimationNames[5];
extern int kCrowdAnimations[5];
extern const char* kCrowdLevelNames[4];
extern const char* kEjectedManagerNames[3];
extern const char* kErrorDirectionNames[12];
extern int kErrorDirections[12];
extern int kErrorSeverities[4];
extern const char* kErrorSeverityNames[4];
extern const char* kEventBaseNames[5];
extern int kEventBases[5];
extern const char* kEventRoleNames[23];
extern int kEventRoles[23];
extern const char* kFastForwardNames[3];
extern int kFastForwardSteps[3];
extern const char* kFieldingModeNames[4];
extern int kFieldingModes[4];
extern const char* kGameEventNames[199];
extern int kGameEvents[199];
extern const COORD2 kHighestPitchTarget;
extern const char* kHomeAttributeNames[15];
extern const char* kInvalidToChangeRunners;
extern const char* kLeagueNames[4];
extern const COORD2 kLowestPitchTarget;
extern const COORD3 kMostOutsBallsStrikes;
extern const char* kOKToChangeRunners;
extern int kOffensiveStrategies[8];
extern const int kPitchRegions[11];
extern const int kPitchTypes[16];
extern int kPitcherStuff[3];
extern const char* kPitcherStuffNames[3];
extern const char* kPlaySideNames[3];
extern int kPlaySides[3];
extern const char* kScriptEventNames[3];
extern int kScriptEvents[3];
extern const char* kScriptTypeNames[174];
extern int kScriptTypes[174];
extern const char* kSkillNames[4];
extern const char* kTuningNames[89];

extern int lbl_8061EDC0;
extern bool lbl_8061FE90; // whether flat pictures are left out
extern bool lbl_8061FE94; // whether lines are left out

// Starts the instant replay, or ends it.
void ToggleRealReplay()
{
    cSceneReplay* replay = gFirstGameLoop->GetScene(0)->mReplay;
    replay->SetActive(replay->IsActive() == 1 ? 0 : 1);
    HideDebugMenu();
}

// Starts or ends the replay that the debug replay controls step through.
void ToggleReplay()
{
    gReplayActive = gReplayActive == 1 ? 0 : 1;
    HideDebugMenu();
}

// Plays the game again from the start.
void RestartFromDebugMenu()
{
    cGameLoop* loop = gFirstGameLoop;
    loop->mExitCode = 3;
    lbl_8061B998->Hide();
    loop->mPaused = 0;
    EnableControllerRumble();
}

// Ends the game.
void QuitFromDebugMenu()
{
    cGameLoop* loop = gFirstGameLoop;
    loop->mExitCode = 1;
    lbl_8061B998->Hide();
    loop->mPaused = 0;
    EnableControllerRumble();
}

// Takes the menu away and lets the game go on.
void CloseDebugMenu()
{
    HideDebugMenu();
}

// Measures again how much memory is free.
void UpdateMemoryNumbers()
{
    UpdateHeapFreeSpaceSamples();
}

// Goes to the camera that is flown by hand, or back from it.
void ToggleDebugCamera()
{
    lbl_8061EDC0 = 0;
    cTPScene* scene = gFirstGameLoop->GetScene(0);
    int on = scene->GetLayerCamera(1)->mDebugCameraOn == 1 ? 0 : 1;
    scene->GetLayerCamera(1)->mAssignmentsCameraOn = 0;
    scene->GetLayerCamera(1)->mDebugCameraOn = on;
    CloseDebugMenu();
}

// Remembers where the debug camera is, as the place to the left.
void SaveDebugCameraLeft()
{
    cCameraView* view = gFirstGameLoop->GetScene(0)->GetLayerCamera(1)->mDebugView;
    if (view) {
        gDebugCameraLeft.mTunables = *(cDebugCameraManual*)view->GetTunables();
        gDebugCameraLeft.mProjectionScale = view->GetProjectionScale();
        gDebugCameraLeftSaved = 1;
        gDebugCameraShown = 1;
    }
}

// Remembers where the debug camera is, as the place in the middle.
void SaveDebugCameraCenter()
{
    cCameraView* view = gFirstGameLoop->GetScene(0)->GetLayerCamera(1)->mDebugView;
    if (view) {
        gDebugCameraCenter.mTunables = *(cDebugCameraManual*)view->GetTunables();
        gDebugCameraCenter.mProjectionScale = view->GetProjectionScale();
        gDebugCameraCenterSaved = 1;
        gDebugCameraShown = 2;
    }
}

// Remembers where the debug camera is, as the place to the right.
void SaveDebugCameraRight()
{
    cCameraView* view = gFirstGameLoop->GetScene(0)->GetLayerCamera(1)->mDebugView;
    if (view) {
        gDebugCameraRight.mTunables = *(cDebugCameraManual*)view->GetTunables();
        gDebugCameraRight.mProjectionScale = view->GetProjectionScale();
        gDebugCameraRightSaved = 1;
        gDebugCameraShown = 3;
    }
}

// Leaves out everything that would be in the way of a picture taken with the debug camera.
void HideForDebugCamera()
{
    gDrawDebugText = false;
    lbl_8061FE94 = true;
    gDrawPiPWindows = false;
    gDrawNet = false;
    lbl_8061FE90 = true;
    gAnimateTextures = false;
    gPBCursorsVisible = false;
    gDrawRain = false;
}

// Puts the debug camera back at the place to the left.
void LoadDebugCameraLeft()
{
    cCameraView* view = gFirstGameLoop->GetScene(0)->GetLayerCamera(1)->mDebugView;
    if (view && gDebugCameraLeftSaved) {
        cDebugCameraManual* tunables = (cDebugCameraManual*)view->GetTunables();
        *tunables = gDebugCameraLeft.mTunables;
        view->SetTunables(tunables, true, 0);
        view->SetProjectionScale(gDebugCameraLeft.mProjectionScale);
        HideForDebugCamera();
        gDebugCameraShown = 1;
    }
}

// Puts the debug camera back at the place in the middle.
void LoadDebugCameraCenter()
{
    cCameraView* view = gFirstGameLoop->GetScene(0)->GetLayerCamera(1)->mDebugView;
    if (view && gDebugCameraCenterSaved) {
        cDebugCameraManual* tunables = (cDebugCameraManual*)view->GetTunables();
        *tunables = gDebugCameraCenter.mTunables;
        view->SetTunables(tunables, true, 0);
        view->SetProjectionScale(gDebugCameraCenter.mProjectionScale);
        HideForDebugCamera();
        gDebugCameraShown = 2;
    }
}

// Puts the debug camera back at the place to the right.
void LoadDebugCameraRight()
{
    cCameraView* view = gFirstGameLoop->GetScene(0)->GetLayerCamera(1)->mDebugView;
    if (view && gDebugCameraRightSaved) {
        cDebugCameraManual* tunables = (cDebugCameraManual*)view->GetTunables();
        *tunables = gDebugCameraRight.mTunables;
        view->SetTunables(tunables, true, 0);
        view->SetProjectionScale(gDebugCameraRight.mProjectionScale);
        HideForDebugCamera();
        gDebugCameraShown = 3;
    }
}

// Goes to the camera of the menu's line AssignmentsCamera, or back from it.
void ToggleAssignmentsCamera()
{
    lbl_8061EDC0 = 0;
    cTPScene* scene = gFirstGameLoop->GetScene(0);
    int on = scene->GetLayerCamera(1)->mAssignmentsCameraOn;
    on = on == 1 ? 0 : 1;
    scene->GetLayerCamera(1)->mDebugCameraOn = 0;
    scene->GetLayerCamera(1)->mAssignmentsCameraOn = on;
    gDrawFPSCounter = !on;
    CloseDebugMenu();
}

// Shows the name of the camera that is used, or no longer.
void ToggleCameraName()
{
    cTPScene* scene = gFirstGameLoop->GetScene(0);
    scene->GetLayerCamera(1)->mShowName = scene->GetLayerCamera(1)->mShowName == 1 ? 0 : 1;
    CloseDebugMenu();
}

// Goes back to the game's own camera.
void UseGameCamera()
{
    lbl_8061EDC0 = 0;
    cTPScene* scene = gFirstGameLoop->GetScene(0);
    scene->GetLayerCamera(1)->mAssignmentsCameraOn = 0;
    scene->GetLayerCamera(1)->mDebugCameraOn = 0;
    CloseDebugMenu();
}

// Lays out the page.
cControllersPage::cControllersPage(cMenuPages* parent)
    : cMenuPages(parent),
      mHomeTeam("Home Team", kControllerNames, kControllers, 5, -1),
      mAwayTeam("Away Team", kControllerNames, kControllers, 5, -1),
      mAlwaysPlay("Always Play", kPlaySideNames, kPlaySides, 3, -1)
{
    AddItem(&mHomeTeam);
    AddItem(&mAwayTeam);
    AddItem(&mAlwaysPlay);
    if (gFirstGameLoop->Count() == 1) {
        mHomeTeam.CopyLabel("Home Team");
        mAwayTeam.CopyLabel("Away Team");
    } else {
        mHomeTeam.CopyLabel("Left Team");
        mAwayTeam.CopyLabel("Right Team");
    }
}

// Shows who plays now. With two games side by side a team is the one of a game's user.
void cControllersPage::Enter()
{
    cMenuPages::Enter();
    cTPScene* scene = gFirstGameLoop->GetScene(0);
    if (gFirstGameLoop->Count() == 1) {
        int home = scene->mBackend->mSettings->GetController(TEAM_HOME);
        int away = scene->mBackend->mSettings->GetController(TEAM_AWAY);
        mHomeTeam.SetValue(home);
        mAwayTeam.SetValue(away);
        mAlwaysPlay.SetValue(gAlwaysPlaySide);
    } else {
        int left = scene->mBackend->mSettings->GetController(TEAM_AWAY);
        int right = gFirstGameLoop->GetScene(1)->mBackend->mSettings->GetController(TEAM_AWAY);
        mHomeTeam.SetValue(left);
        mAwayTeam.SetValue(right);
    }
}

// Has the teams played as chosen, from the start of a play.
void cControllersPage::Leave()
{
    cTPScene* scene = gFirstGameLoop->GetScene(0);
    if (gFirstGameLoop->Count() == 1) {
        int home = mHomeTeam.GetValue();
        int away = mAwayTeam.GetValue();
        scene->mBackend->mSettings->SetController(TEAM_HOME, home);
        scene->mBackend->mSettings->SetController(TEAM_AWAY, away);
        gAlwaysPlaySide = mAlwaysPlay.GetValue();
    } else {
        cTPScene* other = gFirstGameLoop->GetScene(1);
        int left = mHomeTeam.GetValue();
        int right = mAwayTeam.GetValue();
        scene->mBackend->mSettings->SetController(TEAM_HOME, -1);
        scene->mBackend->mSettings->SetController(TEAM_AWAY, left);
        other->mBackend->mSettings->SetController(TEAM_HOME, -1);
        other->mBackend->mSettings->SetController(TEAM_AWAY, right);
        other->CopyControllerSlots(0);
    }
    scene->CopyControllerSlots(1);
    scene->SetUpPlayAgain();
}

// Takes a button. Passes over the choices that cannot be, and goes back if there is no other.
void cControllersPage::HandleButton(int button)
{
    int oldHome = mHomeTeam.GetValue();
    int oldAway = mAwayTeam.GetValue();
    cMenuPages::HandleButton(button);
    int home = mHomeTeam.GetValue();
    int away = mAwayTeam.GetValue();
    int tries = 0;
    while (!AreControllersFree(home, away)) {
        if (++tries > 4) {
            mHomeTeam.SetValue(oldHome);
            mAwayTeam.SetValue(oldAway);
            break;
        }
        cMenuPages::HandleButton(button);
        home = mHomeTeam.GetValue();
        away = mAwayTeam.GetValue();
    }
    cTPScene* scene = gFirstGameLoop->GetScene(0);
    if (gFirstGameLoop->Count() == 1) {
        int homeController = mHomeTeam.GetValue();
        int awayController = mAwayTeam.GetValue();
        scene->mBackend->mSettings->SetController(TEAM_HOME, homeController);
        scene->mBackend->mSettings->SetController(TEAM_AWAY, awayController);
    } else {
        cTPScene* other = gFirstGameLoop->GetScene(1);
        int left = mHomeTeam.GetValue();
        int right = mAwayTeam.GetValue();
        scene->mBackend->mSettings->SetController(TEAM_HOME, -1);
        scene->mBackend->mSettings->SetController(TEAM_AWAY, left);
        other->mBackend->mSettings->SetController(TEAM_HOME, -1);
        other->mBackend->mSettings->SetController(TEAM_AWAY, right);
    }
}

// Draws the page.
void cControllersPage::Update()
{
    cMenuPages::Update();
}

// Two teams cannot be played with the same controller.
int cControllersPage::AreControllersFree(int home, int away)
{
    int free = 1;
    if ((home == away && away != -1) || (!CheckControllerAvailable(home, 1) && home != -1)
        || (!CheckControllerAvailable(away, 1) && away != -1))
        free = 0;
    return free;
}

// Deletes the lines.
void cBatterInterfacePage::DeleteLines()
{
    for (int i = 0; i < mLineCount; i++) {
        delete mLines[i].mItem;
        mLines[i].mItem = 0;
    }
    mLineCount = 0;
    mItemCount = 0;
}

// The lines are the page's own.
cBatterInterfacePage::~cBatterInterfacePage()
{
    DeleteLines();
}

// Opens the page without the lines of the last time.
void cBatterInterfacePage::Enter()
{
    DeleteLines();
    if (mLineCount == 0) {
        char name[24];
        for (int i = 0; i < MAX_LINES; i++)
            sprintf(name, "BatterInterface%d", i);
    }
    cMenuPages::Enter();
}

// Takes a button. Choosing a line only measures its name, and nothing uses the length.
void cBatterInterfacePage::HandleButton(int button)
{
    if (button == MENU_SELECT && mCurrent >= 0 && mCurrent < MAX_LINES) {
        int length = strlen(mLines[mCurrent].mName);
    }
    cMenuPages::HandleButton(button);
}

// Deletes the lines.
void cBatterInterfacePage2::DeleteLines()
{
    for (int i = 0; i < mLineCount; i++) {
        delete mLines[i].mItem;
        mLines[i].mItem = 0;
    }
    mLineCount = 0;
    mItemCount = 0;
}

// The lines are the page's own.
cBatterInterfacePage2::~cBatterInterfacePage2()
{
    DeleteLines();
}

// Opens the page without the lines of the last time.
void cBatterInterfacePage2::Enter()
{
    DeleteLines();
    if (mLineCount == 0) {
        char name[24];
        for (int i = 0; i < MAX_LINES; i++)
            sprintf(name, "BatterInterface%d", i);
    }
    cMenuPages::Enter();
}

// Takes a button. Choosing a line only measures its name, and nothing uses the length.
void cBatterInterfacePage2::HandleButton(int button)
{
    if (button == MENU_SELECT && mCurrent >= 0 && mCurrent < MAX_LINES) {
        int length = strlen(mLines[mCurrent].mName);
    }
    cMenuPages::HandleButton(button);
}

// The page does nothing itself.
void cBatterInterfacesPage::HandleButton(int button)
{
    cMenuPages::HandleButton(button);
}

// Goes back to the first line.
void cBatterInterfacesPage::Enter()
{
    cMenuPages::Enter();
}

// Nothing has to be done when the page is left.
void cBatterInterfacesPage::Leave()
{
}

// Sets the game up for trying what a fielder does with the action stick: every ball is hit to the
// same place, the fielders miss it, and the timer does not end the play.
void SetActionStickOptions(bool on)
{
    gDisableEndPlayTimer = on;
    gAlwaysMissHitBall = on;
    gDebugHitActive = on;
    gLeftRightAngleToHit = 45.0f;
    gUpDownAngleToHit = 25.0f;
    gVelocityMPHToHit = 90.0f;
    gDrawDebugText = !on;
    lbl_8061FE94 = on;
    cGameSettings* settings = gFirstGameLoop->GetScene(0)->mBackend->mSettings;
    if (on == true)
        settings->mUnk128 = 1;
    else
        settings->mUnk128 = 0;
}

// Goes to a view of the ballpark without players or lettering, or back from it.
void ToggleStadiumViewer()
{
    gStadiumViewer = !gStadiumViewer;
    if (gStadiumViewer) {
        gFirstGameLoop->mPaused = 0;
        EnableControllerRumble();
    } else {
        gFirstGameLoop->mPaused = 1;
        fn_802D7ADC();
    }
    gDrawDebugText = !gStadiumViewer;
    lbl_8061FE94 = gStadiumViewer;
    gDrawCameraMen = !gStadiumViewer;
    gDrawPlayers = !gStadiumViewer;
    gDrawPitchTypeSelection = !gStadiumViewer;
    ToggleDebugCamera();
}

// Sets the game up for trying the action stick.
void TurnActionStickOptionsOn()
{
    SetActionStickOptions(true);
}

// Sets the game back.
void TurnActionStickOptionsOff()
{
    SetActionStickOptions(false);
}

// Lays out the page.
cFielderDebugPage::cFielderDebugPage(cMenuPages* parent)
    : cMenuPages(parent),
      mEnablePerPlayerDebugText("EnablePerPlayerDebugText", false),
      mActionStickOptionsON("- ActionStick Options ON -", TurnActionStickOptionsOn),
      mActionStickOptionsOFF("- ActionStick Options OFF -", TurnActionStickOptionsOff),
      mDisplayPlayerNames("Display Player Names", false),
      mDisplayAnimationLists("Display Animation Lists", kAnimationListNames, 4, 0),
      mDisplayRunnerDebug("Display Runner Debug", false),
      mGoalTuningOptions("Goal Tuning Options", &mGoalTuningPage),
      mGoalTuningPage(this),
      mGoalDebugOptionOne("Goal Debug Option One", false),
      mGoalDebugOptionTwo("Goal Debug Option Two", false)
{
    AddItem(&mEnablePerPlayerDebugText);
    AddItem(&mActionStickOptionsON);
    AddItem(&mActionStickOptionsOFF);
    AddItem(&mDisplayPlayerNames);
    AddItem(&mDisplayAnimationLists);
    AddItem(&mDisplayRunnerDebug);
    AddItem(&mGoalTuningOptions);
    AddItem(&mGoalDebugOptionOne);
    AddItem(&mGoalDebugOptionTwo);
    mCurrent = 0;
}

// Takes a button and hands the values on to the game.
void cFielderDebugPage::HandleButton(int button)
{
    cMenuPages::HandleButton(button);
    gEnablePerPlayerDebugText = mEnablePerPlayerDebugText.GetValue();
    gDisplayAnimationLists = mDisplayAnimationLists.GetValue();
    gDisplayNames = mDisplayPlayerNames.GetValue();
    gGoalDebugOptionOne = mGoalDebugOptionOne.GetValue();
    gGoalDebugOptionTwo = mGoalDebugOptionTwo.GetValue();
}

// Opens the page with the game's values. The line for the runners has none.
void cFielderDebugPage::Enter()
{
    mEnablePerPlayerDebugText.SetValue(gEnablePerPlayerDebugText);
    mDisplayPlayerNames.SetValue(gDisplayNames);
    mDisplayAnimationLists.SetValue(gDisplayAnimationLists);
    mGoalDebugOptionOne.SetValue(gGoalDebugOptionOne);
    mGoalDebugOptionTwo.SetValue(gGoalDebugOptionTwo);
    cMenuPages::Enter();
}

// Nothing has to be done when the page is left.
void cFielderDebugPage::Leave()
{
}

// Lays out the page.
cDebugAudioPage::cDebugAudioPage(cMenuPages* parent)
    : cMenuPages(parent),
      mShowTimerTicks("Show Timer Ticks", false),
      mCrowdAttendanceLevel("Crowd Attendance Level", kCrowdLevelNames, 4, 0),
      mEnableCrowd("Enable Crowd", true),
      mEnablePBP("Enable PBP", true),
      mEnablePA("Enable PA", true),
      mEnableUMP("Enable UMP", true),
      mEnableHeckles("Enable Heckles", true),
      mEnableVendors("Enable Vendors", true),
      mEnableChatters("Enable Chatters", true),
      mEnableChants("Enable Chants", true),
      mEnableBroadcastMusic("Enable Broadcast Music", true),
      mEnableRally("Enable Rally", true),
      mEnableBatterDitty("Enable Batter Ditty", true),
      mEnableHomerunSFX("Enable Homerun SFX", true),
      mEnableStadiumSFX("Enable Stadium SFX", true),
      mEnableFieldZoneLines("Enable Field Zone Lines", false),
      mDisableChantReduction("Disable Chant Reduction", true),
      mDisableHeckleReduction("Disable Heckle Reduction", true),
      mPBPStreamGreedy("PBP Stream Greedy", 0.33f, 0.01f, 0.0f, 1.0f),
      mPAStreamGreedy("PA Stream Greedy", 0.33f, 0.01f, 0.0f, 1.0f),
      mReduceStreamBufferSize("Reduce Stream Buffer Size", 0, 1, 0, 512)
{
    AddItem(&mShowTimerTicks);
    AddItem(&mCrowdAttendanceLevel);
    AddItem(&mEnableCrowd);
    AddItem(&mEnablePBP);
    AddItem(&mEnablePA);
    AddItem(&mEnableUMP);
    AddItem(&mEnableHeckles);
    AddItem(&mEnableVendors);
    AddItem(&mEnableChatters);
    AddItem(&mEnableChants);
    AddItem(&mEnableBroadcastMusic);
    AddItem(&mEnableRally);
    AddItem(&mEnableBatterDitty);
    AddItem(&mEnableHomerunSFX);
    AddItem(&mEnableStadiumSFX);
    AddItem(&mEnableFieldZoneLines);
    AddItem(&mDisableChantReduction);
    AddItem(&mDisableHeckleReduction);
    AddItem(&mPBPStreamGreedy);
    AddItem(&mPAStreamGreedy);
    AddItem(&mReduceStreamBufferSize);
    gEnableFieldZoneLines = false;
}

// Takes a button and hands the values on to the game.
void cDebugAudioPage::HandleButton(int button)
{
    cMenuPages::HandleButton(button);
    gShowTimerTicks = mShowTimerTicks.GetValue();
    gCrowdAttendanceLevel = mCrowdAttendanceLevel.GetValue();
    gEnableCrowd = mEnableCrowd.GetValue();
    gStreamEnabled[STREAM_PBP_SPEECH] = mEnablePBP.GetValue();
    gStreamEnabled[STREAM_PA_SPEECH] = mEnablePA.GetValue();
    gEnableUmp = mEnableUMP.GetValue();
    gEnableHeckles = mEnableHeckles.GetValue();
    gEnableVendors = mEnableVendors.GetValue();
    gStreamEnabled[STREAM_PLAYER_CHATTER] = mEnableChatters.GetValue();
    gStreamEnabled[STREAM_CHANTS] = mEnableChants.GetValue();
    gStreamEnabled[STREAM_BROADCAST_MUSIC] = mEnableBroadcastMusic.GetValue();
    gStreamEnabled[STREAM_RALLY] = mEnableRally.GetValue();
    gEnableBatterDitty = mEnableBatterDitty.GetValue();
    gStreamEnabled[STREAM_HOMERUN_SFX] = mEnableHomerunSFX.GetValue();
    gStreamEnabled[STREAM_STADIUM_SPEC_SFX] = mEnableStadiumSFX.GetValue();
    gEnableFieldZoneLines = mEnableFieldZoneLines.GetValue();
    gRollChants = mDisableChantReduction.GetValue();
    gRollHeckles = mDisableHeckleReduction.GetValue();
    gPBPStreamGreedy = mPBPStreamGreedy.GetValue();
    gPAStreamGreedy = mPAStreamGreedy.GetValue();
    gReduceStreamBufferSize = mReduceStreamBufferSize.GetValue();
}

// Opens the page with the game's values, but for the size of the crowd: that line keeps what it
// had.
void cDebugAudioPage::Enter()
{
    mShowTimerTicks.SetValue(gShowTimerTicks);
    mEnablePBP.SetValue(gStreamEnabled[STREAM_PBP_SPEECH]);
    mEnableCrowd.SetValue(gEnableCrowd);
    mEnablePA.SetValue(gStreamEnabled[STREAM_PA_SPEECH]);
    mEnableUMP.SetValue(gEnableUmp);
    mEnableHeckles.SetValue(gEnableHeckles);
    mEnableVendors.SetValue(gEnableVendors);
    mEnableChatters.SetValue(gStreamEnabled[STREAM_PLAYER_CHATTER]);
    mEnableChants.SetValue(gStreamEnabled[STREAM_CHANTS]);
    mEnableBroadcastMusic.SetValue(gStreamEnabled[STREAM_BROADCAST_MUSIC]);
    mEnableRally.SetValue(gStreamEnabled[STREAM_RALLY]);
    mEnableBatterDitty.SetValue(gEnableBatterDitty);
    mEnableHomerunSFX.SetValue(gStreamEnabled[STREAM_HOMERUN_SFX]);
    mEnableStadiumSFX.SetValue(gStreamEnabled[STREAM_STADIUM_SPEC_SFX]);
    mEnableFieldZoneLines.SetValue(gEnableFieldZoneLines);
    mDisableChantReduction.SetValue(gRollChants);
    mDisableHeckleReduction.SetValue(gRollHeckles);
    mPBPStreamGreedy.SetValue(gPBPStreamGreedy);
    mPAStreamGreedy.SetValue(gPAStreamGreedy);
    mReduceStreamBufferSize.SetValue(gReduceStreamBufferSize);
    cMenuPages::Enter();
}

// Has the crowd and the commentary go by what was chosen.
void cDebugAudioPage::Leave()
{
    CrowdSounds::Get()->SetCrowdLevel(gCrowdAttendanceLevel);
    CrowdSounds::Get()->UpdateEnabled();
    StreamPlayer::Get()->SetGreedy(STREAM_PBP_SPEECH, gPBPStreamGreedy);
    StreamPlayer::Get()->SetGreedy(STREAM_PA_SPEECH, gPAStreamGreedy);
}

// Lays out the page.
cGoalTuningPage::cGoalTuningPage(cMenuPages* parent)
    : cMenuPages(parent),
      mOptionOne("Option One", &gGoalOptionOne, gGoalOptionOne, 0.1f, 0.0f, 100.0f),
      mOptionTwo("Option Two", &gGoalOptionTwo, gGoalOptionTwo, 0.1f, 0.0f, 100.0f),
      mOptionThree("Option Three", &gGoalOptionThree, gGoalOptionThree, 0.1f, 0.0f, 100.0f),
      mOptionFour("Option Four", &gGoalOptionFour, gGoalOptionFour, 0.1f, 0.0f, 100.0f),
      mOptionFive("Option Five", &gGoalOptionFive, gGoalOptionFive, 0.1f, 0.0f, 100.0f)
{
    AddItem(&mOptionOne);
    AddItem(&mOptionTwo);
    AddItem(&mOptionThree);
    AddItem(&mOptionFour);
    AddItem(&mOptionFive);
    mCurrent = 0;
}

// The lines work on the game themselves.
void cGoalTuningPage::HandleButton(int button)
{
    cMenuPages::HandleButton(button);
}

// Goes back to the first line.
void cGoalTuningPage::Enter()
{
    cMenuPages::Enter();
}

// Nothing has to be done when the page is left.
void cGoalTuningPage::Leave()
{
}

// Lays out the page.
cLeagueTuningPage::cLeagueTuningPage(cMenuPages* parent)
    : cMenuPages(parent),
      mAttributeBoostOn("Attribute Boost On", false),
      mDisplayInFrontEnd("Display In FrontEnd", false),
      mTitle("--- AA Attribute Boost ---"),
      mSeparator("--- ------ ---")
{
    AddItem(&mTitle);
    AddItem(&mAttributeBoostOn);
    AddItem(&mSeparator);
    for (int i = 0; i < NUM_ATTRS; i++) {
        mAttributes[i] = new (0) cMenuInt(kAttributeNames[i], 60, 1, 0, 100);
        AddItem(mAttributes[i]);
    }
}

// The lines for the ratings are the page's own.
cLeagueTuningPage::~cLeagueTuningPage()
{
    for (int i = 0; i < NUM_ATTRS; i++)
        DELETE_AND_CLEAR(mAttributes[i]);
}

// Shows what is added in the league that is played in.
void cLeagueTuningPage::Enter()
{
    cMenuPages::Enter();
    mAttributeBoostOn.SetValue(gAttributeBoost.mActive);
    mDisplayInFrontEnd.SetValue(gAttributeBoost.cAttributeModifier::IsOn());
    mTitle.SetLabel(kLeagueNames[gAttributeBoost.mLevel]);
    ReadAttributes();
}

// Works out every player's ratings again.
void cLeagueTuningPage::Leave()
{
    gAttributeBoost.mActive = mAttributeBoostOn.GetValue();
    gAttributeBoost.SetOn(mDisplayInFrontEnd.GetValue());
    cTPScene* scene = gFirstGameLoop->GetScene(0);
    WriteAttributes();
    scene->RefreshRosterPlayers();
}

// Takes a button. The game gets the values when the page is left.
void cLeagueTuningPage::HandleButton(int button)
{
    cMenuPages::HandleButton(button);
}

// Shows what is added to each rating.
void cLeagueTuningPage::ReadAttributes()
{
    for (int i = 0; i < NUM_ATTRS; i++) {
        int value = gAttributeBoost.Get(i);
        mAttributes[i]->SetValue(value);
    }
}

// Hands the numbers on to the game.
void cLeagueTuningPage::WriteAttributes()
{
    for (int i = 0; i < NUM_ATTRS; i++)
        gAttributeBoost.Set(i, mAttributes[i]->GetValue());
    cTPScene* scene = gFirstGameLoop->GetScene(0);
    scene->mUnk700->RefreshRunRates();
    scene->mUnk700->mPitcherAI->RefreshPitcher(0);
    scene->mUnk700->mPitcherAI->RefreshPitcher(1);
}

// Goes back to the first line.
void cPitchTuningPage::Enter()
{
    cMenuPages::Enter();
}

// Nothing has to be done when the page is left.
void cPitchTuningPage::Leave()
{
}

// The lines work on the game themselves.
void cPitchTuningPage::HandleButton(int button)
{
    cMenuPages::HandleButton(button);
}

// Lays out the page.
cAttributeTuningPage::cAttributeTuningPage(cMenuPages* parent)
    : cMenuPages(parent),
      mAttributeOverrideOn("Attribute Override On", false),
      mHomeTitle("--- HOME TEAM ---"),
      mHomeMoodBoost("Manager Argument Mood Boost", 0, 1, -5, 5),
      mAwayTitle("--- AWAY TEAM ---"),
      mAwayMoodBoost("Manager Argument Mood Boost", 0, 1, -5, 5)
{
    AddItem(&mAttributeOverrideOn);
    AddItem(&mHomeTitle);
    AddItem(&mHomeMoodBoost);
    int i;
    for (i = 0; i < NUM_ATTRS; i++) {
        mHomeAttributes[i] = new (0) cMenuInt(kHomeAttributeNames[i], 60, 1, 0, 100);
        AddItem(mHomeAttributes[i]);
    }
    AddItem(&mAwayTitle);
    AddItem(&mAwayMoodBoost);
    for (i = 0; i < NUM_ATTRS; i++) {
        mAwayAttributes[i] = new (0) cMenuInt(kAwayAttributeNames[i], 60, 1, 0, 100);
        AddItem(mAwayAttributes[i]);
    }
    mHomeAttributes[0]->ReplaceLabel("HOME_SET_ALL_VALUES");
    mAwayAttributes[0]->ReplaceLabel("AWAY_SET_ALL_VALUES");
}

// The lines for the ratings are the page's own.
cAttributeTuningPage::~cAttributeTuningPage()
{
    for (int i = 0; i < NUM_ATTRS; i++) {
        DELETE_AND_CLEAR(mHomeAttributes[i]);
        DELETE_AND_CLEAR(mAwayAttributes[i]);
    }
}

// Shows the ratings that the teams would have.
void cAttributeTuningPage::Enter()
{
    cMenuPages::Enter();
    mAttributeOverrideOn.SetValue(gAttributeOverride.mActive);
    ReadAttributes();
}

// Works out every player's ratings again.
void cAttributeTuningPage::Leave()
{
    gAttributeOverride.mActive = mAttributeOverrideOn.GetValue();
    cTPScene* scene = gFirstGameLoop->GetScene(0);
    WriteAttributes();
    scene->RefreshRosterPlayers();
}

// Takes a button. A team's first line sets all its ratings.
void cAttributeTuningPage::HandleButton(int button)
{
    if (mAwayAttributes[0]->GetValue() > 0) {
        for (int i = 0; i < NUM_ATTRS; i++)
            mAwayAttributes[i]->SetValue(mAwayAttributes[0]->GetValue());
    }
    if (mHomeAttributes[0]->GetValue() > 0) {
        for (int i = 0; i < NUM_ATTRS; i++)
            mHomeAttributes[i]->SetValue(mHomeAttributes[0]->GetValue());
    }
    cMenuPages::HandleButton(button);
}

// Shows the ratings of both teams and how far their managers' moods have moved them.
void cAttributeTuningPage::ReadAttributes()
{
    for (int i = 0; i < NUM_ATTRS; i++) {
        int home = gAttributeOverride.Get(i, TEAM_HOME);
        mHomeAttributes[i]->SetValue(home);
        int away = gAttributeOverride.Get(i, TEAM_AWAY);
        mAwayAttributes[i]->SetValue(away);
    }
    cTPScene* scene = gFirstGameLoop->GetScene(0);
    mHomeMoodBoost.SetValue(scene->GetRoster()->GetTeam(TEAM_HOME)->mMoodBoost);
    mAwayMoodBoost.SetValue(scene->GetRoster()->GetTeam(TEAM_AWAY)->mMoodBoost);
}

// Hands the numbers on to the game.
void cAttributeTuningPage::WriteAttributes()
{
    for (int i = 0; i < NUM_ATTRS; i++) {
        gAttributeOverride.Set(i, TEAM_HOME, mHomeAttributes[i]->GetValue());
        gAttributeOverride.Set(i, TEAM_AWAY, mAwayAttributes[i]->GetValue());
    }
    cTPScene* scene = gFirstGameLoop->GetScene(0);
    scene->GetRoster()->GetTeam(TEAM_HOME)->SetMoodBoost(mHomeMoodBoost.GetValue());
    scene->GetRoster()->GetTeam(TEAM_AWAY)->SetMoodBoost(mAwayMoodBoost.GetValue());
    scene->mUnk700->RefreshRunRates();
}

// Lists the level and the settings.
cGameplayTuningPage::cGameplayTuningPage(cMenuPages* parent)
    : cMenuPages(parent),
      mTitle("tuningdefaults.h"),
      mSkill("Skill", kSkillNames, 4, 0)
{
    AddItem(&mTitle);
    AddItem(&mSkill);
    for (int i = 0; i < NUM_TUNINGS; i++) {
        mSettings[i] = new (0) cMenuInt(kTuningNames[i], 0, 1, 0, 100);
        AddItem(mSettings[i]);
    }
}

// The settings' lines are the page's own.
cGameplayTuningPage::~cGameplayTuningPage()
{
    for (int i = 0; i < NUM_TUNINGS; i++)
        delete mSettings[i];
}

// Starts at the level the user plays at.
void cGameplayTuningPage::Enter()
{
    mSkill.SetValue(GetDifficulty());
    ReadSettings();
    cMenuPages::Enter();
}

// Hands the settings on to the game.
void cGameplayTuningPage::Leave()
{
    WriteSettings();
    GetSettings()->Unk80087B10();
    gFirstGameLoop->GetScene(0)->mUnk700->RefreshRunRates();
}

// The settings of the game that is played.
cGameSettings* cGameplayTuningPage::GetSettings() const
{
    return gFirstGameLoop->GetScene(0)->mBackend->mSettings;
}

// Shows the settings of the level that is chosen.
void cGameplayTuningPage::ReadSettings()
{
    int side = GetUserSide();
    cGameSettings* settings = GetSettings();
    settings->SetTuningDifficulty(mSkill.GetChoice());
    for (int i = 0; i < NUM_TUNINGS; i++)
        mSettings[i]->SetValue(settings->GetTuning(i, side, 1));
}

// Stores the settings for the level that is chosen.
void cGameplayTuningPage::WriteSettings()
{
    int side = GetUserSide();
    cGameSettings* settings = GetSettings();
    settings->SetTuningDifficulty(mSkill.GetChoice());
    for (int i = 0; i < NUM_TUNINGS; i++)
        settings->SetTuning(i, mSettings[i]->GetValue(), side, 1);
}

// The team of whoever has the menu, the visitors if it is not the home team.
int cGameplayTuningPage::GetUserSide() const
{
    if (GetSettings()->GetController(TEAM_HOME) == lbl_80620418)
        return TEAM_HOME;
    return TEAM_AWAY;
}

// The level that team plays at.
int cGameplayTuningPage::GetDifficulty() const
{
    int side = GetUserSide();
    return GetSettings()->GetDifficulty(side);
}

// Takes a button. Choosing another level shows its settings.
void cGameplayTuningPage::HandleButton(int button)
{
    int skill = mSkill.GetChoice();
    cMenuPages::HandleButton(button);
    if (skill != mSkill.GetChoice()) {
        WriteSettings();
        ReadSettings();
    }
}

// One line for each pool, filled in when the page is opened.
cHeapUsagePage::cHeapUsagePage(cMenuPages* parent)
    : cMenuPages(parent),
      mFrontendPool(""),
      mDatabasePool(""),
      mBlank("")
{
    AddItem(&mFrontendPool);
    AddItem(&mDatabasePool);
    AddItem(&mBlank);
}

// Shows the size of each pool, what is left of it, and how full it is.
void cHeapUsagePage::Enter()
{
    cResourceMemoryPools* pools = GetResourceMemoryPools();
    const char* names[3] = {"Frontend", "Database", "Apt"};
    cMenuLabel* lines[2] = {&mFrontendPool, &mDatabasePool};
    for (int i = 0; i < 2; i++) {
        float capacity = pools->GetCapacity(i) * 0.001f;
        float unused = pools->GetUnusedBytes(i) * 0.001f;
        float used = (1.0f - unused / capacity) * 100.0f;
        char text[100];
        sprintf(text, "%s: %d  %d  %d%%", names[i], (int)capacity, (int)unused, (int)used);
        lines[i]->CopyLabel(text);
    }
    cMenuPages::Enter();
}

// Nothing to hand on.
void cHeapUsagePage::Leave()
{
}

// Lays out the page.
cMiscPage::cMiscPage(cMenuPages* parent)
    : cMenuPages(parent),
      mDontUpdateDugout("DontUpdateDugout", &gDontUpdateDugout, false),
      mDisplayFullPerfInfo("DisplayFullPerfInfo", &gDisplayFullPerfInfo, gDisplayFullPerfInfo),
      mDisableEndPlayTimer("Disable EndPlayTimer", &gDisableEndPlayTimer, gDisableEndPlayTimer),
      mDisableNewUserControlLocomotion("Disable New User Control Locomotion",
                                       &gDisableNewUserControlLocomotion,
                                       gDisableNewUserControlLocomotion),
      mDisablePlayerCollisionVolumes("Disable Player Collision Volumes",
                                     &gDisablePlayerCollisionVolumes, false),
      mDumpGameLogs("Dump Game Logs", &gDumpGameLogs, gDumpGameLogs),
      mAllTaggingOn("All Tagging On", &gAllTaggingOn, gAllTaggingOn),
      mTaggingVisualizeOn("Tagging Visualize On", &gTaggingVisualizeOn, gTaggingVisualizeOn),
      mBodyToBodyTagging("Body to Body Tagging", &gBodyToBodyTagging, gBodyToBodyTagging),
      mBallToRunnerTagging("Ball to Runner Tagging", &gBallToRunnerTagging, gBallToRunnerTagging),
      mExtremityTagging("Extremity Tagging", &gExtremityTagging, gExtremityTagging),
      mFastOverlayTest("Fast Overlay Test", &gFastOverlayTest, false),
      mRunAuditor("Run Auditor", false),
      mEjectTeamManager("Eject Team Manager", &gEjectTeamManager, kEjectedManagerNames, 3, 0),
      mMaxTimeDiffForCPUArgument("Max Time Diff for CPU Argument", 0.1f, 0.01f, 0.0f, 1.0f),
      mFrequencyOfCPUArguments("Frequency of CPU Arguments", 10, 1, 0, 100),
      mBlank(""),
      mCodeOverlays("Code Overlays", &mHeapUsagePage),
      mHeapUsagePage(this),
      mForceRunnerLeadoffLength("ForceRunnerLeadoffLength", &gForceRunnerLeadoffLength, 0, 1, 0, 3),
      mForcePMGScore("Force PMG Score", &gForcePMGScore, 0, 50, 0, 1000000)
{
    AddItem(&mDontUpdateDugout);
    AddItem(&mDisplayFullPerfInfo);
    AddItem(&mDisableEndPlayTimer);
    AddItem(&mDisableNewUserControlLocomotion);
    AddItem(&mDisablePlayerCollisionVolumes);
    AddItem(&mRunAuditor);
    AddItem(&mAllTaggingOn);
    AddItem(&mTaggingVisualizeOn);
    AddItem(&mBodyToBodyTagging);
    AddItem(&mBallToRunnerTagging);
    AddItem(&mExtremityTagging);
    AddItem(&mFastOverlayTest);
    AddItem(&mEjectTeamManager);
    AddItem(&mMaxTimeDiffForCPUArgument);
    AddItem(&mFrequencyOfCPUArguments);
    AddItem(&mCodeOverlays);
    AddItem(&mForceRunnerLeadoffLength);
    AddItem(&mForcePMGScore);
    gDontUpdateDugout = false;
}

// Shows the settings the runners' and the managers' AI have.
void cMiscPage::Enter()
{
    cMenuPages::Enter();
    cTPScene* scene = gFirstGameLoop->GetScene(0);
    mRunAuditor.SetValue(scene->mUnk700->mRunnerAI->mRunAuditor);
    cManagerArgumentTunables* tunables = scene->mUnk700->mArgumentTunables;
    mMaxTimeDiffForCPUArgument.SetValue(tunables->mMinimumCloseCallTimeDelta);
    mFrequencyOfCPUArguments.SetValue(tunables->mProbabilityOnCloseCalls * 100.0f);
}

// Hands the settings on.
void cMiscPage::Leave()
{
    cTPScene* scene = gFirstGameLoop->GetScene(0);
    cRunnerAI* runners = scene->mUnk700->mRunnerAI;
    runners->mRunAuditor = mRunAuditor.GetValue();
    cManagerArgumentTunables* tunables = scene->mUnk700->mArgumentTunables;
    tunables->SetMinimumCloseCallTimeDelta(mMaxTimeDiffForCPUArgument.GetValue());
    tunables->SetProbabilityOnCloseCalls(mFrequencyOfCPUArguments.GetValue() * 0.01f);
}

// Puts the lines first that are named in a list. In progress: the list is always empty.
void cMenuPages::SortItems()
{
    char names[1024] = "";
    lbl_80621580->GetString("debug_menu_order", names);
    int place = 0;
    for (char* name = strtok(names, ":"); name; name = strtok(0, ":")) {
        int i;
        for (i = 0; i < mItemCount; i++) {
            if (strcmp(name, mItems[i]->GetLabel()) == 0)
                break;
        }
        cMenuItem* item = mItems[i];
        for (; i > place; i--)
            mItems[i] = mItems[i - 1];
        mItems[i] = item;
        place++;
    }
}

// Opens the menu. If it is always shown, any controller can use it.
cDebugMenuDisplay::cDebugMenuDisplay(cMenuPages* menu, int alwaysShown)
    : cAnimClient(12, 0),
      mAlwaysShown(alwaysShown)
{
    if (!gDebugEnabled)
        lbl_806204E4 = 0;
    if (lbl_80621580->IsOn("disable_debug_menu"))
        lbl_806204E4 = 0;
    mMenu = menu;
    mMenu->Open();
    if (mAlwaysShown) {
        Show();
        SetDebugMenuController(-1);
    }
}

// Brings the menu up, with the game standing still behind it, or takes it away. Other buttons go to
// the page that is open.
void cDebugMenuDisplay::HandleButton(int button)
{
    cGameLoop* loop = gFirstGameLoop;
    switch (button) {
    case MENU_BACK:
        if (lbl_80620410->GetParent())
            lbl_80620410->GetParent()->Open();
        break;
    case MENU_OPEN:
        if (!mAlwaysShown) {
            mMenu->Open();
            if (lbl_80620414) {
                Hide();
                loop->mPaused = 0;
                EnableControllerRumble();
            } else {
                Show();
                loop->mPaused = 1;
                fn_802D7ADC();
            }
        }
        break;
    default:
        if (lbl_80620414)
            lbl_80620410->HandleButton(button);
        break;
    }
}

// The menu's "Dump Game Log". Empty in this build.
void DumpGameLog()
{
}

// Lays out the page.
cPitchingPage::cPitchingPage(cMenuPages* parent)
    : cMenuPages(parent),
      mPitchType("Pitch Type", gPitchNames, kPitchTypes, 16, kPitchTypes[0]),
      mHotColdZoneLock("Hot/Cold Zone Lock", gPitchRegionNames, kPitchRegions, 11,
                       kPitchRegions[0]),
      mForceWildPitches("Force Wild Pitches", false),
      mSeparator("- - - - - "),
      mSpecifyAbsoluteTargetAndSpeed("Specify Absolute Target and Speed", false),
      mPitchSpeed("Pitch Speed", gPitchSpeed, gPitchTuningIncrement, 0.0f, 150.0f),
      mPitchTarget("Pitch Target", 0, gDefaultPitchTarget, kLowestPitchTarget, kHighestPitchTarget,
                   gPitchTuningIncrement),
      mIncrement("Increment", gPitchTuningIncrement, gIncrementStep, 0.0f, 10.0f),
      mDumpGameLog("Dump Game Log", DumpGameLog),
      mAutoDumpPitchingStats("Auto Dump Pitching Stats", 0, 0, 2, 100),
      mDisplayCPULearning("Display CPU Learning", false),
      mOverridePitchEffectiveness("Override Pitch Effectiveness", false),
      mPitchEffectiveness("Pitch Effectiveness", 0.0f, 0.05f, 0.0f, 1.0f),
      mOverridePitchAccuracy("Override Pitch Accuracy", false),
      mPitchAccuracy("Pitch Accuracy", 0.0f, 0.05f, 0.0f, 1.0f),
      mOverridePitchAttributes("Override Pitch Attributes", false),
      mPitchAttributes("Pitch Attributes", 0.0f, 0.05f, 0.0f, 1.0f),
      mUseHittableRegionLock("UseHittable Region Lock", false),
      mLockHittableRegionsToStrikeZone("Lock Hittable Regions To Strike Zone", false),
      mRegionUpperLeft("Region Upper Left", false),
      mRegionCenterLeft("Region Center Left", false),
      mRegionLowerLeft("Region Lower Left", false),
      mRegionUpperMiddle("Region Upper Middle", false),
      mRegionCenterMiddle("Region Center Middle", false),
      mRegionLowerMiddle("Region Lower Middle", false),
      mRegionUpperRight("Region Upper Right", false),
      mRegionCenterRight("Region Center Right", false),
      mRegionLowerRight("Region Lower Right", false)
{
    AddItem(&mPitchType);
    AddItem(&mHotColdZoneLock);
    AddItem(&mForceWildPitches);
    AddItem(&mSeparator);
    AddItem(&mSpecifyAbsoluteTargetAndSpeed);
    AddItem(&mPitchSpeed);
    AddItem(&mPitchTarget);
    AddItem(&mIncrement);
    AddItem(&mDisplayCPULearning);
    mCurrent = 0;
    AddItem(&mOverridePitchEffectiveness);
    AddItem(&mPitchEffectiveness);
    AddItem(&mOverridePitchAccuracy);
    AddItem(&mPitchAccuracy);
    AddItem(&mOverridePitchAttributes);
    AddItem(&mPitchAttributes);
    AddItem(&mUseHittableRegionLock);
    AddItem(&mLockHittableRegionsToStrikeZone);
    mRegions[0] = &mRegionUpperLeft;
    mRegions[1] = &mRegionCenterLeft;
    mRegions[2] = &mRegionLowerLeft;
    mRegions[3] = &mRegionUpperMiddle;
    mRegions[4] = &mRegionCenterMiddle;
    mRegions[5] = &mRegionLowerMiddle;
    mRegions[6] = &mRegionUpperRight;
    mRegions[7] = &mRegionCenterRight;
    mRegions[8] = &mRegionLowerRight;
    for (int i = 0; i < 9; i++)
        AddItem(mRegions[i]);
}

// Takes a button and hands the values on to the game. Changing the speed or the target has them
// used.
void cPitchingPage::HandleButton(int button)
{
    COORD3 old = {gPitchSpeed, gPitchTarget.x, gPitchTarget.y};
    cMenuPages::HandleButton(button);
    gPitchSpeed = mPitchSpeed.GetValue();
    gPitchTarget = mPitchTarget.GetValue();
    COORD3 now = {gPitchSpeed, gPitchTarget.x, gPitchTarget.y};
    if (Abs(Length(old) - Length(now)) > 0.001f)
        mSpecifyAbsoluteTargetAndSpeed.SetValue(true);
    gPitchType = mPitchType.GetValue();
    gHotColdZoneLock = mHotColdZoneLock.GetValue();
    gForceWildPitches = mForceWildPitches.GetValue();
    gSpecifyTargetAndSpeed = mSpecifyAbsoluteTargetAndSpeed.GetValue();
    gDisplayCPULearning = mDisplayCPULearning.GetValue();
    gAutoDumpPitchingStats = mAutoDumpPitchingStats.GetValue();
    gPitchTuningIncrement = mIncrement.GetValue();
    mPitchSpeed.SetStep(gPitchTuningIncrement);
    mPitchTarget.SetStep(gPitchTuningIncrement);
    gOverridePitchEffectiveness = mOverridePitchEffectiveness.GetValue();
    gPitchEffectiveness = mPitchEffectiveness.GetValue();
    gOverridePitchAccuracy = mOverridePitchAccuracy.GetValue();
    gPitchAccuracy = mPitchAccuracy.GetValue();
    gOverridePitchAttributes = mOverridePitchAttributes.GetValue();
    gPitchAttributes = mPitchAttributes.GetValue();
    gUseHittableRegionLock = mUseHittableRegionLock.GetValue();
    gLockHittableRegionsToStrikeZone = mLockHittableRegionsToStrikeZone.GetValue();
    for (int i = 0; i < 9; i++)
        gHittableRegions[i] = mRegions[i]->GetValue();
}

// Shows the game's values for the forced pitch and the reports. The lines for the pitcher's ratings
// and the hittable regions keep what they had.
void cPitchingPage::Enter()
{
    mPitchType.SetValue(gPitchType);
    mHotColdZoneLock.SetValue(gHotColdZoneLock);
    mForceWildPitches.SetValue(gForceWildPitches);
    mSpecifyAbsoluteTargetAndSpeed.SetValue(gSpecifyTargetAndSpeed);
    mPitchSpeed.SetValue(gPitchSpeed);
    mPitchTarget.SetValue(gPitchTarget);
    mIncrement.SetValue(gPitchTuningIncrement);
    mDisplayCPULearning.SetValue(gDisplayCPULearning);
    mAutoDumpPitchingStats.SetValue(gAutoDumpPitchingStats);
    cMenuPages::Enter();
}

// Nothing has to be done when the page is left.
void cPitchingPage::Leave()
{
}

// Puts the chosen player at the chosen place on the ground.
void PerformTeleport()
{
    cTPScene* scene = gFirstGameLoop->GetScene(0);
    cPlayer* player = scene->GetPlayer(gTeleportPlayer);
    COORD3 place = {gTeleportLocation.x, player->GetPosition().y, gTeleportLocation.y};
    PlacePlayer(player, place, 0);
}

// Takes the place where the chosen player is.
void GetPlayerCurrentLocation()
{
    cTPScene* scene = gFirstGameLoop->GetScene(0);
    cPlayer* player = scene->GetPlayer(gTeleportPlayer);
    COORD2 location = {player->GetPosition().x, player->GetPosition().z};
    gTeleportLocation = location;
}

// Lays out the page.
cCPUDecisionsPage::cCPUDecisionsPage(cMenuPages* parent)
    : cMenuPages(parent),
      mAlwaysPickoff("Always Pickoff", gAlwaysPickoff)
{
    AddItem(&mAlwaysPickoff);
}

// Opens the page with the game's values.
void cCPUDecisionsPage::Enter()
{
    cMenuPages::Enter();
    mAlwaysPickoff.SetValue(gAlwaysPickoff);
}

// Hands the switch on to the game.
void cCPUDecisionsPage::Leave()
{
    gAlwaysPickoff = mAlwaysPickoff.GetValue();
}

// Lays out the page.
cCatchPerformancePage::cCatchPerformancePage(cMenuPages* parent)
    : cMenuPages(parent),
      mMissNextBall("Miss Next Ball", &gMissNextBall, gMissNextBall),
      mAlwaysMissBall("Always Miss Ball", &gAlwaysMissBall, gAlwaysMissBall),
      mAlwaysMissHitBall("Always Miss Hit Ball", &gAlwaysMissHitBall, gAlwaysMissHitBall),
      mTipNextBall("Tip Next Ball", &gTipNextBall, gTipNextBall),
      mAlwaysTipBall("Always Tip Ball", &gAlwaysTipBall, gAlwaysTipBall),
      mAlwaysTipHitBall("Always Tip Hit Ball", &gAlwaysTipHitBall, gAlwaysTipHitBall),
      mBobbleHitBallActive("Bobble Hit Ball active", &gBobbleHitBallActive, gBobbleHitBallActive),
      mDropHitBallActive("Drop Hit Ball active", &gDropHitBallActive, gDropHitBallActive),
      mEverybodyCanAlwaysDive("Everybody Can Always Dive", &gEverybodyCanAlwaysDive,
                              gEverybodyCanAlwaysDive)
{
    AddItem(&mMissNextBall);
    AddItem(&mAlwaysMissBall);
    AddItem(&mAlwaysMissHitBall);
    AddItem(&mTipNextBall);
    AddItem(&mAlwaysTipBall);
    AddItem(&mAlwaysTipHitBall);
    AddItem(&mBobbleHitBallActive);
    AddItem(&mDropHitBallActive);
    AddItem(&mEverybodyCanAlwaysDive);
}

// Goes back to the first line.
void cCatchPerformancePage::Enter()
{
    cMenuPages::Enter();
}

// Nothing has to be done when the page is left.
void cCatchPerformancePage::Leave()
{
}

// Counts catches from the start again.
void ResetCatchStats()
{
    gUnintentionalMisses = 0;
    gIntentionalMisses = 0;
    gIntentionalTips = 0;
    gBobbledCatches = 0;
    gDroppedCatches = 0;
    gRoutineCatches = 0;
    gEasyCatches = 0;
    gMediumCatches = 0;
    gHardCatches = 0;
    gExtremeCatches = 0;
}

// Prints how the catches so far turned out, and how hard they were.
void DumpCatchStats()
{
    ReportDebugMessage("\n\n");
    ReportDebugMessage("; ;;;;;;;;;;;;;;;;;;;; BEGIN CATCH STATS DUMP ;;;;;;;;;;;;;;;;;;;;\n\n");
    ReportDebugMessage("Bobbled = %d\n", gBobbledCatches);
    ReportDebugMessage("Dropped = %d\n", gDroppedCatches);
    ReportDebugMessage("Intentional Tips = %d\n", gIntentionalTips);
    ReportDebugMessage("Intentional Misses = %d\n", gIntentionalMisses);
    ReportDebugMessage("Unintentional Misses = %d\n", gUnintentionalMisses);
    ReportDebugMessage("\n");
    ReportDebugMessage("Routine = %d\n", gRoutineCatches);
    ReportDebugMessage("Easy = %d\n", gEasyCatches);
    ReportDebugMessage("Medium = %d\n", gMediumCatches);
    ReportDebugMessage("Hard = %d\n", gHardCatches);
    ReportDebugMessage("Extreme = %d\n", gExtremeCatches);
    ReportDebugMessage("\n");
    ReportDebugMessage("; ;;;;;;;;;;;;;;;;;;;; END CATCH STATS DUMP ;;;;;;;;;;;;;;;;;;;;\n\n");
}

// Lays out the page.
cFieldingPage::cFieldingPage(cMenuPages* parent)
    : cMenuPages(parent),
      mForceCatchPerformance("Force Catch Performance", &mCatchPerformancePage),
      mCatchPerformancePage(this),
      mDisableEndPlayTimer("Disable EndPlayTimer", &gDisableEndPlayTimer, false),
      mFieldingMode("Fielding Mode", kFieldingModeNames, kFieldingModes, 4, 1),
      mForceThrowErrorSeverity("Force Throw Error Severity", &gForceThrowErrorSeverity, false),
      mThrowErrorSeverity("Throw Error Severity", kErrorSeverityNames, kErrorSeverities, 4,
                          gThrowErrorSeverity),
      mForceThrowErrorBias("Force Throw Error Bias", &gForceThrowErrorBias, false),
      mThrowErrorBias("Throw Error Bias", kErrorDirectionNames, kErrorDirections, 12,
                      gThrowErrorBias),
      mCPUDecisions("CPU Decisions", &mCPUDecisionsPage),
      mCPUDecisionsPage(this),
      mDefensiveStrategies("Defensive Strategies", &mDefensiveStrategiesPage),
      mDefensiveStrategiesPage(this),
      mShowCatchStats("Show Catch Stats", &gShowCatchStats, gShowCatchStats),
      mDumpCatchStats("Dump Catch Stats", DumpCatchStats),
      mResetCatchStats("Reset Catch Stats", ResetCatchStats)
{
    AddItem(&mForceCatchPerformance);
    AddItem(&mDisableEndPlayTimer);
    AddItem(&mFieldingMode);
    AddItem(&mForceThrowErrorSeverity);
    AddItem(&mThrowErrorSeverity);
    AddItem(&mForceThrowErrorBias);
    AddItem(&mThrowErrorBias);
    AddItem(&mCPUDecisions);
    AddItem(&mDefensiveStrategies);
    AddItem(&mShowCatchStats);
    AddItem(&mDumpCatchStats);
    AddItem(&mResetCatchStats);
}

// Shows the fielding mode of the game and the throwing errors that are forced.
void cFieldingPage::Enter()
{
    cMenuPages::Enter();
    mFieldingMode.SetValue(gFirstGameLoop->GetScene(0)->mBackend->mSettings->mMode);
    mForceThrowErrorSeverity.SetValue(gForceThrowErrorSeverity);
    mThrowErrorSeverity.SetValue(gThrowErrorSeverity);
    mForceThrowErrorBias.SetValue(gForceThrowErrorBias);
    mThrowErrorBias.SetValue(gThrowErrorBias);
}

// Hands the choices on to the game.
void cFieldingPage::Leave()
{
    cGameSettings* settings = gFirstGameLoop->GetScene(0)->mBackend->mSettings;
    settings->mMode = mFieldingMode.GetValue();
    gForceThrowErrorSeverity = mForceThrowErrorSeverity.GetValue();
    gThrowErrorSeverity = mThrowErrorSeverity.GetValue();
    gForceThrowErrorBias = mForceThrowErrorBias.GetValue();
    gThrowErrorBias = mThrowErrorBias.GetValue();
}

// Takes a button. The game gets the fielding mode and the throwing errors when the page is left.
void cFieldingPage::HandleButton(int button)
{
    cMenuPages::HandleButton(button);
}

// Lays out the page.
cPitcherAttributePage::cPitcherAttributePage(cMenuPages* parent)
    : cMenuPages(parent),
      mEnergy("Energy", 0.0f, 0.1f, 0.0f, 1.0f),
      mOverallPitchSpeedMod("OverallPitchSpeedMod", &gOverallPitchSpeedMod, 1.0f, 0.01f, 0.33f,
                            1.5f),
      mPitcherStuff("Pitcher Stuff", kPitcherStuffNames, kPitcherStuff, 3, -1)
{
    AddItem(&mEnergy);
    AddItem(&mOverallPitchSpeedMod);
    AddItem(&mPitcherStuff);
}

// Shows how the pitcher is.
void cPitcherAttributePage::Enter()
{
    cMenuPages::Enter();
    cPlayer* pitcher = gFirstGameLoop->GetScene(0)->GetPlayer(kSlotPitcher);
    float energy = pitcher->GetEffectiveStamina();
    mPitcherStuff.SetValue(pitcher->mForm);
    mEnergy.SetValue(energy);
}

// Hands the pitcher's state on.
void cPitcherAttributePage::Leave()
{
    cPlayer* pitcher = gFirstGameLoop->GetScene(0)->GetPlayer(kSlotPitcher);
    pitcher->SetStaminaFraction(mEnergy.GetValue());
    pitcher->mForm = mPitcherStuff.GetValue();
}

// Takes a button. The pitcher gets the energy and the form when the page is left.
void cPitcherAttributePage::HandleButton(int button)
{
    cMenuPages::HandleButton(button);
}

// Whether the disc has a head with this number, and both its lists of shapes.
static inline bool HeadExists(int head)
{
    char path[32] = "";
    bool exists = true;
    sprintf(path, "models.big|c%03d.%s", head, "gsh");
    exists = exists && ResourceFileExists(path, 0);
    sprintf(path, "c%03d.ord", head);
    exists = exists && ResourceFileExists(path, 0);
    sprintf(path, "c%03d.orl", head);
    exists = exists && ResourceFileExists(path, 0);
    return exists;
}

// Takes a button. Passes over the numbers that have no head.
int cMenuHeadNumber::HandleButton(int button)
{
    int handled = cMenuLabel::HandleButton(button);
    int head = GetValue();
    if (!handled) {
        handled = 1;
        switch (button) {
        case MENU_DECREASE:
            head -= mStep;
            mBigStep = mHighest / 2;
            break;
        case MENU_INCREASE:
            head += mStep;
            mBigStep = mHighest / 2;
            break;
        case MENU_DECREASE_MORE:
            head -= mBigStep;
            mBigStep /= 2;
            break;
        case MENU_INCREASE_MORE:
            head += mBigStep;
            mBigStep /= 2;
            break;
        case MENU_DEFAULT:
            head = mDefault;
            mBigStep = mHighest / 2;
            break;
        case MENU_LOWEST:
            head = mLowest;
            mBigStep = mHighest / 2;
            break;
        case MENU_HIGHEST:
            head = mHighest;
            mBigStep = mHighest / 2;
            break;
        default:
            handled = 0;
            break;
        }
    }
    head = CLAMP(head, mLowest, mHighest);
    int step = mStep;
    switch (button) {
    case MENU_DECREASE:
    case MENU_HIGHEST:
    case MENU_DECREASE_MORE:
        step = -step;
        break;
    }
    bool exists;
    do {
        exists = HeadExists(head);
        if (!exists) {
            head += step;
            if (head > mHighest)
                head = mLowest;
            if (head < mLowest)
                head = mHighest;
        }
    } while (!exists);
    SetValue(head);
    return handled;
}

// The menu's "Set Team Uniform": has the right fielder's uniform loaded a few frames from now.
void SetTeamUniform()
{
    gTeamUniformForced = 0;
    gTeamUniformTicks = 0;
}

// Prints the names of the files that the teams' uniforms come from.
void DumpJerseyInfo()
{
    cTPScene* scene = gFirstGameLoop->GetScene(0);
    if (scene && scene->mBackend && scene->mBackend->mSettings) {
        cGameSettings* settings = scene->mBackend->mSettings;
        char name[16];
        ReportDebugMessage("\n---=== Jersey Info Dump ===---\n");
        settings->mUniforms[TEAM_HOME].GetName(name);
        ReportDebugMessage("Home Jersey FE: %s\n", name);
        settings->mUniforms[TEAM_HOME].GetUniformFileName(name);
        ReportDebugMessage("Home Jersey IG: %s\n", name);
        settings->mUniforms[TEAM_AWAY].GetName(name);
        ReportDebugMessage("Away Jersey FE: %s\n", name);
        settings->mUniforms[TEAM_AWAY].GetUniformFileName(name);
        ReportDebugMessage("Away Jersey IG: %s\n", name);
        ReportDebugMessage("---========================---\n\n");
    }
}

// Looks up each head's skin tone, and whether it is the head of the 2004 game, from the players and
// staff who have it, for the menu's choice of a head.
void ReadHeadLooks()
{
    for (int i = 0; i <= kHighestHead; i++) {
        gHeadSkinTones[i] = 0;
        gHeadFace2004Styles[i] = 0;
    }
    if (gDebugEnabled) {
        {
            cPlayerList<3250> players;
            ListAllPlayers(&players);
            players.SetPosition(0);
            for (unsigned int i = 0; i < players.GetCount(); i++) {
                int player = players.Get();
                int head = lbl_8061930C->ReadAuxiliaryIntByKey(PLAYERATTRIB_FACE, player);
                if (head <= kHighestHead) {
                    gHeadSkinTones[head] =
                        lbl_8061930C->ReadAuxiliaryIntByKey(PLAYERATTRIB_SKIN_TONE, player);
                    gHeadFace2004Styles[head] =
                        lbl_8061930C->ReadAuxiliaryIntByKey(PLAYERATTRIB_FACE2004STYLE, player);
                }
                players.Step();
            }
        }
        {
            cPickListOf<int, 446> staff;
            ListAllStaff(&staff);
            staff.SetPosition(0);
            for (unsigned int i = 0; i < staff.GetCount(); i++) {
                int manager = staff.Get();
                int head = lbl_8061930C->ReadTable0IntByKey(MANAGER_FACE, manager);
                if (head <= kHighestHead) {
                    gHeadSkinTones[head] =
                        lbl_8061930C->ReadTable0IntByKey(MANAGER_SKINTONE, manager);
                    gHeadFace2004Styles[head] =
                        lbl_8061930C->ReadTable0IntByKey(MANAGER_FACE2004STYLE, manager);
                }
                staff.Step();
            }
        }
    }
}

// The skin tone of the players with a head.
int GetHeadSkinTone(int head)
{
    return gHeadSkinTones[head];
}

// Whether the head is a head as it was in the 2004 game.
int GetHeadFace2004Style(int head)
{
    return gHeadFace2004Styles[head];
}

// Lays out the page.
cPlayerRenderPage::cPlayerRenderPage(cMenuPages* parent)
    : cMenuPages(parent),
      mOrbitCamera("Orbit Camera", &gOrbitCamera, gOrbitCamera),
      mOverridePlayerHead("Override Player Head", &gOverrideHead, gOverrideHead),
      mPlayerHeadNum("Player Head Num", &gOverrideHeadIndex, gOverrideHeadIndex, 1, 1,
                     kHighestHead),
      mIrradianceBlock("Irradiance Block", 0, 1, 0, 2),
      mForceBindPoseAll("Force Bind Pose All", &gForceBindPoseAll, gForceBindPoseAll),
      mForceBindPoseBody("Force Bind Pose Body", &gForceBindPoseBody, gForceBindPoseBody),
      mForceBindPoseFace("Force Bind Pose Face", &gForceBindPoseFace, gForceBindPoseFace),
      mForceBindPoseHands("Force Bind Pose Hands", &gForceBindPoseHands, gForceBindPoseHands),
      mDisableHeadTracking("Disable Head Tracking", &gDisableHeadTracking, false),
      mOverrideRightFielderUniform("Override Right Fielder Uniform", &gOverrideRightFielderUniform,
                                   gOverrideRightFielderUniform),
      mTeamUniformNum("Team Uniform Num", &gTeamUniformNum, gTeamUniformNum, 1, 0, 430),
      mSetTeamUniform("Set Team Uniform", SetTeamUniform),
      mCheckModelsBigConstantsSeeDebugOutput("Check models.big constants (see debug output)",
                                             fn_802C7720),
      mOverrideAIHatDecision("Override AI Hat Decision", false),
      mWearingHat("Wearing Hat", true),
      mPlayerLODMax("Player LOD Max:", 0, 1, 0, 3),
      mDisplayCollisionGeometry("Display Collision Geometry", false),
      mOnlyPosedCollisionGeometry("Only posed collision geometry", false),
      mDisplayPlayerLOD("Display Player LOD", false),
      mShowDirtOnUniform("Show Dirt on Uniform", false),
      mForceCooperstownBodyType("Force Cooperstown Body Type", false),
      mOverrideCrowdAnimation("Override Crowd Animation", kCrowdAnimationNames, kCrowdAnimations, 5,
                              kCrowdAnimations[0]),
      mHideBatter("Hide Batter", false),
      mOverrideBoneScaling("Override Bone Scaling", false),
      mBoneScalingIndex("Bone Scaling Index", 26, 1, 0, 37),
      mForceLongSleeves("Force Long Sleeves", &gForceLongSleeves, false),
      mNoInfoForLeftHomeTeamID("No Info for Left Home TeamID", DumpJerseyInfo),
      mNoInfoForLeftHomeJerseys("No Info for Left Home Jerseys", DumpJerseyInfo),
      mNoInfoForLeftAwayTeamID("No Info for Left Away TeamID", DumpJerseyInfo),
      mNoInfoForLeftAwayJerseys("No Info for Left Away Jerseys", DumpJerseyInfo),
      mNoInfoForRightHomeTeamID("No Info for Right Home TeamID", DumpJerseyInfo),
      mNoInfoForRightHomeJerseys("No Info for Right Home Jerseys", DumpJerseyInfo),
      mNoInfoForRightAwayTeamID("No Info for Right Away TeamID", DumpJerseyInfo),
      mNoInfoForRightAwayJerseys("No Info for Right Away Jerseys", DumpJerseyInfo),
      mDisplayLODStats("Display LOD Stats", &gDisplayLodStats, false)
{
    AddItem(&mOrbitCamera);
    AddItem(&mOverridePlayerHead);
    AddItem(&mPlayerHeadNum);
    AddItem(&mIrradianceBlock);
    AddItem(&mForceBindPoseAll);
    AddItem(&mForceBindPoseBody);
    AddItem(&mForceBindPoseFace);
    AddItem(&mForceBindPoseHands);
    AddItem(&mDisableHeadTracking);
    AddItem(&mOverrideRightFielderUniform);
    AddItem(&mTeamUniformNum);
    AddItem(&mSetTeamUniform);
    AddItem(&mCheckModelsBigConstantsSeeDebugOutput);
    AddItem(&mOverrideAIHatDecision);
    AddItem(&mWearingHat);
    AddItem(&mPlayerLODMax);
    AddItem(&mDisplayCollisionGeometry);
    AddItem(&mOnlyPosedCollisionGeometry);
    AddItem(&mDisplayPlayerLOD);
    AddItem(&mShowDirtOnUniform);
    AddItem(&mForceCooperstownBodyType);
    AddItem(&mOverrideCrowdAnimation);
    AddItem(&mHideBatter);
    AddItem(&mOverrideBoneScaling);
    AddItem(&mBoneScalingIndex);
    AddItem(&mForceLongSleeves);
    AddItem(&mDisplayLODStats);
    AddItem(&mNoInfoForLeftHomeTeamID);
    AddItem(&mNoInfoForLeftHomeJerseys);
    AddItem(&mNoInfoForLeftAwayTeamID);
    AddItem(&mNoInfoForLeftAwayJerseys);
    AddItem(&mNoInfoForRightHomeTeamID);
    AddItem(&mNoInfoForRightHomeJerseys);
    AddItem(&mNoInfoForRightAwayTeamID);
    AddItem(&mNoInfoForRightAwayJerseys);
}

// Loads the light for the players again: the ballpark's own, or that of one of three times of day.
void LoadLighting(int block)
{
    if (!block) {
        lbl_8061E978->LoadStadiumLighting(lbl_8061E978->GetLoadedStadium());
    } else {
        const char* names[3] = {"defday.txt", "06day.txt", "07night.txt"};
        cTunablesList::Get()->LoadPrimary(names[block]);
    }
    lbl_8061E978->SetActorLighting(0);
}

// Takes a button and hands the values on to the game.
void cPlayerRenderPage::HandleButton(int button)
{
    if (gIrradianceBlock != mIrradianceBlock.GetValue()) {
        gIrradianceBlock = mIrradianceBlock.GetValue();
        LoadLighting(gIrradianceBlock);
    }
    gOverrideHatDecision = mOverrideAIHatDecision.GetValue();
    gWearingHat = mWearingHat.GetValue();
    gPlayerLODMax = mPlayerLODMax.GetValue();
    gDisplayCollisionGeometry = mDisplayCollisionGeometry.GetValue();
    gOnlyPosedCollisionGeometry = mOnlyPosedCollisionGeometry.GetValue();
    gDisplayPlayerLOD = mDisplayPlayerLOD.GetValue();
    gShowDirtOnUniform = mShowDirtOnUniform.GetValue();
    gForceCooperstownBodyType = mForceCooperstownBodyType.GetValue();
    gForcedCrowdAnimation = mOverrideCrowdAnimation.GetValue();
    gHideBatter = mHideBatter.GetValue();
    gOverrideBoneScaling = mOverrideBoneScaling.GetValue();
    gBoneScalingIndex = mBoneScalingIndex.GetValue();
    gForceLongSleeves = mForceLongSleeves.GetValue();
    gTeamUniformNum = mTeamUniformNum.GetValue();
    char homeName[16];
    char homeFile[16];
    char awayName[16];
    char awayFile[16];
    char text[128];
    if (gFirstGameLoop->GetScene(0) && gFirstGameLoop->GetScene(0)->mBackend &&
        gFirstGameLoop->GetScene(0)->mBackend->mSettings) {
        const cGameSettings* settings = gFirstGameLoop->GetScene(0)->mBackend->mSettings;
        settings->mUniforms[TEAM_HOME].GetName(homeName);
        settings->mUniforms[TEAM_HOME].GetUniformFileName(homeFile);
        settings->mUniforms[TEAM_AWAY].GetName(awayName);
        settings->mUniforms[TEAM_AWAY].GetUniformFileName(awayFile);
        sprintf(text, "FE_H (%s), FE_A (%s), BE_H (%s), BE_A(%s)", homeName, homeFile, awayName,
                awayFile);
        sprintf(text, "Left Home eTeamID: %d", settings->mUniforms[TEAM_HOME].mSourceKey);
        mNoInfoForLeftHomeTeamID.CopyLabel(text);
        sprintf(text, "FE (%s); BE (%s)", homeName, homeFile);
        mNoInfoForLeftHomeJerseys.CopyLabel(text);
        sprintf(text, "Left Away eTeamID: %d", settings->mUniforms[TEAM_AWAY].mSourceKey);
        mNoInfoForLeftAwayTeamID.CopyLabel(text);
        sprintf(text, "FE (%s); BE (%s)", awayName, awayFile);
        mNoInfoForLeftAwayJerseys.CopyLabel(text);
    }
    if (gFirstGameLoop->GetScene(1) && gFirstGameLoop->GetScene(1)->mBackend &&
        gFirstGameLoop->GetScene(1)->mBackend->mSettings) {
        const cGameSettings* settings = gFirstGameLoop->GetScene(1)->mBackend->mSettings;
        settings->mUniforms[TEAM_HOME].GetName(homeName);
        settings->mUniforms[TEAM_HOME].GetUniformFileName(homeFile);
        settings->mUniforms[TEAM_AWAY].GetName(awayName);
        settings->mUniforms[TEAM_AWAY].GetUniformFileName(awayFile);
        sprintf(text, "FE_H (%s), FE_A (%s), BE_H (%s), BE_A(%s)", homeName, homeFile, awayName,
                awayFile);
        sprintf(text, "Right Home eTeamID: %d", settings->mUniforms[TEAM_HOME].mSourceKey);
        mNoInfoForRightHomeTeamID.CopyLabel(text);
        sprintf(text, "FE (%s); BE (%s)", homeName, homeFile);
        mNoInfoForRightHomeJerseys.CopyLabel(text);
        sprintf(text, "Right Away eTeamID: %d", settings->mUniforms[TEAM_AWAY].mSourceKey);
        mNoInfoForRightAwayTeamID.CopyLabel(text);
        sprintf(text, "FE (%s); BE (%s)", awayName, awayFile);
        mNoInfoForRightAwayJerseys.CopyLabel(text);
    }
    if (gOverrideRightFielderUniform) {
        gTeamUniformTicks++;
        if (gTeamUniformTicks == 5) {
            gTeamUniformForced = 1;
            const TextureSetProfile* profile = GetTextureSetProfile(gTeamUniformNum);
            if (lbl_8061E978 && profile) {
                TextureSetSource source;
                source.mVariantKey = profile->mVariantKey;
                source.mSourceKey = profile->mSourceKey;
                gTeamUniformChanged = 1;
                lbl_8061E978->BindOverrideTextureSet(&source);
            }
        }
    }
    gDisplayLodStats = mDisplayLODStats.GetValue();
    gFirstGameLoop->GetScene(0)->GetLayerCamera(1)->RequestNamedCamera(gOrbitCamera, "HeadViewer");
    cMenuPages::HandleButton(button);
}

// Lays out the page.
cRenderPage::cRenderPage(cMenuPages* parent)
    : cMenuPages(parent),
      mDrawDebugText("Draw Debug Text", true),
      mDrawCursors("Draw Cursors", true),
      mDrawMeters("Draw Meters", true),
      mDrawFPSCounter("Draw FPS Counter", true),
      mDrawDebugLines("Draw Debug Lines", true),
      mDrawBallPath("Draw Ball Path", false),
      mDebugAnimation("Debug Animation", &mAnimationPage),
      mAnimationPage(this),
      mDraw2DObjects("Draw 2D Objects", true),
      mDrawVariableStrikeZone("Draw Variable Strike Zone", false),
      mDrawStadium("Draw Stadium", true),
      mDrawNet("Draw Net", true),
      mDrawSky("Draw Sky", true),
      mDrawField("Draw Field", true),
      mDrawPlayers("Draw Players", true),
      mDrawPRSUmpires("Draw PRS Umpires", true),
      mDrawCameraMen("Draw CameraMen", true),
      mUseSuperCheapField("Use Super Cheap Field", false),
      mDrawPiPWindows("Draw PiP Windows", true),
      mDrawXboxSafeZone("Draw Xbox Safe Zone", false),
      mDrawDefensiveAlignment("Draw Defensive Alignment", false),
      mDrawGameStatus("Draw Game Status", true),
      mDrawPitchTypeSelection("Draw Pitch Type Selection", true),
      mDrawSelectedFielderIndicator("Draw Selected Fielder Indicator", true),
      mDrawDMABufferInfo("Draw DMA Buffer Info", &gDrawDMABufferInfo, gDrawDMABufferInfo),
      mDisableJumbotronContent("Disable Jumbotron Content", true),
      mForceDOF("Force DOF", false),
      mActivateDOF("Activate DOF", false),
      mVisualizeDOF("Visualize DOF", false),
      mDOFFocalLength("DOF Focal Length", 0.0f, 0.5f, 0.0f, 10000.0f),
      mDOFAperture("DOF Aperture", 0.0f, 0.05f, 0.0f, 10000.0f),
      mDOFFocusDistance("DOF Focus Distance", 0.0f, 1.0f, 0.0f, 10000.0f),
      mDOFBlurStrength("DOF Blur Strength", 0.0f, 0.5f, 0.0f, 10000.0f),
      mDepthOfField(),
      mPoseToGlobalFirst("Pose To Global First", false),
      mDrawSoftBatterShadow("Draw Soft Batter Shadow", true),
      mDrawFog("Draw Fog", true),
      mJamesOptimizationTest("James - Optimization Test", false),
      mForceVSyncOff("Force VSync Off", &gForceVSyncOff, false),
      mShowGPUTimer("Show GPU Timer", false),
      mAnimateTextures("Animate Textures", true),
      mDrawRain("Draw Rain", gDrawRain),
      mDrawFlashes("Draw Flashes", false),
      mFlashIntensity("Flash Intensity", 0.0f, 1.0f, 0.0f, 64.0f),
      mDrawFrameRateGraph("Draw Frame Rate Graph", false),
      mDynamicVsync("Dynamic Vsync", &gDynamicVsync, false),
      mDynamicVsyncCutoff("Dynamic Vsync cutoff", &gDynamicVsyncCutoff, 49, 1, 0, 100)
{
    if (lbl_80621580)
        gShowDefensiveStrategy = mDrawDefensiveAlignment.GetValue();
    AddItem(&mShowGPUTimer);
    AddItem(&mDrawFlashes);
    AddItem(&mFlashIntensity);
    AddItem(&mAnimateTextures);
    AddItem(&mForceVSyncOff);
    AddItem(&mDrawDebugText);
    AddItem(&mDrawCursors);
    AddItem(&mDrawMeters);
    AddItem(&mDrawFPSCounter);
    AddItem(&mDrawFrameRateGraph);
    AddItem(&mDrawDebugLines);
    AddItem(&mDrawBallPath);
    AddItem(&mDebugAnimation);
    AddItem(&mDraw2DObjects);
    AddItem(&mDrawVariableStrikeZone);
    AddItem(&mDrawStadium);
    AddItem(&mDrawNet);
    AddItem(&mDrawSky);
    AddItem(&mDrawPRSUmpires);
    AddItem(&mDrawCameraMen);
    AddItem(&mUseSuperCheapField);
    AddItem(&mDrawField);
    AddItem(&mDrawPlayers);
    AddItem(&mDrawPiPWindows);
    AddItem(&mDrawRain);
    AddItem(&mDrawXboxSafeZone);
    AddItem(&mDrawDefensiveAlignment);
    AddItem(&mDrawGameStatus);
    AddItem(&mDrawPitchTypeSelection);
    AddItem(&mDrawSelectedFielderIndicator);
    AddItem(&mDrawDMABufferInfo);
    AddItem(&mDisableJumbotronContent);
    AddItem(&mForceDOF);
    AddItem(&mActivateDOF);
    AddItem(&mVisualizeDOF);
    AddItem(&mDOFFocalLength);
    AddItem(&mDOFAperture);
    AddItem(&mDOFFocusDistance);
    AddItem(&mDOFBlurStrength);
    AddItem(&mPoseToGlobalFirst);
    AddItem(&mDrawSoftBatterShadow);
    AddItem(&mDrawFog);
    AddItem(&mJamesOptimizationTest);
    AddItem(&mDynamicVsync);
    AddItem(&mDynamicVsyncCutoff);
}

// Takes a button and hands the values on to the game.
void cRenderPage::HandleButton(int button)
{
    gDrawDebugText = mDrawDebugText.GetValue();
    gDrawFPSCounter = mDrawFPSCounter.GetValue();
    gDrawFrameRateGraph = mDrawFrameRateGraph.GetValue();
    gPBCursorsVisible = mDrawCursors.GetValue();
    gPBMetersVisible = mDrawMeters.GetValue();
    gDrawBallPath = mDrawBallPath.GetValue();
    gDrawStadium = mDrawStadium.GetValue();
    gDrawNet = mDrawNet.GetValue();
    gDrawSky = mDrawSky.GetValue();
    gDrawPRSUmpires = mDrawPRSUmpires.GetValue();
    gDrawCameraMen = mDrawCameraMen.GetValue();
    gUseSuperCheapField = mUseSuperCheapField.GetValue();
    gDrawField = mDrawField.GetValue();
    gDrawPlayers = mDrawPlayers.GetValue();
    gDrawPiPWindows = mDrawPiPWindows.GetValue();
    gDrawXboxSafeZone = mDrawXboxSafeZone.GetValue();
    gShowDefensiveStrategy = mDrawDefensiveAlignment.GetValue();
    gDrawGameStatus = mDrawGameStatus.GetValue();
    gDrawPitchTypeSelection = mDrawPitchTypeSelection.GetValue();
    gDrawSelectedFielderIndicator = mDrawSelectedFielderIndicator.GetValue();
    gDrawVariableStrikeZone = mDrawVariableStrikeZone.GetValue();
    gDisableJumbotronContent = mDisableJumbotronContent.GetValue();
    lbl_8061FE94 = !mDrawDebugLines.GetValue();
    lbl_8061FE90 = !mDraw2DObjects.GetValue();
    mDepthOfField.SetIsActive(mActivateDOF.GetValue());
    mDepthOfField.SetFocalLength(mDOFFocalLength.GetValue());
    mDepthOfField.SetAperture(mDOFAperture.GetValue());
    mDepthOfField.SetFocusDistance(mDOFFocusDistance.GetValue());
    mDepthOfField.SetBlurStrength(mDOFBlurStrength.GetValue());
    if (mForceDOF.GetValue()) {
        lbl_8061FEDC->GetDepthOfField().Force(1, &mDepthOfField);
        lbl_8061FEDC->GetDepthOfField().SetVisualize(mVisualizeDOF.GetValue());
    } else {
        lbl_8061FEDC->GetDepthOfField().Force(0, 0);
        lbl_8061FEDC->GetDepthOfField().SetVisualize(false);
    }
    gPoseToGlobalFirst = mPoseToGlobalFirst.GetValue();
    gDrawSoftBatterShadow = mDrawSoftBatterShadow.GetValue();
    gDrawFog = mDrawFog.GetValue();
    gJamesOptimizationTest = mJamesOptimizationTest.GetValue();
    gShowGPUTimer = mShowGPUTimer.GetValue();
    gFlashIntensity = mFlashIntensity.GetValue();
    gAnimateTextures = mAnimateTextures.GetValue();
    gDrawRain = mDrawRain.GetValue();
    gDrawFlashes = mDrawFlashes.GetValue();
    if (gDrawFlashes)
        gCameraFlashes->Start((int)gFlashIntensity, 600.0f);
    cMenuPages::HandleButton(button);
}

// Shows six of the game's settings and turns the line for the flashes off. The other lines keep
// what they had.
void cRenderPage::Enter()
{
    cMenuPages::Enter();
    mVisualizeDOF.SetValue(lbl_8061FEDC->GetDepthOfField().GetVisualize());
    mDisableJumbotronContent.SetValue(gDisableJumbotronContent);
    mPoseToGlobalFirst.SetValue(gPoseToGlobalFirst);
    mDrawSoftBatterShadow.SetValue(gDrawSoftBatterShadow);
    mDrawFog.SetValue(gDrawFog);
    mJamesOptimizationTest.SetValue(gJamesOptimizationTest);
    mDrawFlashes.SetValue(false);
}

// Lays out the page.
cAnimationDebugPage::cAnimationDebugPage(cMenuPages* parent)
    : cMenuPages(parent),
      mDrawCatchTagNets("Draw Catch/Tag Nets", &gDrawCatchTagNets, gDrawCatchTagNets),
      mDrawFocusRoleFuturePos("Draw Focus Role Future Pos", &gDrawFocusRoleFuturePos,
                              gDrawFocusRoleFuturePos),
      mDrawFocusRoleLookAtInfo("Draw Focus Role Look-At Info", &gDrawFocusRoleLookAtInfo,
                               gDrawCatchTagNets)
{
    AddItem(&mDrawCatchTagNets);
    AddItem(&mDrawFocusRoleFuturePos);
    AddItem(&mDrawFocusRoleLookAtInfo);
    mCurrent = 0;
}

// The lines work on the game themselves.
void cAnimationDebugPage::HandleButton(int button)
{
    cMenuPages::HandleButton(button);
}

// Goes back to the first line.
void cAnimationDebugPage::Enter()
{
    cMenuPages::Enter();
}

// Nothing has to be done when the page is left.
void cAnimationDebugPage::Leave()
{
}

// Plays the computer's teams against each other as fast as the game can.
void FastForward()
{
    cTPScene* scene = gGameLoop->GetScene(0);
    lbl_8061B998->Hide();
    if (scene) {
        if (gFastForwardMaxInning > 0)
            scene->mBackend->mSettings->mInningLimit = gFastForwardMaxInning;
        scene->SetTime(scene->GetFrameTime() + 4500.0f);
        for (int i = 0; i < 6; i++) {
            cScriptPlayback* playback = scene->GetLayerPlayback(i);
            if (playback)
                playback->mDisabled = 1;
        }
        scene->mBackend->mSettings->SetController(TEAM_HOME, -1);
        scene->mBackend->mSettings->SetController(TEAM_AWAY, -1);
        scene->CopyControllerSlots(1);
    }
    gFastForward = 1;
    if (gFastForwardInning <= 0)
        gFastForwardInning = 255;
    gFirstGameLoop->mPaused = 0;
    EnableControllerRumble();
}

// Lets the game go at its own speed again.
void ExitFastForward()
{
    gFastForward = 0;
    cTPScene* scene = gGameLoop->GetScene(0);
    scene->SetTime(scene->GetFrameTime());
    for (int i = 0; i < 6; i++) {
        cScriptPlayback* playback = scene->GetLayerPlayback(i);
        if (playback)
            playback->mDisabled = 0;
    }
}

// Went through the names of the players of both teams; this build does not print them.
void DumpPlayerIDs()
{
    cTPScene* scene = gFirstGameLoop->GetScene(0);
    for (int side = 0; side < 2; side++) {
        for (int i = 0; i < 25; i++) {
            char name[128];
            cPlayer* player = scene->GetRosterPlayer(side, i);
            if (player)
                player->CopyRosterName(1, name);
        }
    }
}

// Lays out the page.
cScenarioPage::cScenarioPage(cMenuPages* parent)
    : cMenuPages(parent),
      mDumpPlayerIDs("Dump Player IDs", DumpPlayerIDs),
      mStatus(kOKToChangeRunners),
      mReloadCurrentPlayOnRestart("Reload Current Play On Restart?", gReloadCurrentPlayOnRestart),
      mDifferentRandomWhenReloadingCurrent("Different Random when Reloading Current?",
                                           &gDifferentRandomWhenReloading,
                                           gDifferentRandomWhenReloading),
      mFirstBaseRunner("First Base Runner:", &mTeamList),
      mSecondBaseRunner("Second Base Runner:", &mTeamList),
      mThirdBaseRunner("Third Base Runner:", &mTeamList),
      mCurrentBatter("Current Batter:", &mTeamList),
      mTeamList("TeamList", 1),
      mHomeScore("Home Score", 0, 1, 0, 100),
      mAwayScore("Away Score", 0, 1, 0, 100),
      mInning("Inning", 0, 1, 0, 100),
      mOutsBallsStrikes("Outs_Balls_Strikes", 0, 0, gZeroCoord3, gZeroCoord3, kMostOutsBallsStrikes,
                        1.0f),
      mCPUOffensiveStrategy("CPU Offensive Strategy", gOffensiveStrategyNames, kOffensiveStrategies,
                            8, kOffensiveStrategies[0]),
      mFastForwardCPUVsCPU("Fast Forward CPU vs CPU", FastForward),
      mFastForwardInning("Fast Forward Inning", &gFastForwardInning, gFastForwardInning, 1, -1, 90),
      mFastForwardMaxInning("Fast Forward Max Inning", &gFastForwardMaxInning,
                            gFastForwardMaxInning, 9, -9, 90),
      mFastForwardGranularity("Fast Forward Granularity", &gFastForwardGranularity,
                              kFastForwardNames, kFastForwardSteps, 3, gFastForwardGranularity),
      mExitFastForwardMode("Exit Fast Forward Mode", ExitFastForward)
{
    AddItem(&mOutsBallsStrikes);
    AddItem(&mReloadCurrentPlayOnRestart);
    AddItem(&mDifferentRandomWhenReloadingCurrent);
    AddItem(&mStatus);
    AddItem(&mCurrentBatter);
    AddItem(&mFirstBaseRunner);
    AddItem(&mSecondBaseRunner);
    AddItem(&mThirdBaseRunner);
    AddItem(&mHomeScore);
    AddItem(&mAwayScore);
    AddItem(&mInning);
    AddItem(&mCPUOffensiveStrategy);
    AddItem(&mDumpPlayerIDs);
    AddItem(&mFastForwardCPUVsCPU);
    AddItem(&mFastForwardInning);
    AddItem(&mFastForwardMaxInning);
    AddItem(&mFastForwardGranularity);
    AddItem(&mExitFastForwardMode);
    mPlayers[0] = &mCurrentBatter;
    mPlayers[1] = &mFirstBaseRunner;
    mPlayers[2] = &mSecondBaseRunner;
    mPlayers[3] = &mThirdBaseRunner;
}

// Clears the bases, the count and the score, and shows which play the CPU has been told to make on
// offence.
void cScenarioPage::ResetSituation()
{
    cTPScene* scene = gFirstGameLoop->GetScene(0);
    if (scene->mMode == 0 && scene->UsesDebugScenario()) {
        cLineupSnapshot snapshot(scene);
        snapshot.Clear();
        snapshot.Restore();
        mCPUOffensiveStrategy.SetValue(gForcedOffensiveStrategy);
    }
}

// Takes a button. The runners cannot be changed once the pitcher is about to throw, and nobody is
// put on two bases.
void cScenarioPage::HandleButton(int button)
{
    int players[4];
    for (int i = 0; i < 4; i++)
        players[i] = mPlayers[i]->Get();
    cMenuPages::HandleButton(button);
    if (button == MENU_DECREASE || button == MENU_INCREASE) {
        if (gFirstGameLoop->GetScene(0)->mUnk700->mPitcherAI->mDelivery.mDeliveryReady == 1) {
            mStatus.SetLabel(kInvalidToChangeRunners);
            for (int i = 0; i < 4; i++) {
                while (mPlayers[i]->Get() != players[i])
                    mPlayers[i]->HandleButton(MENU_DECREASE);
            }
        } else {
            mStatus.SetLabel(kOKToChangeRunners);
            if (mPlayers[1]->Get() == mPlayers[0]->Get() && mPlayers[1]->Get())
                mPlayers[1]->HandleButton(button);
            while ((mPlayers[2]->Get() == mPlayers[0]->Get() ||
                    mPlayers[2]->Get() == mPlayers[1]->Get()) && mPlayers[2]->Get())
                mPlayers[2]->HandleButton(button);
            while ((mPlayers[3]->Get() == mPlayers[0]->Get() ||
                    mPlayers[3]->Get() == mPlayers[1]->Get() ||
                    mPlayers[3]->Get() == mPlayers[2]->Get()) && mPlayers[3]->Get())
                mPlayers[3]->HandleButton(button);
        }
    }
}

// Shows the situation as it is in the game.
void cScenarioPage::Enter()
{
    cMenuPages::Enter();
    cTPScene* scene = gFirstGameLoop->GetScene(0);
    cBackend* backend = scene->mBackend;
    mHomeScore.SetValue(backend->GetTeam(TEAM_HOME)->GetRuns());
    mAwayScore.SetValue(backend->GetTeam(TEAM_AWAY)->GetRuns());
    mOutsBallsStrikes.SetValueX(backend->mGame.mState->GetOuts());
    mOutsBallsStrikes.SetValueY(backend->mGame.mState->GetBalls());
    mOutsBallsStrikes.SetValueZ(backend->mGame.mState->GetStrikes());
    mInning.SetValue(backend->mGame.mState->GetInning());
    for (int i = 0; i < 4; i++) {
        mPlayers[i]->ListBatters();
        if (i)
            mPlayers[i]->Append(0);
        cPlayer* player = scene->GetPlayer(kSlotBatter + i);
        int playerID = player ? player->mInt704 : 0;
        for (unsigned int tries = 0;
             tries < mPlayers[i]->GetCount() && playerID != mPlayers[i]->Get(); tries++)
            mPlayers[i]->HandleButton(MENU_INCREASE);
    }
}

// Puts the players on the bases and the score and the count into the game. The play starts again if
// that changed anything.
void cScenarioPage::Leave()
{
    cTPScene* scene = gFirstGameLoop->GetScene(0);
    if (gForcedOffensiveStrategy != mCPUOffensiveStrategy.GetValue())
        scene->SetUpPlayAgain();
    gForcedOffensiveStrategy = mCPUOffensiveStrategy.GetValue();
    bool changed = false;
    if (!scene->mUnk700->mPitcherAI->mDelivery.mDeliveryReady) {
        for (int i = 0; i < 4; i++) {
            int slot = kSlotBatter + i;
            cPlayer* player = scene->GetPlayer(slot);
            if (mPlayers[i]->Get())
                changed |= RestoreLineupPlayer(scene, i - 1, slot, mPlayers[i]->Get()) != 0;
            else
                changed |= ReleaseRestoredRunner(player);
        }
    }
    cLineupSnapshot snapshot(scene);
    snapshot.mOuts = (unsigned int)mOutsBallsStrikes.GetValueX();
    snapshot.mBalls = (unsigned int)mOutsBallsStrikes.GetValueY();
    snapshot.mStrikes = (unsigned int)mOutsBallsStrikes.GetValueZ();
    snapshot.mHalfInning = scene->mBackend->mGame.mState->mState.mBattingSide == TEAM_HOME;
    snapshot.mInning = mInning.GetValue();
    unsigned char inning = snapshot.mInning > 9 ? 9 : snapshot.mInning;
    snapshot.mRunsByInning[TEAM_HOME][inning] = mHomeScore.GetValue();
    snapshot.mRunsByInning[TEAM_AWAY][inning] = mAwayScore.GetValue();
    changed |= RestoreSituation(scene, &snapshot);
    if (changed) {
        for (int slot = kSlotBatter; slot <= kSlotRunnerThird; slot++) {
            cPlayer* player = scene->GetPlayer(slot);
            if (player)
                player->SetModelNoPose(0);
        }
        scene->mUnk700->ClearPitcherFlag();
        scene->Select(kStateSetUpPlay);
        scene->SetUpPlayAgain();
        cInGameTeam* away = scene->mBackend->GetTeam(TEAM_AWAY);
        for (int hits = away->GetHits(); hits < mAwayScore.GetValue(); hits++)
            away->AddBattingSplitStat(BATTING_SINGLES, 0, 1);
        cInGameTeam* home = scene->mBackend->GetTeam(TEAM_HOME);
        for (int hits = home->GetHits(); hits < mHomeScore.GetValue(); hits++)
            home->AddBattingSplitStat(BATTING_SINGLES, 0, 1);
        scene->mUnk700->SaveLineup(&gLastPlaySnapshot);
    }
    gReloadCurrentPlayOnRestart = mReloadCurrentPlayOnRestart.GetValue();
    if (mReloadCurrentPlayOnRestart.GetValue())
        scene->mUnk700->SaveLineup(&gLastPlaySnapshot);
}

// The event picked in the menu, one of the three that a script is given.
TimelineEvent* GetCurrentScriptEvent()
{
    return &gScriptEvents[gCurrentScriptEvent];
}

// The three events of the menu, as a script takes them.
static ScriptDispatchArguments GetScriptEvents()
{
    return ScriptDispatchArguments(gScriptEvents[0], gScriptEvents[1], gScriptEvents[2]);
}

// Plays the replay that the game would show by itself.
void PlayAutoReplay()
{
    gFirstGameLoop->GetScene(0)->mScriptManager->StartReplay(4);
    lbl_80621518 = 1;
    cGameLoop* loop = gFirstGameLoop;
    lbl_8061B998->Hide();
    loop->mPaused = 0;
    EnableControllerRumble();
}

// Plays the script picked in the menu, on the field's screen or on the ballpark's own.
void PlayScript()
{
    int script = gScriptToPlay;
    cTPScene* scene = gFirstGameLoop->GetScene(0);
    cPresentationView* view = scene->GetLayer(0);
    cScriptPlayback* playback = scene->GetLayerPlayback(1);
    if (gUseJumbotron)
        playback = view->mPlayback;
    playback->StopAll();
    if (gUseJumbotron) {
        view->SetViewport(lbl_80620150);
        view->mVisible = 1;
        lbl_8061FEDC->Unk80316BC0(0);
    }
    cScriptRequestList list;
    if (gUseAutoReplayTransitions)
        list.AddTransitionIn();
    list.AddById((ScriptId)script, gVariationNumberToPlay, 1, 0, gUseHomeDugout == false,
                 GetScriptEvents(), 0);
    if (gUseAutoReplayTransitions)
        list.AddTransitionOut();
    playback->Append(list);
    lbl_80621518 = 1;
    cGameLoop* loop = gFirstGameLoop;
    lbl_8061B998->Hide();
    loop->mPaused = 0;
    EnableControllerRumble();
}

// Puts the next event of the picked kind in the replay into the menu.
void SearchForEvent()
{
    int kind = gEventToSearchFor;
    float time = GetCurrentScriptEvent()->mStart;
    *GetCurrentScriptEvent() = gReplaySamples->FindNextEvent(kind, time, 1);
}

// Shows the replay from the moment of the event in the menu.
void MoveRenderTimeToEvent()
{
    gFirstGameLoop->GetScene(0)->GetLayer(1)->SetTime(GetCurrentScriptEvent()->mStart);
}

// Empties the event in the menu.
void ClearScriptEvent()
{
    *GetCurrentScriptEvent() = lbl_805EBA10;
}

// Lays out the page.
cScriptMenuPage::cScriptMenuPage(cMenuPages* parent)
    : cMenuPages(parent),
      mPlayAutoReplaySequence("Play Auto-replay Sequence", PlayAutoReplay),
      mTypes("Types", kScriptTypeNames, kScriptTypes, 174, -1),
      mNumberOfParameters("Number of Parameters", 1, 0, 0, 3),
      mVariationNumberToPlay("Variation Number to Play", 1, 1, 1, 50),
      mUseHomeDugout("Use Home Dugout", false),
      mUseJumbotron("Use Jumbotron", false),
      mUseAutoReplayTransitions("Use Auto-replay Transitions", &gUseAutoReplayTransitions, false),
      mPlay("Play", PlayScript),
      mCurrentScriptParameter("Current Script Parameter", &gCurrentScriptEvent, kScriptEventNames,
                              kScriptEvents, 3, -1),
      mCurrentEventRole("Current Event Role", kEventRoleNames, kEventRoles, 23, -1),
      mCurrentEventBase("Current Event Base", kEventBaseNames, kEventBases, 5, -1),
      mCurrentEventTime("Current Event Time", 1.0f, 0.0f, 0.0f, 2000000.0f),
      mMoveRenderTimeToThisEvent("Move render time to this event", MoveRenderTimeToEvent),
      mTypeToSearchForInReplay("Type to search for in replay", &gEventToSearchFor, kGameEventNames,
                               kGameEvents, 199, -1),
      mSearchForEventInReplay("Search for event in replay", SearchForEvent),
      mClearEvent("Clear event", ClearScriptEvent),
      mOverRideGameIntensity("Over ride game intensity", false),
      mGameIntensity("Game intensity", 1, 1, 0, 3),
      mOverRideCameraSelection("Over ride camera selection", false),
      mCameraSelection("Camera Selection", 1, 1, 1, 10),
      mScriptDemoLoopOn("Script Demo Loop On", false)
{
    cTPScene* scene = gFirstGameLoop->GetScene(0);
    gMenuScriptManager = scene->mScriptManager;
    gReplaySamples = &scene->mSamples;
    gScriptToPlay = 0;
    gUseHomeDugout = false;
    gUseJumbotron = false;
    AddItem(&mPlayAutoReplaySequence);
    AddItem(&mTypes);
    AddItem(&mNumberOfParameters);
    AddItem(&mVariationNumberToPlay);
    AddItem(&mUseHomeDugout);
    AddItem(&mUseJumbotron);
    AddItem(&mUseAutoReplayTransitions);
    AddItem(&mPlay);
    AddItem(&mCurrentScriptParameter);
    AddItem(&mCurrentEventRole);
    AddItem(&mCurrentEventBase);
    AddItem(&mCurrentEventTime);
    AddItem(&mMoveRenderTimeToThisEvent);
    AddItem(&mTypeToSearchForInReplay);
    AddItem(&mSearchForEventInReplay);
    AddItem(&mClearEvent);
    AddItem(&mOverRideGameIntensity);
    AddItem(&mGameIntensity);
    AddItem(&mOverRideCameraSelection);
    AddItem(&mCameraSelection);
    AddItem(&mScriptDemoLoopOn);
    SortNamedKeys(kGameEvents, kGameEventNames, 199);
}

// Takes a button and hands the values on to the game.
void cScriptMenuPage::HandleButton(int button)
{
    cMenuPages::HandleButton(button);
    gUseHomeDugout = mUseHomeDugout.GetValue();
    gUseJumbotron = mUseJumbotron.GetValue();
    gScriptToPlay = mTypes.GetValue();
    int script = gScriptToPlay;
    mNumberOfParameters.SetValue(lbl_805C94A0[script]);
    int variations = lbl_805C9758[script];
    if (mVariationNumberToPlay.GetValue() > variations)
        mVariationNumberToPlay.SetValue(variations);
    gVariationNumberToPlay = mVariationNumberToPlay.GetValue();
    mVariationNumberToPlay.SetHighest(variations);
    mCurrentEventRole.SetValue(GetCurrentScriptEvent()->mArgument1);
    mCurrentEventBase.SetValue(GetCurrentScriptEvent()->mArgument2);
    mCurrentEventTime.SetValue(GetCurrentScriptEvent()->mStart);
    gOverRideGameIntensity = mOverRideGameIntensity.GetValue();
    gGameIntensity = mGameIntensity.GetValue();
    gOverRideCameraSelection = mOverRideCameraSelection.GetValue();
    gCameraSelection = mCameraSelection.GetValue();
    gScriptDemoLoopOn = mScriptDemoLoopOn.GetValue();
}

// Shows whether the demo loop of the scripts is on. The other lines keep what they had.
void cScriptMenuPage::Enter()
{
    cMenuPages::Enter();
    mScriptDemoLoopOn.SetValue(gScriptDemoLoopOn);
}

// Blows up some dust on the field.
void TestParticleSystem()
{
    cTPScene* scene = gFirstGameLoop->GetScene(0);
    COORD3 position = {72.0f, 6.0f, 0.0f};
    COORD3 direction = {0.0f, 0.0f, 1.0f};
    scene->mParticles->Start(FX_DUSTSLIDE, &position, &direction, 0, 1.0f);
    HideDebugMenu();
}

// Gives the rain the pattern picked in the menu.
void ChangeRainPattern()
{
    if (lbl_8061FE10)
        gRainPattern = fn_8030EBC8(lbl_8061FE10, gRainPattern, 1);
}

// Lays out the page.
cStadiumRenderPage::cStadiumRenderPage(cMenuPages* parent)
    : cMenuPages(parent),
      mIrradianceAdjustmentRGB("Irradiance Adjustment (RGB)", 0, 0, gZeroCoord3, gZeroCoord3,
                               kBrightestIrradiance, 1.0f),
      mDisplayStadiumMarkers("Display Stadium Markers", false),
      mDisplayMemoryUsage("Display Memory Usage", false),
      mDrawParticles("Draw Particles", true),
      mRainPattern("Rain Pattern", (int*)&gRainPattern, gRainPattern, 1, 0, 3),
      mSetRainPattern("Set Rain Pattern", ChangeRainPattern),
      mDraw2DCrowd("Draw 2D Crowd", true),
      mDraw3DCrowd("Draw 3D Crowd", true),
      mDraw3DCrowdInPlays("Draw 3D Crowd in Plays", true),
      mDraw3DCrowdStatistics("Draw 3D Crowd Statistics", false),
      mOverride3DCrowdFrame("Override 3D Crowd Frame", false),
      m3DOverrideFrame("3D Override Frame", 0, 1, 0, 168),
      mEnableStadiumMemoryQuota("Enable Stadium Memory Quota", false),
      mTestParticleSystem("Test Particle System", TestParticleSystem)
{
    AddItem(&mIrradianceAdjustmentRGB);
    AddItem(&mDisplayStadiumMarkers);
    AddItem(&mDisplayMemoryUsage);
    AddItem(&mDrawParticles);
    AddItem(&mDraw2DCrowd);
    AddItem(&mDraw3DCrowd);
    AddItem(&mDraw3DCrowdInPlays);
    AddItem(&mDraw3DCrowdStatistics);
    AddItem(&mOverride3DCrowdFrame);
    AddItem(&m3DOverrideFrame);
    AddItem(&mEnableStadiumMemoryQuota);
    AddItem(&mTestParticleSystem);
    AddItem(&mRainPattern);
    AddItem(&mSetRainPattern);
}

// Takes a button and hands the values on to the game.
void cStadiumRenderPage::HandleButton(int button)
{
    cTPScene* scene = gFirstGameLoop->GetScene(0);
    if (scene) {
        cStadium* stadium = scene->mStadium;
        if (stadium) {
            unsigned char red = mIrradianceAdjustmentRGB.GetValueX();
            unsigned char green = mIrradianceAdjustmentRGB.GetValueY();
            unsigned char blue = mIrradianceAdjustmentRGB.GetValueZ();
            stadium->SetIrradianceColour(EAGL::Colour((red << 24) | (green << 16) | (blue << 8)));
        }
    }
    gDisplayStadiumMarkers = mDisplayStadiumMarkers.GetValue();
    gDisplayMemoryUsage = mDisplayMemoryUsage.GetValue();
    gDrawParticles = mDrawParticles.GetValue();
    gHide2DCrowd = !mDraw2DCrowd.GetValue();
    gDraw3DCrowd = mDraw3DCrowd.GetValue();
    gDraw3DCrowdInPlays = mDraw3DCrowdInPlays.GetValue();
    gDraw3DCrowdStatistics = mDraw3DCrowdStatistics.GetValue();
    gOverride3DCrowdFrame = mOverride3DCrowdFrame.GetValue();
    g3DOverrideFrame = m3DOverrideFrame.GetValue();
    gEnableStadiumMemoryQuota = mEnableStadiumMemoryQuota.GetValue();
    gRainPattern = (eRainPattern)mRainPattern.GetValue();
    cMenuPages::HandleButton(button);
}

// Shows the two settings for the ballpark's memory and the colour of its irradiance. The other
// lines keep what they had.
void cStadiumRenderPage::Enter()
{
    mDisplayMemoryUsage.SetValue(gDisplayMemoryUsage);
    mEnableStadiumMemoryQuota.SetValue(gEnableStadiumMemoryQuota);
    cTPScene* scene = gFirstGameLoop->GetScene(0);
    if (scene) {
        cStadium* stadium = scene->mStadium;
        if (stadium) {
            EAGL::Colour colour = stadium->GetIrradianceColour();
            unsigned char red = colour.c >> 16;
            unsigned char green = colour.c >> 8;
            unsigned char blue = colour.c;
            mIrradianceAdjustmentRGB.SetValueX(red);
            mIrradianceAdjustmentRGB.SetValueY(green);
            mIrradianceAdjustmentRGB.SetValueZ(blue);
        }
    }
    cMenuPages::Enter();
}

// Lays out the page.
cCreateVenuePage::cCreateVenuePage(cMenuPages* parent)
    : cMenuPages(parent),
      mShowClipBox("Show Clip Box", false),
      mCycleGeometry("CycleGeometry", false),
      mSetWallColour("Set Wall Colour", 0, 1, 0, 3),
      mSetFarWallColour("Set Far Wall Colour", 0, 1, 4, 6),
      mSetPressBoxColour("Set Press Box Colour", 0, 1, 0, 2),
      mSetSeatColour("Set Seat Colour", 0, 1, 0, 3),
      mSetUpperSeatColour("Set Upper Seat Colour", 0, 1, 0, 3),
      mSetGrassColour("Set Grass Colour", 0, 1, 0, 2),
      mSetCelebrationLevel("Set Celebration Level", 0, 1, 1, 6)
{
    ResourceTagStore* tags = lbl_8061EA68;
    AddItem(&mShowClipBox);
    AddItem(&mCycleGeometry);
    AddItem(&mSetWallColour);
    AddItem(&mSetFarWallColour);
    AddItem(&mSetSeatColour);
    AddItem(&mSetUpperSeatColour);
    AddItem(&mSetGrassColour);
    AddItem(&mSetCelebrationLevel);
    AddItem(&mSetPressBoxColour);
    for (int i = 0; i < tags->count; i++) {
        mParts[i].SetHighest(5);
        mParts[i].SetLabel(tags->tags[i].name);
        mParts[i].SetValue(tags->tags[i].value);
        if (strcmp(tags->tags[i].name, "WarningTrack"))
            AddItem(&mParts[i]);
    }
}

// Shows the colours of the ballpark that is put together and its celebration level.
void cCreateVenuePage::Enter()
{
    ResourceTagStore* tags = lbl_8061EA68;
    mSetSeatColour.SetValue(tags->mUnk310);
    mSetUpperSeatColour.SetValue(tags->mUnk314);
    mSetWallColour.SetValue(tags->mUnk308);
    mSetPressBoxColour.SetValue(tags->mUnk3F4);
    mSetFarWallColour.SetValue(tags->mUnk30C);
    mSetGrassColour.SetValue(tags->mGrass);
    mSetCelebrationLevel.SetValue(tags->mUnk324);
    cMenuPages::Enter();
}

// Takes a button and hands the values on to the game.
void cCreateVenuePage::HandleButton(int button)
{
    cMenuPages::HandleButton(button);
    ResourceTagStore* tags = lbl_8061EA68;
    for (int i = 0; i < tags->count; i++) {
        const char* name = tags->tags[i].name;
        int value = mParts[i].GetValue();
        if (value > 5)
            value = 5;
        if (strcmp(name, "WarningTrack"))
            RegisterResourceTag(tags, name, value);
    }
    int upperSeats = mSetUpperSeatColour.GetValue();
    int seats = mSetSeatColour.GetValue();
    int wall = mSetWallColour.GetValue();
    int pressBox = mSetPressBoxColour.GetValue();
    int farWall = mSetFarWallColour.GetValue();
    int grass = mSetGrassColour.GetValue();
    int celebration = mSetCelebrationLevel.GetValue() - 1;
    gShowClipBox = mShowClipBox.GetValue();
    gCycleGeometry = mCycleGeometry.GetValue();
    tags->mUnk314 = upperSeats;
    tags->mUnk310 = seats;
    tags->mUnk308 = wall;
    tags->mUnk30C = farWall;
    tags->mUnk3F4 = pressBox;
    tags->mGrass = grass;
    tags->mUnk324 = celebration;
    lbl_8061E978->ShowStadiumGroups();
    tags->mUnknown3E8 = 1;
}
